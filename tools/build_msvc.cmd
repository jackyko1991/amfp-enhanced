@echo off
rem AMFP-2026: reproducible 32-bit Release build with VS2019 (v142) MSBuild.
rem Output: Game\redist\aamfp.exe  (rename to aamfp_2026.exe when staging/installing)
setlocal
set ROOT=%~dp0..
set MSBUILD="C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\MSBuild\Current\Bin\MSBuild.exe"
set PROPS=-p:Configuration=Release -p:Platform=Win32 -p:PlatformToolset=v142 -p:WindowsTargetPlatformVersion=10.0.19041.0 -p:PreBuildEventUseInBuild=false -m -nologo -v:m
rem FBX SDK 2012 is unavailable; the FBX mesh loader is compiled out (game assets use .dae/.msh).
set CL=-DHPL_NO_FBX

rem 1. Unpack prebuilt deps (32-bit Windows libs only) once.
if not exist "%ROOT%\HPL2\dependencies\include" (
  powershell -NoProfile -Command "Expand-Archive -Force '%ROOT%\HPL2\dependencies.zip' '%ROOT%\HPL2\dependencies'" || exit /b 1
)
rem 2. AngelScript 2.24.1: shipped .lib is VS2010 (_MSC_VER 1600) -> rebuild from bundled source.
if not exist "%ROOT%\HPL2\dependencies\lib\win32\angelscript.vs2010.lib.bak" (
  set CL=
  %MSBUILD% "%ROOT%\HPL2\dependencies\sources\angelscript\angelscript.vcxproj" %PROPS% || exit /b 1
  move "%ROOT%\HPL2\dependencies\lib\win32\angelscript.lib" "%ROOT%\HPL2\dependencies\lib\win32\angelscript.vs2010.lib.bak"
  copy /y "%ROOT%\HPL2\dependencies\lib\angelscript.lib" "%ROOT%\HPL2\dependencies\lib\win32\angelscript.lib"
  set CL=-DHPL_NO_FBX
)
rem 3. Rust staticlib (hpl-cjk-text) for the 32-bit exe.
cargo build --release --target i686-pc-windows-msvc -p hpl-cjk-text --manifest-path "%ROOT%\Cargo.toml" || exit /b 1
rem 4. Engine static lib, then game exe.
%MSBUILD% "%ROOT%\HPL2\core\_HPL2_2010.vcxproj" %PROPS% || exit /b 1
%MSBUILD% "%ROOT%\Game\src\game\Lux.vcxproj" %PROPS% || exit /b 1
echo Built: %ROOT%\Game\redist\aamfp.exe
