# Dzikie Ziemie 0.8 — Przetrwanie, magazyny i zdobywanie mieszkańców

## Pogoda i pory roku — tryb próbny
Wszystkie zmiany liczy autorytatywny zegar symulacji (offline lub wspólny świat LAN). Każda faza trwa 300 s aktywnej symulacji. Doba ma 600 s; fazy powtarzają się po 20 min.

| Czas od startu | Pora roku | Pogoda globalna | Dzień/noc |
|---|---|---|---|
| 0–5 min | Lato | Słońce | Dzień |
| 5–10 min | Jesień | Deszcz | Noc |
| 10–15 min | Zima | Śnieg | Dzień |
| 15–20 min | Wiosna | Silny wiatr | Noc |

- W lesie śnieg narasta do pełnej pokrywy przez 75 s, a wiosną topnieje przez 75 s. Kolor ziemi, traw i koron oraz minimapa zmieniają się sezonowo. Woda nie zamarza; wysokość bazowego gruntu i kolizje pozostają bez zmian, ale lokalne zaspy mają osobną wypukłą geometrię. Pustynia i dżungla pozostają ciepłe: zimą zamiast śniegu lokalny wiatr/deszcz.
- Śnieg spowalnia pieszy ruch i NPC maksymalnie o 35%, deszcz o 15%, silny wiatr o 10%. Dach osłania od opadów i wiatru; podłoga usuwa karę gruntową. Mróz zatrzymuje wzrost roślin, noc spowalnia go, deszcz nawadnia, wiatr zwiększa parowanie, topnienie oddaje wilgoć do gleby. Nie ma jeszcze hipotermii, obrażeń, poślizgu, zamarzania wody, śniegu na dachach ani fizycznego uginania drzew.
- Kałuże narastają przez 90 s deszczu, preferują płaskie i niższe miejsca, po odwilży zanikają w 100 s od zakończenia topnienia. Głębokość modelowa do 0,12 jednostki świata; dodatkowe spowolnienie do 12%. Zaspy do 1,05 jednostki świata rosną i topnieją razem ze śniegiem, dodatkowe spowolnienie do 15%. Wiosną wyrastają wysokie trawy i kwiaty, nadmiar roślinności zanika na początku lata. Zjawiska nie powstają na wodzie, podłogach, pod dachami, na budynkach, uprawach i zajętych polach; brak nowych zasobów do zbierania. Wysokości są parametrami prototypu, nie symulacją płynów czy kolizji z zaspami.
- HUD pokazuje lokalne warunki, temperaturę, pokrywę śniegu, kałuże, wysokość zasp, roślinność i odliczanie. Opady/wiatr to animacja ekranowa, teren i roślinność są barwione w rzeczywistej geometrii CPU/WebGL 2; brak zasobów z sieci.
- Zapisy nie tracą czasu, ekwipunku ani budynków. Przy wczytaniu sezon jest ponownie wyliczany z zachowanego czasu; stary 48-minutowy zegar zostaje zastąpiony cyklem testowym. Wstrzymana symulacja nie odlicza czasu offline. Parametry w climate.js są do balansu.
- Testy: node --test climate.test.js oraz python climate_browser_test.py (CPU); opcjonalnie python climate_browser_test.py --gpu (WebGL 2, SwiftShader). Szczegóły rzeczywiście wykonanej weryfikacji w opisie PR.

## Uruchomienie
Rozpakuj ZIP. Otwórz `Dzikie_Ziemie_Native.html` w Chrome lub Edge albo kliknij `Graj.bat` (Windows). Gra nie potrzebuje połączenia z internetem, npm ani gotowego silnika graficznego. Wybiera własny renderer WebGL 2, gdy przeglądarka go obsługuje, lub własny renderer CPU. Etykieta u góry ekranu pokazuje faktyczny tryb. Parametr `?cpu=1` wymusza CPU.

