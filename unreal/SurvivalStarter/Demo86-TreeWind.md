# Demo 8.6 • Wiatr w sosnach

Robocze rozszerzenie UE 5.9 dla skrótu `3-Dolina-1km.bat`. Skrypt
`Build-Demo8.ps1 -EngineRoot <UE> -Tests` generuje przed cookiem pięć materiałów
w `Content/SurvivalArt/TreeWind`. Wymaga włączonego PythonScriptPlugin (jak
w projekcie). W edytorze można uruchomić `Art/TreeWind.py` przed otwarciem mapy.
Bez wygenerowanych materiałów pozostaje oryginalny wygląd. Do porównania
uruchom tę samą mapę z `-Dolina1000 -NoTreeIK`.

## Podgląd offline • 21 grudnia 2026

![Po lewej nieruchoma sosna, po prawej ugięcie IK przy silnym wietrze](docs/tree-wind-demo86.webp)

Fragment demonstracji dla [e0d93b7be91c845e76be4c7d6b3c28ddff33fa60](https://github.com/sliferek2-cmyk/vg2_dzikieziemie/commit/e0d93b7be91c845e76be4c7d6b3c28ddff33fa60). Linux, rasteryzacja CPU z geometrii `PineGeometry.py` i obliczeń `TreeWind.ush`. Oba ujęcia pokazują identyczny model z tej samej odległości. Test wizualny w UE niewykonany. Podgląd nie potwierdza działania materiałów po spakowaniu gry.

## Działanie

Kora i igły, również w masce jazdy, korzystają z identycznego przesunięcia
wierzchołków WPO. Dodatkowy materiał trawy używa MeadowWind.ush. Dolne 18% sosny SM_GladePine82 jest sztywne. Dla reszty
dwa odcinki jednakowej długości łączą zakotwiczenie z celem wierzchołka.
Przecięcie dwóch okręgów daje punkt pośredni. Odchylenie poziome celu
nie przekracza 10,5% długości ruchomej części. Od 72% zasięgu następuje
płynne przejście do prostego kołysania. Ugięcie wygasa przy obrocie drzewa
do ścinki (ok. 12°). Fizyka, kolizje, zapisy i pozyskiwanie pozostają bez zmian.

| Jakość roślinności UE | Zasięg obliczeń IK |
|---|---|
| 0 | tylko proste kołysanie |
| 1 | 50 m |
| 2 | 100 m |
| 3–4 | 150 m |

Odległe drzewa pozostają widoczne tylko do istniejącej granicy renderowania.
Dla HISM w dolinie to 125 m. Wiatr jest liczony dla każdej instancji względem
jej własnej podstawy. Ustawienia na komponent aktualizują się na pierwszym
ticku, przy zmianach pogody i jakości. To efekt wizualny, bez symulacji
oddzielnych gałęzi i bez dodawania szkieletu do każdej sosny.

## Próba Windows (do wykonania)

1. Otwórz Developer PowerShell x64, wykonaj kompilację jak w Demo8.md.
   Sprawdź log generowania i cooka, zwłaszcza błędy materiałów i shaderów.
2. Uruchom spakowane `SurvivalStarter.exe /Game/Maps/SurvivalMap -Dolina1000 -dx11 -DZCheck -log`.
   Sprawdź wpisy TreeIK, zmianę pogody, obie grupy dekoracji i drzewa do ścinki.
   Ustaw DZ_TREE_LOG na ścieżkę logu i uruchom `python tests/portable/test_tree_wind.py`.
3. Porównaj bez i z -NoTreeIK, pieszo i na koniu. Sprawdź podstawę, pień,
   ciągłość igieł, cienie i zanikanie maski. Zetnij sosnę i sprawdź odrost.
   Zmierz stat unit i stat gpu w tym samym ujęciu dla sg.FoliageQuality 0–3.
4. Dołącz rzeczywisty zapis 10–30 s z datą, SHA i wynikiem. Brak potwierdzenia
   UE do czasu kompilacji, cooka i próby w grze.

## Trawa w Dolinie

Odległości od kamery w metrach. Druga fala stopniowo zanika na końcowych
12% zakresu szczegółowego. Podstawowa fala zanika przed końcem ruchu.

| Jakość roślinności | Koniec detalu | Koniec ruchu | Koniec widoczności |
|---|---:|---:|---:|
| 0 | 25 | 37,5 | 42,5 |
| 1 | 50 | 75 | 80 |
| 2 | 100 | 150 | 155 |
| 3–4 | 150 | 150 | 155 |

Do 30 m materiał WPO obniża końce źdźbeł podczas ugięcia. Wychylenie
ograniczono do ok. 55°. To przybliżenie bez szkieletu. Kontakt działa
do 10 m od kamery w promieniu 86 cm od gracza i najbliższego widocznego
w sensie flagi IsHidden innego APawn w promieniu 10 m od gracza.
Cztery pary pozycji w slotach 5–28 są aktualizowane co ok. 0,1 s.
Ślad zanika w czterech krokach. Zmiana jakości aktualizuje odległości
w trakcie gry. Gęstość zmienia się przy ponownym otwarciu mapy.

Test w grze po przebudowaniu materiałów: przejdź przez łąkę, zatrzymaj
się i obserwuj prostowanie kęp za postacią. Powtórz z drugim APawn.
Na jakości 2 porównaj ruch przy 95, 105 i 155 m oraz czas GPU z wersją
-NoTreeIK. Sprawdź również zmianę jakości bez ponownego startu.
