# Biblioteka 20 kompleksów ruin — V2

Projekt koncepcyjny, nie implementacja UE. Jednostki: metry; w UE konwersja ×100 do cm.
Źródła: topologie z PR #91 oraz szczegółowa R11 z PR #93, zachowana bez zmian w tablicach rooms/tunnels/shafts.
Każdy kompleks ma 1–2 km wzdłuż dłuższej osi obwiedni; komnaty i tunele pozostają w skali ludzkiej. Górne poziomy zachowują wysokości; podziemne poziomy (poza R11) pogłębiono ×10. Powierzchniowe ścieżki i tarasy wymagają modelowania terenu. Markery to propozycje, nie rzeczywiste zasoby gry.
Sektory streamingu 128 m; boss i miniboss, strefy wrogów, skrytki, bezpieczne miejsca i powrót bez walki. Wymiary pomieszczeń nie oznaczają przygotowanych modeli.

## Odtworzenie
Python 3, bez bibliotek zewnętrznych dla generatora i testów:
```sh
python generate.py Konfiguracje_20_ruin_V2.json
python -m unittest -v
```
Gotowy katalog jest także w pliku .json.gz (gzip -dc).
Rysunki: Python + reportlab + Pillow + DejaVu Sans (ścieżki fontów w render.py).
```sh
python render.py Konfiguracje_20_ruin_V2.json Katalog_20_ruin_V2.pdf Podglad_20_ruin_V2.png
```
## Weryfikacja
14 testów jednostkowych i E2E danych: geometria 2D, graf dostępności, sekretne ścieżki, bramy nagród, wyjście, podesty, deterministyczność oraz identyczność geometrii R11. Nie przeprowadzono kompilacji, testu kolizji 3D, AI, nawigacji, streamingu ani testu gry UE/Windows. Przed integracją: skonstruować moduły, dopracować ciągi piesze i szyby, dodać kolizje/nawigację oraz przetestować przejście rzeczywiste w UE.
