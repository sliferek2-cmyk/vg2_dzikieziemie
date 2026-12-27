# Dziesięć biomów Doliny

Wybierz tryb solo i 3-Dolina-1km.bat. Mapa (M) przedstawia rzeźbę terenu bez podziału na sektory. Turkusowa kropka pokazuje gracza, kreska wskazuje kierunek patrzenia. Północ jest u góry. Podczas podróży odkrywasz obszar w promieniu ok. 90 m. LPM ustawia cel, strzałki przesuwają wskaźnik, Enter zatwierdza, Del usuwa cel. Współrzędne w tabeli to metry na północ (+X) i wschód (+Y) od startu.

| Nr | Biom | Poziomy | N | E | Przeciwnik środkowego patrolu |
|---|---|---|---|---|---|
| 1 | Kwietne Łąki | 1–15 | 51 | 51 | Bagnik |
| 2 | Sosnowa Knieja | 15–20 | −135 | 51 | Krwawy ogar |
| 3 | Złota Brzezina | 20–25 | 225 | 442 | Złotorożec |
| 4 | Miedziany Step | 25–30 | 225 | 51 | Gniew pustkowi |
| 5 | Wierzbowe Moczary | 30–35 | 405 | 380 | Zarodnik |
| 6 | Rubinowy Sad | 35–40 | −135 | 231 | Jeleń wisielców |
| 7 | Szronowy Bór | 40–45 | −315 | −278 | Szronopysk |
| 8 | Błękitne Iglice | 45–50 | 225 | −129 | Lodowy tkacz |
| 9 | Cierniowe Uroczysko | 50–55 | −135 | −340 | Cierniowy kolos |
| 10 | Popielisko | 55–60 | 405 | −309 | Pies pogorzelisk |

W każdej strefie dziewięć patroli rozpoczyna wędrówkę z punktów rozstawionych co 20 m w siatce 3 × 3. Grupy 1–3 stworzeń wędrują w dzień i w nocy. Początkowo w strefie żyje 18 stworzeń. Odrodzenie po 100, 113 lub 126 sekundach przywraca poziom danego osobnika. Poza tymi strefami działają również dotychczasowe watahy. Ich trudność zależy od położenia legowiska. Przeciwnicy mogą przemieszczać się poza granice terytorium.

Poziom jest stały dla danego miejsca w grupie. Bazowe statystyki zależą od gatunku. Maksymalne zdrowie mnożymy przez 0,68 + 0,022 × poziom, obrażenia przez 0,72 + 0,016 × poziom, a obrażenia przez blok przez 0,8 + 0,012 × poziom. Arena zachowuje własny balans. Roślinność dodatkowa jest dekoracyjna. Zbiór i ścinka działają w istniejących punktach.

## Testy

Test hunting_test.cpp sprawdza gęstość, pełny zakres poziomów, działanie patroli w dzień i w nocy, odrodzenie oraz wzrost statystyk. W czystej paczce Win64 uruchom SurvivalStarter.exe z parametrami
`/Game/Maps/SurvivalMap -Dolina1000 -DZCheck -DZBiomeTour -UseFixedTimeStep -FPS=25 -dx11 -RenderOffscreen -windowed -ResX=1280 -ResY=720 -nosound -unattended`.

Kamera rejestruje po 80 klatek każdego środkowego patrolu. Każde ujęcie zaczyna się od nowej symulacji o tej samej porze dnia i renderuje tylko obserwowaną grupę. Ruch i poziomy pochodzą z symulacji gry. Zapis klatek w Saved/Biomes.

## Zasoby regionalne • 160 stanowisk

W Dolinie w trybie solo działa 16 stanowisk na biom. Pierwsze osiem zachowuje poprzednie współrzędne, osiem dodatkowych tworzy wewnętrzny pierścień. U zbiera surowiec w odległości do 2,5 m przy wolnej linii widzenia. Stanowisko wraca po 120 sekundach. Szansa na bonus wynosi 25% przy każdym zbiorze.

