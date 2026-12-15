# Dzikie Ziemie 0.6 — Native 3D / Fizyka drzew

## Uruchomienie
Rozpakuj ZIP. Otwórz `Dzikie_Ziemie_Native.html` w Chrome lub Edge albo kliknij `Graj.bat` (Windows). Gra nie potrzebuje połączenia z internetem, npm ani gotowego silnika graficznego. Wybiera własny renderer WebGL 2, gdy przeglądarka go obsługuje, lub własny renderer CPU. Etykieta u góry ekranu pokazuje faktyczny tryb. Parametr `?cpu=1` wymusza CPU.

## Nowość w wersji 0.6: fizyczny upadek drzew
- `tree_physics.js`: własna deterministyczna symulacja bryły sztywnej w pionowej płaszczyźnie upadku, krok 1/120 s, grawitacja 9,81 jednostki/s², znormalizowana masa i moment bezwładności pręta. Ostatnie cięcie inicjuje obrót wokół zawiasu; po przełamaniu zawiasu środek masy porusza się swobodnie. Sześć sfer podporowych przybliża pień i koronę. Solver rozwiązuje kontakt z powierzchnią terenu, impuls normalny, restytucję, tarcie Coulomba i korektę penetracji. Spoczynek następuje dopiero po 0,24 s kontaktu przy niskiej prędkości.
- Serwer oraz tryb offline wykonują tę samą symulację. Klient LAN odczytuje autorytatywne położenie, orientację i prędkości; oba renderery i wybór celu korzystają z tej samej pozy drzewa. Zapisy zawierają stan dynamiczny i są migrowane z wersji 0.5 (schemat 2 -> 3).
- Fizyka jest celowo ograniczona do jednej płaszczyzny oraz kontaktu z terenem; nie ma kolizji z innymi drzewami, skałami, postaciami czy budynkami, obrażeń ani pełnej fizyki 3D. Korona jest przybliżona sferami i liście mogą częściowo przenikać podłoże. Oddzielone kłody i materiały nie są osobnymi ruchomymi bryłami. LAN odświeża migawki co 330 ms, bez interpolacji; ruch może być mniej płynny.
- Testy fizyki: 532 kombinacje drzewa i kierunku (133 drzewa × 4 kierunki), stabilny spoczynek i penetracja proxy poniżej 0,005 jednostki. Testy płaskiego terenu, zboczy, stałego kroku, zapisu i dwóch klientów LAN. Test UI: rzeczywiste kliknięcia, fazy zawiasu, swobodnego spadania i spoczynku, zbiory materiałów. Zrzuty `physics-tipping.png`, `physics-falling.png`, `physics-resting.png`, `physics-materials.png` z CPU.

## Leśnictwo (wprowadzone w 0.5)
- Wybierz siekierę (1), uderz drzewo trzy razy (odstęp co najmniej 0,48 s). Pień przewraca się przez 1,6 s w kierunku wyznaczanym na podstawie pozycji drwala i dostępnego terenu.
- Następnie rozrąb powalone drzewo trzema cięciami. Na ziemi pojawiają się modele kłód, kory, patyków i liści. Możesz zbierać odcięte części w trakcie rozrąbywania lub po zakończeniu.
- Wybierz wolne ręce (0 lub Esc), kliknij materiały albo naciśnij F. Jedno w pełni rozrąbane drzewo daje 3 kłody, 3 kory, 6 patyków, 9 liści. Pniak pozostaje do odrostu (100 sekund symulacji demonstracyjnej). Ilości i czasy są do balansu.
- Drwale NPC przechodzą przez te same etapy. Surowce są przewożone do magazynu osady; po podniesieniu z ziemi nie można ich podnieść ponownie.
- Zakładka Leśnictwo pokazuje zasoby oraz aktualne stany drzew. Stan drzewa, kierunek upadku, postęp i materiały są częścią autorytatywnej symulacji LAN.
- Pień nie zadaje obrażeń i nie niszczy budynków. Cztery typy materiałów są oddzielnie widoczne i liczone, ale odbierane wspólnie z danego drzewa. W tej wersji nie mają jeszcze nowych receptur (poza kłodami, używanymi w dotychczasowych recepturach drewna).

