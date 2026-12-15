# Model postaci — kandydat testowy

Porównanie z faktycznej funkcji rasteryzującej portret: [stary / nowy](character-model-preview.png). Lewa kolumna: stabilne 0.10.3, prawa: nowy model; u góry obrót -12°, u dołu 70°. Te same ustawienia twarzy, fryzury, zarostu i kolorów. To nie jest grafika koncepcyjna ani zrzut renderera Three.js: obraz jest wygenerowany z rzeczywistej siatki i produkcyjnego rasteryzatora portretu.

Nowa anatomia korzysta z profilowanej siatki głowy, kształtowanych oczodołów i nosa, powierzchniowej brody i fryzur, profilowanego tułowia, kołnierza, pasków oraz stóp. Całość obraca się jako sztywna siatka; kucanie pochyla tułów, a stopy pozostają nad terenem. Zachowano format zapisów i warianty wyglądu. FPP ma dotychczasowe osobne ręce; nie zmieniono logiki gry.

Weryfikacja: 9/9 scenariuszy geometrii wykonanych na rzeczywistych źródłach w izolowanym JS (testy asercji równoważne z human_model.test.js; nie jest to lokalne wykonanie Node). Przykładowy wariant bez narzędzia: 7796 trójkątów względem 6820. Dodatkowa pełna regresja Node, build i test E2E trzech backendów w GitHub Actions. Nie oznaczono jako zaliczonych przed rzeczywistym wynikiem CI.

Brak nowego zasobu zewnętrznego, brak zmian katalogu MOD i main. Publikacja katalogowa oraz promocja stabilna wymagają akceptacji właściciela po testach.