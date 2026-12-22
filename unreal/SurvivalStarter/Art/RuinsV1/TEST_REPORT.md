# Verification — RuinsV1 (2026-12-19)
Environment: Linux, Blender 4.3.2, Python 3 + NumPy. Technical base PR #90;
catalog source PR #94. This is asset inspection, not gameplay footage.

- 9/9 portable Python tests passed: deterministic PBR generation, PNG CRC,
  module placement contract, unit conversion, negative sectors, segment
  split and whole-catalog route length / IDs across 20 designs.
- 11/11 Blender FBX round trips passed: mesh names, UVs and material counts,
  separate convex UCX shapes, metre scale, sampled door/tunnel clearance,
  wall blockage and ten stair treads.
- Assembled demo E2E: 77 longitudinal samples × 3 horizontal points × 5 heights,
  plus 77 floor samples. Initial failure at rubble near the passage: moved
  rubble toward side wall; final test passed. This is point-vs-convex geometry,
  not a capsule sweep, physics or navigation test.
- 12 PNG texture maps decoded, 512×512; packed images in .blend.
- Actual Blender offline render (Podglad_ruin_Blender.png); no AI mockup.
- Unreal Windows import, UBT, PIE, material and collision behavior, actual
  screenshot/video and RTX 4060 performance: NOT RUN. The import script has
  defensive checks but it has not executed in UE. Test copy only.
- Browser/HTML tests not run: no web game files have changed.
