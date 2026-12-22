# SurvivalStarter — Unreal Engine 5.9

**[Demo 8.5 na Windows — kompilacja, kamera piesza, obchód mentora, las, pogoda, jazda i ścinka drzew](Demo8.md)**

Niezalezny prototyp gry survival w C++ (bez modyfikacji istniejacej gry HTML). Przeznaczony do importu do lokalnego Unreal Engine **5.9**.

## Zakres MVP

- Postac trzecioosobowa: WASD, mysz, Shift (bieg), spacja (skok), rolka myszy (plynny zoom 180–650 cm, start 340 cm).
- Glod i pragnienie stopniowo spadaja, wyczerpanie ogranicza sprint.
- Przy zerowym glodzie lub pragnieniu zdrowie zaczyna spadac.
- E zbiera aktora `SurvivalResourceActor` do plecaka. I/Tab: ekwipunek 12 slotow, stos 20, limit 30 kg; 1–4: quick slots; F: uzyj; G/H: wyrzuc 1/stos; M: zaznacz/przenies; N: podziel stos; mysz lub strzalki wybieraja slot.
- Prosty HUD w C++ (Canvas): health, food, water i stamina. Nie wymaga tworzenia widgetow ani assetow UI.
- Zasoby: Food (jagody), Water, Wood, Stone. Start 2 jagody i 2 wody. Dopiero uzycie F przywraca parametry.
- Testy Unreal Automation: decay, consume, damage, sprint i petla survival.

## Uruchomienie na Windows (UE 5.9)

1. Pobierz ten folder jako czesc repozytorium, lub skopiuj katalog `unreal/SurvivalStarter` do osobnego folderu na komputerze.
2. Otworz `SurvivalStarter.uproject` w UE 5.9, wybierz *Generate Visual Studio project files* / przebuduj modul C++ przy pierwszym uruchomieniu. Wymaga Visual Studio z workloadem **Game development with C++** oraz Windows SDK.
3. Przygotuj poziom: nowy **Basic** level z podloga i `PlayerStart` (zapisz go np. jako `Content/Maps/SurvivalMap`). W **Project Settings → Maps & Modes** ustaw ten poziom jako Game Default Map. W zaleznosci od instalacji silnika `/Engine/Maps/Templates/Template_Default` moze byc niedostepna; w takim wypadku ustaw wlasna mape.
4. Dodaj na poziom aktory **SurvivalResourceActor** (Place Actors, klasowy Blueprint lub drag from C++ Classes). W Details ustaw Item Type (Food, Water, Wood, Stone) oraz Quantity. None zachowuje zgodnosc dawnych aktorow: WaterRestore>0 i FoodRestore<=0 oznacza wode, pozostale jedzenie. Klasa domyslnie pokazuje kule.
5. Kliknij **Play**. Nacisnij E, celujac srodkiem kamery w kule zasobu. Przedmiot powinien trafic do ekwipunku. Otworz I, wybierz przedmiot i F przy brakujacym parametrze.
6. Uruchom testy z **Tools → Test Automation**, filtr `SurvivalStarter`, lub z poziomu edytora przez Automation RunTests SurvivalStarter.

## Kryteria odbioru / manualny test E2E

- Po Play cztery paski pojawiaja sie w lewym gornym rogu.
- WASD porusza postac, mysz obraca kamere; Shift przy ruchu zwieksza predkosc i wyczerpuje stamina, zwolnienie regeneruje.
- Pasek food/water maleje zgodnie z czasem rzeczywistym; po wyczerpaniu zdrowie maleje.
- Rolka w gore zbliza kamere, w dol oddala. Sprawdz oba limity, zmiane kierunku, ruch i sprint podczas zoomu oraz kolizje kamery przy scianie.
- E z bliska zbiera zasob do plecaka. Sprawdz obie odleglosci kamery; zasieg postaci 150 cm. Sprawdz czesciowy pickup przy pelnym plecaku, F (bez marnowania przy 100), M zamiana/merge, N dzielenie, G/H drop i ponowne zebranie bez duplikacji. Otworz/zamknij I i sprawdz sterowanie oraz zoom.
- Powrot z testu do edytora nie zapisuje jeszcze stanu postaci; zapisy, crafting, animacje i multiplayer sa poza MVP.

