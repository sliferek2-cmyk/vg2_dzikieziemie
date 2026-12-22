# Local tests only. Never invoke a real GitHub client or open a browser.
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '..\Installer-Reports.ps1')
$dir=Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString())
[void][IO.Directory]::CreateDirectory($dir)
try {
    if((Get-ReportFacts 'GitHub API HTTP 429') -ne 'HTTP 429'){throw 'HTTP'}
    if(Get-ReportFacts 'secret=PRIVATE'){throw 'leak'}
    $line='C:\Users\PRIVATE\SurvivalHUD.cpp(33,19): error C2248: PRIVATE'
    [IO.File]::WriteAllLines((Join-Path $dir 'Build.log'),[string[]]@($line,$line),[Text.Encoding]::Unicode)
    $body=New-InstallerSummary $dir 'Update'
    if($body -match 'PRIVATE' -or ([regex]::Matches($body,'C2248 SurvivalHUD.cpp L33')).Count -ne 1){throw 'summary'}
    # Force the browser fallback without network access.
    function Get-Command {return $null}
    # Record the URL instead of opening it.
    function Start-Process($FilePath){$script:Link=$FilePath}
    $null=Send-InstallerSummary $body
    if($script:Link -notlike 'https://github.com/sliferek2-cmyk/vg2_dzikieziemie/issues/new?*'){throw 'target'}
    # Model the publication decision for both paths.
    function Confirm-Gui($Message){return $false}
    $script:Link=''
    Request-InstallerReport $dir 'Update'
    if($script:Link -or [IO.File]::ReadAllText((Join-Path $dir 'GitHub-report.txt')) -ne $body){throw 'decline'}
    # Model an authenticated CLI success.
    function Get-Command {return @{Source='FakeIssue'}}
    # Stub the issue response and capture the supplied stdin.
    function FakeIssue {$script:Received=$input | Out-String; $global:LASTEXITCODE=0; return 'https://github.com/sliferek2-cmyk/vg2_dzikieziemie/issues/123'}
    if((Send-InstallerSummary $body) -notlike '*/issues/123' -or $script:Received.Trim() -ne $body){throw 'CLI'}
    'PASS installer reports'
} finally {Remove-Item -LiteralPath $dir -Recurse -Force}
