# R11Gallery — Stara Kopalnia, poziom -30 m

Experimental opt-in sector test. Base: PR #95 commit
3c2e3c9f5dfada8c7e8aabda8aaa7401ba49c038. Exact R11 catalog snapshot in
sibling RuinsV1/CatalogV2.json.gz from #94. This is the authored gallery
room [500,0,-30], 28 × 20 × 7 m, with 12 m stubs of T04, T05, T07
(width 4.5 m). Playable footprint 52 × 32 m; external rock thickness adds to
this. Full 1.5 km R11 topology unchanged. Local test coordinates start at
gallery center, not actual world location.

## Contents
16 original static meshes (14,116 render triangles in library, not total
instanced scene), 35 custom convex UCX shapes, 24 original 512×512 PBR maps,
113 mesh placements and 7 point lights. Rough rock wall and roof, damp floor,
moss, copper ore clusters, rubble, rock buttress, mine frame, timber rail
sleepers, iron rails, stationary loaded cart, shallow decorative puddle,
torch + static glowing tip. Generated meshes are original stylized-realistic
assets, not photogrammetry. Author: Dzikie Ziemie project / ChatGPT;
no purchased or external mesh/texture sources.
Rails, water puddle and torches are intentionally non-blocking. No animated
cart, switch tracks, loot, excavatable ore, fluid simulation, dynamic flame,
AI, shaft/lift traversal or World Partition yet. No realtime UE performance
claim. Collision is conservative, not exact visual mesh collision.

## Run on Windows in a TEST COPY
Extract zip with both sibling folders: R11Gallery and RuinsV1. In PowerShell
from R11Gallery, close Unreal, use a separate project copy:
```powershell
.\RunImport.ps1 -Project 'C:\TEST\SurvivalStarter\SurvivalStarter.uproject' -Engine 'C:\UE\UE_5.9' -ConfirmImport
```
Change paths to your actual test project and installed UE. PythonScriptPlugin
and EditorScriptingUtilities must be enabled. Import creates a new dedicated
/Game/SurvivalArt/R11Gallery namespace; refuses existing namespace. It checks
actual material slots and count of simple collision shapes. On failure check
kit/UE_import.log; no success report unless all assets imported. Existing
projects/assets are not overwritten. Use a fresh test copy after a partial
import, rather than deleting unrelated assets.

Before launching the editor from the same PowerShell:
```powershell
$env:RUIN_KIT_DIR = (Resolve-Path .\kit).Path
$env:R11_CONFIRM = 'YES'
```
Open/create an empty level named **R11GalleryTest** (not SurvivalMap).
In Output Log run `py "C:/path/to/R11Gallery/PlaceMine.py"` using the real
extracted path. Script creates static meshes, seven point lights, a PlayerStart
at west stub (if absent), and three explicitly labeled temporary end caps
to stop the player falling outside the sector. It refuses duplicate placement,
rolls back newly spawned actors on failures, and does NOT save the map.
Choose SurvivalGameMode in World Settings if it is not inherited; save the
test level and Play. Inspect collision, lighting, texture slots and scale.
Walk from west to east, then north branch; try wall penetration, cart and ore
collision. Remove temporary caps only when attaching real adjoining geometry.
Collect real screenshot or 10–30 s PIE video. Never auto-import into stable.

## Reproduce / verify
From R11Gallery, with sibling RuinsV1 scripts from #95:
```sh
blender -b --factory-startup --python-exit-code 1 --python build_mine.py -- kit
python -m unittest -v test_mine
blender -b --factory-startup --python-exit-code 1 --python test_mine_fbx.py -- kit
```
Python tests require NumPy. Blender bundle includes NumPy; no external assets
or internet needed. .blend packs all maps. The cutaway render hides roof
meshes only for inspection; saved .blend contains roofs. UE test caps and
PlayerStart are placement-only, not in offline render. Source routes are
not modified. Full complex, lift/ladder interaction and natural cave variation
remain planned. No installer, runtime source, or existing map modified.
