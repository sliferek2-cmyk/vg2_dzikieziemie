@echo off
setlocal
cd /d "%~dp0"
set "SS_GUI_ROOT=%~dp0"
set "SS_LOGROOT=%LOCALAPPDATA%\SurvivalStarterInstaller\Startup"
if not defined LOCALAPPDATA set "SS_LOGROOT=%TEMP%\SurvivalStarterInstaller\Startup"
if not exist "%SS_LOGROOT%" mkdir "%SS_LOGROOT%"
if not exist "%SS_LOGROOT%" set "SS_LOGROOT=%TEMP%\SurvivalStarterInstaller\Startup"
if not exist "%SS_LOGROOT%" mkdir "%SS_LOGROOT%"
set "SS_GUI_STARTUP=%SS_LOGROOT%\startup-%RANDOM%-%RANDOM%.log"
> "%SS_GUI_STARTUP%" echo Startup %DATE% %TIME%
>> "%SS_GUI_STARTUP%" echo Folder: "%~dp0"
set "SS_POWERSHELL=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
if not exist "%SS_POWERSHELL%" (
  >> "%SS_GUI_STARTUP%" echo ERROR: Windows PowerShell not found
  goto fail
)
"%SS_POWERSHELL%" -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; foreach($name in @('Installer-GUI.ps1','Installer.ps1','Installer-Core.ps1')){$tokens=$null;$errors=$null;$file=Join-Path $env:SS_GUI_ROOT $name; if(-not(Test-Path -LiteralPath $file)){throw ('Missing: '+$file)}; [void][System.Management.Automation.Language.Parser]::ParseFile($file,[ref]$tokens,[ref]$errors); if($errors.Count){$errors | Format-List | Out-String | Write-Output; exit 1}}; Write-Output 'PowerShell syntax preflight OK'" >> "%SS_GUI_STARTUP%" 2>&1
if errorlevel 1 goto fail
"%SS_POWERSHELL%" -NoProfile -STA -ExecutionPolicy Bypass -File "%~dp0Installer-GUI.ps1" %* >> "%SS_GUI_STARTUP%" 2>&1
set "SS_EXIT=%errorlevel%"
>> "%SS_GUI_STARTUP%" echo GUI exit code: %SS_EXIT%
if not "%SS_EXIT%"=="0" goto fail
exit /b 0
:fail
echo Installer startup failed. See log:
echo "%SS_GUI_STARTUP%"
type "%SS_GUI_STARTUP%"
pause
exit /b 1
