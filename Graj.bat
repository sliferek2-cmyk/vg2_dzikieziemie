@echo off
setlocal
cd /d "%~dp0"
if exist "Dzikie-Ziemie\DzikieZiemie.exe" goto launch
echo Przygotowanie aplikacji Windows x64. Wymagany Python 3 i internet przy pierwszym uruchomieniu ze zrodel.
where py >nul 2>nul
if errorlevel 1 (
  python desktop\pack.py
) else (
  py -3 desktop\pack.py
)
if errorlevel 1 goto failed
tar -xf Dzikie-Ziemie-Windows-x64.zip
if errorlevel 1 goto failed
:launch
start "" "%~dp0Dzikie-Ziemie\DzikieZiemie.exe"
exit /b
:failed
echo Nie udalo sie przygotowac aplikacji. Sprawdz Python 3 i dostep do GitHub.
pause
exit /b 1
