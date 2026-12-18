# Experimental humanoid runtime — R1

This stacked draft adds a local standalone visual test only. Default game and installer remain unchanged. After the rig branch's opt-in import, accept the character creator, zoom out, press F10. The player skeletal body and attached F3 tools become visible in third person. F10 reverts; missing import marker retains the original UI and player visuals. Arrow keys outside menus exercise weapon-family clips; these are cosmetic, not damage, projectiles or combat. Harvest uses its existing authoritative contact; the visual samples the exact intended pose even after a slow frame. Food and drink animation only runs after the original use succeeds. No LAN/replication changes. Close camera preserves existing first-person visuals.

Portable test: g++ -std=c++17 -Wall -Wextra -Werror -I Source/SurvivalStarter tests/humanoid_motion_test.cpp -o humanoid_motion_test && ./humanoid_motion_test. PASS on Linux, manifest parity confirmed. Unreal automation: Survival.Humanoid.Motion and Survival.Humanoid.OptionalAssets. New Unreal C++ and Windows import have NOT yet been compiled or run. Before acceptance: run the optional import and UE tests, verify grip orientation in Persona and PIE, test harvesting and full HUD/creator regressions. Rig is stylized, without blend spaces, facial animation, equipped attire swaps, shield attachment or separate consumable props. Sickle clip is exported, but there is no corresponding inventory item yet. No F10 in stable channel until tested and merged.

## F10 procedural legs (stacked on #83)

After the same R1 import, F10 uses idle or crouch idle as a torso and ankle reference.
Walk, run, sprint and crouch walk no longer load their baked clips. Phase follows
horizontal displacement in mesh units. The stance cancels straight-line travel
on level ground within reach. Direction changes and gait switches may slide.
There are no terrain traces, persistent world anchors or procedural arm swings.
The vertical body correction is approximate. Actions and jumping retain their clips.

Portable check from unreal/SurvivalStarter:
`g++ -std=c++17 -Wall -Wextra -Werror -I Source/SurvivalStarter tests/leg_ik_test.cpp -o gait && ./gait`.
Linux synthetic rig passed 120 cycles. UE 5.9 compilation and playback pending.
In PIE test both bodies, sideways and backwards movement, stop/start, sprint,
crouch, jump, harvest, switch cameras and toggle F10 twice. Inspect the knee
pole, sole contact, toe offsets and tool grip. Run Survival.Humanoid automation.
No stable release or downloadable MOD.
