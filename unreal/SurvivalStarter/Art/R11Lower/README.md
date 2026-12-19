# R11 — szyb B / V3 i poziom −90 m
Kontynuacja #100, bez zmiany mapy stabilnej. Dwie długości urządzeń 30/60 m (domyślnie 30), 11 podestów V3 co 6 m, osobny anchor i winda. Dolne północne wyjście prowadzi przez T18 (253 m) do Gniazda 24×22×6 m i T19 (174 m) do Areny Sztygara 28×26×9 m. Razem 427 m nowych korytarzy. 4 nowe oryginalne FBX / 51 UCX, 578 statycznych instancji całości, 97 lamp. Wlot B ma wysokość 7,5 m zamiast katalogowych 5 m, by zmieścić kołowrót; dolny pierścień zachowuje 5 m. Wejścia T14/T17/T20/T21 są jeszcze ścianami; nie ma potworów ani walki. PBR własne i ponownie użyte z poprzednich pakietów.

## Uruchomienie na Windows (kopia, nie stabilny projekt)
1. Wymaga kodu z #100, w tym wcześniejszych #97–99. Jeśli checkout nowej gałęzi ma już patch, nie uruchamiaj ApplyRuntime. Jeśli masz dokładnie poprzednie źródła, zamknij Unreal i z katalogu R11Lower uruchom:
   ```powershell
   .\ApplyRuntime.ps1 -Project 'C:\Test\SurvivalStarter.uproject' -ConfirmTestCopy
   ```
   Skrypt kontroluje hash 7 plików, kopiuje je do backupu, odmawia nieznanej wersji. Potem kompiluj SurvivalStarterEditor przez UBT UE 5.9. UHT, UBT i test PowerShell Windows wymagają lokalnej walidacji.
2. ZIP zawiera cztery kity. Włącz Python Editor Script Plugin oraz Editor Scripting Utilities. Uruchom poniższe polecenie osobno w R11Gallery, R11ShaftClimb, R11Network i R11Lower **tylko jeśli dana przestrzeń assetów jeszcze nie istnieje** (wcześniejsze dokładne wersje można zachować). Po każdym imporcie sprawdź receipt:
   ```powershell
   .\RunImport.ps1 -Project 'C:\Test\SurvivalStarter.uproject' -Engine 'D:\EPIC\UE_5.9' -ConfirmImport
   ```
3. Utwórz pustą mapę **R11LowerTest**, bez PlayerStart, SurvivalGameMode. W konsoli Python edytora:
   ```python
   import os
   os.environ["RUIN_KIT_DIR"] = r"C:\TestKit\R11Lower\kit"
   os.environ["R11_LOWER_CONFIRM"] = "YES"
   p = r"C:\TestKit\R11Lower\PlaceLower.py"
   exec(compile(open(p, encoding="utf-8").read(), p, "exec"), {"__name__":"__main__"})
   ```
4. Skrypt tworzy cały sektor od #100 + B, start 7 m przed zachodnim wejściem, dwa urządzenia każdej kategorii. W edytorze bramka B może być na domyślnych 30 m przed PIE; w BeginPlay pozycja jest konfigurowana na 60 m. Gra solo. Niedokończona mapa nie jest zapisywana automatycznie.
5. PIE: wywołaj windę na górnym zachodnim doku E, wsiądź, naciśnij E i zjedź; wyjdź wschodnim dokiem, obejdź północny pierścień i idź na północ T18, w Gnieździe skręć na wschód T19 do Areny. Przejdź do drabiny i sprawdź 11 podestów W/S oraz E. Sprawdź również powrót i niezależną windę szybu A. Nie zapisuj mapy do czasu testu; nagraj rzeczywisty zrzut lub wideo. Ściany nowych komnat wyznaczają koniec sektora.

## Reprodukcja
W katalogu R11Lower z sąsiednimi zestawami:
```sh
python test_lower.py
blender -b --python-exit-code 1 --python build_lower.py -- kit
blender -b --python-exit-code 1 --python test_lower_fbx.py -- kit
g++ -std=c++17 -Wall -Wextra -Werror -I Runtime test_deep.cpp -o test_deep
./test_deep
python render_plan.py kit/manifest.json R11_Lower_Plan.png
```
W checkout źródła C++ są w Source/SurvivalStarter, a nie Runtime. W ZIP Runtime to kopia 7 zmienionych plików. R11_Lower.blend pokazuje rzeczywisty złożony szyb w przekroju (ściany i powłoki ukryte tylko na renderze). Podgląd nie pochodzi z rozgrywki. 
