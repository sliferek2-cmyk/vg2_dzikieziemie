# Dzikie Ziemie — standard pełnoskalowych ruin (1–2 km)

Decyzja właściciela: duże, eksplorowalne kompleksy ze strefami potworów,
bossami, skrytkami i rozgałęzieniami. Rysunki R01–R20 (#91) oraz modele
testowe (#90) pozostają **modułami i próbami układu**, a nie docelowym rozmiarem.

## Skala
- Dla pełnej lokacji docelowo 1000–2000 m maksymalnej rozpiętości poziomej
  (najdłuższy wymiar obwiedni kompleksu). Suma chodników jest osobną metryką
  i może przekraczać 2 km. To nie oznacza 1–2 km jednolitego budynku ani
  skalowania drzwi i postaci. Małe wejścia, strażnice i poszczególne komnaty
  pozostają w naturalnej skali człowieka.
- Co 100–180 m projektować interesujący punkt, rozgałęzienie lub zmianę
  przestrzeni; nie wymuszać kilometrów pustego marszu. Wprowadzać skróty,
  bezpieczne miejsca i powrót niezależny od pokonania bossa. Wyznaczać
  poziomy wg funkcji ruin, nie kopiować mechanicznie głębokości R11.
- Rozmieszczanie ręczne w świecie przez punkt wejścia, orientację i obwiednię
  rezerwacji terenu. Podziemny kompleks może wychodzić poza obwiednię
  widocznej ruin budynku. Nie generować tuneli w nieprzygotowanej geometrii.

## Wzór R11-MACRO — Stara kopalnia
Projekt graficzny: cztery poziomy 0 / -30 / -90 / -150 m, plan sektorów
rozciąga się 1500 m w osi głównej i 650 m w drugiej. 27 węzłów, cztery
połączenia pionowe (trzy główne szyby oraz droga ewakuacyjna), dwie pętle
eksploracyjne lub więcej, dwa tajne schowki, trzy punkty odpoczynku,
trzy zwykłe strefy potworów, dwie elitarne, miniboss i boss główny.
Są to punkty logiczne, nie rzeczywiste ilości pomieszczeń lub spawnu.
- Powierzchnia: zrujnowana osada górników i wejście, przygotowanie pochodni.
- -30 m: magazyny, warsztat, główna galeria, odgałęzienie powrotne.
- -90 m: żyły minerałów, gniazda, zawalisko, schowki, miniboss **Ślepy
  Sztygar** (nazwa robocza), odpoczynek przed głębokim szybem.
- -150 m: zapomniane tunele, ukryty relikt, arena 36 × 32 × 12 m,
  boss **Strażnik Głębin** (nazwa robocza) i nagroda.
- Trasy, strefy i bramy liczą się od współrzędnych lokalnych; pionowe
  połączenia o 30–60 m wymagają podziału, podestów lub mechanizmu windy.
  Nie projektować zeskoku w miejsce funkcjonalnej drabiny.

## Przyszłe systemy rozgrywki
1. Wrogowie zależni od biomu i poziomu trudności, wyznaczane strefy patroli,
   gniazd, pojedynczych elit i bossów; rozdzielone od bezpiecznych punktów.
2. Boss: osobna arena, czytelne ataki i miejsce na unik, wejście i awaryjne
   wyjście, przewidywalne resetowanie walki; nagroda tylko raz na dany cykl.
3. Losowanie skrytek z deterministycznego ziarna lokacji. Stan otwarcia,
   pokonanych bossów i odkrytych skrótów zapisywany autorytatywnie; LAN
   bez powielania nagród. Tajne skrytki nie blokują zwykłego wyjścia.
4. Fabuła i „naucz się → stwórz”: wskazówki, przepisy, zasoby, narzędzia
   do otwierania przejść oraz ślady obcych cywilizacji. Nie wszystkie ruiny
   muszą prowadzić bezpośrednio do portalu.
5. Docelowo piętra/tunele podzielone na sektory ok. 128 m, budżety per sektor,
   aktywacja AI w istotnych sektorach, instancjonowane moduły, streaming,
   oddzielne obszary nawigacji, zachowanie stanu przy wyładowaniu. Dla RTX
   4060 mierzyć rzeczywisty czas klatki CPU/GPU, VRAM, obciążenie I/O i
   kolizje; nie deklarować FPS na podstawie planu.

## Kryteria wdrożenia
- Topologia: niezależny powrót bez bossa, osiągalne wszystkie komnaty,
  brak obowiązkowych tajnych przejść, połączenia pionowe bez przesunięcia.
- Następnie odrębne testy geometrii i PIE: przejście całej trasy, kolizje,
  drabiny/windy, zakleszczenia, AI/navmesh, zapis/odczyt po wyładowaniu,
  walka i nagrody, LAN, profil wydajności i rzeczywiste wideo 10–30 s.
- Dane R11: `ruin-design/r11_macro.json`. Walidator sprawdza abstrakcyjny
  graf, obwiednię i bramy, nie fizyczne przejście w Unreal.
- To projekt do implementacji, nie aktualizacja gry. Nie zmieniono kodu UE,
  instalatora ani map; nie uruchamiano Windows UE.
