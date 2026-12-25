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
Opisy wpisów 05–54 w [Bestiariusz-50.md](Bestiariusz-50.md). Wybór Y, cofnięcie Shift + Y, przesunięcie o grupę Ctrl + Y, przywołanie L. Po czterech pierwotnych wpisach występuje 60 nowych. Przywołanie klawiszem L tworzy jednego przeciwnika. Ręczne starcia solo są niezależne od populacji Doliny. Zatrucie wygasa z końcem starcia. Rozmiar dotyczy siatki, kapsuły i promienia kontaktu stawów. Wyrostki nie mają osobnych hitboksów.

W Dolinie poza areną działa [ekosystem 60 stad](Ekosystem.md). Stado może zaatakować gracza w grupie do trzech osobników. Pasek HP śledzi jedną wybraną postać. Pozostali przeciwnicy polują i walczą niezależnie od gracza.

### Sierpnica (41)

Wybierz Sierpnicę w bestiariuszu i przywołaj ją klawiszem L. Stań przed nią w zasięgu pazurów. Pierwszy cios może wyjść z obu stron. Drugi następuje po 0,38 s przeciwnym pazurem. Sześć pozostałych nóg podpiera tułów. Sparowanie pierwszego cięcia przerywa serię. Sprawdź również śmierć w trakcie zamachu. Fizyka powinna przejąć bieżącą pozę.

Proceduralny ruch wykorzystuje istniejący szkielet Tarantuli. Test geometrii i przebiegu starcia znajduje się w tests/portable/sickle_test.cpp.

### Reakcja na powtarzaną gardę

W pojedynku z graczem potwór pamięta zwykły blok przez 8 s. Po dwóch kolejnych blokach może spróbować obejścia, jeśli gracz wciąż osłania się od przodu. Przed zmianą kierunku potwór wykonuje 0,48 s zamachu próbnego. Zwód nie odbiera zdrowia ani wytrzymałości. Obejście trwa od 0,66 do 0,98 s, zależnie od szkieletu. Po zatrzymaniu na 0,16 s przeciwnik ponownie sprawdza dystans i zaczyna normalny zamach z pełnym ostrzeżeniem.

Potwór nie omija reguł tarczy. Kierunek gracza w momencie trafienia rozstrzyga o osłonie. Manewr ma 6 s przerwy między próbami. Trafienie potwora, udana parada, utrata widoczności i wyjście poza zasięg obserwacji kasują zapamiętane bloki. Ściana może ograniczyć ruch. Przed krokiem w bok przeciwnik sprawdza podłoże.

Próba na arenie z Dzikopyskiem (58)

1. Przywołaj go klawiszem L, wyposaż tarczę i broń do walki wręcz. Przed pierwszym zamachem przytrzymaj PPM i zablokuj dwa ciosy.
2. Przy trzecim ciosie porównaj pozostanie w miejscu z obracaniem się za przeciwnikiem. Zadbaj o zapas wytrzymałości.
3. W następnej próbie puść PPM podczas obejścia i podnieś tarczę w ostatnich 0,23 s prawdziwego zamachu. Zbadaj też odejście poza zasięg oraz walkę przy krawędzi zbocza.

Test guard_read_test.cpp wykonuje 1024 scenariusze bez silnika. Ruch kapsuły, tarcie, krawędzie i kolizje wymagają sprawdzenia w UE.

## Cięcie mieczem w grupie

Ustaw do trzech przeciwników aktywnej grupy przed graczem i kliknij LPM.
Kierunek zostaje ustalony przy rozpoczęciu zamachu. Ostrze przechodzi
od 65° po prawej do 65° po lewej. Każdy cel może dostać raz, do 2,15 m
od gracza i przy różnicy wysokości środków do 1,10 m. Przeszkody są
sprawdzane osobno dla każdego celu. Zamach kosztuje 14 wytrzymałości,
a bazowe obrażenia wynoszą 26 na cel przed modyfikatorami obrony.

