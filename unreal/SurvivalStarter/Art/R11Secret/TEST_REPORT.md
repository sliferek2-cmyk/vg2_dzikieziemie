# R11 Secret — raport 19.12.2026
- Python: 3/3 testy katalogu, segmentacji, zastąpienia wyłącznie dwóch modułów i odrębnych aktorów.
- C++17: test Door (odrzucenie ponownego żądania, skończona animacja, blokowanie do końca), Cache (częściowe przyjęcie, pełny plecak, ponowienie po opróżnieniu, blokada reentrancy), PASS. Osobno dotychczasowy model wydobycia Iron/Copper: błędne narzędzie, uderzenia, osiadanie, jednorazowe przyjęcie 9 jednostek, zajęta strefa, odnowienie, PASS.
- Blender 4.3.2: 55 FBX (44 zachowanych + 11 nowych) niezależnie zaimportowanych, kontrola UV, slotów, liczby i wypukłości 89 nowych UCX; 3391 próbek przejść po obu odnogach, pętli, T18/T19 i wąskim T16, podparcie stóp, ściany, podstawa skrzyni oraz miejsca spawnu dwóch złóż. PASS.
- E2E geometrii jest próbkowaniem punktowym, nie UE capsule sweep. Aktorzy dynamiczni i import Unreal pozostają do sprawdzenia.
- Python py_compile PASS. Rzeczywiste rendery Blender (komora minerałów i przykładowa skrzynia), nie gra.
- Windows UE 5.9, UHT, UBT, PowerShell, PIE, RTX4060 NIE wykonano. Test wizualny rzeczywistej gry niewykonany. Bez promocji do main.
