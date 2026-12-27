namespace MiraBook {
struct FDebtStory {
    const TCHAR *Opening,*Turn,*End,*Rumour,*Discovery,*Free,*Bury,*Escaped,*Bound;
};
static const FDebtStory Debts[]={
    {TEXT("Szept spod kory"),
     TEXT("Trzy sęki"),
     TEXT("Cudza twarz"),
     TEXT("Ktoś zaszył pięć ust w brzozie. Zamilkną, gdy odpowiesz pukaniem. Wdowa pamięta rytm. Dwa ciche, potem jeden głośny."),
     TEXT("We wnętrzu pnia wisi twarz jej męża. Pod nią rośnie już następna."),
     TEXT("Wytnij twarz"),
     TEXT("Zasklep usta sokiem"),
     TEXT("Wdowa poznała bliznę. W grocie pochowała twarz, lecz co rano znajduje na progu świeże wióry."),
     TEXT("Drzewo znów szumi. W każdej kropli soku odbija się teraz twoja twarz.")},
    {TEXT("Dzwon spod mułu"),
     TEXT("Bilet dla żywego"),
     TEXT("Przeprawa wstecz"),
     TEXT("Po zmroku z wody woła przewoźnik. Za dnia usłyszysz go tylko przez pustą trzcinę."),
     TEXT("W zalanej łodzi siedzi twój sobowtór. Podaje ci bilet z wczorajszą datą."),
     TEXT("Zabierz pasażera"),
     TEXT("Zatop prom torfem"),
     TEXT("Przy grocie pasażer pierwszy wymówił twoje imię. Mira rozpoznaje was już tylko po głosie."),
     TEXT("Na przeciwległym brzegu osiadły suche buty. W każdym bucie leży po jednym zębie.")},
    {TEXT("Ludzie pod lodem"),
     TEXT("Siódmy oddech"),
     TEXT("Zimna kołyska"),
     TEXT("Z przerębla wystaje dłoń. Kiedy stoisz, palce zaciskają się na lodzie. Przykucnij i nie poruszaj się przez pięć sekund."),
     TEXT("Pierwsze sześć ciał jest zimnych. Siódme oddycha przez płuca pozostałych."),
     TEXT("Wyciągnij siódmego"),
     TEXT("Zatkaj otwór mchem"),
     TEXT("W grocie ocalały kaszle sześcioma głosami. Jeden prosi, by wrócić po psa."),
     TEXT("Na lodzie nie ma już dłoni. Pod lodem ktoś nadal ściera szron od środka.")},
    {TEXT("Korona pod skórą"),
     TEXT("Więzień żywopłotu"),
     TEXT("Sąd bez świadka"),
     TEXT("Ciernie drżą w rytm kroków kolosa. Pokonaj miejscową bestię, a odsłonisz wejście do celi."),
     TEXT("Skazaniec wyrasta z ziemi razem z korzeniami. Strażnik w jego cieniu nie rzuca własnego."),
     TEXT("Zetnij więzy"),
     TEXT("Nakarm korzenie ostem"),
     TEXT("W głębi groty więzień oddał ci swój cień. Od tej pory cień klęka przed każdym krzakiem."),
     TEXT("Żywopłot zakwitł. W każdym kwiecie dojrzewa mały żelazny klucz.")},
    {TEXT("Wesele bez gości"),
     TEXT("Posag królowej"),
     TEXT("Powrót panny młodej"),
     TEXT("Pod pustym stołem buczą pszczoły. Zerwij świeży len przy wskazanych pędach. Nieś go do stołu, póki łodygi są mokre."),
     TEXT("Panna młoda ma w ustach plaster miodu. Obrączkę nosi na języku."),
     TEXT("Zdejmij obrączkę"),
     TEXT("Uśpij rój miodunką"),
     TEXT("Z głębi groty dobiegło wesele. Kiedy ucichło, na kamieniu leżała obrączka o rozmiar za mała."),
     TEXT("Wśród uli stoi pusty welon. Co noc odwraca się ku drodze.")},
    {TEXT("Sfora bez oczu"),
     TEXT("Obroża brata"),
     TEXT("Pan ogarów"),
     TEXT("Ogary idą za zapachem krwi. Przejdź między trzema znakami, nie zabijając miejscowych bestii. Zabicie zerwie trop."),
     TEXT("Na obroży wyryto imię twojego przewodnika. Ślady człowieka kończą się tam, gdzie zaczynają się łapy."),
     TEXT("Zerwij obrożę"),
     TEXT("Zalej sprzączkę smołą z szyszki"),
     TEXT("Przewodnik rozpoznał grotę. Poprosił, żebyś przywiązał go przed następną pełnią."),
     TEXT("Ogar znika w kniei. Następnego ranka ślady jego łap otaczają obóz od środka.")},
    {TEXT("Dzwonnica z drutu"),
     TEXT("Miedziany język"),
     TEXT("Przewód do ziemi"),
     TEXT("Na pustym stepie brzęczy drut. Spójrz wzdłuż niego, a potem odwróć się dokładnie plecami. Oba kierunki potwierdź przy znaku."),
     TEXT("Przewód wrósł w gardło poległego trębacza. Każdy podmuch wzywa jego oddział."),
     TEXT("Przetnij drut"),
     TEXT("Uziem przewód malachitem"),
     TEXT("W grocie zabrzmiała ostatnia pobudka. Potem na piasku pojawiły się odciski bosych stóp."),
     TEXT("Ziemia przyjęła sygnał. Nad stepem krążą kruki w równych szeregach.")},
    {TEXT("Zegary wisielców"),
     TEXT("Sad bez nazwisk"),
     TEXT("Ostatnia apelacja"),
     TEXT("Dzwon ucichł, gdy zabrano ostatnią skazaną. Powtórz trzy uderzenia. Najpierw ciężkie, potem lekkie, wreszcie ciężkie."),
     TEXT("Zamiast wyroku na sznurze wisi zapis twoich przyszłych zeznań."),
     TEXT("Zabierz zeznania"),
     TEXT("Ukryj pismo w korze"),
     TEXT("W grocie na końcu zeznań dopisano jedno słowo. Uniewinniona. Podpisano twoją ręką."),
     TEXT("Na pniach wykwitły litery. Nikt w sadzie nie przyznaje się już do umiejętności czytania.")},
    {TEXT("Szkło po zmarłych"),
     TEXT("Cień po drugiej stronie"),
     TEXT("Ślepe okno"),
     TEXT("Przy pierwszym znaku lustro kradnie ciepło. Dotrzyj do drugiego w 35 sekund z co najmniej połową wytrzymałości."),
     TEXT("W odbiciu widać kogoś, kto od tygodnia stuka w szkło. Za tobą stoi pusta rama."),
     TEXT("Rozbij taflę"),
     TEXT("Zasłoń lustro porostem"),
     TEXT("W grocie z odłamków wysypał się śnieg. W śniegu kończą się ślady człowieka, który szedł za tobą."),
     TEXT("Odbicie zgasło. Pod porostem zostały wypukłe odciski paznokci.")},
    {TEXT("Płuca pieca"),
     TEXT("Dwie manierki"),
     TEXT("Czarny deszcz"),
     TEXT("Ktoś oddycha przez rurę w zgliszczach. Zanieś wodę do włazu. Zostaw sobie dość na drogę powrotną."),
     TEXT("W schronie kaszle ranny. Na zewnątrz ostatni strażnik trzyma zawór i błaga o łyk."),
     TEXT("Oddaj wodę rannemu"),
     TEXT("Daj wodę strażnikowi"),
     TEXT("W grocie ranny narysował węglem twarz strażnika. Nie znał jego imienia."),
     TEXT("Strażnik domknął zawór. Cisza pod włazem trwała do pierwszego czarnego deszczu.")}
};
static int DebtNode(int K,int Step,int Progress){
    if(Step==2)return (K+3)%8;
    if(Step==4)return (K+6)%8;
    if(K==5)return (5+2*Progress)%8;
    if(K==8&&Progress)return 4;
    return K%8;
}
}
void ASurvivalCharacter::MiraDebtSecond(){
    auto& D=Mira.Debt[2];
    if(D.Step==1){
        const auto Point=DzLoot::Spot(2,2);
        bool Hidden=bIsCrouched&&GetVelocity().Size2D()<5.&&
            FVector::Dist2D(GetActorLocation()-Valley->ValleyOrigin,FVector(Point.x,Point.y,0))<=240.;
        D.Progress=Hidden?FMath::Min(5,D.Progress+1):0;
    }
    auto& Glass=Mira.Debt[8];
    if(Glass.Step==1&&Glass.Progress&&Glass.Timer>0&&--Glass.Timer==0){
        Glass.Progress=0;MiraSay(TEXT("Lustro zamarzło. Rozpocznij bieg od pierwszego znaku."));
    }
}
void ASurvivalCharacter::MiraDebt(bool Accept){
    using namespace MiraBook;
    const int Rank=PickM%10,K=DzHabitat::Order[Rank];
    auto& D=Mira.Debt[K];
    auto& Stock=LocalGoods.stock[K];
    const auto& Story=Debts[K];
    auto& Body=Vitals->Vitals;
    const int Job=FMath::Clamp(D.Step,1,3);
    const TCHAR* Label=Job==1?Story.Opening:Job==2?Story.Turn:Story.End;
    TitleM=FString::Printf(TEXT("%s   /   %s   %d–%d    •    %d/3"),Label,*RegionName(K),DzHabitat::Low(K),DzHabitat::High(K),Job);
    GoalM=18;
    HintM=Story.Rumour;
    if(D.Step>=5){
        HintM=D.Step==5?Story.Escaped:Story.Bound;
        ChoiceM=TEXT("Dług zamknięty. T wybiera kolejną historię.");
        return;
    }
    if(!D.Step){
        ChoiceM=TEXT("T zmienia biom. V zapisuje pogłoskę i wskazuje pierwszy ślad.");
        ActionM=TEXT("Podejmij trop");
        if(Accept){
            D.Step=1;D.Progress=0;D.Timer=0;OathChoice=0;
            D.Floor=FMath::Clamp(Inventory->HeroStats().Level()-3,DzHabitat::Low(K),DzHabitat::High(K)-1);
        }
        return;
    }
    bool NearMark=false;
    if(D.Step==3){
        GoalM=1+K%4;NearMark=MiraNear(GoalM);
    }else{
        TrackBiome=K;TrackNode=DebtNode(K,D.Step,D.Progress);
        NearMark=FVector::Dist2D(GetActorLocation(),MiraDestination())<=240.;
    }
    if(Accept&&!NearMark){MiraSay(TEXT("Podejdź do wskazanego miejsca."));return;}
    if(D.Step==1){
        ActionM=TEXT("Zbadaj");
        switch(K){
        case 0:case 7:
            SupplyM=FString::Printf(TEXT("Uderzenie %d/3   •   %s"),D.Progress+1,OathChoice?TEXT("Mocne"):TEXT("Słabe"));
            ChoiceM=TEXT("Zmień siłę strzałkami lewo / prawo, potwierdź V.");
            ActionM=TEXT("Uderz");
            if(!Accept)return;
            if(!D.Beat(K,OathChoice)){MiraSay(D.Progress?TEXT("Znak odpowiedział."):TEXT("Fałszywy ton. Zacznij od początku."));return;}
            break;
        case 1:{
            const bool Dark=WildClock.IsValid()&&DzEco::night(WildClock->GetClimate().Hour);
            ChoiceM=Dark?TEXT("Noc. Nasłuchuj przy wodzie."):TEXT("W dzień zużyjesz 1 tatarak. Nocą od 19 do 6 nasłuch jest bezpłatny.");
            SupplyM=FString::Printf(TEXT("Bagienny tatarak   %d"),Stock[0]);
            ActionM=TEXT("Nasłuchuj");
            if(!Accept)return;
            if(!Dark){if(!Stock[0]){MiraSay(TEXT("Zbierz tatarak lub zaczekaj na noc."));return;}--Stock[0];}
            break;
        }
        case 2:
            ChoiceM=FString::Printf(TEXT("Kucaj bez ruchu przy znaku   %d/5 s. Nadal kucając, potwierdź V."),D.Progress);
            if(!Accept||!bIsCrouched||D.Progress<5)return;
            break;
        case 3:
            ChoiceM=FString::Printf(TEXT("Miejscowa bestia od poz. %d   %d/1. Wróć do znaku po walce."),D.Floor,D.Progress);
            if(!Accept||!D.Progress)return;
            break;
        case 4:
            SupplyM=FString::Printf(TEXT("Len %d/1   •   Pozostało %d s"),Stock[0],LocalGoods.wait[4][4]);
            ChoiceM=TEXT("U przy wskazanych pędach. Oddaj tu 1 len przez V przed odnową.");
            if(!Accept||!Stock[0]||!LocalGoods.wait[4][4])return;
            --Stock[0];break;
        case 5:
            ChoiceM=FString::Printf(TEXT("Przejdź bez zabijania. Potwierdź znak %d/3 przez V."),D.Progress+1);
            if(!Accept||++D.Progress<3)return;
            break;
        case 6:{
            const float Delta=FRotator::NormalizeAxis((D.Progress?180.f:0.f)-GetControlRotation().Yaw);
            ChoiceM=FMath::Abs(Delta)<=12?TEXT("Drut brzęczy. Potwierdź V."):FString::Printf(TEXT("Obróć się %s o %.0f stopni."),Delta>0?TEXT("w prawo"):TEXT("w lewo"),FMath::Abs(Delta));
            if(!Accept||FMath::Abs(Delta)>12||++D.Progress<2)return;
            break;
        }
        case 8:
            ChoiceM=D.Progress?FString::Printf(TEXT("Pozostało %d s   •   Wytrzymałość %.0f/50   •   Potwierdź V."),D.Timer,Body.Stamina):TEXT("V przy pierwszym znaku rozpoczyna bieg.");
            if(!Accept)return;
            if(!D.Progress){D.Progress=1;D.Timer=35;return;}
            if(Body.Stamina<50||!D.Timer)return;
            break;
        case 9:
            ChoiceM=TEXT("Schłodź właz. Zużyjesz 10 nawodnienia, wymagane minimum 30.");
            SupplyM=FString::Printf(TEXT("Nawodnienie %.0f/30"),Body.Thirst);
            if(!Accept||Body.Thirst<30)return;
            Body.Thirst-=10.f;Vitals->OnVitalsUpdated.Broadcast();break;
        default:return;
        }
        D.Progress=D.Timer=0;D.Step=2;
    }else if(D.Step==2){
        HintM=Story.Discovery;
        const bool Seal=OathChoice!=0;
        SupplyM=FString::Printf(TEXT("Lewo / prawo   •   %s   •   %s"),Seal?Story.Bury:Story.Free,Seal?TEXT("znak w biomie"):TEXT("grota"));
        ChoiceM=K==9?TEXT("Obie drogi kosztują 15 nawodnienia. Minimum 35. Wybór ostateczny."):
            Seal?FString::Printf(TEXT("Zużyjesz %s   %d/1. Wybór ostateczny."),*GoodsName(K,1),Stock[1]):TEXT("Przykucnij przy znaku i potwierdź. Wybór ostateczny.");
        ActionM=TEXT("Rozstrzygnij");
        if(!Accept)return;
        if(K==9){
            if(Body.Thirst<35){MiraSay(TEXT("Uzupełnij wodę przed decyzją."));return;}
            Body.Thirst-=15.f;Vitals->OnVitalsUpdated.Broadcast();
        }else if(Seal){
            if(!Stock[1]){MiraSay(TEXT("Brakuje składnika."));return;}
            --Stock[1];
        }else if(!bIsCrouched){MiraSay(TEXT("Przykucnij, by nie spłoszyć zmarłych."));return;}
        D.Step=Seal?4:3;
    }else{
        HintM=D.Step==3?Story.Free:Story.Bury;
        ActionM=TEXT("Zamknij dług");
        ChoiceM=D.Step==3?TEXT("Wejdź do wskazanej groty i potwierdź przy pulpicie."):TEXT("Stań przy ostatnim znaku plecami do środka biomu i potwierdź V.");
        if(D.Step==4){
            const auto Centre=DzHabitat::Centre(K);
            const auto Out=GetActorLocation()-Valley->ValleyOrigin-FVector(Centre.x,Centre.y,0);
            const float Delta=FRotator::NormalizeAxis(Out.Rotation().Yaw-GetControlRotation().Yaw);
            SupplyM=FMath::Abs(Delta)<=20?TEXT("Prawidłowy kierunek"):FString::Printf(TEXT("Obróć się %s o %.0f stopni."),Delta>0?TEXT("w prawo"):TEXT("w lewo"),FMath::Abs(Delta));
            if(FMath::Abs(Delta)>20)return;
        }
        if(!Accept)return;
        D.Step+=2;
    }
    OathChoice=0;
    MiraReward(15+Rank+Job*5,Job,Label);PickM=Rank;
}
