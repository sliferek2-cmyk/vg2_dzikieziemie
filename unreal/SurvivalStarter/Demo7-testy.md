# Demo 7 • dom 50 m² i ścinka drzew

Test rzeczywisty z 20.12.2026. Kod i zasoby `5f8f16ffd39649f808b601db7490d53088890d97` na bazie #102. Windows 11, Unreal Engine 5.9, Win64 Development, DX11, RTX 4060, 1600 × 900. Zrzuty ze spakowanej gry, z HUD na pierwszym ujęciu i ukrytym interfejsem na detalach.

| Próba | Oczekiwany wynik | Obserwacja |
|---|---|---|
| [Nowa sesja](docs/demo7/dom.png) | Dom przed bohaterem | 62 obiekty, podłoga i pokrycie po 50,00 m², 5 połówek, 7 okien, 1 drzwi, 3 zapalone świeczniki |
| [Wejście](docs/demo7/wejscie.png) | E odblokowuje przejście, okno ma parapet | Kolizja drzwi 1 → 0, otwór okna wolny, parapet blokuje. Po przejściu pozycja X wynosiła −83,6 cm przy progu −250 cm |
| [Wczytanie i wyposażenie](docs/demo7/wnetrze.png) | F5 zapisuje, F6 w kolejnej sesji odtwarza budynek | Zapis i odczyt zwróciły 1. Wszystkie liczniki domu zgodne. Wejście nadal działa |
| [Drzewo](docs/demo7/drzewo.png) i [ścięty pień](docs/demo7/scinka.png) | Kora na drzewie i kłodzie, słoje na cięciu, zasoby do zebrania | Materiał M_PineLog, pień pozostał. Po podziale kłody i E po 3 sztuki drewna, kory i gałęzi |

## Odtworzenie

1. [Zbuduj projekt](https://github.com/sliferek2-cmyk/vg2_dzikieziemie/blob/029b2688a1237b844ddacae5def663827a56b2a9/unreal/SurvivalStarter/Demo7.md). Sprawdzono czystą kompilację edytora, gry i BuildCookRun. Zestaw C++ uruchomiono osobno przez MSVC z /std:c++17, /utf-8 i /I dla Source/SurvivalStarter. Przeszły 22 programy, w tym geometria domu, migracje zapisów v1–v5 i rozdziały II–III. Przeszedł też `python tests/portable/test_startup.py`.
2. W świeżo rozpakowanej grze uruchom trzy razy poniższe polecenie, za każdym razem z innym zestawem dodatkowych parametrów w podanej kolejności. Użyj osobnego katalogu do testów ze względu na zapis.

```powershell
.\SurvivalStarter\Binaries\Win64\SurvivalStarter.exe /Game/Maps/SurvivalMap -DZCheck -Dom50 -RenderOffscreen -dx11 -ResX=1600 -ResY=900 -windowed -nosound -unattended -NoSplash -NoVSync -NoScreenMessages -UseFixedTimeStep -fps=30 -benchmark -benchmarkseconds=10 -HouseQA -ShowTestHUD
```

Zastąp dwa ostatnie argumenty kolejno przez `-HouseQA -HouseLoad` oraz `-TreeQA`. W logach szukaj HouseQA i TimberQA. Wszystkie trzy procesy zakończyły się kodem 0 zarówno w katalogu wydania, jak i po rozpakowaniu ZIP. Użyto automatycznych wejść i ustawień kamery. Test nie obejmuje ręcznego stawiania domu ani wszystkich funkcji gry.

3. W osobnej kopii niezmienionej części HTML wykonano `node build.js`, porównano SHA-256 obu wynikowych HTML i uruchomiono `node --test *.test.js` (200/200). Przeszły forestry_browser_test.py i browser_test.py. Kopie testów użyły Chromium z Playwright zamiast ścieżki linuksowej. Test renderera CPU nie weryfikuje WebGL 2.

Wydanie lokalne Dzikie-Ziemie-Demo7-Win64.zip ma SHA-256 `68125f1b931e853550357d766ddd27807d1e7bdbc9c0b8676eedb8e4182aec44`. ZIP nie zawiera zapisów, logów ani zrzutów. To odrębne demo UE bez zmian w stabilnej grze, katalogu MOD i aktualizatorze.
