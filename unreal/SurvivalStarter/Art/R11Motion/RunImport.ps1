<#
.SYNOPSIS
Imports the generated R11 motion kit into a disposable UE project copy.
.DESCRIPTION
Validates required files and checks the
UE import receipt. Does not update the installer or stable project.
#>
param(
  [Parameter(Mandatory=$true)][string]$Project,
  [string]$Kit = (Join-Path $PSScriptRoot 'kit'),
  [Parameter(Mandatory=$true)][string]$Engine,
  [switch]$ConfirmImport
)
$ErrorActionPreference = 'Stop'
if (-not $ConfirmImport) { throw 'Use -ConfirmImport only on a backup/test COPY of the project.' }
$Editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$Script = Join-Path $PSScriptRoot 'ImportMotion.py'
foreach ($Path in @($Editor,$Project,$Script,(Join-Path $Kit 'manifest.json'))) {
  if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { throw "Missing file: $Path" }
}
$env:R11_MOTION_KIT = (Resolve-Path -LiteralPath $Kit).Path
$Report = Join-Path $env:R11_MOTION_KIT 'UE_motion_import.json'
if (Test-Path -LiteralPath $Report) { throw 'Existing import report; use a fresh copy of the kit to prevent a false success.' }
$Project = (Resolve-Path -LiteralPath $Project).Path
$Log = Join-Path $env:R11_MOTION_KIT 'UE_motion_import.log'
& $Editor $Project '-run=pythonscript' "-script=$Script" '-unattended' '-nop4' '-nosound' "-abslog=$Log"
if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $Report -PathType Leaf)) {
  throw "UE import failed or incomplete. Check $Log; partial imports are intentionally preserved."
}
Get-Content -LiteralPath $Report
