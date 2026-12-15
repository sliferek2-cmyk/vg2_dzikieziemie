# Dzikie Ziemie • Głusza i zapomniane przejście

## 0.14.0 • Śnieg, pory roku i ogień

W solo wybierz Admin → Włącz admina → Pogoda → Śnieg → Zastosuj czas i pogodę. Śnieg ustawia zimę i od razu pokrywa las. W dżungli pada wtedy deszcz, na pustyni wieje. Opcja „Zmienna” przywraca naturalną prognozę. Zapis zachowuje datę, godzinę i wilgotność ubrań. Wymuszona pogoda oraz tempo działają do wyjścia z trybu administratora lub wczytania gry.

Rok ma 40 dób po 48 minut, każda pora roku trwa 10 dób. Nowa gra zaczyna się latem. Prognoza zmienia się co 6 godzin świata. Zimą śnieg gromadzi się w lesie, spowalnia marsz i moczy ubrania. Mróz zatrzymuje wzrost roślin. Wiosną topniejący śnieg nawadnia pola. W LAN kalendarzem steruje serwer.

B → Ognisko, Pochodnia stojąca, Palenisko otwarte lub Piec zamknięty. Podejdź, naciśnij E, dodaj kłodę i rozpal. Dach i piec chronią przed opadami. Mokry opał musi wyschnąć do 15%. Po zgaśnięciu ognia rozpal ponownie, by wznowić pracę. Produkty odbierz ze stanowiska.

## 0.13.0 • Swobodny ruch i produkcja w tle

WASD i strzałki prowadzą postać zgodnie z kierunkiem kamery. Możesz iść po skosie, zmieniać kierunek w trakcie biegu i zatrzymać się pomiędzy środkami pól. Q spowalnia ruch. Zasięg interakcji gracza jest liczony po linii prostej (1,01 jednostki). Budowa i uprawy nadal korzystają z pól.

Aby wskoczyć na głaz, wyprostuj się, skieruj kamerę w stronę skały, naciśnij spację i rusz do przodu. Puść ruch nad kamieniem. Możesz na nim stać, kucać, ponownie skoczyć lub zejść. Po rozbiciu głazu postać spada na ziemię. W LAN serwer oblicza prędkość, kolizje i lądowanie. Po zaniku sygnału ruch ustaje najpóźniej po 0,4 s symulacji. Wszyscy uczestnicy powinni używać tej samej wersji.

### Budowanie i stanowiska

**Esc** odwołuje budowę lub rozbiórkę, a kolejne naciśnięcie otwiera menu. Po postawieniu stanowiska w terenie gra kończy stawianie. Siatka admina pozostaje otwarta do wyjścia przez Esc lub użycia stanowiska.

Podejdź do stanowiska. **E** otwiera pobliskie stanowisko, **F** wskazane celownikiem. Jeśli w zasięgu jest kilka obiektów, przełączaj je w panelu. Stół drwala przetwarza drewno i włókna, stół kamieniarza kamień i glinę, piec wytapia metale i wypala ceramikę, filtr uzdatnia wodę, a stół żywności służy do przygotowania posiłków. Studnia napełnia wiadro, zagroda pozwala karmić zwierzęta i odbierać produkty. Warsztat wytwarza narzędzia dla osady i przyjmuje zlecenia dla mieszkańców.

Składniki trzymaj w plecaku. Po odejściu produkcja trwa, dopóki działa symulacja. Każde stanowisko ma 10 miejsc po 100 sztuk. Typy i klasy jakości zajmują osobne stosy. Brak miejsca wstrzymuje partię bez pobierania składników. Przy stanowisku naciśnij E i kliknij stos lub „Odbierz wszystko”. Nadwyżka zostaje na miejscu. W LAN odbierać może każdy gracz w zasięgu. Proste narzędzia osobiste nadal można wykonać na początku wyprawy.

## 0.12.1 • Okno i mysz

Wybierz **Ustawienia → Grafika** w menu albo **Esc → Grafika** w grze i kliknij **Zastosuj zmiany**. Okno z obramowaniem ma własny pasek tytułu. Okno bez obramowania wykorzystuje obszar roboczy monitora. Pełny ekran przełącza się też przez F11. Ustawienie rozdzielczości wyznacza rozmiar obrazu 3D dopasowanego do proporcji okna, bez zmieniania rozdzielczości pulpitu. W trybie okienkowym gra dopasowuje również rozmiar okna do dostępnego miejsca. Profile Lekka i CPU zachowują limity wydajności.

Kliknij teren, aby przejąć mysz. W pierwszej osobie rozglądaj się swobodnie. W pozostałych kamerach trzymaj PPM i poruszaj myszą, a po puszczeniu PPM przesuwaj celownik po terenie. Lewy Alt zwalnia mysz. Tab otwiera panel i również ją zwalnia. Po przełączeniu aplikacji kliknij teren, by wznowić sterowanie.

## 0.12.0 • Światy, admin i grafika

