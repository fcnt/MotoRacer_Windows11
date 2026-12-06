@echo off
setlocal
if "%~1"=="" goto prompt
"%~dp0python\python.exe" "%~dp0build.py" --prebuilt-dir "%~dp0prebuilt" %*
exit /b %errorlevel%

:prompt
"%~dp0python\python.exe" "%~dp0build.py" --prebuilt-dir "%~dp0prebuilt" --prompt
set "build_status=%errorlevel%"
pause
exit /b %build_status%
