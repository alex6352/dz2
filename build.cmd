@echo off
setlocal
cd /d "%~dp0"
set "CMAKE_BIN=cmake.exe"
where cmake.exe >nul 2>nul
if not errorlevel 1 goto configure
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT goto missing
set "CMAKE_BIN=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not exist "%CMAKE_BIN%" goto missing
:configure
"%CMAKE_BIN%" -S . -B build
if errorlevel 1 exit /b 1
"%CMAKE_BIN%" --build build --config Release
exit /b %errorlevel%
:missing
echo CMake was not found. Install CMake or the Visual Studio CMake component.
exit /b 1
