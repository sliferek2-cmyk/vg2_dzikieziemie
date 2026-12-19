<#
.SYNOPSIS
Opt-in update of exact #101 Character files and three new exploration files.
.DESCRIPTION
Checks previous Git blob hashes and absence of conflicting new files before
backing up and replacing. Rolls back on copy failure. No stable update.
#>
param([Parameter(Mandatory=$true)][string]$Project,[switch]$ConfirmTestCopy)
$ErrorActionPreference='Stop'
if(-not $ConfirmTestCopy){throw 'Use only on a disposable project copy.'}
if(-not (Test-Path -LiteralPath $Project -PathType Leaf)){throw 'Missing .uproject'}
$dest=Join-Path (Split-Path (Resolve-Path -LiteralPath $Project)) 'Source\SurvivalStarter'
$baseline=@{'SurvivalCharacter.cpp'='1921580f97e418c7f9224e52ffa7cad3fb1a65de';'SurvivalCharacter.h'='673d86a1b6a56d9aba7de1242b9bc39546b2e5b3'}
$new=@('SurvivalMineExplorationModel.h','SurvivalMineExploration.h','SurvivalMineExploration.cpp')
function Get-GitBlobHash([string]$File){
    <# Canonical Git object digest without requiring Git CLI. #>
    $utf8=New-Object System.Text.UTF8Encoding($false)
    $bytes=$utf8.GetBytes(([IO.File]::ReadAllText($File)).Replace("`r`n","`n"))
    $header=$utf8.GetBytes("blob $($bytes.Length)`0")
    $sha=[Security.Cryptography.SHA1]::Create()
    try { return ([BitConverter]::ToString($sha.ComputeHash([byte[]]($header+$bytes)))).Replace('-','').ToLowerInvariant() } finally { $sha.Dispose() }
}
$src=Join-Path $PSScriptRoot 'Runtime'
foreach($n in $baseline.Keys){
    $a=Join-Path $src $n;$b=Join-Path $dest $n
    if(-not(Test-Path -LiteralPath $a -PathType Leaf) -or -not(Test-Path -LiteralPath $b -PathType Leaf)){throw "Missing $n"}
    if((Get-GitBlobHash $b) -ne $baseline[$n]){throw "Unexpected version of $n; no files changed"}
}
foreach($n in $new){
    if(-not(Test-Path -LiteralPath (Join-Path $src $n) -PathType Leaf)){throw "Missing source $n"}
    if(Test-Path -LiteralPath (Join-Path $dest $n)){throw "Existing $n; no overwrite"}
}
$backup=Join-Path (Split-Path (Resolve-Path -LiteralPath $Project)) ('Saved\R11SecretBackup-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $backup | Out-Null
foreach($n in $baseline.Keys){Copy-Item -LiteralPath (Join-Path $dest $n) -Destination (Join-Path $backup $n)}
try {
    foreach($n in $baseline.Keys){Copy-Item -LiteralPath (Join-Path $src $n) -Destination (Join-Path $dest $n) -Force}
    foreach($n in $new){Copy-Item -LiteralPath (Join-Path $src $n) -Destination (Join-Path $dest $n)}
}
catch {
    foreach($n in $baseline.Keys){Copy-Item -LiteralPath (Join-Path $backup $n) -Destination (Join-Path $dest $n) -Force}
    foreach($n in $new){$p=Join-Path $dest $n;if(Test-Path -LiteralPath $p){Remove-Item -LiteralPath $p -Force}}
    throw
}
Write-Host "Updated 5 files. Backup: $backup. Compile using UBT before opening map."
