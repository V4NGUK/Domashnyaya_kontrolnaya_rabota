@echo off
setlocal
cd /d "%~dp0"
set "CMAKE="
set "VSROOT="
where cmake >nul 2>nul
if not errorlevel 1 (
    set "CMAKE=cmake"
) else (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
)
set "VSARGS=-latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64"
if not defined CMAKE for /f "delims=" %%V in ('"%VSWHERE%" %VSARGS% -property installationPath') do set "VSROOT=%%V"
if not defined CMAKE set "CMAKE=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not exist "%CMAKE%" if not "%CMAKE%"=="cmake" (
    echo CMake and Visual Studio C++ tools are required. 1>&2
    exit /b 1
)
"%CMAKE%" -S . -B build 1>&2
if errorlevel 1 exit /b 1
"%CMAKE%" --build build --config Release 1>&2
if errorlevel 1 exit /b 1
if "%~1"=="test" goto tests
set "APP=build\Release\config8.exe"
if not exist "%APP%" set "APP=build\config8.exe"
"%APP%" %*
exit /b %errorlevel%

:tests
if "%CMAKE%"=="cmake" (
    set "CTEST=ctest"
) else (
    for %%C in ("%CMAKE%") do set "CTEST=%%~dpCctest.exe"
)
"%CTEST%" --test-dir build -C Release --output-on-failure
exit /b %errorlevel%
