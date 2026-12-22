# R11 — górna sieć starej kopalni (−30 m)
Nadbudowa PR #99 (b3ec674ac6f0d1bce082289616ee21e7b12bd2d1). Projekt testowy, nie aktualizacja stabilnego instalatora.

## Zakres
- 951,5 m sześciu korytarzy T04–T09 (907,5 m nowych, 44 m zachowanych), połączonych z dolnym wejściem szybu A. 79 nowych instancji tunelu; długości 10–12 m w skali UE.
- Dwie drogi między galerią a węzłem, warsztat 18×14×4 m (dwie skrzynie i ława; dekoracje), komnata straży 24×22×6 m (przestrzeń pod przyszłe starcia), węzeł 13×13×4 m.
- Pięć oryginalnych materiałów wykorzystywane przez nowe moduły (Rock, Moss, WetGround, Wood, Iron — zależnie od modelu; razem pięć). Mapy kolorów, normalne, roughness. 6 nowych FBX, 60 brył UCX, 358 instancji z poprzednimi zestawami, 59 lamp.
- Zasłonięty koniec T09; szyb B i niższe poziomy pozostają niezbudowane. Nie ma jeszcze interakcji skrzyń, bossów, walki, sekretnego mechanizmu ani zapisu łupów. Brak automatycznej zmiany SurvivalMap.
- Moduły skalowane wzdłuż tunelu; test przejścia offline oparty na reimportowanym UCX. To nie jest symulacja capsule sweep w UE.

## Instalacja — wyłącznie kopia projektu
1. Wymagana baza zawierająca kod z #99 (winda, drabina, rig opcjonalny). Skompiluj SurvivalStarterEditor przez UBT UE 5.9. Uaktywnij Python Editor Script Plugin oraz Editor Scripting Utilities. Nie używaj instalatora stabilnego do tego testu.
2. ZIP rozpakuj w całości. Zawiera R11Gallery oraz R11ShaftClimb (FBX, tekstury, manifesty i importery) i R11Network. Jeśli poprzednie przestrzenie /Game/SurvivalArt/R11Gallery i /Game/SurvivalArt/R11ShaftClimb już istnieją oraz pochodzą z tych wersji, NIE importuj ich drugi raz. W pozostałych przypadkach z każdego katalogu uruchom:
   ```powershell
   .\RunImport.ps1 -Project 'C:\Test\SurvivalStarter.uproject' -Engine 'D:\EPIC\UE_5.9' -ConfirmImport
   ```
3. To samo wykonaj z R11Network, sprawdź kit/UE_import_report.json. Importery nie nadpisują istniejących assetów. W razie częściowego importu użyj świeżej kopii projektu.
4. W UE utwórz nową pustą mapę **R11NetworkTest** bez PlayerStart, ustaw SurvivalGameMode. W konsoli Python edytora, wstawiając realną ścieżkę:
   ```python
   import os
   os.environ["RUIN_KIT_DIR"] = r"C:\TestKit\R11Network\kit"
   os.environ["R11_NETWORK_CONFIRM"] = "YES"
   p = r"C:\TestKit\R11Network\PlaceNetwork.py"
   exec(compile(open(p, encoding="utf-8").read(), p, "exec"), {"__name__":"__main__"})
   ```
   Skrypt preflightuje zasoby, tworzy aktorów, usuwa własne aktory na wyjątku, nie zapisuje mapy. Przy błędzie przerwij.
5. PIE: przejdź od zachodniego wejścia do galerii; północna trasa warsztat → węzeł → komnata straży → galeria; w drugą stronę; T09 do zamknięcia; wróć do szybu A i sprawdź windę oraz drabinę. Sprawdź kolizję ze ścianą i skrzynią, wysokość, oświetlenie, płynność, FPS RTX4060. Zapisz mapę dopiero po weryfikacji i wykonaj rzeczywisty zrzut lub wideo PIE.

## Reprodukcja
W checkout, z wygenerowanymi poprzednimi kitami (lub w rozpakowanym ZIP):
```sh
python test_network.py
blender -b --python-exit-code 1 --python build_network.py -- kit
blender -b --python-exit-code 1 --python test_network_fbx.py -- kit
python render_plan.py kit/manifest.json R11_Plan.png
```
Użyj R11_GALLERY_KIT / R11_SHAFT_KIT, jeśli poprzednie kity są w innych folderach. Pillow dla planu. Blender 4.3.2 wykonał rzeczywisty render warsztatu — nie UE. Zapakowany projekt .blend zawiera tylko nowy zestaw i próbkę warsztatu; pełny sektor składa importer na podstawie manifestu.
