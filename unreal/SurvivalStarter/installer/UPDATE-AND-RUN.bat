@echo off
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Installer.ps1" -Mode Update %*
set "INSTALLER_EXIT=%errorlevel%"
pause
exit /b %INSTALLER_EXIT%
