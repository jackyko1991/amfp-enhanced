@echo off
rem Builds the Rust staticlib for i686 and links it into a 32-bit MSVC test program.
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvarsall.bat" x86 >nul || exit /b 1
cd /d "%~dp0"
cargo test --quiet || exit /b 1
cargo build --release --target i686-pc-windows-msvc --quiet || exit /b 1
cl /nologo /EHsc /MD main.cpp target\i686-pc-windows-msvc\release\amfp_core_poc.lib ws2_32.lib userenv.lib ntdll.lib bcrypt.lib advapi32.lib /Fe:poc_x86.exe || exit /b 1
"%~dp0poc_x86.exe"
