# Game Design Document — autorski survival RPG

**Wersja:** 0.2 • **Status:** projekt koncepcyjny, przed implementacją

Dokument roboczy. „Wymaganie” oznacza element wynikający z dotychczasowej wizji gracza-projektanta. „Propozycja” oznacza rozwiązanie do zatwierdzenia lub przetestowania. Wartości liczbowe są przykładami do balansu, a nie uzgodnionymi parametrami. Nazwa i uniwersum pozostają otwarte. Nie kopiujemy zasobów, postaci ani świata Conan Exiles lub Valheim.

## 1. Kierunek produktu

### Wymagania

| ID | Wymaganie |
|---|---|
| W-01 | Realistyczna oprawa graficzna zbliżona stylistycznie do Conan Exiles; własne uniwersum. |
| W-02 | Otwarty świat dla 4–10 graczy w jednej sesji/instancji. |
| W-03 | Swobodne budowanie bazy od pojedynczych elementów, bez obowiązkowych gotowych projektów budynków, na wzór swobody Valheim. |
| W-04 | Rolnictwo zależne od pogody i środowiska, w tym pustyni, lasu i dżungli. |
| W-05 | Każdy schwytany i pozyskany do osady NPC może uczyć się zbierania surowców, uprawy, obsługi stanowisk i hodowli zwierząt. |
| W-06 | Poziom ogólny odblokowuje dostęp do zaawansowanego wyposażenia i receptur; sprawność postaci wynika przede wszystkim z wyuczonych umiejętności. |
| W-07 | Talenty pasywne poprawiają wyspecjalizowaną działalność bez destabilizacji pozostałych systemów. |
| W-08 | Surowce wyższej jakości mają odpowiednio wyższą wartość; talent rolniczy nie modyfikuje bezpośrednio ceny sprzedaży. |
| W-09 | Osada i jej mieszkańcy funkcjonują autonomicznie, zamiast pozostawać nieruchomo przy stanowiskach. |

### Propozycja filarów

- Survival i eksploracja jako punkt wyjścia, nie obowiązkowa ciągła praca ręczna.
- Rozwój od obozowiska do autonomicznej osady, z możliwością pozostania samotnym specjalistą.
- Umiejętności, specjalizacja i jakość wytwarzanych dóbr zamiast automatycznej eskalacji statystyk wraz z poziomem.
- Jeden powiązany łańcuch gospodarczy: środowisko → pozyskanie → magazyn → produkcja → konsumpcja lub handel.
- NPC podlegają tym samym podstawowym regułom świata co gracz, z uproszczonym modelem symulacji poza zasięgiem graczy.

## 2. Budowanie modułowe

**Wymaganie W-03:** gracz sam projektuje kształt i układ konstrukcji. Nie wybiera gotowej farmy, domu czy twierdzy z menu jako kompletnego obowiązkowego obiektu.

**Propozycja:** fundamenty, belki, słupy, ściany, podłogi, dachy, schody, drzwi, okna, ogrodzenia, wyposażenie, elementy infrastruktury rolniczej i warsztaty. Opcjonalne przyciąganie do punktów montażowych, obracanie, podgląd kolizji i kosztu. Konstrukcje mogą zależeć od podparcia, materiału i stanu technicznego; nie ustalono jeszcze dokładnych zasad zawalenia.

Budynki zyskują funkcję dzięki elementom wyposażenia lub strefom wyznaczanym przez gracza (sypialnia, magazyn, pole, pastwisko, warsztat). Nie narzucamy ich kształtu. NPC korzystają z faktycznych wejść i dostępnych stanowisk. Nieosiągalne miejsce generuje komunikat diagnostyczny, a nie niewidzialny transport zasobów.

Przykład: gracz buduje stodołę, stawia skrzynie i wyznacza strefę przechowywania zboża. NPC może przynieść plony, jeśli istnieją dostępna droga, miejsce w magazynie oraz uprawnienia.

## 3. Rolnictwo i środowisko

**Wymaganie W-04:** biome i pogoda mają realny wpływ na rośliny. Biome określa typowe warunki, ale nie jest jedynym kryterium wzrostu.

### Model proponowany