- **Nowa gra** w menu lub w **Esc → Zapisy gry** losuje rozmieszczenie drzew, skał, złóż, jaskiń, roślin i zwierząt. Granice biomów, obóz startowy i punkt powrotu pozostają stałe. Numer świata jest widoczny przy zapisie. Przed zmianą gra kopiuje bieżącą wyprawę do pierwszego wolnego miejsca 01–03. Gdy wszystkie są zajęte, najpierw zwolnij jedno miejsce.
- **Admin → Włącz admina** w solo zachowuje postać i świat. Plecak i narzędzia testowe są tymczasowe. Budowa, postępy, przeniesione przedmioty i zmiany w świecie pozostają w zapisie. W panelu Admin ustaw godzinę, tempo doby (pauza, ×1, ×10, ×60, ×600, ×3600), porę roku oraz pogodę. Zatwierdź przyciskiem **Zastosuj czas i pogodę**. Zmiana godziny nie przewija symulacji. Blokada pogody i tempo wygasają po wyłączeniu admina lub wczytaniu świata. Starsze zapisy Admin/Test otwiera **Postać i zapisy → Osobna piaskownica**.
- **Esc → Grafika → Zastosuj zmiany** przełącza renderer bez ponownego wchodzenia do świata. **Głusza · Wysoka** używa cieni 2048 i podwyższonej rozdzielczości do 8,3 mln pikseli. Obciąża GPU mocniej od Auto. **Lekka** wyłącza dynamiczne cienie i ogranicza szerokość obrazu do 720 pikseli.

## Aktualizacje z GitHuba • 0.14.0

**Płynność gry.** Gra przechowuje geometrię nieruchomych złóż i roślin, ponownie wykorzystuje bufory animacji i upraszcza odległe drzewa, krzewy i postacie. Głusza preferuje wydajny układ graficzny i w trybie Auto ogranicza liczbę pikseli sceny do odpowiednika 2560 × 1440. Przy spadkach płynności wybierz w menu **Głusza · Lekka** i zastosuj zmiany. Ten tryb wyłącza wielopróbkowanie i cienie dynamiczne. Tryb CPU automatycznie dostosowuje skalę obrazu. HUD, zasięg działań, fizyka i zapisy pozostają niezależne od poziomu szczegółów.

**Budowa i przyroda** jest dostępna w grze głównej. W menu wybierz **Sprawdź i pobierz**, a po pobraniu **Uruchom ponownie**. Do gry LAN zaktualizuj wszystkie stanowiska.

**Jeżeli masz już 0.9**, zamknij grę i rozpakuj nowy ZIP do tego samego katalogu nadrzędnego. Połącz foldery Dzikie-Ziemie i zezwól na zastąpienie plików gry. Folder `resources` ma leżeć obok dotychczasowego `DzikieZiemie.exe`. Uruchom ten EXE. Nie musisz drugi raz pobierać Electron. W menu pojawi się panel GitHub z numerem wersji i identyfikatorem kompilacji.

Przy starcie gra w tle sprawdza `desktop/update.json` w gałęzi **main** repozytorium sliferek2-cmyk/vg2_dzikieziemie. Pobiera tylko potrzebne zmiany. Nowy projekt trafi do gry po opublikowaniu kompletnej, przetestowanej wersji na main. Otwarte PR i prace z innych gałęzi nie instalują się graczom. Wersja 0.10.0 integruje aktualizator z PR #13 i produkcję czasową z PR #16. Wersja 0.10.1 włącza zatwierdzony HUD z PR #28 do głównej gry; nie zmienia mechanik, zapisów ani trybu LAN. Testowy snapshot pozostaje niezależny, a jego zapis nie jest automatycznie importowany.

- **Sprawdź i pobierz** pozwala ręcznie sprawdzić dostępność zmian. Automatyczne pobieranie możesz wyłączyć w menu. Gra działa również offline.
- **Uruchom ponownie** włącza gotową wersję. Możesz też zaczekać do następnego uruchomienia gry. Aktualizacja nie przerywa rozgrywki ani nie restartuje hosta LAN. Wszyscy gracze LAN powinni mieć zgodne identyfikatory kompilacji.
- **Przywróć poprzednią wersję** cofa ostatnią aktualizację po restarcie i wyłącza automatyczne pobieranie. Jeżeli nowy klient nie potwierdzi startu menu, przy kolejnym uruchomieniu aplikacja podejmie próbę powrotu do poprzedniej wersji.
- Aktualizacje znajdują się w podfolderze `game-updates` profilu aplikacji. Zapis solo pozostaje lokalny i nie jest wysyłany do repozytorium. Przywracanie kodu nie cofa zapisu gry. Przy zmianach formatu zapisu autorzy muszą zadbać o zgodność odczytu.
- Aplikacja korzysta z publicznych plików HTTPS, bez logowania lub tokenu gracza. Repozytorium main jest zaufanym źródłem kodu wykonywanego w grze. SHA-256 w manifeście chroni przed niekompletnym lub niespójnym pobraniem. Nie jest to osobny podpis wydawcy. Zalecana jest ochrona gałęzi main i przegląd zmian przed scaleniem.

### Publikowanie kolejnego projektu

1. Połącz zmiany projektu ze źródłami gry, zaktualizuj zależności w `build.js` i w razie potrzeby numer w `desktop/package.json`. Numery mają trzy części. Wersja o niższym numerze nie zostanie przyjęta. Identyfikator kompilacji wykrywa również zmiany w tym samym numerze.
2. Uruchom `node build.js`. Powstaną oba HTML oraz `desktop/update.json` z sumami plików. Automatycznie uwzględniane są główne moduły JS gry, pliki interfejsu desktopowego i tekstury. Nowe rodzaje zasobów trzeba uwzględnić w regułach manifestu i programu startowego.
3. Uruchom `node --test *.test.js`, testy projektu i testy Electron. Aby odświeżyć paczkę nowych instalacji, wykonaj `python desktop/starter.py` oraz `python desktop/starter_test.py`. Test aktualizacji wymaga trzech osobnych uruchomień `electron desktop/update_smoke.cjs KATALOG_APLIKACJI PROFIL FAZA`, w kolejności install, updated, restored. Użyj świeżego katalogu profilu z prefiksem test-sync-. Test symuluje odpowiedzi serwera.
4. Przekaż komplet źródeł, oba HTML, manifest i odświeżoną paczkę razem w PR do main. Po zatwierdzeniu publikacji klient odczyta nowe pliki przy kolejnym sprawdzeniu. Pamięć podręczna GitHuba może opóźnić propagację. Jeśli pliki nie odpowiadają manifestowi, aktualizacja zostanie odrzucona i można ponowić próbę później.
5. Electron oraz mechanizm rozruchowy `desktop/main.cjs` i `desktop/updates.cjs` pozostają w instalacji bazowej. Zmiana tych elementów wymaga nowej paczki instalacyjnej.