Test w UE do wykonania po kompilacji: trzy cele na wprost w odległości
1,5 m pod kątami +50°, 0° i −50°. Sprawdź kolejność spadku HP. Powtórz
z filarem zasłaniającym środkowy cel, potem z jednym celem za graczem.
W obu powtórkach powinny ucierpieć tylko dwa dostępne cele.
Test przenośny: tests/portable/sword_sweep_test.cpp.

## Kontra mieczem po paradzie

Unieś tarczę do 0,23 s przed uderzeniem, mając dość wytrzymałości
i napastnika przed sobą. Puść PPM i zaatakuj LPM. Ostrze musi dotrzeć
do sparowanego napastnika w ciągu 1,2 s od parady. Pierwsze takie
trafienie zadaje 39 zamiast 26 obrażeń przed redukcją przez pancerz.
Pozostałe cele tego samego cięcia otrzymują standardowe obrażenia.
Zwykły blok nie daje premii. Zasłonięty cel nie zużywa okazji do kontry.
Test przenośny w tests/portable/riposte_test.cpp obejmuje też wygaśnięcie
okna i brak wytrzymałości. W UE sprawdź zmianę komunikatu po paradzie.

## Unik i przewrót w zwarciu

Podczas starcia wybierz kierunek klawiszami WASD. Bez kierunku gracz
cofa się. Lewy Alt uruchamia unik (95 cm, 0,34 s, koszt 14), X przewrót
(190 cm, 0,64 s, koszt 25). W trybie budowania X zachowuje rozbiórkę.
Po ruchu obowiązuje 0,22 s przerwy przed kolejnym unikiem lub przewrotem.
Nie można anulować zamachu unikiem. Ochrona przed bezpośrednim atakiem
potwora trwa od 0,04 do 0,20 s lub przy przewrocie od 0,10 do 0,40 s.
Trucizna działa dalej. Unik nie jest paradą i nie daje premii do kontry.

Po kompilacji sprawdź oba kierunki i ruch wstecz w walce z trzema ogarami.
Powtórz przy ścianie (kontakt zatrzymuje ruch i ochronę), na krawędzi
i przy małej wytrzymałości. Sprawdź obniżenie kamery w pierwszej osobie
oraz obrót sylwetki w trybie F10. Test przenośny w tests/portable/evasion_test.cpp
odtwarza momenty ataków z symulacji i sprawdza ruch przy 1–240 FPS.

## Seria mieczem i odepchnięcie

Z tarczą w lewej ręce przytrzymaj PPM i kliknij LPM. Po 0,16 s tarcza
przerywa atak najbliższego widocznego przeciwnika w stożku ±30° do 1,65 m.
Odepchnięcie do 1,35 m trwa 0,32 s i zatrzymuje się na przeszkodzie.
Tarcza nie odbiera HP. Koszt to 20 wytrzymałości nawet przy pudle.
W czasie ruchu tarczy (0,46 s) nie blokujesz. Ponowne użycie po 1,6 s.

Puść PPM i klikaj LPM po powrocie miecza, co około 0,65–0,9 s.
Seria składa się z cięcia w lewo, powrotnego w prawo oraz ukośnego
z góry za 26, 26 i 39 bazowych obrażeń na cel. Każde kosztuje 14.
Kliknięcie podczas zamachu jest pomijane. Odstęp co najmniej sekundy
między rozpoczętymi cięciami, unik, zmiana broni lub użycie tarczy
do odepchnięcia resetują serię.

Próba 1 na 3 w tests/portable/combo_test.cpp obejmuje sekwencję 2 + 2 + 3
trafień przy kontrolowanym powrocie środkowego ogara. Po kompilacji UE
sprawdź też przerwanie ataku, przeszkodę za potworem, zużycie przy pudle
i powrót tarczy do pozycji wyjściowej po zmianie wyposażenia.

