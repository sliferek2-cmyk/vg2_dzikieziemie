# Windows PowerShell 5.1+; reusable operations, no side effects on import.
$script:Repository='sliferek2-cmyk/vg2_dzikieziemie'
$script:Branch='codex/ue59-avatar-outfit'
$script:RemoteRoot='unreal/SurvivalStarter'
$script:GitApi='https://api.github.com/repos/'+$script:Repository
$script:BundledRoot=Join-Path $PSScriptRoot 'OfflineRelease'
$script:BundledCommit='b657f1e4c98fc9fad968fc33c24ab33f002b21f2'
$script:BundledManifestSha256='24b0fa5dc5317d5a6d00025edc50b8497ad2c7937d9070b0b1021f048e25fed4'

# Convert a bounded work counter to a weighted stage. Only GUI completion may show 100.
function Get-StagePercent([int]$Low,[int]$High,[int]$Done,[int]$Total) {
    if($Total -le 0) {return $Low}
    $n=[Math]::Min($Total,[Math]::Max(0,$Done))
    return [int][Math]::Floor($Low+($High-$Low)*[double]$n/$Total)
}

# Isolate telemetry from the transaction. A locked report never aborts a backup or build.
function Send-Stage([int]$Percent,[string]$Caption) {
    if(-not $script:StageFile -or $Percent -lt 0 -or $Percent -gt 99) {return}
    try {
        Add-Content -LiteralPath $script:StageFile -Value "$Percent|$Caption" -Encoding UTF8 -ErrorAction Stop
    } catch {return}
}

# UBT reports completed actions as [n/m]. Ignore timestamps and unrelated compiler text.
function Send-BuildStage([string]$Line) {
    if($Line -match '^\s*\[\s*(\d{1,7})\s*/\s*(\d{1,7})\s*\]') {
        $done=[int]$Matches[1];$total=[int]$Matches[2]
        if($total -gt 0 -and $done -le $total) {
            Send-Stage (Get-StagePercent $script:BuildStart 81 $done $total) "Kompilacja C++  •  $done / $total"
        }
    }
}

# Log a message to the current run log (when initialized).
function Log-Message([string]$Message) {
    $line="$(Get-Date -Format o) $Message"
    Write-Host $line
    if ($script:LogFile) { Add-Content -LiteralPath $script:LogFile -Value $line -Encoding UTF8 }
}

# Allow only source, input/config, project descriptor, README and portable tests.
function Test-ManagedPath([string]$Path) {
    if (-not $Path -or $Path.Length -gt 220 -or $Path -notmatch '^[A-Za-z0-9._/-]+$') {return $false}
    foreach ($part in $Path.Split('/')) {
        if (-not $part -or $part -in @('.','..') -or $part.EndsWith('.') -or $part -match '^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(\.|$)') {return $false}
    }
    return ($Path -ceq 'SurvivalStarter.uproject' -or $Path -ceq 'README.md' -or
        $Path -cmatch '^Source/(?:[A-Za-z0-9_-]+/)*[A-Za-z0-9_.-]+\.(cpp|h|inl|cs)$' -or
        $Path -cmatch '^Config/[A-Za-z0-9_.-]+\.ini$' -or
        $Path -cmatch '^Art/(GenerateTextures|ImportSurvivalArt|TestTextures|EquipmentLibrary)\.py$' -or
        $Path -cmatch '^tests/portable/[A-Za-z0-9_.-]+\.cpp$')
}

