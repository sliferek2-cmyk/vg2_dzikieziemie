# Chapter III — The settlement (experimental)

Base: `c33df6d8d047adb8fed603df725a73d9038256f5` (#85). GDD #67. Chapter III reuses the existing settlement simulation; it is not a second economy. No rig, art, installer or legacy web game changes.

## Gameplay

Speak to the mentor again after Chapter II. J tracks eleven objectives:
1. Build or discover a paid communal storage (7 wood + 2 stone).
2. Deposit one actual wood in the F2 settlement panel (F3 action, F4 goods, F7 execute).
3. Queue a workshop job: one stored log becomes two boards after 12 simulation seconds.
4. Provide a paid bed (3 wood + 2 bark).
5. Deposit four food and recruit; the resident becomes available after 30 seconds with housing. Existing housed residents count.
6. Build a well or field and assign the matching role (1 water, 2 farming). A role without its station cannot complete the quest.
7. Build or use a paid market (5 wood + 2 stone).
8. Sell boards until at least 3 coins (2 coins/board).
9. Purchase food for 3 coins.
10. Explore and bring back 2 copper ore or 2 iron ore; real backpack count, not repeated pickup events.
11. Return to the mentor. Chapter III complete.

The world already simulates workers, housing, farming and shared stock. This stage connects them to a quest, including shared existing stations and actual completed training. It does not create visible individual worker meshes, schedules, pathfinding, separate worker professions or the portal yet. Existing resource, survival and economy prices are unchanged. Personal quest milestones for transactions are credited only to the requesting authority-owned pawn; paid shared stations and housed residents are observed on the existing one-second town tick. Sandbox freezes personal progress. Quest completion itself does not mint items or currency.

## Persistence

Stage IDs 0–13 and checkpoint versions 1/2 retain the exact previous integer payload. Version 3 extends the stage range to 25, with no added payload fields or LAN wire fields. New reader supports versions 1–3; older builds reject v3. Back up saves before downgrade. Mixed-version multiplayer unsupported. Town and placed structures are restored by existing snapshot code.

## Verification

Actual Linux GCC C++17 `-Wall -Wextra -Werror -pedantic`: 14/14 portable executables PASS. New chapter III E2E uses original chapter I and II crafting costs, paid station placements, real timed queue/recruitment, actual item/coin transactions, mining lifecycle, interrupted checkpoints, shared-player isolation, existing resident reuse, sandbox and malformed checkpoints. Old vs new codec: v1 and v2 completed-chapter fixtures identical integer stream (cmp PASS). UE Automation `Survival.Story.SettlementTransactions` added, not run; uses the same server transaction adapter. No Windows, Unreal or LAN runtime test performed. Legacy HTML build/Playwright not run (no legacy code changes).

## Windows/visual verification

Build this exact revision through the local UE 5.9 runner; run Survival automation and PIE. Load a backed-up Chapter II checkpoint or finish the first chapters. Follow the above steps; verify F2 panel objective, missing station/cost errors, timed worker arrival, real role work, trade cost and quest progress after F5 save and reload. Test two same-revision LAN players: one deposits/sells, other observes shared buildings without receiving the initiating player's transaction credit. Capture a real screenshot of Chapter III J journal and a 10–30-second video of a production/trade action. **Visual test not executed: Linux environment has no Unreal/Windows.** No synthetic image offered as proof.

Next: Chapter IV, ruins, quest clues, portal test map and safe travel. Do not select the culture of the second world until the owner decides. Do not merge/promote until Windows compilation, automation and gameplay verification and owner approval.
