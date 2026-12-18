# Stable bootstrap. Only these four application scripts are release payloads.
$script:Payload=@('Installer-GUI.ps1','Installer-Core.ps1','Installer-Reports.ps1','Installer.ps1')
$script:Channel='https://raw.githubusercontent.com/sliferek2-cmyk/vg2_dzikieziemie/refs/heads/codex/ue59-avatar-outfit/unreal/installer-launcher'

# Accept canonical numeric versions and full digests only.
function Read-Release([string]$File) {
    $m=Get-Content -LiteralPath $File -Raw -Encoding UTF8 | ConvertFrom-Json
    if($m.version -cnotmatch '^[0-9]{1,5}\.[0-9]{1,5}\.[0-9]{1,5}$' -or ([version]$m.version).ToString() -cne $m.version){throw 'Invalid version'}
    foreach($n in $script:Payload){
        if($m.files.$n -isnot [string] -or $m.files.$n -cnotmatch '^[0-9a-f]{64}$'){throw 'Invalid digest'}
    }
    return $m
}

# Check all installed bytes before selection, including cached releases.
function Test-Release([string]$Root) {
    $m=Read-Release (Join-Path $Root 'release.json')
    foreach($n in $script:Payload){
        $path=Join-Path $Root $n
        if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $m.files.$n){throw "Hash mismatch: $n"}
        $tokens=$null;$errors=$null
        [void][System.Management.Automation.Language.Parser]::ParseFile($path,[ref]$tokens,[ref]$errors)
        if($errors.Count){throw "Parse error: $n"}
    }
    return [version]$m.version
}

# Download from the fixed repository over TLS. Never follow manifest URLs.
function Receive-ReleaseFile([string]$Name,[string]$Folder) {
    if($Name -notin $script:Payload -and $Name -ne 'release.json'){throw 'Unexpected file'}
    $path=Join-Path $Folder $Name
    Invoke-WebRequest -UseBasicParsing -Uri "$script:Channel/$Name" -OutFile $path -TimeoutSec 8 -MaximumRedirection 0 -ErrorAction Stop
    if((Get-Item -LiteralPath $path).Length -gt 2097152){throw 'File too large'}
}

# Stage on the same volume. A failed transfer cannot change the active folder.
function Install-Release([string]$Cache,[version]$Current) {
    $stage=Join-Path $Cache ([guid]::NewGuid().ToString('N'))
    [void][IO.Directory]::CreateDirectory($stage)
    try {
        Receive-ReleaseFile 'release.json' $stage
        $m=Read-Release (Join-Path $stage 'release.json')
        if([version]$m.version -le $Current){return}
        foreach($n in $script:Payload){Receive-ReleaseFile $n $stage}
        $v=Test-Release $stage
        $dest=Join-Path $Cache ("v$v-"+[guid]::NewGuid().ToString('N'))
        [IO.Directory]::Move($stage,$dest)
        return $dest
    } finally {
        if([IO.Directory]::Exists($stage)){[IO.Directory]::Delete($stage,$true)}
    }
}

# Select the newest intact release even without a connection.
function Resolve-Installer([string]$Root,[bool]$Online) {
    $best=$Root
    $v=Test-Release $Root
    $cache=Join-Path $Root 'Versions'
    if(Test-Path -LiteralPath $cache){
        foreach($d in @(Get-ChildItem -LiteralPath $cache -Directory -Filter 'v*' -ErrorAction SilentlyContinue)){
            try {
                $candidate=Test-Release $d.FullName
                if($candidate -gt $v){$v=$candidate;$best=$d.FullName}
            } catch {Write-Verbose 'Skipping invalid cache'}
        }
    }
    if($Online){
        try {
            [Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
            $next=Install-Release $cache $v
            if($next){return $next}
        } catch {Write-Verbose 'Using last verified release'}
    }
    return $best
}
