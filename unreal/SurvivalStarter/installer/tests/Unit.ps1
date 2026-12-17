# Unit and synthetic integration checks on Windows; does not contact GitHub or launch Unreal.
$ErrorActionPreference='Stop'
. "$PSScriptRoot\..\Installer-Core.ps1"
$root=Join-Path ([IO.Path]::GetTempPath()) ('SurvivalInstallerTests-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $root | Out-Null
$script:LogFile=Join-Path $root 'Test.log'
$script:Count=0

# Report assertion failures immediately.
function Assert-Test($Condition,[string]$Label) {
    if (-not $Condition) {throw "FAIL: $Label"}
    $script:Count++
    Write-Host "PASS: $Label"
}
# Expect a terminating error from a test operation.
function Assert-Throws([scriptblock]$Operation,[string]$Label) {
    $caught=$false
    try {& $Operation | Out-Null} catch {$caught=$true}
    Assert-Test $caught $Label
}
# Write exact fixture bytes without BOM.
function Write-Fixture([string]$Path,[string]$Text) {
    New-Item -ItemType Directory -Force -Path (Split-Path $Path -Parent) | Out-Null
    [IO.File]::WriteAllText($Path,$Text,(New-Object Text.UTF8Encoding($false)))
}
try {
    Assert-Test (Test-ManagedPath 'Source/SurvivalStarter/Tests/SurvivalVitalsTests.cpp') 'accept C++ source'
    Assert-Test (Test-ManagedPath 'Source/SurvivalStarterEditor.Target.cs') 'accept target'
    Assert-Test (Test-ManagedPath 'Config/DefaultInput.ini') 'accept input config'
    Assert-Test (Test-ManagedPath 'SurvivalStarter.uproject') 'accept descriptor'
    foreach ($bad in @('../outside.cpp','Source/../bad.cpp','Source/CON.cpp','Source/a.. /test.h','Content/Map.uasset','Saved/a.sav','Source/a.exe','Source/a.cpp:evil','/Source/a.cpp','Source//a.cpp','Source/a./b.cpp')) {
        Assert-Test (-not (Test-ManagedPath $bad)) "reject $bad"
    }
    Assert-Throws {Get-ManagedFile $root '../escape.cpp'} 'path escape blocked'
    Assert-Test ((Get-ManagedFile $root 'Source/test.cpp') -eq (Join-Path $root 'Source\test.cpp')) 'normal path resolution'
    Assert-PlainPath $root; Assert-PlainTree $root
    $hello=Join-Path $root 'hello'
    Write-Fixture $hello "hello`n"
    Assert-Test ((Get-GitBlobSha $hello) -ceq 'ce013625030ba8dba906f756967f9e9ca394464a') 'Git blob hash known vector'
    Assert-Throws {Assert-GitSha 'not-a-sha'} 'invalid SHA rejected'
    Assert-Throws {Assert-BatchPath 'C:\bad%path%\test.bat'} 'batch injection blocked'
    $entry=[pscustomobject]@{path='Source/test.cpp';sha=(Get-GitBlobSha $hello);type='blob';mode='100644';size=6}
    $unexpected=[pscustomobject]@{path='Content/World.uasset';sha=$entry.sha;type='blob';mode='100644';size=6}
    Assert-Test (@(Select-RemoteFiles @($entry,$unexpected)).Count -eq 1) 'unmanaged files excluded'
    Assert-Throws {Select-RemoteFiles @($entry,$entry)} 'duplicate path rejected'
    $link=[pscustomobject]@{path='Source/test.cpp';sha=$entry.sha;type='blob';mode='120000';size=6}
    Assert-Throws {Select-RemoteFiles @($link)} 'symlink entry rejected'

    # Full backup / apply / restore synthetic end-to-end.
    $project=Join-Path $root 'Project'
    $stage=Join-Path $root 'Stage'
    Write-Fixture (Join-Path $project 'SurvivalStarter.uproject') '{}'
    Write-Fixture (Join-Path $project 'Config\DefaultEngine.ini') 'LocalMap=MyWorld'
    Write-Fixture (Join-Path $project 'Content\MyWorld.uasset') 'local map'
    Write-Fixture (Join-Path $project 'Saved\Save.sav') 'local save'
    Write-Fixture (Join-Path $project 'Source\test.cpp') 'old'
    Write-Fixture (Join-Path $stage 'Config\DefaultEngine.ini') 'Map=Upstream'
    Write-Fixture (Join-Path $stage 'Source\test.cpp') 'new'
    Write-Fixture (Join-Path $stage 'Source\added.cpp') 'added'
    $files=@(foreach($relative in @('Config/DefaultEngine.ini','Source/test.cpp','Source/added.cpp')) {
        $path=Get-ManagedFile $stage $relative
        [pscustomobject]@{Path=$relative;Sha=(Get-GitBlobSha $path);Size=(Get-Item -LiteralPath $path).Length}
    })
    $remote=[pscustomobject]@{Commit=('a'*40);Files=$files}
    $changes=@(Get-Changes $remote $project)
    Assert-Test ($changes.Count -eq 2) 'preserves existing engine config'
    $token=Get-PlanToken $remote.Commit $changes
    Assert-Test ($token -cmatch '^[0-9a-f]{64}$') 'valid approval token'
    Assert-Test ($token -ceq (Get-PlanToken $remote.Commit @($changes[1],$changes[0]))) 'token stable under reordering'
    Assert-Test ($token -cne (Get-PlanToken ('b'*40) $changes)) 'token binds commit'
    Write-Fixture (Join-Path $project 'Source\test.cpp') 'changed locally'
    Assert-Test ($token -cne (Get-PlanToken $remote.Commit @(Get-Changes $remote $project))) 'token binds local content'
    $attempt=New-Object 'System.Collections.Generic.List[object]'
    Assert-Throws {Apply-Staged @($changes | Where-Object Path -eq 'Source/test.cpp') $stage $project $attempt} 'changed local file rejected'
    Assert-Test ($attempt.Count -eq 0) 'local edit untouched'
    Write-Fixture (Join-Path $project 'Source\test.cpp') 'old' 
    Assert-Throws {Copy-FullProject $project (Join-Path $project 'Nested')} 'backup inside root rejected'
    $backup=New-ProjectBackup $project $changes
    Assert-Test ((Get-Content -LiteralPath (Join-Path $backup 'Content\MyWorld.uasset') -Raw) -eq 'local map') 'map included in backup'
    Assert-Test ((Get-Content -LiteralPath (Join-Path $backup 'Saved\Save.sav') -Raw) -eq 'local save') 'save included in backup'
    $applied=New-Object 'System.Collections.Generic.List[object]'
    Apply-Staged $changes $stage $project $applied
    Assert-Test ((Get-Content -LiteralPath (Join-Path $project 'Source\test.cpp') -Raw) -eq 'new') 'update applied'
    Assert-Test ((Get-Content -LiteralPath (Join-Path $project 'Config\DefaultEngine.ini') -Raw) -eq 'LocalMap=MyWorld') 'local config untouched'
    Assert-Test (@(Get-Changes $remote $project).Count -eq 0) 'idempotent update'
    Restore-Changes $applied $project $backup
    Assert-Test ((Get-Content -LiteralPath (Join-Path $project 'Source\test.cpp') -Raw) -eq 'old') 'rollback restores replaced source'
    Assert-Test (-not (Test-Path -LiteralPath (Join-Path $project 'Source\added.cpp'))) 'rollback removes newly added managed file'
    Assert-Test ((Get-Content -LiteralPath (Join-Path $project 'Content\MyWorld.uasset') -Raw) -eq 'local map') 'map unchanged'
    Write-Fixture (Join-Path $stage 'Source\test.cpp') 'tampered'
    $applied=New-Object 'System.Collections.Generic.List[object]'
    Assert-Throws {Apply-Staged $changes $stage $project $applied} 'tampered staged file rejected'
    $restored=Join-Path $root 'RestoredCopy'
    Copy-FullProject $backup $restored
    Assert-Test (Test-Path -LiteralPath (Join-Path $restored 'SurvivalStarter.uproject')) 'non-destructive restore copy'
    Assert-Throws {Copy-FullProject $backup $restored} 'nonempty restore target rejected'

    # Fake engine and native exit propagation; this is not Unreal Engine.
    $fake=Join-Path $root 'EngineFixture'
    Write-Fixture (Join-Path $fake 'Engine\Build\Build.version') '{"MajorVersion":5,"MinorVersion":9}'
    Write-Fixture (Join-Path $fake 'Engine\Build\BatchFiles\Build.bat') "@echo off`r`nexit /b 0`r`n"
    Write-Fixture (Join-Path $fake 'Engine\Binaries\Win64\UnrealEditor.exe') 'fixture'
    $engine=Resolve-Engine $fake
    Assert-Test ($engine.Build -like '*Build.bat') 'engine path verification'
    Assert-Throws {Build-Project $engine $project (Join-Path $root 'Build.log')} 'zero exit with missing DLL rejected'
    Write-Fixture (Join-Path $project 'Binaries\Win64\UnrealEditor-SurvivalStarter.dll') 'fixture'
    Build-Project $engine $project (Join-Path $root 'Build.log')
    Assert-Test $true 'synthetic success and DLL required'
    Write-Fixture $engine.Build "@echo off`r`nexit /b 6`r`n"
    Assert-Throws {Build-Project $engine $project (Join-Path $root 'Build.log')} 'nonzero native code rejected'
    Write-Fixture (Join-Path $fake 'Engine\Build\Build.version') '{"MajorVersion":5,"MinorVersion":8}'
    Assert-Throws {Resolve-Engine $fake} 'wrong UE version rejected'
    Write-Host "Passed $script:Count checks (synthetic only)."
} finally {Remove-Item -LiteralPath $root -Recurse -Force}
