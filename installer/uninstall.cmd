@echo off
rem Avoid mixing PowerShell 7 modules with Windows PowerShell
set "PSModulePath="
cd /d "%TEMP%" & powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1" -Uninstall & pause & exit /b
