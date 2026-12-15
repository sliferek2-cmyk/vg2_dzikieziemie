# Studio wyglądu wędrowca

Kreator pokazuje całą sylwetkę zamiast wymuszonego zbliżenia; przycisk Twarz przybliża głowę. Obrót działa suwakiem, przeciągnięciem i strzałkami. Losuj wygląd i Przywróć zmieniają wyłącznie istniejące, zweryfikowane właściwości wyglądu; nie zmieniają imienia, świata ani zapisanej postaci przed wejściem. Na małych ekranach formularz można przewinąć, a przycisk wejścia pozostaje dostępny.

To niezależna zmiana interfejsu i kadrowania na bazie 0.10.4. Nie wymienia proceduralnej siatki człowieka i nie implementuje morfów twarzy. Równoległy kandydat Medieval Villager (CC0) integruje rzeczywisty model. Po jego zweryfikowaniu należy zachować jego ścieżkę renderowania w character.js, wywołać CreatorStudio.bind(portrait,...) po utworzeniu kontrolek i użyć CreatorStudio.camera() do ustawienia kamery GLB. Dla modelu o jednym wyglądzie wywołać CreatorStudio.setAppearanceEditable(false, komunikat); nie udawać, że losowanie lub suwaki zmieniają jego twarz. Nie modyfikować oryginalnego zapisu ani LAN.

Testy: node build.js; node --test *.test.js; python creator_studio_browser_test.py, python browser_test.py, python admin_mode_browser_test.py. Workflow zapisuje faktyczne zrzuty ekranu i HTML z kompilacji, nie publikuje automatycznej aktualizacji ani MOD-u.

## Połączona próbka
Na gałęzi creator-studio-villager podgląd używa rzeczywistego GLB Medieval Villager, a nie proceduralnego modelu. Jest to pojedynczy gotowy wygląd: kontrolki zmiany twarzy, koloru, fryzury oraz losowania ukryto uczciwie; przy braku Three.js pozostaje dotychczasowy działający kreator. Próbka nie jest wydaniem, nie zastępuje testów stabilnej aktualizacji.

## Rzeczywista personalizacja modelu CC0
Gałąź creator-villager-customization rozszerza walidowane dane wyglądu o body, haircut, jaw i nose, z migracją domyślną dla dawnych zapisów. Trzy.js odkształca oryginalną siatkę w pozycji spoczynkowej, zachowując szkielet, a kolory skóry, włosów i płaszcza są wyliczane z lokalnych masek atlasu. Każdy gracz ma własne atrybuty geometrii i materiał, wspólne tekstury pozostają niezmienione. Dostępne są cztery warianty istniejących loków, nie cztery oddzielne profesjonalne modele fryzur; włosy są częścią jednej siatki. Nie ma jeszcze modeli kobiecych, niezależnych fryzur ani osobnego morfu mimiki. CPU i natywny WebGL zachowują poprzedni zestaw opcji. Narzędzia są skalowane i mocowane względem rzeczywistej dłoni; w animacji użycia pozostaje przybliżony ruch narzędzia, a nie osobne klipy kopania.

### Korekta jakości po obejrzeniu faktycznych renderów
Zmniejszono skrajne deformacje twarzy i fryzury, aby zachować kształt czaszki. Kolorowanie przeniesiono z interpolowanych kolorów wierzchołków do cieniowania poszczególnych texeli z maską położenia, chroniąc oczy i brwi. Przebudowano formularz na trzy dostępne zakładki, a postać w bezruchu korzysta ze średniej pozy szkieletu z całego cyklu chodu. Narzędzia górnogłowicowe w spoczynku są skierowane w dół na bok.
