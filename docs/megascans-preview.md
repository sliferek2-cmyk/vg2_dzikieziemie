# Megascans — prywatny prototyp grafiki (nie jest wydaniem ani MOD-em)

Kod obsługuje lokalne skany GLB 2.0 z osadzonymi materiałami PBR przez oficjalny GLTFLoader Three.js, tylko w osobnym podglądzie offline. Nie pobiera automatycznie licencjonowanych zasobów. Nie ma w repo żadnych modeli Megascans ani ich tekstur. Licencja: https://www.fab.com/eula?lang=pl — bez samodzielnej publicznej redystrybucji. Pobierz legalnie wybrane modele z Fab, akceptując właściwą licencję.

| Plik lokalny | Proponowany model |
|---|---|
| rock-forest.glb | [Mossy Rock](https://www.fab.com/listings/c0f1969a-308f-425c-9f2b-d81e59b8178e) |
| rock-desert.glb | [Desert Western Rock Small 08](https://www.fab.com/listings/77621a02-51c2-46e1-a145-98c090d824c2) |
| stump.glb | [Forest American Tree Stump Mixed Medium 01](https://www.fab.com/listings/d1c10b40-9fec-45ec-97dc-0561c69d3cfa) |

## Uruchomienie lokalnego prototypu przez autora

1. Pobierz kod tej gałęzi na własny komputer. W katalogu repozytorium utwórz folder .megascans-private.
2. Pobierz GLB z Fab, rozpakuj jeśli trzeba, wybierz LOD o maks. 6000 trójkątach, maks. 8 częściach i maks. 12 MiB na model. W razie potrzeby uprość w Blenderze i wyeksportuj jako GLB bez kompresji Draco/Meshopt/KTX2, z osadzonymi obrazami PNG/JPEG. Zapisz pliki pod powyższymi nazwami. Wystarczy jeden plik, pozostałe obiekty zachowają dotychczasową grafikę.
3. Zainstaluj zależności wyłącznie w ignorowanym folderze lokalnym:

       npm install --prefix .megascans-private --no-save --no-package-lock three@0.183.2 esbuild@0.27.3

4. Uruchom:

       node tools/megascans-preview.cjs

5. Otwórz .megascans-private/preview.html lokalnie w przeglądarce z WebGL 2. Zapis jest oddzielony od stabilnej gry, LAN wyłączony. Nie publikuj pliku HTML ani folderu .megascans-private. W razie braku WebGL działa dotychczasowy fallback bez skanów.

## Zakres i ograniczenia

- Całe skały na pustyni i w pozostałych biomach oraz pnie po pozyskaniu drewna; osadzenie względem terenu, skala do komórki i deterministyczny obrót, instancjonowanie i oryginalne materiały GLB.
- Po pierwszym uderzeniu skały wraca dotychczasowa geometria z pęknięciami; odłamki, fizyka, kolizje, narzędzia, ilości zasobów, regeneracja, budowa, zapisy stabilne i renderer CPU/natywny pozostają niezmienione. Nie zmieniono stojących drzew ani ich upadku (równoległy PR #39).
- Zwykłe node build.js nadal tworzy standardowy HTML bez skanów i bez importera GLB. Lokalny builder nie zapisuje manifestu aktualizacji ani ZIP-a.
- Testy używają wyłącznie własnej syntetycznej geometrii; nie zastępują weryfikacji prawdziwego materiału Quixel, fizycznego GPU lub Windows. Przed jakąkolwiek publikacją konieczne są testy licencji, rzeczywistych modeli, integracja z aktualnym main, testy wydajności i akceptacja właściciela. Nie publikować w katalogu MOD na podstawie samego prototypu.