- Środowisko: temperatura, opady, nasłonecznienie, wilgotność gleby i żyzność; warunki zmieniają się w czasie. Pory roku, choroby i szkodniki są rozszerzeniami do rozważenia.
- Roślina: zakres optymalny i tolerowany dla kluczowych warunków, zapotrzebowanie na wodę, czas wzrostu, potencjalny plon i jakość.
- Pole: gatunek, etap wzrostu, lokalna gleba, nawodnienie, stan rośliny, historia stresu środowiskowego, uprawnienia osady.
- Interwencje: nawadnianie, nawożenie, dobór miejsca, cień i drenaż. Infrastruktura modyfikuje konkretne warunki, nie wyłącza modelu środowiska.
- Wynik zbioru: liczba produktów i jakość. Słaby wzrost może opóźniać zbiór, redukować plon, pogarszać jakość lub powodować obumarcie przy długotrwałym stresie.

| Biome | Typowe wyzwanie | Przykładowa adaptacja |
|---|---|---|
| Pustynia | Wysoka temperatura, niedobór wody | Nawadnianie, uprawy odporne na suszę, zacienienie |
| Las | Zmienne nasłonecznienie, konkurencja o przestrzeń | Pola na polanach, dobór odmian, poprawa gleby |
| Dżungla | Obfite opady, wysoka wilgotność, cień | Drenaż, odpowiednie odmiany, przerzedzanie roślinności |

Biome nie blokuje automatycznie wszystkich obcych roślin. Ograniczenia zależą od gatunku oraz dostępnych środków technicznych. Nie każda roślina musi być możliwa do efektywnej uprawy wszędzie.

Wstępny model jakości: potencjał odmiany + warunki wzrostu + pielęgnacja i umiejętność wykonawcy; ograniczenia biologiczne oraz limit jakości. Wpływ talentów stosujemy raz i w zdefiniowanym miejscu obliczeń, aby uniknąć niekontrolowanego mnożenia premii. Dokładna funkcja i współczynniki będą wynikać z testów balansu.

## 4. Autonomiczni mieszkańcy

**Wymagania W-05, W-09:** pozyskany NPC nie jest wyłącznie nieruchomym bonusem do stanowiska. Każdy może wykonywać różne zawody po spełnieniu ich wymagań. Wrodzone predyspozycje i wcześniejsze doświadczenie mogą różnicować efektywność, ale nie zamykają innych profesji.

### Dane mieszkańca (propozycja)

- Tożsamość, przynależność do osady, stan zdrowia i podstawowe potrzeby.
- Umiejętności: m.in. rolnictwo, górnictwo, zbieractwo, hodowla, rzemiosło, transport i walka; każda z osobnym postępem.
- Predyspozycje, ewentualne cechy osobowości, preferencje i zaufanie/lojalność. Szczegóły pozyskiwania oraz relacji z NPC pozostają otwarte.
- Priorytety pracy, uprawnione strefy, zmiana robocza, dostępne narzędzia, bieżące zadanie i jego stan.

### System pracy

1. Osada wystawia zadania z zapotrzebowania magazynów, pól, zwierząt i zamówień produkcyjnych.
2. NPC wybiera dostępne zadanie z uwzględnieniem priorytetu, umiejętności, potrzeb, wyposażenia, odległości i bezpieczeństwa.
3. System rezerwuje cel, wymagane surowce lub stanowisko, aby kilku mieszkańców nie wykonało tej samej pracy.
4. NPC dociera do celu, wykonuje pracę, zużywa rzeczywiste zasoby/narzędzia i tworzy wynik.
5. NPC odkłada lub dostarcza produkty, zwalnia rezerwację i aktualizuje postęp umiejętności. Jeśli zadanie staje się niewykonalne, zgłasza powód, zwalnia zasoby i wybiera inne działanie.

Przykładowe zadania: zbiór drewna i rudy z wyznaczonego obszaru, podlewanie i zbiory, transport zboża, karmienie zwierząt, dostawa składników do warsztatu, praca przy stanowisku, jedzenie, odpoczynek, reakcja na zagrożenie. Nie zakładamy jeszcze obowiązkowego systemu wynagrodzeń, buntów ani pełnych relacji społecznych.

### Zarządzanie przez gracza

Proponowane narzędzia: priorytety zawodów, zakres terenu pracy, limity zapasów, kolejki produkcji i strefy dostaw. Gracz może wybrać „utrzymuj 100 sztuk drewna” zamiast ręcznie zlecać każdą czynność. Braki narzędzi, pojemności, drogi, wody lub materiałów muszą być widoczne w panelu osady.

### Zasoby i hodowla

Zbieractwo konsumuje rzeczywiste zasoby terenu zgodnie z regułami regeneracji; osada nie tworzy surowców bez źródła. Hodowla proponowana: karmienie, pojenie, schronienie, zdrowie, produkty i rozmnażanie. Zwierzęta i plony nie generują produktów w nieskończoność bez wymaganych warunków.

## 5. Rozwój postaci

**Wymagania W-06, W-07:** odrębne warstwy progresji.

