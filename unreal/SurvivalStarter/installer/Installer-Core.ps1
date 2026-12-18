# Windows PowerShell 5.1+; reusable operations, no side effects on import.
$script:Repository='sliferek2-cmyk/vg2_dzikieziemie'
$script:Branch='chatgpt/ue59-survival-starter'
$script:RemoteRoot='unreal/SurvivalStarter'
$script:GitApi='https://api.github.com/repos/'+$script:Repository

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

# Walk a directory without following directory links; full backup must not omit links.
function Assert-PlainTree([string]$Root) {
    Assert-PlainPath $Root
    if (-not (Test-Path -LiteralPath $Root -PathType Container)) {throw "Directory not found: $Root"}
    $pending=New-Object 'System.Collections.Generic.Stack[string]'
    $pending.Push($Root)
    while ($pending.Count -gt 0) {
        foreach ($item in Get-ChildItem -LiteralPath ($pending.Pop()) -Force) {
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
    return Invoke-RestMethod -Uri ($script:GitApi+$Suffix) -Headers @{'User-Agent'='SurvivalStarter-Installer/1.0';'Accept'='application/vnd.github+json'} -TimeoutSec 60
}

# Resolve a pinned commit then descend to only the SurvivalStarter subtree.
function Get-RemotePlan([string]$PinnedCommit='') {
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
    [pscustomobject]@{Commit=$commit.sha;Files=$files}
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

# Download each allowed blob at the pinned revision and verify both byte size and Git identity.
function Stage-RemoteFiles($Remote,[string]$Stage) {
    Assert-GitSha $Remote.Commit
    foreach ($file in $Remote.Files) {
        $dest=Get-ManagedFile $Stage $file.Path
        New-Item -ItemType Directory -Force -Path (Split-Path $dest -Parent) | Out-Null
        $url='https://raw.githubusercontent.com/'+$script:Repository+'/'+$Remote.Commit+'/'+$script:RemoteRoot+'/'+$file.Path
        Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $dest -TimeoutSec 90
        if ((Get-Item -LiteralPath $dest).Length -ne $file.Size -or (Get-GitBlobSha $dest) -cne $file.Sha) {throw "Download verification failed: $($file.Path)"}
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

# Copy complete project using robocopy. Destination must be new or empty; never mirror/delete.
function Copy-FullProject([string]$Source,[string]$Destination) {
    $src=[IO.Path]::GetFullPath($Source).TrimEnd('\')
    $dst=[IO.Path]::GetFullPath($Destination).TrimEnd('\')
    if ($dst.Equals($src,[StringComparison]::OrdinalIgnoreCase) -or $dst.StartsWith($src+'\',[StringComparison]::OrdinalIgnoreCase)) {throw 'Backup destination cannot be inside source'}
    Assert-PlainTree $src; Assert-PlainPath $dst
    if (Test-Path -LiteralPath $dst) {
        if (-not (Test-Path -LiteralPath $dst -PathType Container) -or @(Get-ChildItem -LiteralPath $dst -Force).Count) {throw "Destination not empty: $dst"}
    } else {New-Item -ItemType Directory -Path $dst -Force | Out-Null}
    & robocopy.exe $src $dst /E /COPY:DAT /DCOPY:DAT /R:1 /W:1 /XJ /NFL /NDL /NP | Out-Host
    $code=$LASTEXITCODE
    if ($code -ge 8) {throw "Backup copy failed: robocopy exit $code"}
    $sourceFiles=@(Get-ChildItem -LiteralPath $src -File -Recurse -Force)
    $destFiles=@(Get-ChildItem -LiteralPath $dst -File -Recurse -Force)
    if ($sourceFiles.Count -ne $destFiles.Count) {throw 'Backup file count mismatch'}
    foreach ($file in $sourceFiles) {
        $relative=$file.FullName.Substring($src.Length).TrimStart('\')
        $copy=Join-Path $dst $relative
        if (-not (Test-Path -LiteralPath $copy -PathType Leaf) -or (Get-Item -LiteralPath $copy).Length -ne $file.Length) {throw "Backup file missing or size mismatch: $relative"}
    }
    Log-Message "Backup copied and checked: $dst ($($destFiles.Count) files)"
}

# Create a unique backup outside the project; verify every overwritten file byte-for-byte via blob hash.
function New-ProjectBackup([string]$Root,$Changes) {
    $parent=Split-Path $Root -Parent
    if (-not $parent) {throw 'Project cannot reside directly at a drive root'}
    $folder=Join-Path $parent ((Split-Path $Root -Leaf)+'_Backups')
    $backup=Join-Path $folder ((Get-Date -Format yyyyMMdd-HHmmss)+'-'+[Guid]::NewGuid().ToString('N').Substring(0,8))
    Copy-FullProject $Root $backup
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
        & $Engine.Build 'SurvivalStarterEditor' 'Win64' 'Development' "-Project=$project" '-WaitMutex' '-NoHotReloadFromIDE' 2>&1 | ForEach-Object {$_.ToString()} | Tee-Object -FilePath $BuildLog | Out-Host
        $code=$LASTEXITCODE
    } finally {$ErrorActionPreference=$old}
    Log-Message "Build exit=$code"
    if ($code -ne 0 -or -not (Test-Path -LiteralPath (Join-Path $Root 'Binaries\Win64\UnrealEditor-SurvivalStarter.dll') -PathType Leaf)) {throw "Build unsuccessful. See $BuildLog"}
}

# Launch verified editor path with quoted project path; no elevated permissions.
function Start-Project($Engine,[string]$Root) {
    $project=Join-Path $Root 'SurvivalStarter.uproject'
    if (-not (Test-Path -LiteralPath $project -PathType Leaf)) {throw 'Project not installed'}
    Assert-BatchPath $project
    $p=Start-Process -FilePath $Engine.Editor -ArgumentList ('"'+$project+'"') -PassThru
    Log-Message "Editor process requested, PID $($p.Id)."
    if ($p.WaitForExit(3000)) {throw "Unreal Editor exited early (code $($p.ExitCode)). Check project Saved\Logs."}
    Log-Message "Editor process still running after 3 seconds. Gameplay/startup screen not verified."
}
