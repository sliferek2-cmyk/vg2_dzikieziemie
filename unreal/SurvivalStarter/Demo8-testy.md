# Demo 8 • test materiałów doliny

20.12.2026 • Win64 Development • Unreal Engine 5.9 • DX11 • RTX 4060 • 1600 × 900. Test rzeczywisty z gry. Kod i zasoby `d52fcca8cea619f4336ab1671caa9073b28cdb56` na bazie #103, `029b2688a1237b844ddacae5def663827a56b2a9`. Zrzuty porównawcze Demo 7 z tego samego scenariusza i ustawień kamery.

| Próba | Demo 7 | Demo 8 | Wynik |
|---|---|---|---|
| Dom i dolina | [przed](docs/demo7/dom.png) | [po](docs/demo8/dom.png) | Zamiast kratki na stokach widać zmienne odcienie gruntu. Widoczny gont i ciemniejsze belki |
| Wnętrze | [przed](docs/demo7/wnetrze.png) | [po](docs/demo8/wnetrze.png) | Po odczycie widoczne słoje, różne materiały podłogi i stołu oraz trzy światła |
| Ścinka | [przed](docs/demo7/scinka.png) | [po](docs/demo8/scinka.png) | Na kłodzie widać słoje, skały mają zróżnicowane zabarwienie |
| F5 | W logu występowało przełączenie na ShaderComplexity | [po zapisie](docs/demo8/zapis.png) | Oświetlenie zachowane. Brak zmiany trybu w logu |
| Jazda | — | [przeszkoda](docs/demo8/jazda.png) | W jednym z kadrów drzewo zasłania jeźdźca. Do poprawy |

## Zakres sprawdzenia

- [Build-Demo8.ps1](Demo8.md) zbudował edytor, grę i obie mapy. BuildCookRun zakończył się sukcesem. Nie stwierdzono błędów kompilacji materiałów. Cztery testy `python tests/portable/test_valley_materials.py`, 22 programy C++ MSVC oraz test startu przeszły.
- Po uruchomieniu gry [według procedury z Demo 7](Demo7-testy.md) F5 zapisał, F6 odtworzył 62 elementy domu. Po E drzwi przestały blokować przejście. Po ścince zebrano po trzy jednostki drewna, kory i gałęzi.
- Archiwum Win64 przeszło kontrolę CRC. Po rozpakowaniu przeprowadzono dodatkowe próby z `-DZCheck` w dolinie i na mapie R11SecretTest. Pięć uruchomień zwróciło 0. Kopalnię sprawdzono przy wejściu, bez przejścia całej trasy. Geometria modeli pozostaje uproszczona. Nie mierzono wydajności na innych kartach.
- Bez zmian w HTML. W osobnej kopii node build.js utworzył dwa identyczne HTML, node --test *.test.js dał 200/200. Oba testy Chromium przeszły z dostosowaniem ścieżki do przeglądarki w Windows. Test CPU nie sprawdza WebGL 2.

SHA-256 paczki Win64 `e8c2b7b986f71c3489b44094a9a5e771e09129f9abea8ec528aada7e71e85d60`.
