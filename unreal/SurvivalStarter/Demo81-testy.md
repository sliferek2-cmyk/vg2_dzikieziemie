# Dzikie Ziemie • Demo 8.1 • widoczność w lesie

Test rzeczywisty z 20.12.2026 w spakowanej grze UE 5.9, Win64 Development, DX11, 1600 × 900. Kod i zasoby `b4e7ef723ab48f70da3f48bdfd34da12f4bdcaa1` na bazie #104 `8277e1f629c9e0d08b449aa3c1ac65256c5a276d`. Rzeczywiste ujęcia z tej samej trasy przy stałym kroku 30 Hz. [Instrukcja kompilacji i odtworzenia](Demo8.md).

| Ujęcie | Obserwacja |
|---|---|
| [Demo 8 • galop przed zmianą](docs/demo8/jazda.png) | Sosna zakrywa konia i postać. |
| [Demo 8.1 • galop](docs/demo81/galop.png) | W tej samej klatce 103, przy prędkości 820 cm/s, widać całego konia i jeźdźca. Nie pozostał oderwany wierzchołek. |
| [Demo 8.1 • śnieg](docs/demo81/snieg.png) | W klatce 201 postać pozostaje widoczna między drzewami. |
| [Demo 8.1 • po zejściu](docs/demo81/pieszo.png) | Po F8 gra przywraca pierwotne materiały. Postać ponownie może budować. |

## Wyniki

- Zbudowano edytor, grę i obie mapy przez Build-Demo8.ps1. Pakowanie zakończone powodzeniem. Sprawdzone archiwum Win64, SHA-256 `b6072d11f81fa9714fb901e21c0b93b552192a6b8d7ebf4688f80ba340c5eda4`.
- Cztery uruchomienia gry zakończone kodem 0. Przejazd z -DZCheck powtórzono również po rozpakowaniu ZIP. Trzy warianty materiałów, 12 zmienionych przypisań i 12 przywróconych w obu przejazdach.
- Przeszły cztery testy test_forest_view.py z DZ_RIDE_LOG, cztery testy test_valley_materials.py, test startu i 22 programy C++ w MSVC. W scenariuszach -HouseQA i -HouseLoad zapisano i odtworzono 62 elementy domu. W -TreeQA po ścince zebrano po 3 jednostki drewna, kory i gałęzi.
- Niezmieniony HTML w osobnej kopii. Po node build.js oba pliki HTML miały ten sam SHA-256. Node 200/200. Testy forestry_browser_test i browser_test przeszły z lokalnym Chromium przez Playwright na Windows. Renderer CPU, bez potwierdzenia WebGL 2.

## Ograniczenia

Wariant solo. Wygaszanie obejmuje całe pobliskie sosny stojące na linii widoku podczas jazdy. Nie wpływa na ich kolizje i dostępność surowców. Nie obejmuje budynków ani skał. Nie testowano trybu sieciowego ani wszystkich możliwych pozycji kamery. Projekt pozostaje oddzielnym demem UE.
