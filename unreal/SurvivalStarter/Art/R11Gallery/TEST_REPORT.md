# R11Gallery test report — 2026-12-19
Environment: Linux, Blender 4.3.2, Python + NumPy.
- 9/9 portable tests: catalog room and tunnel identity, transforms, unique
  placements, 3 stubs, lights, explicit collision policy, manifest and PBR.
- 16/16 FBX reimports: expected names, UVs, material slots, 35 convex UCX.
- Full room E2E on imported hulls: 294 route positions; 15 standing sample
  points per position (4410), 294 floor and 294 ceiling samples, five solid
  wall/cart checks; three temporary caps and spawn point. All passed. This is point-vs-hull geometry, not UE physics.
- First render revealed flat rock and excessive pattern repetition. Reworked
  relief, buttresses, roof and color/normal maps; torch light and static ember.
- Windows UE import, UBT, PIE, gameplay, actual lighting/physics and RTX 4060
  performance were NOT run. Importer includes in-editor hull-count checks
  but they must execute on the user's actual UE 5.9 project copy.
- No changes to stable game, runtime code or installer.
