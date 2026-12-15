# Dzikie Ziemie 0.7 — Kamery, postacie i górnictwo

## Uruchomienie
Rozpakuj ZIP. Otwórz `Dzikie_Ziemie_Native.html` w Chrome lub Edge albo kliknij `Graj.bat` (Windows). Gra nie potrzebuje połączenia z internetem, npm ani gotowego silnika graficznego. Wybiera własny renderer WebGL 2, gdy przeglądarka go obsługuje, lub własny renderer CPU. Etykieta u góry ekranu pokazuje faktyczny tryb. Parametr `?cpu=1` wymusza CPU.

## Kreator i ruch postaci

Przed wejściem do świata ustaw imię, twarz, odcień skóry, fryzurę, kolor włosów, zarost i strój. Suwak obraca model. W trybie offline ponowne wejście wczytuje poprzedni wygląd i stan osady. W LAN serwer przesyła wybór wszystkim graczom.

- Spacja uruchamia skok. Kolejny skok jest dostępny po lądowaniu. Kolizje i wyznaczanie trasy pozostają oparte na siatce terenu.
- Q przełącza kucanie. Postać porusza się wolniej, ugina kolana i obniża kamerę. Wstań przed skokiem.
- C zmienia kamerę. Widok z przodu pozwala obejrzeć postać w grze.
- W zakładce Osada znajdziesz pozycje wędrowców. Wskaż jednego i naciśnij F. Schwytanie i oswojenie kosztuje 4 żywności i trwa 4 sekundy. Każdy przyjęty mieszkaniec może wykonywać wszystkie pięć zawodów. Liczba 1 oznacza najwyższy priorytet, a 0 wyłącza pracę.
- W zakładce Postać rozwijaj sześć talentów od biegłości 15. Przy warsztacie możesz samodzielnie wytwarzać narzędzia. F przy warsztacie zleca produkcję mieszkańcom.
- Poziomy 2, 4 i 6 odblokowują kolejne jakości uzbrojenia do kupienia za monety. Na tym etapie jest to parametr wyposażenia w karcie postaci. Demo nie zawiera walki.

## Nowości w wersji 0.7
- Trzy kamery: pierwszoosobowa (FPP, domyślna), z przodu i zza pleców (TPP). Przełączanie klawiszem C lub przyciskami. W FPP celowanie centralnym celownikiem, obrót i pochylenie kamery PPM + przeciągnięcie; WASD względem kierunku widoku.
- Rozbudowane proceduralne modele postaci, twarzy, odzieży, dłoni i sześciu narzędzi; narzędzie jest widoczne w rękach i animowane. W LAN wybór wyposażenia jest częścią stanu gracza.
- Górnictwo: trzy uderzenia kilofem, widoczne pęknięcia, dziewięć odłamków z położeniem i prędkością, grawitacja, odbicia i kontakt z terenem; zbieranie po zatrzymaniu, wspólne zasoby i praca NPC. Odłamki są zbierane razem z jednego złoża, nie pojedynczo. Brak pełnych kolizji między odłamkami, budynkami i postaciami. Odrost skał w demo po 60 s.
- Doba trwa 48 minut symulacji (wcześniej 4 minuty). Zegar HUD i renderery korzystają z tej samej funkcji. Migracja zapisów ze schematu 3 do 4 zachowuje porę dnia. Tempo innych procesów, w tym wzrostu roślin, nie zostało proporcjonalnie zwolnione.
- Weryfikacja: 55/55 testów Node; trzy scenariusze Chromium (kamery/narzędzia/górnictwo, leśnictwo, rolnictwo/budowa/zapis), dwa symulowane połączenia LAN dla górnictwa. Raporty: `test-results.txt`, `camera-mining-browser-results.txt`, `forestry-browser-results.txt`, `browser-results.txt`. Renderer CPU zweryfikowany; WebGL 2 niezweryfikowany w tym środowisku. Grafika nadal proceduralna, nie fotorealistyczna.

