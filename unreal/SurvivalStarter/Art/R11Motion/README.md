# R11 Motion — wspinanie i mechanizm windy
Etap po #98 (46458ae301ddb6f710e47f77312b41d3003d87bc). Dwa rzeczywiste animowane modele postaci, zgodne z 55-bone rig z #82/#83 (ce4f65bedd7506f1f2544d0bf8da24eec7d3e1fb). Użyto własnego kodu projektu i osadzonych modeli awatarów pochodzących z MakeHuman CC0 (patrz komentarze źródeł). Kopie funkcji rig w katalogu rig są z tej rewizji, do odtworzenia assetów bez scalania gałęzi #83.
Każdy z dwóch cykli ma 30 klatek interwału (31 próbek), 1 s, 60 cm ruchu; zamiast używać root motion, runtime próbkowany jest z rzeczywistej potwierdzonej odległości wspinania. Cofanie odwraca fazę, zatrzymanie zamraża pozę. W czasie wspinania opcjonalny lokalny skinned mesh pokazuje domyślne ciało wybrane z kreatora, a po zejściu przywraca poprzedni stan. Brak plików lub niezgodność klipu nie blokuje mechaniki drabiny.
Winda: lina bez kolizji biegnie od dachu kabiny do osi kołowrotu i skraca się zgodnie z rzeczywistą wysokością. Obrót bębna odpowiada promieniowi 45 cm; osadzony pierścień głowicy pozostaje statyczny. To wizualna mechanika, nie fizyka liny.

## Instalacja na kopii Windows
Wymaga już przygotowanego i skompilowanego etapu #98, jego zestawu R11ShaftClimb i mapy R11ShaftClimbTest. Nie zastępuje instalatora stabilnej gry.
1. Rozpakuj ZIP, zamknij edytor, pracuj na kopii. W PowerShell w katalogu R11Motion:
   ` .\ApplyRuntime.ps1 -Project 'C:\Test\SurvivalStarter.uproject' -ConfirmTestCopy `
   Skrypt uznaje wyłącznie zgodne źródła #98 lub już identyczne pliki; tworzy kopię Saved/R11MotionBackup.
2. Kompiluj SurvivalStarterEditor przez UBT. W razie błędu nie kontynuuj.
3. Z włączonym Python Editor Script i Editor Scripting Utilities:
   ` .\RunImport.ps1 -Project 'C:\Test\SurvivalStarter.uproject' -Engine 'D:\EPIC\UE_5.9' -ConfirmImport `
   Import /Game/SurvivalArt/R11Motion (nie nadpisuje humanoidów z #83). Sprawdź kit/UE_motion_import.json.
4. Otwórz R11ShaftClimbTest. PIE Solo, wybierz ciało, oddal kamerę scroll, wejdź na drabinę E. Porusz W/S i zatrzymuj na podeście. Sprawdź stopy/dłonie względem szczebli oraz zmianę kierunku i powrót widoczności. Przejdź do windy, sprawdź linę i kołowrót w obu kierunkach. Zapisz krótki film z PIE oraz log.
5. Odtworzenie assetów: blender -b --python build_climb.py -- <folder źródłowych .inl> <folder wyjściowy>; ZIP zawiera źródła geometrii potrzebne do odtworzenia. Render offline jest podglądem, nie dowodem rozgrywki.

## Ograniczenia
Skalowanie/warianty sylwetki i wyposażenia z kreatora niedostosowane do klipu: użyto natywnej wysokości obu ciał, aby zachować skalę szczebli. Brak IK runtime dla dłoni/nóg na niestandardowych drabinach, animacji wchodzenia/zejścia, bramki podestu i animacji bram windy, LAN oraz dźwięku. Nie testowano UHT/UBT, PowerShell, importu UE, rzeczywistego PIE, kamery ani kolizji ruchomej windy. Wizualizacja kołowrotu nie była uruchomiona w UE. Nie promować do stabilnej wersji.

Dodatkowo R11_Winch.blend oraz film przedstawiają offline górny odcinek jazdy 6 m, z wizualną liną i kołowrotem, na rzeczywistej geometrii poprzedniego zestawu. Jest to animacja prezentacyjna, nie test PIE.
