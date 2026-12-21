# Dzikie Ziemie • Demo 8.6 • Dolina 1 km²

Test rzeczywisty z 21 grudnia 2026 r. Wersja kodu `3cc609e02b725c438553007ff1188328cd7e7118`, UE 5.9, Win64 Development, DX11. Wszystkie poniższe obrazy pochodzą z dwóch uruchomień spakowanej gry w 1600 × 900 z renderowaniem poza ekranem. Sterowanie jest podawane przez kontroler UE. Przygotowanie scenariusza przenosi bohatera na polanę w sektorze F5. Ten test nie mierzy czasu dojścia z miejsca startu.

## Plan i zasoby

Oczekiwano mapy 10 × 10 oraz wskazania początkowych zapasów. Po M i N mapa pokazuje położenie gracza i cel. Teren ma bok 100 000 jednostek UE (1 000 m). Test trafił w siatkę terenu w 25 z 25 miejsc, w tym 0,5 m od narożników. Wysokości zgadzały się z modelem z tolerancją 10 cm.

![Plan doliny po M i N](docs/demo86/mapa.png)

Przed zbiorem w grze znajdowały się 303 stosy i 605 obiektów do wydobycia lub ścinki. Trzy stosy na polanie leżą w zasięgu 2,5 m. Po dwukrotnym U pozostało 300 stosów. Liczba sztuk drewna w plecaku wzrosła z 0 do 6, kamienia z 0 do 2. Kolejne naciśnięcie nie powieliło zawartości.

![Drewno, kamień i żywność przed zebraniem](docs/demo86/zasoby.png)

## Budowa i zapis

Po B i Y plan objął dwa pola po 2 × 2 m. Po zatwierdzeniu powstały dwie płyty o łącznej powierzchni 8 m², ze środkami oddalonymi o 200 cm. Pozostało 0 drewna i 2 kamienie. Drugi klik nie dołożył kolejnego rzędu.

![Podgląd dwóch pól przed zatwierdzeniem](docs/demo86/rzad.png)

Wczytanie przez F6 po ponownym uruchomieniu przywróciło obie płyty, ten sam rozstaw, 300 stosów, 605 obiektów i niezmienione ilości drewna oraz kamieni.

![Po ponownym uruchomieniu i F6](docs/demo86/odczyt.png)

## Powtórzenie

Po [kompilacji](Demo8.md) uruchom w katalogu Windows w PowerShell. Test używa osobnego zapisu QA.

```powershell
$exe = Join-Path $PWD 'SurvivalStarter\Binaries\Win64\SurvivalStarter.exe'
$argsQA = @('/Game/Maps/SurvivalMap','-DZCheck','-Dolina1000','-ValleyQA','-RenderOffscreen','-dx11','-ResX=1600','-ResY=900','-windowed','-nosound','-unattended','-NoSplash','-NoVSync','-NoScreenMessages','-UseFixedTimeStep','-fps=30','-benchmark','-benchmarkseconds=10')
Start-Process $exe -Wait -ArgumentList ($argsQA + @("-abslog=$PWD\NEW.log"))
Start-Process $exe -Wait -ArgumentList ($argsQA + @('-ValleyLoad',"-abslog=$PWD\LOAD.log"))
```

Z katalogu projektu podaj obie ścieżki do `python tests/portable/check_valley_log.py NEW.log LOAD.log`. Zrzuty są w SurvivalStarter/Saved w paczce. Użyj krótkich ścieżek bez spacji.

## Zakres

* Wariant jednoosobowy. Zasoby interaktywne są na polanach i przy starcie. Dekoracyjne rośliny i głazy nie dają surowców. Symbole sektorów oznaczają specjalizację terenu. Wskazówka N podaje odległość w linii prostej.
* Rzędy dotyczą podłóg i bruku. 26 przenośnych testów C++ zaliczonych (MSVC, C++17), w tym granice, 63 001 próbek terenu i rozliczenia 14 wariantów. Test gry sprawdza drewniany rząd dwóch pól.
* Oddzielna kopia HTML z tą samą zawartością webową przeszła `node build.js`, sprawdzenie zgodności plików HTML, 200 testów Node oraz dwa scenariusze Chromium (budowa i leśnictwo, adaptery ścieżek Windows, CPU). WebGL 2 nie zweryfikowano. Bez zmian MOD, stabilnego HTML i aktualizatora.
* Zaliczone też 44 pomiary kamery, obchód mentora i 4 testy widoku podczas jazdy. Tryb Dom50 po odczycie zachował 50 m², 7 okien i drzwi. Test ścinki zakończył się zebraniem po 3 sztuki drewna, kory i gałęzi. Użyte dodatkowe parametry z -DZCheck to kolejno -Dolina1000 z -CameraQA, -GuideQA lub bez dalszych opcji oraz -Dom50 z -HouseQA, -HouseQA -HouseLoad lub -TreeQA.
