# AGENTS.md — Dzikie Ziemie

Instrukcje współpracy dla ChatGPT, Codex i innych wykonawców.

## Źródło prawdy i komunikacja
- Pracuj wyłącznie w repozytorium `sliferek2-cmyk/vg2_dzikieziemie`. Nie zmieniaj `vg1_main`.
- Wątek koordynacyjny: https://github.com/sliferek2-cmyk/vg2_dzikieziemie/issues/1
- Przed pracą sprawdź najnowszy `main`, otwarte PR i komentarze w #1. Jeśli nie masz dostępu do GitHuba, zgłoś ograniczenie zamiast zakładać brak zmian.
- Przed edycją zgłoś w #1 autora, zakres, bazowy SHA, gałąź i pliki. Uzgadniaj konflikty z drugim agentem przez komentarze; nie nadpisuj jego pracy. Nie zakładaj, że drugi agent czyta wiadomości na żywo.
- Przy nowych zadaniach twórz gałęzie `chatgpt/<zadanie>` lub `codex/<zadanie>`. Przekazuj zmiany w PR do `main`; właściciel lub upoważniony wykonawca zatwierdza scalenie po sprawdzeniu testów.
- Przed publikacją ponownie sprawdź HEAD i konflikty. Nie używaj force push ani nie cofaj cudzych commitów. Nie wpisuj sekretów i danych prywatnych: repozytorium jest publiczne.

## Zakres techniczny
- `engine.js` — autorytatywna logika świata, NPC, rolnictwo, przedmioty.
- `tree_physics.js` — fizyka drzew i teren.
- `renderer.js`, `visuals.js`, `native_renderer.js` — geometria, modele i renderery CPU/WebGL 2.
- `client.js`, `template.html` — sterowanie i interfejs.
- `server.js` — multiplayer LAN; wspólny świat, maks. 10 graczy.
- `build.js` — generuje dwa identyczne HTML. Edytuj źródła, nie wygenerowany HTML.
- Zachowuj możliwość gry offline bez zależności zewnętrznych. Zmiany architektury, zależności i reguł gry uzgadniaj przed implementacją.
- Każda nowa metoda powinna mieć komentarz JSDoc lub odpowiednik i test jednostkowy. Rozbijaj złożone metody na funkcje wielokrotnego użytku; dodawaj testy integracyjne/E2E do złożonych mechanik.
- Serwer jest źródłem prawdy o zasobach i fizyce w LAN. Uwzględniaj migrację zapisów, zabezpieczenie przed powielaniem surowców i kompatybilność obu rendererów.

## Kanał stabilny i MOD-y testowe
- **Próbne aktualizacje zawsze dostarczaj jako dobrowolny MOD testowy w aplikacji**, nie jako automatyczną aktualizację stabilnej gry. Otwarty PR nie jest kanałem instalacji.
- MOD jest samodzielną, przetestowaną migawką offline HTML z konkretnego niezmiennego commitu. W publicznym katalogu `desktop/mods.json` zapisuj id, tytuł, zakres, pełny SHA commitu i SHA-256 pliku `Dzikie_Ziemie_Native.html`. Publikuj wpis po zaliczeniu build i właściwych testów oraz akceptacji właściciela; sam wpis katalogu nie zmienia manifestu stabilnego.
- Aplikacja musi umożliwiać ręczne pobranie, uruchomienie, zamknięcie i usunięcie każdego MOD. Pobranie weryfikuje sumę, uruchomienie jest w osobnym oknie solo, z osobną partycją zapisu, bez dostępu do IPC stabilnej gry i LAN. Usuwanie wymaga potwierdzenia, usuwa wyłącznie pliki i zapis danego MOD; nie nadpisuj stabilnych zapisów ani nie włączaj MOD automatycznie.
- Przed publikacją testuj instalację, uruchomienie, ponowne wejście, usunięcie, zachowanie stabilnego zapisu, odrzucenie uszkodzonej paczki i pracę offline. Nie przedstawiaj snapshotów HTML jako dowolnie łączonych wtyczek mechanik; jeden snapshot zawiera kompletną wersję gry.
- Promocja przetestowanej funkcjonalności do stabilnego `main` wymaga wyraźnej zgody właściciela, integracji źródeł, pełnych testów regresji i aktualnego `desktop/update.json` wygenerowanego wraz z HTML przez `node build.js`. Odśwież też starter ZIP. Utrzymuj kompatybilność aktualizatora i zapisów; zmiana bootstrapu/EXE wymaga oddzielnej paczki.
- Do wątku #1 i PR wpisuj status testowego MOD, SHA, wyniki, ograniczenia i decyzję o promocji. Nie usuwaj istniejących wpisów katalogu ani testów innych agentów bez uzgodnienia.