## Status weryfikacji

Wczesniejszy checkpoint dff8ea4: kompilacja przyrostowa Windows OK i 7/7 recznych testow podstawowych u uzytkownika. Nowe zmiany zoomu i ekwipunku wymagaja ponownego builda Windows, Automation (w tym SurvivalStarter.Camera i SurvivalStarter.Inventory) i manualnego PIE. Nie deklarujemy ich zaliczenia przed uruchomieniem.

## Bezpieczenstwo integracji

Prototyp nie ingeruje w `engine.js`, `client.js`, `server.js`, wygenerowane HTML, `desktop/mods.json`, aktualizator, zapisy gry ani wydanie stabilne. Nie scalać PR bez przegladu i testow. GitHub Project #2 nie jest repozytorium; status tego prototypu dokumentujemy w issue i PR, dopoki nie zostanie udostepniony dostep do API GitHub Projects.

## Testy przenosne zoomu (bez UE)

W katalogu projektu: `g++ -std=c++17 -Wall -Wextra -Werror tests/portable/camera_zoom_test.cpp -o camera_zoom_test && ./camera_zoom_test`. Testuje matematyke zoomu, nie wejscie ani silnik UE.

## Testy przenosne ekwipunku

W katalogu projektu: `g++ -std=c++17 -Wall -Wextra -Werror tests/portable/inventory_test.cpp -o inventory_test && ./inventory_test`. Model nie zapisuje danych na dysk; sesja solo w pamieci. Interfejs Canvas, bez dodatkowych assetow. Dwie nowe Automation i scenariusz E2E w powyzszych instrukcjach; wymagaja lokalnego UE.

## Migracja mechanik z gry HTML: kalendarz i pogoda (etap 1)

- Port z climate.js (main e1f600b): 48 minut rzeczywistych na dzien gry, cztery pory roku po 10 dni, 40 dni na rok i zmiana pogody co 6 godzin gry.
- Deterministyczna prognoza (sun/rain/snow/wind/cloud/heat) zachowuje algorytm hash i progi oryginalnego JavaScript; nie uzywa czasu systemowego.
- Serwerowy ASurvivalClimateDirector powstaje automatycznie w SurvivalGameMode. ElapsedSeconds jest replikowane, a GetClimate() udostepnia kalendarz w Blueprintach.
- HUD pokazuje rok, dzien, godzine, sezon i pogode. Poczatkowy widok to Year 1 | Day 1/40 | 06:00 | summer | sun.
- TimeScale=1. Aby szybko sprawdzic sezon: dodaj aktora SurvivalClimateDirector na mapie i ustaw ElapsedSeconds=57600 dla zimy; GameMode nie utworzy drugiego.
- Test przenosny: g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/portable/climate_test.cpp -o climate_test && ./climate_test
- Test Unreal Automation: Tools -> Test Automation -> SurvivalStarter.Climate. E2E: uruchom Play, sprawdz HUD, zmien ElapsedSeconds i przetestuj dwie instancje PIE, porownujac czas i pogode.
- UWAGA: Ten etap przenosi tylko zegar i algorytm prognozy. Jeszcze NIE przenosi opadow/efektow wizualnych, temperatury, sniegu na terenie, rolnictwa, budowania, NPC, zapisu ani kompletnego multiplayer. Nie wprowadzono assetow 3D.
- Instalator 1.2 moze pobrac nowe pliki C++, ale jego wczesniejszy problem weryfikacji backupu katalogu Intermediate wymaga osobnej poprawki. Nie scalac bez kompilacji i testu PIE na Windows.

