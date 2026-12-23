# Dolina • ekosystem potworów

W samodzielnej grze z -Dolina1000 populacja rusza po zakończeniu kreatora. Arena -DuelArena i próby -DZCheck pozostają odizolowane. W okolicy startowej szukaj dwóch kamiennych kręgów w dodatniej ćwiartce układu Doliny (X 26,6 m i 63,4 m, Y 51 m). W pierwszym mieszkają dwie Sierpnice, w drugim trzy Krwawe ogary.

## Reguły symulacji

- 15 rejonów po dwa stada i 10 rejonów po trzy. Wpisy 05–64 mają po jednym legowisku. Na starcie żyje 145 osobników w 60 stadach.
- Model pracuje w stałych krokach po 100 ms. Zegar klimatu zmienia aktywność o 19 i 6. Przy braku kontrolera klimatu przyjęto południe.
- Zasięg obrony wynosi 22 m dla pierwotnych stad i 18–28 m dla nowych. Śpiące stado broni promienia 14,5 m. Pościg ograniczono do 49,5 m od środka legowiska. Głód pobudza polowanie, a udane zabicie ofiary go zmniejsza.
- Pierwszy dostępny osobnik wybiera cel dla stada. Pozostałe zachodzą go z boków. Ostrzeżenie blokuje kierunek ciosu. Obrażenia korzystają z właściwości bestiariusza. Ranny poniżej 19% HP wycofuje się i w legowisku odzyskuje 6 HP/s. Powrót zabitego osobnika następuje po 100–126 s.
- Pojawianie pełnego modelu poniżej 47 m, usuwanie powyżej 52 m. Do walki z graczem mogą dołączyć widoczni towarzysze z tego samego legowiska. Zgon w walce między gatunkami nie przyznaje graczowi złota.
- Symulacja między stadami wykorzystuje współrzędne poziome i prosty rozstaw. Nie ma wyszukiwania drogi wokół budowli ani pełnych kolizji z przeszkodami. Widoczne modele korzystają z wysokości Doliny. Populacja nie jest zapisywana przy wyjściu.
- Integrację z UE należy sprawdzić w Win64. Film demonstracyjny używa lokalnego kodu populacji, siatek DZB i osobnej scenerii testowej. Przejście od zmierzchu do nocy i świtu jest przyspieszone.

## Test przenośny

Z katalogu SurvivalStarter wykonaj `g++ -std=c++17 -O2 -ISource/SurvivalStarter tests/portable/ecology_test.cpp -o eco && ./eco`. Test odtwarza 400 kroków scenariusza startowego i bada kolejnych 6000 kroków.

[Osobny katalog nowych szkieletów GLB](Art/CreatureRigs.md) dokumentuje źródła i oryginalne klipy. Nie zastępuje jeszcze animowanych modeli DZB. Pliki można sprawdzić lokalnie poleceniem `python Art/CheckCreatureRigs.py folder_z_glb` z zainstalowanym NumPy.

## Nowe legowiska

Współrzędne w metrach względem początku Doliny. W każdym rejonie z trzema stadami priorytet ma obrona terytorium, potem pościg za bliskim lub osłabionym rywalem.

| Nr | Gatunek | X | Y | Liczba | Obrona | Aktywność | Sąsiedzi |
|---|---|---:|---:|---:|---:|---|---|
| 55 | Muchomór żałobny | 225 | 82 | 2 | 21 m | noc | Szklany pielgrzym i Książę ćm |
| 56 | Wampir głębin | 405 | 20 | 3 | 19 m | noc | Strażniczka popiołu i Puszczyk z mokradeł |
| 57 | Żywa twierdza | -315 | 262 | 1 | 27 m | dzień | Siewca zarazy i Gniew pustkowi |
| 58 | Dzikopysk | -135 | 200 | 2 | 24 m | dzień | Skórnik i Czerwony opat |
| 59 | Dzwonnik pustki | 45 | 262 | 2 | 20 m | noc | Tryk grobowy i Święty bez twarzy |
| 60 | Młotogłów | 225 | 200 | 1 | 26 m | dzień | Baszta kości i Dąb męczenników |
| 61 | Wierzbowy ojciec | 405 | 262 | 2 | 25 m | dzień | Trędowaty olbrzym i Zimnica |
| 62 | Krab katowski | -315 | 380 | 3 | 18 m | noc | Upadły kantor i Nocny rozpruwacz |
| 63 | Ćma katedralna | -135 | 442 | 3 | 22 m | noc | Taran bagien i Ikona kości |
| 64 | Relikwiarz śmierci | 45 | 380 | 1 | 28 m | noc | Rozjuszony cierń i Żniwiarz |

