# Build a bounded public summary from a fixed set of fields. Never copy raw lines.
function Get-ReportFacts([string]$Line) {
    if($Line -cmatch 'Pinned GitHub revision: ([0-9a-f]{40})\b') {return "revision $($Matches[1])"}
    if($Line -cmatch '\b(Survival[A-Za-z0-9_]{1,40}\.(?:cpp|h|inl))\(([0-9]{1,7})(?:,[0-9]+)?\): (?:fatal )?error ([A-Z]{1,5}[0-9]{3,5})\b') {
        return "$($Matches[3]) $($Matches[1]) L$($Matches[2])"
    }
    if($Line -match '\b(?:fatal )?error ((?:C|LNK|MSB|CS|NETSDK)[0-9]{3,5})\b'){return "compiler $($Matches[1])"}
    if($Line -match 'GitHub API HTTP ([45][0-9]{2})\b'){return "HTTP $($Matches[1])"}
    if($Line -match 'Build unsuccessful|Build failed'){return 'build failed'}
    if($Line -match 'access is denied|unauthorizedaccess|odmowa dost'){return 'access denied'}
    if($Line -match 'disk full|not enough space'){return 'disk space'}
    if($Line -match 'timed out|timeout'){return 'timeout'}
    if($Line -match 'hash mismatch|size mismatch|SHA mismatch'){return 'verification failed'}
    if($Line -match 'FAILED:'){return 'installer failure'}
}

# Stream BOM-aware logs and cap distinct facts even for large builds.
function New-InstallerSummary([string]$Folder,[string]$Mode) {
    if($Mode -cnotin @('Preview','Update','Launch','Backup','Restore')){$Mode='Other'}
    $facts=@("SurvivalStarter UE 5.9 / $Mode")
    foreach($name in @('Installer.log','Build.log','ArtImport.log','EquipmentImport.log','stderr.log','stdout.log')){
        $path=Join-Path $Folder $name
        if(-not (Test-Path -LiteralPath $path -PathType Leaf)){continue}
        $facts+=$name
        foreach($line in [IO.File]::ReadLines($path)){
            $fact=Get-ReportFacts $line
            if($fact -and $fact -notin $facts){$facts+=$fact}
            if($facts.Count -ge 24){break}
        }
        if($facts.Count -ge 24){break}
    }
    return ($facts -join [Environment]::NewLine)
}

# Publish only the displayed summary through an authenticated local GitHub CLI.
# Without CLI authentication, open a prefilled issue for submission in the browser.
function Send-InstallerSummary([string]$Summary) {
    $repo='sliferek2-cmyk/vg2_dzikieziemie'
    $title='SurvivalStarter - installer failure'
    $gh=Get-Command gh.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if($gh){
        try {
        $url=$Summary | & $gh.Source issue create --repo "github.com/$repo" --title $title --body-file - 2>$null
        if($LASTEXITCODE -eq 0 -and "$url" -match '^https://github\.com/sliferek2-cmyk/vg2_dzikieziemie/issues/[0-9]+$'){return "$url"}
        } catch { Write-Verbose 'GitHub CLI unavailable' }
    }
    Start-Process -FilePath ("https://github.com/$repo/issues/new?title="+[Uri]::EscapeDataString($title)+'&body='+[Uri]::EscapeDataString($Summary))
    return 'Dokończ zgłoszenie w przeglądarce.'
}

# On worker failure, keep a local copy even if publication is declined.
function Request-InstallerReport([string]$Folder,[string]$Mode) {
    $body=New-InstallerSummary $Folder $Mode
    [IO.File]::WriteAllText((Join-Path $Folder 'GitHub-report.txt'),$body)
    if(Confirm-Gui ("Opublikować poniższy raport na publicznym GitHubie z Twojego konta? Bez pełnych logów."+[Environment]::NewLine+$body)){
        $result=Send-InstallerSummary $body
        [void][Windows.Forms.MessageBox]::Show($result,'GitHub')
    }
}
