# Walidacja 19.12.2026
- Python: 4/4 testy katalogu, odbicia osi, segmentacji i zachowania istniejącej geometrii.
- Blender 4.3.2: 40 FBX niezależnie zaimportowanych (16 galerii + 18 szybu + 6 nowych); nazwy, UV, materiały, liczba i wypukłość UCX.
- Pełny E2E geometrii: 2101 próbek tras co maks. 0,5 m (każda 15 punktów prześwitu i kontrola podłogi); oba ramiona, połączenie z wejściem szybu A i dojście T09. Dodatkowo ściany, skrzynia, pokrywa tunelu i zamknięcie T09. PASS.
- Render offline warsztatu z rzeczywistych modeli Blender, i rzut z manifestu.
- Python py_compile: PASS.
- NIE wykonano UE 5.9 / UHT / UBT / Windows PowerShell / PIE / testów RTX4060. Nie twierdzimy, że imported physics/lighting/performance w UE są zweryfikowane.
- Nie zmieniono istniejącego kodu runtime ani stabilnych map, instalatora. Stały korytarz powtarza geometrię i ma prostą formę; docelowe nieregularności, funkcje skrytek oraz niższe piętra dalszym etapem.
