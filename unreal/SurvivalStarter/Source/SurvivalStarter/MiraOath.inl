namespace MiraBook {
struct FOathText {
    const TCHAR *Run,*Riddle,*Aid,*End,*Story,*Question,*A,*B,*Fate;
    int Answer;
};
#define DZ_PACT(a,b,c,d,e,f,g,h,i,j) {TEXT(a),TEXT(b),TEXT(c),TEXT(d),TEXT(e),TEXT(f),TEXT(g),TEXT(h),TEXT(i),j}
static const FOathText Pacts[]={
    DZ_PACT("Żywa drzazga","Milczący pień","Nacięte drzewa","Prawo do soku","Drzazga drży jak serce. Zanieś ją do starego pnia, zanim ostygnie.","Pod korą płynie, lecz nie jest krwią. Wiosną napełnia wiadra. Co to?","Sok","Dym","Zachowaj gaj dla zielarki albo sprzedaj go smolarzom.",0),
    DZ_PACT("Cisza na kładce","Dług topielca","Podmyty brzeg","Przewoźne","Kładka jęczy pod pustymi butami. Poczekaj, aż usłyszysz ostatni krok.","Na prom weszło siedmioro. Troje wysiadło, dwoje weszło. Ilu zostało?","Czworo","Sześcioro","Zachowaj wolną przeprawę albo sprzedaj prawo do poboru opłat.",1),
    DZ_PACT("Igła mrozu","Biały świadek","Straż nad przeręblą","Sól na drogę","Zamarznięty kompas zwiadowcy wskazuje ostatni bezpieczny kierunek.","Na lodzie są dwie pary ludzkich śladów i trzy tropy wilka. Ile osób szło?","Dwie","Pięć","Przekaż mapę uchodźcom albo sprzedaj ją handlarzowi solą.",0),
    DZ_PACT("Zatruta strzała","Kolczasty zamek","Płonący żywopłot","Mur z cierni","Goniec ma jad we krwi. Dostarcz fiolkę, zanim trucizna dotrze do serca.","Zamek otwiera kolejny znak po 1, 2, 4, 8. Każdy jest dwa razy większy.","Dziesięć","Szesnaście","Oddaj przejście osadnikom albo wydzierżaw je najemnikom.",1),
    DZ_PACT("Ostatni rój","Woskowa pieczęć","Ule bez straży","Cena miodu","Pod martwą królową pszczoły zbiły się w kulę. Przeczekaj ich gniew.","Pieczęć pasiecznika ma tyle boków, ile komórka plastra miodu. Ile?","Osiem","Sześć","Zostaw miód chorym albo sprzedaj zapas kupcom.",1),
    DZ_PACT("Głos rogów","Leśne echo","Ostatni wyrąb","Wilcze prawo","Róg zaginionego łowczego odpowiada z głębi kniei. Ustaw się na jego sygnał.","Powtarzam twoje słowa, ale nigdy nie odzywam się pierwsze. Czym jestem?","Echem","Burzą","Zachowaj ostoję dla łowców albo sprzedaj drzewa na maszty.",0),
    DZ_PACT("Ładunek burzy","Rachunek kowala","Miedziane sidła","Prawo do rudy","Iskra skacze po drucie. Zamknij obwód, zanim ogień znajdzie wozy.","Z dwunastu sztab kowal wykuwa po trzy na tarczę. Ile tarcz wykona?","Cztery","Dziewięć","Podaruj rudę kowalom albo sprzedaj ją zbrojmistrzowi wojewody.",0),
    DZ_PACT("Cisza dla zmarłych","Puste krzesło","Zerwane sznury","Wyrok sadu","Pod szubienicą wciąż słychać szept. Stań w milczeniu dla straconych.","Przy stole stało pięć krzeseł. Jedno spalono, dwa wyniesiono. Ile zostało przy stole?","Trzy","Dwa","Ujawnij nazwiska skazańców albo przyjmij zapłatę za milczenie.",1),
    DZ_PACT("Załamanie światła","Zimny blask","Pęknięta grań","Cena widoku","Szkło na grani odbija ognisko zaginionego patrolu. Naprowadź lustro.","Patrzysz na północ. Lustro odbija światło zza twoich pleców. Gdzie stoi latarnik?","Na północy","Na południu","Zostaw lustro straży albo sprzedaj je kolekcjonerowi.",1),
    DZ_PACT("Żar w dłoniach","Zegar pogorzelców","Ostatni komin","Ciepło popiołów","Został jeden rozżarzony węgiel. Donieś go do pieca w schronie.","Piec spala dwie szczapy na godzinę. Na ile wystarczy osiem szczap?","Cztery godziny","Sześć godzin","Oddaj opał mieszkańcom albo sprzedaj go straży kopalni.",0)
};
#undef DZ_PACT
static const TCHAR* Relief[]={
    TEXT("Złotorożce rozorały pnie. Zielarka potrzebuje kory i soku, żeby uratować drzewa."),
    TEXT("Podmyta kładka tonie w mule. Przewoźnik uszczelni brzeg tatarakiem i torfem."),
    TEXT("Pod lodem zaginęły sieci. Rybacy chcą ocieplić strażnicę mchem i igliwiem."),
    TEXT("Spłonął pas cierni. Straż prosi o rośliny na nową zaporę."),
    TEXT("Pszczelarze nie wrócą bez opatrunków z lnu i miodunki."),
    TEXT("Wyrąb odsłonił chaty. Z łyka i szyszek powstaną grzechotki ostrzegawcze."),
    TEXT("Burza zerwała sidła. Z ostnicy i malachitu kowal zrobi obciążone pętle."),
    TEXT("Pod drzewami znaleziono rannych. Sadownik potrzebuje jabłek i kory na okłady."),
    TEXT("Pęka grań. Kwarc i porost posłużą do oznaczenia bezpiecznej drogi."),
    TEXT("Schron dusi się dymem. Potrzeba wrzosu i pumeksu do oczyszczenia przewodu.")
};
static int OathNode(int K,int Step){
    return (K+(Step==1&&K%3==0?4:Step==2?2:Step==3?6:0))%8;
}
}
void ASurvivalCharacter::MiraOathSecond(){
    for(int K=0;K<10;++K){
        if(Mira.Oath[K]!=1)continue;
        int& Left=Mira.Seconds[K];
        if(K%3==0){
            if(Left>0)--Left;
            if(!Left){Mira.Oath[K]=0;MiraSay(TEXT("Czas minął. Wróć do początku biegu."));}
        }else if(K%3==1){
            auto P=DzLoot::Spot(K,MiraBook::OathNode(K,1));
            if(FVector::Dist2D(GetActorLocation()-Valley->ValleyOrigin,FVector(P.x,P.y,0))>240.||GetVelocity().Size2D()>5.)Left=6;
            else if(Left>0)--Left;
        }
    }
}
void ASurvivalCharacter::MiraOath(bool Accept){
    using namespace MiraBook;
    int Rank=PickM%10,K=DzHabitat::Order[Rank],L=Inventory->HeroStats().Level();
    const auto& Pact=Pacts[K];
    int& Step=Mira.Oath[K];int& Left=Mira.Seconds[K];
    int Job=FMath::Clamp(Step,1,4);
    const TCHAR* Label=Job==1?Pact.Run:Job==2?Pact.Riddle:Job==3?Pact.Aid:Pact.End;
    GoalM=18;
    TitleM=FString::Printf(TEXT("%s   /   %s   %d–%d   •   %d/4"),Label,*RegionName(K),DzHabitat::Low(K),DzHabitat::High(K),Job);
    if(Step>=5){
        HintM=Step==5?TEXT("Mieszkańcy zapamiętali twoją pomoc."):TEXT("Przyjęto zapłatę. Tej umowy już nie zmienisz.");
        ChoiceM=FString::Printf(TEXT("Sojusze %d/10   •   Szansa na sprzęt w zwykłych zadaniach %d%%"),Mira.Allies(),75+2*Mira.Allies());
        return;
    }
    bool NearSite=MiraNear(18);
    if(Step<4){
        TrackBiome=K;
        TrackNode=OathNode(K,Step);
        NearSite=FVector::Dist2D(GetActorLocation(),MiraDestination())<=240.;
    }
    bool Ready=true;
    if(Step==0){
        HintM=Pact.Story;
        ChoiceM=TEXT("Podejdź do wskazanych pędów i naciśnij V w dzienniku.");
        ActionM=TEXT("Rozpocznij próbę");
        SupplyM=K%3==0?TEXT("Bieg   •   45 sekund na dotarcie do celu i potwierdzenie V"):K%3==1?TEXT("Czuwanie   •   6 sekund bez ruchu"):TEXT("Orientacja   •   ustaw kierunek patrzenia");
        if(Accept&&NearSite){Step=1;Left=K%3==0?45:6;}
        return;
    }
    if(Step==1){
        HintM=Pact.Story;ActionM=TEXT("Zakończ próbę");
        if(K%3==0)ChoiceM=FString::Printf(TEXT("Zostało %d s   •   Biegnij do celu i potwierdź przez G i V."),Left);
        else if(K%3==1){
            Ready=Left==0;ChoiceM=FString::Printf(TEXT("Nie ruszaj się przez %d s. Po odliczaniu naciśnij V."),Left);
        }else{
            float Delta=FRotator::NormalizeAxis(90.f*(K%4)-GetControlRotation().Yaw);
            Ready=FMath::Abs(Delta)<=12.f;
            ChoiceM=Ready?TEXT("Kierunek prawidłowy. Potwierdź przez G i V."):FString::Printf(TEXT("Zamknij G i obróć się %s o %.0f stopni."),Delta>0?TEXT("w prawo"):TEXT("w lewo"),FMath::Abs(Delta));
        }
    }else if(Step==2){
        HintM=Pact.Question;ChoiceM=TEXT("Przy znaku wybierz odpowiedź strzałkami lewo / prawo.");
        SupplyM=FString::Printf(TEXT("%s %s       %s %s"),OathChoice?TEXT(" "):TEXT(">"),Pact.A,OathChoice?TEXT(">"):TEXT(" "),Pact.B);
        ActionM=TEXT("Odpowiedz");
        Ready=OathChoice==Pact.Answer;
    }else if(Step==3){
        HintM=FString(Relief[K])+TEXT(" Zamiast dostawy możesz pokonać dwie miejscowe bestie.");
        ChoiceM=TEXT("Lewo / prawo zmienia sposób pomocy. Wróć do wskazanego znaku.");
        ActionM=OathChoice?TEXT("Zgłoś zwycięstwo"):TEXT("Oddaj zasoby");
        auto& Row=LocalGoods.stock[K];
        Ready=OathChoice?Mira.Defeated[K]>=2:Row[0]>=2&&Row[1]>=2;
        SupplyM=OathChoice?FString::Printf(TEXT("Bestie poz. %d+   %d/2"),Mira.Threshold[K],Mira.Defeated[K]):FString::Printf(TEXT("%s %d/2    %s %d/2"),*GoodsName(K,0),Row[0],*GoodsName(K,1),Row[1]);
    }else{
        HintM=Pact.Fate;ChoiceM=TEXT("Przy stole obok łuku wybierz strzałkami. Decyzja jest ostateczna.");
        SupplyM=OathChoice?FString::Printf(TEXT("Zapłata   •   dodatkowo %d złota od razu"),50+L*5):TEXT("Sojusz   •   na stałe +2 pkt proc. do szansy na sprzęt w zwykłych zadaniach");
        ActionM=OathChoice?TEXT("Weź zapłatę"):TEXT("Zawrzyj sojusz");
    }
    if(!Accept)return;
    if(!NearSite){MiraSay(TEXT("Podejdź do celu."));return;}
    if(!Ready){MiraSay(Step==2?TEXT("Zła odpowiedź. Spróbuj ponownie."):TEXT("Warunek jeszcze niespełniony."));return;}
    if(Step==2)Mira.Threshold[K]=FMath::Clamp(L-3,DzHabitat::Low(K),DzHabitat::High(K)-1);
    if(Step==3&&!OathChoice){LocalGoods.stock[K][0]-=2;LocalGoods.stock[K][1]-=2;}
    int Extra=Step==4&&OathChoice?50+L*5:0;
    Step=Step==4?5+OathChoice:Step+1;
    OathChoice=0;Left=0;
    MiraReward(10+5*Job+Rank,Job==4?3:Job==3?2:1,Label);PickM=Rank;
    if(Extra){Mira.Gold+=Extra;NoteM+=FString::Printf(TEXT("  +%d za umowę"),Extra);}
}
