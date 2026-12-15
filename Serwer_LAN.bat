@echo off
rem Launch the optional local multiplayer server if Node.js is installed.
cd /d "%~dp0"
where node >nul 2>nul
if errorlevel 1 (
  echo Zainstaluj Node.js 20 lub nowszy, aby uruchomic serwer LAN.
  pause
  exit /b 1
)
node server.js
pause
