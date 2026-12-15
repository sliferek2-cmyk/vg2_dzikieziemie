@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not exist "resources\app\package.json" goto unpack
if exist "DzikieZiemie.exe" goto launch
echo Dzikie Ziemie - pierwsze uruchomienie. Pobieranie Electron 45.7.0 (ok. 152 MB)...
set "ARCHIVE=electron-v45.7.0-win32-x64.zip"
set "EXPECTED=911cf1d9f6f0af55971f53a3e316b5c22706eaba6c54095f976446932c3cfd82"
if not exist "%ARCHIVE%" (
  curl.exe --fail --location --retry 2 --output "%ARCHIVE%.part" "https://github.com/electron/electron/releases/download/v45.7.0/%ARCHIVE%"
  if errorlevel 1 goto failed
  move /Y "%ARCHIVE%.part" "%ARCHIVE%" >nul
  if errorlevel 1 goto failed
)
echo Sprawdzanie sumy SHA-256...
powershell.exe -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; if ((Get-FileHash -LiteralPath $env:ARCHIVE -Algorithm SHA256).Hash -ne $env:EXPECTED) { exit 1 }"
if errorlevel 1 goto invalid
echo Rozpakowywanie gry...
tar.exe -xf "%ARCHIVE%"
if errorlevel 1 goto failed
ren "electron.exe" "DzikieZiemie.exe"
if errorlevel 1 goto failed
:launch
start "" "%~dp0DzikieZiemie.exe"
exit /b
:unpack
echo Najpierw rozpakuj caly ZIP do wlasnego folderu, a potem uruchom Start.bat.
goto end
:invalid
echo Nie mozna potwierdzic sumy kontrolnej. Sprawdz plik %ARCHIVE% i pobierz go ponownie.
goto end
:failed
echo Sprawdz dostep do GitHub, wolne miejsce i prawo zapisu w katalogu gry.
:end
pause
exit /b 1
