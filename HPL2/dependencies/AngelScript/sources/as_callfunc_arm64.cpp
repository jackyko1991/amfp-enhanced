/*
   AngelCode Scripting Library
   Copyright (c) 2020-2024 Andreas Jonsson

   This software is provided 'as-is', without any express or implied
   warranty. In no event will the authors be held liable for any
   damages arising from the use of this software.

   Permission is granted to anyone to use this software for any
   purpose, including commercial applications, and to alter it and
   redistribute it freely, subject to the following restrictions:

   1. The origin of this software must not be misrepresented; you
      must not claim that you wrote the original software. If you use
      this software in a product, an acknowledgment in the product
      documentation would be appreciated but is not required.

   2. Altered source versions must be plainly marked as such, and
      must not be misrepresented as being the original software.

   3. This notice may not be removed or altered from any source
      distribution.

   The original version of this library can be located at:
   http://www.angelcode.com/angelscript/

   Andreas Jonsson
   andreas@angelcode.com
*/


//
// as_callfunc_arm64.cpp
//
// These functions handle the actual calling of system functions on the arm64 platform
//
// Written by Max Waine in July 2020, based on as_callfunc_arm.cpp
//
// Adapted for Apple M1/M2 by Sam Tupy in Jan 2024
//
// AMFP-2026: altered from AngelScript 2.37.0 to fit the 2.24 engine internals (asCObjectType,
// no OBJFIRST/OBJLAST thiscall variants, no asOBJ_APP_CLASS_ALIGN8). Objects passed by value
// that the ABI passes by reference (complex, or larger than 16 bytes and not an HFA) are
// passed as a pointer to the engine's copy; CallSystemFunction frees them afterwards
// (COMPLEX_OBJS_PASSED_BY_REF / AS_LARGE_OBJS_PASSED_BY_REF in as_config.h).
//
// ref for Apple ABI: https://developer.apple.com/documentation/xcode/writing-arm64-code-for-apple-platforms 
//


#include "as_config.h"

#ifndef AS_MAX_PORTABILITY
#ifdef AS_ARM64

#include "as_callfunc.h"
#include "as_scriptengine.h"
#include "as_texts.h"
#include "as_tokendef.h"
#include "as_context.h"

#include <string.h>

#define HFA_RET_REGISTERS   4 // s0-s3
#define GP_ARG_REGISTERS    8 // x0-x7
#define FLOAT_ARG_REGISTERS 8 // v0-v7
#define MAX_STACK_ARGS      64

BEGIN_AS_NAMESPACE

extern "C" void GetHFAReturnFloat(asQWORD *out1, asQWORD *out2, asQWORD returnSize);

extern "C" asQWORD CallARM64RetInMemory(
	const asQWORD *gpRegArgs,    asQWORD numGPRegArgs,
	const asQWORD *floatRegArgs, asQWORD numFloatRegArgs,
	const asQWORD *stackArgs,    asQWORD numStackArgs,
	void *retPointer,            asFUNCTION_t func
);
extern "C" double CallARM64Double(
	const asQWORD *gpRegArgs,    asQWORD numGPRegArgs,
	const asQWORD *floatRegArgs, asQWORD numFloatRegArgs,
	const asQWORD *stackArgs,    asQWORD numStackArgs,
	asFUNCTION_t func
);
extern "C" float CallARM64Float(
	const asQWORD *gpRegArgs,    asQWORD numGPRegArgs,
	const asQWORD *floatRegArgs, asQWORD numFloatRegArgs,
	const asQWORD *stackArgs,    asQWORD numStackArgs,
	asFUNCTION_t func
);
extern "C" asQWORD CallARM64(
	const asQWORD *gpRegArgs,    asQWORD numGPRegArgs,
	const asQWORD *floatRegArgs, asQWORD numFloatRegArgs,
	const asQWORD *stackArgs,    asQWORD numStackArgs,
	asFUNCTION_t func
);
extern "C" asQWORD CallARM64Ret128(
	const asQWORD *gpRegArgs,    asQWORD numGPRegArgs,
	const asQWORD *floatRegArgs, asQWORD numFloatRegArgs,
	const asQWORD *stackArgs,    asQWORD numStackArgs,
	asQWORD *higherQWORD,        asFUNCTION_t func
);

// A value type made only of floats (2.24 has no flag for doubles) with at most 4 members:
// an HFA, passed and returned in s0-s3.
static inline bool IsRegisterHFA(const asCDataType &type)
{
	const asCObjectType *const ot = type.GetObjectType();
	if( ot == 0 || (ot->flags & asOBJ_APP_CLASS_ALLFLOATS) == 0 ||
		(ot->flags & COMPLEX_MASK) || type.IsObjectHandle() || type.IsReference() )
		return false;
	return type.GetSizeInMemoryBytes() <= (int)(sizeof(float) * HFA_RET_REGISTERS);
}

