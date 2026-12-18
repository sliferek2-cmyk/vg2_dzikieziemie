# Entry point: update, full backup, build+launch, or restore a backup to a separate directory.
param(
    [ValidateSet('Menu','Preview','Update','Backup','Launch','Restore')][string]$Mode='Menu',
    [string]$ProjectPath='',
    [string]$EnginePath='D:\EPIC\UE_5.9',
    [string]$PinnedCommit='',
    [string]$ApprovedPlan='',
    [string]$ReportDirectory='',
    [string]$RestoreSource='',
    [string]$RestoreDestination='',
    [switch]$RtxProfile,
    [switch]$Approved,
    [switch]$OfflineRelease
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Installer-Core.ps1"

# Resolve the existing project by explicit argument, known download, or prompted destination.
function Resolve-ProjectRoot([string]$Requested) {
    $known=Join-Path $env:USERPROFILE 'Downloads\vg2_dzikieziemie-chatgpt-ue59-survival-starter\unreal\SurvivalStarter'
    $default=if (Test-Path -LiteralPath (Join-Path $known 'SurvivalStarter.uproject')) {$known} else {Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'SurvivalStarter'}
    if (-not $Requested) {
        $Requested=(Read-Host "Project folder [$default]").Trim().Trim('"')
        if (-not $Requested) {$Requested=$default}
    }
    $Requested=$Requested.Trim().Trim('"')
    if ([IO.Path]::GetExtension($Requested) -ieq '.uproject') {
        if ((Split-Path $Requested -Leaf) -ine 'SurvivalStarter.uproject') {throw 'Expected SurvivalStarter.uproject'}
        $Requested=Split-Path $Requested -Parent
    }
    $root=[IO.Path]::GetFullPath($Requested).TrimEnd('\')
    if (-not (Split-Path $root -Parent) -or $root -match '^[A-Za-z]:$') {throw 'Choose a dedicated project folder, not a drive root'}
    Assert-PlainPath $root; Assert-BatchPath $root
    if (Test-Path -LiteralPath $root) {
        if (-not (Test-Path -LiteralPath $root -PathType Container)) {throw 'Project location is not a folder'}
        if (-not (Test-Path -LiteralPath (Join-Path $root 'SurvivalStarter.uproject') -PathType Leaf) -and @(Get-ChildItem -LiteralPath $root -Force).Count) {throw 'Non-empty folder without SurvivalStarter.uproject refused'}
    }
    return $root
}

# Stop if UE editor is active; avoid changing project files during play or editing.
function Assert-EditorClosed {
    if (Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue) {throw 'Close Unreal Editor before updating or building'}
}

# Request explicit consent for the exact update and build.
function Confirm-Action([string]$Description) {
    Write-Host $Description
    if ($Approved) {Log-Message 'Explicit graphical confirmation accepted'; return}
    if ((Read-Host 'Type TAK to continue') -cne 'TAK') {throw 'Cancelled by user; no update applied'}
}

# Copy backup into a NEW destination; never overwrite existing map/save files.
function Restore-BackupCopy {
    $source=$RestoreSource
    if (-not $source) {if ($Approved) {throw 'Restore source required'}; $source=(Read-Host 'Full path of backup folder').Trim().Trim('"')}
    if (-not $source -or -not (Test-Path -LiteralPath (Join-Path $source 'SurvivalStarter.uproject') -PathType Leaf)) {throw 'Backup project not found'}
    $target=$RestoreDestination
    if (-not $target) {if ($Approved) {throw 'Restore destination required'}; $target=(Read-Host 'New empty folder for restored project').Trim().Trim('"')}
    if (-not $target) {throw 'Destination required'}
    Confirm-Action "Copy backup from $source to $target (non-destructive)."
    Send-Stage 10 'Odtwarzanie kopii'
    Copy-FullProject $source $target
    Log-Message 'Restored copy ready. Original project was not overwritten.'
}

# Perform update as a transaction with verified staged files and backup.
function Update-AndLaunch([string]$Root,$Engine) {
    $stage=Join-Path ([IO.Path]::GetTempPath()) ('SurvivalStarterStage-'+[Guid]::NewGuid().ToString('N'))
    $applied=New-Object 'System.Collections.Generic.List[object]'
    $backup=$null
    try {
        if ($Approved -and (-not $PinnedCommit -or $ApprovedPlan -cnotmatch '^[0-9a-f]{64}$')) {throw 'Preview and approve a pinned update first'}
        Send-Stage 8 'Sprawdzanie zatwierdzonej wersji'
        $remote=Get-RemotePlan $PinnedCommit -Offline:$OfflineRelease
        Log-Message "Pinned GitHub revision: $($remote.Commit) (source $($remote.Source); test branch $script:Branch)"
        New-Item -ItemType Directory -Path $stage | Out-Null
        Send-Stage 9 'Przygotowanie pobierania'
        Stage-RemoteFiles $remote $stage
        Send-Stage 41 'Porównywanie plików'
        $changes=@(Get-Changes $remote $Root)
        if ($Approved -and (Get-PlanToken $remote.Commit $changes) -cne $ApprovedPlan) {throw "Local or remote plan changed; preview again"}
        Write-Host "Project: $Root"
        Write-Host "Commit: $($remote.Commit)"
        foreach ($change in $changes) {
            $kind=if ($change.Existing) {'REPLACE'} else {'ADD'}
            Write-Host "$kind $($change.Path)"
        }
        Write-Host "Changes: $($changes.Count). Existing DefaultEngine.ini, Content, Saved and unknown files are preserved."
        Write-Host 'No deleted upstream files are removed. Review local custom changes before approving.'
        if ($remote.Source -ceq 'Offline') {Write-Host 'OFFLINE SNAPSHOT: the latest GitHub revision has not been checked.'}
        Confirm-Action 'The branch is not a signed stable release. This authorizes backup (excluding root Intermediate and DerivedDataCache), copying the listed files, compiling C++, generating art in the dedicated SurvivalArt folder and launching Unreal Editor.'
        Assert-EditorClosed
        $existing=Test-Path -LiteralPath (Join-Path $Root 'SurvivalStarter.uproject') -PathType Leaf
        if ($existing -and $changes.Count -gt 0) {
            Send-Stage 43 'Tworzenie kopii zapasowej'
            $backup=New-ProjectBackup $Root $changes -SkipCaches
        } elseif (-not $existing) {
            if ((Test-Path -LiteralPath $Root) -and @(Get-ChildItem -LiteralPath $Root -Force).Count) {throw 'Destination no longer empty'}
            New-Item -ItemType Directory -Path $Root -Force | Out-Null
        }
        try {
            Send-Stage 51 'Instalowanie zmian'
            Apply-Staged $changes $stage $Root $applied
            Build-Project $Engine $Root (Join-Path $script:RunDir 'Build.log')
        } catch {
            $failure=$_.Exception.Message
            if ($applied.Count -gt 0) {
                try {Restore-Changes $applied $Root $backup}
                catch {Log-Message "ROLLBACK ERROR: $($_.Exception.Message); use backup copy: $backup"}
                Log-Message 'Build failed; attempted to restore changed source/config files. Generated build files may need rebuilding.'
            }
            if ($backup) {Log-Message "Backup: $backup"}
            throw $failure
        }
        Log-Message "Update/build complete: $($remote.Commit)"
        if ($backup) {Log-Message "Backup: $backup"}
        if($RtxProfile) {Set-GladeProfile $Root}
        Start-Project $Engine $Root
    } finally {
        if (Test-Path -LiteralPath $stage -PathType Container) {Remove-Item -LiteralPath $stage -Recurse -Force}
    }
}

# Create diagnostics outside the project (and outside its backup).
$script:RunDir=if ($ReportDirectory) {[IO.Path]::GetFullPath($ReportDirectory)} else {Join-Path $env:LOCALAPPDATA ('SurvivalStarterInstaller\Reports\'+(Get-Date -Format yyyyMMdd-HHmmss)+'-'+[Guid]::NewGuid().ToString('N').Substring(0,6))}
New-Item -ItemType Directory -Force -Path $script:RunDir | Out-Null
$script:LogFile=Join-Path $script:RunDir 'Installer.log'
try {
    Log-Message 'SurvivalStarter Installer 2.5.0'
    if ($Mode -eq 'Menu') {
        Write-Host '1 - Update, backup, compile and run'
        Write-Host '2 - Full backup only'
        Write-Host '3 - Compile existing project and run without update'
        Write-Host '4 - Restore backup into a new folder'
        Write-Host '0 - Exit'
        $map=@{'1'='Update';'2'='Backup';'3'='Launch';'4'='Restore'}
        $choice=Read-Host 'Choose'
        if (-not $map.ContainsKey($choice)) {exit 0}
        $Mode=$map[$choice]
    }
    $script:StageFile=Join-Path $script:RunDir 'Progress.log'
    $script:StageMode=$Mode
    Send-Stage 1 'Przygotowanie operacji'
    if ($Mode -eq 'Restore') {Restore-BackupCopy;exit 0}
    $root=Resolve-ProjectRoot $ProjectPath
    if ($Mode -eq 'Preview') {
        Send-Stage 3 'Sprawdzanie wersji projektu'
        $remote=Get-RemotePlan -Offline:$OfflineRelease
        Send-Stage 7 'Porównywanie wersji'
        $changes=@(Get-Changes $remote $root)
        Log-Message "Project: $root"
        foreach ($change in $changes) {
            $kind=if ($change.Existing) {'REPLACE'} else {'ADD'}
            Write-Host "$kind $($change.Path)"
        }
        Write-Host "Changes: $($changes.Count). Existing DefaultEngine.ini and local maps/saves preserved."
        Write-Output "PLAN_COMMIT=$($remote.Commit)"
        $token=Get-PlanToken $remote.Commit $changes
        Write-Output "PLAN_TOKEN=$token"
        # Write an atomic success receipt after the plan has been fully computed.
        $receipt=Join-Path $script:RunDir 'Preview.json'
        @{Commit=$remote.Commit;Token=$token;Changes=$changes.Count;Source=$remote.Source} | ConvertTo-Json -Compress | Set-Content -LiteralPath ($receipt+'.tmp') -Encoding UTF8
        Move-Item -LiteralPath ($receipt+'.tmp') -Destination $receipt
        exit 0
    }
    Assert-EditorClosed
    if ($Mode -eq 'Backup') {
        if (-not (Test-Path -LiteralPath (Join-Path $root 'SurvivalStarter.uproject') -PathType Leaf)) {throw 'Existing project required'}
        Confirm-Action "Full backup of $root (including all content and generated files)."
        Send-Stage 10 'Tworzenie kopii zapasowej'
        $backup=New-ProjectBackup $root @()
        Log-Message "Full backup: $backup"
        exit 0
    }
    $engine=Resolve-Engine $EnginePath
    if ($Mode -eq 'Launch') {
        if (-not (Test-Path -LiteralPath (Join-Path $root 'SurvivalStarter.uproject') -PathType Leaf)) {throw 'Existing project required'}
        Confirm-Action "Compile local project, generate missing SurvivalArt assets and launch UE 5.9: $root"
        Build-Project $engine $root (Join-Path $script:RunDir 'Build.log')
        Start-Project $engine $root
    } else {Update-AndLaunch $root $engine}
    Log-Message 'Installer completed (gameplay not tested)'
    exit 0
} catch {
    Log-Message "FAILED: $($_.Exception.Message)"
    exit 1
} finally {
    Write-Host "REPORTS: $script:RunDir"
}
