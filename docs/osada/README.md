# Dzikie Ziemie • osada i zapis • 18 grudnia 2026

Wersja robocza dla UE 5.9, baza #76. Test wizualny niewykonany. Środowisko Linux bez Unreal Editor. Poniższa ilustracja powstała z wymiarów wyeksportowanych przez stations_test --geometry. Przedstawia bryły techniczne. Oświetlenie, materiały i kolizje w grze wymagają sprawdzenia.

![Geometria z kodu C++](osada.png)

## Scenariusz odbioru w Windows

Użyj oddzielnej kopii projektu z tej gałęzi. Instalator 2.5.0 śledzi #76 i podczas aktualizacji może zastąpić źródła z tej gałęzi. Wygeneruj pliki projektu i zbuduj SurvivalStarterEditor w konfiguracji Development Editor. Uruchom SurvivalMap w PIE solo. W Automation uruchom Survival.Legacy.Fields.

1. Enter rozpoczyna nową sesję. F9 odblokowuje budowanie w piaskownicy. B włącza budowę, C zmienia wybór, R obraca, LPM stawia, X rozbiera. E obraca drzwi. Zbuduj magazyn za 7 drewna i 2 kamienie. Wszystkie magazyny korzystają z jednego limitu 240 kg.
2. F2 otwiera panel osady. F3 wybiera akcję, F4 towar lub uprawę, F7 wykonuje jedną operację. Przenieś żywność i drewno do magazynu. Zbuduj studnię, pole i warsztat. Zleć przetarcie drewna, pobierz wodę i zasiej. Nawadniaj do zbiorów. Deszcz podtrzymuje wzrost. Czasy pszenicy, daktyli i taro wynoszą 28, 32 i 29 sekund wzrostu.
3. Zagroda pozwala kupić kurę za dwie porcje jedzenia. Po 30 sekundach stado zużywa jedną porcję i daje jaja. Palenisko pobiera drewno i piecze jajko przez 20 sekund w odpowiedniej temperaturze. Model ognia pochodzi z #74, commit 4124ba58b64468d215aad9950165a81e848c1cd5. Zaczekaj na wyschnięcie mokrego drewna.
4. Posłanie i 4 porcje żywności pozwalają rozpocząć 30 sekund szkolenia. Zmień priorytet pracowników na studnię albo pole. Sprzedaj dwie deski przy kramie i kup żywność.
5. Przy zamkniętym plecaku F5 zapisuje stan solo. Zakończ PIE. Przy kolejnym starcie naciśnij F6 w kreatorze. Porównaj stan plecaka, postaci, zegara, budynków, zasobów, upraw i kolejki. Dwa naprzemienne pliki DZ_ w Saved/SaveGames są sprawdzane sumą CRC. Brak automatycznego zapisu.
6. Opcjonalny Home w kreatorze czyta kopię Saved/DzikieZiemie.json. Obsługuje lokalny zapis survival w wersji schematu 5 z players.local.pack i cells. To import częściowy. Przenosi m.in. wybrane zapasy, budynki, monety, jaja i parametry postaci. Pomija dawny postęp fabuły, szczegóły NPC, stare kolejki, narzędzia, nasiona, część materiałów i roślin. Korzysta z terenu i złóż UE. Zachowaj oryginał. Wczytanie nie zapisuje samoczynnie wyniku.
7. Do próby sieciowej użyj PIE z dwoma graczami w trybie Listen Server. Obaj powinni widzieć aktualizacje budynków i stan osady. Spróbuj wypłacić ostatnią sztukę jednocześnie, sprawdź stan obu plecaków. Sprawdź dołączanie po rozpoczęciu rozgrywki, utratę połączenia i przesunięcie kamery przy zbieraniu. Brak przeglądarki sesji, trwałych profili sieciowych i testu fizycznej sieci LAN.

## Zakres i dowody

Przenośne testy wykonano na Linux g++ C++17 z -Wall -Wextra -Werror w tests/portable. Przeszło 12 programów C++ i test_startup.py z atrapami. Dodatkowo world_test, fire_test i stations_test przeszły ASan i UBSan z wyłączonym wykrywaniem wycieków ze względu na ograniczenie ptrace. Test 10 000 transferów przeplata operacje 10 plecaków w jednym procesie. Test zapisu sprawdza kodowanie w pamięci, restart modelu i odrzucanie uciętych danych. Nie uruchamiano kompilacji UE, testu plików SaveGame w silniku, PIE, starego zestawu przeglądarkowego ani instalatora Windows.

Stanowiska są uproszczone. Osada ma jedno wspólne pole, wspólne stado i zbiorcze role pracowników. Brakuje indywidualnych tras, eskorty i pełnego łańcucha receptur z poprzedniej gry. To etap konwersji. Przed dystrybucją potrzebne są rzeczywiste zrzuty lub nagranie z PIE obejmujące panel, zapis i synchronizację.
