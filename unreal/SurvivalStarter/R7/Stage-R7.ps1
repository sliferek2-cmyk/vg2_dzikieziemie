[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$Windows)
$ErrorActionPreference = 'Stop'
$Bin = Join-Path $Windows 'SurvivalStarter\Binaries\Win64'
if (-not (Test-Path -LiteralPath (Join-Path $Bin 'SurvivalStarter.exe') -PathType Leaf)) {
    throw 'Build the R7 Win64 project first.'
}
$Destination = Join-Path $Windows 'SurvivalStarter\Content\Bestiary100'
$Checks = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'models.sha256')
if ($Checks.Count -ne 100) { throw 'Incomplete model manifest.' }
$Verified = @()
foreach ($Index in 0..99) {
    $Name = 'B{0:D2}_{1:D2}.dzb' -f ([int][Math]::Floor($Index / 10) + 1),($Index % 10 + 1)
    $Asset = Join-Path $PSScriptRoot "Bestiary100\$Name"
    if ($Checks[$Index] -ne "$((Get-FileHash -LiteralPath $Asset -Algorithm SHA256).Hash)  $Name") {
        throw "Unexpected model contents for $Name"
    }
    $Verified += $Asset
}
New-Item -ItemType Directory -Force -Path $Destination | Out-Null
foreach ($Asset in $Verified) { Copy-Item -LiteralPath $Asset -Destination $Destination -Force }
foreach ($Name in 'Graj-100-R7.bat','Graj-100-R7-Lite.bat') {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $Name) -Destination $Windows -Force
}
Write-Output 'R7 ready with 100 models and two graphics profiles.'
