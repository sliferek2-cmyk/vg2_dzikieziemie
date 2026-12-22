<#
.SYNOPSIS
Opt-in install of R11 climb motion patch C++ sources to a disposable project.
.DESCRIPTION
Refuses different Character versions and conflicting lift/ladder files before
changing anything. Backs up existing runtime sources. Restores on copy error.
#>
param([Parameter(Mandatory=$true)][string]$Project,[switch]$ConfirmTestCopy)
$ErrorActionPreference='Stop'
if(-not $ConfirmTestCopy){throw 'Use only on a separate project copy with -ConfirmTestCopy.'}
if(-not(Test-Path -LiteralPath $Project -PathType Leaf)){throw 'Missing .uproject'}
$Root=Split-Path (Resolve-Path -LiteralPath $Project).Path
$Dest=Join-Path $Root 'Source\SurvivalStarter'
$Src=Join-Path $PSScriptRoot 'Runtime'
function Get-NormalizedHash([string]$Path) {
    <# Hash UTF-8 source after normalizing line endings and terminal blank lines. #>
    $Text=[IO.File]::ReadAllText($Path).Replace("`r`n","`n").TrimEnd([char]10)+"`n"
    $Hash=[Security.Cryptography.SHA256]::Create()
    try {return [BitConverter]::ToString($Hash.ComputeHash([Text.Encoding]::UTF8.GetBytes($Text))).Replace('-','').ToLowerInvariant()}
    finally {$Hash.Dispose()}
}
$Files=@('SurvivalCharacter.cpp','SurvivalCharacter.h','SurvivalMineLift.cpp','SurvivalMineLift.h','SurvivalMineMotionModel.h')
$Base=@{
 'SurvivalCharacter.cpp'=@('628c9e5087b7f15345f230cb0fcc55c1c604c6b614952d19aded22e483be50ef')
 'SurvivalCharacter.h'=@('5592c5117115c46652c00b7427dad11b8f154ba5d7b949abcda802f72f9b7529')
 'SurvivalMineLift.cpp'=@('ccbbb7470168fda7362d041ea97e6a723237555f97bad092101cd7f5555a5e7d')
 'SurvivalMineLift.h'=@('3f6cb09c5cfa13aaf7705e9b57f4af4cf18a44a377e44d48b698beafe3f58a18')
}
foreach($Name in $Files){
    $From=Join-Path $Src $Name; $Target=Join-Path $Dest $Name
    if(-not(Test-Path -LiteralPath $From -PathType Leaf)){throw "Missing package file $Name"}
    if(Test-Path -LiteralPath $Target -PathType Leaf){
        $Current=Get-NormalizedHash $Target; $New=Get-NormalizedHash $From
        if($Current -ne $New -and (-not $Base.ContainsKey($Name) -or $Current -notin $Base[$Name])){throw "Existing different file: $Name"}
    } elseif($Base.ContainsKey($Name)){throw "Missing existing character file: $Name"}
}
$Backup=Join-Path $Root ('Saved\R11MotionBackup\'+[Guid]::NewGuid().ToString())
New-Item -ItemType Directory -Path $Backup | Out-Null
$Existing=@();$Created=@()
foreach($Name in $Files){
    $Target=Join-Path $Dest $Name
    if(Test-Path -LiteralPath $Target){Copy-Item -LiteralPath $Target -Destination $Backup;$Existing+=$Name}
    else {$Created+=$Name}
}
try{
    foreach($Name in $Files){Copy-Item -LiteralPath (Join-Path $Src $Name) -Destination (Join-Path $Dest $Name) -Force}
} catch {
    foreach($Name in $Existing){Copy-Item -LiteralPath (Join-Path $Backup $Name) -Destination (Join-Path $Dest $Name) -Force}
    foreach($Name in $Created){$Target=Join-Path $Dest $Name;if(Test-Path -LiteralPath $Target){Remove-Item -LiteralPath $Target}}
    throw
}
Write-Host "Experimental sources copied. Backup: $Backup. Compile project before import."
