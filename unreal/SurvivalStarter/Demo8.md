# Dom w dolinie • Demo 8 • Unreal Engine 5.9

Wersja testowa solo na Windows x64, oparta na Demo 7 (#103). Osobna od gry HTML i jej aktualizatora. Projekt zawiera mapy, materiały, katalog ikon i dane wierzchowca. Nie wymaga ręcznego importu grafik ani poprzedniej wersji dema.

## Kompilacja w Windows

Użyj UE 5.9, Visual Studio z obsługą gier w C++ i Windows SDK. Wybierz krótki katalog bez spacji i pusty katalog docelowy. W PowerShell wykonaj

```powershell
git clone --branch codex/ue59-materialy-demo8 --single-branch https://github.com/sliferek2-cmyk/vg2_dzikieziemie.git D:\RepoDZ8
Set-Location D:\RepoDZ8\unreal\SurvivalStarter
.\Build-Demo8.ps1 -EngineRoot 'D:\EPIC\UE_5.9' -Archive 'D:\BuildDZ8'
& 'D:\BuildDZ8\Windows\0-Dom-50m2.bat'
```

Dostosuj EngineRoot do katalogu zawierającego Engine. Z archiwum samego projektu zacznij w katalogu pliku SurvivalStarter.uproject i pomiń pierwsze dwie komendy. Skrypt buduje edytor i grę Development, pakuje obie mapy, kopiuje pliki DZRide.bin oraz Catalogue0–6.bgra i przygotowuje trzy skróty. Przenoś cały katalog Windows.

Opcja `-Tests` w x64 Developer PowerShell z dostępem do cl.exe uruchamia wszystkie testy C++ z tests/portable. Dodatkowy test startu wymaga Pythona 3 i kompilatora C++17.

```powershell
python .\tests\portable\test_startup.py
```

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
