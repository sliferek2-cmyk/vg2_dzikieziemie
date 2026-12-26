[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [string]$Archive = (Join-Path $PSScriptRoot 'Saved\Krajobrazy-R7'),
    [switch]$Tests
)
$ErrorActionPreference = 'Stop'
$Output = [IO.Path]::GetFullPath($Archive)
& (Join-Path $PSScriptRoot 'Build-Demo8.ps1') -EngineRoot $EngineRoot -Archive $Output -Tests:$Tests
& (Join-Path $PSScriptRoot 'R7\Stage-R7.ps1') -Windows (Join-Path $Output 'Windows')