Po pokonaniu gatunku wymienionego w tabeli środkowych patroli w jego własnym biomie zdobędziesz 1–2 sztuki podstawowego materiału. Dodatkowo masz 25% szans na 1–2 sztuki rzadkiego składnika i niezależnie 5% na jedną ozdobę. Gracz i stworzenie muszą być na właściwym terytorium w chwili śmierci. Pozostałe gatunki zachowują poprzednie losowanie regionalne. Materiały trafiają do sakwy, a wytworzona broń do plecaka. M otwiera mapę, F warsztat, strzałki wybierają recepturę i biom, Enter tworzy przedmiot.

Zapisy z czasem odnowy dodatkowych stanowisk korzystają z wersji 16. Przed powrotem do starszej gry zachowaj osobną kopię zapisu. Starsze zapisy zachowują poprzednie liczniki. Wariant solo.

### Powtarzanie testu w Win64

Na oddzielnym profilu testowym uruchom SurvivalStarter.exe z parametrami:

`/Game/Maps/SurvivalMap -Dolina1000 -DZCheck -DZBiomeTour -DZSupplyQA -dx11 -UseFixedTimeStep -fps=30 -benchmark -benchmarkseconds=55`

Test przenosi kapsułę postaci do bezpiecznego miejsca w pobliżu stanowiska, sprawdza grunt i kolizje, wywołuje GatherLocal i sprawdza wzrost stanu sakwy. W razie potrzeby przyspiesza licznik odnowy. Tworzy aktorów z centralnego patrolu, wywołuje HitMonster ze zwiększonymi obrażeniami i zapisuje zmianę stanu materiałów. Wywołuje MakeRegional i potwierdza w plecaku każdą broń i łuk, po czym usuwa produkt testowy, aby zwolnić miejsce. Nie sprawdza trasy pieszej pomiędzy biomami, pełnej walki ani rozgrywki LAN.

## Sakwa biomu i szanse na łup

Na mapie **M** wskaż odkryte miejsce i przytrzymaj **lewy Shift**. Sakwa pokazuje stan zbiorów, szanse i punkty zbioru wybranego biomu. Poza granicą lasu lub polany mapa podpowiada najbliższy biom, ale łupy regionalne wymagają wejścia na jego teren.

W każdym biomie znajdziesz 16 stanowisk z dwoma złotymi pędami. Osiem daje pierwszy surowiec, osiem drugi. Podejdź na 2,5 m i naciśnij **U**. Otrzymasz jedną sztukę surowca danego stanowiska i masz 25% szans na dodatkową sztukę bonusu. Odrost trwa 120 sekund gry.

Gatunek środkowego patrolu daje zawsze 1–2 sztuki materiału A, niezależnie 25% szans na 1–2 sztuki materiału B oraz 5% na przedmiot. Za inne gatunki przysługuje jedno losowanie. Gracz, potwór i biom macierzysty jego watahy muszą się zgadzać. Z pozostałych gatunków możesz otrzymać jeden materiał (50% lub 25%), jeden rzadki przedmiot (5%) albo nic (20%). Poza biomami pozostają dotychczasowe nagrody. Podstawowe zasoby budowlane i zapasy na mapie są odrębne od tych pul.

| Biom | Stanowisko A | Stanowisko B | Bonus 25% | Materiał A | Materiał B | Przedmiot 5% |
|---|---|---|---|---|---|---|
| Kwietne Łąki | Łąkowy len | Miodunka polna | Pyłek świtu | Skóra bagnika | Mleczny pazur | Wisiorek rosy |
| Sosnowa Knieja | Sosnowe łyko | Szyszka smolna | Balsam kniei | Skóra ogara | Krwawy kieł | Gwizdek tropiciela |
| Złota Brzezina | Kora złotobrzozy | Złoty sok | Brzozowy bursztyn | Skóra złotorożca | Pozłacane poroże | Brosza Brzeziny |
| Miedziany Step | Stepowa ostnica | Malachit stepu | Miedziana róża | Ścięgno pustkowi | Róg burzy | Spinka wędrowca |
| Wierzbowe Moczary | Bagienny tatarak | Torf wierzbowy | Świetlisty zarodnik | Błona bagniska | Jad moczarów | Latarnia topielca |
| Rubinowy Sad | Rubinowe jabłko | Kora karminowa | Nektar sadu | Zamsz wisielca | Karmazynowy róg | Sygnet sadownika |
| Szronowy Bór | Igły szronojodły | Śnieżny mech | Żywica mrozu | Futro szronopyska | Lodowy kieł | Klamra zamieci |
| Błękitne Iglice | Błękitny kwarc | Lazurowy porost | Pryzmat iglic | Nić tkacza | Kryształowa łuska | Soczewka iglic |
| Cierniowe Uroczysko | Cierniopęd | Fioletowy oset | Sok cierniowca | Płyta kolosa | Serce cierni | Korona Uroczyska |
| Popielisko | Popielny wrzos | Czarny pumeks | Żarokwiat | Osmalona skóra | Obsydianowy kieł | Pieczęć pogorzelisk |

