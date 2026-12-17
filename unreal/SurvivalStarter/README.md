# SurvivalStarter — Unreal Engine 5.9

Niezalezny prototyp gry survival w C++ (bez modyfikacji istniejacej gry HTML). Przeznaczony do importu do lokalnego Unreal Engine **5.9**.

## Zakres MVP

- Postac trzecioosobowa: WASD, mysz, Shift (bieg), spacja (skok).
- Glod i pragnienie stopniowo spadaja, wyczerpanie ogranicza sprint.
- Przy zerowym glodzie lub pragnieniu zdrowie zaczyna spadac.
- E uruchamia line trace z kamery, zbiera aktora `SurvivalResourceActor`.
- Prosty HUD w C++ (Canvas): health, food, water i stamina. Nie wymaga tworzenia widgetow ani assetow UI.
- Aktor zasobu moze przywracac jedzenie lub wode (wartosci ustawiane w Details).
- Testy Unreal Automation: decay, consume, damage, sprint i petla survival.

## Uruchomienie na Windows (UE 5.9)

1. Pobierz ten folder jako czesc repozytorium, lub skopiuj katalog `unreal/SurvivalStarter` do osobnego folderu na komputerze.
2. Otworz `SurvivalStarter.uproject` w UE 5.9, wybierz *Generate Visual Studio project files* / przebuduj modul C++ przy pierwszym uruchomieniu. Wymaga Visual Studio z workloadem **Game development with C++** oraz Windows SDK.
3. Przygotuj poziom: nowy **Basic** level z podloga i `PlayerStart` (zapisz go np. jako `Content/Maps/SurvivalMap`). W **Project Settings → Maps & Modes** ustaw ten poziom jako Game Default Map. W zaleznosci od instalacji silnika `/Engine/Maps/Templates/Template_Default` moze byc niedostepna; w takim wypadku ustaw wlasna mape.
4. Dodaj na poziom aktory **SurvivalResourceActor** (Place Actors, klasowy Blueprint lub drag from C++ Classes). W Details ustaw `FoodRestore=25`, `WaterRestore=0` dla jagod; dla wody ustaw odwrotnie. Klasa domyslnie pokazuje kule.
5. Kliknij **Play**. Nacisnij E, celujac srodkiem kamery w kule zasobu. Slupki HUD powinny wzrosnac.
6. Uruchom testy z **Tools → Test Automation**, filtr `SurvivalStarter`, lub z poziomu edytora przez Automation RunTests SurvivalStarter.

## Kryteria odbioru / manualny test E2E

- Po Play cztery paski pojawiaja sie w lewym gornym rogu.
- WASD porusza postac, mysz obraca kamere; Shift przy ruchu zwieksza predkosc i wyczerpuje stamina, zwolnienie regeneruje.
- Pasek food/water maleje zgodnie z czasem rzeczywistym; po wyczerpaniu zdrowie maleje.
- E na zasobie usuwa kule i przywraca food/water tylko raz.
- Powrot z testu do edytora nie zapisuje jeszcze stanu postaci; zapisy, crafting, ekwipunek, animacje i multiplayer sa poza MVP.

## Status weryfikacji

Kod jest kandydatem do kompilacji, a nie potwierdzonym buildem. Brak podlaczenia do UE 5.9 zainstalowanego na prywatnym komputerze; nie uruchamiano kompilatora UE, PIE ani testow Automation. Przed integracja wymagana jest rzeczywista kompilacja, testy i weryfikacja manualna na docelowym Windows.

## Bezpieczenstwo integracji

Prototyp nie ingeruje w `engine.js`, `client.js`, `server.js`, wygenerowane HTML, `desktop/mods.json`, aktualizator, zapisy gry ani wydanie stabilne. Nie scalać PR bez przegladu i testow. GitHub Project #2 nie jest repozytorium; status tego prototypu dokumentujemy w issue i PR, dopoki nie zostanie udostepniony dostep do API GitHub Projects.
