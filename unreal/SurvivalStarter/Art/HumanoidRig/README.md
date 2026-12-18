# Dzikie Ziemie — Humanoid Rig R1

Experimental asset-authoring pipeline for issue #80. **Not a stable update and not wired into gameplay.** Separate Blender and Unreal stages. Source geometry is reconstructed from the six existing `SurvivalAvatar*.inl` files rather than downloading a new model.

## What's included

- Female and male base meshes with 55 identically named bones each, including fingers, feet, pelvis, spine, head and rigid hand attachment bones (`grip_l` and `grip_r`).
- At most four normalized skin weights per vertex, with isolated clothing islands, mesh smoothing, two-link leg IK, tool grip and supporting-hand IK baked per frame.
- 24 in-place clips for each body, 30 fps: idle, walk, run, sprint, crouch idle/walk, jump, overhead axe/pick/hammer, right-to-left and left-to-right cuts, upward cut, thrust, shovel, draw bow, shield block, eat, drink, diagonal axe chop, downward sword cut, sling cast, hoe pull and sickle sweep.
- 24 named blendshapes per mesh (12 bidirectional sliders) using the existing C++ avatar profile equations. Height is an independent scale, while hair, skin and clothing colour/visibility remain separate profile/material work. Proportion morphs do not retarget bone lengths.
- Contact frame metadata in manifest; the importer writes metadata to each Unreal sequence. These markers **do not yet trigger gameplay effects**. Resource damage is still controlled by the original authoritative stroke clock.
- No root motion or locomotion blend space, final hand/weapon socket alignment, cloth physics, face rig, hair simulation, animation retarget profile, footwear correction, or full combat implementation. Bow/shield/eat/drink are authored pose prototypes, not finished game interactions.
- Original models and generated assets are stylized; not a claim of photoreal character quality.

## Reproduce from game checkout

In `unreal/SurvivalStarter`, use a tested Blender 4.3.2 Linux binary:

```bash
blender -b --factory-startup --python-exit-code 1 \
  --python Art/HumanoidRig/build_rig.py -- \
  --source Source/SurvivalStarter --output Saved/HumanoidRig/R1
blender -b Saved/HumanoidRig/R1/Humanoids.blend --python-exit-code 1 \
  --python Art/HumanoidRig/blender_e2e.py
DZ_AVATAR_SOURCE="$PWD/Source/SurvivalStarter" python -m unittest discover -s Art/HumanoidRig -v
g++ -std=c++17 -Wall -Wextra -Werror -I Source/SurvivalStarter \
  Art/HumanoidRig/parity/model_probe.cpp -o Art/HumanoidRig/parity/model_probe
python Art/HumanoidRig/parity/check_model.py
```

On Windows, the opt-in `PrepareHumanoids.ps1 -Project <path to SurvivalStarter.uproject>` uses the author's configured Blender path. It builds in a fresh Saved directory and runs local Blender E2E; `-ImportToUnreal` is a separate explicit opt-in requiring editor closed. **PowerShell and Windows Blender/UE execution are not verified here.** No installer update is required to inspect the separate ZIP.

## Unreal import (test candidate)

Unreal Editor Python script `ImportHumanoids.py` takes the generated folder path from `DZ_HUMANOID_ROOT`. It validates SHA-256 for all 51 generated files before importing, puts versioned results in `/Game/SurvivalArt/Humanoids/V_<hash>/Female` and `Male`, checks mesh/skeleton/24 morph names/clip duration and skeleton references, and records `Saved/HumanoidImport.json` only after successful creation and save. It does not replace existing models or alter the stable channel. This script uses documented UE FBX Python APIs; actual UE 5.9 verification is pending.

Test on Windows: inspect both skeletons and all imported morphs, play the sequences in Persona, confirm local axe/pick grip axes, compare actual clip contact to the existing authoritative stroke timing, test creator and locomotion in PIE, and record video. Do not select or publish the experimental rig in the stable game before these tests.

## Verified evidence

- Blender 4.3.2 Linux, original game geometry blobs matching the tested base revision.
- 13 portable unit tests with real source set; 4,800 C++/Python avatar formula parity probes; 48 evaluated clip checks; 50 FBX round trips including all 24 animation FBX per body and both skinned meshes/morph sets.
- Contact timing, four-influence skin normalization, finite matrices and render pose movement, directional travel, two-hand grip error on every baked frame, loop closure and actual deformation checked.
- The SHA-256 manifest validates the entire exact generated bundle.
- Video and screenshots are **Blender asset previews**, not gameplay or UE screenshot evidence.
- Windows UE import, animation integration, performance, foot sliding, collision, cloth contact and full combat not verified.

## Attribution

Body anatomy joint locations adapted from MakeHuman Community CC0, original Dzikie Ziemie garment/hair assembly and authored animations. Body source already tracked by game; no external download needed to rebuild. Joint source: MakeHuman `data/3dobjs/base.obj` and young adult male/female morph target files, source repository https://github.com/makehumancommunity/makehuman/tree/master/makehuman/data. Original armory assets are project-authored and only used for separate Blender QA render (not included as armory library). 