## Nowość w wersji 0.6: fizyczny upadek drzew
- `tree_physics.js`: własna deterministyczna symulacja bryły sztywnej w pionowej płaszczyźnie upadku, krok 1/120 s, grawitacja 9,81 jednostki/s², znormalizowana masa i moment bezwładności pręta. Ostatnie cięcie inicjuje obrót wokół zawiasu; po przełamaniu zawiasu środek masy porusza się swobodnie. Sześć sfer podporowych przybliża pień i koronę. Solver rozwiązuje kontakt z powierzchnią terenu, impuls normalny, restytucję, tarcie Coulomba i korektę penetracji. Spoczynek następuje dopiero po 0,24 s kontaktu przy niskiej prędkości.
- Serwer oraz tryb offline wykonują tę samą symulację. Klient LAN odczytuje autorytatywne położenie, orientację i prędkości; oba renderery i wybór celu korzystają z tej samej pozy drzewa. Zapisy zawierają stan dynamiczny i są migrowane z wersji 0.5 (schemat 2 -> 3).
- Fizyka jest celowo ograniczona do jednej płaszczyzny oraz kontaktu z terenem; nie ma kolizji z innymi drzewami, skałami, postaciami czy budynkami, obrażeń ani pełnej fizyki 3D. Korona jest przybliżona sferami i liście mogą częściowo przenikać podłoże. Oddzielone kłody i materiały nie są osobnymi ruchomymi bryłami. LAN odświeża migawki co 330 ms, bez interpolacji; ruch może być mniej płynny.
- Testy fizyki: 532 kombinacje drzewa i kierunku (133 drzewa × 4 kierunki), stabilny spoczynek i penetracja proxy poniżej 0,005 jednostki. Testy płaskiego terenu, zboczy, stałego kroku, zapisu i dwóch klientów LAN. Test UI: rzeczywiste kliknięcia, fazy zawiasu, swobodnego spadania i spoczynku, zbiory materiałów. Zrzuty `physics-tipping.png`, `physics-falling.png`, `physics-resting.png`, `physics-materials.png` z CPU.

## Leśnictwo (wprowadzone w 0.5)
- Wybierz siekierę (1), uderz drzewo trzy razy (odstęp co najmniej 0,48 s). Pień upada fizycznie od wersji 0.6, w kierunku wyznaczanym na podstawie pozycji drwala i dostępnego terenu.
- Następnie rozrąb powalone drzewo trzema cięciami. Na ziemi pojawiają się modele kłód, kory, patyków i liści. Możesz zbierać odcięte części w trakcie rozrąbywania lub po zakończeniu.
- Wybierz wolne ręce (0 lub Esc), kliknij materiały albo naciśnij F. Jedno w pełni rozrąbane drzewo daje 3 kłody, 3 kory, 6 patyków, 9 liści. Pniak pozostaje do odrostu (100 sekund symulacji demonstracyjnej). Ilości i czasy są do balansu.
- Drwale NPC przechodzą przez te same etapy. Surowce są przewożone do magazynu osady; po podniesieniu z ziemi nie można ich podnieść ponownie.
- Zakładka Leśnictwo pokazuje zasoby oraz aktualne stany drzew. Stan drzewa, kierunek upadku, postęp i materiały są częścią autorytatywnej symulacji LAN.
- Pień nie zadaje obrażeń i nie niszczy budynków. Cztery typy materiałów są oddzielnie widoczne i liczone, ale odbierane wspólnie z danego drzewa. W tej wersji nie mają jeszcze nowych receptur (poza kłodami, używanymi w dotychczasowych recepturach drewna).

## Zmiany graficzne
- Własny potok renderowania 3D: perspektywa, obcinanie przy kamerze, bufor głębokości, materiały proceduralne i interpolowane oświetlenie.
- Rozbudowana geometria drzew, gór i postaci, trawy, różne materiały, cienie z mapy głębokości, animowane powierzchnie wody, mgła oraz oświetlenie zgodne z zegarem gry i pogodą.
- Buforowanie fragmentów świata i odrzucanie niewidocznych fragmentów. CPU i WebGL 2 używają tych samych modeli.

## Sterowanie
C — zmiana kamery; WASD / strzałki — ruch; PPM + przeciągnięcie — obrót kamery; rolka — zoom w widoku z przodu lub zza pleców; LPM — akcja lub cel. F — interakcja. R — obrót elementu budowlanego. 1–6 — siekiera, kilof, łopata, motyka, grabie, wiadro. 0 lub Esc — wolne ręce.

