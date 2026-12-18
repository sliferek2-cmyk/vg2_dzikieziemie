# Windows-only test: WSH launches the hidden PowerShell entry point and writes startup receipt.
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$logDir=Join-Path $env:LOCALAPPDATA 'SurvivalStarterInstaller\Startup'
$wscript=Join-Path $env:SystemRoot 'System32\wscript.exe'

# Wait for proof from the newly launched process, not merely WScript exit code.
function Wait-StartupReceipt([string]$Launcher,[string]$Flag) {
    $old=@(Get-ChildItem -LiteralPath $logDir -Filter 'startup-*.log' -ErrorAction SilentlyContinue | Select-Object -ExpandProperty FullName)
    $script=Join-Path $root $Launcher
    $p=Start-Process -FilePath $wscript -ArgumentList ('"'+$script+'" '+$Flag) -PassThru -WindowStyle Hidden
    if(-not $p.WaitForExit(15000) -or $p.ExitCode -ne 0){throw 'WSH launcher failed'}
    $expected=if($Flag -eq '-PreflightOnly'){'Preflight exit code: 0'}else{'GUI exit code: 0'}
    $deadline=(Get-Date).AddSeconds(45)
    do {
        $fresh=@(Get-ChildItem -LiteralPath $logDir -Filter 'startup-*.log' -ErrorAction SilentlyContinue | Where-Object {$old -notcontains $_.FullName})
        foreach($file in $fresh) {
            $contents=Get-Content -LiteralPath $file.FullName -Raw -ErrorAction SilentlyContinue
            if ($contents -match 'ERROR:'){throw "Launcher failed. See $($file.FullName)"}
            if ($contents -match 'PowerShell syntax preflight OK' -and $contents -match $expected){return $file.FullName}
        }
        Start-Sleep -Milliseconds 250
    } while((Get-Date) -lt $deadline)
    throw 'No new successful startup receipt within 45 seconds'
}

# GUI self-test includes the actual WinForms window and worker receipt; no project/network changes.
foreach($launcher in @('START.vbs','START-OFFLINE.vbs','UPDATE-AND-RUN.vbs')) {
    $receipt=Wait-StartupReceipt $launcher '-PreflightOnly'
    Write-Output "PASS: $launcher preflight and receipt $receipt"
}
$receipt=Wait-StartupReceipt 'START.vbs' '-SelfTest'
Write-Output "PASS: WSH GUI smoke receipt $receipt"
Write-Output 'Manual visual test still required: confirm no console window flashes or remains visible.'
