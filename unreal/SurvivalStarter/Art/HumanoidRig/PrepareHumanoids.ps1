<#
.SYNOPSIS
Build an opt-in, versioned rig bundle from the existing game's embedded avatar
source. Does not change the installer or replace existing game assets.
.DESCRIPTION
Uses the specified Blender executable, validates every FBX via Blender E2E,
and can separately import into an existing Unreal project with explicit consent.
Windows execution must be verified on a runner; this is a test candidate.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Project,
    [string]$Blender = 'D:\Program Files\Blender Foundation\Blender 5.3\blender.exe',
    [string]$UnrealRoot = 'D:\EPIC\UE_5.9',
    [switch]$ImportToUnreal
)
$ErrorActionPreference = 'Stop'
# Reject paths that do not identify the expected project or binaries.
$Project = (Resolve-Path -LiteralPath $Project).Path
if (!(Test-Path -LiteralPath $Blender -PathType Leaf)) { throw "Blender executable not found: $Blender" }
$projectDir = Split-Path -Parent $Project
$source = Join-Path $projectDir 'Source\SurvivalStarter'
if (!(Test-Path -LiteralPath (Join-Path $source 'SurvivalAvatarFemale.inl'))) { throw 'Embedded character source missing.' }
# Generate a fresh output directory so no prior bundle is overwritten.
$stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss') + '-' + [Guid]::NewGuid().ToString('N').Substring(0,8)
$out = Join-Path $projectDir ("Saved\HumanoidRig\" + $stamp)
New-Item -ItemType Directory -Path $out | Out-Null
& $Blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python (Join-Path $PSScriptRoot 'build_rig.py') -- --source $source --output $out 2>&1 | Tee-Object -FilePath (Join-Path $out 'Build.log')
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath (Join-Path $out 'manifest.json'))) { throw 'Blender generation failed; inspect Build.log.' }
& $Blender --background (Join-Path $out 'Humanoids.blend') --disable-autoexec --python-exit-code 1 --python (Join-Path $PSScriptRoot 'blender_e2e.py') 2>&1 | Tee-Object -FilePath (Join-Path $out 'E2E.log')
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath (Join-Path $out 'E2E.json'))) { throw 'Blender E2E failed; inspect E2E.log.' }
if ($ImportToUnreal) {
    $editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    if (!(Test-Path -LiteralPath $editor -PathType Leaf)) { throw 'Unreal Editor commandlet missing.' }
    # The project must not be open while importing to avoid concurrent package writes.
    if (Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue) { throw 'Close Unreal Editor before importing.' }
    $env:DZ_HUMANOID_ROOT = $out
    try {
        & $editor $Project -run=pythonscript "-script=$(Join-Path $PSScriptRoot 'ImportHumanoids.py')" -AllowCommandletRendering -unattended -nop4 -nosplash -stdout -FullStdOutLogOutput "-abslog=$(Join-Path $out 'UnrealImport.log')"
        if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath (Join-Path $projectDir 'Saved\HumanoidImport.json'))) { throw 'Unreal import failed; inspect UnrealImport.log.' }
    } finally { Remove-Item Env:DZ_HUMANOID_ROOT -ErrorAction SilentlyContinue }
}
Write-Host "Generated rig bundle and QA report: $out"
