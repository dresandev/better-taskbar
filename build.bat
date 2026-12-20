@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS echo No se encontro Visual Studio Build Tools & exit /b 1
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist build mkdir build
if not exist dist mkdir dist

cl /nologo /std:c++20 /permissive- /W4 /O1 /GL /Gw /MT /EHsc /DUNICODE /DNDEBUG /DWIN32_LEAN_AND_MEAN /DNOMINMAX /Fobuild\ src\dll.cpp ^
  /link /DLL /LTCG /OPT:REF /OPT:ICF /DEF:src\dll.def /IMPLIB:build\dll.lib /OUT:dist\better-taskbar.dll ^
  user32.lib ole32.lib oleaut32.lib runtimeobject.lib dxguid.lib advapi32.lib || exit /b 1

cl /nologo /std:c++20 /W4 /O1 /GS- /DUNICODE /Fobuild\ src\main.cpp ^
  /link /NODEFAULTLIB /ENTRY:Start /SUBSYSTEM:WINDOWS /OUT:dist\better-taskbar.exe kernel32.lib user32.lib || exit /b 1

if not exist dist\config.ini copy config.ini dist\ >nul
echo Listo: dist\better-taskbar.exe