## Stage 2 — forestry and mining (UE test channel)
- The original engine.js rules are preserved: three axe hits, wait for the trunk to fall, three cuts; every cut yields one log (Wood), Bark and Branch. Collect any available bundle with E. Three pickaxe hits release nine stones; collect only after settling.
- Select the starter tools independently of quick slots: **5 axe**, **6 pickaxe**, **0 hands**; **left mouse** strikes when the backpack is closed, **E** collects; 0.48 seconds between swings. Inventory weight/slot limits remain 30 kg / 12 slots; Bark 300g, Branch 500g (prototype balance). Full capacity rejects the whole bundle, leaving it available. Regrowth: tree 100s, rock 60s after final collection, delayed if a pawn is nearby.
- Two primitive test nodes spawn near the first player on a valid visible floor if the map has no authored harvest nodes; designers can instead place SurvivalHarvestActor and choose bRock. Nodes do not block movement yet. Simplified 1.5s settle and trunk tilt, not original rigid-body fragments, collision, physics or terrain generation. No LAN replication, save migration, tools crafting or talent bonuses in this stage.
- Portable harness: `g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/portable/harvest_test.cpp -o harvest_test && ./harvest_test`.
- UE Automation: Survival.Harvest.Lifecycle. Manual PIE: approach the tree and look at the trunk; 5, LMB three times (wait .48s between), wait until fallen; LMB three times, E; check three Wood/Bark/Branch. Approach rock, 6, LMB three times, wait, E; check nine Stone. Try wrong tool, E before settling, repeated E, full backpack, and observe regeneration. UE build and PIE must be verified on Windows before calling this stable.

## Stage 3 — construction and environment (UE test)
- Harvest wood and stone, press B to toggle build mode, C to cycle Wood floor (3 wood), Wood wall (4 wood), Fence (2 wood), Stone wall (5 stone); R rotates in 90-degree increments. Aim at valid flat ground; green/red outline uses the exact placement validation. LMB places a blocking piece, X demolishes a nearby player-paid piece and returns half the original cost rounded down (full backpack refuses demolition). B exits. Cost is deducted only after spawn, from all stacks. Grid 200 cm. Four ground-level recipes only: no roofs, doors, layers, level requirements, storage, saves or LAN yet.
- Four test deposits near player spawn (tree, rock, iron ore, copper ore) when no authored nodes exist. Harvest as before (5 axe / 6 pickaxe, LMB then E); iron/copper yield nine units each in this prototype, masses 2.2/1.9 kg, no smelting. Ores are distinct inventory materials. Compound primitive trees, rocks, ore patches and instanced grass use engine meshes/materials, no imported textures or calibrated realistic asset pack. Grass is decorative and fixed near the start. Rain, snow and wind use 96 viewer-relative instanced particles driven by the existing forecast; sun/cloud/heat have no new effect yet. No weather damage, terrain generation, precipitation accumulation or physics simulation added.
- PIE check: approach a harvest node and collect wood; B/C/R, aim at a clear flat floor and LMB; verify exact cost, inability to place on occupied sites, player collision and X refund. Test all four recipes, poor resources and full bag. Verify mineral names and correct stacks. For weather preview use the ClimateDirector actor in PIE and increase TimeScale (e.g. 60) to advance the original forecast.
- Portable: `g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/portable/build_scenery_test.cpp -o build_scenery_test && ./build_scenery_test`. UE Automation: Survival.Build.Transaction; compile, collision/preview and visuals need Windows UE 5.9 verification.