## Powalenie, dobicie i kierunek ciosu

Przytrzymaj W i PPM, kliknij LPM, gdy cel jest do 1,50 m od gracza.
Tarcza powala najbliższy dostępny cel w swoim łuku. Bez W oraz w przedziale
powyżej 1,50 do 1,65 m działa zwykłe odepchnięcie. Koszt pozostaje równy 20.
Powalenie nie przyznaje złota. Po kontakcie tarczy przeciwnik upada przez
0,60 s, pozostaje odsłonięty przez 1,32 s, a następnie wstaje przez 0,48 s.

Puść PPM i ustaw środek widoku na powalonym celu. Przytrzymaj strzałkę
w dół i kliknij LPM. Kontakt ostrza musi wypaść w oknie dobicia, w odległości
do 1,80 m bez zasłony. Bliższy przeciwnik może przejąć cios. Dobijanie
nie chroni gracza przed atakami stada. Stworzenia zdolne do wskrzeszenia
zachowują tę cechę. Poza oknem jest to normalny cios pionowy.

Strzałka z LPM wybiera kierunek ruchu ostrza. Lewo i prawo to szerokie
cięcia przez grupę, góra to cięcie od dołu, dół to cięcie z góry.
Pionowe cięcie trafia jeden cel w wąskim sektorze około ±18°. Bez strzałek
działa automatyczna seria. Koszt każdego ciosu mieczem wynosi 14.

Test przenośny w tests/portable/finisher_test.cpp sprawdza kierunki,
czas, zasłony, zasięg i rozstrzygnięcie dobicia podczas ataku z boku.
Po kompilacji UE sprawdź wstawanie na stoku, przejście z powalenia do
śmierci bez powtórnego upadku, nagrodę i utrzymanie walki z resztą stada.

## Garda mieczem i kierunkowa parada

W walce z mieczem przytrzymaj środkowy przycisk myszy (ŚPM). Gdy nie
masz tarczy, możesz też użyć PPM. Z tarczą PPM nadal podnosi tarczę,
a PPM + LPM wykonuje uderzenie tarczą. ŚPM wybiera obronę mieczem.
Aby zaatakować po paradzie, puść gardę i kliknij LPM.

- Bez strzałki blok zostawia 30% obrażeń zaokrąglone w górę.
- Przy podnoszeniu gardy dobierz strzałkę do ostrzeżenia. Boczne ataki
  wymagają lewej lub prawej gardy, frontalne górnej lub dolnej.
- Zgodny kierunek przez pierwsze 0,18 s umożliwia jedną paradę bez utraty
  HP i otwiera okno kontry przeciw sparowanemu przeciwnikowi. Po tym
  czasie zgodna garda działa jak blok. Kolejną paradę można przygotować
  po 0,38 s od podniesienia gardy. Zmiana strzałki nie odnawia czasu.
- Zła strona, brak wytrzymałości lub atak spoza przednich 120° oznaczają
  pełne obrażenia. Skuteczna obrona kosztuje o 4 więcej niż tarczą.
- Przytrzymywanie gardy wyklucza atak mieczem. Unik przerywa obronę.

Test przenośny w tests/portable/blade_guard_test.cpp obejmuje 64 profile
i pięć kontaktów trzech ogarów. Po kompilacji UE sprawdź ŚPM z tarczą
i bez niej, przełączanie PPM, ostrzeżenia przy obracaniu kamery, pozycję
nadgarstka i kontrę po udanej paradzie.

## Trzej strażnicy • Shift + L

W Dolinie lub na arenie wybierz broń (7 albo 8), wyjdź z paneli i skieruj
kamerę na otwarty teren. Poza walką naciśnij Shift + L. Trzej strażnicy
pojawiają się na osobnych stanowiskach 6,5 m przed graczem. Gdy brakuje
miejsca dla całej grupy, próba zostaje anulowana. Zwykłe L nadal wywołuje
wybranego potwora. Strażnicy są tymczasowi i nie zajmują legowisk.

