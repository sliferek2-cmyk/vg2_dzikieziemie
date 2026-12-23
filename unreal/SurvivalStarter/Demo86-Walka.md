# Dolina • starcia z potworami

Uruchom 4-Arena.bat i naciśnij Enter. Arena wydaje broń, tarczę i amunicję. Po porażce naciśnij L, aby wrócić na drogę. Skróty zapisu i odczytu są wyłączone. Automatyczna próba używa -Dolina1000 -DuelArena -DZCheck -DuelQA -UseFixedTimeStep -FPS=60.
Próba do kompilacji UE, solo z parametrem `-Dolina1000`. Starcie nie jest
zapisywane. Nie modyfikuje katalogu MOD ani aktualizacji HTML.

1. Załóż miecz i drewnianą tarczę, łuk umieść w drugim slocie. Zabierz
   gałęzie. Wybierz 7 lub 8. Wyjdź z budowania, paneli i trybów podglądu.
2. Na otwartym terenie skieruj kamerę przed siebie i naciśnij L.
   Wybrany potwór pojawia się ok. 12,5 m przed graczem. Oddalenie na ponad
   45 m kończy starcie bez nagrody. Ponowne L w trakcie nie tworzy kopii.
3. Przytrzymaj LPM z łukiem lub procą. Puść po 0,15–1,1 s. Dłuższy
   naciąg nie zwiększa już siły. Łuk pobiera gałąź, proca kamień.
   Kolejny strzał jest dostępny po zakończeniu lotu i odpoczynku.
4. W zwarciu kliknij LPM. Trafienie wymaga odpowiedniego kierunku, dystansu
   i braku przeszkody w chwili kontaktu. Nóż ma zasięg 1,4 m, miecz 2,15 m,
   włócznia 2,9 m. Mocne trafienie od 35 obrażeń przerywa zamach pająka.
5. Gdy pająk uniesie przednie nogi, masz 0,72 s na zejście z drogi lub blok.
   Przytrzymaj PPM z tarczą oraz mieczem, nożem, pałką, buławą lub toporem
   bojowym. Blok z przodu wymaga 16 wytrzymałości. Parada w ostatnich
   0,23 s całkowicie zatrzymuje cios i wydłuża odpoczynek pająka.
   Wcześniejszy blok przepuszcza 4 obrażenia, brak obrony kosztuje 22 HP.
6. Pokonanie pająka daje 1 złoto, jeśli plecak ma miejsce.

## Weryfikacja

Z katalogu SurvivalStarter uruchom test zasad w C++17.

```sh
g++ -std=c++17 -ISource/SurvivalStarter tests/portable/duel_test.cpp -o duel && ./duel
```

W UE po kompilacji sprawdź osobno celowanie z bliska, tor lotu ponad
zboczem, uderzenie w ścianę, staminę po paradzie i unik w bok. Sprawdź
też przerwanie naciągu przez Tab i zmianę broni oraz zwykłe zbieranie
po zakończeniu pojedynku. Nagraj starcie z widocznym HUD i SHA.

Wersja używa modeli Vinish.Dev (CC BY 4.0) oraz bezpośredniego
pościgu z kolizją. Pająk nie planuje drogi wokół zabudowy. W świecie
nie ma jeszcze automatycznych gniazd. Próba nie obejmuje multiplayera.

## Przeciwnicy

Przed walką naciśnij Y, by zmienić przeciwnika, i L, by rozpocząć pojedynek.
Wybór jest zablokowany w trakcie starcia. W arenie widzisz nazwę kolejnego celu.
Poza areną w Dolinie wybór pojawia się jako powiadomienie.

| Przeciwnik | HP | Cios | Strata HP przy bloku | Koszt bloku |
|---|---:|---:|---:|---:|
| Pająk | 105 | 22 | 4 | 16 |
| Wilkołak | 82 | 17 | 2 | 11 |
| Rogaty demon | 156 | 38 | 8 | 28 |
| Widmo | 116 | 20 | 3 | 14 |

Wilkołak przyspiesza na ostatnich 4,8 m. Demon wykonuje zamach przed
szerokim atakiem. Widmo zbliża się zygzakiem i przy nieosłoniętym
trafieniu odbiera dodatkowo do 24 punktów wytrzymałości.
Parada w ostatnich 0,23 s całkowicie zatrzymuje każdy z tych ciosów,
jeśli wystarcza wytrzymałości. W teście DuelQA parametr -DuelForm=0..3
steruje liczbą naciśnięć Y przed rozpoczęciem walki.

## Zasoby postaci