## Strona ataku

Wszystkie wpisy wybierają łapę na początku zamachu. Każdy gatunek ma własne prawdopodobieństwo rozpoczęcia ataku lewą stroną (35–63%). Po dwóch takich samych otwarciach trzecie musi być przeciwne. Drugi cios serii uderza z przeciwnej strony. Sektor trafienia odchyla się o 8° ku atakującej łapie. Wysoki i niski zamach zmieniają tor ręki u dwunożnych potworów. Wysokość nie zmienia reguł blokowania.

Testy przenośne obejmują 900 dodatkowych kroków symulacji wszystkich nowych stad. Test locomotion_test.cpp sprawdza wybór łapy, zmianę strony, geometrię zamachu i ruch 64 wpisów.

## Współpraca w walce między stadami

Prowadzący zbliża się do celu od przodu. Pozostali zajmują lewe i prawe skrzydło względem początkowego kierunku pościgu. Strony są stałe do zmiany ofiary albo prowadzącego. Boczne odsunięcie wynosi maksymalnie 3,5 m i maleje w pobliżu ofiary. Przy wyborze celu aktualna ofiara otrzymuje przewagę 1,6 m w ocenie odległości, co ogranicza przeskakiwanie między mijającymi się rywalami.

- W grupie wieloosobowej jeden osobnik rozpoczyna nową serię na krok decyzji. Następna seria stada może ruszyć najwcześniej po pięciu krokach, czyli 0,5 s. Zmiana łapy wewnątrz dwuciosu zachowuje dotychczasowe tempo. Zamachy różnych osobników mogą na siebie zachodzić.
- Przy wyborze następnego atakującego pierwszeństwo ma gotowy do uderzenia sąsiad poprzedniego napastnika. Zmiana celu przerywa zamach, a trwająca przerwa po wykonanym ciosie nadal obowiązuje.
- Prowadzenie przejmuje dostępny członek stada, jeżeli prowadzący zginie, odpoczywa, walczy z graczem lub ma mniej niż 19% HP. Ręcznie przywołany przeciwnik walczy sam.
- Widoczny na filmie pościg można odtworzyć po World::seed() przy godzinie 22. W kroku 120 osobnik 171 ma 13 HP. W kroku 121 osobnik 172 przejmuje prowadzenie, a w kroku 122 osobnik 173 rozpoczyna zamach. Numery osobników oznaczają indeksy symulacji liczone od zera.

## Gracz przeciwko stadu

W rozgrywce jednoosobowej Doliny przy pierwszym kontakcie dołącza maksymalnie dwóch widocznych członków tego samego stada w odległości do 18 m od gracza. Osobniki w trakcie polowania na inny gatunek, ranne poniżej 19% HP i odpoczywające pozostają poza starciem. Pozostałe stada nadal wykonują swoje zadania w symulacji.

W danej chwili tylko jeden napastnik może rozpoczynać atak. Potwór ma do 1,6 s na podejście po wybraniu w odległości do 3,9 m. Po zakończeniu serii obowiązuje co najmniej 0,55 s odstępu przed przekazaniem kolejki, gdy pozostało kilku napastników. Kolejność zależy od dystansu, widoczności i czasu oczekiwania. Skrzydłowi próbują obejść gracza. Przeszkody mogą utrudnić ruch, pełnego wyszukiwania drogi wokół budowli wciąż brakuje.

Pasek zdrowia dotyczy celu blisko celownika. Drugi wiersz podaje kierunek nadchodzącego ciosu względem kamery, nawet jeśli atakuje inny osobnik. Strzała rozlicza kontakt z pierwszym trafionym członkiem grupy. Tarcza i wytrzymałość są wspólne dla kolejnych bloków. Pojedyncze zabójstwo nie kończy trwającej walki z resztą stada. Po oddaleniu o ponad 45 m ocalały osobnik wraca do symulacji ze swoim aktualnym zdrowiem.

### Próba w UE

Podejdź do aktywnego trzyosobowego stada poza areną. Porównaj zmianę celu po obrocie kamery z kierunkiem ostrzeżenia. Sprawdź strzał przechwycony przez skrzydłowego, wycofanie za ścianę, pokonanie pierwszego przeciwnika i ucieczkę od pozostałych. Przy ponownym spotkaniu sprawdź stan HP i brak duplikatów. Test pack_duel_test.cpp sprawdza przenośne reguły sterowania, bez kolizji silnika.