## Stage 4 — crouch, outfit and personal crafting (UE test)
- Hold **Left Ctrl** to crouch (180 cm/s); release to stand if capsule clearance allows. Sprint and jump are blocked while crouching. Backpack blocks both WASD axes.
- **I / Tab** opens the expanded backpack: 12 existing slots, five separate clothes slots (head, torso, legs, feet, hands), 3D preview, eight personal recipes. Click one recipe to craft a single item; green rows mean the complete transaction fits. Select a crafted garment and press **F** (or click the matching empty clothes slot); click occupied clothes slot to unequip. Failed craft/equip/unequip leaves all resources intact. Worn mass is displayed separately from the backpack's 30 kg limit.
- Craft rope, torch, stone knife, cap, tunic, trousers, boots and gloves from bark/branch/wood/stone/rope. Early-game costs are prototype balance because the textile stations are not ported. Torch lighting and knife usage are not yet implemented; clothing can be worn and removed but does not yet affect warmth or armor.
- Model preview: actual pawn skeletal mesh if present, otherwise a primitive 3D mannequin with garment geometry indicators. Click model or V to rotate. Preview actor is local, collision-disabled and destroyed when inventory closes. There are no imported character/clothing meshes or animation assets yet. Actual skeletal mesh displays reference pose; garments are visualized on the fallback mannequin only.
- PIE checklist: Ctrl hold/release, crouch under low ceiling and try Shift, open backpack and try WASD. Harvest bark; craft Rope then Cap; wear via F, rotate, click head slot to unequip, test full backpack and missing materials. Check original gathering/building and FPS with preview open.
- Portable: `g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/portable/equipment_craft_test.cpp -o equipment_craft_test && ./equipment_craft_test`; UE Automation: Survival.Equipment.CraftingAndWear. Windows UE build/PIE and scene capture need local verification.

## Stage 5 — equipment loadout (UE test)
- The 12-slot backpack is unchanged. Equipment now contains 12 slots: head, torso, legs, feet, hands, cloak, melee 1, shield, axe, pickaxe, utility (torch), melee 2. F equips or safely replaces a compatible item; clicking an occupied equipment slot returns it to the backpack if capacity allows. Clicking an empty slot equips the selected compatible item.
- The previous starter axe and pickaxe are actual items in their own slots, granted once per spawned character. 5 selects the equipped axe, 6 the equipped pickaxe, 7 primary melee weapon, 8 secondary melee weapon, 0 hands. Removing a tool disables its harvesting action. No duplicate starter equipment after unequipping. The stone knife and wooden club fit either melee slot; F equips the primary, click the empty secondary slot to equip there; selecting one does not yet implement combat damage. Shield and cloak are equipment only, without blocking/armor/temperature effects. The torch is a utility item without lighting yet.
- Five new recipes (cloak, wooden club, wooden shield, stone axe, stone pickaxe) are on page 2; the existing eight are on page 1. Click the page header to switch. All costs use currently available materials. The fallback 3D mannequin shows simplified accessory geometry, not imported assets or animations.
- Manual E2E on Windows: open I, verify two starter tools in their own slots; unequip axe, close I, press 5 and try chopping; equip it again and verify chopping. Switch crafting page, harvest resources, craft club, shield and cloak, equip via F, rotate model with V, switch club to knife, return items to bag; try a full inventory and ensure nothing disappears. Verify 0/5/6/7/8 and old construction controls. Run Survival.Equipment.CraftingAndWear in UE Automation. Windows build and PIE not yet verified by ChatGPT.
- Portable tests: all 13 recipes, twelve slots, one-time starter gear, exact conservation on swaps and full backpack, page bounds and craft/equip/unequip integration.

