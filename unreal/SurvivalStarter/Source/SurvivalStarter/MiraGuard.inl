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
    if(Step<5){ChoiceM=TEXT("Zakończ Cenę wyroku w tym biomie na str. 25. T zmienia biom.");return;}
    if(J.Lost()==3){ChoiceM=TEXT("Eskorta i obrona nieudane. Trzy krzyże przy starym domu. Nikt nie rozpalił ognia.");return;}
    TrackBiome=K;
    const double Range=FVector::Dist2D(GetActorLocation(),MiraDestination());
    SupplyM=FString::Printf(TEXT("%s   •   Eskorta %d/1   •   Obrona %d/2"),Step==5?TEXT("Schronienie"):TEXT("Obóz poborcy"),int(J.Stage>=4),J.Score);
    if(J.Lost())HintM=FString::Printf(TEXT("Przeżyło %d/3. Przy starym domu stoją krzyże. Strona 25 zawiera relację ocalałych."),3-J.Lost());
    if(const int I=J.Urgent();I>=0){
        auto& Herbs=LocalGoods.stock[K][0];
        SupplyM=FString::Printf(TEXT("Ranny %d   •   %d s   •   %.1f m   •   opatrunek %d   •   %s %d"),I+1,(J.Bleed[I]+999)/1000,Range/100.,J.Dressing,*GoodsName(K,0),int(Herbs));
        ChoiceM=TEXT("Podejdź na 3 m i naciśnij V. Po zużyciu opatrunku każda pomoc kosztuje jedną miejscową roślinę.");
        ActionM=TEXT("Zatamuj krwawienie");
        if(Accept){
            if(Range>300.)MiraSay(TEXT("Podejdź bliżej rannego."));
            else MiraSay(J.Treat(Herbs)?TEXT("Krwawienie ustało."):TEXT("Brak rośliny. Zbierz ją klawiszem U."));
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
