# Dzikie Ziemie • Demo 8.2 • sosny i opady

Test rzeczywisty z 20.12.2026 w spakowanej grze UE 5.9, Win64 Development, DX11, 1600 × 900. Kod i zasoby `8fe9acc1511a0ca7ab700479447467c53ba709ab` na bazie #105 `38b2b5052bd578c956f7c04910aa4f1f10492743`. Powtarzalny przejazd ze stałym krokiem 30 Hz. [Kompilacja i odtworzenie](Demo8.md).

| Ujęcie | Demo 8.1 | Demo 8.2 |
|---|---|---|
| Galop | [Stożkowe korony](docs/demo81/galop.png) | [Nieregularne gałęzie i widoczny jeździec](docs/demo82/galop.png) |
| Śnieg | [Sześciany](docs/demo81/snieg.png) | [Płatki z miękką krawędzią](docs/demo82/snieg.png) |
| Deszcz | Brak kadru z tej samej klatki | [Smugi deszczu na tle igliwia](docs/demo82/deszcz.png) |

Wersja solo. Gra załadowała SM_GladePine82 z dwiema powierzchniami. Każdy z trzech trybów SoftRain, SoftSnow i SoftWind korzysta z 720 instancji. Przy jeździe podmieniono i przywrócono 12 przypisań materiałów. Opady są efektem wizualnym. Nie zmieniano pokrywy śnieżnej, kolizji drzew ani mechaniki ścinki.

- Build-Demo8.ps1 zbudował edytor i grę, spakował obie mapy. Cztery scenariusze UE z kodem wyjścia 0. Ponowny przejazd z rozpakowanego ZIP zakończony kodem 0. Zapis i odczyt 62 elementów domu, ścinka i zbiór po trzy jednostki drewna, kory i gałęzi.
- MSVC 23/23, Python test_startup, test_valley_materials, test_forest_view z DZ_RIDE_LOG i test_pine OK. W osobnej kopii node build.js utworzył dwa identyczne HTML, node --test *.test.js dał 200/200. Oba testy Chromium przeszły z dostosowaniem ścieżki przeglądarki do Windows. CPU, bez potwierdzenia WebGL 2.
- Nie sprawdzono multiplayera ani wpływu nowej geometrii na wydajność słabszych kart.

SHA-256 paczki Win64 `064fa7e7f66f93ccca79cc9a3cee17fe125ffe0e9b43d065e951e9224021b497`.
