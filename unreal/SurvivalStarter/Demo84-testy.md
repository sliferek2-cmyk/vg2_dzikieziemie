# Dzikie Ziemie • Demo 8.4 • obchód mentora R1

Test rzeczywisty z 20.12.2026 w spakowanej grze UE 5.9, Win64 Development, DX11. Kod i zasoby `b6c310a253bd1e9814b1493e475cc7f1a956d938` na bazie #107 `9b04dc13b1d85d1a541509cf151ed595e3a2ad42`. [Kompilacja i powtórzenie scenariuszy](Demo8.md). Tryb solo, bez dźwięku, stały krok 30 Hz.

| Próba | Oczekiwany i zaobserwowany wynik |
|---|---|
| [Powitanie](docs/demo84/powitanie.png) | Mentor przy ścieżce macha do bohatera. |
| [Marsz](docs/demo84/krok.png) | Po obrocie widać krok i przeciwległy wymach ramienia. Położenie znacznika zadania podąża za NPC. |
| [Postój przy sośnie](docs/demo84/sosna.png) | Mentor pochylił się przy drzewie. Nie zabrał surowców gracza. |
| [Rozmowa po zatrzymaniu](docs/demo84/rozmowa.png) | Podczas marszu gracz znalazł się w zasięgu 1,59 m. E przełączyło MeetMentor na Gather. |
| [Deszcz](docs/demo84/deszcz.png) | Po zmianie pogody mentor wraca krótszą trasą. |

Kadry powitania, kroku i sosny pochodzą z -GuideFilm w 1280 × 720, pozostałe z -GuideQA w 1600 × 900. W pierwszej próbie kamera gracza śledzi mentora od miejsca startu przy słonecznej pogodzie. W drugiej test ustawia gracza blisko NPC w klatce 112, używa zwykłego wejścia E w klatce 146, odsuwa gracza w 202 i włącza deszcz przez O w 590. Nie narzuca pozycji mentora.

Przy rozmowie obchód zatrzymał się po 162 cm. W klatkach 135 i 180 mentor pozostał na tych samych współrzędnych. W klatce 300 znów szedł. Po zmianie pogody pominął ostatni punkt, a w klatce 1005 był ponownie w punkcie startowym. Łącznie 12,953 m. Dla porównania w słońcu przeszedł do czwartego punktu. Test check_guide_log.py powtórzono po rozpakowaniu ZIP.

- Build-Demo8.ps1 zbudował edytor, grę i obie mapy. Obchód, rozmowa przy starcie, jazda, dom, odczyt domu i ścinka ukończone z kodem 0. Z ZIP powtórzono rozmowę, jazdę i obchód.
- Zapis i odczyt domu 50 m² zachował 62 elementy. Po ścince zebrano po trzy jednostki drewna, kory i gałęzi.
- MSVC 25/25, w tym 5300 próbek ułożenia nogi oraz testy przerwania i skrócenia trasy. Python test_startup, test_pine, test_valley_materials, test_forest_view z DZ_RIDE_LOG i oba testy logów mentora OK.
- W oddzielnej kopii niezmienionego HTML wykonano node build.js i node --test *.test.js. Dwa identyczne HTML, 200/200 testów. forestry_browser_test.py i browser_test.py przeszły w Chromium po dostosowaniu ścieżki do Windows w kopii. CPU, bez potwierdzenia WebGL 2.

Ograniczenia obejmują ruch wyłącznie w lokalnej dolinie, zaplanowaną trasę bez wyszukiwania drogi wokół dowolnej zabudowy oraz brak zapisu pozycji mentora między sesjami. Zmierzono reakcję na deszcz. Śnieg i noc korzystają z tej samej reguły, bez oddzielnego przejścia w grze. Nie testowano multiplayera ani przejścia tuneli.

SHA-256 paczki Win64 `12b77df03fcaaea7239ee0200c734b9cca2e46f40d230822899527f83f2cca05`.
