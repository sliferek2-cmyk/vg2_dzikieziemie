# Dzikie Ziemie 0.5 — Native 3D / Leśnictwo

## Uruchomienie
Rozpakuj ZIP. Otwórz `Dzikie_Ziemie_Native.html` w Chrome lub Edge albo kliknij `Graj.bat` (Windows). Gra nie potrzebuje połączenia z internetem, npm ani gotowego silnika graficznego. Wybiera własny renderer WebGL 2, gdy przeglądarka go obsługuje, lub własny renderer CPU. Etykieta u góry ekranu pokazuje faktyczny tryb. Parametr `?cpu=1` wymusza CPU.

## Nowość w wersji 0.5: leśnictwo
- Wybierz siekierę (1), uderz drzewo trzy razy (odstęp co najmniej 0,48 s). Pień przewraca się przez 1,6 s w kierunku wyznaczanym na podstawie pozycji drwala i dostępnego terenu.
- Następnie rozrąb powalone drzewo trzema cięciami. Na ziemi pojawiają się modele kłód, kory, patyków i liści. Możesz zbierać odcięte części w trakcie rozrąbywania lub po zakończeniu.
- Wybierz wolne ręce (0 lub Esc), kliknij materiały albo naciśnij F. Jedno w pełni rozrąbane drzewo daje 3 kłody, 3 kory, 6 patyków, 9 liści. Pniak pozostaje do odrostu (100 sekund symulacji demonstracyjnej). Ilości i czasy są do balansu.
- Drwale NPC przechodzą przez te same etapy. Surowce są przewożone do magazynu osady; po podniesieniu z ziemi nie można ich podnieść ponownie.
- Zakładka Leśnictwo pokazuje zasoby oraz aktualne stany drzew. Stan drzewa, kierunek upadku, postęp i materiały są częścią autorytatywnej symulacji LAN.
- Geometria upadku jest animowana wokół osi poziomej; nie jest to pełna symulacja brył sztywnych. Pień nie zadaje obrażeń i nie niszczy budynków. Cztery typy materiałów są oddzielnie widoczne i liczone, ale odbierane wspólnie z danego drzewa. W tej wersji nie mają jeszcze nowych receptur (poza kłodami, używanymi w dotychczasowych recepturach drewna).

## Zmiany graficzne
- Własny potok renderowania 3D: perspektywa, obcinanie przy kamerze, bufor głębokości, materiały proceduralne i interpolowane oświetlenie.
- Rozbudowana geometria drzew, gór i postaci, trawy, różne materiały, cienie z mapy głębokości, animowane powierzchnie wody, mgła oraz oświetlenie zgodne z zegarem gry i pogodą.
- Buforowanie fragmentów świata i odrzucanie niewidocznych fragmentów. CPU i WebGL 2 używają tych samych modeli.

## Sterowanie
WASD / strzałki — ruch; PPM + przeciągnięcie — obrót kamery; rolka — zoom; LPM — akcja lub cel. F — interakcja. R — obrót elementu budowlanego. 1–6 — siekiera, kilof, łopata, motyka, grabie, wiadro. 0 lub Esc — wolne ręce.

Motyką przygotuj grunt, grabiami popraw glebę, posadź nasiona z zakładki Uprawy, napełnij wiadro przy studni i podlewaj. W zakładkach Osada i Budowa zmienisz priorytety NPC i postawisz elementy budowlane. Zachowano reguły gry z wersji 0.3. Zapis offline jest przechowywany w localStorage, jeżeli przeglądarka go zezwala. Wersja 0.5 zachowuje klucz zapisu 0.4 i migruje strukturę stanu drzewa oraz dodatkowe typy zapasów. Zapisy starsze niż 0.4 nie są importowane automatycznie.

## Multiplayer LAN
Opcjonalny Node.js 20+; nie wymaga pakietów npm. Uruchom `Serwer_LAN.bat` albo `node server.js`. Host otwiera http://localhost:8080, pozostali gracze adres IP hosta z tym samym portem. Maksymalnie 10 graczy we wspólnym świecie i jednej osadzie. Serwer demonstracyjny przechowuje stan w pamięci, bez trwałego zapisu. Nie udostępniaj go publicznie w internecie.

## Kod
`engine.js` — reguły gry; `renderer.js` — wspólna geometria, projekcja i wybór celu; `visuals.js` — detale modeli; `native_renderer.js` — nowy potok CPU oraz WebGL 2; `client.js` — UI; `server.js` — serwer LAN. `node build.js` odtwarza samodzielny HTML. Testy: `node --test engine.test.js forestry.test.js server.test.js native.test.js`. Test przeglądarkowy wymaga Pythona, Playwright i Chromium: `python forestry_browser_test.py` (w środowisku testowym Chromium jest w `/usr/bin/chromium`). Wyniki: `test-results.txt`, `browser-results.txt`, `forestry-browser-results.txt`. Zrzuty `forestry-falling.png`, `forestry-fallen.png` i `forestry-materials.png` przedstawiają rzeczywisty renderer CPU.

## Ograniczenia i weryfikacja
32/32 testy logiki, serwera i części renderera zaliczone. Deterministyczny test UI leśnictwa zakończył się pomyślnie (rzeczywiste kliknięcia, wybór celu, renderowanie etapów upadku, rozrąbywania i zbierania). Pełny test regresji UI przekroczył limit czasu po pozytywnym sprawdzeniu renderowania i uprawy; jego dalszych kroków nie uznano za zaliczone. W środowisku testowym WebGL 2 nie zwrócił kontekstu: nie zweryfikowano działania jego shaderów ani wydajności GPU. Zweryfikowano renderowanie CPU w Chromium. Przeglądarka testowa blokowała bezpośrednią nawigację `file://`; użyto zawartości identycznego HTML z emulowanym magazynem zapisu i bez połączenia z internetem. CPU jest wolniejszy; przykładowy pomiar po optymalizacji to 121–177 ms na klatkę w środowisku testowym, bez gwarancji wydajności na konkretnym komputerze. Dokładny zakres testu UI znajduje się w `browser-results.txt`.

Grafika proceduralna, nie fotorealistyczna. Animacje postaci uproszczone, brak pełnego systemu walki, chwytania NPC, trwałości narzędzi, oddzielnych osad graczy i trwałego zapisu świata LAN. Nie testowano z dziesięcioma rzeczywistymi graczami. Nie użyto Babylon.js, Three.js ani zewnętrznych zasobów graficznych.


## Historia projektu
Kod i historyczne wersje gry: https://github.com/sliferek2-cmyk/vg1_main. Plik `Dzikie_Ziemie.html` w repozytorium zachowuje historię wersji 0.1–0.5; `Dzikie_Ziemie_Native.html` jest aktualnym plikiem generowanym przez `build.js`. Wersje historyczne odzyskano z istniejących plików, nie są to pierwotne commity z dat ich powstawania.