| Warstwa | Rola |
|---|---|
| Poziom ogólny | Odblokowywanie dostępu do kategorii wyposażenia, receptur lub innych progów technologicznych. Bez automatycznego wielkiego wzrostu obrażeń czy zdrowia. |
| Umiejętności | Praktyka w danej dziedzinie poprawia wyniki adekwatne do tej dziedziny: walka, rolnictwo, górnictwo, zbieractwo, hodowla, rzemiosło. |
| Talenty pasywne | Specjalizacja, która daje ograniczone i zrozumiałe korzyści w konkretnym systemie; brak premii globalnych wynikających z przypadkowej profesji. |

Przykładowe talenty (wartości wyłącznie ilustracyjne): oszczędne nawadnianie — 10% mniejsze zużycie wody; selekcja nasion — ograniczona poprawa szansy na dobrą jakość zbioru; doświadczenie górnicze — 10% mniejsze zużycie narzędzi. Gracz rozwija używaną umiejętność przez znaczące działania. Do zaprojektowania pozostają krzywe doświadczenia, ograniczenia powtarzanych nadużyć i zasady resetowania talentów.

NPC również rozwijają umiejętności przez wykonywanie zadań. Nie przesądzamy, czy będą mieć takie same drzewka talentów jak gracze.

Napięcie projektowe: wyższy poziom daje dostęp do lepszego uzbrojenia, więc może pośrednio zwiększyć siłę. Celem jest nie eliminacja wyposażenia jako źródła siły, lecz brak automatycznego bonusu bojowego tylko za poziom. Do rozstrzygnięcia: czy próg dotyczy wytwarzania, używania czy obu.

## 6. Jakość i gospodarka

**Wymaganie W-08:** cena identycznego surowca o identycznej jakości na tym samym rynku i w tym samym czasie jest taka sama bez względu na rolniczy talent sprzedającego. Talent może pośrednio zwiększyć zysk przez plon, jakość lub mniejsze koszty produkcji.

Przykładowe klasy jakości i ceny bazowe (fikcyjne jednostki waluty):

| Jakość | Cena jednostkowa |
|---|---:|
| Niska | 5 |
| Zwykła | 10 |
| Dobra | 15 |
| Doskonała | 25 |

Proponowany model: cena bazowa zależy od typu przedmiotu i klasy jakości. Jeżeli wdrożymy dynamiczne ceny, wspólny dla danego rynku i chwili współczynnik podaży/popytu może wpływać na cenę. Umiejętność rolnicza i pochodzenie produktu nie są argumentami funkcji ceny. Opłaty transakcyjne i mechanizm waluty nie zostały ustalone.

Proponowane dalsze powiązania: jakość surowca wpływa na możliwości wytworzenia jakościowego produktu; umiejętność rzemieślnika i receptura również mają znaczenie. Nie chcemy nieskończonego wzrostu jakości przez wielokrotne przetwarzanie. Identyczne towary i jakość powinny dać się grupować w magazynie, ale różna jakość musi pozostawać rozróżnialna.

Przykład: początkujący rolnik sprzedaje 20 zwykłych sztuk po 10 (200). Doświadczony sprzedaje 12 zwykłych po 10 i 8 dobrych po 15 (240). Cena jednostkowa tej samej klasy pozostaje identyczna; różnica wynika z jakości produkcji.

## 7. Multiplayer i symulacja świata

**Wymagania W-02, W-09.** Propozycja techniczna: Unreal Engine 5, C++ dla reguł i stanu, Blueprints dla konfigurowalnych elementów i prezentacji. Serwer autorytatywny dla budowania, transakcji, ekwipunku, zadań NPC i postępu umiejętności. Liczbę mieszkańców ustalimy po pomiarach, nie na podstawie samego limitu graczy.

- Blisko graczy: szczegółowa nawigacja, animacje i zachowania NPC; stan pozostaje autorytatywny po stronie serwera.
- Daleko od graczy: uproszczona symulacja w krokach czasu, zachowująca czas pracy, zapasy, zdolność produkcji, dostępność celów i zasady regeneracji zasobów. Bez wirtualnego dublowania zbiorów i bez pomijania znanych przeszkód. Wersja zbliżona do pełnej symulacji może początkowo wystarczyć dla małego świata; optymalizacja według pomiarów.
- Przejście pomiędzy trybami musi zachować zadania, rezerwacje i produkty; nie może generować podwójnego wyniku.
- Trwały zapis: konstrukcje, pola, stany magazynów, mieszkańcy, zadania, zwierzęta, umiejętności, zegar świata. Nie zapisujemy wyłącznie obiektów widocznych graczom.
- Jeżeli serwer działa bez graczy, świat może kontynuować symulację zgodnie z regułami. Jeżeli serwer jest wyłączony, proponujemy na start zatrzymanie czasu świata, bez naliczania wstecznego postępu. To nie jest jeszcze zatwierdzona zasada offline.
- Uprawnienia i własność osad, wymiana między graczami, PvP oraz zasady zniszczeń/ataków pod nieobecność właściciela pozostają do ustalenia.

