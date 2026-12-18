# Experimental humanoid runtime — R1

This stacked draft adds a local standalone visual test only. Default game and installer remain unchanged. After the rig branch's opt-in import, accept the character creator, zoom out, press F10. The player skeletal body and attached F3 tools become visible in third person. F10 reverts; missing import marker retains the original UI and player visuals. Arrow keys outside menus exercise weapon-family clips; these are cosmetic, not damage, projectiles or combat. Harvest uses its existing authoritative contact; the visual samples the exact intended pose even after a slow frame. Food and drink animation only runs after the original use succeeds. No LAN/replication changes. Close camera preserves existing first-person visuals.

Portable test: g++ -std=c++17 -Wall -Wextra -Werror -I Source/SurvivalStarter tests/humanoid_motion_test.cpp -o humanoid_motion_test && ./humanoid_motion_test. PASS on Linux, manifest parity confirmed. Unreal automation: Survival.Humanoid.Motion and Survival.Humanoid.OptionalAssets. New Unreal C++ and Windows import have NOT yet been compiled or run. Before acceptance: run the optional import and UE tests, verify grip orientation in Persona and PIE, test harvesting and full HUD/creator regressions. Rig is stylized, without blend spaces, facial animation, equipped attire swaps, shield attachment or separate consumable props. Sickle clip is exported, but there is no corresponding inventory item yet. No F10 in stable channel until tested and merged.

## F10 procedural legs (stacked on #83)

After the same R1 import, F10 uses idle or crouch idle as a torso and ankle reference.
Walk, run, sprint and crouch walk no longer load their baked clips. Phase follows
horizontal displacement in mesh units. The stance cancels straight-line travel
on level ground within reach. Direction changes and gait switches may slide.
There are no terrain traces or persistent world anchors. Empty hands enable procedural arm swing and chest rotation.
The vertical body correction is approximate. Actions and jumping retain their clips.

Portable check from unreal/SurvivalStarter:
`g++ -std=c++17 -Wall -Wextra -Werror -I Source/SurvivalStarter tests/leg_ik_test.cpp -o gait && ./gait`.
Linux synthetic rig passed 120 cycles. UE 5.9 compilation and playback pending.
In PIE test both bodies, sideways and backwards movement, stop/start, sprint,
crouch, jump, harvest, switch cameras and toggle F10 twice. Inspect the knee
pole, sole contact, toe offsets and tool grip. Run Survival.Humanoid automation.
No stable release or downloadable MOD.

## Shared creature gait

SurvivalCreatureGait.h defines an engine-independent step cycle. R1 uses Biped.
Walk (four legs, three contacts), Trot (diagonal pairs) and Tripod (six legs)
are reference schedules for future NPCs and creatures. No new actors are spawned.
Custom Pattern<N> entries are ordered front to back, left then right.
For each actor:

1. Map each limb to its own upper, lower and end bones, rest position and bend pole.
   Measure lengths in mesh units. Pick a half-span and clearance appropriate to reach.
2. Maintain one normalized phase. Call Advance once per update using actual horizontal
   travel in mesh units, the chosen half-span and the pattern's Stance.
3. Call Target per limb with that same phase. Add Offset along travel and Lift along
   up to the rest position. Solve the hip-target triangle with SurvivalLegIK::Solve
   and orient it with the limb's pole. The R1 component demonstrates this mapping.
4. Keep other actions in control while airborne or interacting. Use a separate
   chain solver for additional joints or flexible spines. A new skeleton needs its
   own adapter. R1 bone names, pelvis correction and arm directions are human-specific.

Run from unreal/SurvivalStarter:
`g++ -std=c++17 -Wall -Wextra -Werror -I Source/SurvivalStarter tests/creature_gait_test.cpp -o creature_gait && ./creature_gait`.
Check both bodies in UE with empty hands and with a tool, including F10, backwards,
strafing, turning, harvesting and landing. UE compilation and playback pending.

[Offline preview and editable Blender scene](https://github.com/sliferek2-cmyk/vg2_dzikieziemie/tree/bc384f85b7c81a4e8e2b1bdd983043061494813e/Preview/R1)
— 2026-12-18, Blender 4.3.2, R1 at e244a88b79610e1cc89f1aecd3db45dfed588a10, 504 frames at 30 fps.
The preview used the C++ leg solver and Blender-specific chest, arm and ankle
orientation. The runtime port uses the idle reference and preserves wrist poses.
This is asset footage, not a UE gameplay recording.
