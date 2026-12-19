# 2026-12-19 — R11 Motion
- g++ C++17: PASS; faza, odwracanie kierunku, wartości nieprawidłowe, 6002 próbek końców liny i kąta kołowrotu.
- Python unittest 4/4 PASS (faza, interpolacja, kontakt szczebla, zgodność cyklu).
- Blender 4.3.2: generacja 2 szkieletów 55 kości, 25 275 / 30 189 wierzchołków, 4 rzeczywiste pliki FBX. Ponowny import PASS 4/4 (topologia, skin groups, 30 interwałów, zmieniająca się poza, zgodne końce cyklu). Maks. numeryczne odchylenie analitycznych punktów kotwiczenia w fazie oparcia <0,002 mm; nie jest to pomiar kolizji skórki ze szczeblem, ani test w UE.
- Render Workbench modelu: 16 rzeczywistych klatek, film H.264 6 s (trzykrotnie góra/dół, odwrócone rzeczywiste klatki). Nie jest to gameplay.
- UE5.9 UHT, UBT, import i PIE oraz PowerShell na Windows: NOT RUN.
- Dodatkowy rzeczywisty render offline ruchu mechanizmu: 16 klatek górnego odcinka 6 m, 6 s film powtórzony. Pozycje w Blenderze odpowiadają wzorom geometrycznym modelu, ale nie są uruchomieniem C++ w UE.
