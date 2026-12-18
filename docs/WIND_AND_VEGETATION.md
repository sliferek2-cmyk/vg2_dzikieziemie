# Dzikie Ziemie — wiatr i roślinność w UE 5.9

**Status: projekt do wdrożenia.** Domyślny promień aktywnej mechaniki lokalnej wynosi 150 m od gracza. Wiatr może być widoczny znacznie dalej. Wybór jakości grafiki zmienia wyłącznie prezentację. Poniższe odległości graficzne i budżety wydajności są wartościami startowymi do pomiarów.

## Jedno pole wiatru

Pogoda wyznacza kierunek, prędkość bazową oraz czas i ziarno podmuchów. Materiały próbkują to samo pole według położenia w świecie i czasu symulacji. Przesunięcie fazy wzdłuż kierunku wiatru sprawia, że fala przechodzi kolejno przez trawę, krzewy i korony. Lokalną zmienność nadają turbulencje i osłona terenu.

- Przekazuj parametry globalnie przez Material Parameter Collection. Dla każdej instancji zapisz profil gatunku, wysokość, sztywność, tłumienie, maksymalne wychylenie i niewielkie przesunięcie fazy.
- W materiale GPU użyj World Position Offset (WPO) z wagą zależną od wysokości nad podstawą. Zakotwicz korzenie. Pień i liście muszą dzielić ruch główny. Nałóż szybsze drgania końcówek tylko w pobliżu.
- Brzoza ugina się mocniej niż dąb. W sośnie akcentuj ruch wierzchołka. Odpowiedź krzewów ma być sprężysta, a trawa powinna tworzyć spójne fale.
- W pierwszym prototypie zrezygnuj z IK każdego drzewa. Blisko gracza testuj sprężyste odgięcie wybranych gałęzi po kontakcie. Łamanie gałęzi podczas wichury pozostaje opcją do osobnej decyzji.

## Odległość od gracza a odległość od kamery

Serwer mierzy dystans od gracza do podstawy drzewa. W grze wieloosobowej uwzględnia najbliższego gracza. Klient dobiera szczegółowość obrazu względem kamery. Oddalenie kamery nie może wyłączać interakcji.

| Odległość od gracza | Mechanika i stan świata |
|---|---|
| 0–20 m | Kontakt z roślinnością, obsługa ścinania i lokalnych reakcji fizycznych. |
| 20–100 m | Aktywna strefa interakcji. Kosztowne obiekty twórz na żądanie. |
| 100–150 m | Obsługa zdarzeń w pełnym zasięgu mechaniki bez aktualizacji każdego drzewa co klatkę. |
| Ponad 150 m | Uśpienie bezczynnych obiektów. Zachowaj stan, zdarzenia świata i terminy odrastania. |

Stojące drzewa grupuj według siatki, materiału i komórki świata w ISM lub HISM. Każde drzewo ma trwały identyfikator niezależny od indeksu instancji. Przy pierwszym zdarzeniu wymagającym indywidualnej fizyki zastąp instancję aktorem, zachowując transformację i stan. Po ustabilizowaniu zapisz wynik i przywróć odpowiednią reprezentację. Nie usypiaj spadającego pnia w połowie upadku. Bufor zwalniania zasobów przy granicy strefy nie może zmieniać zasięgu zasad gry.

Zsynchronizuj parametry pogody i zmiany stanu drzewa. Ruch dekoracyjnych liści obliczaj lokalnie. Jakość grafiki nie zmienia kolizji, przesłon istotnych dla skradania, dostępności drewna, odrastania ani wpływu wiatru na pociski i ogień.

## Ustawienia → Grafika → Roślinność i wiatr

| Parametr | Niska | Średnia | Wysoka | Ultra | Kinowa |
|---|---:|---:|---:|---:|---:|
| Szczegółowy ruch gałęzi | 10 m | 25 m | 50 m | 100 m | 150 m |
| Drgania liści | 5 m | 15 m | 30 m | 60 m | 100 m |
| Falowanie trawy | 20 m | 40 m | 80 m | 120 m | 180 m |
| Wizualna reakcja trawy na kontakt | wył. | 3 m | 8 m | 15 m | 25 m |
| Dynamiczne cienie roślin | 20 m | 50 m | 100 m | 150 m | 250 m |
| Maksymalny zasięg animacji wiatru | 100 m | 200 m | 350 m | 600 m | 1000 m |
| Gęstość dekoracyjnej trawy | 25% | 50% | 75% | 100% | 100% |

Po przekroczeniu zasięgu gałęzi zachowaj tańszy ruch całej korony. Powyżej 150 m pozostaje wyłącznie uproszczone kołysanie, o ile pozwala na to wybrany profil. Po 600 m tylko profil kinowy zachowuje minimalny ruch do 1000 m. Wygaszaj warstwy płynnie przed ich progami. Koniec animacji nie usuwa drzewa z obrazu. Dla odległych modeli wybierz materiał bez WPO i sprawdź koszt odświeżania cieni.

Opcjonalna jakość adaptacyjna może ograniczać kolejno odległe cienie, drgania liści i gęstość trawy. Przywracaj je z opóźnieniem po ustabilizowaniu czasu klatki. Proponowane cele to 30, 60, 90 i 120 FPS oraz tryb bez limitu.

## Plan weryfikacji

1. Na tej samej trasie, z tym samym ziarnem i pogodą, porównaj 1000, 5000 i 10 000 drzew. Odnotuj liczbę widocznych instancji, aktywnych aktorów, rozdzielczość, sprzęt i ustawienia cieni.
2. Dla każdego profilu porównaj wyłączone WPO, ruch koron oraz pełną animację. Po rozgrzaniu zapisz medianę i 95. percentyl czasu klatki, wątku gry, renderowania i GPU, a także VRAM, liczbę wywołań rysowania i koszt Virtual Shadow Maps. Powtórz próbę z wyłączonymi cieniami.
3. Dla 1000 drzew przy 1080p i celu 60 FPS sprawdź dodatkowy koszt wiatru względem statycznej sceny. Wstępny cel to poniżej 0,5 ms CPU i 1,5 ms GPU. Nie są to wyniki benchmarku ani budżet całego lasu.
4. Przejdź w obie strony przez 149, 150 i 151 m. Przetestuj zmianę jakości podczas ścinania, odejście drugiego gracza, zapis i ponowne wczytanie. Wyklucz podwójne kolizje, powielanie łupów i reset odrastania.
5. Nagraj porównanie w UE z widocznym dystansem i ustawieniem jakości. Dotychczasowe filmy z doliną, także wersja nocna, są wizualizacjami offline. Nie potwierdzają działania mechaniki ani wydajności w UE.

## Materiały techniczne

- [Instancjonowanie siatek w Unreal Engine](https://dev.epicgames.com/documentation/unreal-engine/instanced-static-mesh-component-in-unreal-engine?application_version=5.9)
- [Virtual Shadow Maps i koszt zmian geometrii](https://dev.epicgames.com/documentation/unreal-engine/virtual-shadow-maps-in-unreal-engine?application_version=5.9)
- Jako punkt odniesienia dla Valheim służą [katalog materiałów Jötunn](https://valheim-modding.github.io/Jotunn/data/prefabs/material-list.html) i [obserwacje autorów HomesteadPack](https://thunderstore.io/c/valheim/p/MrXFox/HomesteadPack/changelog). Opisują shader roślinności i parametry wysokości, amplitudy oraz prędkości kołysania. Nie potwierdzają stosowania IK gałęzi.
