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
