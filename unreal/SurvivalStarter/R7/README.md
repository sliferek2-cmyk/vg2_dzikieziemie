# Dzikie Ziemie • Krajobrazy R7 i Bestiariusz 100

Gałąź testowa do gry solo na Windows. Punktem wyjścia jest `83c69edc0052fcf924190c5a4248162a17b62551`. Wersja obejmuje wcześniejsze, zależne od siebie zmiany Bestiariusza i R7. Po pomiarach dołączono zmiany łucznictwa z gałęzi głównej do `35208425cb4fa1de21808b275d57e1062c5a5152`. Nie instalować na istniejącym wydaniu.

## Jak uruchomić

W katalogu `unreal/SurvivalStarter` uruchom w PowerShell `./Build-R7.ps1 -EngineRoot "ścieżka do UE_5.9"`. Opcjonalne `-Tests` włącza testy przenośne w powłoce deweloperskiej Visual Studio. Skrypt korzysta z istniejącego Build-Demo8 i dodaje pliki modeli po sprawdzeniu SHA-256. W nowym katalogu `Saved/Krajobrazy-R7/Windows` wybierz jeden z dwóch plików.

- `Graj-100-R7.bat` uruchamia 1920 × 1080 przy skali 85%, z chmurami i dwiema kaskadami cieni.
- `Graj-100-R7-Lite.bat` uruchamia 1600 × 900 przy skali 80%, bez chmur wolumetrycznych.

Oba korzystają z DX11, TAA, limitu 90 FPS i wspólnego katalogu Profil100 obok Windows. W kreatorze wciśnij Enter. Przełącznik `-DZVista` włącza zmiany krajobrazu w trybie solo. 100 modeli w formacie DZB zasila patrole w dziesięciu biomach. Dotychczasowy kod testów sieciowych jest w źródłach ze względu na zależności klasy gracza. Ten etap dotyczy rozgrywki lokalnej.

## Porównanie w grze

Kod z pomiaru i zdjęć ma SHA `cf4fca6be93127ebba3481cb99d00adb2fe99b71`. Test rzeczywisty z 26.12.2026 w spakowanej grze UE 5.9 Win64 Development. Złota Brzezina, ten sam punkt widzenia i obraz 1920 × 1080. Pierwsze zdjęcie pokazuje ustawienia R6, drugie pokazuje R7. R7 dodaje warstwy gór, mgłę, cienie kierunkowe i roślinność dostosowaną do biomów. Zmniejszono gęstość drobnych traw, a nieruchome drzewa i skały aktualizują się podczas opadania i regeneracji.

| Wcześniejsza grafika • 70% | R7 • 85% |
| --- | --- |
| ![Złota Brzezina przed zmianami](przed03_0.webp) | ![Złota Brzezina w R7](po03_0.webp) |

## Płynność na jednym komputerze

Windows 11, Ryzen 5 3600, GeForce RTX 4060, 32 GB RAM. [Szczegóły dla każdego biomu](Plynnosc.csv).

| Ustawienia | Marsz, średnie FPS | Walka 1 na 3, średnie FPS | P99 w walce | Klatki w walce do 16,67 ms |
| --- | ---: | ---: | ---: | ---: |
| R6 przy 1080p i skali 70% | 86,65 | 85,59 | 20,78 ms | 96,03% |
| R7 | 89,52 | 89,22 | 13,18 ms | 99,54% |
| R7 Lite | 88,37 | 86,90 | 22,40 ms | 98,57% |

Każdy profil przeszedł marsz i walkę z trzema przeciwnikami w 10 biomach. Pierwszy odstęp w pierwszym starciu R7 trwał 115,11 ms. W tle działały też inne zadania Unreal. Wyniki nie gwarantują stałych 60 FPS na innych konfiguracjach. Pomiar obejmuje czas między aktualizacjami postaci w renderowanej grze bez okna i dźwięku, bez pomiaru prezentacji klatek na monitorze. Marsz trwa około 4 s na biom po 0,65 s stabilizacji. Pomiar walki uwzględnia wejście w starcie. Zrzuty wykonano w oddzielnym przebiegu.

## Powtarzanie prób

Do parametrów wybranego profilu dodaj `-DZCheck -RenderOffscreen -unattended -nosound`, osobny katalog `-UserDir` i jeden z zestawów poniżej. Każdy test zamyka grę po zakończeniu.

- `-DZWalkTest` przeprowadza postać przez dziesięć odcinków. W logu pojawiają się wiersze DZWalk.
- `-DZBiomeTour -DZBestiary100 -DZFight100 -DZGroup10 -BestList=0+10+20+30+40+50+60+70+80+90 -DZFrameTest` wykonuje po jednym starciu na biom. Wyniki zapisują się jako DZFrames i PackQA.
- `-DZBiomeTour -DZScenic` zapisuje dwa zdjęcia na biom w Saved/Views.
- `-DZBiomeTour -DZNodeCheck` sprawdza ścinanie, rozbijanie skały, odbiór materiałów, wznawianie aktualizacji i odrastanie. W tym teście skrócono czas oczekiwania na regenerację.

Lokalne próby gry wykonano na kodzie tej wersji, z przebudowanym plikiem EXE obok poprzedniego oraz z wcześniej przygotowanymi zasobami UE. Skrypt dołączania modeli sprawdzono oddzielnie. Pełne pakowanie od zera nowym skryptem oraz multiplayer pozostają poza tym pomiarem.
