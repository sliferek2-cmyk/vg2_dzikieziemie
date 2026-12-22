# Hidden WSH entry point. All diagnostics are saved; failures appear as Windows dialogs.
param([switch]$AutoPreview,[switch]$ForceOffline,[switch]$SelfTest,[switch]$PreflightOnly)
$ErrorActionPreference='Stop'

# Choose the existing local app-data location, with TEMP fallback.
function Get-StartupDirectory {
    foreach($base in @($env:LOCALAPPDATA,$env:TEMP)) {
        if (-not $base) {continue}
        try {
            $dir=Join-Path $base 'SurvivalStarterInstaller\Startup'
            New-Item -ItemType Directory -Force -Path $dir -ErrorAction Stop | Out-Null
            return $dir
        } catch {continue}
    }
    throw 'Cannot create installer startup log directory.'
}

# Detect missing scripts and PowerShell parser errors before showing WinForms.
function Test-InstallerScriptSyntax([string]$Root) {
    foreach($name in @('Installer-GUI.ps1','Installer.ps1','Installer-Core.ps1')) {
        $path=Join-Path $Root $name
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {throw "Missing file: $name"}
        $tokens=$null;$parseErrors=$null
        [void][System.Management.Automation.Language.Parser]::ParseFile($path,[ref]$tokens,[ref]$parseErrors)
        if ($parseErrors.Count) {throw ("Syntax error in {0}: {1}" -f $name,($parseErrors -join '; '))}
    }
}

# Report a real startup error in a GUI dialog even when the PowerShell host is hidden.
function Show-StartupFailure([string]$Message,[string]$LogPath) {
    try {
        Add-Type -AssemblyName System.Windows.Forms
        [void][Windows.Forms.MessageBox]::Show("Installer startup failed. $Message`r`nLog: $LogPath",'SurvivalStarter Installer','OK','Error')
    } catch {
        # Last-resort graphical message via host automation, not a console.
        $shell=New-Object -ComObject WScript.Shell
        [void]$shell.Popup("Installer startup failed. $Message`r`nLog: $LogPath",0,'SurvivalStarter Installer',16)
    }
}

$startup=''
try {
    $dir=Get-StartupDirectory
    $startup=Join-Path $dir ('startup-'+(Get-Date -Format yyyyMMdd-HHmmss)+'-'+[Guid]::NewGuid().ToString('N').Substring(0,8)+'.log')
    . (Join-Path $PSScriptRoot 'Update.ps1')
    $active=Resolve-Installer $PSScriptRoot (-not ($ForceOffline -or $SelfTest -or $PreflightOnly))
    $env:SS_GUI_ROOT=$active
    $env:SS_GUI_STARTUP=$startup
    "Startup $(Get-Date -Format o) (hidden launcher)" | Set-Content -LiteralPath $startup -Encoding UTF8
    Test-InstallerScriptSyntax $active
    'PowerShell syntax preflight OK' | Add-Content -LiteralPath $startup -Encoding UTF8
    if(-not $PreflightOnly) {
        $guiArgs=@{}
        if($AutoPreview){$guiArgs.AutoPreview=$true}
        if($ForceOffline){$guiArgs.ForceOffline=$true}
        if($SelfTest){$guiArgs.SelfTest=$true}
        & (Join-Path $active 'Installer-GUI.ps1') @guiArgs *>> $startup
    }
    if($PreflightOnly){'Preflight exit code: 0' | Add-Content -LiteralPath $startup -Encoding UTF8}
    else{'GUI exit code: 0' | Add-Content -LiteralPath $startup -Encoding UTF8}
    exit 0
} catch {
    $message=$_.Exception.Message
    if ($startup) {try {("ERROR: "+$message) | Add-Content -LiteralPath $startup -Encoding UTF8} catch {}}
    Show-StartupFailure $message $startup
    exit 1
}
