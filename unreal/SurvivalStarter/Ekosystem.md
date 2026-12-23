# Dolina • ekosystem potworów

W samodzielnej grze z -Dolina1000 populacja rusza po zakończeniu kreatora. Arena -DuelArena i próby -DZCheck pozostają odizolowane. W okolicy startowej szukaj dwóch kamiennych kręgów w dodatniej ćwiartce układu Doliny (X 26,6 m i 63,4 m, Y 51 m). W pierwszym mieszkają dwie Sierpnice, w drugim trzy Krwawe ogary.

## Reguły symulacji

- 25 rejonów po dwa rywalizujące stada. Każdy z 50 wariantów bestiariusza ma jedno legowisko. Pojemność wynosi 125 osobników.
- Model pracuje w stałych krokach po 100 ms. Zegar klimatu zmienia aktywność o 19 i 6. Przy braku kontrolera klimatu przyjęto południe.
- Zasięg obrony wynosi 22 m, dla śpiącego stada 14,5 m. Pościg ograniczono do 49,5 m od środka legowiska. Głód pobudza polowanie, a udane zabicie ofiary go zmniejsza.
- Pierwszy dostępny osobnik wybiera cel dla stada. Pozostałe zachodzą go z boków. Ostrzeżenie blokuje kierunek ciosu. Obrażenia korzystają z właściwości bestiariusza. Ranny poniżej 19% HP wycofuje się i w legowisku odzyskuje 6 HP/s. Powrót zabitego osobnika następuje po 100–126 s.
- Pojawianie pełnego modelu poniżej 47 m, usuwanie powyżej 52 m. Tylko jeden wróg przechodzi do bezpośredniej walki z graczem. Zgon w walce między gatunkami nie przyznaje graczowi złota.
- Symulacja między stadami wykorzystuje współrzędne poziome i prosty rozstaw. Nie ma wyszukiwania drogi wokół budowli ani pełnych kolizji z przeszkodami. Widoczne modele korzystają z wysokości Doliny. Populacja nie jest zapisywana przy wyjściu.
- Integrację z UE należy sprawdzić w Win64. Film demonstracyjny używa lokalnego kodu populacji, siatek DZB i osobnej scenerii testowej. Przejście od zmierzchu do nocy i świtu jest przyspieszone.

## Test przenośny

Z katalogu SurvivalStarter wykonaj `g++ -std=c++17 -O2 -ISource/SurvivalStarter tests/portable/ecology_test.cpp -o eco && ./eco`. Test odtwarza 400 kroków filmu i bada kolejnych 6000 kroków.

[Osobny katalog nowych szkieletów GLB](Art/CreatureRigs.md) dokumentuje źródła i oryginalne klipy. Nie zastępuje jeszcze animowanych modeli DZB. Pliki można sprawdzić lokalnie poleceniem `python Art/CheckCreatureRigs.py folder_z_glb` z zainstalowanym NumPy.
