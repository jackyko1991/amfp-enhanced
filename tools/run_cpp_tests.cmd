@echo off
rem AMFP-2026: build and run the standalone C++ unit tests in tests\cpp (32-bit, VS2019).
rem Every test links the i686 hpl-cjk-text staticlib with the exe's CRT (/MD).
setlocal
set ROOT=%~dp0..
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
if not exist "%ROOT%\_buildlogs\tests" mkdir "%ROOT%\_buildlogs\tests"
cargo build --release --target i686-pc-windows-msvc -p hpl-cjk-text --manifest-path "%ROOT%\Cargo.toml" -q || exit /b 1
set RUSTLIB="%ROOT%\target\i686-pc-windows-msvc\release\hpl_cjk_text.lib" ws2_32.lib userenv.lib ntdll.lib bcrypt.lib advapi32.lib
set FAILED=0
for %%F in ("%ROOT%\tests\cpp\test_*.cpp") do (
  del /q "%ROOT%\_buildlogs\tests\%%~nF.exe" 2>nul
  cl /nologo /EHsc /W4 /O2 /MD "%%F" /Fo"%ROOT%\_buildlogs\tests\\" /Fe"%ROOT%\_buildlogs\tests\%%~nF.exe" /link %RUSTLIB% >"%ROOT%\_buildlogs\tests\%%~nF.log" || (type "%ROOT%\_buildlogs\tests\%%~nF.log" & set FAILED=1)
  if exist "%ROOT%\_buildlogs\tests\%%~nF.exe" "%ROOT%\_buildlogs\tests\%%~nF.exe" || set FAILED=1
)
exit /b %FAILED%
