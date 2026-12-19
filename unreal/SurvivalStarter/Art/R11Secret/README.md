# R11 — rozwidlenie żył, komora minerałów i ukryty depozyt
Kontynuacja #101. Nowa pętla T14/T17 od T18, odnoga T15 do Komory Minerałów 28×20×7 m, T16 do Depozytu 10×8×3 m. T14/T15 otrzymały łamane przebiegi zamiast pierwotnych przekątnych, tak by rozdzielić T14 od T18 i zapewnić szczelne, szerokie wejścia do komnat. Centra i rozmiary komnat katalogu zachowane. 1119,25 m nowych prostych segmentów między 5 zakrętami, 11 nowych FBX, 89 nowych UCX, 729 statycznych instancji całości, 153 lampy. Suma długości korytarzy jest większa niż rozpiętość kompleksu; cel 1–2 km dotyczy rozpiętości mapy, nie sumy rozgałęzień.

## Mechanika (test solo)
- Patrz na pękniętą płytę na zachodniej ścianie Komory Minerałów, naciśnij E z odległości do 1,5 m. Panel odsuwa się w górę przez 1,2 s. Blokada kolizji zostaje aż do pełnego otwarcia. Brak zamykania i zgniatania.
- Ujawnione przejście ma 1,8 m szerokości i 2,4 m wysokości. Skrzynia na końcu: E, 4 żelaza + 2 miedzi (ruda), tylko faktycznie przyjęta ilość odejmowana od zapasu. Pełny plecak zachowuje resztę. Ponowne otwarcie pustej skrzyni nie generuje łupu.
- Dwie oddzielne żyły wydobywcze żelaza i miedzi wykorzystują dotychczasowe ASurvivalHarvestActor (6: kilof, LMB: uderzanie, E: zbieranie, regrowth 60 s po wyczerpaniu i braku gracza). Cztery nowe złoża ozdobne to modele statyczne, nie źródła surowców.
- Stan depozytu i panelu jest sesyjny, nie ma jeszcze zapisu świata ani synchronizacji LAN. F5/F6/Home w izolowanej mapie zablokowane; używaj tylko kopii (pozostałe ścieżki zapisu nie są zweryfikowane).
- Podglądy Blender pokazują rzeczywiste nowe modele; kamienie w otwartej skrzyni są dekoracją tylko renderu, a nie wizualnym stanem inwentarza.

## Windows — kopia projektu
1. Wymaga kodu z #101, w tym 60m windy/drabiny. Jeśli checkout aktualnej gałęzi ma już patch, pomiń ApplyRuntime. Jeśli jest dokładnie #101, zamknij UE i z katalogu R11Secret (rozpakowany ZIP) uruchom:
   ```powershell
   .\ApplyRuntime.ps1 -Project 'C:\Test\SurvivalStarter.uproject' -ConfirmTestCopy
   ```
   Skrypt kontroluje hash dwóch plików Character i brak trzech nowych plików, zapisuje backup, cofa własne zmiany w razie błędu. Potem UBT SurvivalStarterEditor UE 5.9; przerwij na błędzie.
2. ZIP zawiera pięć kitów. Z R11Gallery, R11ShaftClimb, R11Network, R11Lower i R11Secret uruchom poniższe polecenie **tylko dla przestrzeni jeszcze niezaimportowanych**. Włącz Python Editor Script Plugin oraz Editor Scripting Utilities:
   ```powershell
   .\RunImport.ps1 -Project 'C:\Test\SurvivalStarter.uproject' -Engine 'D:\EPIC\UE_5.9' -ConfirmImport
   ```
   Zweryfikuj UE_import_report.json po każdym imporcie.
3. Nowa pusta mapa **R11SecretTest** bez PlayerStart, SurvivalGameMode. W konsoli Python edytora:
   ```python
   import os
   os.environ["RUIN_KIT_DIR"] = r"C:\TestKit\R11Secret\kit"
   os.environ["R11_SECRET_CONFIRM"] = "YES"
   p = r"C:\TestKit\R11Secret\PlaceSecret.py"
   exec(compile(open(p, encoding="utf-8").read(), p, "exec"), {"__name__":"__main__"})
   ```
4. PIE: start w T18 przed rozwidleniem. Idź na północ do odnogi na zachód, następnymi zakrętami do Rozwidlenia. Północ do Komory Minerałów, zachód do sekretnej płyty. Sprawdź że przed E nie przejdziesz; po zakończeniu ruchu przejdź do skrzyni. Sprawdź przepełniony plecak, powtórne E, próby wydobycia obu rud (kilof musi być wyposażony), powrót T17 do Gniazda, oba szyby i płynność. HUD pokazuje kontekst. Zapisz zrzut lub wideo rzeczywistej rozgrywki. Nie zapisuj mapy do czasu testu.
5. Kod, aktorzy i mapa mają status testowy, brak automatycznej zmiany stabilnej gry.
 
## Reprodukcja
```sh
python test_secret.py
blender -b --python-exit-code 1 --python build_secret.py -- kit
blender -b --python-exit-code 1 --python test_secret_fbx.py -- kit
g++ -std=c++17 -Wall -Wextra -Werror -I Runtime test_exploration.cpp -o test_exploration
./test_exploration
g++ -std=c++17 -Wall -Wextra -Werror -I TestSupport test_ore.cpp -o test_ore
./test_ore
python render_plan.py kit/manifest.json R11_Secret_Plan.png
```
W checkout nagłówki są w Source/SurvivalStarter, nie Runtime/TestSupport (te foldery są w ZIP). Brak obcych assetów. W przyszłości: T20–T22 do szybu C, mechanizm odkrycia z fabuły, stan trwały skrzyń, komnaty i AI.