## 8. Pierwszy pionowy wycinek (vertical slice)

Cel: zademonstrować pętlę od zbudowania bazy po rzeczywiście działającą farmę i magazyn, zanim rozbudujemy mapę lub zakupimy zasoby graficzne.

1. Mała mapa testowa, postać TPP, uruchomienie lokalnego serwera i połączenie kilku klientów; architektura dla 4–10 osób.
2. Ekwipunek, przedmioty o różnej jakości, magazyny i podstawowe moduły konstrukcji.
3. Pole, 1–2 testowe gatunki roślin, model pogody/gleby, podlewanie i zbiór.
4. Jeden autonomiczny NPC, strefy, kolejka zadań, dostawa plonów do magazynu. Następnie drugi NPC i koordynacja rezerwacji; test kilku równoczesnych zadań.
5. Rozwój rolnictwa, jeden talent pasywny, prosty punkt handlowy porównujący ceny klas jakości.
6. Zapis/odczyt świata oraz testy synchronizacji, ponownego połączenia i współbieżności. Rozszerzenie o hodowlę i kolejne profesje po potwierdzeniu wspólnego modelu pracy.

Docelowy styl wizualny pozostaje wymaganiem, ale nie jest kryterium funkcjonalności tego prototypu. Wczesne zasoby mogą być tymczasowe. Nie ustalono terminu, kosztu ani wielkości końcowej mapy.

## 9. Kryteria akceptacji i plan testów

To plan testów, nie wyniki. Testów nie uruchomiono; nie istnieje jeszcze skompilowany projekt UE.

| ID | Scenariusz | Oczekiwany wynik |
|---|---|---|
| T-01 | Gracz tworzy dwa różne układy budynków z tych samych modułów. | Oba są możliwe bez wybierania gotowej konstrukcji, przy spełnieniu zasad kolizji/podparcia. |
| T-02 | Dwie identyczne rośliny w odmiennych, kontrolowanych warunkach wilgotności. | Wyniki odpowiadają wymaganiom danego gatunku. Nawodnienie może poprawić wynik w suchym środowisku. |
| T-03 | NPC ma dostępne pole, narzędzie, wodę i magazyn. | Sam podejmuje zadanie, podlewa lub zbiera, dostarcza produkt; bilans zasobów jest poprawny. |
| T-04 | NPC napotyka pełny magazyn, niedostępną drogę lub zajęte stanowisko. | Nie tworzy i nie usuwa fikcyjnych zasobów; zwalnia rezerwacje w razie potrzeby, zgłasza problem. |
| T-05 | Dwóch NPC lub graczy próbuje pobrać ostatni przedmiot albo wykonać ten sam zbiór. | Jedna skuteczna transakcja; bez duplikacji przedmiotów. |
| T-06 | Dwa konta o różnym talencie rolniczym sprzedają identyczny produkt i klasę jakości, w identycznych warunkach rynku. | Identyczna cena jednostkowa. Wyższa klasa ma wyższą wartość bazową. |
| T-07 | Postać zyskuje poziom ogólny, ale nie zmienia umiejętności bojowej ani wyposażenia. | Brak automatycznej premii bojowej wynikającej wyłącznie z poziomu. |
| T-08 | NPC realizuje zadania dwóch profesji w kolejnych okresach. | Postęp dotyczy właściwej umiejętności; NPC nie jest na stałe zablokowany w jednej roli. |
| T-09 | Zapis/odczyt w trakcie pracy NPC, rozłączenie i ponowne połączenie klienta. | Spójny stan osady i ekwipunków; bez podwójnych produktów po wczytaniu. |
| T-10 | 4, następnie 10 klientów, testowa liczba osad i mieszkańców. | Spójna synchronizacja; pomiar czasu kroku serwera, obciążenia i sieci. Progi wydajności do ustalenia przed testem. |
| T-11 | Świat przechodzi pomiędzy szczegółową i uproszczoną symulacją NPC. | Zadania, bilans surowców i postęp pozostają zgodne z regułami. |

