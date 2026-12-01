// Native calls from AngelScript into C++ (as_callfunc_*), the way the game registers its
// script functions: plain functions with string &in, many floats and bools, and returns of
// every kind, plus the string add-on's methods. Guards the ARM64 port (Apple Silicon), where
// arguments past the 8th integer / float register go on the stack, packed by Apple's rules.
// pixi run test-cpp
#include <angelscript.h>
#include "impl/scriptstdstring.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

static int gFailures = 0;
static void Expect(const char* name, bool ok)
{
	if(!ok) { std::printf("FAIL %s\n", name); ++gFailures; }
}

static std::string gLog;
static double gSum = 0;

// The shape of CreateParticleSystemAtEntityExt: 3 strings, bools, 9 floats (the 9th on the stack).
static void ManyFloats(std::string& a, std::string& b, std::string& c, bool bSave, float r, float g, float bl, float al,
	bool bFade, float f1, float f2, float f3, float f4)
{
	gLog = a + "|" + b + "|" + c + (bSave ? "|T" : "|F") + (bFade ? "T" : "F");
	gSum = r + g * 10 + bl * 100 + al * 1000 + f1 * 1e4 + f2 * 1e5 + f3 * 1e6 + f4 * 1e7;
}

// More than 8 integer-class arguments: the rest go on the stack (Apple packs bools and ints).
static int ManyInts(int a, bool b, int c, bool d, int e, int f, int g, int h, bool i, int j, char k, int l)
{
	return a + (b ? 10 : 0) + c * 100 + (d ? 1000 : 0) + e + f + g + h + (i ? 100000 : 0) + j * 1000000 + k + l;
}

static double Mixed(double a, float b, int c, double d, float e, float f, float g, float h, float i, float j, double k, float l)
{
	return a + b + c + d + e + f + g + h + i + j + k + l;
}

static float ReturnFloat(float a) { return a * 2.5f; }
static double ReturnDouble(double a) { return a / 4; }
static bool ReturnBool(int a) { return a > 3; }
static asINT64 ReturnInt64(asINT64 a) { return a * 3; }
static std::string ReturnString(const std::string& a, int n) { std::string s; for(int i = 0; i < n; ++i) s += a; return s; }
static std::string ByValue(std::string a, float f) { char b[32]; std::snprintf(b, sizeof(b), "%s:%.1f", a.c_str(), f); return b; }
static void Out(int& out, float& outF) { out = 42; outF = 1.5f; }

// A registered class: real and virtual methods, called with the object pointer first.
class cThing
{
public:
	cThing() : refs(1), v(7) {}
	virtual ~cThing() {}
	void AddRef() { ++refs; }
	void Release() { if(--refs == 0) delete this; }
	int Get() const { return v; }
	virtual float Scale(float a, int b) { return a * b + v; }
	std::string Name(const std::string& prefix) const { return prefix + "thing"; }
	int refs, v;
};
static cThing* gThing = 0;
static cThing* GetThing() { gThing->AddRef(); return gThing; }

static void MessageCallback(const asSMessageInfo* msg, void*)
{
	std::printf("%s (%d, %d): %s\n", msg->section, msg->row, msg->col, msg->message);
}

static bool Near(double a, double b) { return std::fabs(a - b) < 1e-3 * (1 + std::fabs(b)); }