Gotowe pliki DZB1 są dołączone w Content. Kompilacja kopiuje je razem
z Bestiary-Credits.txt. Źródła i licencja znajdują się w tym pliku.
Aby odtworzyć zasoby, pobierz cztery wskazane pliki GLB do jednego
folderu i uruchom `python Art/BakeBestiary.py FOLDER_GLB Content`
z numpy, scipy i Pillow. Import sprawdza sumy SHA-256. Położenie
kości i kolory wierzchołków zastępują odczyt GLB podczas rozgrywki.
Tarantula używa Threat i proceduralnej animacji śmierci. Po trafieniu
kończącym zachowuje ostatnią pozę, podwija odnóża i osiada na poziomie
podstawy kapsuły. Ruch kończy się po 1,86 s, model znika po 5 s od trafienia.
Kolizja znika od razu. Pozostałe modele używają Attack i Die. Poza walką
dodatkowe modele nie są wczytywane.

### Kierunek upadku
Po wyzerowaniu HP wilkołak, rogaty demon i widmo zapamiętują poziomy kierunek prędkości pocisku lub ciosu. Miecz tnie z prawej na lewą, pozostałe ciosy działają wzdłuż celowania. Dla pionowego trafienia przyjęto upadek w tył. Procedura usuwa przechył klipu i wylicza odrzut miednicy oraz obrót szkieletu z zachowaniem pracy kończyn. Podparcie wykorzystuje lokalną płaszczyznę stóp, bez symulacji kontaktów ze schodami. Ciało znika po 5 s. Tarantula zachowuje własną procedurę. Parametr -DuelBowFinish zmienia ostatni atak w -DuelQA na drugi strzał.
W trakcie upadku barki obracają się wokół osi kręgosłupa, aby uniknąć podparcia całego ciała na wyprostowanej ręce.

### Ragdoll po trafieniu (zastępuje wcześniejszy upadek na płaszczyznę)
Wszystkie cztery modele przechodzą z aktywnej pozy do symulacji PBD 90 Hz na 5 s. Zderzenia stawów wykorzystują sferyczne zapytania do świata na kanale Visibility. Geometria bez takiej kolizji nie zatrzyma ciała. Ograniczenia długości i rozwarcia stawów oraz uproszczone samokolizje nie obejmują każdego palca ani poroża. Ciało nie blokuje gracza. Przy kontakcie z obiektem symulowanym przez silnik przekazuje impuls w miejscu trafienia. W trybie -DuelQA -DuelRagTest przy śmiertelnym ciosie powstaje rampa, pięć stopni lub bariera. W zwykłej rozgrywce używany jest wyłącznie istniejący świat.


### Kontakt z przedmiotami
Solver używa prędkości powierzchni w punkcie kontaktu i przybliża masę przeszkody przez masę komponentu. Masa rozkłada się na węzły szkieletu proporcjonalnie do ich wag. Robocze masy w kg to tarantula 38, wilkołak 105, demon 235 i widmo 60. Tarcie jest ograniczone impulsem normalnym. Ruchome platformy sterowane skryptem przekazują prędkość liniową bez otrzymywania impulsu.

Test tests/portable/impact_test.cpp porównuje skrzynie o masie 8 i 120 kg na jednej osi z jednakowym tłumieniem. Nie modeluje obrotu skrzyni. W grze moment obrotowy wynika z miejsca przyłożenia impulsu w Chaos. Osobnej weryfikacji w Win64 wymaga zachowanie z wieloma jednoczesnymi kontaktami.

W teście pakietu Win64 parametry -DuelQA -DuelRagTest -DuelBoxKg=8 lub -DuelBoxKg=120 uruchamiają skrzynię symulowaną przez Chaos. Warunek to przynajmniej jeden impuls od stawu oraz ruch poziomy powyżej 1 cm po 2,3 s.

### Nocne bestiarium
Pełna rozpiska w [Bestiariusz-50.md](Bestiariusz-50.md). Wybór Y, cofnięcie Shift + Y, przesunięcie o grupę Ctrl + Y, przywołanie L. Po czterech pierwotnych wpisach występuje 50 nowych. Tylko jeden przeciwnik jest wczytywany przy starciu. Ręczne starcia solo są niezależne od populacji Doliny. Zatrucie wygasa z końcem starcia. Rozmiar dotyczy siatki, kapsuły i promienia kontaktu stawów. Wyrostki nie mają osobnych hitboksów.

W Dolinie poza areną działa [ekosystem 50 stad](Ekosystem.md). Zasada jednego celu dotyczy walki bohatera. Pozostali przeciwnicy polują i walczą niezależnie od gracza.

### Sierpnica (41)

Wybierz Sierpnicę w bestiariuszu i przywołaj ją klawiszem L. Stań przed nią w zasięgu pazurów. Po zamachu prawym pazurem następuje cięcie lewym po 0,38 s. Sześć pozostałych nóg podpiera tułów. Sparowanie pierwszego cięcia przerywa serię. Sprawdź również śmierć w trakcie zamachu. Fizyka powinna przejąć bieżącą pozę.

Proceduralny ruch wykorzystuje istniejący szkielet Tarantuli. Test geometrii i przebiegu starcia znajduje się w tests/portable/sickle_test.cpp.
