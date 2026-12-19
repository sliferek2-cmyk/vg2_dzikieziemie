<#
.SYNOPSIS
Installs experimental lift C++ files from the ZIP into a disposable test copy.
.DESCRIPTION
Checks exact prior Character source (normalized LF), rejects conflicting files,
backs up prior Character source, and does not compile or launch the editor.
#>
param([Parameter(Mandatory=$true)][string]$Project,[switch]$ConfirmTestCopy)
$ErrorActionPreference='Stop'
if(-not $ConfirmTestCopy){throw 'Use only on a separate project copy with -ConfirmTestCopy.'}
if(-not (Test-Path -LiteralPath $Project -PathType Leaf)){throw 'Missing .uproject'}
$Root=Split-Path (Resolve-Path -LiteralPath $Project).Path
$Dest=Join-Path $Root 'Source\SurvivalStarter'
$Src=Join-Path $PSScriptRoot 'Runtime'
$Character=Join-Path $Dest 'SurvivalCharacter.cpp'
function Get-NormalizedHash([string]$Path) {
    <# Hash UTF-8 text with normalized CRLF and optional final blank lines. #>
    $Text=[IO.File]::ReadAllText($Path).Replace("`r`n","`n").TrimEnd([char]10)+"`n"
    $Hash=[Security.Cryptography.SHA256]::Create()
    try {return [BitConverter]::ToString($Hash.ComputeHash([Text.Encoding]::UTF8.GetBytes($Text))).Replace('-','').ToLowerInvariant()}
    finally {$Hash.Dispose()}
}
$Expected='8b359bbc0eda82aa8939476e29d51b65991ddc27050627b37f6e98efa0407fa1'
$Files=@('SurvivalMineLift.h','SurvivalMineLift.cpp','SurvivalMineLiftModel.h','SurvivalCharacter.cpp')
foreach($Name in $Files){if(-not(Test-Path -LiteralPath (Join-Path $Src $Name) -PathType Leaf)){throw "Missing package file $Name"}}
$Current=Get-NormalizedHash $Character
$New=Get-NormalizedHash (Join-Path $Src 'SurvivalCharacter.cpp')
if($Current -ne $Expected -and $Current -ne $New){throw 'Character version mismatch. Apply GitHub patch manually on the matching base.'}
foreach($Name in $Files | Where-Object {$_ -ne 'SurvivalCharacter.cpp'}){
    $Target=Join-Path $Dest $Name
    if((Test-Path -LiteralPath $Target) -and (Get-NormalizedHash $Target) -ne (Get-NormalizedHash (Join-Path $Src $Name))){throw "Existing different file: $Name"}
}
$Backup=Join-Path $Root ('Saved\R11ShaftBackup\'+[Guid]::NewGuid().ToString())
New-Item -ItemType Directory -Path $Backup | Out-Null
Copy-Item -LiteralPath $Character -Destination $Backup
foreach($Name in $Files){Copy-Item -LiteralPath (Join-Path $Src $Name) -Destination (Join-Path $Dest $Name) -Force}
Write-Host "Experimental sources copied. Backup: $Backup. Compile project before import."
