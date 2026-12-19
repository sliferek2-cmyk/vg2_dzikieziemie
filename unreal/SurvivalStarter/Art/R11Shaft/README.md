# Dzikie Ziemie — R11, szyb A (prototyp)
Osobny zestaw, nie aktualizacja stabilna. Projekt źródłowy bazuje na PR #96, commit 9973fb2fc5542ee3b9f7fce8a9335f0dc4f03df1.
Szyb V1: 8 × 8 m, 30 m różnicy wysokości (−30 do 0 m), podesty co 6 m, pomieszczenia krańcowe 12 × 12 m. Kabina z 3,5 m przestrzeni użytkowej, kołowrót, drabiny i prowadnice. Cztery pośrednie podesty nie są aktywnymi przystankami.
W pakiecie 13 FBX, 26 UCX, 94 rozmieszczenia, 24 mapy PBR z wcześniejszego zestawu R11 (używane Rock/Wood/Iron), plik .blend oraz render przekrojowy z Blendera, nie screenshot UE.

## Test na Windows (wyłącznie kopia projektu)
1. Rozpakuj całość, zamknij UE i stwórz kopię projektu zgodną z bazą. Nie używaj instalatora stabilnej gry.
2. W PowerShell w katalogu R11Shaft:
   ` .\ApplyRuntime.ps1 -Project 'C:\Test\SurvivalStarter.uproject' -ConfirmTestCopy `
   Skrypt odmawia nadpisania innej wersji Character i innych istniejących plików. Backup w Saved/R11ShaftBackup. Następnie kompiluj SurvivalStarterEditor w UE 5.9 (UBT); błędy są blokadą dalszego testu.
3. Włącz w kopii Python Editor Script Plugin i Editor Scripting Utilities. Uruchom import:
   ` .\RunImport.ps1 -Project 'C:\Test\SurvivalStarter.uproject' -Engine 'D:\EPIC\UE_5.9' -ConfirmImport `
   Import tworzy nową przestrzeń /Game/SurvivalArt/R11Shaft, nie zmienia SurvivalMap. Sprawdź kit/UE_import_report.json oraz log.
4. W edytorze utwórz pustą mapę **R11ShaftTest**, bez PlayerStart, z SurvivalGameMode. W konsoli Python ustaw (dopasuj ścieżki):
   ```python
   import os
   os.environ["RUIN_KIT_DIR"] = r"C:\TestKit\R11Shaft\kit"
   os.environ["R11_SHAFT_CONFIRM"] = "YES"
   exec(compile(open(r"C:\TestKit\R11Shaft\PlaceShaft.py", encoding="utf-8").read(), "PlaceShaft.py", "exec"), {"__name__":"__main__"})
   ```
   Skrypt umieszcza 94 moduły, windę, 6 lamp i PlayerStart. Zapisz tylko po obejrzeniu sceny.
5. PIE Solo: podejdź od wschodu do kabiny; wejdź na platformę, skieruj celownik na boczną ścianę i użyj E. Wyjdź na zachodnim górnym podeście; obróć się, wróć do środka i użyj E. Weryfikuj wejście bez skoku na szczelinie 25 cm, przenoszenie gracza, blokadę bramy poza piętrem, zatrzymanie przy przeszkodzie oraz FPS. Nominalna jazda 20 s + czas zamknięcia 0,6 s; limit kroku czasowego może zwolnić windę przy niskim FPS.
6. Zapisz zdjęcie lub krótki film z PIE oraz log. Nie publikuj stabilnej wersji bez PASS.

## Ograniczenia
Przenoszenie postaci przez ruchomą platformę, kompilacja UHT/UBT, import UE i skrypty PowerShell nie zostały uruchomione. Swept collision dotyczy platformy, nie wszystkich dzieci klatki; oddzielny test PIE potrzebny. Bramy używają tymczasowych brył, drabina jest dekoracyjna, brak wspinania, animacji kołowrotu, LAN i zapisu. Brak połączenia z produkcyjną mapą i resztą podziemi.