## Zmiany graficzne
- Własny potok renderowania 3D: perspektywa, obcinanie przy kamerze, bufor głębokości, materiały proceduralne i interpolowane oświetlenie.
- Rozbudowana geometria drzew, gór i postaci, trawy, różne materiały, cienie z mapy głębokości, animowane powierzchnie wody, mgła oraz oświetlenie zgodne z zegarem gry i pogodą.
- Buforowanie fragmentów świata i odrzucanie niewidocznych fragmentów. CPU i WebGL 2 używają tych samych modeli.

### Naturalna grafika natywna — bez gotowych silników
- Drzewa mają ciągły, lekko wygięty pień ze zwężeniem, korzenie osadzone w terenie, rozwidlające się gałęzie i zmienną sylwetkę. Iglaki mają zachodzące na siebie, postrzępione piętra igieł; liściaste nieregularne, zaokrąglone korony; palmy łukowate osie liści z parami listków. Żaden gatunek nie używa prostokątnych kart jako korony.
- Po ścince ta sama siatka nad płaszczyzną cięcia podąża za fizyczną pozą; korzenie pozostają przy pniaku. Przekroje kłód mają niepokrywające się pierścienie drewna i kory.
- Przejścia kolorów biomów są ciągłe, źdźbła trawy zakrzywione, kamyki zaokrąglone, a brzeg jeziora wycięty z ciągłego obrysu zamiast kwadratowych pól. Siatka logiczna i zasady świata są niezmienione.
- Nowe testy: `node --test natural_graphics.test.js`, `python natural_graphics_browser_test.py` (CPU) i `python natural_graphics_browser_test.py --gpu` (wymaga WebGL 2, bez cichego fallbacku). Zachować także dotychczasowe testy leśnictwa.
- Weryfikacja tej zmiany: 56/56 synchronicznych testów źródeł w adapterze V8 (14 nowych, 42 wcześniejsze), 133 drzewa z poprawnymi normalnymi i bez trójkątów zerowej powierzchni. 532 pozy spoczynkowe: średnia maksymalna penetracja rzeczywistej siatki zmniejszyła się z 0,497 do 0,213 jednostki; najgorsza z 0,777 do 0,404. To poprawa, nie usunięcie ograniczenia proxy fizycznego. Liczba trójkątów wszystkich drzew stojących: 151112 → 178808 (+18,3%); największy pojedynczy model bez korzeni: 2076 → 1404; krajobraz 21650 → 25840. Klatki rasteryzatora CPU sprawdzone w adapterze Canvas, nie w rzeczywistym Chromium. Szczegóły: `natural-graphics-verification.txt`. Pełne Node/HTTP i Chromium CPU/WebGL 2 wymagają uruchomienia przed scaleniem.

