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
    # Exercise counter limits and UBT action telemetry without launching the compiler.
    Assert-Test ((Get-StagePercent 10 40 0 0) -eq 10) 'empty transfer'
    Assert-Test ((Get-StagePercent 10 40 1 2) -eq 25) 'half transfer'
    Assert-Test ((Get-StagePercent 10 40 99 2) -eq 40) 'upper limit'
    Assert-Test ((Get-StagePercent 10 40 -1 2) -eq 10) 'lower limit'
    $script:StageFile=Join-Path $root 'Progress.log'
    $script:BuildStart=61
    Send-BuildStage '[3/6] Compile'
    Send-BuildStage '[9/0] invalid'
    Send-Stage 100 'invalid early completion'
    $events=@(Get-Content -LiteralPath $script:StageFile -Encoding UTF8)
    Assert-Test ($events.Count -eq 1 -and $events[0].StartsWith('71|')) 'UBT and completion guard'
    $script:StageFile=$null
    $fixture=Join-Path $root 'Profile'
    $ini=Join-Path $fixture 'Config\DefaultEngine.ini'
    Write-Fixture $ini "[/Script/EngineSettings.GameMapsSettings]`nGameDefaultMap=/Game/Local`n[/Script/Engine.RendererSettings]`nr.ReflectionMethod=0"
    Assert-Throws {Get-GladeIni $fixture} 'Reject missing project descriptor'
    Write-Fixture (Join-Path $fixture 'SurvivalStarter.uproject') '{}'
    Assert-Test ((Get-GladeIni $fixture) -eq $ini) 'Selected project config'
    Assert-Test (!(Test-GladeProfile $fixture)) 'Detect missing profile'
    Assert-Test ((ConvertTo-GladeProfile '').Contains('PCD3D_SM6')) 'Build profile from empty ini'
    Set-GladeProfile $fixture
    Assert-Test (Test-GladeProfile $fixture) 'Verify profile from disk' 
    $first=[IO.File]::ReadAllText($ini)
    Set-GladeProfile $fixture
    Assert-Test ($first -ceq [IO.File]::ReadAllText($ini)) 'Profile idempotent'
    Assert-Test ($first.Contains('/Game/Local') -and $first.Contains('PCD3D_SM6') -and !$first.Contains('r.ReflectionMethod=0')) 'Map preserved'
    Assert-Test (@(Get-ChildItem (Split-Path $ini) -Filter '*.bak').Count -eq 1) 'Profile backup'
    Assert-Test (Test-ManagedPath 'Source/SurvivalStarter/Tests/SurvivalVitalsTests.cpp') 'accept C++ source'
    Assert-Test (Test-ManagedPath 'Source/SurvivalStarterEditor.Target.cs') 'accept target'
    Assert-Test (Test-ManagedPath 'Art/EquipmentLibrary.py') 'accept explicit equipment library script'
    Assert-Test (Test-ManagedPath 'Art/GenerateTextures.py') 'accept explicit generator'
    Assert-Test (Test-ManagedPath 'Art/ImportSurvivalArt.py') 'accept explicit importer'
    Assert-Test (-not (Test-ManagedPath 'Art/Other.py')) 'reject arbitrary art scripts'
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

    # Offline source uses the exact packaged commit, not a mutable branch.
    Assert-Test ((Get-HttpStatus ([pscustomobject]@{Exception=[pscustomobject]@{Response=$null}})) -eq 0) 'no HTTP response'
    Assert-Test ((Get-HttpStatus ([pscustomobject]@{Exception=[pscustomobject]@{Response=[pscustomobject]@{StatusCode=403}}})) -eq 403) 'HTTP 403 recognized'
    $offline=Get-RemotePlan -Offline
    Assert-Test ($offline.Source -ceq 'Offline' -and $offline.Files.Count -eq 65) 'offline package found'
    Assert-Test ((Get-BundledPlan $script:BundledCommit).Commit -ceq $script:BundledCommit) 'exact pinned offline commit'
    Assert-Throws {Get-BundledPlan ('a'*40)} 'other pinned commit cannot be substituted'
    $offlineStage=Join-Path $root 'OfflineStage'
    Stage-RemoteFiles $offline $offlineStage
    Assert-Test (@(Get-ChildItem -LiteralPath $offlineStage -Recurse -File).Count -eq 65) 'offline staging validates all 65 blobs'
    $badOffline=[pscustomobject]@{Commit=$offline.Commit;Source='Offline';Files=@([pscustomobject]@{Path=$offline.Files[0].Path;Size=$offline.Files[0].Size;Sha=('a'*40)})}
    Assert-Throws {Stage-RemoteFiles $badOffline $offlineStage} 'offline hash mismatch stops staging'

    # Offline end-to-end fixture: apply every verified bundled file to an empty project.
    $offlineProject=Join-Path $root 'OfflineProject'
    New-Item -ItemType Directory -Path $offlineProject | Out-Null
    $offlineChanges=@(Get-Changes $offline $offlineProject)
    $offlineApplied=New-Object 'System.Collections.Generic.List[object]'
    # Restore the staged first file after the deliberately incorrect expected hash test.
    Stage-RemoteFiles $offline $offlineStage
    Apply-Staged $offlineChanges $offlineStage $offlineProject $offlineApplied
    Assert-Test ($offlineApplied.Count -eq 65) 'offline package applies all files'
    Assert-Test (@(Get-Changes $offline $offlineProject).Count -eq 0) 'offline update idempotent'

    # Both import commandlets share rendering-enabled native arguments; preserve paths with spaces.
    $renderArgs=Get-RenderCommandletArgs 'C:\Test Project\SurvivalStarter.uproject' 'C:\Test Project\Art\ImportSurvivalArt.py'
    Assert-Test ($renderArgs.Count -eq 8 -and $renderArgs[0] -ceq 'C:\Test Project\SurvivalStarter.uproject') 'render commandlet project argument'
    Assert-Test ($renderArgs -ccontains '-AllowCommandletRendering') 'render commandlet enables renderer'
    Assert-Test ($renderArgs -ccontains '-script=C:\Test Project\Art\ImportSurvivalArt.py') 'script argument preserved'
    Assert-Test ($renderArgs -cnotcontains '-nullrhi') 'no disabled RHI'
    $signature=Get-ArtSignature $offlineProject
    Assert-Test ($signature -cmatch '^[0-9a-f]{64}$') 'art source signature'
    Assert-Test (-not (Test-ArtReady $offlineProject $signature)) 'missing art not ready'
    $surfaces=@('Bark','Leaves','Stone','IronOre','CopperOre','Grass','Ground','Timber','StoneWall','Leather','Cloth','Steel','Berry','Water','Snow','Rain','Wind')
    foreach($name in $surfaces) {
        Write-Fixture (Join-Path $offlineProject "Content\SurvivalArt\Materials\M_$name.uasset") 'fixture'
        foreach($suffix in @('D','N','R')) {Write-Fixture (Join-Path $offlineProject "Content\SurvivalArt\Textures\T_${name}_$suffix.uasset") 'fixture'}
    }
    foreach($id in 1..34) {Write-Fixture (Join-Path $offlineProject "Content\SurvivalArt\Textures\T_Icon_$id.uasset") 'fixture'}
    Write-Fixture (Join-Path $offlineProject 'Saved\SurvivalArtImport.json') (@{signature=$signature;materials=17;textures=51;icons=34}|ConvertTo-Json)
    Assert-Test (Test-ArtReady $offlineProject $signature) 'all expected art fixtures present'
    Assert-Test (-not (Test-ArtReady $offlineProject ('a'*64))) 'stale source signature rejected'
    Remove-Item -LiteralPath (Join-Path $offlineProject 'Content\SurvivalArt\Textures\T_Icon_34.uasset')
    Assert-Test (-not (Test-ArtReady $offlineProject $signature)) 'missing icon invalidates marker'
    $equipmentSignature=(Get-FileHash -LiteralPath (Join-Path $offlineProject 'Art\EquipmentLibrary.py') -Algorithm SHA256).Hash.ToLowerInvariant()
    Assert-Test (-not (Test-EquipmentReady $offlineProject $equipmentSignature)) 'missing equipment not ready'
    foreach($name in $script:EquipmentNames) {Write-Fixture (Join-Path $offlineProject "Content\SurvivalArt\EquipmentLibrary\SM_$name.uasset") 'fixture'}
    $names=@(foreach($name in $script:EquipmentNames) {"SM_$name"})
    Write-Fixture (Join-Path $offlineProject 'Saved\SurvivalEquipmentImport.json') (@{signature=$equipmentSignature;meshes=29;names=$names}|ConvertTo-Json)
    Assert-Test (Test-EquipmentReady $offlineProject $equipmentSignature) 'all equipment fixtures present'
    Assert-Test (-not (Test-EquipmentReady $offlineProject ('a'*64))) 'stale equipment signature rejected'
    Remove-Item -LiteralPath (Join-Path $offlineProject 'Content\SurvivalArt\EquipmentLibrary\SM_StoneAxe.uasset')
    Assert-Test (-not (Test-EquipmentReady $offlineProject $equipmentSignature)) 'missing mesh invalidates marker'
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
    # Regression: automatic update drops only root caches, retaining authored content.
    Write-Fixture (Join-Path $project 'Intermediate\Build\generated.h') 'regenerable'
    $failingRelative='Intermediate\Build\Win64\x64\SurvivalStarterEditor\Development\Engine\SharedDefinitions.Engine.Project.ValApi.ValExpApi.Cpp20.InclOrderUnreal5_6.h'
    # Build this exact regression file only where the fixture source itself fits Win32 MAX_PATH.
    $failingFixture=Join-Path $project $failingRelative
    if ($failingFixture.Length -lt 240) {Write-Fixture $failingFixture 'generated header'}
    Write-Fixture (Join-Path $project 'DerivedDataCache\cache.bin') 'cache'
    Write-Fixture (Join-Path $project 'Content\Intermediate\Asset.uasset') 'authored'
    $excluded=@(Get-BackupExclusions $project -SkipCaches)
    Assert-Test ($excluded.Count -eq 2) 'only two explicit root cache exclusions'
    Assert-Test (@(Get-BackupExclusions $project).Count -eq 0) 'manual backup excludes nothing'
    Assert-Test (@(Get-BackupCopyOptions $excluded) -contains '/XD') 'exclude option present'
    Assert-Test (-not (@(Get-BackupCopyOptions) -contains '/XD')) 'full copy has no exclude option'
    $autoBackup=New-ProjectBackup $project $changes -SkipCaches
    Assert-Test (-not (Test-Path -LiteralPath (Join-Path $autoBackup 'Intermediate'))) 'auto backup skips generated build cache'
    Assert-Test (-not (Test-Path -LiteralPath (Join-Path $autoBackup 'DerivedDataCache'))) 'auto backup skips DDC'
    Assert-Test (Test-Path -LiteralPath (Join-Path $autoBackup 'Content\Intermediate\Asset.uasset')) 'nested authored folder preserved'
    Assert-Test (Test-Path -LiteralPath (Join-Path $autoBackup 'Saved\Save.sav')) 'auto backup retains saves'
    Assert-BackupMatch $project $autoBackup $excluded
    # Keep manual backup fixtures short enough for PowerShell cleanup; the regression
    # above verifies that the exact generated header is not needed for auto backup.
    if (Test-Path -LiteralPath $failingFixture -PathType Leaf) {Remove-Item -LiteralPath $failingFixture}
    $backup=New-ProjectBackup $project $changes
    Assert-Test (Test-Path -LiteralPath (Join-Path $backup 'Intermediate\Build\generated.h')) 'manual full backup retains caches'
    # Dry-run must reject absent and changed files rather than mask copy errors.
    $verifySrc=Join-Path $root 'VerifySource'
    $verifyDst=Join-Path $root 'VerifyDestination'
    Write-Fixture (Join-Path $verifySrc 'test.txt') 'original'
    Copy-FullProject $verifySrc $verifyDst
    Write-Fixture (Join-Path $verifyDst 'test.txt') 'different size'
    Assert-Throws {Assert-BackupMatch $verifySrc $verifyDst} 'dry-run rejects size mismatch'
    Remove-Item -LiteralPath (Join-Path $verifyDst 'test.txt')
    Assert-Throws {Assert-BackupMatch $verifySrc $verifyDst} 'dry-run rejects missing file'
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
