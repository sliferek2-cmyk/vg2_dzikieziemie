<#
.SYNOPSIS
Opt-in runtime update of exactly seven files on a disposable #100 project copy.
.DESCRIPTION
Verifies exact Git blob identity (normalizing CRLF), backs up all files before
writing, and rolls back if any copy fails. Does not compile or update stable.
#>
param([Parameter(Mandatory=$true)][string]$Project,[switch]$ConfirmTestCopy)
$ErrorActionPreference='Stop'
if(-not $ConfirmTestCopy){throw 'Use only on a disposable project copy.'}
if(-not (Test-Path -LiteralPath $Project -PathType Leaf)){throw 'Missing .uproject'}
$dest=Join-Path (Split-Path (Resolve-Path -LiteralPath $Project)) 'Source\SurvivalStarter'
$baseline=@{
'SurvivalLadderModel.h'='a1c9fb64c099646a00e149e9f6e5c61aff74efd7'
'SurvivalMineLadder.h'='1be1f5757630c471392c2ce03b157b222921c516'
'SurvivalMineLadder.cpp'='f8ed50642040f98896dc0fdb9dde40789edf14c6'
'SurvivalMineLiftModel.h'='3d54d4b99b9cb3d243a7763d9d69d1b90571a16a'
'SurvivalMineLift.h'='cdf70323c1ad0e7d8d4334029b04f13348b3a96f'
'SurvivalMineLift.cpp'='ce0c45ef2efd1cd214fa89cf7e6abd78fbcc398d'
'SurvivalMineMotionModel.h'='c3b8e5a4831e0a0f01ddd184bcb2b0764062901e'
}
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
$backup=Join-Path (Split-Path (Resolve-Path -LiteralPath $Project)) ('Saved\R11LowerBackup-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $backup | Out-Null
foreach($n in $baseline.Keys){Copy-Item -LiteralPath (Join-Path $dest $n) -Destination (Join-Path $backup $n)}
try { foreach($n in $baseline.Keys){Copy-Item -LiteralPath (Join-Path $src $n) -Destination (Join-Path $dest $n) -Force} }
catch { foreach($n in $baseline.Keys){Copy-Item -LiteralPath (Join-Path $backup $n) -Destination (Join-Path $dest $n) -Force};throw }
Write-Host "Updated 7 runtime files. Backup: $backup. Compile using UBT before opening map."
