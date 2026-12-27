namespace MiraBook {
struct FAfterStory {
    const TCHAR *Start,*Crisis,*End,*Witness,*Absent,*Exposed,*Forgotten,*Saved,*Sold;
};
static const FAfterStory AfterStories[]={
    {TEXT("Deski na trumnę"),
     TEXT("Biała lista"),
     TEXT("Las bez imion"),
     TEXT("Wdowa wycięła na korze drogę do drwali. Ma przy sobie nóż syna i nie chce go wypuścić."),
     TEXT("W domu wdowy zostały drewniane twarze. Syn podpisał każdą innym nazwiskiem."),
     TEXT("Na drzwiach drwali ktoś przybił twarze ich dzieci. Do świtu rodziny mają opuścić gaj."),
     TEXT("Bez zeznań nie sposób dowieść, kto sadził brzozy. Tartak bierze chaty razem z ludźmi."),
     TEXT("Drwale wystrugali ci łóżko. Na spodzie desek widnieją imiona tych, którzy na nim nie zasną."),
     TEXT("Tartak zapłacił za każdą chatę. Syn wdowy odczytuje listę płac głosem matki.")},
    {TEXT("Łódź pod progiem"),
     TEXT("Prawo do brzegu"),
     TEXT("Wiosła z kości"),
     TEXT("Chłopiec od cum ukrywa rodziny w kadłubach. Teraz liczy też tych, którzy wstrzymują oddech."),
     TEXT("Na miejscu chłopca siedzi starzec. Nie pobiera monet. Każdemu każe zdjąć buty."),
     TEXT("Na gwoździu wisi spis pasażerów. Straż ma spychać z łodzi każdego, kogo rozpozna."),
     TEXT("Zniknął rejestr przepraw. Palownicy rozbierają domy tych, których nigdy nie przewieziono."),
     TEXT("Przy każdym pomoście leży wolne wiosło. Przewoźnicy przez noc wyciągają z wody kolejnych żywych."),
     TEXT("Na drugim brzegu zapłonęły piece. Pod drzwiami rodzin zostały tylko mokre kręgi.")},
    {TEXT("Sanie z dzwonkiem"),
     TEXT("Biały pobór"),
     TEXT("Odwilż"),
     TEXT("Woźnica przyniósł dzwonek spod lodu. Dzwoni tylko wtedy, gdy pod saniami ktoś jeszcze żyje."),
     TEXT("Na pustych saniach ktoś ułożył siedem par rękawic. Jedna wciąż ściska lejce."),
     TEXT("Nazwiska ocalałych trafiły do lazaretu. Sanitariusze wracają z łopatami zamiast noszy."),
     TEXT("Bez listy rannych lazaret odmawia opału. Pod drzwiami stoją już dzieci z odmrożeniami."),
     TEXT("Z desek sań powstał dach izby chorych. Pod nim nikt nie musi udawać, że nie oddycha."),
     TEXT("Lazaret wydał ci premię za wolne łóżka. Na dziedzińcu sanie powoli przymarzają do ziemi.")},
    {TEXT("Dziesiąta cela"),
     TEXT("Wrota od środka"),
     TEXT("Klucz w ustach"),
     TEXT("Dozorczyni przysyła klucz zawinięty w kosmyk własnych włosów. Nie pasuje do żadnej celi."),
     TEXT("Nowy dozorca trzyma w słoiku włosy poprzedniczki. Każdy skazany dostaje po jednym przy przyjęciu."),
     TEXT("Jawny spis uwolnionych trafił do łowców nagród. Ciernie zamykają się za rodzinami uciekinierów."),
     TEXT("W archiwum nie ma więźniów. Urzędnik chce zamurować dziesiątą celę razem z tymi, którzy w niej śpią."),
     TEXT("Zamek przetopiono na łyżki. Przy pierwszym posiłku każdy trzyma swoją w zaciśniętej pięści."),
     TEXT("Zamurowano wejście. Gdy wieje od więzienia, w twojej sakwie obraca się klucz.")},
    {TEXT("Puste kołyski"),
     TEXT("Drugie całuny"),
     TEXT("Miód na języku"),
     TEXT("Grabarz śpi przed namiotem. W środku pełno kołysek, których nikt nie ośmiela się poruszyć."),
     TEXT("Na grobie grabarza wyrosły białe kwiaty. Pod każdym kryje się zwinięty rachunek."),
     TEXT("Wierzyciele żądają zapłaty za drugi pogrzeb. Na listę dłużników wpisano też niemowlęta."),
     TEXT("Z ksiąg zniknęły rodziny z namiotu. Bez nazwisk nie dostaną tegorocznego miodu."),
     TEXT("Podzielono pasiekę między rodziny. Nocą z namiotu słychać kłótnie o imiona, a potem śmiech."),
     TEXT("Kupcy zabrali ule. W pustym namiocie na sznurkach kołyszą się rachunki.")},
    {TEXT("Bez trzeciego sygnału"),
     TEXT("Nagonka"),
     TEXT("Osada na smyczy"),
     TEXT("Treserka od tygodnia mówi szeptem. W trzasku drewna rozpoznaje komendy nowego łowczego."),
     TEXT("Pod spalonym gwizdkiem leży pęknięta obroża. Wyryto na niej imię następcy treserki."),
     TEXT("Łowczy zna nazwiska dawnych gońców. Po zmroku obstawia ich domy i czeka na pierwszy skowyt."),
     TEXT("Nikt nie potrafi dowieść, że gońcy byli ludźmi. Za każdego wyznaczono nagrodę jak za ogara."),
     TEXT("Gońcy śpią przy wygasłym ogniu. Przed snem jeden z nich po raz pierwszy zdejmuje buty."),
     TEXT("Łowczy odlicza monety. Każdej nocy pod twoim oknem czeka ktoś z obrożą w zębach.")},
    {TEXT("Rdza na bębnie"),
     TEXT("Drugi werbunek"),
     TEXT("Kompania głuchych"),
     TEXT("Dobosz wyciął skórę z bębna. Na spodzie ktoś wypisał daty urodzenia nowych rekrutów."),
     TEXT("Bęben przestał grać po pogrzebie dobosza. Teraz w takt marszu dzwonią garnki w chatach."),
     TEXT("Kapitan wie, kto słyszał rozkaz. Po każdego świadka wysyła dwóch żołnierzy i jedną skrzynię."),
     TEXT("Wdowy nie mają dowodu, że ich mężowie zginęli. Kapitan żąda od rodzin zastępstwa w szeregu."),
     TEXT("Na stepie stoją puste skrzynie. Dezerterzy zasiali w nich zboże, choć nikt nie wierzy w deszcz."),
     TEXT("Zaciąg zakończony. Kapitan odsyła ci miedziany guzik za każdego, kto nie doszedł do obozu.")},
    {TEXT("Kartka bez drzewa"),
     TEXT("Atrament wdów"),
     TEXT("Cisza w sadzie"),
     TEXT("Pisarka nie może zmyć atramentu. Zostawia odciski na wszystkim, czego dotknie, nawet na wodzie."),
     TEXT("Po pisarce został kałamarz. Na dnie widać małe okno i kogoś, kto wali pięściami w szybę."),
     TEXT("Podpisani na rynku dostali wezwania. W rubryce przeznaczonej na datę rozprawy wpisano wczoraj."),
     TEXT("Bez zeznań pisarki ostatnie uniewinnienia są nieważne. Kaci wracają sprawdzić wytrzymałość gałęzi."),
     TEXT("W sadzie uczą się czytać. Pierwsze zdanie każdego dziecka brzmi tak samo. Moja matka żyje."),
     TEXT("Na gałęziach znów wiszą tabliczki. Tym razem imiona zapisano od strony pnia.")},
    {TEXT("Okno w śniegu"),
     TEXT("Cena odbicia"),
     TEXT("Światło na sprzedaż"),
     TEXT("Szklarz przyniósł taflę owiniętą w płaszcz. Mówi, że odbicie przestało za nim chodzić."),
     TEXT("W warsztacie szklarza leży płaszcz pełen szkła. Każdy odłamek pokazuje inny dzień jego śmierci."),
     TEXT("Straż porównuje twarze z odbiciami w taflach. Zatrzymuje nawet tych, którzy tylko przechodzą obok."),
     TEXT("Kogo nie ma w księdze, ten nie ma odbicia. Straż nie wpuszcza takich ludzi za mur przed zamiecią."),
     TEXT("Z luster zbudowano latarnię. Po ciemku do osady wchodzą także ci, których nie widać za dnia."),
     TEXT("Tafle trafiły na targ. W każdej odbija się rodzina stojąca po złej stronie muru.")},
    {TEXT("Szyb bez numeru"),
     TEXT("Ostatnia dniówka"),
     TEXT("Piec pod szkołą"),
     TEXT("Palaczka słyszy przez rurę lekcję liczenia. Szkołę nad szybem zamknięto jeszcze przed pożarem."),
     TEXT("Na drzwiach kotłowni wiszą dwie przepustki palaczki. Ktoś codziennie odbija obie."),
     TEXT("Rodziny z listy świadków przeniesiono na dolny pokład. O północy mają tam puścić dym."),
     TEXT("Dyrekcja uznała schron za pusty. Górnicy słyszą odliczanie za ścianą, którą kazano im przebić."),
     TEXT("Otwarto szyb pod szkołą. Nauczycielka liczy wychodzących, aż kończą się liczby na tablicy."),
     TEXT("Wypłacono zaległe dniówki. W kotłowni nadal słychać dzieci liczące od końca.")}
};
static const TCHAR* Burdens[]={
    TEXT("Mira wpisała cię do księgi jako poręczyciela. Wierzyciele żądają opłaty za każdą rodzinę."),
    TEXT("Po pustym procesie rodziny skazanych ścigają każdego, kto nosi pieczęć sądu. Nosisz ją ty."),
    TEXT("Poborca przysłał rachunek za przeprawę. Rozpoznał twój podpis na fałszywych przepustkach."),
    TEXT("Sąd należy do poborcy. Możesz kupić dzień zwłoki dla mieszkańców albo wskazać ich domy."),
    TEXT("Mira zawdzięcza ocalonym życie. Prosi cię o pomoc w zatarciu śladów po ich ucieczce."),
    TEXT("Mira dała ci pieczęć ojca. Teraz w twoich rękach leży to, czyje drzwi zostaną oznaczone.")
};
static const TCHAR* Marks[]={TEXT("Poręczyciel"),TEXT("Świadek szubienicy"),TEXT("Przemytnik"),TEXT("Dłużnik sądu"),TEXT("Wspólnik Miry"),TEXT("Dziedzic pieczęci")};
}
void ASurvivalCharacter::MiraAfter(bool Accept){
    using namespace MiraBook;
    const int Rank=PickM%10,K=DzHabitat::Order[Rank],V=Mira.Verdict;
    const auto& Story=AfterStories[K];
    const auto& Past=Mira.Ash[K];
    auto& D=Mira.After[K];
    auto& Row=LocalGoods.stock[K];
    const int Job=FMath::Clamp(D.Step,1,3);
    const TCHAR* Label=Job==1?Story.Start:Job==2?Story.Crisis:Story.End;
    GoalM=18;
    TitleM=FString::Printf(TEXT("%s   /   %s   •   %d/3"),Label,*RegionName(K),Job);
    if(!V){HintM=TEXT("O losie dłużników zadecyduje sąd. Zakończ Księgę popiołu i wydaj wyrok na stronie 24.");return;}
    if(D.Step>=5){
        HintM=D.Step==5?Story.Saved:Story.Sold;
        SupplyM=FString::Printf(TEXT("Ocalone wspólnoty %d/10     Racja %d złota     Premia do wypłat +%d"),Mira.Havens(),Mira.FoodPrice(),Mira.Bounty());
        TrackBiome=K;
        const auto& Family=Mira.Convoy[K];
        if(Family.Repair==3){
            TrackNode=-5;
            ChoiceM=FString::Printf(TEXT("Odbudowano dom. Ocaleni %d   •   Przybysze %d. Przy ogniu czytają imiona zmarłych."),3-Family.Lost(),Family.Lost());
            return;
        }
        if(Family.Lost()==3){TrackBiome=-1;ChoiceM=TEXT("Dom wygasł. Trzy krzyże przy drodze. Nikt nie odpowiada.");return;}
        const int TimeMs=Mira.RoadMs[K];
        if(Family.Urgent()>=0){ChoiceM=TEXT("Ktoś krwawi! Strona 27, podejdź na 3 m i użyj V.");return;}
        if(Family.Lost()&&!Family.Moving()){
            static const TCHAR* Mourning[]={
                TEXT("Wdowa wycięła imię w brzozie. Z nacięcia sączy się ciepła krew."),
                TEXT("Przewoźnik wciąż zostawia miejsce. Z mgły ktoś podaje mu monetę."),
                TEXT("Na śniegu co rano widać ślady. Prowadzą od grobu pod nasze drzwi."),
                TEXT("Dozorca doliczył zmarłych do stanu celi. Każe nam za nich odpowiadać."),
                TEXT("Oblepiliśmy ule kirem. W środku ktoś woła o pomoc."),
                TEXT("Łowczy zakazał gwizdać po zmroku. Umarli znają nasz sygnał."),
                TEXT("Z drutu spletliśmy wieniec. Gdy stado biegnie, słyszymy krzyk."),
                TEXT("Na grobie wyrosła jabłoń. Nikt nie odważył się zerwać owocu."),
                TEXT("W lodzie nadal idziemy we troje. Nie patrzymy już w dół."),
                TEXT("Z szybu wróciły same lampy. Jedna wciąż pali się pod ziemią.")
            };
            ChoiceM=FString::Printf(TEXT("Ocaleni %d/3   •   %s"),3-Family.Lost(),Mourning[K]);
            if(Accept&&FVector::Dist2D(GetActorLocation(),MiraDestination())<=270.)MiraSay(Mourning[K]);
            return;
        }
        if(!TimeMs)ChoiceM=TEXT("Podejdź do grupy na 8 m. Strona 27 pokazuje eskortę i obronę.");
        else if(TimeMs<MiraRoad::EndMs||Mira.Convoy[K].Moving())ChoiceM=ConvoyAlert[K]==2?TEXT("Bestie przy rodzinie! Osłoń mieszkańców."):TEXT("Eskorta   •   trzymaj się do 12 m od grupy. Szczegóły na str. 27.");
        else ChoiceM=D.Step==5?TEXT("Trzy osoby w schronieniu. Szukaj prania przy lampie."):TEXT("Trzy osoby w obozie poborcy. Szukaj palisady.");
        if(TimeMs==MiraRoad::EndMs&&!Mira.Convoy[K].Moving()&&FVector::Dist2D(GetActorLocation(),MiraDestination())<=270.){
            static const TCHAR* Voices[10][2]={
                {TEXT("Wdowa dała nam deski na łóżka. Nie pytaj, co wyrzeźbiła pod spodem."),TEXT("Syn wdowy pobiera opłatę za opał. Nawet za drewno z naszych domów.")},
                {TEXT("Chłopiec liczy nas po każdym kursie. Tym razem nikogo nie brakuje."),TEXT("Straż zabrała wiosła. Przez noc słychać uderzenia pod pomostem.")},
                {TEXT("Pierwszy raz od zimy dzwonek oznacza kolację."),TEXT("Gdy sanie wracają puste, woźnica nie patrzy nam w oczy.")},
                {TEXT("Śpimy przy otwartych drzwiach. Nikt tu nie nosi klucza."),TEXT("Dozorca każe nam liczyć kraty. Codziennie przybywa jedna.")},
                {TEXT("Został słoik miodu. Na wieczku ktoś napisał nasze dawne nazwisko."),TEXT("Spójrz na sznur. Wisi tam rachunek za mój własny pogrzeb.")},
                {TEXT("Od tygodnia nikt nie zagwizdał. Wreszcie śpimy."),TEXT("Powiedz łowczemu, że pamiętam swoje imię. Wciąż je pamiętam.")},
                {TEXT("Ze skrzyń zrobiliśmy grządki. Niech kapitan sam sobie maszeruje."),TEXT("Twój guzik jest z płaszcza mojego brata.")},
                {TEXT("Umiem już podpisać chleb. Jutro nauczą mnie pisać dom."),TEXT("Wyrok odczytali szeptem. Podpis był twój.")},
                {TEXT("Jeśli latarnia zgaśnie, obróć lustro w stronę gór."),TEXT("W odbiciu widać naszą starą izbę. Tutaj nawet ściany są cudze.")},
                {TEXT("Dzisiaj nauczycielka doliczyła się wszystkich."),TEXT("Kiedy przestają liczyć pod ziemią, strażnik rozpala piec.")}
            };
            ActionM=TEXT("Porozmawiaj z rodziną");
            if(Accept)MiraSay(Voices[K][D.Step==6?1:0]);
        }
        return;
    }
    const bool Known=Past.Step==4;
    if(!D.Step){
        HintM=Burdens[V-1];SupplyM=FString::Printf(TEXT("%s   •   %s   •   %s"),Marks[V-1],Past.Safe()?TEXT("Świadek żyje"):TEXT("Świadek wydany"),Known?TEXT("Jawne zeznanie"):TEXT("Ukryta karta"));
        ChoiceM=TEXT("T zmienia biom. Otwórz sprawę, żeby wyznaczyć miejsce spotkania.");
        ActionM=TEXT("Podejmij sprawę");
        if(Accept){D.Step=1;D.Floor=FMath::Clamp(Inventory->HeroStats().Level()-3,DzHabitat::Low(K),DzHabitat::High(K)-1);OathChoice=0;}
        return;
    }
    auto AtNode=[&](int N){
        TrackBiome=K;TrackNode=N;
        return FVector::Dist2D(GetActorLocation(),MiraDestination())<=240.;
    };
    if(D.Step==1){
        HintM=Past.Safe()?Story.Witness:Story.Absent;
        bool Here=false;
        if(Past.Safe())Here=AtNode((K+4)%8);
        else{GoalM=1+(K+1)%4;Here=MiraNear(GoalM);}
        SupplyM=Past.Safe()?TEXT("Spotkanie w biomie. Świadek zna drogę do rodzin."):TEXT("Archiwum w grocie. Świadek nie wrócił z przesłuchania.");
        const bool NightNow=WildClock.IsValid()&&DzEco::night(WildClock->GetClimate().Hour);
        const bool Quiet=V==2||V==5;
        const bool Dusk=V==3||V==4;
        ChoiceM=Quiet?TEXT("Przykucnij przy celu i trzymaj kucanie podczas potwierdzenia."):
            Dusk?TEXT("Nocą od 19 do 6 wejdziesz za darmo. W dzień straż weźmie 5 złota."):
            TEXT("Sprawdź pieczęć. Dopasuj kierunek do nacięcia na wosku.");
        bool Ready=true;
        if(Quiet)Ready=bIsCrouched;
        else if(Dusk)Ready=NightNow||Mira.Gold>=5;
        else{
            const float Delta=FRotator::NormalizeAxis(90.f*((K+V)%4)-GetControlRotation().Yaw);
            Ready=FMath::Abs(Delta)<=15.f;
            ChoiceM=Ready?TEXT("Pieczęć pasuje. Potwierdź V."):FString::Printf(TEXT("Przy celu obróć się %s o %.0f stopni."),Delta>0?TEXT("w prawo"):TEXT("w lewo"),FMath::Abs(Delta));
        }
        ActionM=Past.Safe()?TEXT("Wysłuchaj świadka"):TEXT("Otwórz skrytkę");
        if(!Accept)return;
        if(!Here||!Ready){MiraSay(TEXT("Dotrzyj do celu i spełnij warunek."));return;}
        if(Dusk&&!NightNow)Mira.Gold-=5;
        D.Step=2;
    }else if(D.Step==2){
        HintM=Known?Story.Exposed:Story.Forgotten;
        const bool Here=AtNode((K+1)%8);
        const int Price=Mira.RescuePrice(K);
        SupplyM=FString::Printf(TEXT("Pomoc   •   %s %d/%d    |    Wydanie   •   premia +1 złota do przyszłych wypłat"),*GoodsName(K,1),Row[1],Price);
        ChoiceM=OathChoice?TEXT("Wydaj rodziny. Zanieś nakaz do stołu. Decyzja ostateczna."):
            Known?TEXT("Ukryj rodziny i odeprzyj obławę. Decyzja ostateczna."):TEXT("Przywróć rodzinom nazwiska i przenieś dowód. Decyzja ostateczna.");
        ActionM=OathChoice?TEXT("Podpisz nakaz"):TEXT("Opłać ocalenie");
        if(!Accept)return;
        if(!Here){MiraSay(TEXT("Podejdź do znaku."));return;}
        if(!OathChoice&&Row[1]<Price){MiraSay(TEXT("Zbierz drugi surowiec biomu przy złotych pędach."));return;}
        if(!OathChoice)Row[1]-=Price;
        D.Step=3+OathChoice;
    }else if(D.Step==3){
        HintM=Known?Story.Exposed:Story.Forgotten;
        const bool Here=AtNode((K+6)%8);
        if(Known){
            const int Need=Past.Safe()?1:2;
            ChoiceM=FString::Printf(TEXT("Obława spuściła bestie. Pokonaj miejscowe potwory poz. %d+   %d/%d. Wróć do znaku."),D.Floor,D.Kills,Need);
            if(D.Kills<Need)return;
        }else{
            SupplyM=FString::Printf(TEXT("%s %d/1"),*GoodsName(K,0),Row[0]);
            ChoiceM=TEXT("Odtwórz wpis przy znaku. Zużyjesz jeden surowiec z sakwy.");
            if(!Row[0])return;
        }
        ActionM=TEXT("Otwórz schronienie");
        if(!Accept)return;
        if(!Here){MiraSay(TEXT("Wróć do wskazanego znaku."));return;}
        if(!Known)--Row[0];
        D.Step=5;
    }else{
        HintM=TEXT("Na spodzie nakazu jest miejsce na twój podpis. Obok każdego nazwiska pisarz zostawił puste pole na datę zgonu.");
        ChoiceM=TEXT("Zanieś nakaz do stołu obok łuku. Poborca zapamięta twoją służbę.");
        ActionM=TEXT("Przekaż nakaz");
        if(!Accept)return;
        if(!MiraNear(18)){MiraSay(TEXT("Podejdź do stołu obok łuku."));return;}
        D.Step=6;
    }
    OathChoice=0;MiraReward(20+Rank+Job*5,Job,Label);PickM=Rank;
}
void ASurvivalCharacter::MiraLegacyEnd(bool Accept){
    using namespace MiraBook;
    GoalM=18;TitleM=TEXT("Imię na ostatniej stronie");
    if(!Mira.Verdict){HintM=TEXT("Najpierw wydaj wyrok na stronie 24.");return;}
    const int Saved=Mira.Havens(),Done=Mira.AfterClosed();
    SupplyM=FString::Printf(TEXT("%s   •   Sprawy %d/10   •   Ocalone wspólnoty %d   •   Wydane %d"),Marks[Mira.Verdict-1],Done,Saved,Done-Saved);
    if(Mira.LegacyEnd){
        static const TCHAR* Ends[]={
            TEXT("Na murze przybito nakaz twojej śmierci. W każdej ocalonej osadzie ktoś zdejmuje go przed świtem. Kiedy wracasz, na stole stoi ciepła miska."),
            TEXT("Przyznajesz się do winy. Mira odprowadza cię do granicy. Nikt nie odwraca wzroku, ale tylko ona dzieli się chlebem."),
            TEXT("Przyjmujesz urząd. Rodziny rozpoznają twój podpis i odchodzą w nocy. Pod drzwiami zostają klucze do pustych domów."),
            TEXT("Poborca przekazuje ci płaszcz. W kieszeni znajdujesz pierwszy nakaz z własnym nazwiskiem. Od tej pory sypiasz w butach.")
        };
        static const TCHAR* LastLetters[]={
            TEXT("Mira pisze, że skreśliła twoje imię. Rankiem atrament wrócił."),
            TEXT("Mira pochowała sznur po poborcy. Rodziny wykopały go tej samej nocy."),
            TEXT("Mira znalazła poborcę na promie. Miał przy sobie twój list gończy."),
            TEXT("Mira uciekła z sądu. Poborca proponuje zapłatę za jej adres."),
            TEXT("Mira oddała świadkom pieczęć. Noszą ją na zmianę, po jednej nocy."),
            TEXT("Mira rozpoznała pismo ojca na nowym nakazie. Zmarł przed trzema zimami.")
        };
        HintM=FString(Ends[Mira.LegacyEnd-1])+TEXT(" ")+LastLetters[Mira.Verdict-1];
        ChoiceM=FString::Printf(TEXT("Racja %d złota   •   Premia do wypłat +%d   •   Losy osad na stronie 25"),Mira.FoodPrice(),Mira.Bounty());return;
    }
    HintM=Burdens[Mira.Verdict-1];
    if(Done<10){
        ChoiceM=FString::Printf(TEXT("Dokończ sprawy na str. 25. Racja %d złota. Premia do wypłat +%d."),Mira.FoodPrice(),Mira.Bounty());return;
    }
    ChoiceM=OathChoice?TEXT("Urząd przy stole. +5 złota do premii, racje po 5. Wybór ostateczny."):TEXT("Przyznaj się przy stole. Stracisz premię. Od 6 wspólnot azyl. Wybór ostateczny.");
    ActionM=OathChoice?TEXT("Przyjmij urząd"):TEXT("Przyznaj się");
    if(Accept&&MiraNear(18)){
        Mira.LegacyEnd=Mira.HeroEnding(OathChoice);
        MiraReward(150,3,TEXT("Imię na ostatniej stronie"));
    }
}
