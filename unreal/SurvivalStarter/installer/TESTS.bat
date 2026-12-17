@echo off
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0tests\Unit.ps1"
set "INSTALLER_EXIT=%errorlevel%"
pause
exit /b %INSTALLER_EXIT%
