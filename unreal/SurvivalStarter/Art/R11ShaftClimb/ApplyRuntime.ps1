<#
.SYNOPSIS
Opt-in install of full R11 climb prototype C++ sources to a disposable project.
.DESCRIPTION
Refuses different Character versions and conflicting lift/ladder files before
changing anything. Backs up both existing Character sources. Restores on copy error.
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
$Files=@('SurvivalCharacter.cpp','SurvivalCharacter.h','SurvivalMineLift.h','SurvivalMineLift.cpp','SurvivalMineLiftModel.h','SurvivalMineLadder.h','SurvivalMineLadder.cpp','SurvivalLadderModel.h')
$Base=@{
 'SurvivalCharacter.cpp'=@('dc2944e68396cd5102f9e6e7078f7c6dfc696dc83b08e437c90aa1cede335e0b','8b359bbc0eda82aa8939476e29d51b65991ddc27050627b37f6e98efa0407fa1')
 'SurvivalCharacter.h'=@('e743d53fe044543fe3870411b5f34a6c2d293b8507ec1f8a1cb46cd058bb710c')
}
foreach($Name in $Files){
    $From=Join-Path $Src $Name; $Target=Join-Path $Dest $Name
    if(-not(Test-Path -LiteralPath $From -PathType Leaf)){throw "Missing package file $Name"}
    if(Test-Path -LiteralPath $Target -PathType Leaf){
        $Current=Get-NormalizedHash $Target; $New=Get-NormalizedHash $From
        if($Current -ne $New -and (-not $Base.ContainsKey($Name) -or $Current -notin $Base[$Name])){throw "Existing different file: $Name"}
    } elseif($Base.ContainsKey($Name)){throw "Missing existing character file: $Name"}
}
$Backup=Join-Path $Root ('Saved\R11ClimbBackup\'+[Guid]::NewGuid().ToString())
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