### Wygładzanie natywne (kandydat MOD)
- Własny antyaliasing kierunkowy CPU i WebGL 2 wygładza kontrastowe krawędzie, pozostawiając jednolite powierzchnie bez rozmycia. WebGL 2 próbuje MSAA do 4x, rozwiązuje próbki do tekstury i wykonuje końcowy filtr; gdy multisampling nie jest obsługiwany, używa pojedynczej próbki i filtra. Bufory są odtwarzane wyłącznie po zmianie rozdzielczości.
- Trójliniowe filtrowanie proceduralnych mipmap ogranicza migotanie drobnych detali. Kolory terenu, kory i koron interpolują się między współdzielonymi wierzchołkami. Korony liściaste mają 9 segmentów i 5 pierścieni, piętra iglaków 18 segmentów. Tryb CPU używa skali 0,78 (poprzednio 0,70) z dotychczasowym limitem 850 pikseli szerokości.
- Nie zmieniono mechaniki, długości, fizyki drzew ani zapisu. 11 nowych testów w `native_aa.test.js`; 67/67 synchronicznych testów w adapterze V8. [CI 49594566738](https://github.com/sliferek2-cmyk/vg2_dzikieziemie/actions/runs/49594566738): rzeczywisty build, 69/69 Node/HTTP i wszystkie 6 testów Chromium (CPU oraz software WebGL 2/MSAA 4x) zaliczone. [Porównanie klatek: przed po lewej, po prawej](native-aa-comparison.png). Szczegóły: `native-aa-verification.txt`. Przed promocją sprawdzić wydajność i realną kartę GPU. Snapshot dotyczy natywnej gałęzi #19, nie zawiera całego stabilnego wydania 0.10.0.

## Sterowanie
WASD / strzałki — ruch; PPM + przeciągnięcie — obrót kamery; rolka — zoom; LPM — akcja lub cel. F — interakcja. R — obrót elementu budowlanego. 1–6 — siekiera, kilof, łopata, motyka, grabie, wiadro. 0 lub Esc — wolne ręce.

Motyką przygotuj grunt, grabiami popraw glebę, posadź nasiona z zakładki Uprawy, napełnij wiadro przy studni i podlewaj. W zakładkach Osada i Budowa zmienisz priorytety NPC i postawisz elementy budowlane. Zachowano reguły gry z wersji 0.3. Zapis offline jest przechowywany w localStorage, jeżeli przeglądarka go zezwala. Wersja 0.6 zachowuje klucz zapisu 0.4 i migruje strukturę stanu drzewa oraz dodatkowe typy zapasów. Zapisy starsze niż 0.4 nie są importowane automatycznie.

## Multiplayer LAN
Opcjonalny Node.js 20+; nie wymaga pakietów npm. Uruchom `Serwer_LAN.bat` albo `node server.js`. Host otwiera http://localhost:8080, pozostali gracze adres IP hosta z tym samym portem. Maksymalnie 10 graczy we wspólnym świecie i jednej osadzie. Serwer demonstracyjny przechowuje stan w pamięci, bez trwałego zapisu. Nie udostępniaj go publicznie w internecie.

## Kod
`tree_physics.js` — model fizyczny drzewa i wspólna wysokość terenu; `engine.js` — reguły gry; `renderer.js` — wspólna geometria, projekcja i wybór celu; `visuals.js` — detale modeli; `native_renderer.js` — nowy potok CPU oraz WebGL 2; `client.js` — UI; `server.js` — serwer LAN. `node build.js` odtwarza oba identyczne samodzielne pliki HTML. Testy: `node --test *.test.js`. Test przeglądarkowy wymaga Pythona, Playwright i Chromium: `python forestry_browser_test.py` (w środowisku testowym Chromium jest w `/usr/bin/chromium`). Wyniki: `test-results.txt`, `browser-results.txt`, `forestry-browser-results.txt`. Zrzuty `physics-*.png` przedstawiają rzeczywisty renderer CPU.

## Ograniczenia i weryfikacja
44/44 testy logiki, fizyki, serwera i części renderera zaliczone. Deterministyczny test UI leśnictwa 0.6 zakończył się pomyślnie (rzeczywiste kliknięcia, wybór celu, fizyczne fazy upadku, rozrąbywanie i zbieranie). Pełny test regresji UI nie był ponownie wykonywany w 0.6; w 0.5 przekroczył limit czasu po pozytywnym sprawdzeniu renderowania i uprawy. `browser-results.txt` dotyczy 0.5. W środowisku testowym WebGL 2 nie zwrócił kontekstu: nie zweryfikowano działania jego shaderów ani wydajności GPU. Zweryfikowano renderowanie CPU w Chromium. Przeglądarka testowa blokowała bezpośrednią nawigację `file://`; użyto zawartości identycznego HTML z emulowanym magazynem zapisu i bez połączenia z internetem. CPU jest wolniejszy; przykładowy pomiar po optymalizacji to 121–177 ms na klatkę w środowisku testowym, bez gwarancji wydajności na konkretnym komputerze. Dokładny zakres testu UI znajduje się w `browser-results.txt`.

Grafika proceduralna, nie fotorealistyczna. Animacje postaci uproszczone, brak pełnego systemu walki, chwytania NPC, trwałości narzędzi, oddzielnych osad graczy i trwałego zapisu świata LAN. Nie testowano z dziesięcioma rzeczywistymi graczami. Nie użyto Babylon.js, Three.js ani zewnętrznych zasobów graficznych.


## Historia projektu
Kod i historyczne wersje gry: https://github.com/sliferek2-cmyk/vg1_main. Plik `Dzikie_Ziemie.html` w repozytorium zachowuje historię wersji 0.1–0.6; `Dzikie_Ziemie_Native.html` jest aktualnym plikiem generowanym przez `build.js`. Wersje historyczne odzyskano z istniejących plików, nie są to pierwotne commity z dat ich powstawania.
