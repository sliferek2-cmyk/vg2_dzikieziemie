# Chapter II — Craftsmanship (experimental)

Base: `b24c17214cf90fc0b883ad2635394341ec508b8f` (draft #79). Scope: #67. The original chapter-I stage IDs and mechanics remain; no rig, art, installer, web game or stable channel changes.

After the final Chapter I report, E at the mentor starts the second chapter. Study a Stone hammer (recipe page 3, RMB), craft it (2 stone, 1 branch, 1 rope), equip it in Utility (F), then place a paid Workshop (B, C cycles constructions, R rotates, LMB places: 8 wood + 4 stone). Return to the mentor using E. J shows the current chapter, objectives and knowledge. Material counters are displayed for crafting and construction. A legacy player who studied the hammer earlier skips only the study objective; the craft and placement must be performed while their objectives are active. No free loot or new recipes are issued by the quest. Existing open-world systems remain accessible. This prototype does not implement a functional hammer swing, workshop production lesson, Chapter III, portal or a second map.

## Save compatibility

Chapter I checkpoint IDs 0–7 are unchanged. Chapter II IDs 8–13 and the same payload layout use snapshot version 2. New reader supports v1 and v2; a v1 reader rejects v2, so retain backup saves before testing or downgrading. Later stages lacking the hammer recipe are rejected. Owner replication uses the same extended stage range with no added fields; mixed-version multiplayer is unsupported. Sandbox remains irreversible within a session and freezes milestones. No new multiplayer session test has run.

## Actual verification

Linux, GCC C++17, `-Wall -Wextra -Werror -pedantic`:
- 13/13 portable test executables PASS (avatar, building/scenery, camera, chapter II, climate, equipment crafting, equipment visuals, fire, harvest, inventory, stations, story and world).
- Chapter II E2E: authentic Chapter I transactions, wrong steps and insufficient ingredients, seven checkpoint reloads, recipe-known migration, sandbox, malformed version/stage/knowledge/truncation rejection.
- Original v1 codec vs new codec: equivalent completed-Chapter-I fixture emitted exactly identical integer words (cmp PASS).
- Added Unreal Automation `Survival.Story.SecondChapter`; NOT executed locally. This component test verifies cost gates and actual inventory operations, not map placement.

## Required Windows verification

Build this exact revision through the approved UE 5.9 runner. Run Survival automation and actual standalone/PIE. Complete the first chapter (or load an isolated backed-up checkpoint); talk twice in succession only from the report stage, open inventory, turn to crafting page 3 and study/craft the hammer, equip it, then place the workshop on clear ground. Verify failed placement does not progress. Save F5 and restart/load using the existing checkpoint action. Return to the mentor; repeat E and inspect inventory mass, journal and unlocked recipes. Exercise F9 on a separate test pawn and verify no quest progress. Test two same-revision LAN clients. Capture a real screenshot of Chapter II journal and a 10–30-second clip of crafting/building. **Visual test not executed: Linux environment has no Unreal/Windows.** No screenshot is offered as simulated evidence.

The next gameplay stage is Chapter III: settlement services, expeditions and trade, then the ruins and portal (second civilization design not yet decided). Do not merge/promote until Windows compilation, automation and gameplay verification are done and the owner approves.