Testy jednostkowe: czyste reguły wzrostu, jakości, ceny, doświadczenia, selekcji zadań i rezerwacji. Testy integracyjne: magazyn–NPC–pole, synchronizacja, zapis i odczyt. Testy E2E: pętla budowa–uprawa–zbiór–sprzedaż oraz konflikt współbieżnych klientów. Kod będzie dokumentowany komentarzami Doxygen/odpowiednikami i dzielony na małe moduły.

## 10. Decyzje otwarte

- Czy gracze budują osobne osady, wspólne osady klanowe, czy oba warianty? Czy świat jest PvE, PvP lub konfigurowalny przez hosta?
- Jaki ma być klimat fabularny świata i rola niezależnych osad/fakcji NPC? Jak działa schwytanie i pozyskanie mieszkańca do pracy?
- Jak funkcjonuje rynek: kupcy NPC, handel gracz–gracz, oba mechanizmy; skąd pochodzi waluta i jak opuszcza gospodarkę?
- Czy i w jakim zakresie świat kontynuuje działanie pod nieobecność graczy? Jakie są reguły ochrony baz?
- Jakie są docelowe limity mieszkańców, wielkość mapy, sprzęt docelowy i wymagania jakości wizualnej?

Pierwszeństwo: ustalenie własności osad i reguł współpracy/konfliktu. W międzyczasie można rozwijać niezależne reguły domenowe rolnictwa, jakości i pracy NPC bez przesądzania wszystkich pozostałych decyzji.

## Aneks v0.7 — perspektywa, górnictwo i zegar

- Wymaganie użytkownika: trzy perspektywy (pierwsza osoba, widok z przodu, trzecia osoba zza pleców), bardziej realistyczne postacie i narzędzia w rękach, rozpad skał, wolniejszy cykl dobowy.
- Decyzja prototypu: doba 48 min, trzy uderzenia kilofem i dziewięć odłamków. Parametry podlegają balansowi; w tej wersji odłamki zbierane są wspólnie.
- Wspólny stan serwera i trybu offline, migracja zapisów, brak zewnętrznych bibliotek.
- Repozytorium i współpraca: https://github.com/sliferek2-cmyk/vg2_dzikieziemie oraz issue #1.

## Integracja po wersji 0.7 — postać i życie osady

Wygląd, skok oraz kucanie należą do stanu gracza. Autorytatywna symulacja LAN sprawdza wybory kreatora, a zapis offline uzupełnia starsze dane. Skok wpływa na wysokość modelu i kamery. Nawigacja nadal używa siatki 2D.

Wędrowcy przechodzą czterosekundowy etap oswajania z jednorazową rezerwacją żywności. Następnie działają według potrzeb, priorytetów i dostępności stanowisk. Samodzielna produkcja narzędzi daje doświadczenie rzemiosła. Talenty dotyczą pracy i zużycia materiałów. Cena zboża zależy od jakości. Poziom udostępnia zakup jakości wyposażenia, bez automatycznego zwiększania siły postaci. Walka pozostaje poza zakresem prototypu.

## Wyprawa po wersji 0.8

Nowa gra zaczyna się bez zapasów, narzędzi, zabudowań i podległych mieszkańców. Pierwsze materiały pochodzą z gałęzi i otoczaków. Bogatsze złoża wymagają odpowiedniego narzędzia. Wyprawa używa fizycznych magazynów oraz eskorty i trzydziestosekundowego przyuczenia z wersji 0.8. Zastępuje to wcześniejszy czterosekundowy etap oswajania. Świat offline i serwer LAN uruchamiają tę samą funkcję newExpedition.

Gracze odkrywają teren w promieniu pięciu pól. Zapiski z trzech grot można odczytać w dowolnej kolejności. Ich treść jest wspólna dla osady. Portal powstaje w ustalonej kolejności.

| Zwój | Etap | Materiały |
|---|---|---|
| Grota Korzeni | Fundament | 4 drewna, 3 kamienia, 3 gliny, 4 piasku |
| Jaskinia Słońca | Łuk | 4 kamienia, 3 żelaza |
| Grota Deszczu | Pieczęć | 3 miedzi, 2 żelaza |

Budowniczy opłaca etap z osobistego plecaka. Dolinę Echa oddziela urwisko. Portal umożliwia przejście w obie strony. Groty mają widoczne wejścia ze zwojami. Podziemne korytarze i osobne mapy pozostają poza zakresem prototypu. Three.js wyświetla świat i dłonie. Ruch, fizyka i przyznawanie zasobów pozostają w symulacji gry.

