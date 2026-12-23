# Dzikie Ziemie • Demo 8.8 • postać, wierzchowiec i ścinka

Test rzeczywisty z 21.12.2026 w UE 5.9, Win64 Development, DX11. Kod `52cdfe4c4b8906052dd861e540eb2c82a7db827d`, baza #110 `a0c6b1c16da9480dadaf3d0384c872cc8bd023d7`. Obrazy z uruchomienia gry z renderowaniem poza ekranem w 1600 × 900. Kontroler testowy wysyła klawisze, ustawia widok i przemieszcza postać na potrzeby sprawdzenia zasięgu.

### Widok pieszy i piaskownica

Po F10 i F9 model świata nadal ma wartości profilu z kreatora. F9 przełącza tryb fabuły. Na ekranie widać tę samą odzież i włosy.

![Po przełączeniu na widok pieszy i F9](docs/demo88/pieszo.png)

### Wezwanie

Pierwsze i drugie F8 pozostawiły postać na ziemi. W obu próbach widoczny był jeden oczekujący wierzchowiec o tym samym identyfikatorze. Wilk w wariancie publicznym został wybrany flagą testową -WolfQA. W lokalnym wariancie Rody gatunek zależy od rodu gracza.

![Po drugim F8, przed E](docs/demo88/wezwanie.png)

### Jazda

E w pobliżu przełącza jazdę, F8 w siodle nie powoduje zejścia. Porównanie profilu i liczby wierzchołków sekcji głównej przed jazdą, podczas ruchu i po zejściu nie wykazało zmian.

![Widok w ruchu](docs/demo88/jazda.png)

### Powrót

Po E zwierzę czekało obok bohatera. E po odsunięciu bohatera o 5 m nie wywołało jazdy. Po powrocie można było ponownie wsiąść i zsiąść.

![Po zejściu](docs/demo88/powrot.png)

### Drzewa

Ścinka w Dom50 przeszła przez upadek i cięcie, zostawiając pień i po 3 jednostki drewna, kory i gałęzi w plecaku. To test na płaskiej mapie. Osobny test C++ sprawdza nachylenie w obu kierunkach, odbicie i przeszkodę. Model próbuje dopasować pień do terenu wzdłuż osi. Nie symuluje pełnej dynamiki wersji HTML.

![Po przewróceniu pnia](docs/demo88/scinka.png)

### IK sosen

Włączono dwusegmentowe IK z #111 z poprawką generowania materiałów #112. W przebiegu z jazdą na koniu log TreeIK rejestruje wahania siły podmuchów, obie grupy drzew oraz korony na obiektach ścinanych. Uruchom -DZCheck -Dolina1000 bez -HeroQA na 22 sekundy symulacji i przekaż plik logu przez zmienną DZ_TREE_LOG do `python tests/portable/test_tree_wind.py`. Zrzut ilustruje stan w jednej klatce. Test sprawdza parametry przekazywane do materiałów.

![Próba zmian pogody w czasie jazdy](docs/demo88/wiatr.png)

### Powtórzenie i zakres

[Instrukcja uruchomienia](Demo8.md). Uruchom test HeroQA z -WolfQA i drugi przebieg TreeQA. Zweryfikuj logi przez `python tests/portable/check_hero_log.py HERO.log TREE.log`. Dodatkowo sprawdzono 28 testów C++ MSVC, kamerę, jazdę na koniu i zapis doliny. Nie sprawdzano LAN ani konsol. Wspinaczka pozostaje osobnym widokiem. Bez zmian HTML, MOD i aktualizatora.

### Wilk v2 • rzeczywisty test UE 5.9 z 21.12.2026

Kod `84e4f9cc2eba805e8a10f10c66f7b6d85d748ae1`, baza `16102c946a207291ad75984dda519d1d58796e49`. Win64 Development, DX11, 1600 × 900. Zrzuty z publicznego wariantu bez zewnętrznych klipów. Własny model proceduralny ma zaokrąglone przekroje, łagodniejsze przejścia barw i wodze ułożone zależnie od pozycji jeźdźca. Sierść pozostaje stylizowana.

| Przed zmianą | Po zmianie |
| --- | --- |
| ![Wezwanie przed](docs/demo88/wezwanie.png) | ![Wezwanie po](docs/demo88/wilk-v2-wezwanie.png) |
| ![Jazda przed](docs/demo88/jazda.png) | ![Jazda po](docs/demo88/wilk-v2-jazda.png) |

Uruchom `/Game/Maps/SurvivalMap -DZCheck -Dolina1000 -HeroQA -WolfQA -UseFixedTimeStep -fps=30 -benchmark -benchmarkseconds=10`. Po drugim F8 wilk czekał obok gracza. E umożliwiło jazdę, zejście i ponowne wejście. Identyfikator siatki pozostał ten sam. Testy HeroQA i TreeQA przeszły w obu wariantach. Test C++ `tests/portable/wolf_profile_test.cpp` sprawdza profil, płynność pętli, mieszanie tempa i odrzucanie niepoprawnych próbek.

Opcjonalny lokalny plik `Content/DZWolf.bin` zawiera sygnaturę DZW1 i trzy pętle w kolejności postój, kłus i bieg. Każda ma 60 klatek po 26 punktów XYZ w centymetrach (float32 little endian). Przy braku pliku lub błędnych danych gra używa ruchu proceduralnego. Publiczna wersja nie zawiera danych ruchu zewnętrznego ani zasobów Dev Kit. Filmowe przejścia jeźdźca pozostają poza kompilacją gry.

Regresja WWW w osobnej kopii źródeł przeszła po dołączeniu katalogu desktop oraz wskazaniu lokalnego Playwright i Chrome dla Windows. `node build.js` wygenerował dwa identyczne HTML, `node --test *.test.js` zaliczył 200 testów, a `forestry_browser_test.py` i `browser_test.py` przeszły w Chrome. Bez ponownego testu WebGL 2 i LAN. Bez zmiany kanału stabilnego lub katalogu MOD.