## Nowości w wersji 0.8
- Domyślny nowy świat offline i LAN nie ma żadnych gotowych budynków, upraw, magazynów ani pracowników. Gracz ma na start podstawowe narzędzia, 6 żywności, 4 nasiona i 5 monet (parametry demonstracyjne), ale zero materiałów budowlanych. Krzewy zapewniają włókno, żywność i nasiona. Własny plecak jest oddzielony od zapasów osady.
- `logistics.js`: wspólny katalog mas przedmiotów (całkowite dziesiąte części kg), limit plecaka 60 kg, każdego wybudowanego magazynu 240 kg, transakcje atomowe, oddzielne partie zbóż czterech jakości. Każdy budynek magazynu przechowuje własną zawartość. `stock`/`grain` to agregaty realnych magazynów, bez plecaków. Zbuduj magazyn za 7 kłód i 2 kamienie. Zakładka Magazyn pokazuje ekwipunek, pojemność, przyciski odłożenia/pobrania jednej sztuki lub maksymalnej mieszczącej się partii. Transfer wymaga fizycznego podejścia do danego budynku i odbywa się po stronie autorytatywnej. Pusty magazyn można rozebrać; pełny nie zniknie wraz z towarem.
- Ręczne zbieranie zasila plecak, a nie wspólny magazyn. Pełny plecak pozostawia materiały na ziemi lub plony na polu; budowanie korzysta z osobistych materiałów. Nasiona i żywność także rozdzielone. Wymagane fizyczne stanowiska: warsztat dla zamówień, pole dla siewu, studnia dla automatycznego nawadniania, zagroda dla produkcji jaj, kram handlowy dla handlu. Nie ma produkcji NPC bez magazynu. NPC noszą uzyskany ładunek do konkretnego magazynu z miejscem; pełne magazyny oznaczają oczekiwanie z ładunkiem. Jedzenie pracownik pobiera z rzeczywistego magazynu; brak żywności/energii może zatrzymać jego pracę. Surowce wejściowe warsztatów, siewu i hodowli są nadal rozliczane z łącznych zapasów, bez osobnego zadania transportu każdej partii.
- Czterech niezależnych NPC w miejscach oddalonych od startu (złote punkty minimapy: Namar, Mira, Borin, Eira). Najpierw zbierz materiały i zbuduj magazyn oraz posłanie. Podejdź do NPC i użyj F; eskortowany NPC nie należy jeszcze do aktywnej listy pracowników. Odprowadź go do wolnego posłania przy magazynie (promień 5 pól), umieść 4 żywności w jednym takim magazynie, podejdź do posłania i użyj F. Po 30 sekundach symulacji przyuczenia NPC staje się mieszkańcem, otrzymuje predyspozycję do zawodu i dopiero wtedy jest dostępny do pracy. Każdy pracownik ma przypisane posłanie. Zajęte posłanie nie może zostać rozebrane. Przy rozłączeniu w LAN eskortowany NPC wraca do miejsca spotkania. Stan NPC, szkolenia, plecaków i magazynów zapisuje się w nowym schemacie 5 i synchronizuje przez LAN.
- Pojmanie F to mechanika prototypowa: brak walki, ogłuszania, odporności, ucieczki, więzów i pełnej nawigacji eskorty. Model eskortowanej postaci podąża wizualnie za graczem. NPC mają na razie podstawowe narzędzia; zwierzęta w zagrodach nie wymagają jeszcze schwytania. Zbieranie rozbitej skały lub materiałów z drzewa pozostaje grupowe (nie pojedyncze odłamki). Jedna wspólna osada na serwer, bez trwałego zapisu serwera LAN; wygasła sesja nadal usuwa plecak gracza. Poziomy i pojemności wymagają balansu. Doba, kamery i fizyka z v0.7 zachowane.
- Nowy klucz lokalnego zapisu `dzikie-ziemie-survival-v5` nie nadpisuje starej demonstracji ani nie importuje automatycznie gotowej osady z wcześniejszych wersji. Scenariusz `createWorld({demo:true})` jest wyłącznie jawnym starszym fixture testowym (55 dotychczasowych testów); standardowe uruchomienie tworzy świat survivalowy.
- Weryfikacja: 66/66 testów Node, w tym 11 nowych testów jednostkowych/integracyjnych/E2E świata survivalowego (dwa rzeczywiste połączenia HTTP LAN, pełny cykl pozyskania zasobów, budowy, pojmania, przyuczenia i pracy). Cztery scenariusze Chromium offline zaliczone: nowy survival, trzy dotychczasowe regresje. Raport `survival-browser-results.txt`, `test-results.txt`. CPU zweryfikowany; test GPU sprzętowego i 10 rzeczywistych graczy niewykonany. Test nowego UI w kontrolowanym fixture wstrzykuje materiały/pozycję, a pełny naturalny przebieg zbierania i eskorty sprawdza deterministyczny E2E Node.