## Aneks — wspólna obróbka surowców
Wszystkie stanowiska są fizyczne, nie są dostępne zdalnie. Wyprawa zachowuje pusty start i rzeczywiste złoża. Nowe identyfikatory: woodtable, stonetable, furnace, waterfilter; przedmioty branch, plank, firewood, stoneblock, gravel, slab, copper_ingot, iron_ingot, raw_water, clean_water. Woda jest liczona w porcjach po 1 l (3 porcje wiadra); napełnianie i podlewanie korzystają z istniejącego stanu a.bucket. Komenda process-resource przyjmuje x,y,recipe,count (1–100), waliduje stanowisko, sąsiedztwo, region, przepis, narzędzie, surowce i masę po transakcji. Stara komenda wood-process pozostaje zgodna. Wynik trafia do osobistego plecaka; w demo do wspólnych zapasów. Receptury i koszty opisano w README. UI wzorowane na drewniano-pergaminowej wizualizacji właściciela, bez nowych zależności i bez wstawiania płaskiej makiety zamiast działającego interfejsu. Pakiet Electron musi zawierać processing.js. Parametry i natychmiastowość do balansu; bez nowych mechanik pragnienia, spalania w ognisku ani pracy NPC przy stanowiskach.

### Produkcja czasowa
Kolejka FIFO gracza, maksymalnie 20 zleceń, jedna aktywna partia, praca po odejściu od stanowiska, anulowanie bez zużycia nieukończonych partii. Produkty spożywcze: ryba, mięso, filety, porcje, suszone rośliny, mąka i żywność. Połów 8 s, odnowienie mięsa z zagrody 45 s. Parametry prototypowe.

## HUD survivalowy — wydanie 0.10.1

Świat 3D zajmuje całe okno. Zawsze dostępne są niewielkie wskaźniki miejsca, pogody, kompasu, sytości i udźwigu, minimapa, skrócony postęp wyprawy oraz hotbar z faktycznie posiadanymi narzędziami. Panel na żądanie zawiera istniejące mechaniki plecaka, wyprawy, budowy, osady, upraw, postaci i lasu; nie zmienia projekcji świata. W FPP mały punkt zastępuje przestrzenną ramkę wyboru pola; ray picking i autorytatywne akcje bez zmian. Otwarcie panelu zwalnia pointer lock i zatrzymuje nowe komendy ruchu, nie symulację. Zamknięcie lub wybór narzędzia/elementu wraca do gry. Brak zmian modelu zapisów, grafiki świata i zasad LAN. Zatwierdzony snapshot #28; inne eksperymenty pozostają MOD-ami.


## Rzemiosło i potrzeby postaci — wydanie 0.10.2

Zatwierdzony zakres PR #29: 19 dodatkowych receptur, razem 42. Glina z wodą → przygotowana glina → mokre cegły lub naczynia → suszenie → wypalanie z opałem. Włókna → oczyszczenie → przędza → lina lub tkanina. Cztery potrawy i cztery receptury konserwowania, odrębne produkty i trzy jakości. Wykorzystano istniejące fizyczne stoły i piec; wszystkie nowe receptury przechodzą kolejkę czasową. Ręczna specjalizacja po 3 ukończonych partiach w dziedzinie; dobra jakość od 8, doskonała od 20 w aktywnej dziedzinie. Wyroby można sprzedawać w kramie, a ceny rosną ×1/2/3. Nawodnienie, trzy grupy odżywienia, czysta i surowa woda, psucie per stos z zachowaniem terminu podczas transferu. Zapis stabilny migruje bez utraty dotychczasowych zasobów. Odrębny testowy MOD nie jest automatycznie importowany. Parametry demonstracyjne: nie wprowadzono śmierci, nowych stanowisk, kosztów budowy ani automatyzacji NPC.

## Admin/Test — wydanie 0.10.3

Oddzielna lokalna piaskownica solo, niezależna od Survival i partycji MOD. Wybór w kreatorze, 1000 szt. każdego surowca, narzędzia i poziomy budowy, brak limitu plecaka, ręczne dopełnienie, rzeczywiste wydatki, czas i kolizje. Podgląd budowy korzysta z tej samej walidacji co silnik. W TPP celowanie kursorem, alternatywnie siatka 7×7 w panelu Budowa. Uprawnienie w pamięci lokalnego świata, niedostępne przez JSON i LAN. Brak automatycznego importu zapisów MOD; domyślny Survival nadal od zera. Integracja zachowuje pełnoekranowy HUD.

Zachowuje rzemiosło 0.10.2 i jego potrzeby, jakość, świeżość, wszystkie receptury; pełny katalog materiałów w Admin, normalna progresja specjalizacji i psucie produktów.

