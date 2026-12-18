# Native Windows Forms launcher. The worker runs in a separate process and never blocks the GUI.
param([switch]$AutoPreview,[switch]$SelfTest,[switch]$ForceOffline)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()

$script:Worker=$null
$script:JobDir=$null
$script:PlanCommit=''
$script:PlanToken=''
$script:PlanSource=''
$script:JobMode=''
$script:UpdateRequested=$false
$script:BaseReports=Join-Path $env:LOCALAPPDATA 'SurvivalStarterInstaller\Reports'
New-Item -ItemType Directory -Force -Path $script:BaseReports | Out-Null
$script:GuiLog=Join-Path $script:BaseReports ('GUI-'+(Get-Date -Format yyyyMMdd-HHmmss)+'-'+[Guid]::NewGuid().ToString('N').Substring(0,6)+'.log')
# Persist interface errors even if no worker could start.
function Write-GuiLog([string]$Message) {
    Add-Content -LiteralPath $script:GuiLog -Value ('{0:o} {1}' -f (Get-Date),$Message) -Encoding UTF8
}
 . (Join-Path $PSScriptRoot 'Installer-Core.ps1')
$script:LogFile=$script:GuiLog
Write-GuiLog 'GUI 2.5.0 initialized' 
$script:PowerShell=Join-Path $env:SystemRoot 'System32\WindowsPowerShell\v1.0\powershell.exe'

# Set flat colors consistently for a native desktop UI.
function Color([string]$Hex) { [Drawing.ColorTranslator]::FromHtml($Hex) }
$form=New-Object Windows.Forms.Form
$form.Text='SurvivalStarter • Installer 2.5.0'
$form.StartPosition='CenterScreen'
$form.ClientSize=[Drawing.Size]::new(900,660)
$form.MinimumSize=[Drawing.Size]::new(916,699)
$form.BackColor=Color '#10191C'
$form.ForeColor=Color '#E3EBEC'
$form.Font=[Drawing.Font]::new('Segoe UI',10)

# Add a label with coordinates and consistent font.
function New-Label([string]$Text,[int]$X,[int]$Y,[int]$W,[int]$H) {
    $l=New-Object Windows.Forms.Label
    $l.Text=$Text; $l.Location=[Drawing.Point]::new($X,$Y); $l.Size=[Drawing.Size]::new($W,$H)
    $l.ForeColor=Color '#C6D5D5'
    $form.Controls.Add($l)
    return $l
}

# Add a resizable path field.
function New-PathBox([string]$Text,[int]$Y) {
    $b=New-Object Windows.Forms.TextBox
    $b.Text=$Text; $b.Location=[Drawing.Point]::new(24,$Y); $b.Size=[Drawing.Size]::new(730,28)
    $b.Anchor='Top,Left,Right'; $b.BackColor=Color '#213035'; $b.ForeColor=Color '#F0F6F5'; $b.BorderStyle='FixedSingle'
    $form.Controls.Add($b)
    return $b
}

# Add a styled action button.
function New-Button([string]$Text,[int]$X,[int]$Y,[int]$W,[string]$Background='#26383C') {
    $b=New-Object Windows.Forms.Button
    $b.Text=$Text; $b.Location=[Drawing.Point]::new($X,$Y); $b.Size=[Drawing.Size]::new($W,37)
    $b.FlatStyle='Flat'; $b.FlatAppearance.BorderSize=0; $b.BackColor=Color $Background
    $b.ForeColor=Color '#F2F7F6'
    $form.Controls.Add($b)
    return $b
}

$title=New-Label 'SurvivalStarter' 24 16 600 38
$title.Font=[Drawing.Font]::new('Segoe UI',24,[Drawing.FontStyle]::Bold)
$title.ForeColor=Color '#E5F4ED'
$null=New-Label 'Aktualizacje z GitHub • Unreal Engine 5.9 • kopie zapasowe' 25 58 820 24
$null=New-Label 'Katalog projektu (obok SurvivalStarter.uproject)' 24 98 600 23
$known=Join-Path $env:USERPROFILE 'Downloads\vg2_dzikieziemie-chatgpt-ue59-survival-starter\unreal\SurvivalStarter'
$default=if(Test-Path -LiteralPath (Join-Path $known 'SurvivalStarter.uproject')) {$known} else {Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'SurvivalStarter'}
$project=New-PathBox $default 125
$browseProject=New-Button 'Wybierz…' 770 120 105
$browseProject.Anchor='Top,Right'
$null=New-Label 'Katalog Unreal Engine 5.9' 24 162 600 23
$engine=New-PathBox 'D:\EPIC\UE_5.9' 189
$browseEngine=New-Button 'Wybierz…' 770 184 105
$browseEngine.Anchor='Top,Right'

