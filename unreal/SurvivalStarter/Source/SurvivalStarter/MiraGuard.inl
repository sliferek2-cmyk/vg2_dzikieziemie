namespace MiraBook {
struct FWatchStory {const TCHAR *Road,*Watch,*Threat;};
static const FWatchStory Watches[]={
    {TEXT("Nosze z brzozy"),TEXT("Rzeźnik pod korą"),TEXT("Wdowa niesie ostatnią twarz. Krew wsiąkła w drewno. Złotorożce idą po zapachu.")},
    {TEXT("Przed ostatnim promem"),TEXT("Głosy w trzcinach"),TEXT("Pasażerowie mają milczeć. Z bagna dobiegają ich własne głosy proszące o pomoc.")},
    {TEXT("Pochód odmrożonych"),TEXT("Biały trop"),TEXT("Pod śniegiem słychać kroki. Każdy, kto zostaje z tyłu, słyszy je tuż za sobą.")},
    {TEXT("Przez cierniową bramę"),TEXT("Straż z kości"),TEXT("Ktoś otworzył cele bestii. Na kolcach wisi jeszcze ciepły płaszcz strażnika.")},
    {TEXT("Całuny na wietrze"),TEXT("Głód pod ulami"),TEXT("Bagniki nauczyły się rozpoznawać zapach miodu na bandażach.")},
    {TEXT("Bez ognia i gwizdka"),TEXT("Czwarty sygnał"),TEXT("Z lasu dochodzi gwizd. Stare ogary zawracają, ale młode ruszają za rodziną.")},
    {TEXT("Milcząca kolumna"),TEXT("Rogi pod ziemią"),TEXT("Drut drga pod butami. Stado na stepie słyszy w nim sygnał do szarży.")},
    {TEXT("Między pustymi pętlami"),TEXT("Łowca spod jabłoni"),TEXT("Tuż nad głowami wiszą zerwane stryczki. Jeden z nich wlecze się za jeleniem.")},
    {TEXT("Ścieżka bez odbić"),TEXT("Tkacz za szybą"),TEXT("W lodzie widać czwartą sylwetkę. Przeskakuje między odbiciami wędrowców.")},
    {TEXT("Dzieci czarnego deszczu"),TEXT("Psy z dolnej zmiany"),TEXT("Psy nauczyły się czekać przy wyjściach z szybów. Nie szczekają, kiedy nadchodzi zmiana.")}
};
}
void ASurvivalCharacter::MiraGuardKill(int Region,const FVector& Death){
    if(!MiraBuilt||!Valley.IsValid())return;
    MiraNightKill(WildDuel);
    for(int K=0;K<10;++K){
        auto& J=Mira.Convoy[K];
        if(J.Lost()==3||!J.Stage||J.Stage==5||J.Score>=2)continue;
        bool Close=false;
        for(int I=0;I<MiraRoad::People;++I){
            if(J.Bleed[I]<0)continue;
            const auto P=MiraRoad::Position(J,K,Mira.After[K].Step,Mira.RoadMs[K],I);
            if(FVector::Dist2D(Death-Valley->ValleyOrigin,FVector(P.X,P.Y,P.Z))<=1200.)Close=true;
        }
        if(!Close&&Region!=K)continue;
        J.Credit(Close);
        MiraSay(FString::Printf(TEXT("Obrona   •   %s   %d/2"),*MiraBook::RegionName(K),J.Score));
        return;
    }
}
void ASurvivalCharacter::MiraGuard(bool Accept){
    using namespace MiraBook;
    const int Rank=PickM%10,K=DzHabitat::Order[Rank],Step=Mira.After[K].Step;
    auto& J=Mira.Convoy[K];
    const auto& W=Watches[K];
    const TCHAR* Label=J.Stage>=4?W.Watch:W.Road;
    TitleM=FString::Printf(TEXT("%s   /   %s   •   %d/2"),Label,*RegionName(K),J.Stage>=4?2:1);
    GoalM=18;
    HintM=W.Threat;
    if(GuardTab==19){
        static const TCHAR* Shields[]={
            TEXT("Biała kora"),TEXT("Drugi głos pod wodą"),TEXT("Ciepło spod śniegu"),TEXT("Cierń pod językiem"),
            TEXT("Mak na powiekach"),TEXT("Żywica na ostrzu"),TEXT("Cena dzwonka"),TEXT("Owoc z mogiły"),
            TEXT("Echo ostatnich słów"),TEXT("Popiół zamiast imion")};
        static const TCHAR* Stories[]={
            TEXT("Na brzozach wycięto imiona rannych. Ostatnie drzewo nosi imię medyka."),
            TEXT("Z topieli woła o pomoc ten sam człowiek, którego już wynieśliśmy. Nie pozwól medykowi zawrócić."),
            TEXT("Śnieg taje tylko nad ciałami. Pod ostatnią plamą błota coś jeszcze oddycha."),
            TEXT("Ciernie wyrosły z ust martwego strażnika. Medyk słyszy w nich prośbę o wodę."),
            TEXT("Na łące zamykają zmarłym oczy makiem. Dziś zabrakło kwiatów."),
            TEXT("Z otwartych ran płynie żywica. W kniei ktoś nacina sosny na wysokości gardła."),
            TEXT("Dzwonek przy noszach miał odstraszać bestie. Teraz biegną za każdym uderzeniem."),
            TEXT("W sadzie grzebano chorych żywcem. Medyk znalazł pod korzeniem świeży opatrunek."),
            TEXT("Iglice powtarzają ostatni krzyk każdego rannego. Dziś usłyszeliśmy go przed bitwą."),
            TEXT("Medyk zapisuje imiona w popiele. Do świtu choć jedno musi trafić do księgi żywych.")};
        auto& M=J.Medic;
        TitleM=FString::Printf(TEXT("%s   /   %s"),Shields[K],*RegionName(K));
        HintM=Stories[K];
        TrackBiome=K;TrackNode=-4;
        if(M.Body.Dead()&&M.Protection==1){
            ChoiceM=TEXT("Pacjent przeżył. Odbierz należność przy lecznicy w imieniu poległego medyka.");
            ActionM=TEXT("Odbierz nagrodę");
            if(Accept&&FVector::Dist2D(GetActorLocation(),MiraDestination())>300.)MiraSay(TEXT("Podejdź do lecznicy."));
            else if(Accept&&M.ClaimCover()){MiraReward(50+Rank*3,3,Shields[K]);PickM=Rank;}
            return;
        }
        if(!M.Job||M.Body.Dead()){ChoiceM=TEXT("Zatrudnij medyka w zakładce Medyk przy lecznicy.");return;}
        const int I=GuardPick;
        if(M.Body.Bleed||(I==2&&M.Body.Health<100&&M.Protection!=1)){
            TrackNode=-8;
            SupplyM=FString::Printf(TEXT("Zdrowie %d/100   •   Bandaże %d   •   Mikstury %d"),M.Body.Health,Mira.Bandages,Mira.Potions);
            ChoiceM=M.Body.Bleed?FString::Printf(TEXT("Medyk wykrwawi się za %d s! Podejdź do niego na 3 m."),((M.OnLitter()?2:1)*M.Body.Bleed+999)/1000):
                TEXT("Podejdź na 3 m. Zużyjesz bandaż lub, jeśli go zabraknie, miksturę.");
            ActionM=TEXT("Opatrz medyka");
            if(Accept){
                if(FVector::Dist2D(GetActorLocation(),MiraDestination())>300.)MiraSay(TEXT("Podejdź do medyka."));
                else MiraSay(M.Treat(Mira.Bandages,Mira.Potions)?TEXT("Medyk wraca do służby."):TEXT("Brak opatrunku i mikstury."));
            }
            return;
        }
        SupplyM=FString::Printf(TEXT("Medyk %d/100   •   Osłona I %s   II %s   •   ↑ ↓  %s"),M.Body.Health,
            M.Assigned(0)?TEXT("tak"):TEXT("nie"),M.Assigned(1)?TEXT("tak"):TEXT("nie"),
            I==0?TEXT("Włócznik I"):I==1?TEXT("Włócznik II"):TEXT("Medyk"));
        ChoiceM=M.Protection==1?TEXT("Pacjent żyje. Wybierz medyka strzałkami i odbierz nagrodę przy lecznicy."):
            M.Protection==2?TEXT("Nagroda odebrana. Nadal możesz zmieniać ochronę."):
            TEXT("Przydziel włócznika. Musi osłonić nosze w promieniu 4 m, a uzdrowiciel uratować pacjenta.");
        if(I==2){
            if(M.Protection!=1)return;
            ActionM=TEXT("Odbierz nagrodę");
            if(Accept&&FVector::Dist2D(GetActorLocation(),MiraDestination())>300.)MiraSay(TEXT("Podejdź do lecznicy."));
            else if(Accept&&M.ClaimCover()){MiraReward(50+Rank*3,3,Shields[K]);PickM=Rank;}
            return;
        }
        if(!M.Assigned(I)&&!J.Post.Ready(I)){ChoiceM=TEXT("Wybierz zdrowego włócznika lub zatrudnij go w zakładce Zaciąg.");return;}
        ActionM=M.Assigned(I)?TEXT("Odwołaj z ochrony"):TEXT("Przydziel do ochrony");
        if(Accept&&M.Toggle(I,J.Post))MiraSay(M.Assigned(I)?TEXT("Włócznik osłoni ewakuację."):TEXT("Włócznik zwolniony z ochrony."));
        return;
    }
    if(GuardTab==9){
        static const TCHAR* Rounds[]={
            TEXT("Dwoje pod brzozą"),TEXT("Nie puszczaj liny"),TEXT("Oddech na szkle"),TEXT("Przejście przez ciernie"),
            TEXT("Miód na płótnie"),TEXT("Światło między sosnami"),TEXT("Ręce zamiast kół"),TEXT("Płótno spod jabłoni"),
            TEXT("Ciepła strona lustra"),TEXT("Ostatni z szybu")};
        static const TCHAR* Appeals[]={
            TEXT("Felczer zszył dwa worki po soli. Jednego użyje na nosze. Drugi ma nadzieję oddać młynarzowi."),
            TEXT("Ratowniczka wiąże sznur do pasa. Bagno oddaje ludzi tylko tym, którzy wiedzą, gdzie ciągnąć."),
            TEXT("Medyk nosi lusterko po córce. Dopóki na szkle osiada para, nie zostawi nikogo na śniegu."),
            TEXT("Dawny kat przerobił pasy z pręgierza na uchwyty noszy. Pierwszy raz ma kogoś wynieść żywego."),
            TEXT("Pszczelarka rozpoznaje rannych po brzęczeniu much. Potrzebuje płótna i kogoś, kto osłoni drogę."),
            TEXT("Między sosnami migoczą błędne ognie. Latarnia sanitariusza zawsze kołysze się dwa razy."),
            TEXT("Wozy grzęzną w drucie. Na poboczu stoją trzy puste pary butów. Sanitariusz zdejmuje własne."),
            TEXT("Kobieta rozcięła całun na pasy. Mówi, że umarli nie zmarzną, a żywi wciąż mogą."),
            TEXT("Na lodzie widać dwie sylwetki. Jedna wraca bez noszy. Pomóż medykowi zmienić ten obraz."),
            TEXT("Ratownik liczy wdechy w rytmie uderzeń kilofa. Po zawale tylko ten rytm pozwalał mu zasnąć.")};
        auto& M=J.Medic;
        TitleM=FString::Printf(TEXT("%s   /   %s"),Rounds[K],*RegionName(K));
        HintM=Appeals[K];
        TrackBiome=K;TrackNode=-4;
        if(!J.Clinic){ChoiceM=TEXT("Najpierw postaw lecznicę w tym biomie.");return;}
        SupplyM=FString::Printf(TEXT("Złoto %d/25   •   Bandaże %d/2   •   Medyk %d/1"),Mira.Gold,Mira.Bandages,int(M.Job!=0));
        if(M.Body.Dead()&&M.Job!=2){
            SupplyM=FString::Printf(TEXT("Złoto %d/25   •   Bandaże %d/2"),Mira.Gold,Mira.Bandages);
            ChoiceM=TEXT("Medyk zmarł. Zatrudnij następcę przy lecznicy i przydziel mu ochronę.");
            ActionM=TEXT("Zatrudnij następcę");
        }else if(M.Body.Bleed){
            ChoiceM=TEXT("Medyk krwawi! Otwórz Noś lub opatrz go w Ochronie.");return;
        }else if(M.Job==1||M.Job==3){
            SupplyM=M.Load==6?TEXT("Na noszach zielarz"):M.Load>=3?TEXT("Na noszach strażnik"):M.Load>=0?TEXT("Na noszach mieszkaniec"):
                J.Dispatch(K,Step)>=0?TEXT("Medyk szuka dojścia do rannego."):TEXT("Medyk czuwa przy lecznicy.");
            ChoiceM=M.Job==3?TEXT("Nagroda odebrana. Medyk nadal rusza po rannych."):TEXT("Osłaniaj medyka. Po pierwszym transporcie i leczeniu wróć po nagrodę.");
            return;
        }
        if(!M.Body.Dead()||M.Job==2)ChoiceM=M.Job?TEXT("Pacjent przeżył. Podejdź do lecznicy na 3 m."):TEXT("Podejdź do lecznicy na 3 m. Medyk ma własne nosze i sam rusza po rannych.");
        if(!M.Body.Dead()||M.Job==2)ActionM=M.Job?TEXT("Odbierz nagrodę"):TEXT("Zatrudnij medyka");
        if(Accept){
            if(FVector::Dist2D(GetActorLocation(),MiraDestination())>300.)MiraSay(TEXT("Podejdź do lecznicy."));
            else if(M.Pay()){MiraReward(50+Rank*3,3,Rounds[K]);PickM=Rank;}
            else MiraSay(M.Hire(J.Clinic!=0,Mira.Gold,Mira.Bandages)?TEXT("Medyk objął dyżur."):TEXT("Potrzebujesz 25 złota i dwóch bandaży."));
        }
        return;
    }
    if(GuardTab==10){
        static const TCHAR* Vigils[]={
            TEXT("Szew na brzozie"),TEXT("Płacz w trzcinach"),TEXT("Ostatni oddech pod lodem"),TEXT("Kolce w całunie"),
            TEXT("Zerwany wianek"),TEXT("Sosnowa trumna"),TEXT("Miedziana igła"),TEXT("Gorzkie pestki"),
            TEXT("Dwa echa"),TEXT("Czarny opatrunek")};
        static const TCHAR* Traces[]={
            TEXT("Dzieci zaszyły rozdartą korę brzozy. Tak medyk uczył je zamykać rany. Pod drzewem zaczyna się trop."),
            TEXT("Ktoś w trzcinach woła medyka po imieniu. To ten sam głos, który wywabił go z lecznicy."),
            TEXT("W lodzie zastygły pęcherzyki powietrza. Ślady pazurów prowadzą od przerębla w stronę boru."),
            TEXT("Z całunu wyjęto ciernie i jeden mleczny ząb bestii. Matka młodego wróci po zmroku."),
            TEXT("Dziewczynka przyniosła wianek dla medyka. Rozszarpała go, gdy zrozumiała, co przykrywa płótno."),
            TEXT("Na wieku trumny drwal wyciął dwa łby. Obie bestie krążą jeszcze między sosnami."),
            TEXT("Medyk zdołał wbić igłę w pysk napastnika. Na stepie co kilka kroków błyszczy kropla krwi."),
            TEXT("W torbie po lekach znaleźliśmy pestki i dwa ludzkie palce. Trop urywa się pod jabłonią."),
            TEXT("Jedno echo powtarza krzyk medyka. Drugie odpowiada wyciem z przeciwnej strony iglic."),
            TEXT("Z popiołu wyciągnięto bandaż. Na odwrocie medyk zdążył zapisać pory polowań bestii.")};
        auto& M=J.Medic;
        TitleM=FString::Printf(TEXT("Żałoba   /   %s   •   %s"),Vigils[K],*RegionName(K));
        if(!M.Vigil){HintM=TEXT("Przysięgę można złożyć po śmierci miejscowego medyka.");return;}
        HintM=Traces[K];
        TrackBiome=K;TrackNode=-4;
        if(M.Vigil==5){ChoiceM=TEXT("Zemsta dokonana. W lecznicy zapisano imię poległego.");return;}
        if(M.Vigil==2||M.Vigil==3){
            TrackNode=-2;
            SupplyM=FString::Printf(TEXT("Tropy %d/2   •   %s"),M.Vigil-2,M.NeedsNight(K)?TEXT("Noc 19–6"):TEXT("Dzień 6–19"));
            ChoiceM=TEXT("Osobiście zabij bestię z miejscowego patrolu we wskazanej porze. Drugi trop wymaga przeciwnej pory.");
            return;
        }
        ChoiceM=TEXT("Podejdź do lecznicy na 3 m. Zatrudnienie następcy nie przerywa przysięgi.");
        ActionM=M.Vigil==1?TEXT("Przysięgnij zemstę"):TEXT("Odbierz nagrodę");
        if(Accept){
            if(FVector::Dist2D(GetActorLocation(),MiraDestination())>300.)MiraSay(TEXT("Podejdź do lecznicy."));
            else if(M.Visit()&&M.Vigil==5){MiraReward(55+Rank*3,3,Vigils[K]);PickM=Rank;}
            else MiraSay(TEXT("Przysięga złożona. Sprawdź porę pierwszego polowania."));
        }
        return;
    }
    if(GuardTab==11){
        static const TCHAR* LastWatch[]={
            TEXT("Grot w złotej korze"),TEXT("Latarnia pod wodą"),TEXT("Śnieg bez śladów"),TEXT("Złamany rygiel"),
            TEXT("Wosk na powiekach"),TEXT("Ostatni sygnał rogu"),TEXT("Zardzewiała ostroga"),TEXT("Gałąź na równi z gardłem"),
            TEXT("Sople na cięciwie"),TEXT("Proch z hełmu")};
        static const TCHAR* LastWords[]={
            TEXT("W pniu tkwi grot straży. Pod nim ktoś wydrapał liczbę kroków od bramy do miejsca śmierci."),
            TEXT("Latarnia wartownika świeci pod wodą. Bestie z bagna prowadzą do niej następnych ludzi."),
            TEXT("Zawieja zasypała ciało. Na białym szlaku pozostały tylko ślady zębów na tarczy."),
            TEXT("Straż przytrzymywała bramę własnymi plecami. Ciernie po drugiej stronie wciąż drżą."),
            TEXT("Pszczelarze zalali woskiem oczy poległych. Nocą z uli dochodzi chrzęst pancerza."),
            TEXT("Ktoś odciął róg od pasa wartownika. Teraz z lasu co noc rozlega się alarm."),
            TEXT("Na drucie znaleziono ostrogę. Wybita na niej data to dzień przyjęcia do straży."),
            TEXT("Na jabłoni wisi rozpruty kołnierz. Owoce pod nim pokryły się czarnymi plamami."),
            TEXT("W lodzie utkwiła strzała. W jej odbiciu widać bestię, która obeszła wieżę od tyłu."),
            TEXT("Z hełmu wysypano popiół. Na dnie ktoś schował list do załogi następnej zmiany.")};
        auto& Unit=J.Post;
        TitleM=FString::Printf(TEXT("Odwet   /   %s   •   %s"),LastWatch[K],*RegionName(K));
        if(!Unit.Fallen){HintM=TEXT("Straż nie straciła tu nikogo. Odwet wymaga śmierci włócznika lub łucznika.");return;}
        HintM=LastWords[K];
        TrackBiome=K;TrackNode=Unit.Revenge==1||Unit.Revenge==2?-2:-7;
        if(Unit.Revenge==4){ChoiceM=TEXT("Dług spłacony. Na krzyżu wisi znak straży.");return;}
        if(TrackNode==-2){
            SupplyM=FString::Printf(TEXT("Odwet %d/2   •   dzień +1   •   noc +2"),Unit.Revenge-1);
            ChoiceM=TEXT("Osobiście zabij bestię z tutejszego patrolu w biomie. Noc trwa od 19 do 6.");
            return;
        }
        ChoiceM=TEXT("Podejdź na 3 m do krzyża ze znakiem straży przy starym domu.");
        ActionM=Unit.Revenge?TEXT("Odbierz nagrodę"):TEXT("Przysięgnij odwet");
        if(Accept){
            if(FVector::Dist2D(GetActorLocation(),MiraDestination())>300.)MiraSay(TEXT("Podejdź do krzyża straży."));
            else if(Unit.Settle()){MiraReward(50+Rank*3,3,LastWatch[K]);PickM=Rank;}
            else if(Unit.Pledge())MiraSay(TEXT("Przysięga złożona. Odszukaj miejscowy patrol bestii."));
        }
        return;
    }
    const bool PickResident=GuardTab==1&&GuardPick==2&&J.Moving()&&J.Urgent()>=0&&J.Post.Evac<0;
    const bool PickGuard=GuardTab==1&&GuardPick==1&&J.Post.Patient()>=0;
    if(GuardTab==1&&J.Pharmacy.Trail.Body.Bleed&&J.Carried<0&&J.Post.Evac<0&&!J.Medic.Evacuating&&
       (J.Pharmacy.Trail.Hero||GuardPick==3||(!PickGuard&&!PickResident&&!J.Medic.Body.Bleed))){
        auto& T=J.Pharmacy.Trail;
        TrackBiome=K;TrackNode=T.Hero?-4:-9;
        TitleM=FString::Printf(TEXT("Nosze dla zielarza   /   %s"),*RegionName(K));
        const auto Point=MiraDestination();
        const double Gap=FVector::Dist2D(GetActorLocation(),Point);
        const bool Transfer=T.Carrier>=0||J.Medic.Load==6;
        HintM=TEXT("Nosze spowalniają krwawienie o połowę. W lecznicy wybierz Na ratunek, żeby dodatkowo założyć bandaż.");
        SupplyM=FString::Printf(TEXT("Zielarz   •   %d s   •   Do celu %.1f m   •   Porcje %d"),T.Seconds(J.Medic.Load==6),Gap/100.,J.Pharmacy.Available());
        if(!Mira.Stretcher){ChoiceM=TEXT("Wykonaj nosze w zakładce Nosze. Możesz też osłaniać ratowników.");return;}
        ChoiceM=T.Hero?(J.Pharmacy.Available()?TEXT("Podejdź do uzdrowiciela i zaczekaj na leczenie. V odkłada zielarza."):
            TEXT("Brak leków. Przynieś zielarza do lecznicy i uzupełnij Magazyn.")):
            Transfer?TEXT("Podejdź do noszy ratownika na 2 m. V przejmuje transport."):TEXT("Podejdź do rannego na 2 m i naciśnij V.");
        ActionM=T.Hero?TEXT("Odłóż zielarza"):Transfer?TEXT("Przejmij zielarza"):TEXT("Podnieś zielarza");
        if(Accept){
            if(T.Hero){T.Hero=false;MiraSay(TEXT("Zielarz odłożony. Ratownicy mogą znów po niego ruszyć."));}
            else if(Gap>200.||FMath::Abs(GetActorLocation().Z-Point.Z)>200.||
                GetWorld()->LineTraceTestByObjectType(GetActorLocation(),Point+FVector(0,0,85),FCollisionObjectQueryParams(ECC_WorldStatic)))
                MiraSay(TEXT("Podejdź bliżej zielarza bez przeszkód po drodze."));
            else MiraSay(Mira.LiftHerbalist(K)?TEXT("Zielarz na noszach. Wróć do lecznicy."):TEXT("Nosze są zajęte."));
        }
        return;
    }
    if(GuardTab==1&&J.Medic.Body.Bleed&&J.Carried<0&&J.Post.Evac<0&&
       (J.Medic.Evacuating||(!PickGuard&&!PickResident))){
        auto& M=J.Medic;
        TrackBiome=K;TrackNode=M.Evacuating?-4:-8;
        TitleM=FString::Printf(TEXT("Nosze dla medyka   /   %s"),*RegionName(K));
        const FVector Point=MiraDestination();
        const double Gap=FVector::Dist2D(GetActorLocation(),Point);
        HintM=TEXT("Na noszach medyk krwawi dwa razy wolniej. Zabieg wymaga jednej porcji z magazynu lecznicy.");
        SupplyM=FString::Printf(TEXT("Medyk   •   %d s   •   %.1f m do celu"),((M.OnLitter()?2:1)*M.Body.Bleed+999)/1000,Gap/100.);
        if(M.Carrier>=0){
            ChoiceM=TEXT("Włócznik niesie medyka. Możesz przejąć transport z odległości 2 m lub opatrzyć go w Ochronie.");
            if(!Mira.Stretcher||Mira.Carrying())return;
            ActionM=TEXT("Przejmij medyka");
            if(Accept){
                if(Gap>200.||FMath::Abs(GetActorLocation().Z-Point.Z)>200.||
                   GetWorld()->LineTraceTestByObjectType(GetActorLocation(),Point+FVector(0,0,85),FCollisionObjectQueryParams(ECC_WorldStatic)))
                    MiraSay(TEXT("Podejdź bliżej włócznika."));
                else if(M.Transfer(Mira.Stretcher!=0,Mira.Carrying()))MiraSay(TEXT("Medyk na twoich noszach."));
            }
            return;
        }
        if(!Mira.Stretcher){ChoiceM=TEXT("Zbuduj nosze w zakładce Nosze albo opatrz medyka w Ochronie.");return;}
        ChoiceM=M.Evacuating?TEXT("Podejdź do lecznicy i zaczekaj na pomoc. V odkłada medyka."):TEXT("Podejdź do medyka na 2 m. V podnosi rannego.");
        ActionM=M.Evacuating?TEXT("Odłóż medyka"):TEXT("Podnieś medyka");
        if(Accept){
            if(M.Evacuating)M.Evacuating=false;
            else if(Gap>200.||FMath::Abs(GetActorLocation().Z-Point.Z)>200.||
                GetWorld()->LineTraceTestByObjectType(GetActorLocation(),Point+FVector(0,0,85),FCollisionObjectQueryParams(ECC_WorldStatic)))
                MiraSay(TEXT("Podejdź bliżej medyka bez przeszkód po drodze."));
            else MiraSay(M.Lift(Mira.Stretcher!=0,Mira.Carrying())?TEXT("Medyk na noszach. Wróć do lecznicy."):TEXT("Nosze są zajęte."));
        }
        return;
    }
    if(GuardTab==1&&!PickResident&&J.Carried<0&&J.Post.Patient()>=0){
        auto& Unit=J.Post;
        const int Free=Unit.Patient(J.Medic.Load-3);
        const int I=Free>=0?Free:Unit.Patient();
        const bool Loaded=Unit.Evac>=0;
        if(J.Medic.Load==I+3){
            TrackBiome=K;TrackNode=-4;
            TitleM=TEXT("Ewakuacja straży");
            ChoiceM=TEXT("Medyk już niesie strażnika do lecznicy.");return;
        }
        TrackBiome=K;TrackNode=Loaded&&J.Clinic?-4:-6;
        TitleM=FString::Printf(TEXT("Nosze dla straży   /   %s"),*RegionName(K));
        const FVector Point=MiraDestination();
        const double Gap=FVector::Dist2D(GetActorLocation(),Point);
        SupplyM=FString::Printf(TEXT("%s   •   %d s   •   %.1f m   •   Lecznica %d/1"),I==2?TEXT("Łucznik"):I?TEXT("Włócznik II"):TEXT("Włócznik I"),((Loaded?2:1)*Unit.Crew[I].Bleed+999)/1000,Gap/100.,J.Clinic);
        HintM=J.Clinic?TEXT("Uzdrowiciel zużyje jedną porcję z magazynu. Na noszach krwawienie zwalnia o połowę."):TEXT("Brak lecznicy. Możesz użyć bandaża lub mikstury w zakładce Ratunek.");
        if(!Mira.Stretcher){ChoiceM=TEXT("Zbuduj nosze w zakładce Nosze albo udziel pomocy w zakładce Ratunek.");return;}
        ChoiceM=Loaded?TEXT("G zamyka dziennik. Podejdź do uzdrowiciela lub odłóż rannego klawiszem V."):TEXT("Podejdź na 2 m. Najpierw zabierzesz osobę, której zostało najmniej czasu.");
        ActionM=Loaded?TEXT("Odłóż strażnika"):TEXT("Połóż na noszach");
        if(Accept){
            if(Loaded)Unit.Evac=-1;
            else if(Mira.Carrying())MiraSay(TEXT("Nosze są zajęte."));
            else if(Gap>200.||FMath::Abs(GetActorLocation().Z-Point.Z)>200.||
                GetWorld()->LineTraceTestByObjectType(GetActorLocation(),Point+FVector(0,0,85),FCollisionObjectQueryParams(ECC_WorldStatic)))
                MiraSay(TEXT("Podejdź bliżej rannego, bez przeszkód po drodze."));
            else if(Unit.LiftGuard(J.Medic.Load-3))MiraSay(TEXT("Strażnik na noszach."));
        }
        return;
    }
    if(GuardTab>=16){
        static const TCHAR* RescueTitles[]={
            TEXT("Pod rozłupanym pniem"),TEXT("Nie oddawaj go wodzie"),TEXT("Śnieg pije pierwszy"),TEXT("Ostatni klucz"),
            TEXT("Cisza pod ulem"),TEXT("Urwany gwizd"),TEXT("Miedź na języku"),TEXT("Pod drzewem skazańców"),
            TEXT("Ciepło dłoni"),TEXT("Jeszcze jeden oddech")};
        static const TCHAR* RescueStories[]={
            TEXT("Strażnik wbił ostrze w brzozę, żeby nie upaść. Z pnia i z rękawa cieknie ten sam ciemny sok."),
            TEXT("Z trzcin dobiegają dwa głosy. Tylko jeden z nich wciąż nabiera powietrza."),
            TEXT("Krew zamarza na paskach zbroi. Pod nimi serce bije coraz wolniej."),
            TEXT("Wartownik zaciska dłoń na kluczu. Prosi, żeby nie zamykać go w ciemności."),
            TEXT("Pszczoły obsiadły zakrwawiony kołnierz. Odpędź je, zanim założysz opatrunek."),
            TEXT("Ogar czeka na ostatni gwizd. Nie pozwól, żeby usłyszał go tej nocy."),
            TEXT("Ranny czuje w ustach smak miedzi. Nie ma siły wypluć złamanego zęba."),
            TEXT("Ktoś rozciął stary stryczek na bandaże. Na ratunek zostało niewiele czasu."),
            TEXT("W lodzie wartownik już leży bez ruchu. Na trakcie wciąż możesz zmienić jego los."),
            TEXT("Pod sadzą widać ślad dłoni. Ktoś próbował doczołgać się do lampy.")};
        static const TCHAR* Roles[]={TEXT("Włócznik I"),TEXT("Włócznik II"),TEXT("Łucznik")};
        auto& Unit=J.Post;
        const bool Aid=GuardTab==18,Plate=GuardTab==17;
        TitleM=FString::Printf(TEXT("%s   /   %s"),Aid?RescueTitles[K]:Plate?TEXT("Pancerz straży"):TEXT("Broń straży"),*RegionName(K));
        if(!J.Inhabited()&&!(Aid&&Unit.Patient()>=0)){HintM=TEXT("Najpierw doprowadź rodzinę do celu lub odbuduj osadę.");return;}
        TrackBiome=K;TrackNode=-5;
        const int Wounded=Unit.Patient();
        const int I=Aid&&Wounded>=0?Wounded:GuardPick;
        const auto& D=Unit.Crew[I];
        if(Aid&&Wounded>=0){
            TrackNode=-6;
            HintM=RescueStories[K];
            const FVector Point=MiraDestination();
            const double Gap=FVector::Dist2D(GetActorLocation(),Point);
            SupplyM=FString::Printf(TEXT("%s   •   %d s   •   %.1f m   •   Bandaże %d   •   Mikstury %d"),Roles[I],(((Unit.Evac==I||J.Medic.Load==I+3)?2:1)*D.Bleed+999)/1000,Gap/100.,Mira.Bandages,Mira.Potions);
            ChoiceM=TEXT("V do 3 m zużywa bandaż lub miksturę. Zakładka Noś pozwala zabrać strażnika do lecznicy.");
            ActionM=TEXT("Zatamuj krwawienie");
            if(Accept){
                if(Gap>300.||FMath::Abs(GetActorLocation().Z-Point.Z)>200.)MiraSay(TEXT("Podejdź bliżej rannego."));
                else MiraSay(Unit.Help(I,Mira.Bandages,Mira.Potions)?TEXT("Strażnik żyje. Po walce sprawdź Ratunek przy domu."):TEXT("Przygotuj bandaż lub miksturę."));
            }
            return;
        }
        const bool Here=FVector::Dist2D(GetActorLocation(),MiraDestination())<=300.;
        if(Aid&&Unit.Rescue==1){
            HintM=TEXT("Strażnicy przywiązali do drzewca pasek z zakrwawionego opatrunku.");
            ChoiceM=TEXT("Podejdź do domu na 3 m, by odebrać nagrodę za uratowanie strażnika.");
            ActionM=TEXT("Zakończ ratunek");
            if(Accept&&!Here)MiraSay(TEXT("Podejdź do domu na 3 m."));
            if(Accept&&Here&&Unit.PayRescue()){MiraReward(50+Rank*3,3,RescueTitles[K]);PickM=Rank;}
            return;
        }
        HintM=TEXT("↑ ↓ wybiera strażnika. Broń zwiększa obrażenia, pancerz ogranicza obrażenia od bestii. Materiały wykonasz na stronie 18.");
        if(!Unit.Posted(I)||D.Dead()){
            ChoiceM=FString::Printf(TEXT("%s   •   %s"),Roles[I],D.Dead()?TEXT("Poległ. Zatrudnij następcę w zakładce Zaciąg."):I==2?TEXT("Zbuduj wieżę."):TEXT("Wolne miejsce. Otwórz Zaciąg."));
            return;
        }
        SupplyM=FString::Printf(TEXT("%s   •   Zdrowie %d/100   •   Broń +%d   •   Pancerz %d%%"),Roles[I],D.Health,8*D.Weapon,25*D.Armour);
        if(D.Bleed){ChoiceM=TEXT("Strażnik krwawi! Otwórz Ratunek.");return;}
        if(Aid){
            HintM=Unit.Rescue==2?TEXT("Nagroda odebrana. Nadal możesz ratować strażników."):TEXT("Uratuj krwawiącego strażnika. Leczenie lekkich ran nie kończy tego zadania.");
            ChoiceM=TEXT("↑ ↓ wybiera strażnika. Lekkie rany opatrz przy domu po walce.");
            if(D.Health<100&&!Unit.Active()){
                ActionM=TEXT("Opatrz lekkie rany");
                if(Accept&&!Here)MiraSay(TEXT("Podejdź do domu na 3 m."));
                if(Accept&&Here)MiraSay(Unit.Help(I,Mira.Bandages,Mira.Potions)?TEXT("Strażnik opatrzony."):TEXT("Brak bandaża lub mikstury."));
            }
            return;
        }
        const int Tier=Plate?D.Armour:D.Weapon;
        if(Tier==2||Unit.Active()||Unit.Breach){ChoiceM=Tier==2?TEXT("Najwyższy poziom wyposażenia."):TEXT("Zakończ obronę i napraw wyłom.");return;}
        ChoiceM=FString::Printf(TEXT("Przy domu   •   Sztabki żelaza %d/%d   •   Drut miedziany %d/1"),Mira.Made[0],Tier+(Plate?2:1),Mira.Made[1]);
        ActionM=Plate?(Tier?TEXT("Załóż kirys"):TEXT("Załóż kolczugę")):I==2?(Tier?TEXT("Wydaj łuk wojenny"):TEXT("Wydaj łuk wzmocniony")):(Tier?TEXT("Wydaj pikę"):TEXT("Wydaj żelazną włócznię"));
        if(Accept){
            if(!Here)MiraSay(TEXT("Podejdź do domu na 3 m."));
            else MiraSay(Unit.Crew[I].Fit(Plate,Mira.Made[0],Mira.Made[1])?TEXT("Wyposażenie wydane."):TEXT("Brakuje sztabek lub drutu."));
        }
        return;
    }
    if(GuardTab==14||GuardTab==15){
        static const TCHAR* Recruits[]={
            TEXT("Bractwo zdartej kory"),TEXT("Warta ostatniej łodzi"),TEXT("Ślub na odmrożone dłonie"),TEXT("Klucznicy bez cel"),
            TEXT("Dym nad pasieką"),TEXT("Ci, co nie gwiżdżą"),TEXT("Kompania pękniętej łuski"),TEXT("Straż pustych pętli"),
            TEXT("Przysięga pod taflą"),TEXT("Warta po ostatnim dzwonku")};
        static const TCHAR* Pleas[]={
            TEXT("Garbarz rozpoznał na pniu skórę brata. Prosi o włócznię i miejsce przy bramie."),
            TEXT("Flisaczka przybiła do pomostu z pustą łodzią. Wciąż słyszy pasażerów pod deskami."),
            TEXT("Traper nie czuje już palców. Przywiąż mu broń do ręki, zanim nadejdzie zamieć."),
            TEXT("Dawny dozorca otworzył wszystkie cele. Teraz chce strzec tych, których więził."),
            TEXT("Podkurzacz pszczelarza wciąż dymi. Jego córka chce objąć po nim wartę."),
            TEXT("Łowca zaszył w kapturze mały dzwonek. Na gwizd odpowiadają tu tylko ogary."),
            TEXT("Ostatni druciarz przyniósł pancerz zdjęty z martwego zwiadowcy. Chce zasłużyć na jego znak."),
            TEXT("Sadownicy przecięli sznury i zbili z szubienicy drzewce. Brakuje dowódcy."),
            TEXT("Odbicie strażniczki zostało pod lodem. Ona sama czeka przy domu na rozkaz."),
            TEXT("Górnik liczy hełmy tych, którzy nie wrócili. Chce strzec rodzin z dolnego szybu.")};
        auto& Unit=J.Post;
        TitleM=FString::Printf(TEXT("%s   /   %s"),GuardTab==14?Recruits[K]:TEXT("Szkolenie straży"),*RegionName(K));
        if(!J.Inhabited()&&(GuardTab!=14||!J.Medic.Active()||!MiraRoad::Direction(Step))){
            HintM=TEXT("Zakończ przesiedlenie lub po wyroku zatrudnij medyka do wcześniejszego zaciągu.");return;
        }
        TrackBiome=K;TrackNode=J.Inhabited()?-5:-4;
        const bool TrainingTab=GuardTab==15;
        auto& Supplies=LocalGoods.stock[K][K%2];
        HintM=!J.Inhabited()?TEXT("Podejdź do lecznicy na 3 m. Po zaciągu przydziel włócznika w zakładce Ochrona."):TrainingTab?TEXT("Trzy stopnie szkolenia. Każdy przyspiesza ataki i zwiększa obrażenia całej straży, w tym łucznika na wieży."):Pleas[K];
        SupplyM=FString::Printf(TEXT("Straż %d/2   •   Trening %d/3   •   Złoto %d   •   Susz %d   •   %s %d"),Unit.Living(),Unit.Drill,Mira.Gold,Mira.Made[5],*GoodsName(K,K%2),Supplies);
        const bool Collect=!TrainingTab&&Unit.Enlist==2;
        if(Unit.Active()||Unit.Breach){ChoiceM=TEXT("Zakończ obronę i napraw ewentualne szkody w zakładce Buduj.");return;}
        if(Collect){
            ChoiceM=TEXT("Straż sprawdziła się w walce. Wróć do domu po nagrodę.");
            ActionM=TEXT("Zakończ zaciąg");
        }else if(TrainingTab){
            if(!Unit.Living()||Unit.Drill==3){ChoiceM=Unit.Living()?TEXT("Straż osiągnęła najwyższy stopień."):TEXT("Najpierw zatrudnij strażnika w zakładce Zaciąg.");return;}
            ChoiceM=FString::Printf(TEXT("Koszt %d złota i %d × %s. Po treningu niech straż trafi bestię przy osadzie."),Unit.DrillPrice(),Unit.Drill+1,*GoodsName(K,K%2));
            ActionM=TEXT("Przeszkol oddział");
        }else{
            ChoiceM=Unit.Enlist==3?TEXT("Nagroda odebrana. Oddział nadal broni osady."):
                !Unit.Living()?TEXT("Przygotuj susz owocowy w warsztacie na str. 18. Zatrudnij i wyszkol strażnika."):
                !Unit.Drill?TEXT("Otwórz Trening i przeszkol oddział."):TEXT("Niech wyszkolona straż trafi potwora. Możesz zaczekać na nocny napad.");
            if(Unit.BowmanNeeded())ChoiceM=TEXT("Łucznik poległ. Najpierw uzupełnij obsadę wieży.");
            else if(Unit.Living()==2)return;
            ActionM=FString::Printf(TEXT("Zaciąg za %d złota i 1 susz"),Unit.HirePrice());
        }
        if(Accept){
            if(FVector::Dist2D(GetActorLocation(),MiraDestination())>300.){MiraSay(J.Inhabited()?TEXT("Podejdź do domu na 3 m."):TEXT("Podejdź do lecznicy na 3 m."));return;}
            if(Collect){if(Unit.PayRecruit()){MiraReward(40+Rank*3,3,Recruits[K]);PickM=Rank;}}
            else if(TrainingTab)MiraSay(Unit.Train(Mira.Gold,Supplies)?TEXT("Straż zakończyła ćwiczenia."):TEXT("Brak złota lub miejscowych zapasów."));
            else MiraSay(Unit.Hire(Mira.Gold,Mira.Made[5])?TEXT("Strażnik wyrusza na patrol."):TEXT("Brak złota lub suszu."));
        }
        return;
    }
    if(GuardTab==12||GuardTab==13){
        static const TCHAR* Calls[]={
            TEXT("Poroże pod bramą"),TEXT("Drugi brzeg milczy"),TEXT("Ślady w popiele pieca"),TEXT("Klucz pod językiem"),
            TEXT("Rój po zmroku"),TEXT("Nie odpowiadaj na gwizd"),TEXT("Dzwon z łusek"),TEXT("Sznury biją o dach"),
            TEXT("Noc bez odbicia"),TEXT("Alarm pod ziemią")};
        static const TCHAR* Omens[]={
            TEXT("Na pniach wiszą płaty skóry. Złotorożce ostrzą rogi przed nocą."),
            TEXT("Spod pomostu ktoś liczy śpiących. Nie pozwól bestiom wejść do domów."),
            TEXT("O świcie znaleziono w piecu tropy. Dziś mieszkańcy boją się rozpalić ogień."),
            TEXT("W pysku zabitej bestii tkwił klucz do bramy. Reszta stada zna drogę."),
            TEXT("Pszczoły ucichły. Coś wielkiego rozrywa ule i węszy pod drzwiami."),
            TEXT("Gwizd dochodzi spod ziemi. Ogary zbiegają się pod oknami śpiących."),
            TEXT("Straż związała łuski drutem. Jeśli zadzwonią, stado jest już przy drodze."),
            TEXT("Wiatr nie wieje, a pętle na jabłoniach kołyszą się jak wahadła."),
            TEXT("W lodzie zniknęła osada. Zostały tylko setki oczu patrzących na bramę."),
            TEXT("Zasypany szyb znów oddycha. Psy wychodzą, gdy gaśnie ostatnia lampa.")};
        auto& Fort=J.Post;
        TitleM=FString::Printf(TEXT("%s   /   %s"),GuardTab==12?TEXT("Rozbudowa"):Calls[K],*RegionName(K));
        if(!J.Inhabited()){HintM=TEXT("Doprowadź rodzinę do celu lub odbuduj osadę po utracie wszystkich mieszkańców.");return;}
        TrackBiome=K;TrackNode=-5;
        const bool Here=FVector::Dist2D(GetActorLocation(),MiraDestination())<=300.;
        if(GuardTab==12){
            HintM=TEXT("Magazyn zwiększa zapasy. Palisada daje więcej czasu na obronę. Strażnik z wieży ostrzega wcześniej i odpiera pierwszą falę.");
            if(Fort.Active()){ChoiceM=TEXT("Trwa napad. Otwórz Wartę i obroń dom.");return;}
            if(!Fort.Breach&&Fort.Fort==3){ChoiceM=Fort.Ready(2)?TEXT("Magazyn, palisada i wieża gotowe. Straż pełni nocną wartę."):TEXT("Wieża bez obsady. Sprawdź Ratunek lub Zaciąg.");return;}
            SupplyM=FString::Printf(TEXT("Poziom %d/3   •   Belki %d/%d   •   Ciosy kamienne %d/%d"),Fort.Fort,Mira.Made[3],Fort.Beams(),Mira.Made[7],Fort.Stone());
            ChoiceM=TEXT("Podejdź do domu na 3 m. Materiały przygotuj w warsztacie na str. 18.");
            ActionM=Fort.Breach?TEXT("Napraw wyłom"):Fort.Fort==0?TEXT("Postaw magazyn"):Fort.Fort==1?TEXT("Wznieś palisadę"):TEXT("Zbuduj wieżę strażniczą");
            if(Accept){
                if(!Here)MiraSay(TEXT("Podejdź do domu."));
                else MiraSay(Fort.Build(Mira.Made[3],Mira.Made[7])?TEXT("Prace zakończone."):TEXT("Brakuje materiałów."));
            }
            return;
        }
        HintM=Omens[K];
        SupplyM=FString::Printf(TEXT("Poziom %d/3   •   Fale %d/2   •   Obrona %d/%d s"),Fort.Fort,Fort.Repelled,(Fort.Strength+999)/1000,Fort.Capacity()/1000);
        if(Fort.Active()){
            if(J.Pharmacy.Plot.Siege){TrackNode=-11;ChoiceM=TEXT("Bestia w ogrodzie! Broń grządek, potem sprawdź Wartę.");return;}
            ChoiceM=Fort.Warning?TEXT("Nadciągają bestie! Zamknij dziennik i stań przy domu."):TEXT("Zabij napastnika. Odciągnięcie go na ponad 9 m zatrzymuje szkody. Nie opuszczaj osady.");
            return;
        }
        if(Fort.Contract==1){
            ChoiceM=TEXT("Podejdź do domu na 3 m po nagrodę za pierwszą skuteczną obronę.");
            ActionM=TEXT("Odbierz nagrodę");
            if(Accept&&Here&&Fort.Claim()){MiraReward(45+Rank*3,3,Calls[K]);PickM=Rank;}
            return;
        }
        ChoiceM=Fort.Breach?TEXT("Osada splądrowana. Napraw wyłom w zakładce Buduj."):Fort.Contract==2?
            TEXT("Nagroda odebrana. Potwory mogą wrócić kolejnej nocy."):
            TEXT("Bądź przy domu od 19 do 6. Odeprzyj dwie fale jednej nocy. Warta zaczyna się automatycznie.");
        return;
    }
    if(GuardTab==6){
        TitleM=TEXT("Nosze ratunkowe");
        HintM=TEXT("Belki wykonasz w warsztacie na str. 18. Bandaże zrobisz w zakładce Bandaż na tej stronie.");
        SupplyM=FString::Printf(TEXT("Belki %d/2   •   Bandaże %d/2"),Mira.Made[3],Mira.Bandages);
        if(Mira.Stretcher){ChoiceM=TEXT("Gotowe. W zakładce Noś podnieś rannego. Na noszach krwawi dwa razy wolniej.");return;}
        ChoiceM=TEXT("Jeden komplet wystarczy na wszystkie wyprawy.");
        ActionM=TEXT("Zmontuj nosze");
        if(Accept)MiraSay(Mira.MakeStretcher()?TEXT("Nosze gotowe do drogi."):TEXT("Brakuje belek lub bandaży."));
        return;
    }
    if(GuardTab==7){
        TrackBiome=K;TrackNode=-4;
        TitleM=FString::Printf(TEXT("Lecznica   /   %s"),*RegionName(K));
        HintM=TEXT("Możesz zbudować lecznicę przed przesiedleniem. Belki i ciosy kamienne wykonasz na str. 18.");
        if(J.Clinic){
            const bool Here=FVector::Dist2D(GetActorLocation(),MiraDestination())<=300.;
            auto& Store=J.Pharmacy;
            if(GuardPick==7){
                auto& Plot=Store.Plot;
                TitleM=FString::Printf(TEXT("Ogród zielarski   /   %s   •   %d/3"),*RegionName(K),Plot.Level);
                HintM=TEXT("Ogród powstaje obok zwykłych grządek. Pierwsza udana wyprawa dostarcza sadzonki. Wybierz Uprawę, aby je posadzić.");
                SupplyM=FString::Printf(TEXT("Mocne porcje %d/12   •   Zwykłe %d   •   Mikstura wystarcza na 2 zabiegi"),Plot.Strong,Store.Doses);
                if(Plot.Ruined()||Plot.Siege){ChoiceM=TEXT("Rozbudowa wstrzymana. Sprawdź Obronę i Odbudowę ogrodu.");return;}
                if(Plot.Level==3){ChoiceM=TEXT("Suszarnia gotowa. Zielarz przygotuje dwie mocne mikstury z jednego zbioru.");return;}
                ChoiceM=FString::Printf(TEXT("Belki %d/%d   •   Ciosy kamienne %d/%d   •   Podejdź do lecznicy na 3 m."),Mira.Made[3],2+Plot.Level,Mira.Made[7],1+Plot.Level);
                ActionM=Plot.Level==0?TEXT("Załóż ogród"):Plot.Level==1?TEXT("Doprowadź wodę"):TEXT("Postaw suszarnię");
                if(Accept){
                    if(!Here)MiraSay(TEXT("Podejdź do lecznicy."));
                    else MiraSay(Plot.Build(J.Clinic!=0,Mira.Made[3],Mira.Made[7])?TEXT("Ogród gotowy. Sprawdź Uprawę."):TEXT("Brakuje belek lub kamienia."));
                }
                return;
            }
            if(GuardPick==8){
                static const TCHAR* Gardens[]={
                    TEXT("Korzeń pod progiem"),TEXT("Światła z topieli"),TEXT("Dzwon spod śniegu"),TEXT("Ogród skazańców"),
                    TEXT("Sen bez koszmarów"),TEXT("Wilcza grządka"),TEXT("Mleko dla bezimiennych"),TEXT("Ruta z pustego sadu"),
                    TEXT("Srebrne żyłki"),TEXT("Ziele z pogorzeliska")};
                static const TCHAR* Crops[]={
                    TEXT("Blady korzeń"),TEXT("Bagienna świeca"),TEXT("Szronowy dzwonek"),TEXT("Krwawy cierń"),
                    TEXT("Senny mak"),TEXT("Wilcza paproć"),TEXT("Mlecznik"),TEXT("Dzika ruta"),TEXT("Srebrnica"),TEXT("Czarna szałwia")};
                static const TCHAR* Lore[]={
                    TEXT("Pod progiem lecznicy słychać pukanie. Zielarz chce sprawdzić, czy korzeń skazańców wyrośnie z dala od szubienicy."),
                    TEXT("Ostatni przewoźnik poszedł za błędnym światłem. Wyhoduj bagienne świece przy lecznicy, żeby nikt już nie musiał płynąć po nie nocą."),
                    TEXT("Dzwonek zakwita tylko nad zimną ziemią. Ranni proszą, żeby nie sadzić go pod ich oknami."),
                    TEXT("Krwawy cierń przyjął się na grobach. Spróbuj wyhodować go w ziemi, w której nikt nie leży."),
                    TEXT("Dzieci budzą się z tym samym krzykiem. Zielarz obiecał ich matkom wywar z sennego maku."),
                    TEXT("Paproć zwija liście, kiedy wilki zbliżają się do palisady. Dziś zwinęły się wszystkie."),
                    TEXT("Podczas burzy mlecznik wydziela gorzką biel. To ostatnia nadzieja dla rannych znalezionych na stepie."),
                    TEXT("Staruszka oddała sadzonkę ruty z grobu syna. Prosi o pierwszą miksturę dla jego siostry."),
                    TEXT("Srebrnica ciemnieje w dłoniach chorych. Zielarz chce zdążyć ze zbiorem, zanim zgaśnie ostatni liść."),
                    TEXT("Na grządce po spalonym domu ocalało jedno ziarno. Wyhoduj z niego szałwię dla tych, którzy wciąż kaszlą popiołem.")};
                auto& Plot=Store.Plot;
                TitleM=FString::Printf(TEXT("Uprawa   /   %s   •   %s"),Gardens[K],*RegionName(K));
                HintM=Lore[K];
                if(!Plot.Level){ChoiceM=TEXT("Najpierw załóż ogród w zakładce Ogród.");return;}
                if((Plot.Ruined()||Plot.Siege)&&Plot.Produced<Plot.Target(K)){ChoiceM=TEXT("Sprawdź Obronę i Odbudowę ogrodu.");return;}
                if(!Plot.Planted){
                    const int Ingredient=K%2;
                    auto& Local=LocalGoods.stock[K][Ingredient];
                    SupplyM=FString::Printf(TEXT("%s   •   %s %d/%d"),Crops[K],*GoodsName(K,Ingredient),Local,Plot.Cost(K));
                    if(!Store.Hired){ChoiceM=TEXT("Zatrudnij zielarza przy lecznicy.");return;}
                    if(!Store.Trail.Task){ChoiceM=TEXT("Wróć z zielarzem z pierwszej udanej Wyprawy po sadzonki.");return;}
                    ChoiceM=TEXT("Przynieś miejscowy surowiec do lecznicy. Po posadzeniu zielarz sam odnawia uprawę.");
                    ActionM=TEXT("Posadź sadzonki");
                    if(Accept){
                        if(!Here)MiraSay(TEXT("Podejdź do lecznicy."));
                        else MiraSay(Plot.Sow(K,Store.Hired!=0,Store.Trail.Task!=0,Local)?TEXT("Uprawa założona."):TEXT("Za mało miejscowego surowca."));
                    }
                    return;
                }
                const TCHAR* StageName=!Store.Hired?TEXT("Brak zielarza"):Store.Trail.Phase?TEXT("Przerwa"):Plot.Working()?
                    (Plot.Process<6000?TEXT("Zbiór"):TEXT("Warzenie")):Plot.Growth==72000?TEXT("Pełny zapas"):TEXT("Wzrost");
                SupplyM=FString::Printf(TEXT("%s   •   %s %d%%   •   Mocne porcje %d/12   •   Cel %d/%d"),Crops[K],StageName,
                    Plot.Working()?Plot.Process%6000/60:Plot.Growth/720,Plot.Strong,FMath::Min(Plot.Produced,Plot.Target(K)),Plot.Target(K));
                if(Plot.Paid){ChoiceM=TEXT("Nagroda odebrana. Mocne mikstury skracają przerwę między zabiegami o połowę.");return;}
                if(Plot.Produced<Plot.Target(K)){
                    ChoiceM=!Store.Hired?TEXT("Zatrudnij następcę. Ogród zachowuje postęp."):Store.Trail.Phase?
                        TEXT("Uprawa czeka na powrót zielarza z wyprawy."):TEXT("Zielarz zbiera zioła i warzy mocne mikstury. Zużyte mikstury też liczą się do celu.");
                    return;
                }
                ChoiceM=TEXT("Pierwsze wywary gotowe. Odbierz nagrodę przy lecznicy.");
                ActionM=TEXT("Zakończ uprawę");
                if(Accept&&!Here)MiraSay(TEXT("Podejdź do lecznicy."));
                else if(Accept&&Plot.Claim(K)){MiraReward(60+Rank*3,3,Gardens[K]);PickM=Rank;}
                return;
            }
            if(GuardPick>=9&&GuardPick<=28){
                static const TCHAR* DefenseNames[]={
                    TEXT("Skóra brzóz"),TEXT("Świece dla topielców"),TEXT("Ostatni dzwon"),TEXT("Ciernie pod językiem"),
                    TEXT("Nie budź śpiących"),TEXT("Wilczy głód"),TEXT("Głos spod stepu"),TEXT("Krew w bruździe"),
                    TEXT("Pęknięcie w srebrze"),TEXT("Dym nad kołyską")};
                static const TCHAR* RepairNames[]={
                    TEXT("Blizny w korze"),TEXT("Grządka nad grobem"),TEXT("Oddech pod lodem"),TEXT("Całun z ostu"),
                    TEXT("Len dla bezsennych"),TEXT("Żywica na rany"),TEXT("Węzły z ostnicy"),TEXT("Drzazgi z sadu"),
                    TEXT("Kwarcowy dren"),TEXT("Co zostało po ogniu")};
                static const TCHAR* Threats[]={
                    TEXT("Bestie zdarły korę z brzóz. Dziś zwęszyły blady korzeń pod oknem chorej."),
                    TEXT("W wodzie widać o jedno światło za dużo. Coś idzie po bagienne świece."),
                    TEXT("Szronowe dzwonki dźwięczą tylko przy zmarłych. Dziś słychać cały ogród."),
                    TEXT("Zerwany cierń zostawia w ustach smak krwi. Za płotem już słychać mlaskanie."),
                    TEXT("Dzieci zasnęły po wywarze z maku. Bez następnej dawki wrócą nocne krzyki."),
                    TEXT("W paprociach znaleziono obrożę z ludzkich włosów. Wilki wrócą po zmroku."),
                    TEXT("Spod mlecznika woła zaginiony pasterz. Nie idź za głosem. Pilnuj grządek."),
                    TEXT("Ruta odcina zapach krwi z sadu. Jeśli padnie, bestie poczują rannych."),
                    TEXT("Iglice odbijają kroki stada. Tylko przy srebrnicy słychać prawdziwe pazury."),
                    TEXT("Czarna szałwia oczyszcza oddech niemowląt. Popiół tłumi kroki bestii.")};
                auto& Plot=Store.Plot;
                TrackNode=-11;
                const bool NearBeds=FVector::Dist2D(GetActorLocation(),MiraDestination())<=300.;
                if(!Plot.Level){ChoiceM=TEXT("Najpierw załóż ogród przy lecznicy.");return;}
                static const TCHAR* Devices[]={TEXT("Kolce"),TEXT("Zatrute kolce"),TEXT("Sidła"),TEXT("Pułapka ogniowa")};
                static const TCHAR* Patterns[]={TEXT("Słodki susz"),TEXT("Kolce"),TEXT("Żywica"),TEXT("Szczęki"),TEXT("Dym"),TEXT("Stelaż z płótnem")};
                if(GuardPick==26||GuardPick==27){
                    const int I=GuardPick-26;
                    const int Next=(Plot.Variant[I]+1)%3;
                    TitleM=FString::Printf(TEXT("%s   /   %s   •   %s"),I?TEXT("Wygląd atrapy"):TEXT("Zapach przynęty"),Patterns[Plot.Pattern(I)],*RegionName(K));
                    HintM=TEXT("Pamięć stada spada o jeden stopień co trzy dni bez kontaktu z danym wariantem. Ulepszenia działają na wszystkie warianty.");
                    SupplyM=FString::Printf(TEXT("%s %d/3   •   %s %d/3   •   %s %d/3"),Patterns[I],Plot.SeenLure[I],
                        Patterns[I+2],Plot.SeenLure[I+2],Patterns[I+4],Plot.SeenLure[I+4]);
                    if(J.Post.Active()||Plot.Ruined()){ChoiceM=TEXT("Zakończ napad i odbuduj zniszczony ogród.");return;}
                    ChoiceM=FString::Printf(TEXT("Szansa pojedynczego wabika %d%%. Następny wariant — %s. Zmiana przy ogrodzie jest bezpłatna."),Plot.Appeal(I!=0),Patterns[I+2*Next]);
                    ActionM=I?TEXT("Zmień wygląd"):TEXT("Zmień zapach");
                    if(Accept){
                        if(!NearBeds)MiraSay(TEXT("Podejdź do ogrodu na 3 m."));
                        else if(Plot.ChangePattern(I!=0,J.Post))MiraSay(FString::Printf(TEXT("Wybrano — %s"),Patterns[Plot.Pattern(I)]));
                    }
                    return;
                }
                if(GuardPick==28){
                    static const TCHAR* FogNames[]={
                        TEXT("Ślepe szczęki"),TEXT("Woń znad topieli"),TEXT("Kształt w śniegu"),TEXT("Cierń pod językiem nocy"),
                        TEXT("Kukła na miedzy"),TEXT("Żywica po zmarłych"),TEXT("Cień na trawie"),TEXT("Zapach pustej spiżarni"),
                        TEXT("Odbicie w iglicach"),TEXT("Popiół nie pachnie")};
                    static const TCHAR* FogTales[]={
                        TEXT("Bestie mijają stare kolce bez wahania. Niech dziś zobaczą przy brzozach coś, czego jeszcze nie znają."),
                        TEXT("Z torfu wraca zapach ostatniej wieczerzy rybaków. Zmień woń, zanim bestie pójdą za ocalałymi."),
                        TEXT("Śnieg zdradził zarys atrapy. Stado obchodzi go nawet tam, gdzie została już tylko dziura."),
                        TEXT("Za każdym razem, gdy zielarka otwiera worek z suszem, coś odpowiada z cierni. Zmień trop."),
                        TEXT("Co rano na miedzy stoi o jedną kukłę mniej. Zastąp znajomą sylwetkę inną."),
                        TEXT("Tropiciel nauczył się odróżniać zapach naszej przynęty od zapachu ludzi. Zmyl go przed zmrokiem."),
                        TEXT("Stado omija nawet cień starej atrapy. Niech tej nocy cień padnie inaczej."),
                        TEXT("W spiżarni zostały tylko ślady pazurów. Zwab rabusia wonią, której jeszcze się nie boi."),
                        TEXT("W kryształach odbija się każdy ząb mechanizmu. Zmień jego zarys, zanim stado wróci."),
                        TEXT("Na pogorzelisku psy tropią jedną woń. Użyj innej, zanim trafią do obozu rannych.")};
                    const int I=1-K%2;
                    TitleM=FString::Printf(TEXT("Dezorientacja   /   %s   •   %s"),FogNames[K],*RegionName(K));
                    HintM=FogTales[K];
                    SupplyM=FString::Printf(TEXT("%s   •   %s   •   Pamięć %d/3   •   Wabik %d%%"),I?TEXT("Wygląd atrapy"):TEXT("Zapach przynęty"),
                        Patterns[Plot.Pattern(I)],Plot.SeenLure[Plot.Pattern(I)],Plot.Appeal(I!=0));
                    if(Plot.ConfuseJob==1){
                        ChoiceM=TEXT("Bestia pomyliła trop. Podejdź do ogrodu na 3 m.");
                        ActionM=TEXT("Odbierz nagrodę");
                        if(Accept&&!NearBeds)MiraSay(TEXT("Podejdź do ogrodu."));
                        else if(Accept&&Plot.ClaimConfusion()){MiraReward(90+Rank*3,3,FogNames[K]);PickM=Rank;}
                    }else ChoiceM=Plot.ConfuseJob?TEXT("Nagroda odebrana. Możesz nadal zmieniać wabiki."):
                        Plot.LessKnown(I)?TEXT("Ustaw ten wabik i zwab bestię do zamaskowanej pułapki, zanim stado zapomni poprzedni wariant."):
                        TEXT("Pokaż stadu wskazany rodzaj wabika podczas napadu. Następnie wybierz wariant o niższej pamięci.");
                    return;
                }
                if(GuardPick==25){
                    static const TCHAR* TrickNames[]={
                        TEXT("Zapach po zmarłym"),TEXT("Drugi topielec"),TEXT("Głód pod lodem"),TEXT("Kłamstwo cierni"),
                        TEXT("Ostatni podwieczorek"),TEXT("Drewniany strażnik"),TEXT("Ślad bez jeźdźca"),TEXT("Strach na głodnych"),
                        TEXT("Echo oddechu"),TEXT("Żelazo spod popiołu")};
                    static const TCHAR* TrickStories[]={
                        TEXT("Bestie omijają jadło po drwalu. Jego córka wciąż nosi je pod brzozę. Zmień zapach, zanim pójdą za nią."),
                        TEXT("Coś z bagna rozebrało drewniane szczęki i wrzuciło je do studni. Pokaż mu lepszą kopię."),
                        TEXT("Stado wyczuwa stary susz nawet pod śniegiem. Dziś pod oknem lecznicy znaleziono ślady pazurów."),
                        TEXT("Bestia rozpoznaje atrapę po cieniu. Zmień jej kształt, nim wróci po ostatniego zielarza."),
                        TEXT("Dzieci zostały w domach. Na łące leży nietknięta porcja. Wywab z trawy to, co czeka na ich powrót."),
                        TEXT("Na pniu ktoś wydrapał kształt naszej fałszywej pułapki. Stado zna już każdy jej ząb."),
                        TEXT("Koń wrócił bez jeźdźca. Stado nie tknęło sakwy z suszem. Przygotuj nową woń na noc."),
                        TEXT("Rano przy atrapie leżały wszystkie odgryzione palce sadownika. Bestia nauczyła się nas zwodzić."),
                        TEXT("Głód wyciąga stado z rozpadlin, lecz znajomy zapach je płoszy. Zmień przynętę."),
                        TEXT("W popiele znaleziono odbicie każdej deski atrapy. Niech następna wygląda inaczej.")};
                    const int Required=K%2;
                    TitleM=FString::Printf(TEXT("Podstęp   /   %s   •   %s"),TrickNames[K],*RegionName(K));
                    HintM=TrickStories[K];
                    SupplyM=FString::Printf(TEXT("%s   •   Pamięć %d/3   •   Poziom %d/3   •   Szansa zestawu %d%%"),
                        Required?TEXT("Atrapa"):TEXT("Przynęta"),Plot.SeenLure[Plot.Pattern(Required)],Plot.LureTier[Required]+1,Plot.Attraction());
                    if(Plot.TrickJob==1){
                        ChoiceM=TEXT("Stado dało się oszukać. Podejdź do grządek na 3 m.");
                        ActionM=TEXT("Odbierz nagrodę");
                        if(Accept&&!NearBeds)MiraSay(TEXT("Podejdź do ogrodu."));
                        else if(Accept&&Plot.ClaimTrick()){MiraReward(85+Rank*3,3,TrickNames[K]);PickM=Rank;}
                    }else ChoiceM=Plot.TrickJob?TEXT("Nagroda odebrana. Stado nadal pamięta wabiki."):
                        !Plot.SeenLure[Plot.Pattern(Required)]?TEXT("Najpierw pokaż stadu wskazany wabik podczas nocnego napadu."):
                        !Plot.LureTier[Required]?TEXT("Ustaw wskazany wabik i ponownie naciśnij V, aby ulepszyć go do poziomu II."):
                        TEXT("Zwab bestię ulepszonym wabikiem do zamaskowanej pułapki. Musi uruchomić mechanizm.");
                    return;
                }
                if(GuardPick==24){
                    static const TCHAR* LureNames[]={
                        TEXT("Uczta pod brzozą"),TEXT("Druga paszcza"),TEXT("Ciepły trop"),TEXT("Głód cierni"),
                        TEXT("Pusty koszyk"),TEXT("Zęby ze świerku"),TEXT("Za ostatnim stadem"),TEXT("Gorzkie pestki"),
                        TEXT("Fałszywy błysk"),TEXT("Wieczerza w popiele")};
                    static const TCHAR* LureStories[]={
                        TEXT("Pod brzozą leży obgryziona miska. Zostaw bestii ostatnią porcję z dala od okna dzieci."),
                        TEXT("Na mokradłach coś połyka żelazo. Pokaż mu drewniane zęby, a prawdziwe schowaj pod torfem."),
                        TEXT("Na śniegu urywa się trop drwala. Zwab jego prześladowcę, zanim zawieja zatrze ślady."),
                        TEXT("Ciernie drżą, choć wiatr ucichł. Wywab z nich to, co od trzech nocy szepcze imię zielarki."),
                        TEXT("Dziewczynka co wieczór zostawia na łące koszyk dla zmarłego ojca. Dziś sprawdź, kto go opróżnia."),
                        TEXT("Coś wynosi z knieji pogryzione sidła. Zostaw na widoku atrapę i czekaj przy grządkach."),
                        TEXT("Z ostatniego stada wróciły same dzwonki. Ściągnij łowcę na ukryte żelazo."),
                        TEXT("Nocą pestki stukają o drzwi lecznicy. Wywab głodnego gościa spod jabłoni."),
                        TEXT("W świetle iglic bestie dostrzegają metal. Niech wypatrzą fałszywy mechanizm."),
                        TEXT("Przy wypalonym stole co noc przybywa nakrycie. Zwab biesiadnika, zanim zajmie miejsce strażnika.")};
                    TitleM=FString::Printf(TEXT("Wabienie   /   %s   •   %s"),LureNames[K],*RegionName(K));
                    HintM=LureStories[K];
                    SupplyM=FString::Printf(TEXT("Przynęta %d/1   •   Atrapa %d/1   •   Szansa zwabienia %d%%"),Plot.Bait,Plot.Decoy,Plot.Attraction());
                    if(Plot.LureJob==1){
                        ChoiceM=TEXT("Bestia wpadła w zasadzkę. Podejdź do grządek na 3 m.");
                        ActionM=TEXT("Odbierz nagrodę");
                        if(Accept&&!NearBeds)MiraSay(TEXT("Podejdź do ogrodu."));
                        else if(Accept&&Plot.ClaimLure()){MiraReward(80+Rank*3,3,LureNames[K]);PickM=Rank;}
                    }else ChoiceM=Plot.LureJob?TEXT("Nagroda odebrana. Możesz dalej wabić bestie."):
                        TEXT("Zamaskuj pułapkę. Wykonaj przynętę lub atrapę. Nocą zwab bestię tak, aby uruchomiła ukryty mechanizm.");
                    return;
                }
                if(GuardPick==22||GuardPick==23){
                    const bool Dummy=GuardPick==23;
                    auto& IngredientStock=LocalGoods.stock[K][K%2];
                    auto& MaterialStock=Mira.Made[Dummy?3:5];
                    const int Tier=Plot.LureTier[int(Dummy)];
                    const bool Placed=Dummy?Plot.Decoy:Plot.Bait;
                    TitleM=FString::Printf(TEXT("%s   /   %s   •   %s   •   %d/3"),Dummy?TEXT("Atrapa"):TEXT("Przynęta"),Patterns[Plot.Pattern(int(Dummy))],*RegionName(K),Tier+1);
                    HintM=FString::Printf(TEXT("Pamięć stada %d/3   •   Sam wabik %d%%   •   Ustawiony zestaw %d%%"),
                        Plot.SeenLure[Plot.Pattern(int(Dummy))],Plot.Appeal(Dummy),Plot.Attraction());
                    if(J.Post.Active()){ChoiceM=TEXT("Zaczekaj na koniec napadu.");return;}
                    if(!Plot.HiddenTrap||Plot.Trap!=1||Plot.Ruined()){ChoiceM=TEXT("Przygotuj ogród, uzbrój i zamaskuj pułapkę.");return;}
                    if(Placed&&Tier==2){ChoiceM=TEXT("Wabik ustawiony. Osiągnięto poziom III. Sprawdź Podstęp.");return;}
                    SupplyM=FString::Printf(TEXT("%s %d/%d   •   %s %d/%d"),Dummy?TEXT("Belki"):TEXT("Susz owocowy"),MaterialStock,Placed?2+Tier:1,
                        *GoodsName(K,K%2),IngredientStock,Plot.RepairCost(K)+(Placed?Tier:0));
                    ChoiceM=Placed?TEXT("Ulepszenie zwiększa szansę o 10 punktów i obejmuje wszystkie przyszłe egzemplarze w tej osadzie."):
                        TEXT("Podejdź na 3 m. Po ustawieniu ponownie naciśnij V, aby ulepszyć wabik.");
                    ActionM=Placed?(Dummy?TEXT("Ulepsz atrapę"):TEXT("Ulepsz przynętę")):
                        Dummy?TEXT("Wykonaj i ustaw atrapę"):TEXT("Przygotuj i wyłóż przynętę");
                    if(Accept){
                        if(!NearBeds)MiraSay(TEXT("Podejdź do ogrodu."));
                        else if(Placed)MiraSay(Plot.RefineLure(Dummy,K,J.Post,MaterialStock,IngredientStock)?TEXT("Ulepszono wabik. Sprawdź Podstęp."):TEXT("Brak materiałów."));
                        else MiraSay(Plot.PrepareLure(Dummy,K,J.Post,MaterialStock,IngredientStock)?TEXT("Wabik gotowy. Sprawdź Wabienie."):TEXT("Brak materiałów."));
                    }
                    return;
                }
                if(GuardPick==21){
                    static const TCHAR* MaskNames[]={
                        TEXT("Biel bez śladu"),TEXT("Pod kożuchem torfu"),TEXT("Cisza pod szronem"),TEXT("Ciernie na oczach"),
                        TEXT("Wieniec dla żywych"),TEXT("Zapach żywicy"),TEXT("Trawa nad jamą"),TEXT("Opadłe jabłka"),
                        TEXT("Odłamek nieba"),TEXT("Popiół po naszych")};
                    static const TCHAR* MaskStories[]={
                        TEXT("Wczoraj bestia wygrzebała kolce i ułożyła je na progu zielarki. Zgub jej trop wśród brzóz."),
                        TEXT("W błocie widać łapy obchodzące sidła. Zakryj mechanizm, zanim stado dotrze do chat."),
                        TEXT("W mrozie metal lśni jak ząb. Ostatni wartownik zginął, gdy stado ominęło zasiek."),
                        TEXT("Bestie zostawiają wyrwane pułapki w cierniach. Następnej nie mogą zobaczyć."),
                        TEXT("Między makami leży wieniec z dziecięcych wstążek. Pod nim znaleziono pogięty drut."),
                        TEXT("Co noc coś rozkopuje igliwie i węszy przy grządkach. Ukryj ślad ludzkiej ręki."),
                        TEXT("W wysokiej trawie stado wydeptało łuk wokół ogrodu. Zaskocz je, zanim wróci."),
                        TEXT("Pod drzewem wiszą trzy puste obroże. Bestie z sadu znają już zapach żelaza."),
                        TEXT("Nocą skały zdradzają każdy błysk metalu. Przerwij polowanie na strażników."),
                        TEXT("Na popiele odcisnęły się łapy i ślad wleczonej pułapki. Ta noc musi skończyć się inaczej.")};
                    TitleM=FString::Printf(TEXT("Maskowanie   /   %s   •   %s"),MaskNames[K],*RegionName(K));
                    HintM=MaskStories[K];
                    auto& CoverGoods=LocalGoods.stock[K][K%2];
                    SupplyM=FString::Printf(TEXT("%s   •   Pamięć %d/3   •   Rozpoznanie %d%%   •   %s %d/%d"),
                        Devices[Plot.Kind],Plot.Familiar[Plot.Kind],Plot.Recognition(),*GoodsName(K,K%2),CoverGoods,Plot.RepairCost(K));
                    if(Plot.MaskJob==1){
                        ChoiceM=TEXT("Bestia wpadła w zamaskowaną pułapkę. Podejdź do grządek na 3 m.");
                        ActionM=TEXT("Odbierz nagrodę");
                        if(Accept&&!NearBeds)MiraSay(TEXT("Podejdź do ogrodu."));
                        else if(Accept&&Plot.ClaimMask()){MiraReward(75+Rank*3,3,MaskNames[K]);PickM=Rank;}
                        return;
                    }
                    if(Plot.HiddenTrap){ChoiceM=Plot.MaskJob?TEXT("Pułapka ukryta. Nagroda odebrana."):TEXT("Pułapka ukryta. Podczas napadu bestia musi ją uruchomić. Obroń ogród.");return;}
                    if(J.Post.Active()||Plot.Ruined()||Plot.Trap!=1){
                        ChoiceM=Plot.BrokenTrap?TEXT("Bestia zniszczyła pułapkę. Po walce napraw ją lub poczekaj na straż."):
                            TEXT("Po napadzie przygotuj ogród i uzbrój pułapkę.");return;
                    }
                    ChoiceM=Plot.MaskJob?TEXT("Nagroda odebrana. Możesz znów ukryć pułapkę."):
                        TEXT("Ukryj pułapkę przy grządkach. Złap w nią nocnego napastnika i wróć po nagrodę.");
                    ActionM=TEXT("Zamaskuj pułapkę");
                    if(Accept){
                        if(!NearBeds)MiraSay(TEXT("Podejdź do ogrodu na 3 m."));
                        else MiraSay(Plot.Conceal(K,J.Post,CoverGoods)?TEXT("Pułapka ukryta."):TEXT("Brak miejscowego surowca."));
                    }
                    return;
                }
                if(GuardPick==20){
                    static const TCHAR* TrapStories[]={
                        TEXT("Jad na białej korze"),TEXT("Błędne ogniki"),TEXT("Oddech spod lodu"),TEXT("Pętla cierni"),
                        TEXT("Noc żniwiarza"),TEXT("Żar pod korzeniami"),TEXT("Ślad na wietrze"),TEXT("Sad pod szubienicą"),
                        TEXT("Niebieski płomień"),TEXT("Ostatnia łapanka")};
                    static const TCHAR* Requests[]={
                        TEXT("Brzozy znaczą szlak do lazaretu. Zatrzymaj tropiciela, zanim sprowadzi resztę stada."),
                        TEXT("Topielcy niosą pochodnie pod wodą. Straż potrzebuje własnego światła i czegoś, co zatrzyma pogoń."),
                        TEXT("Śnieg paruje nad norą pod ogrodem. Zielarka słyszała dziś pisk młodych."),
                        TEXT("Z cierni wyciągnięto pusty płaszcz. Jego właściciel wciąż woła ze środka zarośli."),
                        TEXT("W makach błyszczy sierp. Zatrzymaj żniwiarza i rozświetl skraj pola."),
                        TEXT("Pod sosnami żarzą się ślepia. Przygotuj dwie pułapki na noc bez księżyca."),
                        TEXT("Trawy kładą się pod ciężarem niewidzialnego stada. Zostaw mu niespodziankę."),
                        TEXT("Na jabłoni huśta się pusty stryczek. Coś wielkiego zerwało się z niego o zmroku."),
                        TEXT("W szczelinach iglic płonie zimne światło. Stamtąd wyszły bestie bez skóry."),
                        TEXT("W popiele widać odciski dziecięcych dłoni. Każda ma siedem palców.")};
                    const int FirstKind=1+K%3,SecondKind=1+(K+1)%3;
                    TitleM=FString::Printf(TEXT("Produkcja   /   %s   •   %s"),TrapStories[K],*RegionName(K));
                    HintM=Requests[K];
                    SupplyM=FString::Printf(TEXT("%s %d/1   •   %s %d/1"),Devices[FirstKind],(Plot.Modules>>FirstKind)&1,
                        Devices[SecondKind],(Plot.Modules>>SecondKind)&1);
                    if(Plot.WorkshopPaid){ChoiceM=TEXT("Nagroda odebrana. Możesz dowolnie zmieniać wykonane moduły.");return;}
                    ChoiceM=TEXT("Wykonaj oba rodzaje przy ogrodzie. Wybierz je na liście powyżej. Wystarczy jeden zestaw bazowy.");
                    ActionM=TEXT("Odbierz nagrodę");
                    if(Accept&&!NearBeds)MiraSay(TEXT("Podejdź do ogrodu na 3 m."));
                    else if(Accept&&Plot.ClaimWorkshop(K)){MiraReward(70+Rank*3,3,TrapStories[K]);PickM=Rank;}
                    else if(Accept)MiraSay(TEXT("Wykonaj oba wymagane moduły."));
                    return;
                }
                if(GuardPick>=17){
                    const int Device=GuardPick-16;
                    const bool Owned=(Plot.Modules&(1<<Device))!=0;
                    auto& GoodsHere=LocalGoods.stock[K][K%2];
                    TitleM=FString::Printf(TEXT("%s   /   %s   •   Aktywne: %s"),Devices[Device],*RegionName(K),Devices[Plot.Kind]);
                    HintM=Device==1?TEXT("Połowa siły kolców i pięć dawek jadu co sekundę. Osłona grządek przez 6 sekund."):
                        Device==2?TEXT("Połowa siły kolców. Sidła zatrzymują bestię na 10 sekund."):
                        TEXT("Siła kolców zwiększona o 35 obrażeń. Ogień daje tylko 3 sekundy osłony.");
                    if(Plot.Trap!=1||Plot.Ruined()||J.Post.Active()){ChoiceM=TEXT("Po napadzie przygotuj ogród i uzbrój zwykłe pułapki.");return;}
                    SupplyM=Owned?TEXT("Moduł gotowy. Wymiana bez opłat."):FString::Printf(TEXT("Sztabki %d/%d   •   Drut %d/%d   •   %s %d/%d"),
                        Mira.Made[0],Device==3?2:1,Mira.Made[1],Device==2?2:1,*GoodsName(K,K%2),GoodsHere,Plot.RepairCost(K));
                    ChoiceM=TEXT("Podejdź do grządek na 3 m. Działa tylko jeden rodzaj pułapki naraz.");
                    ActionM=Plot.Kind==Device?TEXT("Wróć do zwykłych kolców"):Owned?TEXT("Zamontuj"):TEXT("Wykonaj i zamontuj");
                    if(Accept){
                        if(!NearBeds)MiraSay(TEXT("Podejdź do ogrodu."));
                        else MiraSay(Plot.Assemble(Plot.Kind==Device?0:Device,K,J.Post,Mira.Made[0],Mira.Made[1],GoodsHere)?
                            TEXT("Pułapka gotowa. Sprawdź Produkcję."):TEXT("Brak materiałów."));
                    }
                    return;
                }
                if(GuardPick==16){
                    static const TCHAR* ExpansionNames[]={
                        TEXT("Białe drzazgi"),TEXT("Płot dla utopców"),TEXT("Szczęki zimy"),TEXT("Cierniowa korona"),
                        TEXT("Kosy pod makiem"),TEXT("Ostatni słup"),TEXT("Ostrza pod ostnicą"),TEXT("Mur z pestek"),
                        TEXT("Dźwięk pękającej kości"),TEXT("Kamienie z krematorium")};
                    static const TCHAR* Orders[]={
                        TEXT("W białej korze tkwią złamane ostrza. Kowal chce dołożyć dwa rzędy kolców, zanim wróci stado."),
                        TEXT("Co noc woda podmywa słupy. Obłóż je kamieniem. Wczoraj nurt przyniósł czyjąś dłoń."),
                        TEXT("Mróz skleił szczęki sideł. Podwój ostrza, zanim śnieg znów zakryje ślady."),
                        TEXT("Ciernie rozsadzają drewno od środka. Osadź słupy w kamieniu i zamknij wyrwy."),
                        TEXT("W makach zostały tylko buty żniwiarza. Uzbrój skraj pola w dodatkowe ostrza."),
                        TEXT("Co świt znika jeden słup. Dziś znaleźliśmy go wbitego w dach lecznicy. Wzmocnij podstawy."),
                        TEXT("Przez ostnicę biegnie ścieżka z ludzkich zębów. Rozstaw na jej końcu ciężkie kolce."),
                        TEXT("Ziemia pod sadem jest pełna kości. Wzmocnij płot kamieniem, zanim grunt znów osiądzie."),
                        TEXT("Iglice powtarzają trzask łamanych kości. Niech następny dobiegnie z pułapki."),
                        TEXT("Po stosach zostały bloki kamienia. Osadź w nich słupy, zanim wiatr przyniesie żar.")};
                    TitleM=FString::Printf(TEXT("Umocnienia   /   %s   •   %s"),ExpansionNames[K],*RegionName(K));
                    HintM=Orders[K];
                    const int RailsGoal=2+K%2,SpikeGoal=3-K%2;
                    SupplyM=FString::Printf(TEXT("Poziom płotu %d/%d   •   Poziom pułapek %d/%d"),
                        Plot.Fence<0?0:1+Plot.Rails,RailsGoal,Plot.Trap<0?0:1+Plot.Spikes,SpikeGoal);
                    if(Plot.UpgradePaid){ChoiceM=TEXT("Nagroda odebrana.");return;}
                    if(1+Plot.Rails<RailsGoal||1+Plot.Spikes<SpikeGoal){
                        ChoiceM=TEXT("Przy ogrodzie wybierz Ogrodzenie lub Pułapki. Napraw zabezpieczenie, potem ulepsz je klawiszem V.");return;
                    }
                    ChoiceM=TEXT("Rozbudowa ukończona. Podejdź do ogrodu na 3 m.");
                    ActionM=TEXT("Odbierz nagrodę");
                    if(Accept&&!NearBeds)MiraSay(TEXT("Podejdź do ogrodu."));
                    else if(Accept&&Plot.ClaimUpgrade(K)){MiraReward(75+Rank*3,3,ExpansionNames[K]);PickM=Rank;}
                    return;
                }
                if(GuardPick==15){
                    static const TCHAR* SecurityNames[]={
                        TEXT("Zęby w białej korze"),TEXT("Ślady bez pięt"),TEXT("Mróz na zasuwie"),TEXT("Głodne pędy"),
                        TEXT("Kołysanka za płotem"),TEXT("Smolne kły"),TEXT("Trzeci cień"),TEXT("Cena czerwieni"),
                        TEXT("Echo pod ostrzem"),TEXT("Granica popiołu")};
                    static const TCHAR* Warnings[]={
                        TEXT("Na brzozach zostały ślady zębów na wysokości dziecięcych gardeł. Zabezpiecz drogę do lecznicy."),
                        TEXT("Z mokradeł prowadzą ślady samych palców. Wczoraj kończyły się pod oknem zielarki."),
                        TEXT("Ktoś od zewnątrz ogrzał oddechem zamarzniętą zasuwę. W śniegu nie ma śladów butów."),
                        TEXT("Na cierniach wiszą strzępy fartucha. Zielarz przysięga, że rozdarły go ludzkie dłonie."),
                        TEXT("Co noc ktoś nuci w makach. Dzieci wychodzą z łóżek i idą za głosem."),
                        TEXT("Na skraju knieji znaleziono pysk wilka zalepiony smołą. Coś nadal wyje za grządkami."),
                        TEXT("Dwaj wartownicy widzieli na trawie trzy cienie. Trzeci ruszył w stronę mlecznika."),
                        TEXT("W sadzie ktoś policzył rannych. Na każdym pniu widnieje inne imię."),
                        TEXT("Z iglic wraca echo kroków. Wczoraj urwało się tuż za plecami uzdrowiciela."),
                        TEXT("O świcie w popiele odcisnęły się żebra czegoś, co pełzło do szałwii.")};
                    TitleM=FString::Printf(TEXT("Zabezpieczenie   /   %s   •   %s"),SecurityNames[K],*RegionName(K));
                    HintM=Warnings[K];
                    SupplyM=FString::Printf(TEXT("Ogrodzenie %s   •   Pułapki %s   •   Praca straży %d/8 s"),
                        Plot.Fence>0?TEXT("stoi"):TEXT("brak"),Plot.Trap>0?TEXT("gotowe"):TEXT("brak"),Plot.WorkMs/1000);
                    if(Plot.Secured!=1){ChoiceM=Plot.Secured?TEXT("Nagroda odebrana."):TEXT("Postaw ogrodzenie i uzbrój pułapki przy ogrodzie. Wybierz dwie poprzednie pozycje.");return;}
                    ChoiceM=TEXT("Zlecenie wykonane. Podejdź do ogrodu na 3 m.");
                    ActionM=TEXT("Odbierz nagrodę");
                    if(Accept&&!NearBeds)MiraSay(TEXT("Podejdź do ogrodu."));
                    else if(Accept&&Plot.ClaimSecurity()){MiraReward(65+Rank*3,3,SecurityNames[K]);PickM=Rank;}
                    return;
                }
                if(GuardPick==13||GuardPick==14){
                    const bool Snare=GuardPick==14;
                    auto& StockHere=LocalGoods.stock[K][K%2];
                    const int Extra=Snare?Plot.Spikes:Plot.Rails;
                    const bool Built=(Snare?Plot.Trap:Plot.Fence)>=0;
                    const bool ReadyForUpgrade=Snare?Plot.Trap>0:Plot.Fence==Plot.FenceMax();
                    TitleM=FString::Printf(TEXT("%s   /   %s   •   %d/3"),Snare?TEXT("Pułapki"):TEXT("Ogrodzenie"),*RegionName(K),Built?Extra+1:0);
                    HintM=Snare?FString::Printf(TEXT("Aktywne: %s. Obrażenia początkowe %d. Straż uzbraja pułapki po walce."),Devices[Plot.Kind],Plot.Impact()):
                        FString::Printf(TEXT("Płot wytrzymuje %d sekund ataku. Stan %d%%. Po walce wolny włócznik może go naprawić."),Plot.FenceMax()/1000,100*FMath::Max(0,Plot.Fence)/Plot.FenceMax());
                    if(Plot.Ruined()||J.Post.Active()){ChoiceM=TEXT("Zakończ obronę i odbuduj zniszczony ogród.");return;}
                    if(ReadyForUpgrade){
                        if(Extra==2){ChoiceM=TEXT("Najwyższy poziom. Sprawdź zlecenie Umocnienia.");return;}
                        SupplyM=FString::Printf(TEXT("Belki %d/%d   •   Ciosy %d/%d   •   %s %d/%d"),Mira.Made[3],2+Extra,Mira.Made[7],1+Extra,*GoodsName(K,K%2),StockHere,Plot.UpgradeCost(K,Snare));
                        ChoiceM=Snare?TEXT("Ulepszenie zwiększa obrażenia i utrudnia obejście pułapki. Podejdź na 3 m."):TEXT("Wzmocnienie wydłuża ochronę o 6 sekund. Podejdź na 3 m.");
                        ActionM=Snare?TEXT("Ulepsz pułapki"):TEXT("Wzmocnij płot");
                        if(Accept){
                            if(!NearBeds)MiraSay(TEXT("Podejdź do ogrodu."));
                            else MiraSay(Plot.Upgrade(Snare,K,J.Post,Mira.Made[3],Mira.Made[7],StockHere)?TEXT("Ulepszono. Sprawdź Umocnienia."):TEXT("Brak materiałów."));
                        }
                        return;
                    }
                    SupplyM=Snare?FString::Printf(TEXT("Belki %d/1   •   Ciosy %d/1   •   %s %d/%d"),Mira.Made[3],Mira.Made[7],*GoodsName(K,K%2),StockHere,Plot.RepairCost(K)):
                        FString::Printf(TEXT("Belki %d/%d   •   Ciosy %d/%d"),Mira.Made[3],Plot.Fence<0?3:1,Mira.Made[7],Plot.Fence<0?1:0);
                    ChoiceM=TEXT("Podejdź do grządek na 3 m. Samodzielna naprawa zużywa materiały.");
                    ActionM=Snare?(Plot.BrokenTrap?TEXT("Odbuduj pułapki"):TEXT("Uzbrój pułapki")):Plot.Fence<0?TEXT("Postaw ogrodzenie"):TEXT("Napraw ogrodzenie");
                    if(Accept){
                        if(!NearBeds)MiraSay(TEXT("Podejdź do ogrodu."));
                        else MiraSay(Plot.Fortify(Snare,K,J.Post,Mira.Made[3],Mira.Made[7],StockHere)?TEXT("Gotowe. Sprawdź Zabezpieczenie."):TEXT("Brak materiałów."));
                    }
                    return;
                }
                if(GuardPick>=11){
                    const int Slot=GuardPick-11;
                    TitleM=FString::Printf(TEXT("Warta w ogrodzie   /   %s   •   %s"),Slot?TEXT("II"):TEXT("I"),*RegionName(K));
                    HintM=TEXT("Podczas ataku włócznik opuszcza eskortę i biegnie do grządek. Ratowanie rannych ma pierwszeństwo.");
                    SupplyM=J.Post.Ready(Slot)?TEXT("Włócznik gotowy"):TEXT("Brak zdrowego włócznika. Sprawdź Zaciąg i Ratunek.");
                    ChoiceM=TEXT("Straż przy grządkach zmniejsza szkody o połowę. Drugi włócznik pomaga w walce.");
                    ActionM=Plot.Assigned(Slot)?TEXT("Odwołaj z warty"):TEXT("Przydziel do ogrodu");
                    if(Accept)MiraSay(!Plot.Toggle(Slot,J.Post)?TEXT("Włócznik niedostępny."):Plot.Assigned(Slot)?TEXT("Warta przydzielona."):TEXT("Warta odwołana."));
                    return;
                }
                if(GuardPick==9){
                    TitleM=FString::Printf(TEXT("Obrona ogrodu   /   %s   •   %s"),DefenseNames[K],*RegionName(K));
                    HintM=Threats[K];
                    SupplyM=FString::Printf(TEXT("Warta I %s   •   II %s   •   Stan grządek %d%%"),Plot.Assigned(0)?TEXT("+"):TEXT("–"),
                        Plot.Assigned(1)?TEXT("+"):TEXT("–"),100-100*Plot.Damage/Plot.Durability());
                    if(Plot.Defense==1){
                        ChoiceM=TEXT("Grządki ocalały. Podejdź do ogrodu na 3 m.");
                        ActionM=TEXT("Odbierz nagrodę");
                        if(Accept&&!NearBeds)MiraSay(TEXT("Podejdź do ogrodu."));
                        else if(Accept&&Plot.ClaimDefense()){MiraReward(60+Rank*3,3,DefenseNames[K]);PickM=Rank;}
                    }else ChoiceM=Plot.Defense?TEXT("Nagroda odebrana. Kolejne napady nadal zagrażają grządkom."):
                        Plot.Ruined()?TEXT("Odbuduj ogród przed następną nocą."):!J.Inhabited()?TEXT("Najpierw zasiedl osadę."):
                        J.Post.Breach?TEXT("Napraw wyłom w zakładce Buduj."):TEXT("Nocą stań przy ogrodzie. Zabij napastnika, zanim stratuje grządki. Straż może cię wyręczyć.");
                    return;
                }
                TitleM=FString::Printf(TEXT("Odbudowa ogrodu   /   %s   •   %s"),RepairNames[K],*RegionName(K));
                HintM=TEXT("Pod połamanymi deskami ocalały sadzonki. Odtwórz grządki przy ogrodzie. Poziom ulepszeń zostanie zachowany.");
                auto& Local=LocalGoods.stock[K][K%2];
                SupplyM=FString::Printf(TEXT("Belki %d/%d   •   Ciosy %d/%d   •   %s %d/%d"),Mira.Made[3],Plot.Level+1,Mira.Made[7],Plot.Level,*GoodsName(K,K%2),Local,Plot.RepairCost(K));
                if(!Plot.Ruined()){ChoiceM=Plot.Rebuild?TEXT("Ogród odbudowany. Nagroda odebrana."):TEXT("Ogród stoi. Zlecenie dostępne po zniszczeniu.");return;}
                if(J.Post.Active()){ChoiceM=TEXT("Najpierw odeprzyj napad.");return;}
                ChoiceM=Plot.Rebuild?TEXT("Kolejna naprawa bez nagrody."):TEXT("Za pierwszą odbudowę otrzymasz nagrodę.");
                ActionM=TEXT("Odbuduj ogród");
                if(Accept){
                    if(!NearBeds)MiraSay(TEXT("Podejdź do ogrodu na 3 m."));
                    else if(!Plot.Repair(K,J.Post,Mira.Made[3],Mira.Made[7],Local))MiraSay(TEXT("Brak materiałów."));
                    else if(Plot.ClaimRepair()){MiraReward(55+Rank*3,3,RepairNames[K]);PickM=Rank;}
                    else MiraSay(TEXT("Ogród odbudowany."));
                }
                return;
            }
            if(GuardPick==29){
                static const TCHAR* HuntNames[]={
                    TEXT("Nóż pod korą"),TEXT("Dzwon w torfie"),TEXT("Ciepły ślad"),TEXT("Zęby w koronie"),
                    TEXT("Wianek dla grabarza"),TEXT("Siedem nacięć"),TEXT("Rdza na języku"),TEXT("Pestka pod powieką"),
                    TEXT("Odłamek ciszy"),TEXT("Sadza w płucach")};
                static const TCHAR* HuntClues[]={
                    TEXT("Zielarz wsunął nóż pod korę. W rękojeści tkwią dwa kły. Jeden jest jeszcze mokry."),
                    TEXT("W torfie leży dzwonek z torby zielarza. Drugi pobrzękuje nocą w pysku bestii."),
                    TEXT("Dwa tropy topią śnieg. Pierwszy biegnie do boru. Drugi każdej nocy wraca pod krzyż."),
                    TEXT("Z cierni wokół znaku zwisa pasek torby. Zostały na nim ślady dwóch różnych szczęk."),
                    TEXT("Grabarz przyniósł wianek z maków. Pod osłoną nocy coś zjada z niego po jednym kwiecie."),
                    TEXT("Sześć nacięć oznaczało bezpieczną drogę. Siódme kończy się głęboko w kości."),
                    TEXT("Pośród ostnicy leży miedziana łyżka zielarza. W kurzu obok widać ślady dwóch bestii."),
                    TEXT("Zielarz chował pestki w sakwie. Ktoś położył mu jedną na oku. Drugiej pilnuje nocny łowca."),
                    TEXT("W iglicach odbił się ostatni krzyk. Teraz odpowiadają mu dwa skowyty, jeden dopiero po zmroku."),
                    TEXT("Popiół zachował odcisk dłoni zielarza. Przecinają go łapy dwóch stworzeń.")};
                auto& T=Store.Trail;
                TitleM=FString::Printf(TEXT("Trop   /   %s   •   %s"),HuntNames[K],*RegionName(K));
                if(!T.Vengeance){HintM=TEXT("Zemsta staje się dostępna po śmierci zielarza w tym biomie.");return;}
                HintM=HuntClues[K];
                if(T.Vengeance==5){ChoiceM=TEXT("Zemsta dokonana. Znak zielarza pozostaje na miejscu.");return;}
                if(T.Vengeance==2||T.Vengeance==3){
                    TrackNode=-2;
                    SupplyM=FString::Printf(TEXT("Bestie %d/2   •   %s"),T.Vengeance-2,T.Vengeance==2?TEXT("Dowolna pora"):TEXT("Noc 19–6"));
                    ChoiceM=TEXT("Osobiście zabij bestię z miejscowego patrolu. Drugą upoluj nocą. Wróć do lecznicy po nagrodę.");
                    return;
                }
                const bool Start=T.Vengeance==1;
                TrackNode=Start?-10:-4;
                ChoiceM=Start?TEXT("Podejdź na 3 m do krzyża z mosiężną tabliczką w miejscu śmierci zielarza."):
                    TEXT("Obie bestie pokonane. Wróć na 3 m do lecznicy.");
                ActionM=Start?TEXT("Przysięgnij zemstę"):TEXT("Odbierz nagrodę");
                if(Accept){
                    if(FVector::Dist2D(GetActorLocation(),MiraDestination())>300.)MiraSay(Start?TEXT("Podejdź do znaku zielarza."):TEXT("Podejdź do lecznicy."));
                    else if(T.Swear())MiraSay(TEXT("Przysięga złożona. Odszukaj miejscowe bestie."));
                    else if(T.PayVengeance()){MiraReward(60+Rank*3,3,HuntNames[K]);PickM=Rank;}
                }
                return;
            }
            if(GuardPick==30){
                static const TCHAR* AidNames[]={
                    TEXT("Podcięte korzenie"),TEXT("Ostatni pęcherzyk"),TEXT("Śnieg nad tętnicą"),TEXT("Żywa przynęta"),
                    TEXT("Cisza w makach"),TEXT("Ślad na żywicy"),TEXT("Tam, gdzie milknie trawa"),TEXT("Kołyska z gałęzi"),
                    TEXT("Czerwień pod szkłem"),TEXT("Ktoś jeszcze kaszle")};
                static const TCHAR* AidTales[]={
                    TEXT("W brzozowej korze tkwi zakrwawiony nóż zielarza. Nie daj bestiom wrócić po właściciela."),
                    TEXT("Zielarz zdołał przywiązać do pasa wiązkę trzcin. Wystaje z niej dłoń. Palce wciąż się poruszają."),
                    TEXT("Zielarz uciska ranę śniegiem. Biała zaspa czerwienieje szybciej, niż nadchodzi pomoc."),
                    TEXT("Ciernie trzymają rękaw zielarza. Z krzaków dobiega mlaskanie. Coś czeka na ratowników."),
                    TEXT("Zielarz nie odpowiada. Tylko maki przy jego ustach kołyszą się, choć wiatr ustał."),
                    TEXT("Na pniu zostały smugi po pięciu palcach. Zielarz próbował wspiąć się na drzewo, nim dopadła go sfora."),
                    TEXT("Na stepie krążą sępy. Pod nimi zielarz ostatkiem sił odgania ptaki pustą torbą."),
                    TEXT("Zielarz złapał się gałęzi, by nie wpaść do dołu. Na dnie widać torbę jego poprzednika."),
                    TEXT("Lód pod zielarzem pęka. W szczelinach zamiast wody zbiera się krew."),
                    TEXT("Popiół zasłonił ślady. Prowadź ratowników za urywanym kaszlem zielarza.")};
                auto& Trip=Store.Trail;
                TitleM=FString::Printf(TEXT("Na ratunek   /   %s   •   %s"),AidNames[K],*RegionName(K));
                HintM=AidTales[K];
                if(Trip.Body.Bleed){
                    TrackNode=-9;
                    const auto Point=MiraDestination();
                    const double Gap=FVector::Dist2D(GetActorLocation(),Point);
                    const bool Loaded=J.Medic.Load==6;
                    const TCHAR* State=Trip.Hero?TEXT("Twoje nosze"):Loaded?TEXT("Niesie medyk"):Trip.Carrier>=0?TEXT("Niesie włócznik"):TEXT("Czeka na pomoc");
                    SupplyM=FString::Printf(TEXT("%s   •   %d s   •   %.1f m   •   Bandaże %d   •   Porcje %d"),State,Trip.Seconds(Loaded),Gap/100.,Mira.Bandages,Store.Available());
                    ChoiceM=!Store.Available()?TEXT("Brak leków! Uzupełnij Magazyn przy lecznicy. Bandaż na miejscu spowolni krwawienie."):
                        !Trip.Hero&&!J.Medic.Active()&&!J.Post.Ready(0)&&!J.Post.Ready(1)?TEXT("Brak ratownika. Wybierz Noś i zabierz zielarza na własnych noszach."):
                        Trip.Dressed?TEXT("Opatrunek założony. Osłaniaj nosze do czasu leczenia."):TEXT("Podejdź na 3 m. Bandaż dwukrotnie spowolni krwawienie. Osłaniaj ratowników.");
                    if(Trip.Dressed)return;
                    ActionM=TEXT("Opatrz zielarza");
                    if(Accept){
                        if(Gap>300.||FMath::Abs(GetActorLocation().Z-Point.Z)>200.||
                           GetWorld()->LineTraceTestByObjectType(GetActorLocation(),Point+FVector(0,0,85),FCollisionObjectQueryParams(ECC_WorldStatic)))
                            MiraSay(TEXT("Podejdź bliżej zielarza."));
                        else MiraSay(Trip.Dress(Mira.Bandages)?TEXT("Krwawienie spowolnione."):TEXT("Brak bandaża."));
                    }
                    return;
                }
                if(Trip.Rescue==1){
                    ChoiceM=TEXT("Zielarz dotarł do lecznicy i przeżył zabieg. Podejdź do lecznicy na 3 m.");
                    ActionM=TEXT("Odbierz nagrodę");
                    if(Accept&&!Here)MiraSay(TEXT("Podejdź do lecznicy."));
                    else if(Accept&&Trip.ClaimRescue()){MiraReward(60+Rank*3,3,AidNames[K]);PickM=Rank;}
                    return;
                }
                if(!Store.Hired){ChoiceM=Trip.Body.Dead()?TEXT("Zielarz zmarł. Zatrudnij następcę w zakładce Zielarz."):TEXT("Najpierw zatrudnij zielarza.");return;}
                SupplyM=FString::Printf(TEXT("Zdrowie %d/100   •   Porcje w lecznicy %d"),Trip.Body.Health,Store.Available());
                ChoiceM=Trip.Rescue==2?TEXT("Nagroda odebrana. Ratownicy nadal będą pomagać zielarzowi."):
                    TEXT("Gdy zielarz padnie podczas wyprawy, osłoń ewakuację. Do zaliczenia potrzebny jest zabieg w lecznicy.");
                return;
            }
            if(GuardPick>=4){
                static const TCHAR* Journeys[]={
                    TEXT("Korzeń wisielca"),TEXT("Świece topielców"),TEXT("Oddech pod zaspą"),TEXT("Cierń spod szubienicy"),
                    TEXT("Kwiaty na pustych kołyskach"),TEXT("Zielona rana"),TEXT("Rdzawe mleko"),TEXT("Głodne jabłonie"),
                    TEXT("Lód w żyłach"),TEXT("Co zostało po stosie")};
                static const TCHAR* Plants[]={
                    TEXT("U stóp brzozy skazańców wyrósł blady korzeń. Zielarz chce go wykopać, zanim znów zacisną się pętle."),
                    TEXT("Bagienne świece kwitną w śladach topielców. Gdy zgasną, do lecznicy trafią następni."),
                    TEXT("Szronowy dzwonek rośnie nad płytkim grobem. Ktoś od spodu strząsa z niego śnieg."),
                    TEXT("Zerwijcie krwawy cierń. Na jego kolcach wciąż wiszą skrawki koszul zaginionej rodziny."),
                    TEXT("W wiosce nie słychać dzieci. Poza osadą zakwitł senny mak, a między łodygami ktoś nuci kołysankę."),
                    TEXT("Z pni sączy się czarny sok. Tylko wilcza paproć zachowała zieleń. Zielarz potrzebuje jej zarodników."),
                    TEXT("Po przejściu stada step zardzewiał. Odszukajcie mlecznik, zanim całe pastwisko sczernieje."),
                    TEXT("Korzenie sadu obrosły kości grabarza. Między żebrami kwitnie ostatnia dzika ruta."),
                    TEXT("Na lodowych ścianach rośnie srebrnica. Jej liście drżą w rytm słabnącego pulsu rannych."),
                    TEXT("Czarna szałwia przebiła popiół stosu. Bestie wracają tam nocą po niedopalone kości.")};
                auto& Trip=Store.Trail;
                TitleM=FString::Printf(TEXT("Wyprawa   /   %s   •   %s"),Journeys[K],*RegionName(K));
                HintM=Plants[K];
                if(!Store.Hired){ChoiceM=TEXT("Najpierw zatrudnij zielarza w tej lecznicy.");return;}
                SupplyM=FString::Printf(TEXT("Ochrona I %s   II %s   •   Porcje %d"),Trip.Assigned(0)?TEXT("tak"):TEXT("nie"),Trip.Assigned(1)?TEXT("tak"):TEXT("nie"),Store.Available());
                if(GuardPick>=5){
                    const int Slot=GuardPick-5;
                    TitleM=FString::Printf(TEXT("Ochrona zielarza   /   Włócznik %s   •   %s"),Slot?TEXT("II"):TEXT("I"),*RegionName(K));
                    ChoiceM=TEXT("Włócznik ruszy z zielarzem. Ratowanie medyka i przydzielona ochrona noszy mają pierwszeństwo.");
                    if(!J.Post.Ready(Slot)&&!Trip.Assigned(Slot)){ChoiceM=TEXT("Potrzebujesz zdrowego włócznika. Sprawdź Zaciąg lub Ratunek.");return;}
                    ActionM=Trip.Assigned(Slot)?TEXT("Odwołaj ochronę"):TEXT("Przydziel włócznika");
                    if(Accept&&Trip.Toggle(Slot,J.Post))MiraSay(Trip.Assigned(Slot)?TEXT("Włócznik przydzielony."):TEXT("Włócznik zwolniony z ochrony."));
                    return;
                }
                if(Trip.Body.Bleed){
                    TrackNode=-9;ChoiceM=TEXT("Zielarz krwawi. Wybierz Na ratunek, żeby go opatrzyć i sprawdzić transport.");return;
                }
                if(Trip.Phase){
                    TrackNode=-9;
                    SupplyM=FString::Printf(TEXT("Zielarz %.1f m   •   Zbiór %.1f/%d s   •   Straż %d/2"),FVector::Dist2D(GetActorLocation(),MiraDestination())/100.,Trip.Harvest/1000.,3+K%4,int(Trip.Assigned(0))+int(Trip.Assigned(1)));
                    ChoiceM=Trip.Phase==4?TEXT("Zielarz wraca bez zbioru. Spróbuj ponownie po powrocie."):
                        Trip.Halt==1?TEXT("Odpędź bestie na co najmniej 6 m. Zagrożenie przerywa zbiór."):
                        Trip.Phase==3?TEXT("Odprowadź zielarza do lecznicy. Trzymaj się w odległości 9 m."):
                        TEXT("Trzymaj się do 9 m od zielarza. Oczyść drogę i osłaniaj zbiór. V odwołuje wyprawę.");
                    if(Trip.Phase<=2){
                        ActionM=TEXT("Odwołaj wyprawę");
                        if(Accept&&Trip.Recall())MiraSay(TEXT("Zielarz zawraca."));
                    }
                    return;
                }
                if(Trip.Task==2){ChoiceM=TEXT("Nagroda odebrana. Przydziel straż. Kolejna wyprawa po 90 s, gdy zapas spadnie do 10 porcji lub mniej.");return;}
                ChoiceM=Trip.Task?TEXT("Zioła wystarczyły na trzy porcje. Wróć do lecznicy po nagrodę."):
                    TEXT("Podejdź do lecznicy na 3 m. Eskortuj zielarza w obie strony. ↑ ↓ wybiera straż do pomocy.");
                ActionM=Trip.Task?TEXT("Odbierz nagrodę"):TEXT("Wyrusz z zielarzem");
                if(Accept){
                    if(!Here)MiraSay(TEXT("Podejdź do lecznicy."));
                    else if(Trip.Claim()){MiraReward(60+Rank*3,3,Journeys[K]);PickM=Rank;}
                    else if(Trip.Start(Store.Position(),false,Store.Doses))MiraSay(TEXT("Zielarz ruszył po zioła."));
                }
                return;
            }
            if(GuardPick==3){
                TitleM=FString::Printf(TEXT("Magazyn lecznicy   /   %s"),*RegionName(K));
                HintM=TEXT("Każdy zabieg zużywa jedną porcję. Gdy zabraknie zapasów, uzdrowiciel czeka. Nadal możesz opatrywać rannych ręcznie.");
                SupplyM=FString::Printf(TEXT("Zwykłe %d   •   Mocne %d   •   Bandaże %d   •   Mikstury %d"),Store.Doses,Store.Plot.Strong,Mira.Bandages,Mira.Potions);
                if(Store.Doses>=8){ChoiceM=TEXT("Zwykły zapas wystarczy na co najmniej 8 zabiegów. Reszta miejsca jest dla zielarza i dostaw.");return;}
                ChoiceM=TEXT("Podejdź na 3 m. V przekazuje jeden bandaż, a gdy ich zabraknie, jedną miksturę.");
                ActionM=TEXT("Dodaj porcję");
                if(Accept){
                    if(!Here)MiraSay(TEXT("Podejdź do lecznicy na 3 m."));
                    else MiraSay(Store.Deposit(Mira.Bandages,Mira.Potions)?TEXT("Zapasy uzupełnione."):TEXT("Brak bandaży i mikstur."));
                }
                return;
            }
            if(GuardPick==2){
                static const TCHAR* HerbNames[]={
                    TEXT("Sok spod szubienicy"),TEXT("Korzeń topielca"),TEXT("Mech na sine usta"),TEXT("Oset z mogiły"),
                    TEXT("Kaszel żniwiarzy"),TEXT("Dym bez ognia"),TEXT("Szelest pod skórą"),TEXT("Ostatnia jabłoń"),
                    TEXT("Światło pod lodem"),TEXT("Ogród pogorzelców")};
                static const TCHAR* Requests[]={
                    TEXT("Na brzozie wisi pusta pętla. Zielarz chce sprawdzić, czemu jej cień pada na każdą misę ze złotym sokiem."),
                    TEXT("Po powodzi tatarak wypuścił korzenie w ustach zmarłych. Przynieś próbkę z brzegu."),
                    TEXT("W śnieżnym mchu zamarzł cudzy szept. Zielarz rozpoznał w nim głos swojej córki."),
                    TEXT("Na każdym grobie wyrósł fioletowy oset. Tylko pod jednym kopcem wciąż coś się rusza."),
                    TEXT("Żniwiarze kaszlą płatkami kwiatów. Zielarz potrzebuje miodunki, zanim zakwitnie cała izba."),
                    TEXT("Smolne szyszki pachną spalenizną od nocy, kiedy zniknęli węglarze. Zbierz je do badań."),
                    TEXT("Pod skórą rannych szeleści sucha trawa. Przynieś ostnicę z miejsca, gdzie padł pierwszy jeździec."),
                    TEXT("Z ostatniej jabłoni złuszcza się karminowa kora. Pod nią widać ślady ludzkich paznokci."),
                    TEXT("Lazurowy porost świeci przy łóżkach tych, którzy nie dożyją świtu. Zielarz prosi o próbkę."),
                    TEXT("Na popiele po spalonym domu wyrósł wrzos. Zielarz znalazł między łodygami dziecięcy grzebień.")};
                static constexpr int SampleId[]={1,0,1,1,1,1,0,1,1,0};
                const int Sample=SampleId[K];
                int& Local=LocalGoods.stock[K][Sample];
                TitleM=FString::Printf(TEXT("Zielarz   /   %s   •   %s"),HerbNames[K],*RegionName(K));
                HintM=Requests[K];
                if(!Store.Hired){
                    SupplyM=FString::Printf(TEXT("Złoto %d/20   •   Susz %d/1   •   Porcje %d"),Mira.Gold,Mira.Made[5],Store.Available());
                    ChoiceM=TEXT("Przy lecznicy zatrudnij zielarza. Sam zbierze zioła z dwóch grządek i uwarzy mikstury do magazynu.");
                    ActionM=Store.Trail.Body.Dead()?TEXT("Zatrudnij następcę"):TEXT("Zatrudnij zielarza");
                    if(Accept){
                        if(!Here)MiraSay(TEXT("Podejdź do lecznicy na 3 m."));
                        else MiraSay(Store.Hire(Mira.Gold,Mira.Made[5])?TEXT("Zielarz objął grządki przy lecznicy."):TEXT("Brakuje złota lub suszu."));
                    }
                    return;
                }
                const TCHAR* Activity=Store.Trail.Body.Bleed?TEXT("Krwawienie"):Store.Trail.Phase?TEXT("Wyprawa"):Store.Plot.Working()?TEXT("Rzadkie zioła"):Store.Doses>=16?TEXT("Magazyn pełny"):Store.Herbs==2?TEXT("Warzenie"):TEXT("Zbiór ziół");
                SupplyM=FString::Printf(TEXT("%s   •   Zioła %d/2   •   Porcje %d   •   Uwarzone %d/%d"),Activity,Store.Herbs,Store.Available(),FMath::Min(Store.Brewed,Store.Goal(K)),Store.Goal(K));
                if(Store.Paid){ChoiceM=TEXT("Próbki zbadane. Zielarz wznawia pracę, gdy zapas spadnie poniżej 16 porcji.");return;}
                ChoiceM=FString::Printf(TEXT("Przynieś próbki do lecznicy po uwarzeniu wymaganych mikstur. %s %d/%d"),*GoodsName(K,Sample),Local,Store.Samples(K));
                ActionM=TEXT("Oddaj próbki");
                if(Accept){
                    if(!Here)MiraSay(TEXT("Podejdź do lecznicy na 3 m."));
                    else if(Store.Complete(K,Local)){MiraReward(55+Rank*3,3,HerbNames[K]);PickM=Rank;}
                    else MiraSay(TEXT("Sprawdź liczbę próbek i uwarzonych mikstur."));
                }
                return;
            }
            if(GuardPick==1){
                static const TCHAR* Orders[]={
                    TEXT("Kora na szyny"),TEXT("Ogień dla topielców"),TEXT("Mech spod szronu"),TEXT("Oset dla milczących"),
                    TEXT("Len na ostatnią noc"),TEXT("Smolne światło"),TEXT("Słoma pod rannymi"),TEXT("Kora bez imienia"),
                    TEXT("Porost z rozpadliny"),TEXT("Wrzos po pożarze")};
                static const TCHAR* Needs[]={
                    TEXT("Bestia połamała nogi obu drwalom. Uzdrowicielowi została jedna szyna. Przynieś korę złotobrzozy."),
                    TEXT("Woda zabrała drewno. Przemoczeni ranni przestają drżeć. Potrzeba torfu do pieca."),
                    TEXT("Opatrunki przymarzły do ran. Zbierz śnieżny mech, zanim trzeba będzie je odrywać."),
                    TEXT("Ci, którzy przeżyli ukąszenie, przestali mówić. Zielarka prosi o fioletowy oset."),
                    TEXT("Ostatnie płótno pocięto na całuny. Przynieś len, zanim przywiozą żywych."),
                    TEXT("W ciemności ktoś pomylił fiolki. Zbierz smolne szyszki do lamp przy łóżkach."),
                    TEXT("Z sienników wysypał się czarny pył. Zbierz ostnicę. Ranni śpią na gołych deskach."),
                    TEXT("Na karminowej korze uzdrowiciel zapisuje imiona nieprzytomnych. Zabrakło miejsca."),
                    TEXT("W szczelinie pod iglicami rośnie lazurowy porost. Ostatni zbieracz wrócił na noszach."),
                    TEXT("Wiatr naniósł popiołu do każdej misy. Przynieś wrzos na nowe miotełki do izby.")};
                static constexpr int Material[]={0,1,1,1,0,1,0,1,1,0};
                const int Index=Material[K];
                int& Stock=LocalGoods.stock[K][Index];
                TitleM=FString::Printf(TEXT("Zaopatrzenie   /   %s   •   %s"),Orders[K],*RegionName(K));
                HintM=Needs[K];
                if(J.Delivery==2){
                    ChoiceM=TEXT("Obie dostawy dotarły. Lecznica na stałe skraca przerwę między zabiegami o pół sekundy.");return;
                }
                SupplyM=J.Delivery==0?FString::Printf(TEXT("Dostawa 1/2   •   %s %d/%d"),*GoodsName(K,Index),Stock,J.LocalCost(K)):
                    FString::Printf(TEXT("Dostawa 2/2   •   Bandaże %d/%d   •   Mikstury %d/%d"),Mira.Bandages,J.Dressings(K),Mira.Potions,J.Remedies(K));
                ChoiceM=J.Delivery?TEXT("Przygotuj bandaże i mikstury na stronie 27. Dostarcz je do lecznicy po nagrodę."):
                    TEXT("Zbierz miejscowy surowiec i przynieś go do lecznicy na 3 m.");
                ActionM=TEXT("Przekaż zapasy");
                if(Accept){
                    if(!Here)MiraSay(TEXT("Podejdź do lecznicy na 3 m."));
                    else if(!J.Deliver(K,Stock,Mira.Bandages,Mira.Potions))MiraSay(TEXT("Brakuje zapasów do tej dostawy."));
                    else if(J.Delivery==2){MiraReward(55+Rank*3,3,Orders[K]);PickM=Rank;}
                    else MiraSay(TEXT("Pierwsza dostawa przyjęta. Przygotuj leki."));
                }
                return;
            }
            HintM=TEXT("Uzdrowiciel leczy w promieniu 3,65 m. Każda rozbudowa skraca przerwę o sekundę. ↑ ↓ zmienia zakładkę.");
            SupplyM=FString::Printf(TEXT("Poziom %d/3   •   Zabieg co %.2f s   •   Gotowość za %.1f s   •   Porcje %d"),1+J.Expansion,J.TreatmentMs()/(Store.Plot.Strong?2000.:1000.),J.RestMs/1000.,Store.Available());
            if(J.Expansion==2){ChoiceM=TEXT("Drugie łóżko i zadaszenie gotowe. Straż samodzielnie przynosi rannych medyków.");return;}
            ChoiceM=FString::Printf(TEXT("Belki %d/%d   •   Ciosy kamienne %d/%d   •   Podejdź do lecznicy na 3 m."),Mira.Made[3],3+J.Expansion,Mira.Made[7],2+J.Expansion);
            ActionM=J.Expansion?TEXT("Zbuduj zadaszenie"):TEXT("Dostaw łóżko");
            if(Accept){
                if(!Here)MiraSay(TEXT("Podejdź do lecznicy na 3 m."));
                else MiraSay(J.Expand(Mira.Made[3],Mira.Made[7])?TEXT("Lecznica rozbudowana."):TEXT("Brak materiałów."));
            }
            return;
        }
        SupplyM=FString::Printf(TEXT("Belki %d/3   •   Ciosy kamienne %d/2   •   Bandaże %d/2"),Mira.Made[3],Mira.Made[7],Mira.Bandages);
        ChoiceM=TEXT("Podejdź do placu budowy na 3 m. Po otwarciu uzdrowiciel zamieszka w osadzie.");
        ActionM=TEXT("Postaw lecznicę");
        if(Accept){
            if(FVector::Dist2D(GetActorLocation(),MiraDestination())>300.)MiraSay(TEXT("Podejdź do placu budowy."));
            else MiraSay(Mira.BuildClinic(K)?TEXT("Uzdrowiciel otworzył lecznicę."):TEXT("Brakuje materiałów na lecznicę."));
        }
        return;
    }
    if(GuardTab==8){
        static const TCHAR* RebuildNames[]={
            TEXT("Kołyski z białej kory"),TEXT("Przystań bez przewoźnika"),TEXT("Ciepło po zmarłych"),TEXT("Dom bez krat"),
            TEXT("Ule pod całunem"),TEXT("Dach dla zbłąkanych"),TEXT("Wiatr w pustych łóżkach"),TEXT("Sad pod nowym imieniem"),
            TEXT("Światło pod lodem"),TEXT("Barak ostatniej zmiany")};
        static const TCHAR* Memories[]={
            TEXT("Wdowa prosi, by z desek po trumnach zrobić łóżka dla przybyszów."),
            TEXT("Na przystani nocują bezdomni. Puste izby za rzeką nadal pachną torfem."),
            TEXT("W kominie zamarzł popiół. Zanim wróci mróz, przygotuj dom dla rozbitków."),
            TEXT("Ocaleni śpią pod murem. Boją się, że za drzwiami znów usłyszą szczęk klucza."),
            TEXT("Ktoś zaszył w siennikach imiona zmarłych. Zostaw je tam, gdy wrócą pszczelarze."),
            TEXT("Z lasu wyszli ludzie bez cieni. Proszą o dach na jedną noc."),
            TEXT("Przez wybite okna słychać płacz. Na stepie czeka rodzina bez dachu."),
            TEXT("Na framudze wyryto wzrost dzieci. Nowi sadownicy proszą, żeby nie ścinać tych kresek."),
            TEXT("W szybach widać dawnych lokatorów. Ktoś musi pierwszy zapalić lampę."),
            TEXT("Ci, którzy wyszli z szybu, śpią na hałdzie. W baraku wciąż stoją puste buty.")};
        TitleM=FString::Printf(TEXT("%s   /   %s"),RebuildNames[K],*RegionName(K));
        if(!J.Lost()||J.Moving()){HintM=TEXT("Odbudowa jest dostępna po zakończeniu wyprawy, jeśli ktoś zginął.");return;}
        HintM=Memories[K];
        TrackBiome=K;TrackNode=!J.Repair?-3:J.Repair==1?-4:-5;
        if(J.Repair==3){ChoiceM=TEXT("Nowi mieszkańcy zajęli wolne łóżka. Na krzyżach pozostały dawne imiona.");return;}
        auto& Row=LocalGoods.stock[K];
        if(!J.Repair){
            ChoiceM=TEXT("Podejdź do krzyża przy starym domu na 3 m.");
            ActionM=TEXT("Przyjmij odbudowę");
        }else if(J.Repair==1){
            SupplyM=FString::Printf(TEXT("Lecznica %d/1   •   %s %d/2"),J.Clinic,*GoodsName(K,K%2),Row[K%2]);
            ChoiceM=TEXT("Postaw lecznicę lub skorzystaj z istniejącej. Dostarcz do niej miejscowe zapasy.");
            ActionM=TEXT("Przekaż zapasy");
        }else{
            SupplyM=FString::Printf(TEXT("Belki %d/%d   •   Cios kamienny %d/1"),Mira.Made[3],J.Lost(),Mira.Made[7]);
            ChoiceM=TEXT("Wróć do miejsca przesiedlenia i przygotuj posłania dla nowych mieszkańców.");
            ActionM=TEXT("Odbuduj dom");
        }
        if(Accept){
            if(FVector::Dist2D(GetActorLocation(),MiraDestination())>300.)MiraSay(TEXT("Podejdź na 3 m do zaznaczonego miejsca."));
            else if(!Mira.Rebuild(K,Row))MiraSay(TEXT("Sprawdź wymagane materiały i stan lecznicy."));
            else if(J.Repair==3){MiraReward(40+Rank*3,3,RebuildNames[K]);PickM=Rank;}
        }
        return;
    }
    if(GuardTab==2||GuardTab==3){
        const bool Potion=GuardTab==3;
        auto& Row=LocalGoods.stock[K];
        TitleM=FString::Printf(TEXT("%s   /   %s"),Potion?TEXT("Mikstura lecznicza"):TEXT("Bandaż"),*RegionName(K));
        HintM=Potion?TEXT("Utrzyj składniki w manierce. Mikstura leczy jedną osobę, pozostałym rannym przywraca 45 sekund na ratunek."):
            TEXT("Rozetrzyj surowiec i nasącz płótno. Po zużyciu rodzinnego opatrunku najpierw użyjesz własnych bandaży.");
        SupplyM=FString::Printf(TEXT("%s %d/%d   •   %s %d/%d   •   Bandaże %d   •   Mikstury %d"),*GoodsName(K,0),Row[0],Potion?1:2,*GoodsName(K,1),Row[1],Potion?2:0,Mira.Bandages,Mira.Potions);
        ChoiceM=TEXT("U zbiera surowce. T zmienia biom składników. Gotowe zapasy zabierasz do każdej osady.");
        TrackBiome=K;
        TrackNode=Row[0]<(Potion?1:2)?0:1;
        for(int N=TrackNode;N<8;N+=2)if(LocalGoods.wait[K][N]<LocalGoods.wait[K][TrackNode])TrackNode=N;
        ActionM=Potion?TEXT("Uwarz miksturę"):TEXT("Zrób bandaż");
        if(Accept)MiraSay(Mira.Produce(Row,Potion)?TEXT("Dodano do torby medyka."):TEXT("Brak składników lub masz już 99 sztuk."));
        return;
    }
    if(GuardTab==5){
        static const TCHAR* Names[]={
            TEXT("Krew na białej korze"),TEXT("Myto za martwych"),TEXT("Ostatni dzwonek sań"),TEXT("Wyrok na straż"),
            TEXT("Czarny miód"),TEXT("Gwizd po pogrzebie"),TEXT("Drut żałobny"),TEXT("Owoc szubienicy"),
            TEXT("Twarz pod lodem"),TEXT("Ostatnia szychta")};
        static const TCHAR* Omen[]={
            TEXT("Złotorożce ostrzą poroża o krzyże. Na korze zostały strzępy całunu."),
            TEXT("Przewoźnik żąda krwi za każdy pusty fotel w łodzi."),
            TEXT("Dzwonek z sań dzwoni w brzuchu jednej z bestii. Ucisz sforę."),
            TEXT("Strażnik wpuścił stado na trakt. Teraz karmi je rzeczami zabitych."),
            TEXT("Pszczoły wracają z krwią zamiast pyłku. Oczyść drogę do uli."),
            TEXT("Ktoś zagwizdał spod ziemi. Ogary zbiegają się pod krzyżem."),
            TEXT("Stado ciągnie za sobą drut z obrączkami poległych. Przerwij pochód."),
            TEXT("Pod jabłonią zostały kopyta odciśnięte na wieku trumny."),
            TEXT("Bestie wygryzły w lodzie twarze zabitych. Nie pozwól im dokończyć."),
            TEXT("Psy wynoszą z szybu buty zmarłych. Na podeszwach wciąż tli się popiół.")};
        TitleM=FString::Printf(TEXT("Zemsta   /   %s   •   %s"),Names[K],*RegionName(K));
        if(!J.Lost()){HintM=TEXT("Nie ma tu grobów przesiedleńców.");ChoiceM=TEXT("Przysięgę można złożyć tylko po stracie mieszkańca.");return;}
        HintM=Omen[K];
        TrackBiome=K;TrackNode=J.Vow==1?-2:-3;
        SupplyM=FString::Printf(TEXT("Poległo %d   •   Miejscowe bestie %d/%d"),J.Lost(),J.Slain,J.Vow?J.Quota:J.Lost());
        if(J.Vow==3){ChoiceM=TEXT("Dług spłacony. Na krzyżu pozostał ślad twojej dłoni.");return;}
        if(J.Vow==1){ChoiceM=TEXT("Pokonaj bestie z miejscowych patroli w obrębie biomu. Potem wróć do grobu.");return;}
        ChoiceM=J.Vow?TEXT("Wróć do krzyża przy starej chacie."):TEXT("Podejdź do krzyża na 3 m. Za każdego z poległych przysięgnij zabić jedną bestię.");
        ActionM=J.Vow?TEXT("Zamknij przysięgę"):TEXT("Przysięgnij zemstę");
        if(Accept){
            if(FVector::Dist2D(GetActorLocation(),MiraDestination())>300.)MiraSay(TEXT("Podejdź do krzyża."));
            else if(J.FinishVow()){MiraReward(35+Rank*3,3,Names[K]);PickM=Rank;}
            else if(J.Swear())MiraSay(TEXT("Krzyż przyjął przysięgę."));
        }
        return;
    }
    if(Step<5){ChoiceM=TEXT("Zakończ Cenę wyroku w tym biomie na str. 25. T zmienia biom.");return;}
    if(J.Lost()==3&&J.Repair==3){HintM=TEXT("Dom znów jest zamieszkany.");ChoiceM=TEXT("Odbudowa nie zmienia wyniku eskorty. Przy starym domu stoją trzy krzyże.");return;}
    if(J.Lost()==3){HintM=TEXT("Wybierz Zemstę lub Odbudowę i podejdź do grobu.");ChoiceM=TEXT("Eskorta i obrona nieudane. Trzy krzyże przy starym domu. Nikt nie rozpalił ognia.");return;}
    TrackBiome=K;
    const double Range=FVector::Dist2D(GetActorLocation(),MiraDestination());
    SupplyM=FString::Printf(TEXT("%s   •   Eskorta %d/1   •   Obrona %d/2"),Step==5?TEXT("Schronienie"):TEXT("Obóz poborcy"),int(J.Stage>=4),J.Score);
    if(J.Lost())HintM=FString::Printf(TEXT("Przeżyło %d/3. Przy starym domu stoją krzyże. Strona 25 zawiera relację ocalałych."),3-J.Lost());
    if(GuardTab==1||GuardTab==4){
        const bool LiftTab=GuardTab==1;
        TitleM=FString::Printf(TEXT("%s   /   %s"),LiftTab?TEXT("Noszenie rannych"):TEXT("Podaj miksturę"),*RegionName(K));
        HintM=LiftTab?TEXT("Podejdź na 2 m. Po podniesieniu zamknij dziennik i idź traktem. V odkłada rannego. Krwawienie trwa."):
            TEXT("Podejdź na 3 m. Mikstura leczy jedną osobę i przedłuża czas pozostałym rannym.");
        if(LiftTab&&Mira.Stretcher)HintM=TEXT("Nosze spowalniają krwawienie o połowę. V podnosi lub odkłada. Przy lecznicy uzdrowiciel przejmie rannego.");
        const int Wounded=J.Urgent();
        if(LiftTab&&Wounded>=0&&J.Medic.Load==Wounded){
            TrackNode=-4;ChoiceM=TEXT("Medyk niesie mieszkańca do uzdrowiciela.");return;
        }
        if(Wounded<0){ChoiceM=TEXT("Nie ma rannych w tej rodzinie.");return;}
        SupplyM=FString::Printf(TEXT("Ranny %d   •   %d s   •   %.1f m   •   Mikstury %d"),Wounded+1,((J.Medic.Load==Wounded?2:1)*J.Bleed[Wounded]+999)/1000,Range/100.,Mira.Potions);
        ChoiceM=J.Carried>=0?TEXT("Niesiesz rannego. Nie opuszczaj traktu."):TEXT("Znacznik wskazuje osobę wymagającą pomocy.");
        if(J.Carried>=0&&Mira.Stretcher)
            SupplyM=FString::Printf(TEXT("Na noszach   •   Ranny %d   •   do %d s   •   Mikstury %d"),Wounded+1,(2*J.Bleed[Wounded]+999)/1000,Mira.Potions);
        if(LiftTab&&J.Carried>=0&&J.Clinic){
            TrackNode=-4;
            ChoiceM=TEXT("Kieruj się do uzdrowiciela. V odkłada rannego.");
        }
        ActionM=!LiftTab?TEXT("Podaj miksturę"):J.Carried>=0?TEXT("Odłóż rannego"):TEXT("Podnieś rannego");
        if(Accept){
            if(LiftTab&&J.Carried>=0)J.Carried=-1;
            else if(Range>(LiftTab?200.:300.))MiraSay(TEXT("Podejdź bliżej rannego."));
            else if(LiftTab){
                if(Mira.Carrying())return;
                const auto Ground=MiraDestination()+FVector(0,0,85);
                if(FMath::Abs(GetActorLocation().Z-Ground.Z)>125.||
                   GetWorld()->LineTraceTestByObjectType(GetActorLocation(),Ground,FCollisionObjectQueryParams(ECC_WorldStatic))){
                    MiraSay(TEXT("Podejdź do rannego od strony traktu."));return;
                }
                if(J.Lift())MiraSay(TEXT("Niesiesz rannego. G zamyka dziennik."));
            }else MiraSay(Mira.Heal(K,LocalGoods.stock[K][0],true)?TEXT("Mikstura zadziałała."):TEXT("Najpierw uwarz miksturę."));
        }
        return;
    }
    if(const int I=J.Urgent();I>=0){
        auto& Herbs=LocalGoods.stock[K][0];
        SupplyM=FString::Printf(TEXT("Ranny %d   •   %d s   •   %.1f m   •   opatrunek %d + %d   •   %s %d"),I+1,((J.Medic.Load==I?2:1)*J.Bleed[I]+999)/1000,Range/100.,J.Dressing,Mira.Bandages,*GoodsName(K,0),int(Herbs));
        ChoiceM=TEXT("Podejdź na 3 m i naciśnij V. Kolejność leczenia to opatrunek, bandaże, miejscowy surowiec.");
        ActionM=TEXT("Zatamuj krwawienie");
        if(Accept){
            if(Range>300.)MiraSay(TEXT("Podejdź bliżej rannego."));
            else MiraSay(Mira.Heal(K,Herbs,false)?TEXT("Krwawienie ustało."):TEXT("Brak rośliny. Zbierz ją klawiszem U."));
        }
        return;
    }
    if(!J.Stage){
        ChoiceM=Mira.RoadMs[K]==MiraRoad::EndMs?TEXT("Rodzina już dotarła. Wyruszcie po zapasy do starego domu i wróćcie razem."):TEXT("Podejdź do rodziny na 8 m. Po drodze trzymaj się w odległości do 12 m.");
        ActionM=TEXT("Rozpocznij eskortę");
        if(Accept){
            if(Range<800.)J.Begin(Step,Mira.RoadMs[K]);
            else MiraSay(TEXT("Podejdź do rodziny na mniej niż 8 m."));
        }
        return;
    }
    if(J.Moving()){
        SupplyM=FString::Printf(TEXT("Odległość %.1f / 12 m   •   Obrona %d/2   •   %s"),Range/100.,J.Score,Step==5?TEXT("Schronienie"):TEXT("Obóz poborcy"));
        ChoiceM=ConvoyAlert[K]==2?TEXT("Zagrożenie! Odciągnij bestię lub pokonaj ją przy rodzinie."):
            ConvoyAlert[K]==1?TEXT("Rodzina czeka. Wróć na odległość 12 m."):
            ConvoyAlert[K]==3?TEXT("Droga zablokowana. Zejdź z trasy lub usuń przeszkodę."):
            J.Stage==2?TEXT("Osłaniaj powrót do starego domu po zapasy."):TEXT("Idź obok rodziny. Zostań w promieniu 12 m od oznaczonej osoby.");
        return;
    }
    if(J.Stage==5){ChoiceM=TEXT("Rodzina pod ochroną. T wybiera kolejną osadę.");return;}
    if(J.Stage==4&&J.Score<2){
        TrackNode=-2;
        ChoiceM=J.Score?TEXT("Pokonaj jeszcze jedną bestię w tym biomie. Potem wróć do rodziny."):TEXT("Pokonaj bestię do 12 m od rodziny albo dwie z patroli w jej biomie.");
        return;
    }
    ChoiceM=TEXT("Podejdź do rodziny na 3 m i potwierdź V. Każdą nagrodę odbierzesz raz.");
    ActionM=J.Stage==3?TEXT("Zakończ eskortę"):TEXT("Zakończ obronę");
    if(Accept&&Range<=300.){
        const int Reward=J.Claim();
        if(Reward){MiraReward(30+Rank*3,Reward+1,Label);PickM=Rank;}
    }
}