Sakwa to osobny zbiór bez obciążenia plecaka. F5 zapisuje zawartość, odrost i odsłonięty teren. F6 w kreatorze przywraca grę. Starsze zapisy zachowują zawartość sakwy, jeśli ją miały. Odkrywanie terenu zaczyna się przy wczytanej postaci. Zapis z odkrytą mapą wymaga wersji 11 formatu zapisu.

## Warsztat w Dolinie

Wciśnij M, potem F. Lewo i prawo wybierają biom. Góra i dół lub kliknięcie wybierają przepis. Enter lub przycisk wytwarza jedną sztukę. F wraca do mapy. Przy składniku wyświetlamy „masz / koszt”. Znak + oznacza komplet składników. Możesz wytwarzać w dowolnym miejscu, wyłącznie ze składników wybranego biomu. Gdy zabraknie miejsca albo składnika, zasoby zostają w sakwie. Wynik trafia do zwykłego plecaka i podlega normalnym regułom wyposażenia oraz zużycia.

W poniższych przepisach A i B, bonus oraz materiały 50% i 25% pochodzą z tabeli powyżej. Procent określa źródło składnika. Sam wyrób jest pewny.

* Broń zużywa 2 A, 1 B i 1 materiał A.
* Pancerz zużywa 1 A, 2 B i po 1 materiale A i B.
* Przedmiot zużywa po 1 A, B i bonusie.
* Receptura reliktowa zużywa po 2 A i B oraz po 1 bonusie, materiale 25% i przedmiocie 5%.

| Biom | Broń | Pancerz | Przedmiot | Z reliktu |
|---|---|---|---|---|
| Kwietne Łąki | Nóż | Kaftan 1/3 | Lina | Kaftan 3/3 |
| Sosnowa Knieja | Drewniany miecz | Kaftan 1/3 | Kilof | Łuk |
| Złota Brzezina | Łuk | Kaftan 2/3 | Siekiera | Brąz 3/3 |
| Miedziany Step | Proca | Brąz 2/3 | Łopata | Topór bojowy |
| Wierzbowe Moczary | Włócznia | Kaftan 3/3 | Pochodnia | Kirys 3/3 |
| Rubinowy Sad | Kostur | Brąz 1/3 | Motyka | Kaftan 3/3 |
| Szronowy Bór | Topór bojowy | Kirys 2/3 | Młot | Kirys 3/3 |
| Błękitne Iglice | Włócznia | Kirys 3/3 | Kaptur | Łuk |
| Cierniowe Uroczysko | Buława | Brąz 3/3 | Tarcza | Kirys 3/3 |
| Popielisko | Topór bojowy | Kirys 3/3 | Rękawice | Brąz 3/3 |

## Zestawy biomów

W warsztacie wybierz piąty lub szósty przepis. Broń zużywa 3 sztuki A, 2 B, 1 bonus, 2 materiały z puli A i 1 z puli B. Na zbroję potrzeba odpowiednio 2, 3, 2, 3 i 1 sztuki. Wszystkie składniki muszą pochodzić z wybranego biomu.

Premia zwiększa obrażenia ciosu przed obroną potwora, kiedy aktywna broń i założona zbroja pochodzą z tego samego biomu. Mieszane zestawy zachowują bazowe statystyki. Zbroja redukuje obrażenia od trafień potworów bez zużywania płyt. Koszt ciosu spada o 0,5 pkt energii na każdy stopień, od 17 do 12,5.

