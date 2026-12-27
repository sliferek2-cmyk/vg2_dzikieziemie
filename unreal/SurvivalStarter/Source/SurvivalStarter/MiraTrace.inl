namespace MiraBook {
struct FTrail {
    const TCHAR *Search,*Craft,*Finale,*Clue,*Tool,*Last;
};
static const FTrail Paths[]={
    {TEXT("Krople na korze"),TEXT("Bursztynowy odlew"),TEXT("Twarz bez imienia"),TEXT("Ktoś wyciął twarze na brzozach. Znajdź dwa kolejne nacięcia."),TEXT("Odciśnij rysy zmarłego w miękkiej żywicy."),TEXT("Opraw odlew w skórę. Rodzina rozpoznała zaginionego drwala.")},
    {TEXT("Światła pod wodą"),TEXT("Knot przewoźnika"),TEXT("Ostatni prom"),TEXT("Dzwonek promu brzmi spod torfu. Odszukaj ślady po linie."),TEXT("Skręć knot do latarni, która wytrzyma noc na bagnie."),TEXT("Uszczelnij burtę błoną. Prom zabierze ostatnich żywych.")},
    {TEXT("Oddech w zaspie"),TEXT("Ciepło pod lodem"),TEXT("Trzeci śpiwór"),TEXT("Pod śniegiem parują dwa otwory. Sprawdź, kto tam oddycha."),TEXT("Zrób okład dla odmrożonego zwiadowcy."),TEXT("Uszyj śpiwór dla dziecka, które zwiadowcy nieśli przez zamieć.")},
    {TEXT("Gwoździe w cierniach"),TEXT("Gorzki kompres"),TEXT("Drzwi lazaretu"),TEXT("Ciernie przerosły kraty lazaretu. Zbadaj dwa wyłomy."),TEXT("Utrzyj antidotum dla zakażonego strażnika."),TEXT("Obij drzwi płytami kolosa. Strażnik wytrzyma do świtu.")},
    {TEXT("Puste ule"),TEXT("Całun z lnu"),TEXT("Dzwonki pasieki"),TEXT("Pszczoły obsiadły ślady bosych stóp. Sprawdź, gdzie urywa się trop."),TEXT("Utkaj całun dla pszczelarza znalezionego przy rowie."),TEXT("Zrób rzemienie do dzwonków. Następną bestię usłyszą z daleka.")},
    {TEXT("Żar pod igliwiem"),TEXT("Smolna pochodnia"),TEXT("Pętla na ogara"),TEXT("Ogień pełznie pod ziemią. Wyznacz granice pożaru."),TEXT("Przygotuj pochodnię dla straży wypalającej pas ochronny."),TEXT("Spleć pętlę ze skóry ogara. Dym zagnał stado ku osadzie.")},
    {TEXT("Zielone błyskawice"),TEXT("Rdzeń odgromnika"),TEXT("Uziemienie"),TEXT("Po burzy dwa wozy wrosły w ziemię. Obejrzyj osie."),TEXT("Złóż rdzeń odgromnika dla karawany."),TEXT("Przywiąż maszt ścięgnami. Kupcy mogą znów ruszyć w drogę.")},
    {TEXT("Kołysanie gałęzi"),TEXT("Atrament skazańców"),TEXT("Księga win"),TEXT("Pod dwiema jabłoniami leżą tabliczki skazańców. Odczytaj je."),TEXT("Rozetrzyj barwnik, by wydobyć starte nazwiska."),TEXT("Opraw zeznania w zamsz. Wśród skazańców był brat sędziego.")},
    {TEXT("Pęknięte niebo"),TEXT("Soczewka straży"),TEXT("Szew na lodzie"),TEXT("Dwa odbicia strażnicy nie mają okien. Odszukaj je."),TEXT("Wyszlifuj soczewkę, by odróżnić drogę od odbicia."),TEXT("Oznacz szlak nicią tkacza. Zwiadowcy wrócą po zmroku.")},
    {TEXT("Ślady w popiele"),TEXT("Filtr popiołu"),TEXT("Ostatni miech"),TEXT("Popiół zasypał szyby schronu. Sprawdź dwa wyloty."),TEXT("Zbuduj filtr do pompy powietrza."),TEXT("Obszyj miech osmaloną skórą. Z dołu dobiegły trzy stuknięcia.")}
};
}
void ASurvivalCharacter::MiraTrace(bool Accept){
    using namespace MiraBook;
    const int Rank=PickM%10,K=DzHabitat::Order[Rank],L=Inventory->HeroStats().Level();
    const auto& Path=Paths[K];
    int& Step=Mira.Trace[K];
    int& Demand=Mira.Demand[K];
    int Job=Step<4?0:Step<6?1:2;
    const TCHAR* Label=Job==0?Path.Search:Job==1?Path.Craft:Path.Finale;
    TitleM=FString::Printf(TEXT("%s   /   %s   %d–%d   •   %d/3"),Label,*RegionName(K),DzHabitat::Low(K),DzHabitat::High(K),Job+1);
    HintM=Job==0?Path.Clue:Job==1?Path.Tool:Path.Last;
    GoalM=18;
    if(Step==8){ChoiceM=TEXT("Historia zakończona. T zmienia biom.");return;}
    const int Amount=Step==4||Step==6?FMath::Clamp(1+(L-DzHabitat::Low(K))/7,1,3):FMath::Clamp(Demand,1,3);
    int Kind=K%2;
    auto& Stock=LocalGoods.stock[K];
    if(Job==1)SupplyM=FString::Printf(TEXT("%s %d/%d   •   %s %d/1"),*GoodsName(K,Kind),Stock[Kind],Amount,*GoodsName(K,2),Stock[2]);
    if(Job==2)SupplyM=FString::Printf(TEXT("%s %d/%d   •   Łup z miejscowych bestii"),*GoodsName(K,3),Stock[3],Amount);
    if(Step==0||Step==4||Step==6){
        ChoiceM=L<DzHabitat::Low(K)?TEXT("Uwaga, bestie są silniejsze od ciebie."):TEXT("T zmienia biom. V przyjmuje zadanie.");
        ActionM=TEXT("Przyjmij");
        if(Accept){Demand=Amount;++Step;}
        return;
    }
    if(Step<3){
        TrackBiome=K;TrackNode=(K+4*(Step-1))%8;
        ChoiceM=FString::Printf(TEXT("Ślad %d/2   •   Przy złotych pędach otwórz G i naciśnij V."),Step);
        ActionM=TEXT("Zbadaj ślad");
        if(Accept){
            if(FVector::Dist2D(GetActorLocation(),MiraDestination())<=240.)++Step;
            else MiraSay(TEXT("Podejdź bliżej śladu."));
        }
        return;
    }
    if(Step==5&&(Stock[Kind]<Amount||Stock[2]<1)){
        TrackBiome=K;TrackNode=Kind;
        for(int I=0;I<8;++I)if((Stock[Kind]>=Amount||I%2==Kind)&&LocalGoods.wait[K][I]<LocalGoods.wait[K][TrackNode])TrackNode=I;
        ChoiceM=TEXT("U przy złotych pędach. Rzadki składnik wypada z szansą 25%.");
        return;
    }
    if(Step==7&&Stock[3]<Amount){
        TrackBiome=K;ChoiceM=TEXT("Poluj w granicach biomu. Szansa na trofeum wynosi 50%.");
        return;
    }
    ChoiceM=TEXT("Przy stole obok łuku otwórz G i naciśnij V.");
    ActionM=Step==3?TEXT("Zdaj raport"):TEXT("Wykonaj i oddaj");
    if(Accept&&MiraNear(18)){
        if(Step==5){Stock[Kind]-=Amount;--Stock[2];}
        if(Step==7)Stock[3]-=Amount;
        ++Step;
        MiraReward(10+5*Job+Rank,Job+1,Label);PickM=Rank;
    }
}
