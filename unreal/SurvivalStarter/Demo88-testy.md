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