## Poprawka HUD Admin/Test 0.10.4

Niezależne, ograniczone wysokością przewijanie listy zasobów i zawartości panelu. Widoczne przyciski budowy także przy pełnym katalogu materiałów i małym oknie. Wybór konstrukcji ustawia przygotowaną kamerę TPP; podgląd sprawdza fizycznie dostępne dojście. Brak zmian reguł świata i zapisów.

## Sterowanie ręczne — 0.10.6
Ruch przez WASD/strzałki: autorytatywny pojedynczy krok do sąsiedniego dostępnego pola. LPM/F wykonują akcję natychmiast tylko w rzeczywistym zasięgu 1,01 Manhattan i właściwym regionie, bez trasy i bez odłożonej czynności. Stacje, budowanie, dziennik i magazyny nie zlecają dojścia. NPC zachowują routing. Migracja zapisów usuwa kolejkę ruchu/czynności gracza. Zintegrowane modele CC0 z #39 i układ Admin z 0.10.4.

## Menu, pauza i zapis gry · 0.11.0

Gracz otwiera menu w czasie wyprawy klawiszem Esc lub przyciskiem w HUD. W solo zatrzymuje to symulację i wejście postaci. LAN nadal odbiera stan serwera. Ustawienia interfejsu, grafiki, dźwięku i sterowania należą do profilu aplikacji. Survival i Admin/Test mają osobne bieżące światy oraz po trzy miejsca na ręczne kopie. Raporty błędów trafiają do lokalnych plików tekstowych w folderze „raport błędów” w Dokumentach gry. Izolowane MOD-y zachowują własne dane i nie uzyskują dostępu do plików aplikacji.

Zakres 0.11.0 zachowuje autorytatywną symulację 0.10.6, modele drzew CC0 i ręczny ruch; menu nie wysyła ruchu, LAN nie jest zatrzymywany. Esc w otwartym świecie otwiera menu, 0 wybiera wolne ręce. Profil Ultra z #48 poza zakresem.

## Podgląd budowy i przyroda · 0.11.2

Wybrany element jest rysowany tą samą funkcją co gotowa konstrukcja. Walidacja zasięgu, kosztu, terenu i przeszkód jest wykonywana przy wskazywaniu, a następnie ponownie przy faktycznym poleceniu. Podgląd jest prywatny dla gracza. Serwer zachowuje kontrolę nad budową. Przyroda w promieniu siedmiu pól korzysta z czasu świata, biomów i wolnych pól. Nie zmienia kolizji, zbiorów, gospodarki ani formatu zapisów.

## Płynność 0.11.3
Warstwa wizualna przechowuje stałe elementy świata w oddzielnych fragmentach mapy. Odległe obiekty używają uproszczonej geometrii. Ścinanie zachowuje fizyczną oś i pozycję pnia. Obniżenie jakości rysowania nie skraca zasięgu widzenia symulacji ani nie zmienia sterowania i kosztów budowy.

0.12.0 • Światy, admin i grafika

- Nowa gra w menu lub w Esc → Zapisy gry losuje rozmieszczenie drzew, skał, złóż, jaskiń, roślin i zwierząt. Granice biomów, obóz startowy i punkt powrotu pozostają stałe. Numer świata jest widoczny przy zapisie. Przed zmianą gra kopiuje bieżącą wyprawę do pierwszego wolnego miejsca 01–03. Gdy wszystkie są zajęte, najpierw zwolnij jedno miejsce.
- Admin → Włącz admina w solo zachowuje postać i świat. Plecak i narzędzia testowe są tymczasowe. Budowa, postępy, przeniesione przedmioty i zmiany w świecie pozostają w zapisie. W panelu Admin ustaw godzinę, tempo doby (pauza, ×1, ×10, ×60, ×600, ×3600), porę roku oraz pogodę. Zatwierdź przyciskiem Zastosuj czas i pogodę. Zmiana godziny nie przewija symulacji. Blokada pogody i tempo wygasają po wyłączeniu admina lub wczytaniu świata. Starsze zapisy Admin/Test otwiera Postać i zapisy → Osobna piaskownica.
- Esc → Grafika → Zastosuj zmiany przełącza renderer bez ponownego wchodzenia do świata. Głusza · Wysoka używa cieni 2048 i podwyższonej rozdzielczości do 8,3 mln pikseli. Obciąża GPU mocniej od Auto. Lekka wyłącza dynamiczne cienie i ogranicza szerokość obrazu do 720 pikseli.

0.12.1 • Okno i mysz