Lazur, Ametyst i Bursztyn mają po 82 HP, miecz, tarczę i niezależną pulę
60 wytrzymałości. Każdy osobno odczytuje widoczny zamach gracza w promieniu
3 m. Obrona dotyczy miecza gracza. Blok tarczą przepuszcza 20% obrażeń
zaokrąglone w górę, a udana parada mieczem anuluje trafienie tylko u danego
obrońcy. Strażnik zajęty atakiem, ogłuszony lub trafiony od tyłu nie broni
się. Uderzenie tarczą przerywa gardę. Odejście na ponad 45 m kończy starcie.

Model proceduralny wykorzystuje własne pozy broni i kończyn. Parametry
ataku i zdrowia pochodzą z profilu 1. Test przenośny w
tests/portable/sentinel_test.cpp sprawdza reguły, geometrię i trzy różne
wyniki jednego cięcia. W UE należy sprawdzić klawisze, przeszkody przy
przywołaniu, przełączanie celu po zabiciu, rozliczenie nagród i ponowne
rozpoczęcie starcia po ucieczce.

### Fizyczne powalenie strażnika i dobicie

Zbliż się na 1,50 m, przytrzymaj W i PPM, a następnie kliknij LPM.
Przy kontakcie tarczy strażnik traci gardę. Ragdoll przejmuje ostatnią
pozę ciała, miecza i tarczy. Symulacja obejmuje 24 punkty z rozkładem
masy, ograniczenia długości i zgięcia oraz kolizje ze sceną w kroku 1/90 s.
Miecz i tarcza pozostają w dłoniach.

- Jeśli zrezygnujesz z dobicia, po 1,92 s układ zaczyna przywracać
  pozycję stojącą. Powrót trwa ostatnie 0,48 s powalenia.
- Aby dobić, puść gardę, wyceluj w biodra leżącego i wciśnij ↓ + LPM.
  O trafieniu decyduje aktualna pozycja miednicy, zasięg 1,80 m, sektor
  i widoczność w chwili kontaktu ostrza. Okno trwa od 0,60 do 1,92 s.
  Trafienie przekazuje impuls do klatki piersiowej bez ponownego
  uruchamiania upadku. Pozostali strażnicy mogą nadal atakować.

Test tests/portable/sentinel_rag_test.cpp obejmuje ciągłość pozy, upadki
w obu kierunkach, podłogę, stopień, stabilność ekwipunku, wstawanie
i dobicie. Do weryfikacji po kompilacji UE pozostają kolizje sceny,
schody, ruchome przeszkody, wydajność i pozycja celownika po upadku.

### Powalenie gracza przez strażnika

W próbie 1 na 3 (Shift+L z bronią poza walką) podejdź na mniej niż 150 cm. Uderzenie tarczą wymaga 20 punktów wytrzymałości strażnika i odnawia się po 6 s. Blok, parada lub unik mogą zapobiec powaleniu. Po trafieniu kamera pokazuje tymczasowy model gracza w czerwonej zbroi z 24 punktami fizycznymi.

Naciśnij X po co najmniej 0,60 s i przed upływem 1,08 s od powalenia. Przewrót w tył kosztuje 20 punktów wytrzymałości i trwa 1,16 s. Gdy ma wolną drogę za plecami, gracz wycofuje się o 144 cm wzdłuż osi ataku. Ruch wymaga wolnego miejsca i podparcia. Przewrót nie daje niewrażliwości. Bez reakcji tylko sprawny sprawca powalenia może dobić gracza po 1,52 s. Miecz musi dosięgnąć widocznej miednicy w zasięgu 180 cm i kącie ±18°. Po chybieniu gracz wstaje po 2,4 s. Pozostali strażnicy czekają na rozstrzygnięcie.

