# R11 — dostęp drabiną, prototyp UE 5.9
Niezależna paczka testowa, nadbudowa #97 (SHA 5dc6833e306eeed38ca4c24a114d7060e7ac7417), bez zmiany stabilnej mapy. Zaktualizowany szyb 8×8 m, 30 m wysokości, 6 podestów. Otwór przy drabinie 1,8×1,45 m; winda pozostaje w niezależnym kanale 4,4 m. Wschodnie dojście do drabiny oznaczone deską z metalową płytą; pozostałe krawędzie chronione barierkami i ścianą. Na najniższym poziomie podłoga pod drabiną jest pełna.

## Zawartość
18 FBX, 37 strukturalnych UCX, 112 rozmieszczeń, 24 mapy PBR z wcześniejszego R11 (używane Rock/Wood/Iron), zapakowany .blend, dwa rendery rzeczywistej geometrii (nie UE/PIE). Winda wykorzystuje ten sam kod z #97. Drabina ma własny aktor, model przenośny i podłączenie do istniejącego sterowania. Solo.

## Uruchomienie na kopii projektu Windows
1. Zamknij UE. Rozpakuj cały ZIP, zrób kopię projektu, źródła zgodne z #96 lub #97. W katalogu R11ShaftClimb w PowerShell:
   ` .\ApplyRuntime.ps1 -Project 'C:\Test\SurvivalStarter.uproject' -ConfirmTestCopy `
   Skrypt sprawdza oba pliki Character oraz odmawia nadpisania innych wersji. Kopia zapasowa w Saved/R11ClimbBackup.
2. Kompiluj SurvivalStarterEditor w UE 5.9 (UBT); nie kontynuuj w razie błędu. Włącz Python Editor Script Plugin oraz Editor Scripting Utilities.
3. Import do osobnej przestrzeni:
   ` .\RunImport.ps1 -Project 'C:\Test\SurvivalStarter.uproject' -Engine 'D:\EPIC\UE_5.9' -ConfirmImport `
   Odczytaj kit/UE_import_report.json. Nie importuj dwa razy do tej samej przestrzeni.
4. W edytorze utwórz pustą mapę **R11ShaftClimbTest**, bez PlayerStart, z SurvivalGameMode. W konsoli Python ustaw własne ścieżki:
   ```python
   import os
   os.environ["RUIN_KIT_DIR"] = r"C:\TestKit\R11ShaftClimb\kit"
   os.environ["R11_CLIMB_CONFIRM"] = "YES"
   p = r"C:\TestKit\R11ShaftClimb\PlaceShaft.py"
   exec(compile(open(p, encoding="utf-8").read(), p, "exec"), {"__name__":"__main__"})
   ```
   Skrypt tworzy 112 modułów, windę, anchor drabiny, 6 lamp i PlayerStart. Zapisz mapę po obejrzeniu.
5. PIE Solo. Z dolnego wejścia idź do północnej ściany, od wschodniej strony drabiny do metalowej płyty widocznej na podłodze. HUD ma pokazać [E] Climb ladder. E: wejście, W/S: góra/dół, zatrzymanie co 6 m. Puść i naciśnij ponownie, żeby iść dalej. E na podeście: zejście w stronę płyty. Sprawdź każdy poziom w obu kierunkach, powrót do WASD, brak teleportowania, brak wejścia ze sprintu w powietrzu / kucając, E między poziomami, przeszkodę na dojściu i osobno windę.
6. Zapisz zrzut lub krótkie wideo z rzeczywistego PIE i log. Jeżeli wystąpi problem, nie publikuj stabilnej wersji.

## Ograniczenia
Model nie uruchamia animacji dłoni/nóg na drabinie, używa kontrolowanego trybu Flying z ruchem kapsuły, bez animacji wspinania, bez LAN i bez osobnej mechaniki staminy. Otwarta wschodnia krawędź jest ryzykiem upadku, bramka podestu jeszcze niezaimplementowana; celowo nie automatyzujemy blokowania kolizji. Zapis F5 jest blokowany w czasie wspinania. Usunięcie anchora lub śmierć zwalnia tryb wspinania. Nominalna prędkość 1,1 m/s, ograniczenie kroku może spowolnić przy niskim FPS. UHT, UBT, import UE, PowerShell i PIE niezweryfikowane. Brak gotowych integracji światowej i animacji kołowrotu. Render offline nie jest dowodem rozgrywki.