int main()
{
	asIScriptEngine* e = asCreateScriptEngine(ANGELSCRIPT_VERSION);
	e->SetMessageCallback(asFUNCTION(MessageCallback), 0, asCALL_CDECL);
	RegisterStdString(e);

	int r = 0;
	r |= e->RegisterGlobalFunction("void ManyFloats(string &in, string &in, string &in, bool, float, float, float, float, bool, float, float, float, float)", asFUNCTION(ManyFloats), asCALL_STDCALL) < 0;
	r |= e->RegisterGlobalFunction("int ManyInts(int, bool, int, bool, int, int, int, int, bool, int, int8, int)", asFUNCTION(ManyInts), asCALL_STDCALL) < 0;
	r |= e->RegisterGlobalFunction("double Mixed(double, float, int, double, float, float, float, float, float, float, double, float)", asFUNCTION(Mixed), asCALL_STDCALL) < 0;
	r |= e->RegisterGlobalFunction("float ReturnFloat(float)", asFUNCTION(ReturnFloat), asCALL_STDCALL) < 0;
	r |= e->RegisterGlobalFunction("double ReturnDouble(double)", asFUNCTION(ReturnDouble), asCALL_STDCALL) < 0;
	r |= e->RegisterGlobalFunction("bool ReturnBool(int)", asFUNCTION(ReturnBool), asCALL_STDCALL) < 0;
	r |= e->RegisterGlobalFunction("int64 ReturnInt64(int64)", asFUNCTION(ReturnInt64), asCALL_STDCALL) < 0;
	r |= e->RegisterGlobalFunction("string ReturnString(const string &in, int)", asFUNCTION(ReturnString), asCALL_STDCALL) < 0;
	r |= e->RegisterGlobalFunction("string ByValue(string, float)", asFUNCTION(ByValue), asCALL_STDCALL) < 0;
	r |= e->RegisterGlobalFunction("void Out(int &out, float &out)", asFUNCTION(Out), asCALL_STDCALL) < 0;
	r |= e->RegisterObjectType("Thing", 0, asOBJ_REF) < 0;
	r |= e->RegisterObjectBehaviour("Thing", asBEHAVE_ADDREF, "void f()", asMETHOD(cThing, AddRef), asCALL_THISCALL) < 0;
	r |= e->RegisterObjectBehaviour("Thing", asBEHAVE_RELEASE, "void f()", asMETHOD(cThing, Release), asCALL_THISCALL) < 0;
	r |= e->RegisterObjectMethod("Thing", "int Get() const", asMETHOD(cThing, Get), asCALL_THISCALL) < 0;
	r |= e->RegisterObjectMethod("Thing", "float Scale(float, int)", asMETHOD(cThing, Scale), asCALL_THISCALL) < 0;
	r |= e->RegisterObjectMethod("Thing", "string Name(const string &in) const", asMETHOD(cThing, Name), asCALL_THISCALL) < 0;
	r |= e->RegisterGlobalFunction("Thing@ GetThing()", asFUNCTION(GetThing), asCALL_STDCALL) < 0;
	Expect("register", r == 0);

	const char* script =
		"float gF; double gD; bool gB; int64 gI64; int gI; string gS, gS2, gS3, gS4; float gOutF; int gOutI;\n"
		"int gGet; float gScale; double gMixed; int gLen; string gSub;\n"
		"void main() {\n"
		"  string a = 'ps', b = 'file.ps', c = 'ent';\n"
		"  ManyFloats(a, b, c, true, 1, 2, 3, 4, false, 5, 6, 7, 8);\n"
		"  gI = ManyInts(1, true, 3, true, 5, 6, 7, 8, true, 9, 10, 11);\n"
		"  gMixed = Mixed(0.5, 1, 2, 3.25, 4, 5, 6, 7, 8, 9, 10.5, 11);\n"
		"  gF = ReturnFloat(2); gD = ReturnDouble(10); gB = ReturnBool(4); gI64 = ReturnInt64(5000000000);\n"
		"  gS = ReturnString('ab', 3); gS2 = ByValue('pig', 2.5f);\n"
		"  Out(gOutI, gOutF);\n"
		"  Thing@ t = GetThing(); gGet = t.Get(); gScale = t.Scale(1.5f, 4); gS3 = t.Name('the ');\n"
		"  string s = 'machine for pigs'; gLen = s.length(); gSub = s.substr(8, 3); gS4 = s + 1.5f;\n"
		"}\n";
	asIScriptModule* mod = e->GetModule("test", asGM_ALWAYS_CREATE);
	mod->AddScriptSection("test", script, std::strlen(script));
	Expect("build", mod->Build() >= 0);

	gThing = new cThing();
	asIScriptContext* ctx = e->CreateContext();
	asIScriptFunction* fn = mod->GetFunctionByDecl("void main()");
	Expect("prepare", fn && ctx->Prepare(fn) >= 0);
	int ex = ctx->Execute();
	if(ex == asEXECUTION_EXCEPTION) std::printf("exception: %s\n", ctx->GetExceptionString());
	Expect("execute", ex == asEXECUTION_FINISHED);

	#define GV(type, name) (*(type*)mod->GetAddressOfGlobalVar(mod->GetGlobalVarIndexByName(name)))
	Expect("strings and bools", gLog == "ps|file.ps|ent|TF");
	Expect("nine floats", Near(gSum, 1 + 20 + 300 + 4000 + 5e4 + 6e5 + 7e6 + 8e7));
	Expect("many ints", GV(int, "gI") == 1 + 10 + 300 + 1000 + 5 + 6 + 7 + 8 + 100000 + 9000000 + 10 + 11);
	Expect("mixed doubles/floats", Near(GV(double, "gMixed"), 0.5 + 1 + 2 + 3.25 + 4 + 5 + 6 + 7 + 8 + 9 + 10.5 + 11));
	Expect("return float", GV(float, "gF") == 5.0f);
	Expect("return double", GV(double, "gD") == 2.5);
	Expect("return bool", GV(bool, "gB") == true);
	Expect("return int64", GV(asINT64, "gI64") == 15000000000LL);
	Expect("return string", GV(std::string, "gS") == "ababab");
	Expect("string by value", GV(std::string, "gS2") == "pig:2.5");
	Expect("out refs", GV(int, "gOutI") == 42 && GV(float, "gOutF") == 1.5f);
	Expect("method", GV(int, "gGet") == 7);
	Expect("virtual method", GV(float, "gScale") == 13.0f);
	Expect("method returning string", GV(std::string, "gS3") == "the thing");
	Expect("string add-on", GV(int, "gLen") == 16 && GV(std::string, "gSub") == "for" && GV(std::string, "gS4") == "machine for pigs1.5");

	ctx->Release();
	e->Release();
	gThing->Release();

	if(gFailures == 0) std::printf("test_script_calls: all passed\n");
	return gFailures == 0 ? 0 : 1;
}
