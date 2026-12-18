# UE 5.9 — modular ruin library (experimental blockout)

Refs #89, #67. Base: tested Chapter III revision 52d61003c52006bc825077d7cda3dd52ec1c1a54 (#87).
Adds one placeable C++ actor, not a new game mode or automatic world generator.

![Offline geometry from C++ in Blender 4.3.2](ruin-library-preview.jpg)

## Variants

| Variant (Details) | Footprint at seed 23, approx. | Floors | Cache anchors | Layout |
|---|---:|---:|---:|---|
| Watchtower | 15 × 9 m | 2 | 2 | Entry, branching ground rooms, stair to upper guard chambers |
| Chapel | 15 × 9 m | 1 | 1 | Cross-shaped nave, side cache, roofed chamber, clue |
| Manor | 15 × 12 m | 1 | 2 | Branches, interior loop, roofed rooms |
| Fort | 18 × 15 m | 2 | 4 | Large circuit, multiple side rooms, stair to upper chambers |
| Catacomb | 15 × 15 m | 1 | 1 | Roofed tunnel and clue chamber (surface shell, not terrain excavation) |
| Sanctuary | 15 × 15 m | 1 | 2 | Branch and loop, altar/clue location |

There are 824 solid box instances at seed 23 across all six variants. Geometry is
original and reuses the project-owned Stone/Timber/Bark materials where available;
offline preview uses solid colors. This is a structure blockout, not finished
medieval art or authored stone/arch/roof assets.

## Place a ruin on the map in Unreal Editor

1. Build the experimental revision with UE 5.9. Open SurvivalMap, stop PIE.
2. In Place Actors / All Classes search for **Survival Ruin Actor** (or create a
   Blueprint derived from ASurvivalRuinActor and drag it to the level).
3. In Details > Ruin select **Variant** and **Seed**, optionally enter a unique
   **RuinId** for future quest/loot binding, e.g. ForestWatchtower01. Seed changes
   the damaged wall caps, not the footprint. Duplicate the actor to add another.
4. Set location in Details > Transform. Z is ground top, not capsule center;
   the footprint extends in local +X and +Y, the entrance faces local -X.
   The entrance is not always on the first tile row; call EntranceLocations
   for its world position. Rotate around yaw only, keep scale 1,1,1.
5. Level and clear terrain beneath footprint and the entrance approach manually;
   remove vegetation or resource nodes obstructing access. Catacomb is a
   roofed surface structure: real underground placement needs an excavated
   landscape cavity/level authored separately. No automatic terrain deformation,
   spawn, collision avoidance or map coordinates are imposed.
6. Save the map; PIE. Try both routes and each accessible room before adding
   quest or loot bindings.

The actor rebuilds its three instanced mesh batches deterministically after
construction and at BeginPlay. It does not tick or create actors per block.
Collision uses engine cube collision, not one hull enclosing the whole ruin.
Floors sit at 0/300 cm, openings are 180 × 240 cm, steps use nominal 15 cm
rise and 30 cm tread. Actual UE physics, navigation and camera must still be
verified with extreme character proportions and slopes.

BlueprintPure accessors EntranceLocations, CacheLocations, LadderLocations
and ClueLocations transform marker positions with the actor transform.
Caches are static chest props only: no inventory transfer, persistence,
random loot, duplicate-ID enforcement or quest credit. Wooden ladders are
visual placeholders and approach anchors, not climbable or an alternate
route. Use the actual stairs in Watchtower/Fort. Portal, hidden doors, ladder
animation and traversal, persistent loot and clue quests remain tracked by
#89 and require an authority-owned implementation. No save format, rig,
world-generation, installer, stable branch or existing map asset changed.

## Verification performed locally (Linux)

From this UE project directory:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/portable/ruin_layout_test.cpp -o ruin_test
./ruin_test
./ruin_test --dump > geometry.csv
blender -b -t 4 --python tools/preview_ruins.py -- geometry.csv previews
```

Actual result: all six variants PASS; unit checks on primitives, deterministic
seed, partitions, solid-vs-air, invalid variant; E2E geometry walk of all
reachable rooms, continuous corridor standing-clearance samples (84 cm width,
200 cm height), cache anchor access, 20 stair treads and both upper landings.
Initial blocked corner was caught and corrected by moving caches outside the
sampled corridor width. This is a geometry model test, not a physics simulation.
Offline renders use the same generator's CSV, not generated concept art.
Blender 4.3.2 rendered all six images. ASan + UBSan also passed with leak detection disabled because LeakSanitizer cannot run under the host ptrace restrictions. Unreal automation test
Survival.Ruins.LibraryGeometry is added but not executed.

## Windows UE 5.9 acceptance

- UBT + Survival native automation, then place all six variants in a disposable
  map or copy of SurvivalMap; verify actor rebuild when duplicated, moved,
  rotated and seed changed. Check scale and material binding.
- Walk through each doorway and loops; test actual capsule sweep against
  masonry and climb/descend stairs without unwanted forward snap.
- Check low ceilings, wall penetration, camera collision, collision after
  reloading level, navmesh if used, and simultaneous same-revision LAN clients.
- Collect a real UE/PIE screenshot of the six placements and 10–30 seconds of
  traversing a doorway, stair and cache area. A startup screenshot alone
  does not verify these features.
- Actual Windows compile, gameplay, visual verification and LAN not run
  locally. Do not promote until verified and approved.