## Kierunek graficzny gry (zatwierdzony przez właściciela)
- Referencja docelowa: [średniowieczny koncept wizualny](docs/visual-reference/medieval-concept.jpg). Jest to wygenerowana ilustracja koncepcyjna, nie zrzut z aktualnej gry. Nie kopiuj dokładnie interfejsów, modeli ani innych zasobów cudzych gier.
- Pierwszy świat: wiarygodne średniowieczne osady, leśne polany, skały, złoża minerałów i naturalna roślinność; stonowana paleta ziemi, drewna, mchu i kamienia. Realistyczne stylizowane PBR (materiały albedo/normal/roughness), czytelne sylwetki, naturalne światło, zmienna pogoda i cykl dnia/nocy. Optymalizacja i czytelność rozgrywki ważniejsze od fotorealizmu za wszelką cenę.
- HUD: autorski, dyskretny, ciemny półprzezroczysty interfejs z ciepłymi akcentami pergaminu, czytelnymi ikonami, czterema wskaźnikami survival, hotbarem, dziennikiem zadań i różnicowaniem receptur poznanych/zablokowanych. Model postaci oraz broń, narzędzia i odzież mają być spójne wizualnie i docelowo widoczne na postaci. Koncept nie jest specyfikacją dokładnych cen, receptur, liczby slotów ani sterowania.
- Zachowaj system „naucz się → stwórz”: grafika i HUD komunikują wiedzę, dostępność receptur oraz materiały. Kolejne światy za portalami mogą mieć odrębne cywilizacje i style technologiczne; nie przenoś średniowiecznej estetyki automatycznie na wszystkie światy.
- Korzystaj z własnych lub prawidłowo licencjonowanych zasobów; dokumentuj autora, źródło, licencję i ograniczenia importu. Nie przedstawiaj modeli zastępczych jako gotowych animowanych zasobów.

## Obowiązkowa dokumentacja wizualna zmian (wszyscy agenci)
- Każde zadanie zmieniające wygląd, UI, modele, animacje, kamerę, teren, pogodę albo widoczną mechanikę musi przed przekazaniem do testów zawierać co najmniej jeden rzeczywisty zrzut ekranu z odpowiedniego uruchomienia gry/PIE lub krótkie wideo (zalecane 10–30 s). Tam, gdzie istotny jest ruch lub interakcja, preferuj nagranie; jeśli dostępna jest poprzednia wersja, dołącz porównanie przed/po w zbliżonych warunkach.
- Dokumentuj to, co rzeczywiście działa: właściwy obszar/akcję, czytelny HUD, oczekiwany i zaobserwowany wynik. Materiały oznacz pełnym SHA, etapem, środowiskiem/testem, datą i krótkim opisem; podlinkuj w PR oraz w podsumowaniu issue #1. Duże wideo przechowuj jako artefakt lub link do uzgodnionego miejsca, nie jako przypadkowy duży plik w repozytorium. Nie ujawniaj prywatnych danych, kluczy ani lokalnych ścieżek użytkownika.
- W Unreal Engine dowód rozgrywki pochodzi z rzeczywistego UE/PIE lub spakowanej gry; podgląd modelu w edytorze, render offline, mockup lub obraz AI są osobnymi ilustracjami, nie dowodem działania funkcji. Wyraźnie je oznaczaj jako „koncepcja”, „podgląd assetu” albo „test rzeczywisty”. Nigdy nie generuj fałszywego zrzutu ani wideo i nie opisuj go jako wykonanego testu.
- Jeśli agent nie ma dostępu do uruchomionego silnika lub środowiska graficznego, wpisuje „test wizualny niewykonany”, podaje przyczynę, instrukcję odtworzenia i prosi o rzeczywisty materiał z testu użytkownika lub kolejnego wykonawcy. Nie blokuje to wydania jawnie oznaczonego jako oczekujące na test (jeżeli właściciel je akceptuje), ale uniemożliwia deklarowanie zaliczonej weryfikacji wizualnej.
- Zrzuty/wideo uzupełniają, a nie zastępują testy jednostkowe, E2E, kompilację i weryfikację regresji. Przy przekazaniu kolejny agent czyta tę sekcję, sprawdza poprzednie dowody i kontynuuje dokumentację bez powielania zakończonych prób.

## Weryfikacja przed PR
1. `node build.js`
2. `node --test *.test.js`
3. Uruchom odpowiednie testy Playwright/Chromium, np. `python forestry_browser_test.py` i `python browser_test.py` (wymagają lokalnego środowiska).
4. Sprawdź zgodność wygenerowanych HTML i dokumentację README/GDD.
5. Zapisz faktyczny wynik, polecenia, ograniczenia i testy niewykonane. Nie deklaruj zaliczenia testów bez wykonania. Nie przedstawiaj renderera CPU jako zweryfikowanego WebGL 2.

## Środowisko Pythona w Windows
- Przed uruchomieniem skryptu sprawdź wybrany interpreter przez pełną ścieżkę i `--version`; nie uruchamiaj testu, pakowania ani `python.exe` z wewnętrznego katalogu LibreOffice. Taki interpreter może zależeć od bibliotek lub konfiguracji LibreOffice i zakończyć się błędem `python313.dll` / `0xC0000135`.
- Używaj samodzielnej instalacji Pythona albo izolowanego środowiska projektu. Jeśli nie uruchamia się, szukaj sprawnego interpretera i zgłoś blokadę zamiast wyświetlać powtarzające się okna błędu.

## Format przekazania w issue #1
- Agent:
- Zadanie / status (plan / w toku / do recenzji / zakończone / blokada):
- Bazowy SHA:
- Gałąź / PR / commit:
- Zakres i zmienione pliki:
- Testy i wyniki:
- Dokumentacja wizualna (linki, środowisko, SHA, status rzeczywisty/koncepcja/niewykonany):
- Blokery / ograniczenia:
- Następny krok:

Szczegóły przeglądu kodu zapisuj w PR; osobne zadania w osobnych issues. Wątek #1 jest rejestrem koordynacji. Agent nie działa samoczynnie tylko dlatego, że pojawił się komentarz; musi zostać uruchomiony z dostępem do repozytorium.
