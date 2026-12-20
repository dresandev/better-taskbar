@echo off
rem Evita mezclar modulos de PowerShell 7 con Windows PowerShell
set "PSModulePath="
cd /d "%TEMP%" & powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1" -Uninstall & pause & exit /b