$check=New-Button 'Sprawdź aktualizacje' 24 235 194 '#365A56'
$update=New-Button 'Aktualizuj i uruchom' 230 235 205 '#167A51'
$backup=New-Button 'Backup' 447 235 112
$launch=New-Button 'Kompiluj i uruchom' 571 235 184
$restore=New-Button 'Odtwórz kopię' 24 284 194
$openLogs=New-Button 'Otwórz raporty' 230 284 185
$openUELogs=New-Button 'Logi Unreal Engine' 427 284 185
$rtx=New-Button 'Profil RTX 4060' 624 284 251 '#257448'
$status=New-Label 'Gotowy — wybierz projekt i sprawdź aktualizacje.' 24 336 760 26
$status.Anchor='Top,Left,Right'
$status.ForeColor=Color '#89D1AA'
$percentLabel=New-Label '0%' 788 333 88 30
$percentLabel.Anchor='Top,Right'
$percentLabel.TextAlign='MiddleRight'
$percentLabel.ForeColor=Color '#89D1AA'
$percentLabel.Font=[Drawing.Font]::new('Segoe UI',14,[Drawing.FontStyle]::Bold)
$progress=New-Object Windows.Forms.ProgressBar
$progress.Location=[Drawing.Point]::new(24,366);$progress.Size=[Drawing.Size]::new(852,12)
$progress.Anchor='Top,Left,Right';$progress.Style='Continuous';$progress.Value=0
$form.Controls.Add($progress)
$log=New-Object Windows.Forms.TextBox
$log.Location=[Drawing.Point]::new(24,385);$log.Size=[Drawing.Size]::new(852,247)
$log.Anchor='Top,Bottom,Left,Right';$log.Multiline=$true;$log.ReadOnly=$true;$log.ScrollBars='Both'
$log.WordWrap=$false;$log.BackColor=Color '#0C1315';$log.ForeColor=Color '#D2E0DD'
$log.Font=[Drawing.Font]::new('Consolas',9)
$log.Text="Kliknij Aktualizuj i uruchom lub Sprawdź aktualizacje. Lista ADD/REPLACE pojawi się tutaj.`r`nLog GUI: $script:GuiLog`r`nLog startowy: $env:SS_GUI_STARTUP"
$form.Controls.Add($log)
$update.Enabled=$true

# Browse for directories; manually typed paths can also refer to a new project folder.
function Choose-Folder([string]$Prompt,[string]$Initial='') {
    $dialog=New-Object Windows.Forms.FolderBrowserDialog
    $dialog.Description=$Prompt
    if ($Initial -and (Test-Path -LiteralPath $Initial -PathType Container)) {$dialog.SelectedPath=$Initial}
    try {if($dialog.ShowDialog($form) -eq [Windows.Forms.DialogResult]::OK) {return $dialog.SelectedPath}}
    finally {$dialog.Dispose()}
}

