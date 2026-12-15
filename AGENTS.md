# AGENTS.md — Dzikie Ziemie

Instrukcje współpracy dla ChatGPT, Codex i innych wykonawców.

## Źródło prawdy i komunikacja
- Pracuj wyłącznie w repozytorium `sliferek2-cmyk/vg2_dzikieziemie`. Nie zmieniaj `vg1_main`.
- Wątek koordynacyjny: https://github.com/sliferek2-cmyk/vg2_dzikieziemie/issues/1
- Przed pracą sprawdź najnowszy `main`, otwarte PR i komentarze w #1. Jeśli nie masz dostępu do GitHuba, zgłoś ograniczenie zamiast zakładać brak zmian.
- Przed edycją zgłoś w #1 autora, zakres, bazowy SHA, gałąź i pliki. Uzgadniaj konflikty z drugim agentem przez komentarze; nie nadpisuj jego pracy. Nie zakładaj, że drugi agent czyta wiadomości na żywo.
- Przy nowych zadaniach twórz gałęzie `chatgpt/<zadanie>` lub `codex/<zadanie>`. Przekazuj zmiany w PR do `main`; właściciel lub upoważniony wykonawca zatwierdza scalenie po sprawdzeniu testów.
- Dla promocji MOD jedyną automatyczną alternatywą wobec zwykłego PR jest ręcznie zatwierdzony przez właściciela workflow `promote-mod.yml`: publikuje wyłącznie przetestowany commit fast-forward, nigdy z pominięciem ochrony gałęzi.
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
- Do promocji używaj `node scripts/promote-mod.cjs list` i workflow **Promuj MOD do stabilnej gry**. Właściciel zatwierdza pełny SHA wpisu z katalogu i opcję publikacji; sam test lub push gałęzi nie publikuje gry. Skrypt integruje różnicę źródeł metodą trzystronną, nie kopiuje starego HTML na main. Konflikt, zmiana chronionego pliku, brak testu lub zmiana main blokuje wydanie. Pomijane są stare wygenerowane pliki, manifesty, katalogi, wersja MOD i jego pomocnicze workflow/raporty; log zawiera ich listę. Nowe wydanie ma kolejny numer patch, manifest i starter. Historia w `desktop/mod-promotions.json` zapisuje id, SHA, hash i wersję; już zintegrowany MOD jest operacją pustą. Katalog i prywatne zapisy pozostają bez zmian. Testy wykonuj bez uprawnienia zapisu; publikacja nie uruchamia kodu kandydata. Nie dodawaj tokenów wydawcy do gry.
- MOD z `testOnly: true` lub `promotable: false` jest bezwzględnie wyłączony z automatycznej promocji, także przy zatwierdzeniu przez właściciela w workflow. Zapisuj trwały zakaz w tablicy `blocked` pliku `desktop/mod-promotions.json` przed wycofaniem takiego MOD z katalogu. Zależne migawki również nie są promowane automatycznie. PR #22 z testowym sterowaniem czasem pozostaje poza stabilną grą; funkcje administratora wymagają osobnego projektu z autoryzacją serwerową.
- Do wątku #1 i PR wpisuj status testowego MOD, SHA, wyniki, ograniczenia i decyzję o promocji. Nie usuwaj istniejących wpisów katalogu ani testów innych agentów bez uzgodnienia.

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
- Blokery / ograniczenia:
- Następny krok:

Szczegóły przeglądu kodu zapisuj w PR; osobne zadania w osobnych issues. Wątek #1 jest rejestrem koordynacji. Agent nie działa samoczynnie tylko dlatego, że pojawił się komentarz; musi zostać uruchomiony z dostępem do repozytorium.
