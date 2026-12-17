@echo off
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0tests\Unit.ps1"
if errorlevel 1 goto failed
powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File "%~dp0Installer-GUI.ps1" -SelfTest
if errorlevel 1 goto failed
echo Tests completed. Real Unreal E2E is separate.
pause
exit /b 0
:failed
echo Tests failed.
pause
exit /b 1