## Stage 6 — universal weapon slots (UE test)
- Two adjacent Weapon 1/Weapon 2 slots share one weapon-category rule, independent of melee or ranged family. All weapon items (knife, club, wooden sword, stone spear, hunting bow and battle axe) fit EITHER slot. New weapon types only need weapon metadata, not changes to either slot. The stone harvesting axe stays in its own tool slot; the battle axe is a distinct combat item. No dedicated bow/sword slot.
- Select a backpack weapon: compatible slot rows turn green. F equips/replaces Weapon 1; click either highlighted row to equip or swap the different item atomically. Click an occupied row with no different compatible item selected, or right-click it, to unequip. A failed swap leaves both items intact. 7/8 select the corresponding equipped weapon; only one is selected at a time.
- Four new crafting recipes (wooden sword, stone spear, hunting bow, battle axe), 17 total across 3 pages. Existing item/recipe IDs and equipment slot IDs unchanged. Preview uses schematic original primitive silhouettes, not commercial game assets.
- Combat attacks, shooting, projectiles, ammunition, weapon animations and defense effects are not implemented. Weapon category, recipe, slot selection and item conservation are functional portable code.
- Manual Windows E2E: I, craft bow and sword (page 2), battle axe (page 3), equip bow into Weapon 1 and sword into Weapon 2, swap with spear, then swap bow to Weapon 2. Try selecting shield/stone axe in weapon slots (must not equip), swap with full backpack, right-click to remove, close I, switch 7/8; verify correct HUD name and rotate preview with V. Windows UE build/PIE/native automation not executed here.

## Stage 7 — original procedural art (UE test)
- Original tileable 256×256 albedo, normal and roughness PNGs for 17 surfaces (51 maps): tree bark, leaves, stone, iron/copper ores, grass, prototype ground, timber, stone wall, leather, cloth, steel, berry/water pickups and rain/snow/wind particles. 25 original 64×64 inventory icons, one per current item. The geometry is still the existing lightweight primitive prototype; these are stylized procedural materials, not photogrammetry or imported realistic meshes.
- The editor-only Python plugins are enabled in the descriptor. Art/GenerateTextures.py uses only Python standard library. Art/ImportSurvivalArt.py generates source PNGs into Saved/SurvivalArtSources, imports into /Game/SurvivalArt/Textures, creates /Game/SurvivalArt/Materials materials, and writes Saved/SurvivalArtImport.json only if all 93 assets exist. Existing assets in this dedicated namespace are preserved. No map assets are saved or changed. Runtime material loading falls back to the original primitive materials if the art is absent.
- The 2.0 installer compiles first and attempts a headless editor import before launching the editor. It skips an already complete import when its source signature and expected files match. If import fails, it reports ArtImport.log and continues to launch with fallback visuals. Use the new installer, not older installers which do not transfer the Art scripts. For manual import with the editor closed: UnrealEditor-Cmd.exe "<project>\SurvivalStarter.uproject" -run=pythonscript -script="<project>\Art\ImportSurvivalArt.py" -unattended -nop4. No external Python install required.
- Existing harvest, building, resource-drop, scenery and preview actors load these materials. Only recognised Engine/LevelPrototyping grid-floor materials are replaced in play; not custom terrain. Inventory icons have a color fallback. Art does not alter physics, harvest, item costs, construction or save content. Cooking/packaging standalone game is not yet configured for these dynamically loaded materials.
- Tests: python Art/TestTextures.py validates periodic noise, deterministic RGB/normal/roughness maps, PNG CRC and icon uniqueness, and a MOCK of import, saving, idempotence and error handling. Actual UE asset import, shader rendering and PIE must be verified on Windows with Survival.Art.ImportedAssets automation. Check bark/leaves, iron/copper, grass, a newly built wooden floor and stone wall, inventory items and equipment preview. Inspect ArtImport.log if missing art.