| Biom | Broń | Obrażenia | Zbroja | Redukcja | Premia kompletu |
|---|---|---:|---|---:|---:|
| Kwietne Łąki | Ostrze lilii | 24 | Kirys płatków | 8% | +5% |
| Sosnowa Knieja | Topór kniei | 28 | Pancerz kory | 11% | +7% |
| Złota Brzezina | Złota pika | 32 | Złota łuska | 14% | +9% |
| Miedziany Step | Młot stepu | 36 | Miedziany kirys | 17% | +11% |
| Wierzbowe Moczary | Sierp moczarów | 40 | Kaftan trzcin | 20% | +13% |
| Rubinowy Sad | Rubinowy rapier | 44 | Rubinowa zbroja | 23% | +15% |
| Szronowy Bór | Topór szronu | 48 | Kirys szronu | 26% | +17% |
| Błękitne Iglice | Trójząb iglic | 52 | Pancerz iglic | 29% | +19% |
| Cierniowe Uroczysko | Buława cierni | 56 | Zbroja cierni | 32% | +21% |
| Popielisko | Głownia żaru | 60 | Płyta popiołu | 35% | +23% |

## Zestawy łucznicze

Siódma receptura w każdym biomie daje jeden komplet. Potrzeba 3 sztuk surowca A, 3 B, 2 bonusów ze zbioru, 2 materiałów z puli A i 1 z puli B. Wybierz łuk w jednym z dwóch miejsc na broń. Kołczan i strzały dopasują się automatycznie. Kołczan widać w widoku zza pleców (F10), a każdy strzał zużywa jedną gałąź.

| Biom | Łuk | Obrażenia bazowe | Pełny naciąg | Prędkość przy pełnym naciągu | Przerwa po strzale | Energia |
|---|---|---:|---:|---:|---:|---:|
| Kwietne Łąki | Łuk lilii | 56 | +5% | 44 m/s | 0,50 s | 17 |
| Sosnowa Knieja | Łuk kniei | 59 | +7% | 46 m/s | 0,48 s | 16,5 |
| Złota Brzezina | Łuk słońca | 62 | +9% | 48 m/s | 0,46 s | 16 |
| Miedziany Step | Łuk stepu | 65 | +11% | 50 m/s | 0,44 s | 15,5 |
| Wierzbowe Moczary | Łuk trzcin | 68 | +13% | 52 m/s | 0,42 s | 15 |
| Rubinowy Sad | Łuk rubinowy | 71 | +15% | 54 m/s | 0,40 s | 14,5 |
| Szronowy Bór | Łuk szronu | 74 | +17% | 56 m/s | 0,38 s | 14 |
| Błękitne Iglice | Łuk iglic | 77 | +19% | 58 m/s | 0,36 s | 13,5 |
| Cierniowe Uroczysko | Łuk cierni | 80 | +21% | 60 m/s | 0,34 s | 13 |
| Popielisko | Łuk żaru | 83 | +23% | 62 m/s | 0,32 s | 12,5 |

Premia działa po pełnym naciągnięciu cięciwy przez 1,1 s. Przerwa po strzale określa czas do rozpoczęcia kolejnego naciągu. Trafienia zadające obrażenia pozostawiają strzały w ciele żywego potwora do jego śmierci. Dotyczy to również łuku myśliwskiego Leśnik.

## Trafienia strzałami

Każdy łuk, również Leśnik, korzysta z miejsca trafienia na poruszającym się modelu. Głowa daje 75% dodatkowych obrażeń przed redukcją przez pancerz. Przy pełnym naciągu premia łuku działa przed mnożnikiem za głowę. Tułów otrzymuje zwykłe obrażenia.

Trafienie w nogę spowalnia przeciwnika o 40% na 6 sekund. Ranny skraca krok po trafionej stronie. Trafienie w rękę osłabia bezpośrednie obrażenia jego ciosów o 25% na 5 sekund. Oba efekty mogą działać naraz. Kolejne trafienie w daną strefę odnawia czas działania, a w przypadku nóg również zmienia stronę utykania. Ześlizgnięcie się strzały po obszarze kolizji bez trafienia w model nie daje premii ani urazu.