Po przewrocie kamera wraca w kierunku napastnika. Podejdź klawiszem W i naciśnij LPM. Traf mieczem w ciągu 1,2 s, aby uzyskać premię 50% przeciw sprawcy powalenia. Uderzenie nadal wymaga zasięgu i widoczności. Strażnik może ponownie podjąć obronę po 0,55 s.

Test w UE powinien objąć ścianę i skraj urwiska za graczem. Sprawdź również zasłonięcie miednicy przeszkodą, powrót kamery i sterowania po X oraz śmierć bez X. Test przenośny player_fall_test.cpp sprawdza reguły i symulację przy 30, 60 i 120 Hz.

### Kontra strażnika po powaleniu

W walce 1 na 3 użyj W + PPM + LPM z tarczą w odległości do 150 cm. Strażnicy podejmują jedną próbę przewrotu po 0,72 / 0,80 / 0,88 s zależnie od roli. Przewrót kosztuje 20 wytrzymałości i ma 6 s odnowienia. Jeśli żadna z trzech dróg nie zapewnia 144 cm wolnego miejsca i podparcia, strażnik pozostaje na ziemi. W trakcie ruchu cięcie w dół nadal sprawdza położenie miednicy.

Po pełnym przewrocie strażnik ma 1,6 s na rozpoczęcie kontry mieczem. Gdy zwolni się kolejka ataku, ma pierwszeństwo. Podczas sygnału KONTRA można odejść z zasięgu, zrobić unik lub podnieść tarczę w ostatnich 0,23 s. Udana parada ogłusza napastnika. Kolejna próba powalenia podczas odnowienia pozwala sprawdzić zwykłe wstawanie.

Test guard_roll_test.cpp obejmuje kontakt tarczą, ruch szkieletu, chybione dobicie i kontrę przy 30, 60 i 120 Hz. W UE sprawdź dodatkowo ścianę za plecami, krawędź schodów, ruchomą przeszkodę oraz równoległy zamach innego strażnika.

### Przewrót przy ścianie

Po powaleniu kierunki liczymy z perspektywy leżącej postaci zwróconej w stronę napastnika. Gdy za plecami jest przeszkoda, przytrzymaj A lub D i naciśnij X w normalnym oknie reakcji. A preferuje lewy bok, D prawy. Samo X próbuje najpierw lewej strony. Strażnicy na skrzydłach preferują lewą stronę, środkowy prawą. Jeśli wybrany bok jest zajęty, postać sprawdza przeciwny. Brak drogi nie zużywa wytrzymałości. Kierunek zostaje ustalony przy rozpoczęciu przewrotu. Nowa przeszkoda może zatrzymać ruch.

Przewrót boczny obraca tułów wokół osi kręgosłupa i kończy się powrotem na nogi. Obowiązują te same zasady trafienia i kontry. Test side_roll_test.cpp obejmuje kombinacje dostępnych dróg, obie strony i oba typy postaci przy 30, 60 i 120 Hz. W UE sprawdź też narożnik, wąską wnękę, skraj urwiska i zajęcie drogi przez innego strażnika.

### Blok dobicia i kopnięcie z ziemi

Gdy nie ma miejsca na przewrót ani w tył, ani na boki, z założoną tarczą przytrzymaj PPM przed uderzeniem. Po zablokowaniu dobicia naciśnij LPM w ciągu 0,42 s. Blok kosztuje 12 punktów wytrzymałości, kopnięcie kolejne 10. Cios spoza przedniego sektora omija tarczę. W chwili kontaktu stopy napastnik musi być przed postacią, bez przeszkody i w odległości do 145 cm od środka postaci. Odepchnięcie korzysta z ruchu postaci UE. Strażnicy w takiej samej sytuacji sami podejmują próbę obrony.