## Pobieranie na Windows 10/11 x64

[Pobierz Dzikie-Ziemie-Start.zip](https://raw.githubusercontent.com/sliferek2-cmyk/vg2_dzikieziemie/main/desktop/Dzikie-Ziemie-Start.zip)

1. Rozpakuj cały ZIP do folderu z prawem zapisu.
2. Uruchom **Start.bat**. Przy pierwszym uruchomieniu potrzebny jest internet. Skrypt pobierze z GitHuba oficjalny Electron 45.7.0 (około 152 MB), sprawdzi SHA-256 i rozpakuje środowisko obok gry. Używa narzędzi curl.exe, PowerShell oraz tar.exe z aktualnego Windows.
3. Kolejne uruchomienia działają offline przez **DzikieZiemie.exe**. Po pierwszym udanym uruchomieniu można usunąć ZIP z Electron.

Archiwum startowe powstaje przez `python desktop/starter.py`. Po zmianach kodu gry najpierw uruchom `node build.js`, a na końcu `python desktop/starter_test.py`.

## MOD-y testowe

W menu **MOD-y testowe** wybierz **Odśwież katalog**, **Pobierz MOD**, a następnie **Uruchom MOD**. Migawki są przypięte do pełnego SHA commitu i weryfikowane SHA-256. Działają offline w oddzielnym oknie solo bez dostępu do IPC stabilnej gry ani LAN; każdy MOD ma osobną partycję zapisu. Nie instalują się automatycznie. Zamknij okno MOD, aby wrócić do stabilnej gry. **Usuń MOD** po potwierdzeniu usuwa wyłącznie jego pliki i osobny zapis testowy. Stable save nie jest kopiowany do MOD. Obecnie mody są pełnymi migawkami gry, nie łączonymi wtyczkami.

### Aktualizacje MOD-ów

Po zamknięciu MOD-u wybierz **Odśwież katalog**. Jeżeli autor opublikował zgodną nowszą rewizję, przy zainstalowanej wersji pojawi się **Aktualizuj MOD**. Pobieranie i kopiowanie zapisu są dobrowolne, wymagają potwierdzenia. Nowa rewizja ma własną partycję; kopiuje tylko `localStorage` poprzedniego MOD-u (nie stabilną grę), bez uruchamiania jego kodu. Stara wersja pozostaje dostępna wraz ze swoim niezależnym zapisem, a powrót polega na jej ręcznym uruchomieniu. Nie ma automatycznego scalania zapisów ani cofania postępu między rewizjami. Jeżeli nową wersję pobierzesz od nowa, aktualizator nie nadpisze istniejącego zapisu. Błąd sumy kontrolnej lub kopiowania zachowuje starszą wersję; przerwaną nieukończoną rewizję można usunąć i ponowić próbę.

Autor aktualizacji zachowuje identyfikator `id`, przypina nowy `commit` i `sha256`, ustawia rosnący całkowity `revision` (starsze wpisy = 1) i `updatesFrom` jako tablicę pełnych SHA zgodnych poprzedników. Należy zweryfikować zgodność formatu zapisu i test E2E przed publikacją. Brak jawnego następstwa oznacza osobną migawkę, nie aktualizację. Rewizja test-only nie może poprzez aktualizację utracić flag `testOnly: true` i `promotable: false`; usunięcie wpisu z katalogu nie odwołuje zainstalowanych kopii offline. Aktualizacja MOD-u nie jest jego promocją do main.

Pierwsza migawka udostępnia przetestowany PR #16 do niezależnego eksperymentowania, również gdy te mechaniki są już dostępne w stabilnej grze. Kolejne próbne aktualizacje publikuj zgodnie z AGENTS.md tylko w katalogu MOD; katalog nie jest częścią automatycznej aktualizacji stabilnej gry. Właściciel osobno zatwierdza promocję na main.

## Pełna paczka offline na Windows 10/11 x64

Rozpakuj całą paczkę aplikacji i uruchom **DzikieZiemie.exe**. Pozostaw przy nim katalogi resources, locales i dołączone biblioteki DLL. Wersja przenośna działa bez instalowania przeglądarki, Pythona i Node.js. Jest to niepodpisana kompilacja demonstracyjna. Electron 45.7.0 zawiera Chromium i uruchamia lokalny kod Three.js we własnym oknie gry.

Wybierz **Graj solo** albo **Utwórz świat LAN**. Na pozostałych komputerach wpisz prywatny adres IPv4 gospodarza z menu gry i kliknij **Dołącz**. Wszyscy mogą korzystać z aplikacji. Po sieci gra przesyła polecenia i dane świata. Klient wczytuje miejscowe pliki gry. Port TCP 8080 służy wyłącznie do gry w zaufanej sieci lokalnej. Maksymalnie 10 graczy. Zamknięcie hosta kończy sesję i usuwa świat LAN.

Kliknięcie w widoku z oczu przejmuje mysz do obracania kamery. Tab oddaje kursor. B otwiera budowę, I plecak, J wyprawę, F10 menu główne, F11 pełny ekran. W pozostałych kamerach przeciągaj prawym przyciskiem myszy. Zapis solo aplikacji jest niezależny od wcześniejszych zapisów w przeglądarce.

### Budowa aplikacji ze źródeł GitHub

W pobranym archiwum kodu Windows uruchom `Graj.bat`. Pierwszy start ze źródeł wymaga Pythona 3.9+ oraz połączenia z GitHubem. Skrypt pobiera dystrybucję Electron, sprawdza SHA-256, tworzy ZIP, rozpakowuje i uruchamia grę. Przy kolejnych uruchomieniach otwiera istniejący plik EXE.

Po zmianach w źródłach uruchom `node build.js`, a potem `python desktop/pack.py`. Rozpakuj nowy ZIP do osobnego katalogu. Opcja `--runtime` przyjmuje wcześniej pobrane archiwum Electron. Opcja `--stage katalog` przygotowuje pliki do testu poleceniem `electron desktop/smoke.cjs katalog`. Test korzysta z osobnego okna i zajmuje port 8080.

## Wariant HTML do testów

Oba HTML zawierają ten sam świat i tę samą symulację. Aktualna dystrybucja dla graczy korzysta z osobnego okna aplikacji.

W lewym górnym rogu świata sprawdzisz aktywny renderer. Domyślnie działa Głusza na Three.js r183 z WebGL 2. Dopisanie `?lite` do adresu gry zmniejsza rozdzielczość i wyłącza dynamiczne cienie. Tryb włącza się też automatycznie po wykryciu SwiftShader lub llvmpipe. Parametry `?native` i `?cpu` wybierają wcześniejsze renderery. W LAN użyj np. `/?online=1&lite`. Bez WebGL gra korzysta z renderera CPU.

Jeśli masz wcześniejszy zapis, gra może go wznowić. Aby zacząć wyprawę, wybierz **Pomoc → Nowy świat**. Reset zastępuje bieżącą wyprawę. Oryginalne zapisy v4 i v5 pozostają pod starymi kluczami. Nowy zapis korzysta z klucza `dzikie-ziemie-expedition`.

## Pierwsza wyprawa

1. Stwórz postać. Podejdź WASD do suchych gałęzi i otoczaków. W panelu **Wyprawa** sprawdź ich współrzędne; zbieraj w zasięgu za pomocą wolnych rąk (0), LPM lub F.
2. Przewiń do Rzemiosła. Wykonaj siekierę i kilof. Wybierz narzędzie z dolnego paska. Zbieraj drewno i kamień, a następnie postaw magazyn za 7 drewna i 2 kamienia. Do kopania piasku i gliny potrzebujesz łopaty.
3. Plecak mieści 60 kg. Każdy magazyn mieści 240 kg. Otwórz **Plecak** przy magazynie, żeby przenieść przedmioty. Musisz mieć przy sobie materiały potrzebne do budowy. Warsztat wymaga też miedzi i żelaza, studnia gliny, a kamienny mur piasku i gliny.
4. Odwiedź groty w lesie, na pustyni i w dżungli. Podejdź do wejścia i zbadaj zwój. Każdy gracz odkrywa mapę osobno. Drużyna wspólnie poznaje zapiski i buduje jedną bramę.
5. Wybierz fundament w panelu Wyprawa i kliknij wolne pole do czterech pól od magazynu. Dobuduj łuk i pieczęć. Przejdź do Doliny Echa. Wrócisz przez tamtejszą bramę. Groty są punktami interakcji przy wejściach. Dolina to wydzielona część jednej mapy.

## Osada

Znajdź wędrowca poza osadą, użyj F i odprowadź go do wolnego posłania. W magazynie do pięciu pól od posłania umieść 4 żywności. Użyj F przy posłaniu. Przyuczenie trwa 30 sekund. Potem przydziel priorytety pracy w panelu Osada. Eskorta jest uproszczona. Mieszkańcy korzystają z magazynów, a handel gracza wymaga kramu.

## Grafika i licencje

`glusza.js` korzysta z lokalnej biblioteki Three.js 0.183.2 i modelu generic-hand z WebXR Input Profiles z pozycjami spoczynku i chwytu. Pliki licencji MIT znajdują się w `vendor/` i obu HTML. Tekstury Poly Haven (CC0) to forest_ground_04, bark_willow_02, rock_boulder_dry oraz kloofendal_48d_partly_cloudy_puresky. Renderowanie dłoni dotyczy kamery pierwszoosobowej. Postacie widoczne w świecie i w kreatorze zachowują modele proceduralne.

`node build.js` osadza w HTML gotowe pliki z vendor i źródła gry. Bibliotekę można ponownie zbudować z `vendor/entry.mjs` za pomocą esbuild 0.27.3 i three 0.183.2, z opcjami `--bundle --target=es2020 --global-name=GluszaThree --minify --outfile=vendor/three.js`. W wersji dołączonej do repozytorium ujednolicono białe znaki w źródłach shaderów.

## Weryfikacja wyprawy

Uruchom `node build.js`, `node --test *.test.js` i skrypty `python expedition_browser_test.py`, `python browser_test.py`, `python forestry_browser_test.py`, `python camera_mining_browser_test.py` oraz `python survival_browser_test.py`. Testy UI potrzebują Playwright i Chromium. Test wyprawy zaczyna w nowej grze. Pozostałe skrypty sprawdzają wcześniejsze scenariusze na zapisach demonstracyjnych lub regułach wersji 0.8. Raporty starszych wydań dotyczą wskazanych w nich wersji.

## Kreator i ruch postaci

Przed wejściem do świata ustaw imię, twarz, odcień skóry, fryzurę, kolor włosów, zarost i strój. Suwak obraca model. W trybie offline ponowne wejście wczytuje poprzedni wygląd i stan osady. W LAN serwer przesyła wybór wszystkim graczom.

- Spacja uruchamia skok. Kolejny skok jest dostępny po lądowaniu. Kolizje i wyznaczanie trasy pozostają oparte na siatce terenu.
- Q przełącza kucanie. Postać porusza się wolniej, ugina kolana i obniża kamerę. Wstań przed skokiem.
- C zmienia kamerę. Widok z przodu pozwala obejrzeć postać w grze.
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
- Wybierz wolne ręce (0), kliknij materiały albo naciśnij F. Jedno w pełni rozrąbane drzewo daje 3 kłody, 3 kory, 6 patyków, 9 liści. Pniak pozostaje do odrostu (100 sekund symulacji demonstracyjnej). Ilości i czasy są do balansu.
- Drwale NPC przechodzą przez te same etapy. Surowce są przewożone do magazynu osady; po podniesieniu z ziemi nie można ich podnieść ponownie.
- Zakładka Leśnictwo pokazuje zasoby oraz aktualne stany drzew. Stan drzewa, kierunek upadku, postęp i materiały są częścią autorytatywnej symulacji LAN.
- Pień nie zadaje obrażeń i nie niszczy budynków. Cztery typy materiałów są oddzielnie widoczne i liczone, ale odbierane wspólnie z danego drzewa. W tej wersji nie mają jeszcze nowych receptur (poza kłodami, używanymi w dotychczasowych recepturach drewna).

## Zmiany graficzne
- Własny potok renderowania 3D: perspektywa, obcinanie przy kamerze, bufor głębokości, materiały proceduralne i interpolowane oświetlenie.
- Rozbudowana geometria drzew, gór i postaci, trawy, różne materiały, cienie z mapy głębokości, animowane powierzchnie wody, mgła oraz oświetlenie zgodne z zegarem gry i pogodą.
- Buforowanie fragmentów świata i odrzucanie niewidocznych fragmentów. CPU i WebGL 2 używają tych samych modeli.

## Sterowanie

**HUD survivalowy (0.10.1):** świat zajmuje całe okno; panel jest zamknięty domyślnie. Tab lub I — plecak, J — wyprawa, B — budowa, O — osada, U — uprawy, K — postać, L — las. Ponowne naciśnięcie skrótu lub Esc zamyka panel; wybór narzędzia lub elementu budowlanego wraca do gry. Podczas otwartego panelu nie są wysyłane nowe klawiaturowe komendy ruchu, lecz świat i kolejki produkcji działają dalej. W FPP pozostaje mały celownik; zniknęła przestrzenna ramka terenu. Kontekstowe opisy pojawiają się przy istotnych celach i w trybach pracy. Nieposiadane narzędzia to puste miejsca hotbara. Pełne instrukcje i wybór kamery są w menu Pomoc / Panel, C nadal przełącza kamery.

C — zmiana kamery; WASD / strzałki — ruch; PPM + przeciągnięcie — obrót kamery; rolka — zoom w widoku z przodu lub zza pleców; LPM — czynność w zasięgu, bez automatycznego chodzenia. F — interakcja w zasięgu. R — obrót elementu budowlanego. 1–6 — siekiera, kilof, łopata, motyka, grabie, wiadro. 0 — wolne ręce; Esc zamyka panel, a w świecie otwiera menu (pauza solo).

Motyką przygotuj grunt, grabiami popraw glebę, posadź nasiona z zakładki Uprawy, napełnij wiadro przy studni i podlewaj. W zakładkach Osada i Budowa zmienisz priorytety NPC i postawisz elementy budowlane. Zapis offline jest przechowywany w localStorage, jeżeli przeglądarka go zezwala. Wersja 0.6 zachowuje klucz zapisu 0.4 i migruje strukturę stanu drzewa oraz dodatkowe typy zapasów. Zapisy starsze niż 0.4 nie są importowane automatycznie.

## Multiplayer LAN
Opcjonalny Node.js 20+; nie wymaga pakietów npm. Uruchom `Serwer_LAN.bat` albo `node server.js`. Host otwiera http://localhost:8080, pozostali gracze adres IP hosta z tym samym portem. Maksymalnie 10 graczy we wspólnym świecie i jednej osadzie. Serwer demonstracyjny przechowuje stan w pamięci, bez trwałego zapisu. Nie udostępniaj go publicznie w internecie.

## Kod
`tree_physics.js` — model fizyczny drzewa i wspólna wysokość terenu; `engine.js` — reguły gry; `renderer.js` — wspólna geometria, projekcja i wybór celu; `visuals.js` — detale modeli; `native_renderer.js` — nowy potok CPU oraz WebGL 2; `client.js` — UI; `server.js` — serwer LAN. `node build.js` odtwarza oba identyczne samodzielne pliki HTML. Testy: `node --test *.test.js`. Test przeglądarkowy wymaga Pythona, Playwright i Chromium: `python forestry_browser_test.py` (w środowisku testowym Chromium jest w `/usr/bin/chromium`). Wyniki: `test-results.txt`, `browser-results.txt`, `forestry-browser-results.txt`. Zrzuty `physics-*.png` przedstawiają rzeczywisty renderer CPU.

## Ograniczenia i weryfikacja
W wersji 0.6 zaliczono 44/44 testy logiki, fizyki, serwera i części renderera. W 0.7 wynik wynosi 55/55. Deterministyczny test UI leśnictwa 0.6 zakończył się pomyślnie (rzeczywiste kliknięcia, wybór celu, fizyczne fazy upadku, rozrąbywanie i zbieranie). W 0.7 ponowiono scenariusze regresji UI rolnictwa, budowania, zapisu i leśnictwa; raporty zaktualizowano. W środowisku testowym WebGL 2 nie zwrócił kontekstu: nie zweryfikowano działania jego shaderów ani wydajności GPU. Zweryfikowano renderowanie CPU w Chromium. Przeglądarka testowa blokowała bezpośrednią nawigację `file://`; użyto zawartości identycznego HTML z emulowanym magazynem zapisu i bez połączenia z internetem. CPU jest wolniejszy; przykładowy pomiar po optymalizacji to 121–177 ms na klatkę w środowisku testowym, bez gwarancji wydajności na konkretnym komputerze. Dokładny zakres testu UI znajduje się w `browser-results.txt`.

Grafika proceduralna, nie fotorealistyczna. Animacje postaci uproszczone, brak pełnego systemu walki, trwałości narzędzi, oddzielnych osad graczy i trwałego zapisu świata LAN. Nie testowano z dziesięcioma rzeczywistymi graczami.


## Historia projektu
Kod i historyczne wersje gry: https://github.com/sliferek2-cmyk/vg2_dzikieziemie. Plik `Dzikie_Ziemie.html` w repozytorium zachowuje historię wersji 0.1–0.6; `Dzikie_Ziemie_Native.html` jest aktualnym plikiem generowanym przez `build.js`. Wersje historyczne odzyskano z istniejących plików, nie są to pierwotne commity z dat ich powstawania.

## Współpraca ChatGPT i Codex
Zasady: `AGENTS.md`. Kanał koordynacyjny: https://github.com/sliferek2-cmyk/vg2_dzikieziemie/issues/1.

## Stanowiska obróbki surowców

Po uzyskaniu surowca i zbudowaniu stanowiska podejdź, naciśnij F lub kliknij je wolną ręką. Każde stanowisko otwiera okno z rzeczywistym ekwipunkiem, recepturami, wyborem liczby partii oraz akcją Wszystko. Esc zamyka okno; rozgrywka LAN nie jest pauzowana.

| Stanowisko | Koszt budowy | Receptury |
|---|---|---|
| Stół drwala | 3 kłody + 2 kamienie | 1 kłoda → 3 deski albo 4 opału; 1 gałąź → 2 patyki + 3 liście |
| Stół kamieniarza | 3 deski + 4 kamienie | 2 kamienie → 1 blok; 1 kamień → 3 porcje żwiru; 2 kamienie → 2 płyty |
| Piec hutniczy (poziom 2) | 2 bloki + 3 gliny + 2 deski | 2 miedzi + 1 opału → 2 sztabki miedzi; 2 żelaza + 2 opału → 2 sztabki żelaza |
| Stanowisko oczyszczania wody | 3 deski + 1 blok + 2 piaski | 1 porcja z wiadra → 1 l surowej wody; 2 l surowej wody + 1 piasku + 1 opału → 2 l oczyszczonej |

Drzewo po rozrąbaniu daje 3 kłody, 3 kory i 3 gałęzie z liśćmi. Patyki i liście odzyskasz przy stole. Miedź i żelazo pochodzą z istniejących złóż wyprawy; receptury portalu nadal akceptują pierwotne surowce. Przy studni lub brzegu F otwiera ujęcie wody: napełnij posiadane wiadro (3 porcje), przelej do plecaka albo wykorzystaj dotychczasowe podlewanie. Przelewanie zużywa tę samą wodę z wiadra, nie duplikuje jej. Wszystkie nowe produkty mają masę i mogą być magazynowane.

Wartości prototypowe, obróbka natychmiastowa; czysta woda jest przedmiotem gry, nie wprowadzono pragnienia ani nowych efektów zdrowotnych. NPC nadal dostarczają surowce, bez automatycznych zleceń przetwarzania. Wymaga ponownego zbudowania pakietu desktop po integracji. Testy: node --test processing.test.js, python processing_browser_test.py.

### Kolejka produkcji
W oknie stanowiska wybierz partię (Min/Max), dodaj zlecenie, wyprodukuj maksimum lub uzupełnij do docelowego zapasu. FIFO gracza działa w czasie symulacji również po odejściu od stanowiska. Surowce są rozliczane po każdej partii; anulowanie nie zużywa pozostałych. Stół żywności obrabia ryby, mięso, liście i zboże. Połów przy brzegu, mięso z nakarmionej zagrody (F, osobny przycisk, 45 s odnowienia). Gotowanie daje istniejącą żywność. Dotychczasowe komendy natychmiastowe pozostają kompatybilne.

## Rzemiosło i potrzeby postaci — wydanie 0.10.2

Wersja stabilna integruje zatwierdzone źródła rzemiosła z PR #29, na HUD 0.10.1. Wykorzystuje istniejące modele stanowisk. 19 nowych receptur (42 łącznie): wyrabianie gliny z wodą, formowanie/suszenie/wypalanie cegieł i naczyń; oczyszczanie włókien, przędzenie, skręcanie lin i tkanie; cztery potrawy i cztery receptury konserwowania żywności. Wszystkie nowe receptury wymagają kolejki; stare polecenia natychmiastowe zachowują zgodność.

- Stół kamieniarza: 2 gliny + 1 surowa woda → 2 przygotowane gliny; 2 przygotowane gliny → 2 mokre cegły lub 1 mokre naczynie; suszenie przed wypaleniem. Piec: 2 suche cegły lub 1 suche naczynie + 1 opał → gotowy wyrób.
- Stół drwala: 4 włókna → 3 oczyszczone; 3 oczyszczone → 2 przędze; 3 przędze → 1 lina, 4 → 1 tkanina.
- Stół żywności: osobne posiłki z ryb, mięsa, roślin i mąki oraz suszona ryba/mięso, susz roślinny i suchary. Surowe ryby i mięso psują się w 90–120 s, filety/porcje w 75–90 s, potrawy w 180–240 s, konserwy w 1200–1800 s symulacji. Cały stos dziedziczy najstarszy termin; mieszanie i transfer nie odświeżają. Zepsute produkty są odpadami. Zwykła dotychczasowa żywność pozostaje trwałą racją zgodności.
- Postać: nawodnienie maleje o 0,045 punktu/s, w upale 0,09; czysta woda +35, surowa lub wiadro +20 i 45 s dolegliwości (szybszy spadek sytości). Białko, węglowodany, rośliny maleją po 0,008/s. Głęboki niedobór spowalnia produkcję; nie powoduje śmierci. W zakładce Postać można pić, jeść, usuwać odpady, specjalizować się i sprzedawać wyroby.
- Trzy specjalizacje: ceramika, włókiennictwo, kulinaria. Ukończenie 3 partii odblokowuje wybór, od 8 partii w aktywnej dziedzinie dobra jakość, od 20 doskonała. Jakość odrębna w magazynach, ceny ×1/2/3 w kramie, posiłki +0/15/30% efektu. Brak podnoszenia jakości przez ponowne przetwarzanie. Starsze receptury pozostają zgodne. Cegły, ceramika, liny i tkaniny są na tym etapie gotowymi towarami handlowymi, bez zmian budownictwa; NPC nie wykonują nowych receptur i nie mają jeszcze nowych potrzeb.
- Wszystkie wartości są prototypowe, czas liczony w sekundach symulacji, nie w czasie rzeczywistym przy wyłączonej grze. Testowy snapshot craft-survival-test r1 pozostaje w katalogu z niezależnym zapisem solo; nie importujemy jego zapisu do stabilnej gry. Starsze stabilne zapisy są migrowane, istniejące zapasy pozostają. W panelu Postać (K) są picie, jedzenie, specjalizacja i sprzedaż; na HUD widać nawodnienie. Wyroby nadal są towarami, nie materiałami budowlanymi.

## Admin / Survival — stabilne wydanie 0.10.3

Funkcje zatwierdzonego snapshotu #30 r2 działają bez instalacji MOD-a w **Graj solo**. W kreatorze wybierz Survival (domyślny) lub Admin/Test. Przycisk Tryb pozwala zmienić świat po zapisaniu bieżącego. Admin otrzymuje 1000 sztuk każdego zasobu z katalogu, komplet narzędzi, poziom odblokowujący konstrukcje, udźwig bez limitu i przycisk ręcznego uzupełniania. Koszty, kolizje, drogi, limity magazynów, fizyka i czasy produkcji pozostają rzeczywiste. Po wyborze konstrukcji gra przechodzi do TPP; kliknij ziemię albo otwórz B, aby użyć siatki wolnych pól. Komunikaty pokazują powód odmowy budowy.

Stabilny Survival zachowuje dotychczasowy klucz `dzikie-ziemie-expedition`; Admin ma osobny klucz `dzikie-ziemie-admin-test-v1`. Zapis z MOD-a nie jest importowany automatycznie. MOD-y i ich partycje pozostają niezależne, stare testowe snapshoty pozostają w katalogu. Zmiana trybu nie modyfikuje innych zapisów. Zwykłe LAN nie ma możliwości wybrania Admina, a serwer nie honoruje flags/komend nadających testowe zasoby. Ręczna, zatwierdzona integracja źródeł #30, nie automatyczna promocja eksperymentalnego snapshotu. HUD 0.10.1 pozostaje bez zmian poza kontrolkami i opisami Admin.

Wydanie 0.10.3 zachowuje wszystkie funkcje rzemiosła 0.10.2: 19 nowych receptur, jakość, specjalizacje, nawodnienie, odżywianie i świeżość. Wszystkie ich surowce i wyroby są dostępne w Admin. Uzupełnianie nie wyłącza psucia ani nie przedłuża ważności istniejących partii. Specjalizacje i praktyka pozostają rzeczywistymi mechanikami do testowania.

## Poprawka dostępności budowania 0.10.4

Pełny katalog Admina zawiera 75 widocznych stosów zasobów. W 0.10.3 nieograniczona sekcja zasobów wypychała panel budowy poza ekran nawet w 1920×1080. Sekcja ma teraz niezależne przewijanie i wysokość maks. 128 px lub 18% okna; zawartość zakładki ma własny obszar przewijania. Wybór konstrukcji zawsze przygotowuje kamerę TPP, a siatka odrzuca również cele bez dostępnej drogi. Nie zmieniono kosztów, fizyki, zapisów ani LAN. Test regresji sprawdza widoczne współrzędne, realne kliknięcia i przewijanie zamiast automatycznego przewijania niewidocznych kontrolek.

## Sterowanie i modele 3D — 0.10.6

Połączono grafikę CC0 z #39, poprawkę panelu Admin 0.10.4 i ręczne sterowanie. WASD/strzałki zlecają tylko pojedyncze sąsiednie kroki. LPM i F nie wyznaczają tras; narzędzie, zbiór, budowa, portal i stanowisko działają w dotychczasowym zasięgu (odległość Manhattan 1,01). Dalszy cel pokazuje komunikat o konieczności podejścia. Panel Wyprawa i magazyny wskazują współrzędne bez automatycznego ruchu. Stare zapisy anulują oczekujące akcje i trasy gracza, zachowując jego pozycję i ekwipunek; NPC zachowują wyszukiwanie ścieżek. Fizyczne GPU i Windows niezweryfikowane; wydanie wymaga pełnych regresji Chromium/Electron oraz poprawnego manifestu i startera.

## Drzewa z gotowych modeli — 0.10.6

W rendererze Głusza zamiast proceduralnych drzew i płaskich sylwetek w obszarze rozgrywki użyto trzech oryginalnych modeli CC0 Quaternius: Pine_4, CommonTree_5, PalmTree_1. Siatki, normalne, UV i tekstury liści osadzono w HTML; mapy kory sosny i drzewa liściastego zastąpiono mniejszymi mapami CC0 z wcześniejszego pakietu autora. Palma zachowuje oryginalne mapy. Pochodzenie, pełne identyfikatory źródeł i licencja: `vendor/LICENSE-trees.txt`. Współdzielone instancjonowane siatki obejmują korony, oryginalną nasadę i powierzchnie cięcia wszystkich drzew. Żywe drzewo ma jednolitą korę aż do gruntu, bez dodatkowego walca/pniaka. Oryginalną siatkę kory rozdziela się na płaszczyźnie cięcia, a słoje stają się widoczne dopiero po ścięciu. Kamienie mają nieregularne zaokrąglone powierzchnie z gładkimi normalnymi, a krzewy rozgałęzione pędy, modelowane spiczaste liście z teksturą i drobne owoce. Tylko daleki las dekoracyjny pozostaje uproszczony. Drzewo podąża za G.treePose podczas ścinki i upadku, pniak i surowce pozostają w istniejącym systemie; CPU i natywny WebGL nadal działają jak wcześniej. Nie dodano nowego silnika ani pobierania w czasie gry.

Zatwierdzony zakres PR #27 trafia bezpośrednio do głównej aplikacji. Bez instalacji osobnego MOD-u, importowania zapisów czy dodatkowych pobrań modeli w czasie gry. Zachowano HUD, rzemiosło i Admin/Survival. Fizyczne GPU i Windows pozostają do sprawdzenia; CPU i WebGL są alternatywnymi trybami renderowania.


## Interfejs 0.11.0

W aplikacji otwórz **Ustawienia** lub **Zapisy gry**. W trakcie gry użyj **Menu · Esc**. Esc najpierw zamyka otwarty panel lub zwalnia kursor. W solo menu zatrzymuje świat. Sesja LAN trwa dalej i nie korzysta z lokalnych zapisów.

- **Zapisz** aktualizuje bieżący świat. W **Zapisach gry** możesz zachować trzy osobne kopie dla każdego trybu solo. Wczytanie kopii przywraca postać i świat. Następny autozapis lub wyjście aktualizuje bieżący świat. Nadpisanie i usunięcie kopii wymaga potwierdzenia.
- **Ogólne** obejmują częstotliwość autozapisu, kamerę początkową, minimapę, podpowiedzi i pauzę po opuszczeniu okna. **Grafika** zmienia jasność, kontrast, limit klatek i renderer. Wybór renderera działa przy kolejnym wejściu z menu głównego.
- **Dźwięk** steruje wiatrem, sygnałami interfejsu i akcji oraz głośnością główną. **Sterowanie** obsługuje czułość myszy, odwrócenie osi Y i przypisywanie liter. Pozostałe skróty są stałe. Podpowiedzi w starszych panelach opisują domyślne klawisze.
- **Zgłoś błąd** zapisuje wersję gry, czas, kategorię, opis oraz opcjonalne kroki w pliku TXT w systemowym folderze `Dokumenty/Dzikie Ziemie/raport błędów`. Przycisk **Otwórz folder** prowadzi do raportów. Gra nie przesyła ich na GitHub. Samodzielny HTML oferuje pobranie TXT bez dostępu do folderów aplikacji.

Do testu okna uruchom Electron z argumentami `desktop/field_smoke.cjs <ścieżka-do-rozpakowanego-resources/app>`. Test używa osobnego profilu i katalogu dokumentów.


Wydanie 0.11.0 łączy #47 z opublikowaną 0.10.6 (#43), w tym pojedyncze kroki WASD, akcje tylko w zasięgu, modele drzew CC0 oraz istniejące zapisy. Bez profilu Ultra z #48 i bez zmian modelu człowieka. Fizyczny GPU i Windows wymagają osobnej próby.

## Budowa i przyroda • 0.11.2

W panelu **B** wybierz element, zamknij panel i wskaż teren. Zielony model pozwala budować. Czerwony sygnalizuje blokadę, a podpowiedź wskazuje przyczynę. Podejdź do pola klawiszami WASD. **R** obraca ściany, mur, drzwi i płot, **LPM** stawia element, a **0** anuluje wybór. W trybie Admin/Test można również wskazać pole na siatce. Podgląd w Three.js jest półprzezroczysty. Pozostałe renderery używają barwionego modelu.

W lesie wypatruj zajęcy i kwiatów, na pustyni jaszczurek i kwitnących kaktusów, a w dżungli motyli i tropikalnych liści. To dekoracje reagujące na zajęcie terenu. Nie są przedmiotami do zebrania ani zwierzętami hodowlanymi. Ich położenie zależy od współrzędnych i czasu świata. Testy są w nature.test.js i nature_browser_test.py.

[Widok budowy w grze](nature-preview.png). Dotychczasowe zapisy Survival i Admin/Test pozostają w oddzielnych miejscach.