## Stage 8 — Chapter I: First Steps (UE test)
- Story mode starts on each spawned player. The first seven objectives are meet the mentor, gather/carry 6 wood + 6 bark, craft rope, craft cap, wear cap, place a wooden floor and report to the mentor. This is a prototype of learning through quests, not the finished birth prologue or portal story.
- A neutral prototype mentor NPC is created on valid ground near spawn if the map has none. E to talk when looking at them or within clear 2 m interaction range; the right-side quest tracker gives distance/direction. The mentor is a primitive with a nameplate and situational dialogue, not yet a full animated AI. Two trees are generated in the default empty test area (existing authored harvest nodes are preserved).
- J opens/closes the right-side quest journal (game continues in real time). The tracker shows current task and materials; the journal displays completed objectives and learned skills. Existing I/Tab inventory, 5 axe, E collect, F equip, B build, C/R, LMB remain. The backpack shows locked recipe requirements.
- Knowledge: meeting mentor teaches gathering; holding the required materials teaches fiber crafting (rope/torch); making rope teaches tailoring; wearing the crafted cap teaches construction; a paid wood floor and final mentor conversation unlock advanced recipes. Starter tools remain equipped, allowing familiar harvesting. Existing recipe costs unchanged. Invalid actions, incomplete payments and duplicate interactions cannot advance the chapter or award duplicate items; knowledge itself is the reward.
- F9 enables free sandbox mode for the remainder of the current play session, all recipes unlocked, quest progress freezes. Restart Play to return to a fresh story. No persistence or travel implemented yet; normal UE Play restart resets inventory and knowledge. No fabricated birth cutscene, portal, full dialogue trees, NPC AI or other world yet.
- Manual Windows E2E: start Play, press J, find mentor with distance hint, E. Harvest both trees with 5/LMB (3 hits, wait, 3 cuts, E), check materials 6/6. I: craft rope; craft cap; select cap and F. Close I, B then aim at clear floor and LMB; return to mentor, E; verify all skills and completed tasks. Try crafting locked recipes, invalid build location, repeatedly talking, dropping/recollecting same bark, full bag, F9 then restart Play. If a level has no valid mentor spawn, place ASurvivalMentorActor in the map manually or use F9. Run Survival.Story.FirstChapter in UE Automation.
- Portable: g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/portable/story_test.cpp -o story_test && ./story_test. UE Windows compile/PIE and native Automation have not been executed in this environment.

