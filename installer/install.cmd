@echo off
rem Avoid mixing PowerShell 7 modules with Windows PowerShell
set "PSModulePath="
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1" & pause
