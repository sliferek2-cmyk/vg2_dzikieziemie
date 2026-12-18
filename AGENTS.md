# AGENTS.md — Dzikie Ziemie

Instrukcje współpracy dla ChatGPT, Codex i innych wykonawców.

## Źródło prawdy i komunikacja
- Pracuj wyłącznie w repozytorium `sliferek2-cmyk/vg2_dzikieziemie`. Nie zmieniaj `vg1_main`.
- Wątek koordynacyjny: https://github.com/sliferek2-cmyk/vg2_dzikieziemie/issues/1
- Przed pracą sprawdź najnowszy `main`, otwarte PR i komentarze w #1. Jeśli nie masz dostępu do GitHuba, zgłoś ograniczenie zamiast zakładać brak zmian.
- Przed edycją zgłoś w #1 autora, zakres, bazowy SHA, gałąź i pliki. Uzgadniaj konflikty z drugim agentem przez komentarze; nie nadpisuj jego pracy. Nie zakładaj, że drugi agent czyta wiadomości na żywo.
- Przy nowych zadaniach twórz gałęzie `chatgpt/<zadanie>` lub `codex/<zadanie>`. Przekazuj zmiany w PR do `main`; właściciel lub upoważniony wykonawca zatwierdza scalenie po sprawdzeniu testów.
- Przed publikacją ponownie sprawdź HEAD i konflikty. Nie używaj force push ani nie cofaj cudzych commitów. Nie wpisuj sekretów i danych prywatnych: repozytorium jest publiczne.

## Obowiązkowa synchronizacja i ciągłość zadań między agentami

Każdy kolejny agent (ChatGPT, Codex lub inny wykonawca) korzysta z GitHuba jako trwałego rejestru pracy, niezależnie od historii swojej rozmowy.

1. **Odbiór:** przed rozpoczęciem lub wznowieniem sesji przeczytaj aktualne `AGENTS.md`, wątek #1, właściwe issue, powiązane PR oraz najnowszy HEAD gałęzi bazowej i roboczej. W [GitHub Projects #2](https://github.com/users/sliferek2-cmyk/projects/2) sprawdź status, jeżeli masz dostęp. Porównaj stan z ostatnim przekazaniem; nie powtarzaj wykonanych prac. Gdy brak dostępu, oznacz synchronizację jako zablokowaną — nie zgaduj.
2. **Przejęcie:** używaj jednego issue na zadanie (utwórz je tylko jeśli brak istniejącego). Zgłoś w issue i skrótowo w #1 identyfikator agenta/sesji, czas UTC, bazowy SHA, gałąź, zakres, zależności i przejęcie od poprzednika. Jeżeli inny agent zgłosił aktywną pracę w tym samym zakresie, uzgodnij przekazanie lub rozdziel zakres przed edycją. Brak odpowiedzi nie oznacza zwolnienia zadania.
3. **Praca:** używaj oddzielnej gałęzi, zapisuj sprawdzalne kamienie milowe i zmiany zakresu w issue. Po każdym wznowieniu i przed publikacją weryfikuj aktualny HEAD, komentarze i konflikt zakresów. Nie nadpisuj ani nie usuwaj pracy innych. Uzgadniaj integrację zmian zależnych.
4. **Przekazanie:** przed zakończeniem sesji, utratą dostępu lub przekazaniem pracy zapisz w issue (i skrót w #1) status, autora, datę UTC, linki do PR/commitów, bazowy i ostatni SHA, zmienione pliki, wykonane i pozostałe czynności, faktyczne polecenia i wyniki testów, niewykonane testy, blokery oraz dokładny następny krok. Zapisz osiągalny checkpoint na gałęzi; nie twierdź, że zmiany lokalne są na GitHubie. Kolejny agent potwierdza odbiór i sprawdza checkpoint przed kontynuacją.
5. **Status:** stosuj spójne stany: plan → w toku → do recenzji → zakończone; blokada jest stanem jawnym z przyczyną. Jeśli masz dostęp do Projects #2, odzwierciedl stan w istniejącym elemencie, nie duplikuj kart i nie nadpisuj cudzych pól. Jeśli nie, zapisz stan w issue i podaj ograniczenie. Nie oznaczaj zadania jako zakończonego wyłącznie dlatego, że powstał PR; wymagane są uzgodnione kryteria odbioru i akceptacja właściciela, jeśli jest wymagana.
6. **UE 5.9 / SurvivalStarter:** utrzymuj niezależny zakres od stabilnej gry HTML, odwołuj się do PR #58 i jego następców. Przy przekazaniu dopisz wersje SDK/MSVC/UE, raport diagnostyczny, wynik UBT/kompilacji i testów (lub informację, że nie wykonano ich na Windows). Nie publikuj surowych logów zawierających dane prywatne ani klucze.
7. GitHub nie uruchamia agentów automatycznie przez samo dodanie komentarza. Reguła obowiązuje przy każdym rzeczywistym uruchomieniu agenta z dostępem do repozytorium; nie zastępuje technicznego mechanizmu blokowania ani automatyzacji.

## Automatyczna kontynuacja pracy po zbliżeniu się do limitu sesji

- Gdy agent otrzymuje sygnał o zbliżającym się limicie kontekstu, czasu sesji lub zasobów, nie rozpoczyna nowego dużego etapu. Z wyprzedzeniem tworzy checkpoint, zapisuje rzeczywisty stan w istniejącym issue/PR i skrót w #1, zgodnie z formatem przekazania. Nie czeka na wyczerpanie limitu.
- Jeśli środowisko udostępnia autoryzowany mechanizm utworzenia kolejnego czatu, wznowienia sesji lub delegowania zadania, agent powinien go użyć automatycznie w ramach uprawnień użytkownika. Następca otrzymuje identyfikator zadania, repozytorium, gałąź, SHA checkpointu, linki do issue/PR, zakres, wyniki testów, blokery i konkretny następny krok. Nie tworzy duplikatów issues ani PR.
- Nowa sesja potwierdza odbiór i sprawdza aktualny HEAD, stan GitHuba oraz dostęp do potrzebnego środowiska przed edycją. Poprzednik przekazuje odpowiedzialność, wstrzymuje równoległą pracę nad tym samym zakresem i zapisuje identyfikator/link następcy, o ile platforma go zwróciła.
- Jeśli automatyczne utworzenie sesji jest niedostępne, wymaga dodatkowego uprawnienia lub limit uniemożliwia dalsze działanie, zapisz checkpoint i oznacz status jako „oczekuje na wznowienie” z przyczyną. Przygotuj gotowy komunikat startowy dla użytkownika: „Kontynuuj zadanie [issue/PR] według ostatniego przekazania w #1; sprawdź HEAD i wykonaj następny krok”. Nie deklaruj, że kolejna sesja działa bez potwierdzenia.
- Nie obchodź limitów konta, budżetu, zasad dostępu ani wymaganych zgód. Nie uruchamiaj nieograniczonej pętli sesji, nie ponawiaj bezskutecznie operacji. Po nieudanej próbie wznowienia pozostaw stan i przyczynę do decyzji właściciela.
- Uzupełnij przekazanie o powód zakończenia sesji, status przekazania (gotowe / uruchomiono i potwierdzono / oczekuje), identyfikator poprzednika i następcy, ostatni zweryfikowany checkpoint oraz sposób wznowienia.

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
