namespace MiraBook {
static const TCHAR* TrailNames[]={
    TEXT("Bursztynowa przysięga"),TEXT("Płuca topielca"),TEXT("Krew na śniegu"),TEXT("Ostatnia cierniowa straż"),
    TEXT("Gniazdo wśród kwiatów"),TEXT("Dym w sosnach"),TEXT("Pod zieloną patyną"),TEXT("Drzewa wisielców"),
    TEXT("Szklany szlak"),TEXT("Głos spod popiołu")};
static const TCHAR* TrailStories[]={
    TEXT("Na pniu rośnie poroże zaginionego myśliwego. Oczyść szlak wokół Złotorożca i zamknij ślady w żywicy."),
    TEXT("Bagno oddycha przez puste hełmy. Usuń straż Zarodnika i sporządź okład na jad dla przeprawy."),
    TEXT("W śniegu leży wciąż ciepły list. Rozbij patrol Szronopyska i przygotuj izolację dla kurierów."),
    TEXT("Ciernie niosą imiona zmarłych. Przerwij krąg Cierniowego kolosa i wykonaj pieczęć ochronną."),
    TEXT("Pszczelarz zniknął między ulami. Przetrzeb stado w pobliżu Bagnika i utkaj opatrunki dla ocalałych."),
    TEXT("Z popiołu zwęglonej chaty wychodzą tropy. Usuń zagrożenie w ostoi Krwawego ogara i przygotuj rozpałkę."),
    TEXT("Mira znalazła drut w ranie posłańca. Oczyść szlak Gniewu pustkowi i zbuduj przewodnik do łuku."),
    TEXT("Gałęzie zwracają puste sznury. Przepędź patrol Jelenia wisielców i uwarz wywar dla Ruty."),
    TEXT("Przez pęknięcie w lodzie widać drugie niebo. Oczyść ścieżki Lodowego tkacza i wyszlifuj zwierciadło."),
    TEXT("W schronie gaśnie piec. Przełam straż Psa pogorzelisk i złóż wkład do pompy Wery.")};
static int BestRegion(int LevelNow){
    int R=0;
    while(R<9 && DzHabitat::Low(DzHabitat::Order[R+1])<=LevelNow)++R;
    return R;
}
static FString RegionName(int K){return UTF8_TO_TCHAR(DzHabitat::Names[K]);}
static FString GoodsName(int K,int I){return UTF8_TO_TCHAR(DzLoot::Goods[K][I]);}
}
FVector ASurvivalCharacter::MiraDestination() const {
    if(TrackBiome<0)return MiraPoint(Mira.World,GoalM);
    if(PageM==18&&TrackNode==-12){
        const int Tier=Mira.Great[TrackBiome].Active();
        if(Tier>=0){
            const auto Place=FMiraGreatHunt::Lair(TrackBiome,Tier);
            const int Id=DzEco::Quarry(TrackBiome);
            if(WildActors.IsValidIndex(Id)&&WildActors[Id].IsValid())return WildActors[Id]->GetActorLocation();
            if(Wildlife&&Wildlife->animals[Id].live())return WildSite(Wildlife->animals[Id].pos);
            return Valley->ValleyOrigin+FVector(Place.x,Place.y,DzValley::SurfaceZ(Place.x,Place.y));
        }
    }
    if(PageM==26&&TrackNode==-11){
        const auto P=Mira.Convoy[TrackBiome].Pharmacy.Plot.Gate();
        const auto Spot=MiraRoad::At(TrackBiome,P.X,P.Y);
        return Valley->ValleyOrigin+FVector(Spot.X,Spot.Y,Spot.Z);
    }
    if(PageM==26&&TrackNode==-10){
        const auto P=Mira.Convoy[TrackBiome].Pharmacy.Trail.Grave();
        const auto Spot=MiraRoad::At(TrackBiome,P.X,P.Y);
        return Valley->ValleyOrigin+FVector(Spot.X,Spot.Y,Spot.Z);
    }
    if(PageM==26&&TrackNode==-9){
        const auto P=Mira.Convoy[TrackBiome].Pharmacy.Position();
        const auto Spot=MiraRoad::At(TrackBiome,P.X,P.Y);
        return Valley->ValleyOrigin+FVector(Spot.X,Spot.Y,Spot.Z);
    }
    if(PageM==26&&TrackNode==-8){
        const auto P=Mira.Convoy[TrackBiome].Medic.Site();
        const auto Spot=MiraRoad::At(TrackBiome,P.X,P.Y);
        return Valley->ValleyOrigin+FVector(Spot.X,Spot.Y,Spot.Z);
    }
    if((PageM==26||PageM==24)&&(TrackNode==-4||TrackNode==-5)){
        const auto Spot=TrackNode==-4?MiraRoad::At(TrackBiome,MiraRoad::Infirmary.X,MiraRoad::Infirmary.Y):
            MiraRoad::Goal(TrackBiome,Mira.After[TrackBiome].Step);
        return Valley->ValleyOrigin+FVector(Spot.X,Spot.Y,Spot.Z);
    }
    if(PageM==26&&TrackNode==-7){
        const auto Grave=MiraRoad::At(TrackBiome,-690-64*Mira.Convoy[TrackBiome].Post.Memorial(),214);
        return Valley->ValleyOrigin+FVector(Grave.X,Grave.Y,Grave.Z);
    }
    if(PageM==26&&TrackNode==-6){
        const auto& Unit=Mira.Convoy[TrackBiome].Post;
        const int I=Unit.Patient(GuardTab==1?Mira.Convoy[TrackBiome].Medic.Load-3:-1);
        if(I>=0){
            const auto Home=MiraRoad::Goal(TrackBiome,Mira.After[TrackBiome].Step);
            const double X=Home.X+Unit.Crew[I].X,Y=Home.Y+Unit.Crew[I].Y;
            return Valley->ValleyOrigin+FVector(X,Y,DzValley::SurfaceZ(X,Y));
        }
    }
    if(PageM==26&&TrackNode==-3){
        const auto Grave=MiraRoad::At(TrackBiome,-390,245);
        return Valley->ValleyOrigin+FVector(Grave.X,Grave.Y,Grave.Z);
    }
    if((PageM==24||(PageM==26&&GuardTab!=2&&GuardTab!=3))&&TrackNode!=-2&&Mira.After[TrackBiome].Step>=5){
        const auto Site=MiraRoad::Position(Mira.Convoy[TrackBiome],TrackBiome,Mira.After[TrackBiome].Step,Mira.RoadMs[TrackBiome],Mira.Convoy[TrackBiome].Leader());
        return Valley->ValleyOrigin+FVector(Site.X,Site.Y,Site.Z);
    }
    const auto Spot=TrackNode<0?DzHabitat::Centre(TrackBiome):DzLoot::Spot(TrackBiome,TrackNode);
    return Valley->ValleyOrigin+FVector(Spot.x,Spot.y,DzValley::SurfaceZ(Spot.x,Spot.y));
}
void ASurvivalCharacter::MiraHunt(int K,int EnemyLevel){
    if(K==5&&Mira.Debt[5].Step==1&&Mira.Debt[5].Progress)MiraSay(TEXT("Sfora zwietrzyła krew. Wróć do pierwszego znaku."));
    if(K>=0&&K<10){
        auto& Unit=Mira.Convoy[K].Post;
        const int Before=Unit.Revenge;
        const bool Night=WildClock.IsValid()&&DzEco::night(WildClock->GetClimate().Hour);
        Unit.Hunt(Night);
        auto& Trail=Mira.Convoy[K].Pharmacy.Trail;
        if(WildClock.IsValid()&&Trail.TrackKill(Night))
            MiraSay(Trail.Vengeance==3?TEXT("Trop zielarza. Dopadnij drugą bestię nocą."):TEXT("Zemsta za zielarza. Wróć do lecznicy."));
        auto& Medic=Mira.Convoy[K].Medic;
        if(WildClock.IsValid()&&Medic.Hunt(K,Night))
            MiraSay(FString::Printf(TEXT("Żałoba   •   %s   %d/2"),*MiraBook::RegionName(K),Medic.Vigil-2));
        if(Before!=Unit.Revenge)MiraSay(FString::Printf(TEXT("Odwet straży   •   %s   %d/2"),*MiraBook::RegionName(K),Unit.Revenge-1));
    }
    if(K>=0&&K<10&&Mira.Convoy[K].Vow==1){
        auto& J=Mira.Convoy[K];
        J.Avenge();
        MiraSay(FString::Printf(TEXT("Zemsta   •   %s   %d/%d"),*MiraBook::RegionName(K),J.Slain,J.Quota));
    }
    Mira.DebtKill(K,EnemyLevel);
    Mira.AshKill(K,EnemyLevel);
    Mira.AfterKill(K,EnemyLevel);
    Mira.OathKill(K,EnemyLevel);
    if(K<0||K>=10||Mira.Contract[K]!=1||EnemyLevel<Mira.MinEnemy[K]||Mira.Trophies[K]>=Mira.Required[K])return;
    ++Mira.Trophies[K];
    MiraSay(FString::Printf(TEXT("%s   •   Polowanie %d/%d"),*MiraBook::RegionName(K),Mira.Trophies[K],Mira.Required[K]));
}
void ASurvivalCharacter::MiraContract(bool Accept){
    using namespace MiraBook;
    int Rank=PickM%10,K=DzHabitat::Order[Rank],L=Inventory->HeroStats().Level();
    if(HuntTab){
        static const TCHAR* Tales[2][10]={
            {
                TEXT("Z kory brzóz ktoś wyciął sutannę. Czerwony opat nosi ją na grzbiecie. Uważaj na wysysanie życia."),
                TEXT("W sieciach rybaków zostały same dłonie. Mątwa ciągnie za sznur nawet po wyjściu na brzeg."),
                TEXT("Psy wróciły z lodem na językach. Zimnica poluje tam, gdzie śnieg przykrył ostatnie palenisko."),
                TEXT("Na każdym cierniu wisi pasmo włosów. Igielnik zabrał się już za dziecięce warkocze."),
                TEXT("W ziemi pod makami bije drugie serce. Znajdź Korzenicę, zanim jej odnóża dosięgną studni."),
                TEXT("Pancernik przywlókł na grzbiecie płytę nagrobną. Mocne uderzenie może przełamać jego skorupę."),
                TEXT("Wszystkie źdźbła na szlaku są ścięte na wysokości gardła. Żniwiarz uderza seriami."),
                TEXT("Łowcę pogrzebano pod jabłonią. Po pierwszym śmiertelnym ciosie powstanie jeszcze raz."),
                TEXT("W iglicach trzepoczą skrzydła wielkie jak żagle. Książę ćm osłania się przed pociskami."),
                TEXT("Żużel oddycha pod popiołem. Nie pozwól, by jego pierwszy cios zepchnął cię między skały.")
            },{
                TEXT("Złotorożec co noc zrzuca poroże z ludzkich kości. Odzyskuje siły, gdy dasz mu odpocząć."),
                TEXT("Wierzbowy ojciec przemawia głosami topielców. W mokrej korze zamykają się nawet głębokie rany."),
                TEXT("Szronopysk pożarł zaprzęg wraz z dzwonkami. Słychać je tuż przed szarżą. Bestia wysysa siły."),
                TEXT("Cierniowy kolos niesie na barkach bramę spalonej osady. Walcz z dala od urwisk."),
                TEXT("Zarodnik wyrósł na mogile zielarzy. Jad z jego kłów działa jeszcze po ugryzieniu."),
                TEXT("Żywa twierdza przewraca sosny jak zapałki. Przełam pancerz, zanim zamknie cię między pniami."),
                TEXT("Pod każdym śladem Młotogłowa leży wgnieciony hełm. Nie pozwól, by zepchnął cię w wąwóz."),
                TEXT("Ostatni zakrystian dzwoni kością o pień. Gdy padnie pierwszy raz, nie chowaj broni."),
                TEXT("Skórnik nosi na sobie twarze poszukiwaczy kwarcu. Po pierwszym uderzeniu spodziewaj się drugiego."),
                TEXT("Burzyciel bram nie zostawił z warowni nawet progu. Pokonaj go, zanim dotrze do ostatniego schronu.")
            }};
        auto& Quest=Mira.Great[K];
        const int Tier=HuntTab-1,StatusNow=Quest.Stage[Tier];
        const int Id=FMiraGreatHunt::Species(K,Tier);
        const FString NameOfBeast=UTF8_TO_TCHAR(DzNight::List[Id-4].Name);
        const int TargetLevel=StatusNow?Quest.Level[Tier]:FMiraGreatHunt::TargetLevel(K,Tier,L);
        TitleM=FString::Printf(TEXT("%s   /   %s   •   %s"),Tier?TEXT("Boss"):TEXT("Alfa"),*NameOfBeast,*RegionName(K));
        HintM=Tales[Tier][K];
        SupplyM=FString::Printf(TEXT("Poziom celu %d   •   Zdrowie ×%d   •   Twój poziom %d"),TargetLevel,Tier+2,L);
        GoalM=18;
        if(Tier&&Quest.Stage[0]!=3){ChoiceM=TEXT("Najpierw pokonaj alfę w tym biomie i odbierz zapłatę przy stole Miry.");return;}
        if(!StatusNow){
            ChoiceM=Tier?TEXT("Przy połowie zdrowia boss wpada w szał. Odwrót przywraca mu siły."):TEXT("Przyjmij zlecenie. Znacznik wskaże legowisko. Odwrót pozwala bestii odzyskać siły.");
            ActionM=TEXT("Podejmij łowy");
            if(Accept&&Quest.Accept(K,Tier,L))MiraSay(TEXT("Trop odnaleziony. Ruszaj do legowiska."));
        }else if(StatusNow==1){
            TrackBiome=K;TrackNode=-12;
            ChoiceM=FString::Printf(TEXT("Pokonaj cel osobiście — %s. Zwykłe patrole nie liczą się do łowów."),*NameOfBeast);
        }else if(StatusNow==2){
            ChoiceM=TEXT("Zanieś trofeum do stołu Miry. Otrzymasz złoto i losowe wyposażenie.");
            ActionM=TEXT("Oddaj trofeum");
            if(Accept&&!MiraNear(18))MiraSay(TEXT("Podejdź do stołu Miry."));
            else if(Accept&&Quest.Claim(Tier)){MiraReward((Tier?150:80)+Rank*8,3,NameOfBeast);PickM=Rank;}
        }else ChoiceM=Tier?TEXT("Boss pokonany. Nagroda odebrana."):TEXT("Trofeum oddane. Strzałką w prawo wybierz bossa.");
        return;
    }
    int& Status=Mira.Contract[K];
    int Min=DzHabitat::Low(K), Max=DzHabitat::High(K);
    int Count=Status?Mira.Required[K]:FMath::Clamp(1+(L-Min)/5,1,3);
    int Floor=Status?Mira.MinEnemy[K]:FMath::Clamp(L-3,Min,Max-1);
    TitleM=FString::Printf(TEXT("%s   /   %s   %d–%d"),TrailNames[K],*RegionName(K),Min,Max);
    HintM=TrailStories[K];
    GoalM=18;
    if(Status==2){ChoiceM=TEXT("Ukończono. T wybiera kolejne polowanie.");return;}
    SupplyM=FString::Printf(TEXT("%s %d/1     %s %d/1     Bestie poz. %d+   %d/%d"),*GoodsName(K,0),LocalGoods.stock[K][0],*GoodsName(K,1),LocalGoods.stock[K][1],Floor,Mira.Trophies[K],Count);
    if(!Status){
        ChoiceM=L<Min?TEXT("Powyżej twojego poziomu. Możesz podjąć ryzyko."):TEXT("Pokonaj dowolne bestie z miejscowych patroli na terenie biomu.");
        ActionM=TEXT("Przyjmij polowanie");
        if(Accept){Status=1;Mira.Required[K]=Count;Mira.MinEnemy[K]=Floor;MiraSay(TEXT("Zlecenie przyjęte. U zbiera surowce przy złotych pędach."));}
        return;
    }
    for(int I=0;I<2;++I)if(LocalGoods.stock[K][I]==0){
        TrackBiome=K;TrackNode=I;
        double Best=1.e20;
        for(int J=I;J<8;J+=2){
            auto P=DzLoot::Spot(K,J);
            double Score=LocalGoods.wait[K][J]*200000.+FVector::Dist2D(GetActorLocation()-Valley->ValleyOrigin,FVector(P.x,P.y,0));
            if(Score<Best){TrackNode=J;Best=Score;}
        }
        ChoiceM=FString(TEXT("U   Zbierz przy złotych pędach   /   "))+GoodsName(K,I);
        if(Accept)GatherLocal();
        ActionM=TEXT("Zbierz w pobliżu");return;
    }
    if(Mira.Trophies[K]<Count){
        TrackBiome=K;ChoiceM=TEXT("Poluj w granicach biomu. Do celu liczą się miejscowe patrole.");return;
    }
    ChoiceM=TEXT("Przy stole zużyjesz po jednej sztuce obu surowców.");
    ActionM=TEXT("Wykonaj i oddaj wyrób");
    if(Accept&&MiraNear(18)){
        --LocalGoods.stock[K][0];--LocalGoods.stock[K][1];Status=2;
        MiraReward(25+5*Rank,3,TrailNames[K]);PickM=Rank;
    }
}
