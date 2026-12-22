# Dzikie Ziemie • Demo 8.3 • spotkanie w dolinie

Test rzeczywisty z 20.12.2026 w spakowanej grze UE 5.9, Win64 Development, DX11, 1600 × 900. Kod i zasoby `876d5f5dedc2462c9bf1fafde741d2b61b188943` na bazie #106 `3f1000f955d87b3f22313e2d049be3e33cf8549f`. [Kompilacja i powtórzenie testu](Demo8.md). Tryb solo, bez dźwięku, stały krok 30 Hz.

| Próba | Oczekiwany i zaobserwowany wynik |
|---|---|
| [Widok z siodła](docs/demo83/dolina.png) | Po prawej od gracza widać ubranego mentora z opuszczonymi ramionami i jednym podpisem. Trawa nie wyrasta z tuniki. |
| [Podejście z boku](docs/demo83/mentor.png) | Mentor zwrócony do gracza. Przy 1,7 m widać podpowiedź E i pierwszy cel. |
| [Po naciśnięciu E](docs/demo83/mentor-after.png) | Cel zmienił się na Gifts of the forest. Panel pokazuje 0/6 drewna i 0/6 kory. W lewym dolnym rogu widać poradę mentora. |

Build-Demo8.ps1 zbudował edytor, grę i obie mapy. Pięć scenariuszy -DZCheck zakończyło się kodem 0. Ponowiono rozmowę i jazdę z rozpakowanego ZIP. W obu próbach check_mentor_log.py potwierdził sekcję R1 i zmianę MeetMentor → Gather po zdarzeniu klawisza E. Test ustawia gracza w zasięgu rozmowy. Nie testuje samodzielnego dojścia od startu.

- Jazda, przełączanie pogody i wyjście z siodła. Przywrócono 12 przypisań materiałów po jeździe.
- Dom 50 m² po F5 i F6 zachował 62 elementy, 7 okien, drzwi i 3 światła. Test zarejestrował otwarcie drzwi.
- Ścinka, cięcie i zbiór dały po trzy jednostki drewna, kory i gałęzi.
- MSVC 24/24. Python test_startup, test_pine, test_valley_materials i test_forest_view z DZ_RIDE_LOG OK.
- W oddzielnej kopii niezmienionego projektu HTML wykonano node build.js i node --test *.test.js. Dwa identyczne HTML, 200/200 testów. forestry_browser_test.py i browser_test.py przeszły w Chromium po dostosowaniu ścieżki do Windows w kopii. CPU, bez potwierdzenia WebGL 2.

Ograniczenia obejmują brak animacji chodzenia i mowy mentora. Nie sprawdzono trybu sieciowego ani wydajności na słabszych kartach. Tunele spakowano, bez ponownego przejścia w tej serii prób.

SHA-256 paczki Win64 `bf71c965c5e57364aac3170973f2d750c842e838f5f4ad3d7a728031df303a36`.
