# Studio wyglądu wędrowca

Kreator pokazuje całą sylwetkę zamiast wymuszonego zbliżenia; przycisk Twarz przybliża głowę. Obrót działa suwakiem, przeciągnięciem i strzałkami. Losuj wygląd i Przywróć zmieniają wyłącznie istniejące, zweryfikowane właściwości wyglądu; nie zmieniają imienia, świata ani zapisanej postaci przed wejściem. Na małych ekranach formularz można przewinąć, a przycisk wejścia pozostaje dostępny.

To niezależna zmiana interfejsu i kadrowania na bazie 0.10.4. Nie wymienia proceduralnej siatki człowieka i nie implementuje morfów twarzy. Integracja Medieval Villager (#44) została wstrzymana przez właściciela. Studio działa niezależnie od tego modelu. Nie wznawiać importu ani publikacji bez osobnej zgody. Dla modelu o jednym wyglądzie wywołać CreatorStudio.setAppearanceEditable(false, komunikat); nie udawać, że losowanie lub suwaki zmieniają jego twarz. Nie modyfikować oryginalnego zapisu ani LAN.

Testy: node build.js; node --test *.test.js; python creator_studio_browser_test.py, python browser_test.py, python admin_mode_browser_test.py. Workflow zapisuje faktyczne zrzuty ekranu i HTML z kompilacji, nie publikuje automatycznej aktualizacji ani MOD-u.

Przyciski Przód / Profil / Tył ustawiają dokładny kąt 0/90/180°, aktualizują stan aktywny również przy ręcznym obrocie i nie zmieniają wyglądu. Test E2E sprawdza trzy rzeczywiste obrazy, zapis i ponowne otwarcie kreatora oraz brak modyfikacji zapisu przy samym podglądzie.
