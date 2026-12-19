# R11 climb — raport 2026-12-19
- g++ C++17 -Wall -Wextra -Werror -pedantic: PASS (6 przystanków; poprawność wejścia, blokada przez przeszkodę, częściowy sweep, zmiana kierunku, zatrzymanie i 3 pełne cykle 30 m przy 16/31/100 ms).
- Poprzedni model windy: ponowny PASS.
- Python unittest: PASS 4/4 (katalog, transform, 112 rozmieszczeń, manifest).
- Blender 4.3.2: 18/18 rzeczywistych reimportów FBX, 37 UCX. Testy 4977 próbek kanału windy i 10719 próbek prostokątnego obrysu kapsuły drabiny (promień <=48 cm, półwysokość <=105 cm), podłogi i barierek. To test próbkowy, nie pełna symulacja ruchu UE.
- Dwa rendery offline assetów, nie test rozgrywki.
- UHT/UBT/PIE/PowerShell Windows: NOT RUN. Nie publikować stabilnej aktualizacji.
