# Isolated update tests. No network calls, real installer launches or game changes.
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
. (Join-Path $root 'Update.ps1')
$temp=Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString('N'))
$local=Join-Path $temp 'local'
$remote=Join-Path $temp 'remote'
try {
    foreach($d in @($local,$remote)){
        [void][IO.Directory]::CreateDirectory($d)
        foreach($n in ($script:Payload+@('release.json'))){Copy-Item -LiteralPath (Join-Path $root $n) -Destination $d}
    }
    $base=Test-Release $local
    $manifest=Join-Path $remote 'release.json'
    $m=Read-Release $manifest
    if([version]$m.version -ne $base){throw 'read'}
    try {Receive-ReleaseFile '../other' $local;throw 'unsafe'} catch {if($_.Exception.Message -ne 'Unexpected file'){throw}}
    # Simulate the publisher and a broken connection without calling GitHub.
    function Receive-ReleaseFile([string]$Name,[string]$Folder){
        if($Name -eq $script:fail){throw 'interrupted'}
        Copy-Item -LiteralPath (Join-Path $remote $Name) -Destination $Folder
    }
    $script:fail=''
    if((Resolve-Installer $local $true) -ne $local){throw 'same release'}
    $m.version='99.0.0'
    $m | ConvertTo-Json | Set-Content -LiteralPath $manifest -Encoding UTF8
    $script:fail='Installer.ps1'
    if((Resolve-Installer $local $true) -ne $local){throw 'partial update'}
    $script:fail=''
    $file=Join-Path $remote 'Installer.ps1'
    Add-Content -LiteralPath $file -Value '# damaged'
    if((Resolve-Installer $local $true) -ne $local){throw 'bad digest'}
    Copy-Item -LiteralPath (Join-Path $local 'Installer.ps1') -Destination $file -Force
    $next=Install-Release (Join-Path $local 'Versions') $base
    if((Test-Release $next) -ne [version]'99.0.0'){throw 'upgrade'}
    if((Resolve-Installer $local $false) -ne $next){throw 'offline'}
    Copy-Item -LiteralPath (Join-Path $local 'release.json') -Destination $manifest -Force
    if((Resolve-Installer $local $true) -ne $next){throw 'downgrade'}
    Add-Content -LiteralPath (Join-Path $next 'Installer.ps1') -Value '# damaged'
    if((Resolve-Installer $local $false) -ne $local){throw 'fallback'}
    'PASS self-update'
} finally {Remove-Item -LiteralPath $temp -Recurse -Force}