# Quote Windows native arguments; reject double quotes and trailing separators.
function Quote-Arg([string]$Value) {
    if ($Value.Contains('"') -or $Value -match '[\r\n]') {throw 'Invalid argument'}
    if ($Value.EndsWith('\')) {$Value=$Value.TrimEnd('\')}
    return ('"'+$Value+'"')
}

# Invalidate the prior preview any time the selected paths change.
function Reset-Plan {
    $script:PlanCommit=''; $script:PlanToken=''; $script:PlanSource=''; $update.Enabled=$true
}

# Set controls enabled/disabled while the worker is active.
function Set-Busy([bool]$Busy) {
    foreach ($c in @($project,$engine,$browseProject,$browseEngine,$check,$backup,$launch,$restore,$rtx)) {$c.Enabled=-not $Busy}
    $update.Enabled=-not $Busy
    if($Busy) {
        $start=if($script:JobMode -eq 'Update'){8}else{0}
        Set-Percent $start
    }
}

# Keep the numeric label synchronized with the native bar, including completion and retry.
function Set-Percent([int]$Number) {
    $progress.Value=[Math]::Max(0,[Math]::Min(100,$Number))
    $percentLabel.Text="$($progress.Value)%"
}

# Accept only this worker's complete stage reports. Ignore partial reads and decreasing counters.
function Read-Stage {
    $path=Join-Path $script:JobDir 'Progress.log'
    try {
        $last=Get-Content -LiteralPath $path -Encoding UTF8 -Tail 1 -ErrorAction Stop
        if([string]$last -match '^(\d{1,2})\|([^|\r\n]{1,125})$') {
            $number=[int]$Matches[1]
            $caption=$Matches[2]
            if($script:JobMode -eq 'Preview' -and -not $script:UpdateRequested) {$number*=10}
            if($number -ge $progress.Value -and $number -lt 100) {
                Set-Percent $number
                $status.Text=$caption
            }
        }
    } catch {return}
}

# Display errors in the log and an actionable status line.
function Show-Failure([string]$Message) {
    Write-GuiLog ('ERROR: '+$Message)
    $status.Text='Błąd — zobacz log.'; $status.ForeColor=Color '#F6AE91'
    $log.AppendText("`r`nERROR: $Message`r`n")
}

# Ask for explicit approval from the user; no unattended code execution.
function Confirm-Gui([string]$Message) {
    return ([Windows.Forms.MessageBox]::Show($form,$Message,'Potwierdź operację','YesNo','Question') -eq [Windows.Forms.DialogResult]::Yes)
}

# Start a separate PowerShell worker with captured stdout/stderr in a unique report folder.
function Start-Worker([string]$Mode,[string[]]$Extra=@()) {
    if($ForceOffline -and $Mode -eq 'Preview') {$Extra+=@('-OfflineRelease')}
    if($script:Worker) {throw 'Operation already running'}
    if(-not $project.Text.Trim() -or -not $engine.Text.Trim()) {throw 'Wskaż katalog projektu i silnika'}
    $projectPath=[IO.Path]::GetFullPath($project.Text.Trim())
    $enginePath=[IO.Path]::GetFullPath($engine.Text.Trim())
    $script:JobDir=Join-Path $script:BaseReports ((Get-Date -Format yyyyMMdd-HHmmss)+'-'+[Guid]::NewGuid().ToString('N').Substring(0,6))
    New-Item -ItemType Directory -Force -Path $script:JobDir | Out-Null
    $script:JobMode=$Mode
    Write-GuiLog "Starting $Mode in $script:JobDir"
    $argsList=@('-NoProfile','-ExecutionPolicy','Bypass','-NonInteractive','-File',(Quote-Arg (Join-Path $PSScriptRoot 'Installer.ps1')),'-Mode',$Mode,'-ProjectPath',(Quote-Arg $projectPath),'-EnginePath',(Quote-Arg $enginePath),'-ReportDirectory',(Quote-Arg $script:JobDir))
    $argsList+=$Extra
    $log.Clear()
    $log.Text="Raporty: $script:JobDir`r`n"
    if($Mode -eq 'Preview') {Reset-Plan}
    $status.Text="Operacja: $Mode • trwa…"; $status.ForeColor=Color '#89D1AA'
    Set-Busy $true
    try {
        $script:Worker=Start-Process -FilePath $script:PowerShell -ArgumentList ($argsList -join ' ') -RedirectStandardOutput (Join-Path $script:JobDir 'stdout.log') -RedirectStandardError (Join-Path $script:JobDir 'stderr.log') -WindowStyle Hidden -PassThru
        # Acquire the process handle while it is alive, preserving ExitCode availability.
        $null=$script:Worker.Handle
    } catch {
        if(-not $script:Worker) {Set-Busy $false}
        throw
    }
}

# Read concurrently written logs, retaining originals and limiting GUI text size.
function Read-WorkerLog([string]$Name) {
    if(-not $script:JobDir) {return ''}
    $path=Join-Path $script:JobDir $Name
    try {if(Test-Path -LiteralPath $path) {return [string](Get-Content -LiteralPath $path -Raw -ErrorAction Stop)}}
    catch {return ''}
    return ''
}

# Read the worker's atomic plan receipt; reject malformed/missing receipts.
function Read-PreviewReceipt([string]$Directory) {
    $file=Join-Path $Directory 'Preview.json'
    if(-not (Test-Path -LiteralPath $file -PathType Leaf)) {throw 'Brak potwierdzenia Preview.json'}
    $receipt=Get-Content -LiteralPath $file -Raw | ConvertFrom-Json
    if($receipt.Commit -cnotmatch '^[0-9a-f]{40}$' -or $receipt.Token -cnotmatch '^[0-9a-f]{64}$') {throw 'Niepoprawne identyfikatory planu'}
    if($receipt.Source -cnotin @('Online','Offline')) {throw 'Niepoprawne źródło aktualizacji'}
    return $receipt
}

# One explicit confirmation always precedes mutation, including automatic preview.
function Confirm-Update {
    if(-not $script:PlanToken) {throw 'Brak poprawnego planu aktualizacji'}
    $sourceNote=if($script:PlanSource -ceq 'Offline') {"TRYB OFFLINE: wersja dołączona do instalatora; nie sprawdzono najnowszego commitu GitHub.`r`n"} else {''}
    if(Confirm-Gui ($sourceNote+"Zatwierdzasz wymienione pliki ADD/REPLACE, backup (bez katalogów tymczasowych Intermediate i DerivedDataCache), kompilację, import grafiki do SurvivalArt i uruchomienie? GAŁĄŹ TESTOWA GitHub.`r`nCommit: "+$script:PlanCommit)) {
        $extra=@('-Approved','-PinnedCommit',$script:PlanCommit,'-ApprovedPlan',$script:PlanToken)
        if(Confirm-Gui 'Zastosować profil RTX 4060 (DX12, SM6, Nanite, Lumen programowy i TSR)? Zapisze kopię DefaultEngine.ini. Pierwsze uruchomienie może wymagać kompilacji shaderów. Wybierz Nie, aby zachować ustawienia.') {$extra+=@('-RtxProfile')}
        if($script:PlanSource -ceq 'Offline') {$extra+=@('-OfflineRelease')}
        Start-Worker 'Update' $extra
    } else {Set-Percent 0; $status.Text='Anulowano aktualizację.'; Write-GuiLog 'Update declined'}
}

# Refresh worker status on a UI timer. Always release GUI controls at completion.
function Poll-Worker {
    if(-not $script:Worker) {return}
    Read-Stage
    $out=Read-WorkerLog 'stdout.log'; $err=Read-WorkerLog 'stderr.log'
    $display="Raporty: $script:JobDir`r`n"+$out
    if($err) {$display+="`r`n--- STDERR ---`r`n"+$err}
    if($display.Length -gt 120000) {$display=$display.Substring($display.Length-120000)}
    if($log.Text -ne $display) {$log.Text=$display;$log.SelectionStart=$log.TextLength;$log.ScrollToCaret()}
    if(-not $script:Worker.HasExited) {return}
    $code=$null
    $mode=$script:JobMode
    $requested=$script:UpdateRequested
    $script:UpdateRequested=$false
    try {
        $script:Worker.WaitForExit()
        try {$code=$script:Worker.ExitCode} catch {Write-GuiLog ('ExitCode unavailable: '+$_.Exception.Message)}
        Write-GuiLog "Completed $mode. ExitCode=$code"
        if($mode -eq 'Preview' -and ($null -eq $code -or $code -eq 0)) {
            $receipt=Read-PreviewReceipt $script:JobDir
            if($requested) {Set-Percent 8} else {Set-Percent 100}
            $script:PlanCommit=$receipt.Commit; $script:PlanToken=$receipt.Token; $script:PlanSource=$receipt.Source
            $status.Text=if($receipt.Source -ceq 'Offline') {"Plan OFFLINE: $($receipt.Changes) zmian. Wersja z paczki."} else {"Plan gotowy: $($receipt.Changes) zmian. Przejrzyj listę i zatwierdź."}
            $status.ForeColor=Color '#89D1AA'
        } elseif($code -eq 0) {
            Reset-Plan
            Set-Percent 100
            $status.Text=if($mode -in @('Backup','Restore')) {'Kopia gotowa i sprawdzona.'} else {'Instalator zakończył pracę. Sprawdź okno edytora.'}
            $status.ForeColor=Color '#89D1AA'
        } else {
            Reset-Plan
            throw "Operacja nie powiodła się lub brak kodu zakończenia ($code). Sprawdź raporty."
        }
    } catch {
        Reset-Plan
        Show-Failure $_.Exception.Message
        if(-not $SelfTest -and $script:JobDir){
            $timer.Stop()
            try {
                . (Join-Path $PSScriptRoot 'Installer-Reports.ps1')
                Request-InstallerReport $script:JobDir $mode
            } catch { Write-GuiLog 'Report unavailable. Original logs retained.' }
            finally { $timer.Start() }
        }
    }
    finally {
        $script:Worker.Dispose();$script:Worker=$null
        Set-Busy $false
    }
    if($mode -eq 'Preview' -and $requested -and $script:PlanToken) {try {Confirm-Update} catch {Show-Failure $_.Exception.Message}}
}

$project.Add_TextChanged({Reset-Plan})
$engine.Add_TextChanged({Reset-Plan})
$browseProject.Add_Click({try {$p=Choose-Folder 'Wybierz folder SurvivalStarter' $project.Text;if($p){$project.Text=$p}}catch{Show-Failure $_.Exception.Message}})
$browseEngine.Add_Click({try {$p=Choose-Folder 'Wybierz folder Unreal Engine 5.9' $engine.Text;if($p){$engine.Text=$p}}catch{Show-Failure $_.Exception.Message}})
$check.Add_Click({try {Start-Worker 'Preview'}catch{Show-Failure $_.Exception.Message}})
$update.Add_Click({
    try {
        Write-GuiLog 'Update button clicked'
        if(-not $script:PlanToken) {
            $script:UpdateRequested=$true
            Start-Worker 'Preview'
        } else {Confirm-Update}
    } catch {$script:UpdateRequested=$false;Show-Failure $_.Exception.Message}
})
# Read status before requesting consent. No network, compilation or editor launch.
$rtx.Add_Click({
    try {
        $folder=[IO.Path]::GetFullPath($project.Text.Trim())
        $ini=Get-GladeIni $folder
        Write-GuiLog "RTX profile check $ini"
        if(!(Test-GladeProfile $folder)) {
            if(!(Confirm-Gui "Plik różni się od profilu RTX 4060.`r`n$ini`r`n`r`nZapisać kopię i ustawić DX12, SM6, Nanite, Lumen programowy i TSR? Bez kompilacji i uruchamiania gry.")) {return}
            if(Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue) {throw 'Zamknij Unreal Editor i ponów próbę.'}
            Set-GladeProfile $folder
            Reset-Plan
        }
        if(!(Test-GladeProfile $folder)) {throw 'Nie udało się potwierdzić zapisu profilu.'}
        $status.Text='Profil RTX 4060 potwierdzony w DefaultEngine.ini'
        Write-GuiLog $status.Text
        $log.AppendText("`r`n$($status.Text) — $ini`r`n")
        [void][Windows.Forms.MessageBox]::Show($form,"$($status.Text)`r`n$ini`r`nUstawienia zostaną odczytane przy starcie edytora.",'RTX 4060')
    } catch {Show-Failure $_.Exception.Message}
})
$backup.Add_Click({try {if(Confirm-Gui 'Wykonać pełną kopię projektu, w tym Content i Saved?'){Start-Worker 'Backup' @('-Approved')}}catch{Show-Failure $_.Exception.Message}})
$launch.Add_Click({try {if(Confirm-Gui 'Skompilować lokalny projekt, zaimportować brakujące grafiki SurvivalArt i uruchomić Unreal Engine?'){Start-Worker 'Launch' @('-Approved')}}catch{Show-Failure $_.Exception.Message}})
$restore.Add_Click({
    try {
        $src=Choose-Folder 'Wybierz folder kopii zapasowej'
        if(-not $src){return}
        $dst=Choose-Folder 'Wybierz NOWY PUSTY folder odtwarzania (możesz utworzyć go w oknie)'
        if(-not $dst){return}
        if(Confirm-Gui "Odtworzyć kopię do $dst? Oryginalny projekt nie zostanie zastąpiony.") {
            Start-Worker 'Restore' @('-Approved','-RestoreSource',(Quote-Arg $src),'-RestoreDestination',(Quote-Arg $dst))
        }
    } catch {Show-Failure $_.Exception.Message}
})
$openLogs.Add_Click({try {$p=if($script:JobDir){$script:JobDir}else{$script:BaseReports};Start-Process explorer.exe -ArgumentList (Quote-Arg $p)}catch{Show-Failure $_.Exception.Message}})
$openUELogs.Add_Click({try {$p=Join-Path $project.Text 'Saved\Logs';if(-not(Test-Path -LiteralPath $p)){throw 'Unreal Engine nie utworzył jeszcze Saved\Logs'};Start-Process explorer.exe -ArgumentList (Quote-Arg $p)}catch{Show-Failure $_.Exception.Message}})

$timer=New-Object Windows.Forms.Timer
$timer.Interval=500
$timer.Add_Tick({try {Poll-Worker}catch{Show-Failure $_.Exception.Message}})
$form.Add_FormClosing({param($sender,$eventArgs) if($script:Worker -and -not $script:Worker.HasExited){$eventArgs.Cancel=$true;[void][Windows.Forms.MessageBox]::Show($form,'Poczekaj na zakończenie operacji, aby nie przerwać backupu lub aktualizacji.','Operacja trwa')}})
# Smoke test verifies the real window and initial state without contacting GitHub.
if($SelfTest) {
    if(-not $update.Enabled -or $form.Controls.Count -lt 15 -or $engine.Text -ne 'D:\EPIC\UE_5.9') {throw 'GUI initial-state test failed'}
    # Test receipt acceptance and rejection without network or project mutation.
    $fixture=Join-Path $script:BaseReports ('Smoke-'+[Guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $fixture | Out-Null
    try {
        @{Commit=('a'*40);Token=('b'*64);Changes=13;Source='Online'} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $fixture 'Preview.json') -Encoding UTF8
        $result=Read-PreviewReceipt $fixture
        if($result.Changes -ne 13 -or $result.Token -cne ('b'*64)) {throw 'Receipt test failed'}
        '{}' | Set-Content -LiteralPath (Join-Path $fixture 'Preview.json')
        $rejected=$false
        try {Read-PreviewReceipt $fixture | Out-Null} catch {$rejected=$true}
        if(-not $rejected){throw 'Invalid receipt was accepted'}
        Set-Busy $true
        if($rtx.Enabled -or $update.Enabled){throw 'Button must be disabled while busy'}
        Set-Busy $false
        if(-not $rtx.Enabled -or -not $update.Enabled){throw 'Button must be enabled after completion'}
        # Exercise the completion path with a real child process and synthetic receipt.
        @{Commit=('a'*40);Token=('b'*64);Changes=13;Source='Online'} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $fixture 'Preview.json') -Encoding UTF8
        # Exercise the actual progress channel, stale reports and the successful receipt.
        $script:JobDir=$fixture; $script:JobMode='Update'
        $script:StageFile=Join-Path $fixture 'Progress.log'
        Set-Busy $true
        Send-Stage 35 'Test plików'
        Read-Stage
        if($progress.Value -ne 35 -or $percentLabel.Text -ne '35%' -or $status.Text -ne 'Test plików'){throw 'Stage display failed'}
        Send-Stage 20 'Stale'
        Read-Stage
        Set-Busy $false
        if($progress.Value -ne 35){throw 'Stage regressed'}
        $script:JobMode='Preview'
        $script:Worker=Start-Process -FilePath $script:PowerShell -ArgumentList '-NoProfile -NonInteractive -Command "exit 0"' -WindowStyle Hidden -PassThru
        $null=$script:Worker.Handle
        Set-Busy $true
        if(-not $script:Worker.WaitForExit(15000)){throw 'Synthetic process did not finish'}
        Poll-Worker
        if($progress.Value -ne 100 -or $percentLabel.Text -ne '100%'){throw 'Completion missing'}
        if($script:Worker -or -not $update.Enabled -or $script:PlanToken -cne ('b'*64)){throw 'Preview completion regression'}
        Reset-Plan
    } finally {Remove-Item -LiteralPath $fixture -Recurse -Force}
    $script:SmokeShown=$false
    $form.Add_Shown({$script:SmokeShown=$true;$form.Close()})
} else {
    $form.Add_Shown({$timer.Start();if($AutoPreview){try{Start-Worker 'Preview'}catch{Show-Failure $_.Exception.Message}}})
}
Write-Output 'GUI initialized; opening window' 
try {[void]$form.ShowDialog()} finally {$timer.Stop();$timer.Dispose();$form.Dispose()}

if($SelfTest) {if(-not $script:SmokeShown){throw 'GUI was not shown'};Write-Output 'PASS: WinForms window opened and closed'}