### Equipment library — learn, then create (2.2)
- Fix Windows UE 5.9 C3535/C2440/C2665 in scenery floor tracing by explicitly declaring the pawn pointer (instead of deducing `auto*` from TObjectPtr).
- 26 recipes, 34 item IDs, 4 pages; all prior IDs preserved. Nine new items: staff, mace, sling, stone hammer, hoe, shovel, woven hood, fiber vest, bark sandals. Staff/mace/sling fit either universal weapon slot; tools use Utility; garments use matching clothing slots.
- In story mode: mentor unlocks knowledge categories, right-click an eligible recipe to study, left-click a learned recipe to craft. The tutorial rope and cap are automatically taught to prevent a progression deadlock. F9 bypasses knowledge for the session. No save persistence yet. New tools/weapon types are inventory/equipment prototypes, not new farming/combat systems.
- 34 original inventory icons, generated on editor art import. 16 actual OBJ source meshes in `Art/EquipmentLibrary.py`: seven CC0 third-party weapon/axe models and nine original static schematic proxies. Export offline: `python Art/EquipmentLibrary.py Saved/EquipmentSources`. To optionally import into Unreal, enable Python Editor Script Plugin; run in UE Python console: `import sys; sys.path.insert(0, r"FULL_PROJECT_PATH/Art"); import EquipmentLibrary; EquipmentLibrary.import_into_unreal(r"FULL_PROJECT_PATH/Saved/EquipmentSources")`. Imports into /Game/SurvivalArt/EquipmentLibrary; no automatic replacing or applying assets in gameplay. Windows editor import, scale, materials and rigging remain unverified. Clothing meshes are unrigged proxies. Realistic worn clothing requires compatible skeletal mesh/rig and fitting.
- Source: Quaternius [Low poly medieval weapons](https://opengameart.org/content/low-poly-medieval-weapons), CC0 1.0, retained OBJ/MTL. More candidate packs (not included): [Modular Weapons Pack](https://quaternius.com/packs/medievalweapons.html), [Modular Character Outfits Fantasy](https://quaternius.com/packs/modularcharacteroutfitsfantasy.html), [Fantasy Props MegaKit](https://quaternius.com/packs/fantasypropsmegakit.html); verify individual downloads and rig before integrating; some tiers paid.
- Portable C++ tests and Python export/import-mock tests; actual UBT/UHT/PIE and optional static mesh import require Windows UE test.

### Equipment visual integration — 2.3 (pending Windows verification)
- Automatic optional static mesh commandlet after successful C++ build; 21 OBJ meshes exported (7 CC0 Quaternius and 14 original low-poly proxy models). Canonical file names, material slots, independent source signature, verified asset type and marker Saved/SurvivalEquipmentImport.json. Existing assets are preserved. Incomplete import is reported in EquipmentImport.log and falls back without blocking editor launch.
- Select equipped axe (5), pickaxe (6), either weapon (7/8), hands (0). Actual selected item drives a non-colliding **local camera-relative prototype view model**, hidden in inventory/build mode/death and on unequip. This is not a rigged hand animation or true third-person socket attachment. Inventory proxy mannequin displays imported weapons/tools if present, otherwise original schematic parts.
- Imported geometry is centered and scaled to a safe size using bounds, with generated material mapping by named surface slots. Existing old manually imported meshes are not overwritten. New static clothing proxies remain unrigged.
- Test: in Windows run installer 2.3, inspect Build.log, ArtImport.log and EquipmentImport.log. Play, 5/6/0, open I, equip weapons in both slots and use 7/8 after closing I, unequip active item and confirm visual disappears. Check build mode and rotation/zoom; record 10–30 seconds or screenshots and full SHA. No change to combat/farming mechanics or quest rules.
- Static asset preview rendered from actual exported OBJ in Blender, not a UE/PIE screenshot. Visual test in UE: **not executed**, unavailable Windows engine. Portable test suite and mock imports are not a substitute.

### 2.3.1 hotfix — render commandlet (Windows feedback)
- User report attached a successful 2.2 build log (0 UBT actions, commit 034f260990d9f647ffef22fb08bda0cabae38edb), with no equipment importer. The material import failed at M_Bark recompile because renderer was disabled in the Python commandlet. Fix installer 2.3.1 uses -AllowCommandletRendering for both art and equipment commandlets; this is a new installer requirement, not just a source update.
- Held view fallback is centered closer to the camera, with explicit visibility and logging for selected imported mesh or primitive fallback. The local pawn already controls visibility; owner-only view filtering is not needed. This is a precaution, not a confirmed cause of the 2.2 report.
- Install the NEW 2.3.1 ZIP (not the older launcher); close Unreal before update. Verify Build.log, ArtImport.log, EquipmentImport.log and in Play press 5/6/0. If a model is not visible, send the latest project Saved/Logs/SurvivalStarter.log and the three installer reports. Look for SurvivalEquipment: selected ... in the project log. Actual Windows rendering test pending.

## Local appearance editor

Press P to open the editor. Choose a row with Up/Down and adjust with Left/Right, or click the left or right half of a row. V turns the model, Z toggles a portrait, P saves to the local GameUserSettings.ini and Tab cancels. Profiles affect the inventory preview and do not change collision, stats, the first person arms or the gameplay skeleton. The detailed models wear a base outfit. Gear slots still control equipment and the weapon preview. Use an online update to install the ProceduralMeshComponent dependency and generate M_AvatarV1. The previous mannequin is a fallback if the shader is missing.

Anatomical data adapted from MakeHuman Community under CC0, with original clothing, accessories and profile controls. Source files at https://github.com/makehumancommunity/makehuman/tree/master/makehuman/data

- 3dobjs/base.obj (d26635e9326e3cca30778fd7b9c00062b03cce09)
- targets/macrodetails/caucasian-female-young.target (9d1f0cbeedc9a6a51abe33f1ebb5fa7c5a7edbf1)
- targets/macrodetails/caucasian-male-young.target (c3b82f92c5ced85599199cd184b0faf3b3fc6881)
