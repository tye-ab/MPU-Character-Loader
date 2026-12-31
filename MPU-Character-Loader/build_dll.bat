@echo off
rem Builds build\CharacterLoader.dll. Needs Visual Studio's C++ build tools.
setlocal
cd /d "%~dp0"
if not exist build mkdir build
set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSW%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (echo Visual Studio's C++ tools were not found & exit /b 1)
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c11 /O2 /W3 /MT /LD src\loader.c /Fo:build\loader.obj /Fe:build\CharacterLoader.dll /link /NOIMPLIB /NOEXP
