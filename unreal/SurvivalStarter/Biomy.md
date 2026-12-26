# Dziesięć biomów Doliny

Wybierz tryb solo i 3-Dolina-1km.bat. Pod klawiszem M znajdziesz numerowane środki stref polowań. Współrzędne w metrach od startu odpowiadają osiom N (+X) i E (+Y). Podgląd sektora podaje trudność w jego środku. W terenie zakres odpowiada najbliższemu biomowi.

| Nr | Biom | Poziomy | N | E | Przeciwnik środkowego patrolu |
|---|---|---|---|---|---|
| 1 | Kwietne Łąki | 1–15 | 51 | 51 | Bagnik |
| 2 | Sosnowa Knieja | 15–20 | −135 | 51 | Krwawy ogar |
| 3 | Złota Brzezina | 20–25 | 225 | 442 | Złotorożec |
| 4 | Miedziany Step | 25–30 | 225 | 51 | Gniew pustkowi |
| 5 | Wierzbowe Moczary | 30–35 | 405 | 380 | Zarodnik |
| 6 | Rubinowy Sad | 35–40 | −135 | 231 | Jeleń wisielców |
| 7 | Szronowy Bór | 40–45 | −315 | −278 | Szronopysk |
| 8 | Błękitne Iglice | 45–50 | 225 | −129 | Lodowy tkacz |
| 9 | Cierniowe Uroczysko | 50–55 | −135 | −340 | Cierniowy kolos |
| 10 | Popielisko | 55–60 | 405 | −309 | Pies pogorzelisk |

W każdej strefie dziewięć patroli rozpoczyna wędrówkę z punktów rozstawionych co 20 m w siatce 3 × 3. Grupy 1–3 stworzeń wędrują w dzień i w nocy. Początkowo w strefie żyje 18 stworzeń. Odrodzenie po 100, 113 lub 126 sekundach przywraca poziom danego osobnika. Poza tymi strefami działają również dotychczasowe watahy. Ich trudność zależy od położenia legowiska. Przeciwnicy mogą przemieszczać się poza granice terytorium.

Poziom jest stały dla danego miejsca w grupie. Bazowe statystyki zależą od gatunku. Maksymalne zdrowie mnożymy przez 0,68 + 0,022 × poziom, obrażenia przez 0,72 + 0,016 × poziom, a obrażenia przez blok przez 0,8 + 0,012 × poziom. Arena zachowuje własny balans. Roślinność dodatkowa jest dekoracyjna. Zbiór i ścinka działają w istniejących punktach.

## Testy

Test hunting_test.cpp sprawdza gęstość, pełny zakres poziomów, działanie patroli w dzień i w nocy, odrodzenie oraz wzrost statystyk. W czystej paczce Win64 uruchom SurvivalStarter.exe z parametrami
`/Game/Maps/SurvivalMap -Dolina1000 -DZCheck -DZBiomeTour -UseFixedTimeStep -FPS=25 -dx11 -RenderOffscreen -windowed -ResX=1280 -ResY=720 -nosound -unattended`.

Kamera rejestruje po 80 klatek każdego środkowego patrolu. Każde ujęcie zaczyna się od nowej symulacji o tej samej porze dnia i renderuje tylko obserwowaną grupę. Ruch i poziomy pochodzą z symulacji gry. Zapis klatek w Saved/Biomes.
