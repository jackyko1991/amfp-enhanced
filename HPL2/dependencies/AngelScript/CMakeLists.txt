cmake_minimum_required (VERSION 3.10)
project (AngelScript)

set(AngelScript_VERSION_MAJOR 2)
set(AngelScript_VERSION_MINOR 19)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

if(MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 8)
  enable_language(ASM_MASM) # AMFP-2026: see the MSVC block below
elseif(NOT MSVC)
  enable_language(ASM) # AMFP-2026: the GNU .S files (ARM64 native calls); empty on x86
endif()

add_library(AngelScript STATIC
  sources/as_atomic.cpp
  sources/as_builder.cpp
  sources/as_bytecode.cpp
  sources/as_callfunc_arm64.cpp
  sources/as_callfunc_arm64_gcc.S
  sources/as_callfunc_arm64_xcode.S
  sources/as_callfunc_arm_gcc.S
  sources/as_callfunc_arm_msvc.asm
  sources/as_callfunc_arm_xcode.S
  sources/as_callfunc_arm.cpp
  sources/as_callfunc_mips.cpp
  sources/as_callfunc_ppc_64.cpp
  sources/as_callfunc_ppc.cpp
  sources/as_callfunc_sh4.cpp
  sources/as_callfunc_x64_gcc.cpp
  sources/as_callfunc_x64_mingw.cpp
  sources/as_callfunc_x64_msvc_asm.asm
  sources/as_callfunc_x64_msvc.cpp
  sources/as_callfunc_x86.cpp
  sources/as_callfunc_xenon.cpp
  sources/as_callfunc.cpp
  sources/as_compiler.cpp
  sources/as_configgroup.cpp
  sources/as_context.cpp
  sources/as_datatype.cpp
  sources/as_gc.cpp
  sources/as_generic.cpp
  sources/as_globalproperty.cpp
  sources/as_memory.cpp
  sources/as_module.cpp
  sources/as_objecttype.cpp
  sources/as_outputbuffer.cpp
  sources/as_parser.cpp
  sources/as_restore.cpp
  sources/as_scriptcode.cpp
  sources/as_scriptengine.cpp
  sources/as_scriptfunction.cpp
  sources/as_scriptnode.cpp
  sources/as_scriptobject.cpp
  sources/as_string_util.cpp
  sources/as_string.cpp
  sources/as_thread.cpp
  sources/as_tokenizer.cpp
  sources/as_typeinfo.cpp
  sources/as_variablescope.cpp
)

# AMFP-2026: ARM64 (Apple Silicon, Linux aarch64): as_callfunc_arm64.cpp with
# as_callfunc_arm64_xcode.S (Apple) or _gcc.S (Linux), backported from AngelScript 2.37.0;
# each .S file assembles to nothing on other targets.

# AMFP-2026: MSVC. Native calls on x64 (AS_X64_MSVC in as_config.h) go through CallX64 in
# as_callfunc_x64_msvc_asm.asm, assembled by MASM (ml64). The ARM .asm (armasm syntax) and
# the GNU .S files are not for this toolchain.
if(MSVC)
  set_source_files_properties(
    sources/as_callfunc_arm_msvc.asm
    sources/as_callfunc_arm_gcc.S
    sources/as_callfunc_arm_xcode.S
    sources/as_callfunc_arm64_gcc.S
    sources/as_callfunc_arm64_xcode.S
    TARGET_DIRECTORY AngelScript PROPERTIES HEADER_FILE_ONLY ON)
  if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    set_source_files_properties(sources/as_callfunc_x64_msvc_asm.asm
      TARGET_DIRECTORY AngelScript PROPERTIES HEADER_FILE_ONLY ON)
  endif()
else()
  # AMFP-2026: GCC / Clang assemble the .S files; the MSVC .asm files are not theirs.
  set_source_files_properties(
    sources/as_callfunc_arm_msvc.asm
    sources/as_callfunc_x64_msvc_asm.asm
    TARGET_DIRECTORY AngelScript PROPERTIES HEADER_FILE_ONLY ON)
endif()
