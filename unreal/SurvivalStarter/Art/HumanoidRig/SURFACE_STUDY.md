# R1 additional offline QA and PBR surface study

Separate from the opt-in Unreal runtime, **not an installer update**. These scripts operate on a copy of the validated R1 `Humanoids.blend`. The authored R1 asset manifest is not modified. Blender 4.3.2 Linux only; Windows/UE 5.9 imports unverified.

## Actual locomotion inspection

```bash
blender -b Saved/HumanoidRig/R1/Humanoids.blend --python-exit-code 1 --python Art/HumanoidRig/render_locomotion.py
blender -b Saved/HumanoidRig/R1/Humanoids.blend --python-exit-code 1 --python Art/HumanoidRig/audit_ground.py
```

Actual rendered walk, run, sprint, crouch walk and jump (81 sampled frames across five clips). All loops' actual ankle positions close. Deformed mesh below ground by more than 2 cm: zero sampled frames; airborne sprint and jump poses are expected. This does **not** prove planted-foot tracking during real character movement. Animation rates and gameplay speed need tuning in UE; jump currently includes baked pelvic motion in addition to game physics; check for double vertical movement.

## PBR experiment

```bash
blender -b Saved/HumanoidRig/R1/Humanoids.blend --python-exit-code 1 --python Art/HumanoidRig/surface_study.py
blender -b Art/HumanoidRig/surface_study/HumanoidSurfaceStudy.blend --python-exit-code 1 --python Art/HumanoidRig/bake_surface_export.py
blender -b Art/HumanoidRig/surface_study/HumanoidBakedPBR.blend --python-exit-code 1 --python Art/HumanoidRig/surface_e2e.py
```

The optional scripts generate a separate `Art/HumanoidRig/surface_study/` output directory locally. Do not commit generated binaries. UV layout and original procedural shaders for skin, cloth, leather, hair, eye and metal; baked 1024×1024 BaseColor (sRGB), Roughness and tangent-space Normal (linear) for each body. Baked-preview scene uses those textures, not just the original procedural graph. The skinning, material sections and 24 morphs remain in the two FBX exports; actual Blender import roundtrip passed. Source procedural study and baked material version both remain editable. Import and texture setup in UE are not yet demonstrated. Current render exposes sleeve intersections, stylized head shapes, need for better hair/skin and cloth deformation; does not meet final photoreal quality.

Avoid mixing these assets with the R1 versioned importer until Windows baseline passes. UE uses a different tangent normal convention from Blender in many workflows; verify with rendered light direction, rather than automatically changing an untested texture. 