// Stack arguments. Standard AAPCS64 gives every argument its own 8-byte slot; Apple packs
// them at their natural size and alignment.
class asCArm64Stack
{
public:
	asCArm64Stack() : bytes(0) { memset(buf, 0, sizeof(buf)); }

	void Push(const void *data, asUINT size, asUINT align)
	{
#if defined(AS_IPHONE) || defined(AS_MAC)
		if( align > 8 ) align = 8;
		if( align == 0 ) align = 1;
		bytes = (bytes + align - 1) & ~(align - 1);
#else
		(void)align;
		bytes = (bytes + 7) & ~7u;
#endif
		asASSERT( bytes + size <= sizeof(buf) );
		memcpy(((asBYTE*)buf) + bytes, data, size);
		bytes += size;
	}
	asQWORD Count() const { return (bytes + 7) / 8; }
	const asQWORD *Data() const { return buf; }

private:
	asQWORD buf[MAX_STACK_ARGS];
	asUINT  bytes;
};

asQWORD CallSystemFunctionNative(asCContext *context, asCScriptFunction *descr, void *obj, asDWORD *args, void *retPointer, asQWORD &retQW2)
{
	asCScriptEngine *engine = context->m_engine;
	const asSSystemFunctionInterface *const sysFunc = descr->sysFuncIntf;
	const asCDataType &retType = descr->returnType;
	asFUNCTION_t func = sysFunc->func;
	const int callConv = sysFunc->callConv;
	asQWORD retQW = 0;

	asQWORD gpRegArgs[GP_ARG_REGISTERS];
	asQWORD floatRegArgs[FLOAT_ARG_REGISTERS];
	asQWORD numGPRegArgs    = 0;
	asQWORD numFloatRegArgs = 0;
	asCArm64Stack stack;

	if( callConv == ICC_THISCALL || callConv == ICC_THISCALL_RETURNINMEM ||
		callConv == ICC_VIRTUAL_THISCALL || callConv == ICC_VIRTUAL_THISCALL_RETURNINMEM ||
		callConv == ICC_CDECL_OBJFIRST || callConv == ICC_CDECL_OBJFIRST_RETURNINMEM )
	{
		// The object pointer is the first parameter
		gpRegArgs[numGPRegArgs++] = (asQWORD)obj;
	}

	if( callConv == ICC_VIRTUAL_THISCALL || callConv == ICC_VIRTUAL_THISCALL_RETURNINMEM )
	{
		// Get the function from the virtual function table
		asFUNCTION_t *vftable = *(asFUNCTION_t**)obj;
		func = vftable[FuncPtrToUInt(func)/sizeof(void*)];
	}

	asUINT argsPos = 0;
	for( asUINT n = 0; n < descr->parameterTypes.GetLength(); n++ )
	{
		const asCDataType &parmType = descr->parameterTypes[n];

		if( parmType.IsObject() && !parmType.IsObjectHandle() && !parmType.IsReference() )
		{
			const asCObjectType *const ot = parmType.GetObjectType();
			const asUINT parmBytes  = parmType.GetSizeInMemoryBytes();
			const asUINT parmQWords = (parmBytes + 7) / 8;
			void *const copy = *(void**)(args + argsPos);
			argsPos += AS_PTR_SIZE;

			if( (ot->flags & COMPLEX_MASK) || (parmQWords > 2 && !IsRegisterHFA(parmType)) )
			{
				// Passed by reference to the engine's copy, freed by CallSystemFunction
				asQWORD ptr = (asQWORD)copy;
				if( numGPRegArgs < GP_ARG_REGISTERS ) gpRegArgs[numGPRegArgs++] = ptr;
				else stack.Push(&ptr, sizeof(ptr), sizeof(ptr));
			}
			else if( IsRegisterHFA(parmType) )
			{
				const asUINT members = parmBytes / sizeof(float);
				if( numFloatRegArgs + members <= FLOAT_ARG_REGISTERS )
				{
					for( asUINT i = 0; i < members; i++ )
					{
						floatRegArgs[numFloatRegArgs] = 0;
						memcpy(&floatRegArgs[numFloatRegArgs++], ((float*)copy) + i, sizeof(float));
					}
				}
				else
				{
					// No partial HFA in registers: the rest of the float registers are skipped
					numFloatRegArgs = FLOAT_ARG_REGISTERS;
					stack.Push(copy, parmBytes, sizeof(float));
				}
				engine->CallFree(copy);
			}
			else
			{
				// Composite of up to 16 bytes: in one or two GP registers, or on the stack
				if( numGPRegArgs + parmQWords <= GP_ARG_REGISTERS )
				{
					gpRegArgs[numGPRegArgs] = 0;
					if( parmQWords == 2 ) gpRegArgs[numGPRegArgs + 1] = 0;
					memcpy(&gpRegArgs[numGPRegArgs], copy, parmBytes);
					numGPRegArgs += parmQWords;
				}
				else
				{
					numGPRegArgs = GP_ARG_REGISTERS;
					stack.Push(copy, parmBytes, 8);
				}
				engine->CallFree(copy);
			}
		}
		else if( parmType.IsFloatType() && !parmType.IsReference() )
		{
			if( numFloatRegArgs < FLOAT_ARG_REGISTERS )
			{
				floatRegArgs[numFloatRegArgs] = 0;
				memcpy(&floatRegArgs[numFloatRegArgs++], &args[argsPos], sizeof(float));
			}
			else
				stack.Push(&args[argsPos], sizeof(float), sizeof(float));
			argsPos++;
		}
		else if( parmType.IsDoubleType() && !parmType.IsReference() )
		{
			if( numFloatRegArgs < FLOAT_ARG_REGISTERS )
				memcpy(&floatRegArgs[numFloatRegArgs++], &args[argsPos], sizeof(double));
			else
				stack.Push(&args[argsPos], sizeof(double), sizeof(double));
			argsPos += 2;
		}
		else if( parmType.GetTokenType() == ttQuestion )
		{
			// ?& is two arguments: the reference, then the type id
			asQWORD ptr; memcpy(&ptr, &args[argsPos], sizeof(ptr));
			if( numGPRegArgs < GP_ARG_REGISTERS ) gpRegArgs[numGPRegArgs++] = ptr;
			else stack.Push(&ptr, sizeof(ptr), sizeof(ptr));
			argsPos += AS_PTR_SIZE;

			asDWORD typeId = args[argsPos];
			if( numGPRegArgs < GP_ARG_REGISTERS ) gpRegArgs[numGPRegArgs++] = typeId;
			else stack.Push(&typeId, sizeof(typeId), sizeof(typeId));
			argsPos += 1;
		}
		else
		{
			// Primitives, references and handles: copied as they are
			const asUINT parmDWords = parmType.GetSizeOnStackDWords();
			if( numGPRegArgs < GP_ARG_REGISTERS )
			{
				// Arguments narrower than 32 bits are extended by the caller (Apple) and
				// ignored above their size (AAPCS64); the engine keeps them zero/sign extended
				// in a whole DWORD, so a DWORD copy is right for both.
				gpRegArgs[numGPRegArgs] = 0;
				memcpy(&gpRegArgs[numGPRegArgs++], &args[argsPos], parmDWords * 4);
			}
			else
			{
				asUINT size = parmType.IsReference() ? sizeof(void*) : (asUINT)parmType.GetSizeInMemoryBytes();
				if( size == 0 || size > parmDWords * 4 ) size = parmDWords * 4;
				stack.Push(&args[argsPos], size, size);
			}
			argsPos += parmDWords;
		}
	}

	if( callConv == ICC_CDECL_OBJLAST || callConv == ICC_CDECL_OBJLAST_RETURNINMEM )
	{
		// The object pointer is the last parameter
		asQWORD ptr = (asQWORD)obj;
		if( numGPRegArgs < GP_ARG_REGISTERS ) gpRegArgs[numGPRegArgs++] = ptr;
		else stack.Push(&ptr, sizeof(ptr), sizeof(ptr));
	}

	const asQWORD numStackArgs = stack.Count();
	const asQWORD *const stackArgs = stack.Data();

	if( !sysFunc->hostReturnInMemory && retType.IsObject() && !retType.IsObjectHandle() && !retType.IsReference() && IsRegisterHFA(retType) )
	{
		// Homogeneous float aggregate: returned in s0-s3
		CallARM64(gpRegArgs, numGPRegArgs, floatRegArgs, numFloatRegArgs, stackArgs, numStackArgs, func);
		GetHFAReturnFloat(&retQW, &retQW2, retType.GetSizeInMemoryBytes());
	}
	else if( sysFunc->hostReturnFloat )
	{
		if( sysFunc->hostReturnSize == 1 )
			*(float*)&retQW = CallARM64Float(gpRegArgs, numGPRegArgs, floatRegArgs, numFloatRegArgs, stackArgs, numStackArgs, func);
		else
			*(double*)&retQW = CallARM64Double(gpRegArgs, numGPRegArgs, floatRegArgs, numFloatRegArgs, stackArgs, numStackArgs, func);
	}
	else if( sysFunc->hostReturnInMemory )
		retQW = CallARM64RetInMemory(gpRegArgs, numGPRegArgs, floatRegArgs, numFloatRegArgs, stackArgs, numStackArgs, retPointer, func);
	else if( sysFunc->hostReturnSize > 2 )
		retQW = CallARM64Ret128(gpRegArgs, numGPRegArgs, floatRegArgs, numFloatRegArgs, stackArgs, numStackArgs, &retQW2, func);
	else
		retQW = CallARM64(gpRegArgs, numGPRegArgs, floatRegArgs, numFloatRegArgs, stackArgs, numStackArgs, func);

	return retQW;
}

END_AS_NAMESPACE

#endif // AS_ARM64
#endif // AS_MAX_PORTABILITY
