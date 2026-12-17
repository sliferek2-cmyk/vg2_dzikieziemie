# Real Windows end-to-end run. Requires a disposable project copy, internet and UE 5.9.
# The installer asks for confirmation, makes a backup, updates, builds and launches.
param(
    [Parameter(Mandatory=$true)][string]$DisposableProjectPath,
    [string]$EnginePath='D:\EPIC\UE_5.9'
)
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath($DisposableProjectPath)
if ((Split-Path $root -Leaf) -notlike 'UE-Installer-E2E-*') {throw 'Use a separate folder named UE-Installer-E2E-*'}
if (-not (Test-Path -LiteralPath (Join-Path $root 'SurvivalStarter.uproject'))) {throw 'Copy an existing project into the disposable folder first'}
& powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\..\Installer.ps1" -Mode Update -ProjectPath $root -EnginePath $EnginePath
if ($LASTEXITCODE -ne 0) {throw "Real installer E2E failed: $LASTEXITCODE"}
if (-not (Test-Path -LiteralPath (Join-Path $root 'Binaries\Win64\UnrealEditor-SurvivalStarter.dll'))) {throw 'Editor module missing'}
Write-Host 'Installer returned success and module exists; visually verify editor launch and gameplay, and test restore copy separately.'
