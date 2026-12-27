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
    if(J.Lost()==3){HintM=TEXT("Wybierz Zemstę strzałką w lewo i podejdź do grobu.");ChoiceM=TEXT("Eskorta i obrona nieudane. Trzy krzyże przy starym domu. Nikt nie rozpalił ognia.");return;}
    TrackBiome=K;
    const double Range=FVector::Dist2D(GetActorLocation(),MiraDestination());
    SupplyM=FString::Printf(TEXT("%s   •   Eskorta %d/1   •   Obrona %d/2"),Step==5?TEXT("Schronienie"):TEXT("Obóz poborcy"),int(J.Stage>=4),J.Score);
    if(J.Lost())HintM=FString::Printf(TEXT("Przeżyło %d/3. Przy starym domu stoją krzyże. Strona 25 zawiera relację ocalałych."),3-J.Lost());
    if(GuardTab==1||GuardTab==4){
        const bool LiftTab=GuardTab==1;
        TitleM=FString::Printf(TEXT("%s   /   %s"),LiftTab?TEXT("Noszenie rannych"):TEXT("Podaj miksturę"),*RegionName(K));
        HintM=LiftTab?TEXT("Podejdź na 2 m. Po podniesieniu zamknij dziennik i idź traktem. V odkłada rannego. Krwawienie trwa."):
            TEXT("Podejdź na 3 m. Mikstura leczy jedną osobę i przedłuża czas pozostałym rannym.");
        const int Wounded=J.Urgent();
        if(Wounded<0){ChoiceM=TEXT("Nie ma rannych w tej rodzinie.");return;}
        SupplyM=FString::Printf(TEXT("Ranny %d   •   %d s   •   %.1f m   •   Mikstury %d"),Wounded+1,(J.Bleed[Wounded]+999)/1000,Range/100.,Mira.Potions);
        ChoiceM=J.Carried>=0?TEXT("Niesiesz rannego. Nie opuszczaj traktu."):TEXT("Znacznik wskazuje osobę wymagającą pomocy.");
        ActionM=!LiftTab?TEXT("Podaj miksturę"):J.Carried>=0?TEXT("Odłóż rannego"):TEXT("Podnieś rannego");
        if(Accept){
            if(LiftTab&&J.Carried>=0)J.Carried=-1;
            else if(Range>(LiftTab?200.:300.))MiraSay(TEXT("Podejdź bliżej rannego."));
            else if(LiftTab){
                for(const auto& Family:Mira.Convoy)if(Family.Carried>=0)return;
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
        SupplyM=FString::Printf(TEXT("Ranny %d   •   %d s   •   %.1f m   •   opatrunek %d + %d   •   %s %d"),I+1,(J.Bleed[I]+999)/1000,Range/100.,J.Dressing,Mira.Bandages,*GoodsName(K,0),int(Herbs));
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