Test ground_guard_test.cpp obejmuje obie role. Do nagrania na osobnym stanowisku uruchom projekt po imporcie materiałów w trybie -game -DZGroundMovie -windowed -ResX=1280 -ResY=720 -unattended -nosound. Sekwencja testowa ma dwie inscenizowane próby z czterema postaciami. Wymaga 200 klatek Saved/GroundMovie/take%04d.png oraz wpisów BLOCK i PUSH dla ról 3 i 1 w logu. Scena sprawdza mechanikę, bez rozgrywania całej walki przez AI.

### Opcjonalny wygląd orków

Przy imporcie Art/ImportSurvivalArt.py dodaj parametr -DZOrcs. Powstaną dwie mapy 512 × 512 oraz materiał M_OrcAsh. Uruchom grę z -Dolina1000 -DZOrcs i wybierz spotkanie z trzema strażnikami przez Shift+L. Automatyczna próba używa dodatkowo -DZValleyBattle -UseFixedTimeStep -FPS=25. Bez parametru lub bez materiału pozostają hełmy strażników. Wygląd gracza, zasięg, obrażenia i punkty szkieletu są wspólne dla obu wersji. Na próbę zmieniono głowy oraz materiały, pozostawiając dotychczasowe proporcje i konstrukcję zbroi.
Wariant M_OrcAsh ma przyciemnione twarze, wypukłe blizny, nitowane płyty i oddzielną odpowiedź metalu, rdzy i brudu na światło. Po zmianie z M_OrcTrial powtórz import z -DZOrcs.
W próbie z poprawionymi proporcjami orków osie chwytu rękawic, ostrzy i tarcz są związane z dotychczasowymi punktami fizyki. Palce mają stały chwyt. Zasięg miecza od dłoni wynosi 104 cm.

### Orkowie z Doliny – wariant IronOrc
Po imporcie z -DZOrcs uruchom grę z -DZOrcs -Dolina1000. Wariant wykorzystuje głowę, barki i korpus Orc Warrior (Mint, CC0, patrz Bestiary-Credits.txt) oraz proceduralne kończyny i wyposażenie. Trzech wojowników ma tę samą siatkę z różnym zabarwieniem. Brak pliku Content/IronOrc.dzb lub materiału M_IronOrcV2 przywraca poprzedni korpus. W logu każdego poprawnie załadowanego orka pojawia się `SculptOrc active` z numerem wojownika i liczbą wierzchołków.
Źródła są gotowe do importu. Opcjonalne odtworzenie z oryginalnego GLB wymaga NumPy, Pillow i SciPy. Z katalogu projektu uruchom python Art/BakeIronOrc.py mint.glb i python tests/portable/iron_bake_test.py mint.glb w tym samym środowisku.

### Trzy rzeźby twarzy
W trybie -DZOrcs po załadowaniu IronOrc każdy wojownik ma własny kształt czaszki i rozmieszczenie blizn. Lazur ma wydłużoną czaszkę i rozciętą brew, Ametyst wysuniętą szczękę i skośną bruzdę, Bursztyn zapadniętą skroń i podwójną szramę. Podział trójkątów i modelowanie odbywają się raz przed utworzeniem sekcji. Parametr -DZFaceReview ukrywa HUD wyłącznie razem z -DZValleyBattle.

### Mimika podczas walki
Wariant IronOrc tworzy trzy zestawy przesunięć twarzy przy wczytaniu. Utrata HP uruchamia grymas, pełne parowanie nie wywołuje bólu. Rozpoczęcie zamachu steruje brwiami i otwarciem szczęki. Dolne kły i język podążają za stawem żuchwy. Ruch ust i dźwięk korzystają z tej samej obwiedni. W trybie -DZFaceReview log OrcFace zawiera wartości hurt, threat, roar i jaw z aktualizacji pozy.

