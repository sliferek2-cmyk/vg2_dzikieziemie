# Studio wyglądu wędrowca

Kreator pokazuje całą sylwetkę zamiast wymuszonego zbliżenia; przycisk Twarz przybliża głowę. Obrót działa suwakiem, przeciągnięciem i strzałkami. Losuj wygląd i Przywróć zmieniają wyłącznie istniejące, zweryfikowane właściwości wyglądu; nie zmieniają imienia, świata ani zapisanej postaci przed wejściem. Na małych ekranach formularz można przewinąć, a przycisk wejścia pozostaje dostępny.

To niezależna zmiana interfejsu i kadrowania na bazie 0.10.4. Nie wymienia proceduralnej siatki człowieka i nie implementuje morfów twarzy. Integracja Medieval Villager (#44) została wstrzymana przez właściciela. Studio działa niezależnie od tego modelu. Nie wznawiać importu ani publikacji bez osobnej zgody. Dla modelu o jednym wyglądzie wywołać CreatorStudio.setAppearanceEditable(false, komunikat); nie udawać, że losowanie lub suwaki zmieniają jego twarz. Nie modyfikować oryginalnego zapisu ani LAN.

Testy: node build.js; node --test *.test.js; python creator_studio_browser_test.py, python browser_test.py, python admin_mode_browser_test.py. Workflow zapisuje faktyczne zrzuty ekranu i HTML z kompilacji, nie publikuje automatycznej aktualizacji ani MOD-u.

Przyciski Przód / Profil / Tył ustawiają dokładny kąt 0/90/180°, aktualizują stan aktywny również przy ręcznym obrocie i nie zmieniają wyglądu. Test E2E sprawdza trzy rzeczywiste obrazy, zapis i ponowne otwarcie kreatora oraz brak modyfikacji zapisu przy samym podglądzie.


## Powrót do autorskiego modelu proceduralnego
Decyzja właściciela: wycofać Medieval Villager, bez GLB, fotografii, obcych tekstur i nowych zależności. Nowe gładkie przekroje anatomiczne (interpolacja kubiczna i normalne wierzchołkowe) zastępują pierwotne bryły. Wspólna geometria NativeMesh: głowa, policzki, nos, oczodoły, powieki, uszy, krótsza szyja, naturalniejsza talia i barki, płynne kończyny, cztery budowy ciała, istniejące fryzury i zarost, kolory, ubranie i proporcjonalne narzędzia. Portret korzysta z dokładniejszej siatki, podwójnego próbkowania obrazu oraz miękkiego oświetlenia; świat używa niższego poziomu szczegółowości i ograniczonych cache lokalnych siatek. Zmieniono tylko wizualny indeks body (domyślnie 0, bez wpływu na fizykę). Wszystkie opcje mają wpływ na faktyczną geometrię/kolor. Testy: unit renderer i migracja, realne E2E kreatora/Three.js, stare CPU i Admin. Nadal stylizowana postać, bez niezależnego riggingu palców i animacji mimiki. Próbka nie jest stabilnym wydaniem ani opublikowanym MOD-em.