Wybierz Ustawienia → Grafika w menu albo Esc → Grafika w grze i kliknij Zastosuj zmiany. Okno z obramowaniem ma własny pasek tytułu. Okno bez obramowania wykorzystuje obszar roboczy monitora. Pełny ekran przełącza się też przez F11. Ustawienie rozdzielczości wyznacza rozmiar obrazu 3D dopasowanego do proporcji okna, bez zmieniania rozdzielczości pulpitu. W trybie okienkowym gra dopasowuje również rozmiar okna do dostępnego miejsca. Profile Lekka i CPU zachowują limity wydajności.

Kliknij teren, aby przejąć mysz. W pierwszej osobie rozglądaj się swobodnie. W pozostałych kamerach trzymaj PPM i poruszaj myszą, a po puszczeniu PPM przesuwaj celownik po terenie. Lewy Alt zwalnia mysz. Tab otwiera panel i również ją zwalnia. Po przełączeniu aplikacji kliknij teren, by wznowić sterowanie.

0.12.2 • Budowanie i stanowiska

Esc odwołuje budowę lub rozbiórkę, a kolejne naciśnięcie otwiera menu. Po postawieniu stanowiska w terenie gra kończy stawianie. Siatka admina pozostaje otwarta do wyjścia przez Esc lub użycia stanowiska.

Podejdź do stanowiska. E otwiera pobliskie stanowisko, F wskazane celownikiem. Jeśli w zasięgu jest kilka obiektów, przełączaj je w panelu. Stół drwala przetwarza drewno i włókna, stół kamieniarza kamień i glinę, piec wytapia metale i wypala ceramikę, filtr uzdatnia wodę, a stół żywności służy do przygotowania posiłków. Studnia napełnia wiadro, zagroda pozwala karmić zwierzęta i odbierać produkty. Warsztat wytwarza narzędzia dla osady i przyjmuje zlecenia dla mieszkańców.

Składniki trzymaj w plecaku. Po odejściu produkcja trwa, dopóki działa symulacja. Każde stanowisko ma 10 miejsc po 100 sztuk. Typy i klasy jakości zajmują osobne stosy. Brak miejsca wstrzymuje partię bez pobierania składników. Przy stanowisku naciśnij E i kliknij stos lub „Odbierz wszystko”. Nadwyżka zostaje na miejscu. W LAN odbierać może każdy gracz w zasięgu. Proste narzędzia osobiste nadal można wykonać na początku wyprawy.

0.13.0 • Swobodne poruszanie się

WASD i strzałki prowadzą postać zgodnie z kierunkiem kamery. Możesz iść po skosie, zmieniać kierunek w trakcie biegu i zatrzymać się pomiędzy środkami pól. Q spowalnia ruch. Zasięg interakcji gracza jest liczony po linii prostej (1,01 jednostki). Budowa i uprawy nadal korzystają z pól.

Aby wskoczyć na głaz, wyprostuj się, skieruj kamerę w stronę skały, naciśnij spację i rusz do przodu. Puść ruch nad kamieniem. Możesz na nim stać, kucać, ponownie skoczyć lub zejść. Po rozbiciu głazu postać spada na ziemię. W LAN serwer oblicza prędkość, kolizje i lądowanie. Po zaniku sygnału ruch ustaje najpóźniej po 0,4 s symulacji. Wszyscy uczestnicy powinni używać tej samej wersji.

0.14.0 • Śnieg, pory roku i ogień

W solo wybierz Admin → Włącz admina → Pogoda → Śnieg → Zastosuj czas i pogodę. Śnieg ustawia zimę i od razu pokrywa las. W dżungli pada wtedy deszcz, na pustyni wieje. Opcja „Zmienna” przywraca naturalną prognozę. Zapis zachowuje datę, godzinę i wilgotność ubrań. Wymuszona pogoda oraz tempo działają do wyjścia z trybu administratora lub wczytania gry.

Rok ma 40 dób po 48 minut, każda pora roku trwa 10 dób. Nowa gra zaczyna się latem. Prognoza zmienia się co 6 godzin świata. Zimą śnieg gromadzi się w lesie, spowalnia marsz i moczy ubrania. Mróz zatrzymuje wzrost roślin. Wiosną topniejący śnieg nawadnia pola. W LAN kalendarzem steruje serwer.

B → Ognisko, Pochodnia stojąca, Palenisko otwarte lub Piec zamknięty. Podejdź, naciśnij E, dodaj kłodę i rozpal. Dach i piec chronią przed opadami. Mokry opał musi wyschnąć do 15%. Po zgaśnięciu ognia rozpal ponownie, by wznowić pracę. Produkty odbierz ze stanowiska.