## Historia: nowości w wersji 0.7
- Trzy kamery: pierwszoosobowa (FPP, domyślna), z przodu i zza pleców (TPP). Przełączanie klawiszem C lub przyciskami. W FPP celowanie centralnym celownikiem, obrót i pochylenie kamery PPM + przeciągnięcie; WASD względem kierunku widoku.
- Rozbudowane proceduralne modele postaci, twarzy, odzieży, dłoni i sześciu narzędzi; narzędzie jest widoczne w rękach i animowane. W LAN wybór wyposażenia jest częścią stanu gracza.
- Górnictwo: trzy uderzenia kilofem, widoczne pęknięcia, dziewięć odłamków z położeniem i prędkością, grawitacja, odbicia i kontakt z terenem; zbieranie po zatrzymaniu, wspólne zasoby i praca NPC. Odłamki są zbierane razem z jednego złoża, nie pojedynczo. Brak pełnych kolizji między odłamkami, budynkami i postaciami. Odrost skał w demo po 60 s.
- W v0.7 doba trwała 48 minut symulacji (wcześniej 4 minuty); aktualny test klimatu zastępuje ją dobą 10-minutową. Zegar HUD i renderery korzystają z tej samej funkcji. Migracja zapisów ze schematu 3 do 4 zachowuje porę dnia. Tempo innych procesów, w tym wzrostu roślin, nie zostało proporcjonalnie zwolnione.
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
`logistics.js` — inwentarze, masy, pojemność i transfery; `tree_physics.js` — model fizyczny drzewa i wspólna wysokość terenu; `engine.js` — reguły gry; `renderer.js` — wspólna geometria, projekcja i wybór celu; `visuals.js` — detale modeli; `native_renderer.js` — nowy potok CPU oraz WebGL 2; `client.js` — UI; `server.js` — serwer LAN. `node build.js` odtwarza oba identyczne samodzielne pliki HTML. Testy: `node --test *.test.js`. Test przeglądarkowy wymaga Pythona, Playwright i Chromium: `python survival_browser_test.py`, `python forestry_browser_test.py`, `python camera_mining_browser_test.py` oraz `python browser_test.py` (w środowisku testowym Chromium jest w `/usr/bin/chromium`). Wyniki: `test-results.txt`, `browser-results.txt`, `forestry-browser-results.txt`. Zrzuty `physics-*.png` przedstawiają rzeczywisty renderer CPU.

## Ograniczenia i weryfikacja
W wersji 0.6 zaliczono 44/44 testy logiki, fizyki, serwera i części renderera. W 0.7 wynik wynosi 55/55. Deterministyczny test UI leśnictwa 0.6 zakończył się pomyślnie (rzeczywiste kliknięcia, wybór celu, fizyczne fazy upadku, rozrąbywanie i zbieranie). W 0.7 ponowiono scenariusze regresji UI rolnictwa, budowania, zapisu i leśnictwa; raporty zaktualizowano. W środowisku testowym WebGL 2 nie zwrócił kontekstu: nie zweryfikowano działania jego shaderów ani wydajności GPU. Zweryfikowano renderowanie CPU w Chromium. Przeglądarka testowa blokowała bezpośrednią nawigację `file://`; użyto zawartości identycznego HTML z emulowanym magazynem zapisu i bez połączenia z internetem. CPU jest wolniejszy; przykładowy pomiar po optymalizacji to 121–177 ms na klatkę w środowisku testowym, bez gwarancji wydajności na konkretnym komputerze. Dokładny zakres testu UI znajduje się w `browser-results.txt`.

Grafika proceduralna, nie fotorealistyczna. Animacje postaci uproszczone, brak pełnego systemu walki, chwytania NPC, trwałości narzędzi, oddzielnych osad graczy i trwałego zapisu świata LAN. Nie testowano z dziesięcioma rzeczywistymi graczami. Nie użyto Babylon.js, Three.js ani zewnętrznych zasobów graficznych.


## Historia projektu
Kod i historyczne wersje gry: https://github.com/sliferek2-cmyk/vg2_dzikieziemie. Plik `Dzikie_Ziemie.html` w repozytorium zachowuje historię wersji 0.1–0.6; `Dzikie_Ziemie_Native.html` jest aktualnym plikiem generowanym przez `build.js`. Wersje historyczne odzyskano z istniejących plików, nie są to pierwotne commity z dat ich powstawania.

## Współpraca ChatGPT i Codex
Zasady: `AGENTS.md`. Kanał koordynacyjny: https://github.com/sliferek2-cmyk/vg2_dzikieziemie/issues/1.
