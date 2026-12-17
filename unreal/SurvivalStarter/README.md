# SurvivalStarter — Unreal Engine 5.9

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