# Resolve an allowed relative path without allowing escapes or alternate streams.
function Get-ManagedFile([string]$Root,[string]$Relative) {
    if (-not (Test-ManagedPath $Relative)) {throw "Unsafe managed path: $Relative"}
    $base=[IO.Path]::GetFullPath($Root).TrimEnd('\')+'\'
    $full=[IO.Path]::GetFullPath((Join-Path $base $Relative.Replace('/','\')))
    if (-not $full.StartsWith($base,[StringComparison]::OrdinalIgnoreCase)) {throw "Path escape: $Relative"}
    return $full
}

# Reject reparse points (links/junctions), including existing ancestors.
function Assert-PlainPath([string]$Path) {
    $full=[IO.Path]::GetFullPath($Path)
    while ($full) {
        if (Test-Path -LiteralPath $full) {
            $item=Get-Item -LiteralPath $full -Force
            if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {throw "Reparse point not supported: $full"}
        }
        $parent=[IO.Path]::GetDirectoryName($full)
        if (-not $parent -or $parent -eq $full) {break}
        $full=$parent
    }
}

# Walk included directories without following links; skip only explicitly excluded root caches.
function Assert-PlainTree([string]$Root,[string[]]$Excluded=@()) {
    Assert-PlainPath $Root
    if (-not (Test-Path -LiteralPath $Root -PathType Container)) {throw "Directory not found: $Root"}
    $pending=New-Object 'System.Collections.Generic.Stack[string]'
    $pending.Push($Root)
    while ($pending.Count -gt 0) {
        foreach ($item in Get-ChildItem -LiteralPath ($pending.Pop()) -Force) {
            if ($Excluded -contains $item.FullName) {continue}
            if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {throw "Backup refuses links/junctions: $($item.FullName)"}
            if ($item.PSIsContainer) {$pending.Push($item.FullName)}
        }
    }
}

# Compute Git blob identity, SHA1("blob " + byte count + NUL + raw bytes), not plain file SHA1.
function Get-GitBlobSha([string]$Path) {
    $bytes=[IO.File]::ReadAllBytes($Path)
    $prefix=[Text.Encoding]::ASCII.GetBytes("blob $($bytes.LongLength)"+[char]0)
    $stream=New-Object IO.MemoryStream
    $sha=[Security.Cryptography.SHA1]::Create()
    try {
        $stream.Write($prefix,0,$prefix.Length)
        $stream.Write($bytes,0,$bytes.Length)
        $stream.Position=0
        return ([BitConverter]::ToString($sha.ComputeHash($stream))).Replace('-','').ToLowerInvariant()
    } finally {$stream.Dispose();$sha.Dispose()}
}

# Verify the commit/tree/blob identifier shape before interpolating in a URL.
function Assert-GitSha([string]$Sha) {
    if ($Sha -cnotmatch '^[0-9a-f]{40}$') {throw 'Invalid Git SHA'}
}

# Retrieve JSON from the fixed GitHub API, with TLS and no credential collection.
function Get-GitJson([string]$Suffix) {
    [Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
    return Invoke-RestMethod -Uri ($script:GitApi+$Suffix) -Headers @{'User-Agent'='SurvivalStarter-Installer/2.5.0';'Accept'='application/vnd.github+json'} -TimeoutSec 60
}

# Resolve a pinned commit then descend to only the SurvivalStarter subtree.
function Get-OnlineRemotePlan([string]$PinnedCommit='') {
    $ref=$script:Branch
    if ($PinnedCommit) {Assert-GitSha $PinnedCommit; $ref=$PinnedCommit}
    $commit=Get-GitJson ('/commits/'+[Uri]::EscapeDataString($ref))
    if ($PinnedCommit -and $commit.sha -cne $PinnedCommit) {throw 'Pinned commit mismatch'}
    Assert-GitSha $commit.sha; Assert-GitSha $commit.commit.tree.sha
    $treeSha=$commit.commit.tree.sha
    foreach ($part in $script:RemoteRoot.Split('/')) {
        $tree=Get-GitJson ('/git/trees/'+$treeSha)
        if ($tree.truncated) {throw 'Git tree truncated'}
        $entry=@($tree.tree | Where-Object {$_.path -ceq $part -and $_.type -eq 'tree'})
        if ($entry.Count -ne 1) {throw "Repository subtree missing: $part"}
        $treeSha=$entry[0].sha; Assert-GitSha $treeSha
    }
    $tree=Get-GitJson ('/git/trees/'+$treeSha+'?recursive=1')
    if ($tree.truncated) {throw 'Project tree truncated'}
    $files=@(Select-RemoteFiles @($tree.tree))
    if (-not ($files.Path -ccontains 'SurvivalStarter.uproject') -or -not ($files.Path -ccontains 'Source/SurvivalStarter/SurvivalStarter.Build.cs')) {throw 'Incomplete project tree'}
    [pscustomobject]@{Commit=$commit.sha;Files=$files;Source='Online'}
}

# Filter tree entries, rejecting case collisions and non-regular managed files.
function Select-RemoteFiles($Entries) {
    $seen=@{}; $total=0L
    foreach ($entry in $Entries) {
        if ($entry.type -eq 'tree') {continue}
        if (-not (Test-ManagedPath $entry.path)) {continue}
        if ($entry.type -ne 'blob' -or $entry.mode -notin @('100644','100755')) {throw "Non-regular managed file: $($entry.path)"}
        Assert-GitSha $entry.sha
        if ($seen.ContainsKey($entry.path)) {throw "Duplicate path: $($entry.path)"}
        $seen[$entry.path]=$true
        if ($null -eq $entry.size -or $entry.size -lt 0 -or $entry.size -gt 4194304) {throw "File size limit: $($entry.path)"}
        $total+=[long]$entry.size
        if ($seen.Count -gt 500 -or $total -gt 52428800) {throw 'Project download size limit exceeded'}
        [pscustomobject]@{Path=$entry.path;Sha=$entry.sha;Size=[long]$entry.size}
    }
}

# Read HTTP status safely from PowerShell's web exception; no credentials or response body logged.
function Get-HttpStatus($ErrorRecord) {
    $response=$ErrorRecord.Exception.Response
    if ($null -eq $response -or $null -eq $response.StatusCode) {return 0}
    return [int]$response.StatusCode
}

# A bundled release may be used only for the exact embedded commit, never to substitute
# an older commit for an already-approved newer revision.
function Get-BundledPlan([string]$PinnedCommit='') {
    if ($PinnedCommit -and $PinnedCommit -cne $script:BundledCommit) {
        throw 'GitHub unavailable and approved commit is not bundled. Retry later; no update applied.'
    }
    $path=Join-Path $script:BundledRoot 'manifest.json'
    Assert-PlainPath $path
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() -cne $script:BundledManifestSha256) {throw 'Bundled manifest SHA256 mismatch'}
    $manifest=Get-Content -LiteralPath $path -Raw | ConvertFrom-Json
    if ($manifest.commit -cne $script:BundledCommit) {throw 'Bundled manifest commit mismatch'}
    $files=@(Select-RemoteFiles @($manifest.files))
    if ($files.Count -ne 65 -or -not ($files.Path -ccontains 'SurvivalStarter.uproject') -or -not ($files.Path -ccontains 'Source/SurvivalStarter/SurvivalStarter.Build.cs')) {throw 'Incomplete bundled manifest'}
    Log-Message "OFFLINE: packaged GitHub snapshot $($manifest.commit); latest branch revision cannot be checked."
    return [pscustomobject]@{Commit=$manifest.commit;Files=$files;Source='Offline'}
}

# Prefer live GitHub, with clearly logged offline fallback on HTTP 403/429.
# The same approved commit and plan token are required in either transport.
function Get-RemotePlan([string]$PinnedCommit='',[switch]$Offline) {
    if ($PinnedCommit) {Assert-GitSha $PinnedCommit}
    if ($Offline) {return Get-BundledPlan $PinnedCommit}
    try {return Get-OnlineRemotePlan $PinnedCommit}
    catch {
        $status=Get-HttpStatus $_
        if ($status -notin @(403,429)) {throw}
        $headers=$_.Exception.Response.Headers
        Log-Message "GitHub API HTTP $status"
        if ($null -ne $headers) {
            Log-Message "GitHub API rate-limit remaining=$($headers['X-RateLimit-Remaining']); reset UTC epoch=$($headers['X-RateLimit-Reset']); retry-after=$($headers['Retry-After'])"
        }
        return Get-BundledPlan $PinnedCommit
    }
}

# Stage one file from the selected transport. Offline sources are checked for links.
function Copy-RemoteBlob($Remote,$File,[string]$Destination) {
    if ($Remote.Source -ceq 'Offline') {
        $source=Get-ManagedFile $script:BundledRoot $File.Path
        Assert-PlainPath $source
        Copy-Item -LiteralPath $source -Destination $Destination -Force
    } else {
        $url='https://raw.githubusercontent.com/'+$script:Repository+'/'+$Remote.Commit+'/'+$script:RemoteRoot+'/'+$File.Path
        Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $Destination -TimeoutSec 90
    }
}

# Download each allowed blob at the pinned revision and verify both byte size and Git identity.
function Stage-RemoteFiles($Remote,[string]$Stage) {
    Assert-GitSha $Remote.Commit
    $verified=0
    $total=@($Remote.Files).Count
    Send-Stage 10 "Pobieranie i sprawdzanie plików  •  0 / $total"
    foreach ($file in $Remote.Files) {
        $dest=Get-ManagedFile $Stage $file.Path
        New-Item -ItemType Directory -Force -Path (Split-Path $dest -Parent) | Out-Null
        Copy-RemoteBlob $Remote $file $dest
        if ((Get-Item -LiteralPath $dest).Length -ne $file.Size -or (Get-GitBlobSha $dest) -cne $file.Sha) {throw "Download verification failed: $($file.Path)"}
        $verified++
        Send-Stage (Get-StagePercent 10 40 $verified $total) "Zweryfikowane pliki  •  $verified / $total"
        Log-Message "Verified $($file.Path)"
    }
}

# Always preserve existing map selection/other engine settings; show other changed files for consent.
function Get-Changes($Remote,[string]$Root) {
    foreach ($file in $Remote.Files) {
        $dest=Get-ManagedFile $Root $file.Path
        Assert-PlainPath $dest
        if (Test-Path -LiteralPath $dest -PathType Container) {throw "Directory occupies managed file: $($file.Path)"}
        $exists=Test-Path -LiteralPath $dest -PathType Leaf
        if ($exists -and $file.Path -ceq 'Config/DefaultEngine.ini') {
            Log-Message 'Preserved local Config/DefaultEngine.ini (map and engine settings)'
            continue
        }
        $current=if ($exists) {Get-GitBlobSha $dest} else {'MISSING'}
        if ($current -ceq $file.Sha) {continue}
        [pscustomobject]@{Path=$file.Path;Sha=$file.Sha;Existing=$exists;CurrentSha=$current}
    }
}

# Freeze approved remote revision and local/remote identities into a SHA256 token.
function Get-PlanToken([string]$Commit,$Changes) {
    Assert-GitSha $Commit
    $lines=@($Commit)
    foreach ($change in @($Changes | Sort-Object Path)) {
        $lines+=($change.Path+'|'+$change.Sha+'|'+$change.CurrentSha)
    }
    $sha=[Security.Cryptography.SHA256]::Create()
    try {return ([BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes(($lines -join '|'))))).Replace('-','').ToLowerInvariant()}
    finally {$sha.Dispose()}
}

# Resolve only regenerable top-level UE caches. Never exclude similarly named nested content.
function Get-BackupExclusions([string]$Root,[switch]$SkipCaches) {
    if ($SkipCaches) {
        Join-Path $Root 'Intermediate'
        Join-Path $Root 'DerivedDataCache'
    }
}

# Build identical Robocopy options for copy and non-mutating comparison.
function Get-BackupCopyOptions([string[]]$Excluded=@()) {
    $options=@('/E','/COPY:DAT','/DCOPY:DAT','/R:1','/W:1','/XJ','/NFL','/NDL','/NP')
    if ($Excluded.Count -gt 0) {$options+=@('/XD')+$Excluded}
    return $options
}

# Robocopy's native long-path-aware dry run must report zero differences.
# Nonzero includes pending copies, extras, mismatches and failures; fail closed.
function Assert-BackupMatch([string]$Source,[string]$Destination,[string[]]$Excluded=@()) {
    $options=@(Get-BackupCopyOptions $Excluded)
    & robocopy.exe $Source $Destination @options /L | Out-Host
    $code=$LASTEXITCODE
    Log-Message "Backup verification (robocopy /L) exit=$code"
    if ($code -ne 0) {throw "Backup comparison detected differences or errors: robocopy exit $code"}
}

# Copy included project files to a new/empty folder. Never mirror or delete.
function Copy-FullProject([string]$Source,[string]$Destination,[switch]$SkipCaches) {
    $src=[IO.Path]::GetFullPath($Source).TrimEnd('\')
    $dst=[IO.Path]::GetFullPath($Destination).TrimEnd('\')
    if ($dst.Equals($src,[StringComparison]::OrdinalIgnoreCase) -or $dst.StartsWith($src+'\',[StringComparison]::OrdinalIgnoreCase)) {throw 'Backup destination cannot be inside source'}
    $excluded=@(Get-BackupExclusions $src -SkipCaches:$SkipCaches)
    Assert-PlainTree $src $excluded; Assert-PlainPath $dst
    if (Test-Path -LiteralPath $dst) {
        if (-not (Test-Path -LiteralPath $dst -PathType Container) -or @(Get-ChildItem -LiteralPath $dst -Force).Count) {throw "Destination not empty: $dst"}
    } else {New-Item -ItemType Directory -Path $dst -Force | Out-Null}
    Log-Message "Backup destination: $dst"
    if ($excluded.Count -gt 0) {Log-Message "Backup excludes regenerable top-level caches: $($excluded -join ', ')"}
    $options=@(Get-BackupCopyOptions $excluded)
    & robocopy.exe $src $dst @options | Out-Host
    $code=$LASTEXITCODE
    Log-Message "Backup copy exit=$code"
    if ($code -ge 8) {throw "Backup copy failed: robocopy exit $code"}
    if($script:StageFile) {
        $mark=if($script:StageMode -eq 'Update'){49}else{80}
        Send-Stage $mark 'Sprawdzanie kopii'
    }
    Assert-BackupMatch $src $dst $excluded
    Log-Message "Backup copied and checked: $dst"
}

# Create a unique backup outside the project; verify every overwritten file byte-for-byte via blob hash.
function New-ProjectBackup([string]$Root,$Changes,[switch]$SkipCaches) {
    $parent=Split-Path $Root -Parent
    if (-not $parent) {throw 'Project cannot reside directly at a drive root'}
    $folder=Join-Path $parent ((Split-Path $Root -Leaf)+'_Backups')
    $backup=Join-Path $folder ((Get-Date -Format yyyyMMdd-HHmmss)+'-'+[Guid]::NewGuid().ToString('N').Substring(0,8))
    Copy-FullProject $Root $backup -SkipCaches:$SkipCaches
    foreach ($change in $Changes) {
        if ($change.Existing) {
            if ((Get-GitBlobSha (Get-ManagedFile $Root $change.Path)) -cne (Get-GitBlobSha (Get-ManagedFile $backup $change.Path))) {throw "Backup content mismatch: $($change.Path)"}
        }
    }
    return $backup
}

# Apply verified files only. Record each attempt before writing so partial failures can be reverted.
function Apply-Staged($Changes,[string]$Stage,[string]$Root,$Applied) {
    foreach ($change in $Changes) {
        $source=Get-ManagedFile $Stage $change.Path
        $dest=Get-ManagedFile $Root $change.Path
        Assert-PlainPath $dest
        if ((Get-GitBlobSha $source) -cne $change.Sha) {throw "Staged file changed: $($change.Path)"}
        $actual=if (Test-Path -LiteralPath $dest -PathType Leaf) {Get-GitBlobSha $dest} else {'MISSING'}
        if ($actual -cne $change.CurrentSha) {throw "Local file changed after approval: $($change.Path)"}
        $Applied.Add($change)
        New-Item -ItemType Directory -Force -Path (Split-Path $dest -Parent) | Out-Null
        Copy-Item -LiteralPath $source -Destination $dest -Force
        if ((Get-GitBlobSha $dest) -cne $change.Sha) {throw "Installed verification failed: $($change.Path)"}
        Send-Stage (Get-StagePercent 51 60 $Applied.Count $Changes.Count) "Zainstalowane pliki  •  $($Applied.Count) / $($Changes.Count)"
        Log-Message "Installed $($change.Path)"
    }
}

# Restore only files attempted by this update; newly added managed files are removed.
function Restore-Changes($Applied,[string]$Root,[string]$Backup) {
    for ($i=$Applied.Count-1;$i -ge 0;$i--) {
        $change=$Applied[$i]
        $dest=Get-ManagedFile $Root $change.Path
        Assert-PlainPath $dest
        if ($change.Existing) {
            if (-not $Backup) {throw 'Missing backup for rollback'}
            $source=Get-ManagedFile $Backup $change.Path
            if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {throw "Missing rollback file: $($change.Path)"}
            Copy-Item -LiteralPath $source -Destination $dest -Force
            if ((Get-GitBlobSha $source) -cne (Get-GitBlobSha $dest)) {throw "Rollback verification failed: $($change.Path)"}
        } elseif (Test-Path -LiteralPath $dest -PathType Leaf) {
            Remove-Item -LiteralPath $dest -Force
        }
        Log-Message "Rolled back $($change.Path)"
    }
}

# Reject unsupported shell characters in paths passed to Windows batch scripts.
function Assert-BatchPath([string]$Path) {
    if (-not $Path -or $Path -match '[%"!&|<>^\r\n]') {throw "Unsupported batch path: $Path"}
}

# Verify the exact engine major/minor version and required executable/script.
function Resolve-Engine([string]$Path) {
    $root=[IO.Path]::GetFullPath($Path)
    $version=Get-Content -LiteralPath (Join-Path $root 'Engine\Build\Build.version') -Raw | ConvertFrom-Json
    if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 9) {throw 'Expected Unreal Engine 5.9'}
    $build=Join-Path $root 'Engine\Build\BatchFiles\Build.bat'
    $editor=Join-Path $root 'Engine\Binaries\Win64\UnrealEditor.exe'
    foreach ($path in @($build,$editor)) {if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {throw "Engine file missing: $path"};Assert-BatchPath $path}
    [pscustomobject]@{Build=$build;Editor=$editor}
}

# Compile the actual editor target, capture native exit code and verify module DLL.
function Build-Project($Engine,[string]$Root,[string]$BuildLog) {
    $project=Join-Path $Root 'SurvivalStarter.uproject'
    Assert-BatchPath $project
    $old=$ErrorActionPreference
    try {
        $ErrorActionPreference='Continue'
        $script:BuildStart=if($script:StageMode -eq 'Launch'){5}else{61}
        Send-Stage $script:BuildStart 'Kompilacja C++'
        & $Engine.Build 'SurvivalStarterEditor' 'Win64' 'Development' "-Project=$project" '-WaitMutex' '-NoHotReloadFromIDE' 2>&1 | ForEach-Object {$line=$_.ToString(); Send-BuildStage $line; $line} | Tee-Object -FilePath $BuildLog | Out-Host
        $code=$LASTEXITCODE
    } finally {$ErrorActionPreference=$old}
    Log-Message "Build exit=$code"
    if ($code -ne 0 -or -not (Test-Path -LiteralPath (Join-Path $Root 'Binaries\Win64\UnrealEditor-SurvivalStarter.dll') -PathType Leaf)) {throw "Build unsuccessful. See $BuildLog"}
}

# Both Python commandlets need a real rendering context in UE 5.9 for material compilation.
function Get-RenderCommandletArgs([string]$Project,[string]$Importer) {
    return @($Project,'-run=pythonscript',"-script=$Importer",'-AllowCommandletRendering','-unattended','-nop4','-nosplash','-NoSound')
}

# Determine whether the project has all generated art and the exact generator signature.
function Get-ArtSignature([string]$Root) {
    $generator=Get-ManagedFile $Root 'Art/GenerateTextures.py'
    $importer=Get-ManagedFile $Root 'Art/ImportSurvivalArt.py'
    Assert-PlainPath $generator; Assert-PlainPath $importer
    $bytes=[byte[]]([IO.File]::ReadAllBytes($generator)+[IO.File]::ReadAllBytes($importer))
    $sha=[Security.Cryptography.SHA256]::Create()
    try {return ([BitConverter]::ToString($sha.ComputeHash($bytes))).Replace('-','').ToLowerInvariant()}
    finally {$sha.Dispose()}
}

# Validate the importer marker and every expected package, not just an exit code.
function Test-ArtReady([string]$Root,[string]$Signature) {
    $stamp=Join-Path $Root 'Saved\SurvivalArtImport.json'
    if (-not (Test-Path -LiteralPath $stamp -PathType Leaf)) {return $false}
    try {
        Assert-PlainPath $stamp
        $data=Get-Content -LiteralPath $stamp -Raw | ConvertFrom-Json
        if ($data.signature -cne $Signature -or $data.materials -ne 17 -or $data.textures -ne 51 -or $data.icons -ne 34) {return $false}
        $surfaces=@('Bark','Leaves','Stone','IronOre','CopperOre','Grass','Ground','Timber','StoneWall','Leather','Cloth','Steel','Berry','Water','Snow','Rain','Wind')
        $paths=@(foreach($name in $surfaces) {
            "Content\SurvivalArt\Materials\M_$name.uasset"
            foreach($suffix in @('D','N','R')) {"Content\SurvivalArt\Textures\T_${name}_$suffix.uasset"}
        })
        $paths+=@(foreach($id in 1..34) {"Content\SurvivalArt\Textures\T_Icon_$id.uasset"})
        foreach($relative in $paths) {
            $file=Join-Path $Root $relative;Assert-PlainPath $file
            if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {return $false}
        }
        return $true
    } catch {return $false}
}

# Import only the dedicated art namespace after build. Failures are reported and fallback gameplay can still launch.
function Import-ProjectArt($Engine,[string]$Root,[string]$ArtLog) {
    $importer=Get-ManagedFile $Root 'Art/ImportSurvivalArt.py'
    if (-not (Test-Path -LiteralPath $importer -PathType Leaf)) {Log-Message 'No art importer in this project revision.';return}
    try {
        $signature=Get-ArtSignature $Root
        foreach($relative in @('Content\SurvivalArt','Saved\SurvivalArtSources','Saved\SurvivalArtImport.json')) {
            $path=Join-Path $Root $relative;Assert-PlainPath $path
            if (Test-Path -LiteralPath $path -PathType Container) {Assert-PlainTree $path}
        }
        if (Test-ArtReady $Root $signature) {Log-Message 'Generated art already present: 17 materials, 51 PBR textures, 34 icons.';return}
        $commandlet=Join-Path (Split-Path $Engine.Editor -Parent) 'UnrealEditor-Cmd.exe'
        if (-not (Test-Path -LiteralPath $commandlet -PathType Leaf)) {throw 'UnrealEditor-Cmd.exe missing'}
        $project=Join-Path $Root 'SurvivalStarter.uproject'
        foreach($path in @($commandlet,$project,$importer)) {Assert-BatchPath $path;Assert-PlainPath $path}
        Log-Message 'Importing original art with -AllowCommandletRendering; shader compilation may take several minutes.'
        $old=$ErrorActionPreference
        try {
            $ErrorActionPreference='Continue'
            $renderArgs=Get-RenderCommandletArgs $project $importer
            & $commandlet @renderArgs 2>&1 | ForEach-Object {$_.ToString()} | Tee-Object -FilePath $ArtLog | Out-Host
            $code=$LASTEXITCODE
        } finally {$ErrorActionPreference=$old}
        Log-Message "Art commandlet exit=$code"
        if ($code -ne 0 -or -not (Test-ArtReady $Root $signature)) {throw "Art import not verified. See $ArtLog"}
        Log-Message 'Art import verified by package existence and source signature: 102 assets.'
    } catch {
        Log-Message "ART WARNING: $($_.Exception.Message); continuing with available art and fallback visuals."
    }
}

# The equipment importer generates only these stable static mesh names.
$script:EquipmentNames=@('Club','Dagger','Katana','LongSword','ShortSword','SimpleAxe','Spear','StoneAxe','StonePickaxe','WoodenShield','HuntingBow','Torch','WoodenStaff','StoneMace','Sling','StoneHammer','WoodenHoe','WoodenShovel','WovenHood','FiberVest','BarkSandals','GladePine','GladeTuft','GladeRock','GladeHut','GladeRidge','GladeLog','GladeFern','GladeOre')

# Verify source signature, expected names and every generated mesh package.
function Test-EquipmentReady([string]$Root,[string]$Signature) {
    $stamp=Join-Path $Root 'Saved\SurvivalEquipmentImport.json'
    if (-not (Test-Path -LiteralPath $stamp -PathType Leaf)) {return $false}
    try {
        Assert-PlainPath $stamp
        $data=Get-Content -LiteralPath $stamp -Raw | ConvertFrom-Json
        if ($data.signature -cne $Signature -or $data.meshes -ne $script:EquipmentNames.Count -or @($data.names).Count -ne $script:EquipmentNames.Count) {return $false}
        foreach($name in $script:EquipmentNames) {
            if ($data.names -cnotcontains "SM_$name") {return $false}
            $file=Join-Path $Root "Content\SurvivalArt\EquipmentLibrary\SM_$name.uasset"
            Assert-PlainPath $file
            if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {return $false}
        }
        return $true
    } catch {return $false}
}

# Import static meshes in a dedicated namespace; do not make a graphics error a gameplay blocker.
function Import-ProjectEquipment($Engine,[string]$Root,[string]$Log) {
    $importer=Get-ManagedFile $Root 'Art/EquipmentLibrary.py'
    if (-not (Test-Path -LiteralPath $importer -PathType Leaf)) {Log-Message 'No equipment library in this revision.';return}
    try {
        Assert-PlainPath $importer
        $signature=(Get-FileHash -LiteralPath $importer -Algorithm SHA256).Hash.ToLowerInvariant()
        foreach($relative in @('Content\SurvivalArt\EquipmentLibrary','Saved\EquipmentSources','Saved\SurvivalEquipmentImport.json')) {
            $path=Join-Path $Root $relative;Assert-PlainPath $path
            if (Test-Path -LiteralPath $path -PathType Container) {Assert-PlainTree $path}
        }
        if (Test-EquipmentReady $Root $signature) {Log-Message 'Equipment import already verified: 29 meshes.';return}
        $commandlet=Join-Path (Split-Path $Engine.Editor -Parent) 'UnrealEditor-Cmd.exe'
        $project=Join-Path $Root 'SurvivalStarter.uproject'
        foreach($path in @($commandlet,$project,$importer)) {Assert-BatchPath $path;Assert-PlainPath $path}
        if (-not (Test-Path -LiteralPath $commandlet -PathType Leaf)) {throw 'UnrealEditor-Cmd.exe missing'}
        Log-Message 'Importing 29 static equipment models with -AllowCommandletRendering (separate diagnostic).'
        $old=$ErrorActionPreference
        try {
            $ErrorActionPreference='Continue'
            $renderArgs=Get-RenderCommandletArgs $project $importer
            & $commandlet @renderArgs 2>&1 | ForEach-Object {$_.ToString()} | Tee-Object -FilePath $Log | Out-Host
            $code=$LASTEXITCODE
        } finally {$ErrorActionPreference=$old}
        Log-Message "Equipment commandlet exit=$code"
        if ($code -ne 0 -or -not (Test-EquipmentReady $Root $signature)) {throw "Equipment import not verified. See $Log"}
        Log-Message 'Equipment import verified: 29 static mesh packages.'
    } catch {
        Log-Message "EQUIPMENT WARNING: $($_.Exception.Message); using available models or schematic fallbacks."
    }
}

# Launch verified editor path with quoted project path; no elevated permissions.
function Start-Project($Engine,[string]$Root) {
    $project=Join-Path $Root 'SurvivalStarter.uproject'
    if (-not (Test-Path -LiteralPath $project -PathType Leaf)) {throw 'Project not installed'}
    Assert-BatchPath $project
    Send-Stage 82 'Import materiałów i ikon'
    Import-ProjectArt $Engine $Root (Join-Path $script:RunDir 'ArtImport.log')
    Send-Stage 90 'Import modeli i eksport sceny Blendera'
    Import-ProjectEquipment $Engine $Root (Join-Path $script:RunDir 'EquipmentImport.log')
    Send-Stage 97 'Uruchamianie Unreal Engine'
    $p=Start-Process -FilePath $Engine.Editor -ArgumentList ('"'+$project+'"') -PassThru
    Send-Stage 99 'Sprawdzanie procesu edytora'
    Log-Message "Editor process requested, PID $($p.Id)."
    if ($p.WaitForExit(3000)) {throw "Unreal Editor exited early (code $($p.ExitCode)). Check project Saved\Logs."}
    Log-Message "Editor process still running after 3 seconds. Gameplay/startup screen not verified."
}

# Merge only the approved renderer settings, keeping maps and other project keys.
function ConvertTo-GladeProfile([string]$original) {
    $windows='/Script/WindowsTargetPlatform.WindowsTargetSettings'
    $renderer='/Script/Engine.RendererSettings'
    $values=[ordered]@{
        'r.GenerateMeshDistanceFields'='True'
        'r.DynamicGlobalIlluminationMethod'='1'
        'r.ReflectionMethod'='1'
        'r.Lumen.HardwareRayTracing'='False'
        'r.Nanite.ProjectEnabled'='True'
        'r.AntiAliasingMethod'='4'
    }
    $section=''
    $lines=New-Object 'System.Collections.Generic.List[string]'
    foreach($line in ($original -split '\r?\n')) {
        if($line -match '^\s*\[([^\]]+)\]') {$section=$Matches[1]}
        if($section -eq $windows -and $line -match '^\s*(DefaultGraphicsRHI\s*=|[+-]?D3D12TargetedShaderFormats\s*=\s*PCD3D_SM6\s*$)') {continue}
        if($section -eq $renderer -and $line -match '^\s*([\w.]+)\s*=' -and $values.Contains($Matches[1])) {continue}
        $lines.Add($line)
    }
    # Reuse existing section headers, including projects with repeated sections.
    foreach($header in @($windows,$renderer)) {
        $at=$lines.LastIndexOf("[$header]")
        if($at -lt 0) {$at=$lines.Count; $lines.Add("[$header]")}
        $insert=$at+1
        if($header -eq $windows) {
            $lines.Insert($insert,'DefaultGraphicsRHI=DefaultGraphicsRHI_DX12')
            $lines.Insert(($insert+1),'+D3D12TargetedShaderFormats=PCD3D_SM6')
        } else {
            foreach($key in $values.Keys) {$lines.Insert($insert,"$key="+$values[$key]); $insert++}
        }
    }
    $next=($lines -join "`r`n").TrimEnd()+"`r`n"
    return $next
}

# Check the selected project and reject redirected paths before any file access.
function Get-GladeIni([string]$Root) {
    if([string]::IsNullOrWhiteSpace($Root)) {throw 'Wybierz projekt SurvivalStarter'}
    $file=Join-Path $Root 'SurvivalStarter.uproject'
    $path=Join-Path $Root 'Config\DefaultEngine.ini'
    foreach($item in @($file,$path)) {
        Assert-PlainPath $item
        if(!(Test-Path -LiteralPath $item -PathType Leaf)) {throw "Brak pliku $item"}
    }
    return $path
}

# Compare with the installer format, without claiming which GPU the engine uses.
function Test-GladeProfile([string]$Root) {
    $source=[IO.File]::ReadAllText((Get-GladeIni $Root))
    return ($source -ceq (ConvertTo-GladeProfile $source))
}

# Atomically replace just the configuration, keeping the previous bytes beside it.
function Set-GladeProfile([string]$Root) {
    $path=Get-GladeIni $Root
    $original=[IO.File]::ReadAllText($path)
    $next=ConvertTo-GladeProfile $original
    if($next -ceq $original) {return}
    $temp=$path+'.'+[guid]::NewGuid().ToString('N')
    $backup=$temp+'.bak'
    [IO.File]::WriteAllText($temp,$next,[Text.UTF8Encoding]::new($false))
    [IO.File]::Replace($temp,$path,$backup)
    if(!(Test-GladeProfile $Root)) {throw "Profile verification failed. Backup $backup"}
    Log-Message "DX12 SM6 TSR Lumen profile applied. Backup $backup"
}
