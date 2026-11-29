@echo off
rem AMFP-2026: build and run the standalone C++ unit tests in tests\cpp (32-bit, VS2019).
setlocal
set ROOT=%~dp0..
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
if not exist "%ROOT%\_buildlogs\tests" mkdir "%ROOT%\_buildlogs\tests"
set FAILED=0
for %%F in ("%ROOT%\tests\cpp\test_*.cpp") do (
  del /q "%ROOT%\_buildlogs\tests\%%~nF.exe" 2>nul
  cl /nologo /EHsc /W4 /O2 "%%F" /Fo"%ROOT%\_buildlogs\tests\\" /Fe"%ROOT%\_buildlogs\tests\%%~nF.exe" >"%ROOT%\_buildlogs\tests\%%~nF.log" || (type "%ROOT%\_buildlogs\tests\%%~nF.log" & set FAILED=1)
  if exist "%ROOT%\_buildlogs\tests\%%~nF.exe" "%ROOT%\_buildlogs\tests\%%~nF.exe" || set FAILED=1
)
exit /b %FAILED%
