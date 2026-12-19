# Dzikie Ziemie — RuinsV1 / original modular art

Experimental, opt-in editor pack. Technical base UE PR #90 (092f5bb2a1e8d93682d944127e96e0d04077e47d).
Catalog snapshot from PR #94 (22fe0c6eaafd8c198c7cc353c219520c8f77f850); exact gzip copied.
No changes to SurvivalMap, existing ASurvivalRuinActor, installer or stable releases.

## Contents
11 independent FBX static meshes: floor, wall, arch, mine support, vaulted tunnel,
stairs, ladder, chest, column, damaged wall and rubble. 12 original 512×512 PBR
maps (color, DirectX tangent normal, roughness) in four surfaces: stone, wood,
iron and earth; 63 authored convex UCX shapes, 36,612 render triangles total.
Each mesh is exported at metre scale; FBX importer converts to cm. 15 cm stair
rise, 40 cm tread, 2.4 m doorway clearance, 3.8 m nominal vault opening.
Only the ladder intentionally has no collision: traversal is not implemented.
No third-party models, textures or trademarks. Authors: Dzikie Ziemie project /
ChatGPT-generated original assets. Intended for use and modification in this
project. No external asset licensing dependencies. Procedural textures and
stone shapes are an initial stylized-realistic pass, not photogrammetry.
UVs are tiled per face; lightmap UVs generated on import; no authored LODs yet.

## Windows UE 5.9: import into a TEST COPY only
1. Extract the test ZIP. It contains scripts and kit/ with FBX, PBR, .blend
   (packed textures), manifest, visual preview and CatalogSectorIndex.json.
2. Close Unreal. Make a separate copy of the SurvivalStarter project.
3. In PowerShell from the extracted directory:
   ` .\RunImport.ps1 -Project 'D:\TEST\SurvivalStarter\SurvivalStarter.uproject' -Engine 'C:\UE\UE_5.9' -ConfirmImport `
   Adjust paths to your actual copy. Set -Engine to your actual Unreal installation.
   PythonScriptPlugin and EditorScriptingUtilities must be enabled in the project.
4. The importer refuses to overwrite an existing /Game/SurvivalArt/RuinsV1
   directory. It creates PBR materials, imports exactly 11 FBX meshes, checks
   material slots and counts of simple collision shapes. A receipt is written
   only if all pass. On failure check kit/UE_import.log and Output Log; partial
   new assets remain, never delete an existing library automatically.
5. For a demo, set `$env:RUIN_KIT_DIR = (Resolve-Path .\kit).Path` and
   `$env:RUIN_DEMO_CONFIRM = 'YES'` BEFORE launching the editor from the same
   PowerShell session. Open/create a new empty level named RuinsV1Test; never use
   SurvivalMap. In Output Log run `py "D:/path/to/extracted/PlaceDemo.py"`.
   The script places individual StaticMeshActors at the origin and will refuse
   duplicate placement; it does not save the level. Add lighting and PlayerStart
   on the approach floor, select SurvivalGameMode (if available) and save as a
   test map. Add ground only below module floors. Inspect imported material slots.
6. In PIE, walk through arch, timber support and tunnel; try wall penetration,
   stairs and top landing, check scale, camera clipping and collision view.
   Record true UE footage 10–30 s / screenshot. Report exact import counts and
   any transform or collision issues. No ladder climbing or loot interactions.

Epic FBX pipeline documentation:
https://dev.epicgames.com/documentation/unreal-engine/fbx-static-mesh-pipeline-in-unreal-engine
The importer requests the legacy FBX path and one convex hull per UCX object.
Exact UE 5.9 API behavior, collision count and FBX axis mapping must be verified
on Windows before declaring usable in-game assets.

## Catalog integration
CatalogSectorIndex.json is an engine-space authoring index for all 20 V2 ruins
(879 sector buckets, 3381 split centerline segments). Preserves IDs and route
length, maps metres to cm (Y mirrored), splits every centerline at 128 m sector
boundaries. Room/shaft assigned to its center sector only: future streaming
must include neighboring occupied extents. It is not a UE World Partition
implementation; no terrain excavation, spawning, or automatic full ruin
geometry. The demo is a separate modular sample; full catalogue layout and
module selection need further work. Keep natural dimensions instead of scaling
doors or stairs to match the kilometre scale.

## Reproduce (Linux/Windows Blender with NumPy)
```sh
blender -b --factory-startup --python-exit-code 1 --python build_kit.py -- kit
python catalog_bridge.py CatalogV2.json.gz kit/CatalogSectorIndex.json
RUIN_CATALOG=CatalogV2.json.gz python -m unittest -v test_portable
blender -b --factory-startup --python-exit-code 1 --python test_fbx.py -- kit
```
For PowerShell set $env:RUIN_CATALOG before running tests.
Blender 4.3.2 on Linux used here (not local user's Blender 5.3).
No Unreal binaries available here; Windows UBT, import, PIE, gameplay, runtime
physics/collision and performance on RTX4060 are NOT executed. No release
promoted. Preview is a render of the real exported geometry and PBR materials,
not a UE screenshot.
