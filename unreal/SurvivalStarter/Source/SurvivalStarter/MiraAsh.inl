namespace MiraBook {
enum EAshTask { AshPlant, AshMineral, AshNight, AshHunt, AshKneel, AshLook, AshWater };
struct FAshTale {
    const TCHAR *Find,*Judge,*Record,*FromCave,*FromMark,*Secret,*Refuge,*Taken;
    EAshTask First,Second;
};
static const FAshTale AshTales[]={
    {TEXT("Wdowa bez powiek"),
     TEXT("Słój z imieniem"),
     TEXT("Ostatni przyrost"),
     TEXT("Wdowa rzeźbi po ciemku. W każdej twarzy zostawia otwór na język. Przynieś korę z zapisem długu jej męża."),
     TEXT("Twoja twarz w soku porusza ustami. Powtarza imię wdowy. Podsłuchaj je, kiedy gaj umilknie."),
     TEXT("Wdowa rozpoznaje nóż poborcy w dłoni własnego syna. Syn kazał jej zaszyć usta drwalom."),
     TEXT("Wdowa po raz pierwszy wyrzeźbiła własną twarz. Zostawiła usta otwarte."),
     TEXT("Na każdej brzozie wycięto dziś tę samą datę. Wdowa nie wróciła z przesłuchania."), AshPlant, AshNight},
    {TEXT("Trzeci pasażer"),
     TEXT("Przewoźnik bez wioseł"),
     TEXT("Taryfa za ciało"),
     TEXT("Sobowtór odpływa nocą. W liście pasażerów znalazł twoją datę śmierci. Wróć po zmroku lub zapłać za światło."),
     TEXT("W suchych butach przybywa zębów. Wyjmij z błota szczękę z mosiężnym numerem przeprawy."),
     TEXT("Chłopiec od cum mówi, że przewoźnik liczył głowy dopiero na drugim brzegu. Za każdą brakującą dostawał monetę."),
     TEXT("Chłopiec prowadzi prom po linie. Liczy wszystkich dwa razy."),
     TEXT("Na pomoście leży zwinięta lina. Ktoś starannie wyplótł z niej małe buty."), AshNight, AshPlant},
    {TEXT("Szósty głos"),
     TEXT("Sanie wstecz"),
     TEXT("Dziura w spisie"),
     TEXT("Siódmy ocalały przemawia głosem kobiety. Wytrop bestię, która wyniosła jej tabliczkę z obozu."),
     TEXT("Pod lodem wydrapano litery od spodu. Odczytaj je przy powierzchni, zanim zasypie je śnieg."),
     TEXT("Woźnica przyznaje, że do lecznicy woził puste sanie. Płacono mu za nazwiska, a nie za żywych."),
     TEXT("Woźnica zawraca po ostatni ładunek. Po raz pierwszy słychać na saniach oddech."),
     TEXT("Sanie przyszły same. Skóra na siedzeniu jest jeszcze ciepła."), AshHunt, AshKneel},
    {TEXT("Kolana cienia"),
     TEXT("Cela bez drzwi"),
     TEXT("Dziesiąty klucz"),
     TEXT("Twój cień ukląkł nad czymś zakopanym. Zniż się do niego, a zobaczysz, co trzyma w dłoniach."),
     TEXT("Jeden z kwiatów nie zrodził klucza. Rozetnij jego łodygę i przynieś próbkę z żywopłotu."),
     TEXT("Dozorczyni chowała w cierniach tych, którzy nie mogli zapłacić za własne uwolnienie. Zna drogę do ostatniej celi."),
     TEXT("Rano cele były otwarte. Dozorczyni czekała po drugiej stronie krat."),
     TEXT("Zamek zarósł. Został tylko cichy brzęk przy każdym podmuchu."), AshKneel, AshPlant},
    {TEXT("Gość pod stołem"),
     TEXT("Wianek dla grabarza"),
     TEXT("Miód z wesela"),
     TEXT("Obrączka pękła w nocy. Bagnik połknął drugą połowę. Odbierz ją, zanim rój ruszy w ślad za nim."),
     TEXT("Welon wskazuje drogę do pustych uli. Zbierz spod niego świeże włókna, w które wpleciono włosy."),
     TEXT("Grabarz zszywał po dwa całuny. Drugi był zawsze pusty, ale rodzina płaciła za dwa pogrzeby."),
     TEXT("Grabarz rozpruł puste całuny. Z płótna uszył namiot dla tych, którzy nie mają domu."),
     TEXT("Pod obrusem znaleziono łopatę. Na trzonku ktoś zaznaczył jeszcze jeden pochówek."), AshHunt, AshPlant},
    {TEXT("Smycz z włosów"),
     TEXT("Ostatnia komenda"),
     TEXT("Wierny do rana"),
     TEXT("Przewodnik przywiązany do pnia warczy przez sen. Przeczytaj znaki na jego karku, nie stając nad nim."),
     TEXT("Tropy z wnętrza obozu prowadzą do krwawego ogara. Odzyskaj blaszkę z numerem strażnicy."),
     TEXT("Treserka zdradza, że gońcy nie ginęli w lesie. Po trzecim sygnale mieli zejść na cztery łapy."),
     TEXT("Treserka wyrzuciła gwizdek do ognia. Zza drzew po raz pierwszy ktoś przyszedł pieszo."),
     TEXT("Od rana ktoś gwiżdże w lesie. Odpowiada mu coraz więcej głosów."), AshKneel, AshHunt},
    {TEXT("Po pobudce"),
     TEXT("Miedziane płuca"),
     TEXT("Rozkaz pod ziemią"),
     TEXT("Bose ślady urywają się przy słupie. Przynieś malachit, żeby odczytać zielony osad na drucie."),
     TEXT("Kruki odtwarzają szyk poległych. Ustaw się na końcu szeregu i spójrz w kierunku, z którego nadszedł rozkaz."),
     TEXT("Dobosz zapamiętał słowa rozkazu. Oddział miał maszerować, aż ziemia przestanie oddawać ciała."),
     TEXT("Dobosz zmienił rytm. O świcie kolumna po raz pierwszy stanęła."),
     TEXT("Bęben wrócił pod bramę. Od środka ktoś wybija krok marszowy."), AshMineral, AshLook},
    {TEXT("Cudze pismo"),
     TEXT("Świadek koronny"),
     TEXT("Atrament na gardle"),
     TEXT("Na uniewinnieniu pojawił się twój drugi podpis. Przynieś świeżą korę z drzewa, które zapamiętało pierwszy."),
     TEXT("Mieszkańcy udają, że nie umieją czytać. Nocą ktoś przychodzi poprawiać błędy w wyrokach."),
     TEXT("Pisarka od lat dopisuje nazwiska do gotowych aktów zgonu. W ostatniej rubryce widnieje imię Miry."),
     TEXT("Pisarka rozkłada czyste kartki na rynku. Ludzie w kolejce ćwiczą podpisy."),
     TEXT("W sadzie nie ma już liter. Na gałęziach wiszą kałamarze."), AshMineral, AshNight},
    {TEXT("Szklarz od wewnątrz"),
     TEXT("Drugie słońce"),
     TEXT("Pęknięcie na oku"),
     TEXT("Śnieg z rozbitej tafli nie topnieje. Obróć się ku źródłu odbitego światła i znajdź ukryte przejście."),
     TEXT("Paznokcie przebiły porost. Pokonaj bestię, która pilnuje ramy po drugiej stronie grani."),
     TEXT("Szklarz robił dla poborcy lustra bez odbić. Znikała z nich każda twarz wykreślona z księgi."),
     TEXT("Szklarz odsłonił pierwszą taflę. W tłumie odbić ktoś podniósł rękę."),
     TEXT("Z warsztatu wyniesiono ostatnią taflę. Pokazuje pusty stołek."), AshLook, AshHunt},
    {TEXT("Człowiek z węgla"),
     TEXT("Ostatnia zmiana"),
     TEXT("Dym zamiast podpisu"),
     TEXT("Ranny rozpoznał na rysunku znak przy zaworze. Przemyj sadzę, by odczytać numer zmiany strażnika."),
     TEXT("Strażnik słyszy kaszel zza zamkniętego włazu. Zejdź nisko przy rurze, żeby policzyć oddechy."),
     TEXT("Palaczka zamykała zawór na rozkaz. Podpisano go na trzy dni przed pożarem. Na liście zmarłych jest także ona."),
     TEXT("Palaczka otworzyła boczny szyb. Z dołu wyszedł człowiek z jej własną przepustką."),
     TEXT("Zawór zaplombowano. W schronie wciąż ubywa powietrza."), AshWater, AshKneel}
};
}
void ASurvivalCharacter::MiraAsh(bool Accept){
    using namespace MiraBook;
    const int Rank=PickM%10,K=DzHabitat::Order[Rank],Neighbour=DzHabitat::Order[(Rank+9)%10];
    auto& A=Mira.Ash[K];
    const auto& Tale=AshTales[K];
    const int Prior=Mira.Debt[K].Step;
    const bool CavePath=Prior==5;
    const int Job=A.Step<=1?1:A.Step==2?2:3;
    const TCHAR* Label=Job==1?Tale.Find:Job==2?Tale.Judge:Tale.Record;
    GoalM=18;
    TitleM=FString::Printf(TEXT("%s   /   %s   •   %d/3"),Label,*RegionName(K),Job);
    if(Prior<5){
        HintM=TEXT("Mira znalazła księgę poborcy. Ktoś wpisał do niej daty śmierci ludzi, którzy wciąż żyją.");
        ChoiceM=TEXT("Najpierw zakończ Długi zmarłych w tym biomie na stronie 22.");
        return;
    }
    if(A.Step>=4){
        HintM=A.Shelter?Tale.Refuge:Tale.Taken;
        SupplyM=A.Step==4?TEXT("Zeznanie jawne. Wpis trafił do księgi Miry."):TEXT("Zeznanie ukryte. W księdze pozostała pusta karta.");
        ChoiceM=TEXT("Strona 24 pokazuje bilans spraw. T wybiera inną historię.");
        return;
    }
    const EAshTask Task=CavePath?Tale.First:Tale.Second;
    if(A.Step<2){
        HintM=CavePath?Tale.FromCave:Tale.FromMark;
        if(!A.Step){
            SupplyM=FString::Printf(TEXT("Twój wcześniejszy wybór   •   %s"),CavePath?Debts[K].Free:Debts[K].Bury);
            ChoiceM=TEXT("V zaczyna dochodzenie. T zmienia biom.");
            ActionM=TEXT("Otwórz sprawę");
            if(Accept){
                A.Step=1;A.Floor=FMath::Clamp(Inventory->HeroStats().Level()-3,DzHabitat::Low(K),DzHabitat::High(K)-1);
                OathChoice=0;
            }
            return;
        }
        TrackBiome=K;
        TrackNode=Task==AshPlant?2:Task==AshMineral?5:(K+(CavePath?1:4))%8;
        bool Ready=true;
        const int Material=Task==AshMineral?1:0;
        const bool Night=WildClock.IsValid()&&DzEco::night(WildClock->GetClimate().Hour);
        switch(Task){
        case AshPlant:case AshMineral:
            Ready=LocalGoods.stock[K][Material]>0;
            ChoiceM=FString::Printf(TEXT("U zbiera. V przy znaku zużyje %s   %d/1."),*GoodsName(K,Material),LocalGoods.stock[K][Material]);break;
        case AshNight:
            Ready=Night||Mira.Gold>=10;
            ChoiceM=Night?TEXT("Noc ukryje twoje ślady. Zbadaj znak."):TEXT("Zapłać 10 złota za dostęp albo wróć nocą od 19 do 6.");break;
        case AshHunt:
            Ready=A.Kill!=0;
            ChoiceM=FString::Printf(TEXT("Pokonaj miejscową bestię poz. %d+   %d/1. Wróć do znaku."),A.Floor,A.Kill);break;
        case AshKneel:
            Ready=bIsCrouched;
            ChoiceM=TEXT("Przykucnij przy znaku i przytrzymaj kucanie podczas potwierdzenia V.");break;
        case AshLook:{
            const float Delta=FRotator::NormalizeAxis((K==6?90.f:-90.f)-GetControlRotation().Yaw);
            Ready=FMath::Abs(Delta)<12.f;
            ChoiceM=Ready?TEXT("Właściwy kierunek. Naciśnij V."):FString::Printf(TEXT("Przy znaku obróć się %s o %.0f stopni."),Delta>0?TEXT("w prawo"):TEXT("w lewo"),FMath::Abs(Delta));break;
        }
        case AshWater:
            Ready=Vitals->Vitals.Thirst>=30;
            ChoiceM=TEXT("Przemycie znaku kosztuje 10 nawodnienia. Minimum 30.");break;
        }
        ActionM=TEXT("Zabezpiecz dowód");
        if(!Accept)return;
        if(FVector::Dist2D(GetActorLocation(),MiraDestination())>240.||!Ready){MiraSay(TEXT("Spełnij warunek i podejdź do znaku."));return;}
        if(Task==AshPlant||Task==AshMineral)--LocalGoods.stock[K][Material];
        if(Task==AshNight&&!Night)Mira.Gold-=10;
        if(Task==AshWater){Vitals->Vitals.Thirst-=10.f;Vitals->OnVitalsUpdated.Broadcast();}
        A.Step=2;
    }else if(A.Step==2){
        TrackBiome=K;TrackNode=(K+7)%8;
        HintM=FString(Tale.Secret)+TEXT(" Wybór jest ostateczny.");
        const int Cost=Mira.AshPrice(K,Neighbour);
        SupplyM=FString::Printf(TEXT("Kryjówka   •   %s %d/%d   •   sojusz %d   •   pomoc z %s %d"),*GoodsName(K,0),LocalGoods.stock[K][0],Cost,int(Mira.Oath[K]==5),*RegionName(Neighbour),int(Mira.Ash[Neighbour].Safe()));
        ChoiceM=OathChoice?TEXT("Wydaj świadka poborcy. Bez kosztu. Akta odbierzesz w jego grocie."):TEXT("Ukryj świadka. Zapłacisz za kryjówkę i spotkasz się w sąsiednim biomie.");
        ActionM=OathChoice?TEXT("Wydaj świadka"):TEXT("Ukryj świadka");
        if(!Accept)return;
        if(FVector::Dist2D(GetActorLocation(),MiraDestination())>240.){MiraSay(TEXT("Podejdź do miejsca spotkania."));return;}
        if(!OathChoice&&LocalGoods.stock[K][0]<Cost){MiraSay(TEXT("Brak zapasów na kryjówkę."));return;}
        A.Shelter=1-OathChoice;
        if(A.Shelter)LocalGoods.stock[K][0]-=Cost;
        A.Step=3;
    }else{
        HintM=A.Shelter?Tale.Refuge:Tale.Taken;
        bool Here=false;
        if(A.Shelter){
            TrackBiome=DzHabitat::Order[(Rank+1)%10];TrackNode=(K+2)%8;
            Here=FVector::Dist2D(GetActorLocation(),MiraDestination())<=240.;
            SupplyM=FString::Printf(TEXT("Kryjówka   •   %s   •   Świadek obniży koszt kolejnej kryjówki tutaj, jeśli jeszcze jej nie opłacono."),*RegionName(TrackBiome));
        }else{
            GoalM=1+K%4;Here=MiraNear(GoalM);
            SupplyM=TEXT("W archiwum poborcy została kopia zeznania. Wejdź do groty.");
        }
        ChoiceM=FString::Printf(TEXT("Jawne %d/6   •   %s   •   Wybór ostateczny."),Mira.AshPublic(),OathChoice?TEXT("Ukryj kartę przed sądem"):TEXT("Ujawnij kartę na potrzeby procesu"));
        ActionM=OathChoice?TEXT("Ukryj kartę"):TEXT("Ujawnij kartę");
        if(!Accept)return;
        if(!Here){MiraSay(TEXT("Odszukaj akta we wskazanym miejscu."));return;}
        A.Step=4+OathChoice;
    }
    OathChoice=0;
    MiraReward(15+Rank+5*Job,Job,Label);PickM=Rank;
}
void ASurvivalCharacter::MiraVerdict(bool Accept){
    using namespace MiraBook;
    const int Closed=Mira.AshClosed(),Safe=Mira.AshSafe(),Open=Mira.AshPublic();
    TitleM=TEXT("Sąd nad poborcą");GoalM=18;
    SupplyM=FString::Printf(TEXT("Sprawy %d/10     Ocaleni %d/10     Jawne karty %d/10"),Closed,Safe,Open);
    static const TCHAR* Ends[]={
        TEXT("Na rynku świadkowie po kolei wypowiadają swoje imiona. Poborca umiera na szubienicy. Mira przejmuje księgę. Na ostatniej stronie jest miejsce na twoje nazwisko."),
        TEXT("Wyrok odczytano pustym ławom. Poborca zawisł, ale rodziny nie wróciły po ciała. Nocą ktoś dopisał do księgi dzieci skazanych."),
        TEXT("Świadkowie przekraczają granicę pod nowymi imionami. Mira pali księgę. Poborca uchodzi z życiem. Po roku dostajesz od niego pierwszy rachunek."),
        TEXT("Poborca kupił milczenie sądu. Zabrakło ludzi do przeprawy, więc Mira sama spaliła akta. W popiele leży dziesięć świeżych zębów."),
        TEXT("Mira podpisuje fałszywe zeznanie. Ocaleni rozpoznają cudze pismo i przerywają rozprawę. Wyprowadzają ją z rynku. Pierwszy raz ktoś ocalił ją bez zapłaty."),
        TEXT("Nikt nie podważył podpisu zmarłego. Poborca oddał pieczęć Mirze. Następnego dnia pod jej drzwiami stała kolejka ludzi z cudzymi aktami zgonu.")
    };
    if(Mira.Verdict){
        HintM=Ends[Mira.Verdict-1];ChoiceM=TEXT("Wyrok zapisano. Na stronie 23 możesz odczytać los każdego świadka.");return;
    }
    if(Closed<10){
        HintM=Closed<3?TEXT("Mira rozpoznaje pismo ojca w księdze zmarłych. Aby odnaleźć poborcę, potrzeba akt ze wszystkich dziesięciu biomów."):
            Closed<6?TEXT("Trzy sprawy łączy ten sam podpis. Ojciec Miry wystawiał pokwitowania za ludzi, zanim zniknęli."):
            TEXT("Pod podpisem ojca Mira znajduje swój dziecięcy odcisk palca. Pierwszy dług spłacono nią. Teraz chce usłyszeć wyrok.");
        ChoiceM=TEXT("Str. 23   •   Proces od 6 jawnych kart. Przeprawa od 5 ocalałych.");
        if(NoteTimeM<=0){
            for(int I=0;I<10;++I){
                const int K=DzHabitat::Order[I];
                if(Mira.Ash[K].Step<4&&Mira.Debt[K].Step>=5){
                    ChoiceM=FString::Printf(TEXT("Sprawa do podjęcia na stronie 23   •   %s"),*RegionName(K));break;
                }
            }
        }
        return;
    }
    const int Ending=Mira.AshEnding(OathChoice);
    HintM=OathChoice?(Safe>=5?TEXT("Świadków wystarczy, by przeprowadzić rodziny przez granicę. Poborca uniknie procesu."):TEXT("Brakuje świadków do przeprawy. Spalenie księgi odda poborcy władzę nad sądem.")):
        (Open>=6?TEXT("Jawne zeznania pozwalają osądzić poborcę. Liczba ocalałych przesądzi, czy ktoś stanie przed sądem."):TEXT("Brakuje jawnych kart. Mira może sfałszować zeznanie własnego ojca. Ocaleni wiedzą, jak naprawdę pisał."));
    ChoiceM=TEXT("Przy stole obok łuku wybierz strzałkami. V zatwierdza nieodwracalny wyrok.");
    if(!Ending)return;
    ActionM=OathChoice?TEXT("Spal księgę"):Open>=6?TEXT("Rozpocznij proces"):TEXT("Sfałszuj zeznanie");
    if(Accept&&MiraNear(18)){
        Mira.Verdict=Ending;MiraReward(120,3,TEXT("Sąd nad poborcą"));
    }
}
