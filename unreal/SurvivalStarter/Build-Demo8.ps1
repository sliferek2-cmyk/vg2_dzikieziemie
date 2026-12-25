[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [string]$Archive = (Join-Path $PSScriptRoot 'Saved\Demo8'),
    [switch]$Tests
)
$ErrorActionPreference = 'Stop'
$Project = Join-Path $PSScriptRoot 'SurvivalStarter.uproject'
$Batch = Join-Path $EngineRoot 'Engine\Build\BatchFiles'
$Build = Join-Path $Batch 'Build.bat'
$Uat = Join-Path $Batch 'RunUAT.bat'
$Archive = [IO.Path]::GetFullPath($Archive)
if (!(Test-Path -LiteralPath $Build)) { throw "EngineRoot must contain Engine\Build\BatchFiles\Build.bat" }
foreach ($Name in 'SurvivalStarterEditor','SurvivalStarter') {
    & $Build $Name Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE
    if ($LASTEXITCODE) { throw "Build failed for $Name ($LASTEXITCODE)" }
}
if ($Tests) {
    $Temp = Join-Path $PSScriptRoot 'Saved\PortableTests'
    New-Item -ItemType Directory -Force -Path $Temp | Out-Null
    Push-Location $Temp
    try {
        foreach ($Test in Get-ChildItem (Join-Path $PSScriptRoot 'tests\portable') -Filter '*_test.cpp') {
            & cl.exe /nologo /FC /EHsc /std:c++17 /utf-8 "/I$PSScriptRoot\Source\SurvivalStarter" $Test.FullName
            if ($LASTEXITCODE) { throw "Compile failed for $($Test.Name)" }
            & (Join-Path $Temp ($Test.BaseName + '.exe'))
            if ($LASTEXITCODE) { throw "Test failed for $($Test.Name)" }
        }
    } finally { Pop-Location }
}
# Generate WPO variants in a separate, ignored content folder. Never edit the original uassets.
$Editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
# Feed the packaged build the same generated equipment and orc shaders as the live Valley.
foreach ($Generator in 'ImportSurvivalArt','EquipmentLibrary') {
    $Source = Join-Path $PSScriptRoot "Art\$Generator.py"
    & $Editor $Project -DZOrcs -run=pythonscript "-script=$Source" -unattended -nop4 -nosplash -AllowCommandletRendering -RenderOffscreen
    if ($LASTEXITCODE) { throw "Asset generator failed: $Generator" }
}
foreach ($Finish in 'Iron','Bronze','Hide') {
    if (!(Test-Path "$PSScriptRoot\Content\SurvivalArt\Materials\M_DZPatina$Finish.uasset")) { throw "Missing $Finish finish" }
}
$WindScript = Join-Path $PSScriptRoot 'Art\TreeWind.py'
$WindLog = Join-Path $PSScriptRoot 'Saved\Logs\TreeWind.log'
if (Test-Path -LiteralPath $WindLog) { Remove-Item -LiteralPath $WindLog }
& $Editor $Project -run=pythonscript "-script=$WindScript" "-abslog=$WindLog" -unattended -nop4 -nosplash -AllowCommandletRendering -RenderOffscreen
if ($LASTEXITCODE -ne 0 -or !(Select-String -LiteralPath $WindLog -SimpleMatch 'DZ_TREE_WIND_COMPLETE' -Quiet)) {
    throw "Pine WPO generation failed; check $WindLog"
}
& $Uat BuildCookRun "-project=$Project" -noP4 -platform=Win64 -clientconfig=Development -skipbuild -skipbuildeditor -cook '-map=/Game/Maps/SurvivalMap+/Game/Maps/R11SecretTest' "-CookDir=$PSScriptRoot\Content\SurvivalArt" -stage -pak -archive "-archivedirectory=$Archive" -nodebuginfo -unattended -utf8output
if ($LASTEXITCODE) { throw "Packaging failed ($LASTEXITCODE)" }
$Game = Join-Path $Archive 'Windows'
$Content = Join-Path $Game 'SurvivalStarter\Content'
foreach ($Asset in @('IronOrc.dzb','DZRide.bin','tarantula.dzb','werewolf.dzb','horned-demon.dzb','antler-wraith.dzb') + @(0..6 | ForEach-Object {"Catalogue$_.bgra"})) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "Content\$Asset") -Destination $Content -Force
}
foreach ($Start in @{'0-Dom-50m2'='SurvivalMap -Dom50'; '1-Dolina'='SurvivalMap'; '2-Tunele-R11'='R11SecretTest'; '3-Dolina-1km'='SurvivalMap -Dolina1000'; 'START-Dzikie-Ziemie'='SurvivalMap -Dolina1000'; '4-Arena'='SurvivalMap -Dolina1000 -DuelArena'}.GetEnumerator()) {
    @('@echo off','cd /d "%~dp0"',('start "" "SurvivalStarter.exe" /Game/Maps/'+$Start.Value+' -DZOrcs -dx11')) | Set-Content -LiteralPath (Join-Path $Game ($Start.Key+'.bat')) -Encoding Ascii
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Demo8-sterowanie.txt') -Destination (Join-Path $Game 'CZYTAJ.txt') -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Demo8-assets.md') -Destination $Game -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Bestiary-Credits.txt') -Destination $Game -Force
# Build the illustrated skill tree on Windows without requiring a separate editor import.
if (!('SkillArt' -as [type])) {
    Add-Type -TypeDefinition (Get-Content (Join-Path $PSScriptRoot 'Tools\SkillArt.cs') -Raw -Encoding UTF8) -ReferencedAssemblies System.Drawing
}
(New-Object SkillArt).Build((Join-Path $Content 'SkillArt.bgra'))
Write-Output "DEMO8 OK $Game"
