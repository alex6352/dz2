@echo off
setlocal
cd /d "%~dp0"
call build.cmd
if errorlevel 1 exit /b 1
if exist "build\bin\Release\hash_lab.exe" (
    "build\bin\Release\hash_lab.exe" results
) else (
    "build\bin\hash_lab.exe" results
)
exit /b %errorlevel%