### Głosy orków
Trzy profile syntezy 48 kHz mają różne wysokości, rezonanse i udział szumu. Aktor przekazuje próbki do USoundWaveProcedural i odtwarza je przez UAudioComponent. Utrata HP przerywa ryk, a śmiertelny cios uruchamia ostatnie westchnienie zamiast zwykłego grymasu. Testy orc_voice_test i orc_acting_test obejmują przerwanie, współbrzmienie i powrót szczęki po wydechu.
Przy -DZValleyBattle -DZOrcs -UseFixedTimeStep -FPS=25 gra zapisuje Saved/ValleyBattle/OrcVoices.pcm, 48 kHz stereo S16LE. To oddzielna ścieżka głosów przed wyjściem urządzenia, bez efektów otoczenia. Na klatkę przypada 1920 próbek na kanał. Rejestrator umieszcza kopie buforów z odtwarzania na osi czasu symulacji i rozdziela je w panoramie.

### Wymienne pancerze w Dolinie
Przy -DZOrcs i zaimportowanym M_IronOrcV2 orkowie noszą żelazny kirys, skórzany kaftan lub pancerz z brązu. Tułów w tunice, głowa, napierśnik i dwa naramienniki są osobnymi sekcjami lub częściami sekcji ciała. Każdy z trzech pancerzy ma własny krój i materiał PBR. Chronią odpowiednio przed 25%, 12% i 18% obrażeń w zwarciu (pozostałe obrażenia zaokrąglane w górę). Trafienie zabiera poziom, ciężkie uderzenie tarczą albo pocisk dwa. Pełne parowanie i dobicie odsłoniętego przeciwnika omijają zużycie. Ametyst może założyć zapasowy kirys po utracie kaftana.
Pozostały sprzęt trafia do plecaka tak jak złoto. Przy braku miejsca zwolnij slot i użyj E przy ciele w ciągu minuty. Załóż łup w slocie tułowia, aby zamienić poprzednią ochronę. W automatycznej próbie bot sam wywołuje Equip. Standardowy widok postaci gracza wykorzystuje dotychczasowe ubranie. Identyfikatory 37–45 zachowują stan w plecaku i wyposażeniu. Starsze wersje gry mogą nie odczytać zapisu z tymi przedmiotami.
W ścieżce OrcVoices.pcm nagrywane są również trafienia w pancerze.

### Weryfikacja nagrania z paczki Win64

Testy modelu używają `tests/portable/orc_fixture.h`. Skrypt `Build-Demo8.ps1 -Tests` kompiluje je z pełną ścieżką źródłową. Przy ręcznej kompilacji g++ przekaż bezwzględną ścieżkę do pliku CPP, jeśli program ma działać z innego katalogu.

Użyj świeżej paczki i pustego katalogu nagrania. Poniższe polecenia wykonaj z katalogu projektu UE. Zmień ścieżkę do kopii testowej na dysku.

```powershell
$Game = 'D:\BuildDZ8\Windows\SurvivalStarter'
$Capture = Join-Path $Game 'Saved\ValleyBattle'
if (Test-Path $Capture) { throw 'Use a fresh test package' }
$Log = Join-Path $Game 'ValleyBattle.log'
$Exe = Join-Path $Game 'Binaries\Win64\SurvivalStarter.exe'
$Options = @('/Game/Maps/SurvivalMap','-Dolina1000','-DZOrcs','-DZValleyBattle','-UseFixedTimeStep','-FPS=25','-dx11','-windowed','-RenderOffscreen','-unattended',('-abslog="' + $Log + '"'))
$Run = Start-Process $Exe -WorkingDirectory (Split-Path $Exe) -ArgumentList $Options -PassThru -Wait
if ($Run.ExitCode) { throw 'Game failed' }
python tests/portable/check_valley_battle.py $Log $Capture
if ($LASTEXITCODE) { throw 'Invalid capture' }
```

Skrypt sprawdza zakończenie starcia, trzy modele i materiały, zdarzenie głosowe, ciągłość numeracji i integralność bloków PNG oraz długość i obecność sygnału PCM. Wynik walki podaje oddzielnie. Ocena obrazu i odsłuch wymagają obejrzenia nagrania.
