# Demo 8.8 • bohater w świecie i ścinka

Wybierz bohatera i zatwierdź Enter. F10 włącza widok zza pleców. F9 uruchamia piaskownicę na czas sesji. Na otwartej przestrzeni F8 przywołuje jedno zwierzę w pobliżu. Spójrz na nie z odległości do 2,9 m i naciśnij E, by wsiąść. Na ziemi naciśnij E, by zsiąść. F8 w siodle nie zrzuca gracza. Po zmianie pozycji wierzchowiec pojawia się od razu. Nie ma autonomicznego dobiegania ani zapisu pozycji zwierzęcia. Kamera po zejściu wraca do poprzedniego widoku pieszego. Wygląd i ubranie pochodzą z aktywnego profilu, a nogi i ramiona jeźdźca są ustawiane proceduralnie. Kolizje postaci i wysokość oczu zachowują ustawienia gry. Wspinaczka używa osobnego modelu.

W grze solo drzewo pada w kierunku od gracza po ostatnim ciosie toporem. Pień dopasowuje się do podłoża wzdłuż własnej osi, po kontakcie lekko odbija. Czas przewrócenia i łupy pozostają zgodne z wcześniejszym zapisem. To uproszczenie modelu z tree_physics.js. Brakuje swobodnego toczenia, tarcia i zderzeń całej korony.

W spakowanym Win64 wykonaj osobno dwa przebiegi na SurvivalMap, z osobnymi logami. Pierwszy używa -DZCheck -Dolina1000 -HeroQA, drugi -DZCheck -Dom50 -TreeQA. Dodaj -RenderOffscreen -dx11 -ResX=1600 -ResY=900 -windowed -nosound -unattended -NoSplash -NoVSync -NoScreenMessages -UseFixedTimeStep -fps=30 -benchmark -benchmarkseconds=10 i -abslog z pełną ścieżką. Sprawdź logi poleceniem `python tests/portable/check_hero_log.py HERO.log TREE.log`. Testy używają klawiszy w grze po ustawieniu profilu.

Wariant publiczny używa profili dostępnych w #110. Do przetestowania wilka bez lokalnego profilu orka dodaj -WolfQA do pierwszego przebiegu z -DZCheck. Zawartość lokalnego pakietu Rody Doliny nie jest częścią repozytorium.

## Dolina 1 km² • Demo 8.6 • Unreal Engine 5.9

