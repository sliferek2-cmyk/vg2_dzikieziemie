# Dzikie Ziemie • Demo 8.5 • kamera piesza

Test rzeczywisty z 20.12.2026 w spakowanej grze UE 5.9, Win64 Development, DX11, 1600 × 900. Kod `95f1a3c971b6bdae7b52c2f1c7338d3aef1ea908` na bazie #108 `dc7beb6d9921d799a7dc88e2a16440176cd1e9cc`. [Kompilacja i procedura](Demo8.md). Tryb solo, bez dźwięku, stały krok 30 Hz.

W widoku pieszym ramię długości 340 cm obracało kamerę wokół środka kapsuły. Po podniesieniu wzroku o 20° kamera opierała się o ziemię z odstępem 12 cm. Przy patrzeniu w dół kamera mogła unieść się ponad koronę drzewa. Dolna krawędź kapsuły pozostawała 2,15 cm nad podłożem. W Demo 8.5 ramię w widoku pieszym ma długość zero, a jego początek trafia w punkt oczu bohatera. Kółko zmienia tylko pole widzenia.

| Ujęcie lub pomiar | 8.4 z diagnostyką | 8.5 |
|---|---|---|
| Poziomo, 0° | [90,15 cm](docs/demo85/przed.png) | [154,15 cm](docs/demo85/oczy.png) |
| W górę, 20° | 12,00 cm | 154,15 cm |
| W dół, −75°, oddalenie | 716,35 cm | 154,15 cm |
| Po obrocie, 18° w górę, oddalenie | [12,00 cm](docs/demo85/obrot-przed.png) | [154,15 cm](docs/demo85/obrot-po.png) |
| W kucki | Brak porównania w pierwszej osobie | 74,15 cm |

Próbę bazową wykonano na kodzie #108 z dodanym scenariuszem pomiarowym i danymi gry 8.4. Kolumny pokazują wysokość nad podłożem w punkcie, w którym stoi gracz. W nowej wersji sprawdzono 44 pozycje w dolinie i 44 w wariancie z domem. W próbkach pieszych i w kucki zmierzone odchylenie od punktu oczu wyniosło 0,000 cm. F8 oraz F10 zachowują kamerę zewnętrzną. W tych widokach kamera nadal może zbliżyć się do gruntu.

- Build-Demo8.ps1 zbudował edytor, grę i obie mapy. Osiem scenariuszy UE zakończonych kodem 0. Z ZIP powtórzono oba testy kamery, rozmowę, obchód i jazdę.
- Rozmowa pod E, wznowienie obchodu, otwarcie drzwi, zapis i odczyt 62 elementów domu, ścinka i zbiór po trzy jednostki drewna, kory i gałęzi OK.
- MSVC 25/25, Python test_startup, test_pine, test_valley_materials, test_forest_view z DZ_RIDE_LOG oraz testy logów kamery i mentora OK. W oddzielnej kopii niezmienionego HTML wykonano node build.js i node --test *.test.js. Dwa identyczne HTML, 200/200 testów. forestry_browser_test.py i browser_test.py przeszły w Chromium po dostosowaniu ścieżki do Windows w kopii. CPU, bez potwierdzenia WebGL 2.
- Próba kontroluje kąty kamery z poziomu gry. Nie testowano fizycznej myszy, multiplayera ani przejścia jaskini.

SHA-256 paczki Win64 `289175aa22dbe929e5fdc24bcfb59c82c0d88e0056be5b9d7c8009608b20023e`.