Motyką przygotuj grunt, grabiami popraw glebę, posadź nasiona z zakładki Uprawy, napełnij wiadro przy studni i podlewaj. W zakładkach Osada i Budowa zmienisz priorytety NPC i postawisz elementy budowlane. Zachowano reguły gry z wersji 0.3. Zapis offline jest przechowywany w localStorage, jeżeli przeglądarka go zezwala. Wersja 0.6 zachowuje klucz zapisu 0.4 i migruje strukturę stanu drzewa oraz dodatkowe typy zapasów. Zapisy starsze niż 0.4 nie są importowane automatycznie.

## Multiplayer LAN
Opcjonalny Node.js 20+; nie wymaga pakietów npm. Uruchom `Serwer_LAN.bat` albo `node server.js`. Host otwiera http://localhost:8080, pozostali gracze adres IP hosta z tym samym portem. Maksymalnie 10 graczy we wspólnym świecie i jednej osadzie. Serwer demonstracyjny przechowuje stan w pamięci, bez trwałego zapisu. Nie udostępniaj go publicznie w internecie.

## Kod
`tree_physics.js` — model fizyczny drzewa i wspólna wysokość terenu; `engine.js` — reguły gry; `renderer.js` — wspólna geometria, projekcja i wybór celu; `visuals.js` — detale modeli; `native_renderer.js` — nowy potok CPU oraz WebGL 2; `client.js` — UI; `server.js` — serwer LAN. `node build.js` odtwarza oba identyczne samodzielne pliki HTML. Testy: `node --test *.test.js`. Test przeglądarkowy wymaga Pythona, Playwright i Chromium: `python forestry_browser_test.py` (w środowisku testowym Chromium jest w `/usr/bin/chromium`). Wyniki: `test-results.txt`, `browser-results.txt`, `forestry-browser-results.txt`. Zrzuty `physics-*.png` przedstawiają rzeczywisty renderer CPU.

## Ograniczenia i weryfikacja
W wersji 0.6 zaliczono 44/44 testy logiki, fizyki, serwera i części renderera. W 0.7 wynik wynosi 55/55. Deterministyczny test UI leśnictwa 0.6 zakończył się pomyślnie (rzeczywiste kliknięcia, wybór celu, fizyczne fazy upadku, rozrąbywanie i zbieranie). W 0.7 ponowiono scenariusze regresji UI rolnictwa, budowania, zapisu i leśnictwa; raporty zaktualizowano. W środowisku testowym WebGL 2 nie zwrócił kontekstu: nie zweryfikowano działania jego shaderów ani wydajności GPU. Zweryfikowano renderowanie CPU w Chromium. Przeglądarka testowa blokowała bezpośrednią nawigację `file://`; użyto zawartości identycznego HTML z emulowanym magazynem zapisu i bez połączenia z internetem. CPU jest wolniejszy; przykładowy pomiar po optymalizacji to 121–177 ms na klatkę w środowisku testowym, bez gwarancji wydajności na konkretnym komputerze. Dokładny zakres testu UI znajduje się w `browser-results.txt`.

Grafika proceduralna, nie fotorealistyczna. Animacje postaci uproszczone, brak pełnego systemu walki, chwytania NPC, trwałości narzędzi, oddzielnych osad graczy i trwałego zapisu świata LAN. Nie testowano z dziesięcioma rzeczywistymi graczami. Nie użyto Babylon.js, Three.js ani zewnętrznych zasobów graficznych.


## Historia projektu
Kod i historyczne wersje gry: https://github.com/sliferek2-cmyk/vg2_dzikieziemie. Plik `Dzikie_Ziemie.html` w repozytorium zachowuje historię wersji 0.1–0.6; `Dzikie_Ziemie_Native.html` jest aktualnym plikiem generowanym przez `build.js`. Wersje historyczne odzyskano z istniejących plików, nie są to pierwotne commity z dat ich powstawania.

## Współpraca ChatGPT i Codex
Zasady: `AGENTS.md`. Kanał koordynacyjny: https://github.com/sliferek2-cmyk/vg2_dzikieziemie/issues/1.