Wersja testowa solo na Windows x64, oparta na Demo 8.5 (#109). Osobna od gry HTML i jej aktualizatora. Projekt zawiera mapy, materiały, katalog ikon i dane wierzchowca. Nie wymaga ręcznego importu grafik ani poprzedniej wersji dema.

## Zasoby i łąki w dolinie 1 km²

W nowej grze generator doliny rozmieszcza 1000 aktywnych punktów zamiast 600.
W każdym sektorze zachowano sześć punktów na polanie. Około 21–37 m od jej
środka szukaj jeszcze sosny, kamienia, żelaza i miedzi, po jednym w każdej
ćwiartce sektora. Klawisz N wskazuje najbliższe źródło wybranego zasobu.
Liczba stosów na ziemi pozostaje bez zmian (303). F6 odtwarza stan zapisu,
więc wczytanie starszej gry nie doda punktów do już zabudowanej doliny.

Trawa rośnie kępami na trójkątach podłoża, a w lesie pojawiają się paprocie.
Liczba prób rozmieszczenia kęp przy otwieraniu mapy to 42, 68, 94 lub 120 tys.
zależnie od jakości roślinności. Podmuchy poruszają wierzchołkami trawy
w kierunku zgodnym z sosnami. Parametr `-NoTreeIK` wyłącza oba efekty.

## Wiatr w sosnach

Po zbudowaniu tej wersji uruchom `3-Dolina-1km.bat`. Ugięcie pni jest domyślnie aktywne w dolinie 1 km². Siła zależy od pogody, a zasięg dokładnych obliczeń od jakości roślinności. [Porównanie offline, ustawienia i procedura testu w UE](Demo86-TreeWind.md).

## Kompilacja w Windows

Użyj UE 5.9, Visual Studio z obsługą gier w C++ i Windows SDK. Wybierz krótki katalog bez spacji i pusty katalog docelowy. W PowerShell wykonaj

```powershell
git clone --branch codex/ue59-postac-i-scinka --single-branch https://github.com/sliferek2-cmyk/vg2_dzikieziemie.git D:\RepoDZ8
Set-Location D:\RepoDZ8\unreal\SurvivalStarter
.\Build-Demo8.ps1 -EngineRoot 'D:\EPIC\UE_5.9' -Archive 'D:\BuildDZ8'
& 'D:\BuildDZ8\Windows\3-Dolina-1km.bat'
```

Dostosuj EngineRoot do katalogu zawierającego Engine. Z archiwum samego projektu zacznij w katalogu pliku SurvivalStarter.uproject i pomiń pierwsze dwie komendy. Skrypt buduje edytor i grę Development, pakuje obie mapy, kopiuje pliki DZRide.bin oraz Catalogue0–6.bgra i przygotowuje cztery skróty. Przenoś cały katalog Windows.

Opcja `-Tests` w x64 Developer PowerShell z dostępem do cl.exe uruchamia wszystkie testy C++ z tests/portable. Dodatkowy test startu wymaga Pythona 3 i kompilatora C++17.

```powershell
python .\tests\portable\test_startup.py
```

## Demo 8.6 • dolina, zasoby i budowa osady

Uruchom `3-Dolina-1km.bat` i zatwierdź postać. To osobny wariant SurvivalMap z parametrem `-Dolina1000`. Zapis F5 i wczytanie F6 mają osobny slot. Pierwsze zapasy leżą na drodze 8 m przed graczem.

* M otwiera plan 10 × 10 sektorów. Jeden sektor ma bok 100 m. Złoty znacznik to gracz, błękitne punkty to budowle. Symbol w polu oznacza przeważający zasób, także po jego wyczerpaniu.
* N przełącza szukanie pakunków, drzewa, kamienia, żelaza i miedzi, po czym wyłącza wskazówkę. Kierunek i odległość dotyczą najbliższego dostępnego celu w linii prostej. W plecaku N zachowuje dotychczasową funkcję.
* U zbiera widoczne pakunki do 2,5 m. Po zapełnieniu plecaka reszta zostaje na ziemi. Na polanach używaj topora (5) albo kilofa (6), przytrzymaj LPM i zbierz urobek przez E. Dekoracje poza punktami wydobycia nie dostarczają surowców.
* B uruchamia budowanie bez darmowego drewna w tej dolinie. F otwiera katalog. Dla podłóg i bruku Y wybiera 1–3 pola, R obraca, Q zmienia materiał. LPM zatwierdza cały rząd po kontroli podłoża, kolizji i kosztu. Na zboczu wybierz bardziej płaski fragment.
* Do testu w dwóch kolejnych uruchomieniach użyj `-DZCheck -Dolina1000 -ValleyQA` oraz dodatkowo `-ValleyLoad` w drugim procesie. Użyj różnych plików `-abslog` i sprawdź je przez `python tests/portable/check_valley_log.py NEW.log LOAD.log`. Test korzysta z osobnego zapisu. Na potrzeby próby przemieszcza postać na polanę.

## Demo 8.5 • kamera na wysokości oczu

W zwykłym widoku pieszym kamera korzysta z punktu oczu postaci w Unreal. Mysz obraca widok wokół tego punktu, a kółko zmienia poziome pole widzenia od 65° do 105° (domyślnie 90°). Kucanie obniża kamerę. F10 i F8 zachowują zewnętrzny widok z regulacją odległości. Tryb budowania i wspinaczka mają osobne ustawienia.

Test w spakowanej grze przełącza widok, obraca kamerę od −75° do +88°, zmienia przybliżenie i kuca. Mierzy wysokość nad powierzchnią pod bohaterem i odległość kamery od punktu oczu. Wykonaj z katalogu projektu. Powtórz z dodatkowym parametrem -Dom50, aby sprawdzić także start w świecie z domem.

```powershell
$exe = 'D:\BuildDZ8\Windows\SurvivalStarter\Binaries\Win64\SurvivalStarter.exe'
$log = Join-Path $env:TEMP 'dz-camera85.log'
& $exe /Game/Maps/SurvivalMap -DZCheck -CameraQA -RenderOffscreen -dx11 -ResX=1600 -ResY=900 -windowed -nosound -unattended -NoSplash -NoVSync -NoScreenMessages -UseFixedTimeStep -fps=30 -benchmark -benchmarkseconds=23 "-abslog=$log" | Out-Null
python tests/portable/check_camera_log.py $log
```


## Demo 8.4 • obchód doliny

W trybie solo po wyjściu z kreatora mentor wita gracza gestem i rusza w stronę ścieżki. Zatrzymuje się na poboczu, pochyla się i rozgląda. Wraca tą samą drogą. W deszczu, śniegu i nocą zawraca wcześniej. To lokalna trasa przy miejscu startu, bez symulacji całej osady. Postoje przy zasobach są wizualne i nie zużywają materiałów gracza.

Podejdź na mniej niż 2 m i patrz na niego. Mentor zaczeka na rozmowę pod E. Po odejściu gracza dokończy odpowiedź i ruszy dalej. Położenie celu zadania jest pobierane z poruszającego się aktora. Przed każdym krokiem sprawdzane są podłoże i przeszkody. Po zablokowaniu przejścia mentor próbuje wrócić po swoich śladach. Pozycja obchodu jest lokalna dla sesji. W grze sieciowej i poza doliną nie aktywujemy tej trasy.

Test Win64 rozpoczyna rozmowę w czasie marszu, odsuwa gracza i przełącza pogodę. Zapisuje kolejne położenia w logu. Wariant z dodatkowym -GuideFilm wykonuje serię 640 zrzutów w Saved z nieruchomego punktu obserwacji bez rozmowy. Używaj go osobno w pustym katalogu testowym.

```powershell
$exe = 'D:\BuildDZ8\Windows\SurvivalStarter\Binaries\Win64\SurvivalStarter.exe'
$log = Join-Path $env:TEMP 'dz-guide84.log'
& $exe /Game/Maps/SurvivalMap -DZCheck -GuideQA -RenderOffscreen -dx11 -ResX=1600 -ResY=900 -windowed -nosound -unattended -NoSplash -NoVSync -NoScreenMessages -UseFixedTimeStep -fps=30 -benchmark -benchmarkseconds=34 "-abslog=$log" | Out-Null
python tests/portable/check_guide_log.py $log
```


## Demo 8.3 • spotkanie z mentorem

Uruchom 1-Dolina.bat, w kreatorze wciśnij Enter. Panel zadania pokazuje odległość i kierunek. Podejdź do siwego mężczyzny w turkusowej tunice na mniej niż 2 m, wyceluj w tułów i naciśnij E. Zadanie zmieni się z „A stranger in the valley” na „Gifts of the forest”. W razie wątpliwości sprawdź dziennik pod J.

Mentor korzysta z istniejącego modelu R1 i materiału AvatarV1. Kolizja zapytań i kontrola widoczności pozostają oddzielne od wyglądu. Przy braku materiału wraca prosty model zastępczy. Wersja nie zawiera animacji mowy.

Test w spakowanej grze solo, uruchamiany z katalogu projektu. Wymaga Pythona 3. W katalogu Saved obok Binaries w spakowanej grze znajdziesz mentor.png i mentor-after.png.

```powershell
$exe = 'D:\BuildDZ8\Windows\SurvivalStarter\Binaries\Win64\SurvivalStarter.exe'
$log = Join-Path $env:TEMP 'dz-mentor83.log'
& $exe /Game/Maps/SurvivalMap -DZCheck -MentorQA -RenderOffscreen -dx11 -ResX=1600 -ResY=900 -windowed -nosound -unattended -NoSplash -NoVSync -NoScreenMessages -UseFixedTimeStep -fps=30 -benchmark -benchmarkseconds=10 "-abslog=$log" | Out-Null
python tests/portable/check_mentor_log.py $log
```


## Demo 8.2 • sosny i opady

Uruchom **1-Dolina.bat**, w kreatorze naciśnij Enter. Klawisz O przełącza kolejno deszcz, śnieg, wiatr, słońce i pogodę automatyczną. F8 włącza jazdę. Przy sośnie zejdź z konia, wybierz topór klawiszem 5 i uderzaj LPM w pień. Po upadku drzewa podziel kłodę i zbierz zasoby klawiszem E.

Nowy model SM_GladePine82 korzysta z osobnych powierzchni Bark i Needles. Źródło składa się z 11 076 trójkątów po podziale ścian czworokątnych. Oryginalny model SM_GladePine pozostaje w projekcie jako zapasowy oraz jako wzorzec osi dla pozostałych obiektów. Model drzewa służy do wyświetlania. Kolizja ścinki jest nadal wyznaczana przez pień. Opady używają tej samej puli 720 instancji, zmieniają wielkość zależnie od odległości od kamery i mają zróżnicowane prędkości. To lokalny efekt wizualny, bez symulacji pokrywy śnieżnej.

Do zwykłej kompilacji wystarczą gotowe zasoby. W kopii roboczej do odtwarzania brakującego modelu użyj Art/ImportPine.py, a do materiałów Art/PineMaterials.py. Użyj takiego samego polecenia UnrealEditor-Cmd jak dla ValleyMaterials.py poniżej. ImportPine nie nadpisuje istniejącego modelu. Pliki źródłowe OBJ i MTL można odtworzyć funkcją export_obj z Art/PineGeometry.py. PineMaterials wczytuje maskę widoczności jeźdźca z RideMaterials.py. Po edycji maski uruchom oba generatory.

Przed przekazaniem wykonaj również `python tests/portable/test_pine.py` i test przejazdu opisany niżej. W logu oczekiwane są SM_GladePine82 oraz SoftRain, SoftSnow i SoftWind. W Saved znajdziesz również kadr z deszczem ride154.png.

## Widoczność w lesie

Uruchom **1-Dolina.bat** i po wejściu do świata naciśnij **F8**. Przejedź obok sosny i obróć kamerę tak, żeby drzewo znalazło się pomiędzy nią a jeźdźcem. Bliskie drzewa na linii widoku zanikają w całości. Po ponownym F8 wracają standardowe materiały. Funkcja działa w lokalnym trybie solo podczas jazdy. Nie zmienia kolizji, odrastania ani kosztów budowy.

Gotowe materiały M_RideLeaves, M_RideBark, M_RideNeedles oraz M_RidePineLog są w Content/SurvivalArt/Materials. Do zwykłej kompilacji wystarczy Build-Demo8.ps1. Przy pracy nad wariantami uruchom Art/RideMaterials.py w edytorze UE tak jak opisany niżej generator doliny. Skrypt tworzy brakujące warianty na podstawie materiałów źródłowych. W istniejących wariantach aktualizuje kod maski. Nie przenosi automatycznie późniejszych zmian koloru lub faktury z materiału bazowego.

### Powtarzalny przejazd

Poniższy przykład zakłada katalog projektu jako bieżący. Dostosuj katalog wydania do argumentu Archive i uruchom na świeżej kopii testowej.

```powershell
$exe = 'D:\BuildDZ8\Windows\SurvivalStarter\Binaries\Win64\SurvivalStarter.exe'
$env:DZ_RIDE_LOG = Join-Path $PWD 'Saved\forest-ride.log'
New-Item -ItemType Directory -Force Saved | Out-Null
& $exe /Game/Maps/SurvivalMap -DZCheck -RenderOffscreen -dx11 -ResX=1600 -ResY=900 -windowed -nosound -unattended -NoSplash -NoVSync -NoScreenMessages -UseFixedTimeStep -fps=30 -benchmark -benchmarkseconds=22 "-abslog=$env:DZ_RIDE_LOG" | Out-Null
python .\tests\portable\test_forest_view.py
```

Porównaj ride103.png i ride201.png z katalogu SurvivalStarter/Saved w wydaniu. Test logu sprawdza prędkość, tryb jazdy, liczbę zmienionych materiałów i ich przywrócenie. Do oceny wyglądu potrzebne są też rzeczywiste kadry z gry.

## Rozgrywka

- **0-Dom-50m2.bat** uruchamia dolinę z parametrem `-Dom50`. W kreatorze Enter rozpoczyna nową sesję. Idź prosto, podejdź do drzwi i wciśnij E. Żeby je zamknąć, celuj w ościeżnicę. E przełącza też świeczniki. F5 zapisuje, F6 wczytuje z kreatora po ponownym uruchomieniu tego samego scenariusza. Esc otwiera menu.
- **1-Dolina.bat** uruchamia zwykłą dolinę z oddzielnym zapisem.
- **2-Tunele-R11.bat** uruchamia mapę testową kopalni bez trwałego zapisu.

Dom powstaje automatycznie, bez wydawania surowców. Po obrysie płyt ma 5 × 10 m. Powierzchnia użytkowa jest mniejsza o ściany. Dziesięć płyt 2 × 2 m i pięć płyt 1 × 2 m daje 50 m². Budynek ma 7 otwartych okien, drzwi i 16 elementów wyposażenia. Skrzydło drzwi znika po otwarciu. Meble służą do wystroju. Specjalnych połówek i profili dachu nie można odtworzyć z katalogu po rozbiórce. Nowa sesja przywróci dom.

Na drzewach do ścinki widoczna jest kora, a na pniu i kłodzie po ścięciu widać słoje. Użyj topora (5, LPM), podziel kłodę i zbierz surowce (E). Zapis v5 przechowuje warianty domu, a odczyt obsługuje formaty v1–v4. Zachowaj kopie starszych zapisów.

[Pełne sterowanie i ograniczenia](Demo8-sterowanie.txt) · [Źródła materiałów i licencje](Demo8-assets.md)

## Materiały Demo 8

Projekt ma gotowe pliki .uasset. Przy zwykłej kompilacji nie uruchamiaj generatora. Wersja 8 używa tekstur z poprzedniego wydania, zmienia sposób ich nakładania i oświetlenie. Grunt w dolinie miesza dwa rozmiary detalu i zmienia odcień wraz z położeniem. Na dachu widać przesunięte względem siebie rzędy gontu. Słoje na ściętym pniu są filtrowane zależnie od odległości od kamery.

W ustawieniach projektu wybrano TSR, filtrowanie anizotropowe 16×, łagodne wyostrzenie, mniejszą poświatę i brak domyślnego rozmycia ruchu. W wersji Development wyłączono kolidujące skróty diagnostyczne F1–F5 oraz zrzut pod F9. F5 ma zapisać grę przy zachowaniu normalnego oświetlenia. Zmiany dotyczą też zwykłej doliny. W kopalni sprawdź jasność osobno.

### Praca nad materiałami

Po zbudowaniu edytora z poziomu katalogu projektu można odtworzyć wszystkie 13 materiałów. Polecenie nadpisuje wskazane materiały. Uruchom je tylko w roboczej kopii projektu z zapisanymi zmianami.

```powershell
$engine = 'D:\EPIC\UE_5.9'
& "$engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\SurvivalStarter.uproject" -run=pythonscript "-script=$PWD\Art\ValleyMaterials.py" -AllowCommandletRendering -dx11 -RenderOffscreen -unattended -nosound -NoSplash -NoP4
python .\tests\portable\test_valley_materials.py
```

Skrypt korzysta z istniejących map w Content/SurvivalArt/Textures. Test porównuje referencje do map i kod shaderów z zapisanymi materiałami. Wymaga Pythona 3. Zawsze sprawdź też komunikaty kompilatora shaderów podczas pakowania i ujęcia z gry. Nie dołączaj do commitu lokalnych ustawień wygenerowanych przez edytor.
