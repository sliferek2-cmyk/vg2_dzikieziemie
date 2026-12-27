#include "SurvivalCharacter.h"
#include "SurvivalBrood.h"
#include "SurvivalSceneryActor.h"
#include "MiraLayout.h"
#include "Engine/World.h"
#include "MiraRoad.h"
#include "SurvivalClimateDirector.h"
#include "SurvivalEcology.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalArt.h"
#include "SurvivalHUD.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

namespace MiraBook {
struct Quest { const TCHAR *Title,*Hint; int Target; const TCHAR* Verb; int Cost,Qty; };
struct Site {const TCHAR *Name,*Title,*Clue,*Answers[3],*Delivery,*Hint; int Destination,Cost; const TCHAR* Result;};
struct Trip {int Path[3]; const TCHAR *Name,*Treasure,*Story;};
struct Stop {int World,Target;const TCHAR* Verb;};
struct Voyage {const TCHAR* Title;int Needs;const TCHAR* Story;Stop Stops[3];const TCHAR* Result;};
#include "MiraData.inl"
static const TCHAR* MiraTags[]={TEXT("Łuk Miry"),TEXT("Dolina Echa"),TEXT("Grota Korzeni"),TEXT("Grota Słońca"),TEXT("Grota Deszczu"),TEXT(""),TEXT(""),TEXT(""),TEXT(""),TEXT(""),TEXT("Żelazo"),TEXT("Miedź"),TEXT("Glina"),TEXT("Drewno"),TEXT("Nasiona"),TEXT("Owoce"),TEXT("Piasek"),TEXT("Kamień"),TEXT("Warsztat przy łuku")};
static const TCHAR* Name(int R,int G){return G>=5 && G<=9 ? Sites[R][G-5].Name:MiraTags[G];}
static const TCHAR* Product[]={TEXT("Sztabka żelaza"),TEXT("Drut miedziany"),TEXT("Zaprawa"),TEXT("Belka"),TEXT("Siewki"),TEXT("Susz owocowy"),TEXT("Przesiany piasek"),TEXT("Cios kamienny")};
static const ESurvivalItem Raw[]={ESurvivalItem::IronOre,ESurvivalItem::CopperOre,ESurvivalItem::Clay,ESurvivalItem::Wood,ESurvivalItem::None,ESurvivalItem::Food,ESurvivalItem::None,ESurvivalItem::Stone};
static const TCHAR* Quality[]={TEXT("zwykły"),TEXT("dobry"),TEXT("rzadki"),TEXT("relikt")};
static const TCHAR* Sky[]={TEXT("..#.#"),TEXT("...>F"),TEXT(".^.#."),TEXT(".#^.."),TEXT("S.#..")};
static int Limit(int R){return R==1||R==2?4:10;}

static bool Access(const FMiraState& M,int R){
    if(!R) return true;
    if(R<3) return M.Stage[0]==10;
    if(R==3) return M.Stage[1]==4 && M.Stage[2]==4;
    return M.Stage[R-1]==10;
}
static FString Finale(const FMiraState& M,int R){
    if(R==3) return Ash[M.Watch][M.SideDone[R]];
    if(R==4) return Coast[M.Post][M.SideDone[R]];
    if(R==6) return Wind[M.Filter];
    return Endings[R];
}
}
FVector ASurvivalCharacter::MiraPoint(int R,int I) const {
    auto V=MiraLand::Offset(R,I);
    V.Z=MiraLand::Ground(V.X,V.Y);
    return Valley->ValleyOrigin+V;
}
void ASurvivalCharacter::MiraBuild(){

    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(!Cube) return;
    const FColor Colors[]={FColor(255,176,77),FColor(90,200,255),FColor(65,255,170),FColor(255,60,20),FColor(70,130,255),FColor(195,95,255),FColor(255,210,90)};
    for(int R=0;R<7;R++) for(int I=0;I<19;I++){
        if(MiraBuilt && (R||I))continue;
        if(MiraLand::Cave(I)){MiraCave(R,I);continue;}
        if(I>=10){MiraStation(R,I);continue;}
        FVector P=MiraPoint(R,I);
        auto Block=[&](double X,double Y,double Z,double A,double B,double C,const TCHAR* Mat,double Roll=0.){
            auto* Mesh=NewObject<UStaticMeshComponent>(Valley.Get());
            Mesh->SetStaticMesh(Cube); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false); Mesh->SetWorldScale3D(FVector(A,B,C)*.01);
            Mesh->SetWorldLocationAndRotation(P+FVector(X,Y,Z),FRotator(0,0,Roll));
            SurvivalArt::Apply(*Mesh,Mat); Mesh->RegisterComponent();
        };
        if(!I && R==0 && Mira.Prologue<10){
            Block(0,0,3,155,416,28,TEXT("StoneWall"));
            if(Mira.Prologue>=6) for(int D:{-1,1}) Block(0,D*169,38,88,72,78,TEXT("StoneWall"));
            continue;
        }
        if(!I){
            for(int D:{-1,1}){
                Block(0,D*169,138,88,72,365,TEXT("StoneWall"));
                for(int H:{40,259,323}) Block(0,D*169,H,94,83,16,TEXT("Brass"));
                Block(0,D*91,365,82,218,58,TEXT("StoneWall"),D*26);
            }
            Block(0,0,405,96,44,96,TEXT("Brass"));
            auto* Light=NewObject<UPointLightComponent>(Valley.Get());
            Light->SetWorldLocation(P+FVector(-50,0,220)); Light->SetLightColor(Colors[R]); Light->SetIntensity(5500);
            Light->SetCastShadows(false); Light->RegisterComponent();

        }else{
            double H=I<10?340.:112.;
            Block(0,0,H*.4,18,18,H*1.3,TEXT("Timber"));
            Block(0,32,H*.83,12,78,H*.31,I<10?TEXT("Berry"):TEXT("Brass"));
            if(I<10) for(int J=0;J<=I-5;J++) Block(-8,7+J*13,H*.83,6,5,52,TEXT("Brass"));
        }
    }
}
void ASurvivalCharacter::MiraReward(int Points,int Factor,const FString& Outcome){
    using namespace MiraBook;
    Mira.XP+=Points;
    int Earned=Inventory->Training.Advance(Factor==3?5:Factor==2?2:1);
    int L=Inventory->HeroStats().Level(), Coins=Factor*(L+FMath::RandRange(0,L+2)), Roll=FMath::RandRange(0,99);
    FString Drop;
    if(Factor==3 || Roll>=25-2*Mira.Allies()){
        int Slot=Roll<55?0:Roll<70?1:Roll<85?2:3;
        int Q=FMath::RandRange(0,99), Tier=FMath::Max(Factor==3?2:0,Q<55?0:Q<85?1:Q<97?2:3);
        int Value=Slot==0?4+2*L+2*Tier:Slot==1?3+L+2*Tier:FMath::Min(55,5+2*L+4*Tier), Kind=FMath::RandRange(0,Slot?2:3);
        Drop=FString::Printf(TEXT("  |  %s +%d (%s)"),Loot[Slot][Kind],Value,Quality[Tier]);
        if(Value>Mira.Power[Slot] || (Value==Mira.Power[Slot]&&Tier>Mira.Grade[Slot])){
            Coins+=Mira.Power[Slot]; Mira.Power[Slot]=Value; Mira.Item[Slot]=Kind; Mira.Grade[Slot]=Tier;
        }else{Coins+=Value; Drop+=TEXT(" sprzedano");}
    }
    Coins+=Mira.Bounty();
    Mira.Gold+=Coins;
    NoteM=FString::Printf(TEXT("%s  +%d PD bohatera   +%d złota%s"),*Outcome,Earned,Coins,*Drop);
    NoteTimeM=15; PuzzleM=0; PickM=0;
}
#include "MiraBiomes.inl"
#include "MiraTrace.inl"
#include "MiraOath.inl"
#include "MiraDebt.inl"
#include "MiraAsh.inl"
#include "MiraAfter.inl"
#include "MiraGuard.inl"
#include "MiraWorkshop.inl"
void ASurvivalCharacter::MiraAction(bool Accept){
    using namespace MiraBook;
    auto& M=Mira;
    int R=M.World, S=M.Stage[R], B=M.SideDone[R], P=PageM;
    auto Note=[&](FString Msg){NoteM=Msg;NoteTimeM=7;};
    auto Near=[&](int G){return MiraNear(G);};
    auto Move=[&](int Dest){
        FVector Spot=MiraPoint(Dest,0)+FVector(-180,0,180);
        if(!TeleportTo(Spot,FRotator::ZeroRotator)){Note(TEXT("Przejście zatarasowane."));return;}
        M.World=Dest; RaceM=PageM=PickM=PuzzleM=0; KiteM=20;
        Note(Realm[Dest]);
    };
    auto Need=[&](int Cost,int Qty,int Target){
        GoalM=Target;
        if(Qty)return MiraPrepare(Cost-10,Qty,Target,Accept);
        return Accept&&Near(Target);
    };
    auto Choice=[&](int Count){return PickM%Count;};
    GoalM=0; HintM.Reset();ChoiceM.Reset();ActionM.Reset();SupplyM.Reset();RecipeM=-1;BatchM=0;
    TrackBiome=TrackNode=-1;
    if(P==26){MiraGuard(Accept);return;}
    if(P==25){MiraLegacyEnd(Accept);return;}
    if(P==24){MiraAfter(Accept);return;}
    if(P==23){MiraVerdict(Accept);return;}
    if(P==22){MiraAsh(Accept);return;}
    if(P==21){MiraDebt(Accept);return;}
    if(P==20){MiraOath(Accept);return;}
    if(P==19){MiraTrace(Accept);return;}
    if(P==18){MiraContract(Accept);return;}
    if(P==17){
        int K=Choice(8);
        RecipeM=K;
        TitleM=FString::Printf(TEXT("Receptura %d/8    %s"),K+1,Product[K]);
        HintM=TEXT("T zmienia recepturę. Zbieraj przy proporcach lub przynieś materiały z plecaka. W warsztacie jeden surowiec daje jeden wyrób do zadań.");
        bool Ready=MiraRaw(K)>0;
        GoalM=Ready?18:K+10;
        BatchM=Ready?1:0;
        ActionM=Ready?TEXT("Wykonaj 1 szt."):TEXT("Zbierz 1 szt.");
        ChoiceM=FString::Printf(TEXT("1 × %s   >   1 × %s"),MiraTags[K+10],Product[K]);
        if(Accept){if(Ready) MiraCraft(K,1);else MiraGather(K);}
        return;
    }
    if(!P && !R && M.Prologue<13){
        // Three scrolls, seven loads of materials and three construction steps.
        static const int Place[]={2,13,17,12,16,0,3,17,10,0,4,11,10};
        static const int Qty[]={0,4,3,3,4,0,0,4,3,0,0,3,2};
        int I=M.Prologue;
        int G=Place[I]; GoalM=G;
        TitleM=I<6?TEXT("Prolog   /   Fundament"):I<10?TEXT("Prolog   /   Łuk"):TEXT("Prolog   /   Pieczęć");
        HintM=I<6?TEXT("W ziemię pod bramą wbij cztery belki. Zwiąż kamień gliną i zasyp szczeliny piaskiem."):I<10?TEXT("Wznieś kamienne filary. Żelazne klamry utrzymają ciężar zwornika."):TEXT("Zamknij obwód miedzią. Gdy znaki rozbłysną, droga do doliny znów stanie otworem.");
        if(Qty[I]){
            ActionM=TEXT("Przekaż do budowy");
            if(MiraPrepare(G-10,Qty[I],0,Accept)){
                ++M.Prologue;MiraSay(FString::Printf(TEXT("Złożono przy łuku   %s × %d"),Product[G-10],Qty[I]));
            }
        }else{
            ActionM=G?TEXT("Zabierz zwój"):TEXT("Zbuduj część bramy");
            if(G)ChoiceM=TEXT("Wejdź między podpory. Podejdź do pulpitu w głębi groty.");
            if(Accept&&Near(G)){
                ++M.Prologue;
                if(!G)MiraBuild();
                else{
                    FName Mark(*FString::Printf(TEXT("MiraScroll%d"),G));
                    for(auto* Part:Valley->GetComponentsByTag(UStaticMeshComponent::StaticClass(),Mark))
                        CastChecked<UStaticMeshComponent>(Part)->SetVisibility(false);
                }
                MiraSay(G?FString::Printf(TEXT("Zdobyto zwój   %s"),*TitleM):FString(TEXT("Zbudowano część bramy.")));
            }
        }
        return;
    }
    if(!P && !R && M.Prologue==13){
        TitleM=TEXT("Prolog   /   Pierwsze przejście");HintM=TEXT("Zamocuj pieczęć. Za łukiem czeka Dolina Echa.");
        ActionM=TEXT("Otwórz łuk");
        if(Accept&&Near(0)){
            ++M.Prologue;
            TeleportTo(MiraPoint(0,1)+FVector(-180,0,180),FRotator::ZeroRotator);
            Note(TEXT("Z drugiej strony słychać kroki."));
        }
        return;
    }
    if(P<=1){
        bool Extra=P==1;
        if(Extra?B>=(R==6?0:R==3||R==4?3:1):S==Limit(R)){
            TitleM=Extra?TEXT("Brak dalszych listów"):TEXT("Pieczęć zdobyta");
            HintM=Extra?TEXT("Sprawdź zlecenia pięciu osad i szlaki posłańców."):Finale(M,R);
            if(!R && !Extra) HintM=TEXT("Łuk otwarty. Odzyskaj pieczęcie Morza Soli i Lasu Odwróconych Gwiazd. Potem szukaj Janka na Popielisku.");
            ActionM=TEXT("Pokaż przejścia"); if(Accept){PageM=9;PickM=0;}return;
        }
        const Quest& Q=Extra?Side[R][B]:R==4&&M.Watch?Watch[S]:Main[R][S];
        TitleM=FString::Printf(TEXT("%s %d   /   %s"),Extra?TEXT("List"):TEXT("Etap"),1+(Extra?B:S),Q.Title);
        HintM=Q.Hint;ActionM=Q.Verb;
        bool Do=Need(Q.Cost,Q.Qty,Q.Target);
        if(!Extra){
            if((R==0&&S==9)||((R==3||R==5)&&S==8)){
                const TCHAR* Keys[][3]={{TEXT("Słońce"),TEXT("Korzeń"),TEXT("Deszcz")},{TEXT("I"),TEXT("II"),TEXT("III")},{TEXT("M"),TEXT("D"),TEXT("O")}};
                const int Codes[][3]={{1,0,2},{2,1,0},{1,2,0}};
                int A=R==0?0:R==3?1:2;
                ChoiceM=FString::Printf(TEXT("%d / 3    <  %s  >"),PuzzleM+1,Keys[A][Choice(3)]);
                if(!Do) return;
                if(Choice(3)!=Codes[A][PuzzleM]){PuzzleM=0;Note(TEXT("Cisza. Spróbuj od początku."));return;}
                if(++PuzzleM<3){Note(TEXT("Kamień drży."));return;}
            }else if(R==4&&S==8){
                int Bits=PuzzleM^(M.Watch?4:3), Target=M.Watch?3:4;
                auto Pattern=[](int V){return FString::Printf(TEXT("%c %c %c"),V&1?'/':'\\',V&2?'/':'\\',V&4?'/':'\\');};
                ChoiceM=FString::Printf(TEXT("A B C    %s      wzór    %s       < %c >"),*Pattern(Bits),*Pattern(Target),'A'+Choice(3));
                if(!Do) return;
                PuzzleM^=1<<Choice(3);if((Bits^(1<<Choice(3)))!=Target) return;
            }else if(R==6&&S==8){
                const TCHAR* Dir[]={TEXT("Północ"),TEXT("Wschód"),TEXT("Południe"),TEXT("Zachód")};
                ChoiceM=Dir[Choice(4)];
                if(!Do) return;
                int X=KiteM%5,Y=KiteM/5;
                X+=(Choice(4)==1)-(Choice(4)==3);Y+=(Choice(4)==2)-(Choice(4)==0);
                if(X>=0&&X<5&&Y>=0&&Y<5){
                    if(Sky[Y][X]=='^') --Y; else if(Sky[Y][X]=='>') ++X;
                }
                if(X<0||X>=5||Y<0||Y>=5||Sky[Y][X]=='#'){KiteM=20;Note(TEXT("Linka pęka. Wera podaje ci ostatni kłębek."));return;}
                KiteM=5*Y+X;if(KiteM!=9)return;
            }else if((R==3||R==4)&&S==9){
                ChoiceM=R==3?(Choice(2)?TEXT("Warta"):TEXT("Deszcz")):(Choice(2)?TEXT("Poczta"):TEXT("Przystań"));
                if(!Do)return;
                if(R==3){M.Watch=Choice(2);if(!M.Watch)M.Rain=180;}
                else M.Post=Choice(2);
            }
        }
        if(!Do) return;
        if(Extra) ++M.SideDone[R]; else ++M.Stage[R];
        bool Last=!Extra&&M.Stage[R]==Limit(R);
        MiraReward(Extra?15:5,Extra?1:Last?3:2,Q.Title);
    }else if(P<7){
        int I=P-2;const auto& SiteInfo=Sites[R][I];int& Step=M.Local[R*5+I];
        TitleM=SiteInfo.Name;TitleM+=TEXT("   /   ");TitleM+=Step?SiteInfo.Delivery:SiteInfo.Title;
        GoalM=I+5;
        if(Step==2){HintM=SiteInfo.Result;return;}
        if(!Step&&!M.Accepted[R*5+I]){
            HintM=FString::Printf(TEXT("Podejdź do czerwonej chorągwi i odbierz zlecenie. Po rozwiązaniu zagadki czeka dostawa   %s."),SiteInfo.Delivery);
            ActionM=TEXT("Przyjmij zlecenie");
            if(Accept&&Near(GoalM)){M.Accepted[R*5+I]=1;MiraSay(TEXT("Zlecenie wpisane do dziennika."));}
            return;
        }
        HintM=Step?SiteInfo.Hint:SiteInfo.Clue;
        if(!Step){
            int A=(Choice(3)+R*2+I+1)%3;ChoiceM=SiteInfo.Answers[A];ActionM=TEXT("Odpowiedz");
            if(!Accept||!Near(GoalM))return;
            if(A){Note(TEXT("Zły trop. Przeczytaj wskazówkę."));return;}
        }else{
            ActionM=TEXT("Przekaż zapasy");
            if(!Need(SiteInfo.Cost,2,SiteInfo.Destination))return;
        }
        ++Step;MiraReward(15,1,Step==1?SiteInfo.Title:SiteInfo.Result);
    }else if(P==7){
        const auto& Run=Trips[R];TitleM=Run.Name;
        HintM=FString::Printf(TEXT("Trzy punkty bez przejścia przez portal. Czas %.1f s   Rekord %.1f s"),RaceM?RaceTimeM:0.,M.Race[R]/1000.);
        GoalM=5+Run.Path[RaceM];ActionM=RaceM?TEXT("Potwierdź punkt"):TEXT("Start");
        if(!Accept||!Near(GoalM))return;
        if(!RaceM) RaceTimeM=0;
        if(++RaceM==3){
            RaceM=0;int TimeMs=FMath::Clamp(int(RaceTimeM*1000),1,200000000);
            if(!M.Race[R]) MiraReward(25,1,TitleM);else Note(TEXT("Meta"));
            if(!M.Race[R]||TimeMs<M.Race[R]) M.Race[R]=TimeMs;
        }
    }else if(P==8){
        TitleM=Trips[R].Treasure;HintM=Trips[R].Story;GoalM=5+(R*3+2)%5;
        if(M.Cache[R]){ActionM=TEXT("Odnaleziono");return;}
        ActionM=TEXT("Przeszukaj skrytkę");
        if(Accept&&Near(GoalM)){M.Cache[R]=1;MiraReward(20,1,TitleM);}
    }else if(P==9){
        TitleM=TEXT("Drogi przez łuk");int Dest=Choice(7);
        ChoiceM=Realm[Dest];HintM=TEXT("Osada 10/10 otwiera Morze Soli i Las. Obie pieczęcie otwierają Popielisko. Kolejne przejścia wymagają finału poprzedniej krainy.");
        if(!Access(M,Dest)){ActionM=TEXT("Zamknięte");return;}
        if(R==4&&M.Post&&!Dest) for(int I=2;I<=4;I++) if(Near(I)) GoalM=I;
        ActionM=TEXT("Przejdź");if(Accept&&Near(GoalM))Move(Dest);
    }else if(P<16){
        int I=P-10;const auto& V=Routes[I];int& Step=M.Route[I];
        TitleM=V.Title;HintM=V.Story;
        if(Step==3){HintM=V.Result;return;}
        if(!Access(M,V.Needs)){ChoiceM=FString(TEXT("Najpierw odblokuj "))+Realm[V.Needs];return;}
        // Every second stop needs a regional provision or the local hunters' trust.
        constexpr int CargoRegion[]={4,5,6,0,1,7};
        constexpr int CargoType[]={1,0,1,1,0,0};
        const int K=CargoRegion[I],Kind=CargoType[I];
        bool Pay=Step==1&&M.Contract[K]!=2;
        if(Pay){
            SupplyM=FString::Printf(TEXT("%s   poz. %d–%d   /   %s   %d/1"),*RegionName(K),DzHabitat::Low(K),DzHabitat::High(K),*GoodsName(K,Kind),LocalGoods.stock[K][Kind]);
            if(!LocalGoods.stock[K][Kind]){
                TrackBiome=K;TrackNode=Kind;
                for(int N=Kind;N<8;N+=2)if(LocalGoods.wait[K][N]<LocalGoods.wait[K][TrackNode])TrackNode=N;
                ChoiceM=TEXT("U   Zbierz przy złotych pędach lub ukończ łowy w tym biomie.");
                ActionM=TEXT("Zbierz w pobliżu");
                if(Accept)GatherLocal();
                return;
            }
        }
        const auto& Leg=V.Stops[Step];
        ChoiceM=FString::Printf(TEXT("%d / 3    %s   •   %s"),Step+1,Realm[Leg.World],Leg.Verb);
        if(Leg.World!=R){ActionM=TEXT("Przejdź do celu");if(Accept&&Near(0)&&Access(M,Leg.World))Move(Leg.World);return;}
        GoalM=Leg.Target;ActionM=Leg.Verb;
        if(Accept&&Near(GoalM)){if(Pay)--LocalGoods.stock[K][Kind];if(++Step==3)MiraReward(40,2,V.Result);else Note(Leg.Verb);}
    }else{
        TitleM=TEXT("Rynsztunek wyprawy");
        int I=Choice(5);
        HintM=TEXT("Silniejszy przedmiot zakładasz automatycznie. Słabszy sprzedajesz. Broń zwiększa łowy, plecak mieści racje, pas ogranicza głód, maska zatrzymuje pył.");
        ActionM=I==0?TEXT("Poluj"):I==1?FString::Printf(TEXT("Kup rację   •   Koszt %d"),M.FoodPrice()):I==2?TEXT("Zjedz rację"):I==3?TEXT("Zużyj jedyny filtr Wery"):TEXT("Przenieś do 10 złota do plecaka");
        GoalM=I?0:15;
        ChoiceM=FString::Printf(TEXT("Racje %d / %d    Łowy za %d s    Filtr %s"),M.Stock[5],2+M.Power[1],M.Hunt,M.Filter?TEXT("zużyty"):TEXT("dla schronu"));
        if(!Accept)return;
        if(I==4){
            int Taken=M.Gold?Inventory->AddItem(ESurvivalItem::Gold,FMath::Min(M.Gold,10)):0;
            M.Gold-=Taken;
            Note(Taken?FString::Printf(TEXT("Przeniesiono %d złota."),Taken):FString(TEXT("Brak miejsca albo sakwa jest pusta.")));
            return;
        }
        if(!I){
            if(!Near(15)||M.Hunt||!M.Power[0]){Note(TEXT("Potrzebujesz broni, świeżego tropu i miejsca przy owocach."));return;}
            if(M.Stock[5]>=2+M.Power[1]){Note(TEXT("Pełny plecak."));return;}
            auto& V=Vitals->Vitals;
            V.Hunger=FMath::Max(0.f,V.Hunger-2);V.Thirst=FMath::Max(0.f,V.Thirst-2);
            M.Stock[5]=FMath::Min(2+M.Power[1],M.Stock[5]+1+M.Power[0]/5);M.Hunt=90;Note(TEXT("Mięso podzielone na racje."));
        }else if(I==1 && Near(0)&&M.Gold>=M.FoodPrice()&&M.Stock[5]<2+M.Power[1]){M.Gold-=M.FoodPrice();++M.Stock[5];Note(TEXT("Kupiono rację."));}
        else if(I==2&&M.Stock[5]){--M.Stock[5];Vitals->Consume(32,26);Note(TEXT("Posiłek i łyk wody."));}
        else if(I==3&&R==6&&!M.Filter&&S<10){M.Filter=1;M.Shield=90;Note(TEXT("90 sekund oddechu. Do pompy nie został żaden filtr."));}
        else Note(TEXT("Teraz nie możesz tego zrobić."));
    }
}

void ASurvivalCharacter::MiraTick(float Dt){
    auto* PC=Cast<APlayerController>(GetController());if(!PC||!Vitals)return;
    if(!MiraBuilt){MiraBuild();MiraBuilt=true;}
    MiraMigration(Dt);
    auto& M=Mira;
    NoteTimeM-=Dt; RaceTimeM+=Dt;
    ClockM+=Dt;
    while(ClockM>=1){
        ClockM-=1;MiraOathSecond();MiraDebtSecond();M.Time=(M.Time+1)%90;
        for(int N=0;N<56;++N) if(M.Regrow[N]>0 && --M.Regrow[N]==0){
            M.Harvested[N]=0;MiraUpdatePile(N);
        }
        if(M.Hunt)--M.Hunt;
        if(M.Rain){--M.Rain;Vitals->Consume(0,.3f);}
        if(M.Power[2])Vitals->Consume(FMath::Min(.045f,M.Power[2]*.002f),0);
        bool Danger=M.World==6&&M.Time>=50&&!M.Shield;
        if(Danger)for(int G:{0,1,2,3,4,5,7,9}) if(FVector::Dist2D(GetActorLocation(),MiraPoint(6,G))<530.)Danger=false;
        if(M.Shield)--M.Shield;
        M.Dust=FMath::Max(0,M.Dust+(Danger?FMath::Max(7,(M.Stage[6]==10?14:35)-M.Power[3]):-55));
        if(M.Dust>=1000){
            M.Dust=0;RaceM=0;
            TeleportTo(MiraPoint(6,0)+FVector(-180,0,180),FRotator::ZeroRotator);
            auto& V=Vitals->Vitals;V.Hunger=FMath::Max(0.f,V.Hunger-20);V.Thirst=FMath::Max(0.f,V.Thirst-25);
            NoteM=TEXT("Wera wyciąga cię z pyłu. Głód -20, woda -25.");NoteTimeM=10;
        }
    }
    if(HeroSheetOpen||bTownPanel||bInventoryOpen||bJournalOpen||bBuildMode||bClimbing||MenuVisible||Atlas||RidingDemo){MiraOpen=false;return;}
    auto Key=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(Key(EKeys::G)) MiraOpen=!MiraOpen;
    if(MiraOpen){
        int D=int(Key(EKeys::PageDown))-int(Key(EKeys::PageUp));
        if(D){PageM=(PageM+27+D)%27;HuntTab=0;GuardTab=0;OathChoice=0;PickM=PageM>=18?MiraBook::BestRegion(Inventory->HeroStats().Level()):0;}
        if(Key(EKeys::T)&&PageM!=23&&PageM!=25){PickM=(PickM+1)%840;OathChoice=0;}
        if(PageM==18)HuntTab=(HuntTab+3+int(Key(EKeys::Right))-int(Key(EKeys::Left)))%3;
        if(PageM==26)GuardTab=(GuardTab+20+int(Key(EKeys::Right))-int(Key(EKeys::Left)))%20;
        else if(PageM>=20&&(Key(EKeys::Left)||Key(EKeys::Right)))OathChoice=1-OathChoice;
        if(PageM==26&&(GuardTab==1||GuardTab==7)&&(Key(EKeys::Left)||Key(EKeys::Right)))GuardPick=0;
        if(PageM==26&&GuardTab==7)GuardPick=(GuardPick+31+int(Key(EKeys::Down))-int(Key(EKeys::Up)))%31;
        if(PageM==26&&GuardTab==1)GuardPick=(GuardPick+4+int(Key(EKeys::Down))-int(Key(EKeys::Up)))%4;
        if(PageM==26&&GuardTab>=16)GuardPick=(GuardPick+3+int(Key(EKeys::Down))-int(Key(EKeys::Up)))%3;
        if(Key(EKeys::V)) MiraAction(true);
    }
    MiraAction(false);
    PromptM.Reset();
    if(TrackBiome>=0){
        if(PageM>=19||(PageM==18&&HuntTab)){PromptM=ChoiceM;return;}
        PromptM=TrackNode>=0?TEXT("U   Zbieraj przy złotych pędach"):FString::Printf(TEXT("Bestie poz. %d+    %d/%d"),M.MinEnemy[TrackBiome],M.Trophies[TrackBiome],M.Required[TrackBiome]);
        return;
    }
    if(BatchM==-1&&MiraNear(GoalM)){
        PromptM=FString(TEXT("E   "))+ActionM;
    }else if(MiraNear(18)){
        PromptM=RecipeM>=0&&BatchM>0?FString::Printf(TEXT("E   Wykonaj   %s × %d"),MiraBook::Product[RecipeM],BatchM):TEXT("E   Warsztat   /   pokaż receptury");
    }else if(MiraLand::Cave(GoalM)&&MiraNear(GoalM)&&PageM<=1&&!ActionM.IsEmpty()){
        PromptM=FString(TEXT("E   "))+ActionM;
    }else{
        for(int K=0;K<8;K++)if(MiraNear(10+K)){
            int N=8*M.World+K;
            PromptM=M.Harvested[N]<8?FString::Printf(TEXT("E   Zbierz   %s    %d/8"),MiraBook::MiraTags[10+K],8-M.Harvested[N]):
                FString::Printf(TEXT("Odnowa za %d s"),M.Regrow[N]);break;
        }
    }
    if(PromptM.IsEmpty())for(int I=0;I<5;I++)if(MiraNear(I+5)&&!M.Accepted[5*M.World+I]&&!M.Local[5*M.World+I]){
        PromptM=FString(TEXT("E   Przyjmij   /   "))+MiraBook::Sites[M.World][I].Title;break;
    }
    if(PromptM.IsEmpty()&&MiraNear(GoalM)&&!ActionM.IsEmpty())
        PromptM=FString(TEXT("G  /  V    "))+ActionM;
}
void ASurvivalHUD::DrawMira(const ASurvivalCharacter& C){
    using namespace MiraBook;
    const auto& M=C.Mira; int R=M.World,P=C.PageM;
    float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(W/1100.f,H/760.f);
    float X=W*.5f-440*S,Y=H*.5f-284*S;
    FLinearColor Ink(.009,.018,.018,.98),Gold(.98,.65,.22),Paper(.93,.87,.70),Mint(.44,.84,.71);
    auto Box=[&](float A,float B,float L,float D,FLinearColor Color){DrawRect(Color,X+A*S,Y+B*S,L*S,D*S);};
    auto Line=[&](FString Msg,float A,float B,float Scale,FLinearColor Color,float Max=810){
        float TW=0,TH=0;GetTextSize(Msg,TW,TH,nullptr,1);
        DrawText(Msg,Color,X+A*S,Y+B*S,nullptr,S*FMath::Min(Scale,Max/FMath::Max(1.f,TW)));
    };
    auto Wrap=[&](FString Msg,int B,int Limit,FLinearColor Color){
        while(Msg.Len()>Limit){
            int J=Limit;while(J>0&&Msg[J]!=' ')--J;if(!J)J=Limit;
            Line(Msg.Left(J),30,B,1.22f,Color);Msg=Msg.Mid(J).TrimStart(); B+=23;
        }
        Line(Msg,30,B,1.22f,Color);
    };
    FVector D=C.MiraDestination()-C.GetActorLocation();
    bool Mouth=false;
    if(MiraLand::Cave(C.GoalM)&&!C.MiraNear(C.GoalM)){
        auto Axis=MiraLand::Forward(C.GoalM);
        if(D.Dot(Axis)>830 || D.Dot(Axis)<-180 || FMath::Abs(D.X*Axis.Y-D.Y*Axis.X)>245){
            D-=Axis*905; Mouth=true;
        }
    }
    double Angle=FRotator::NormalizeAxis(D.Rotation().Yaw-C.GetControlRotation().Yaw);
    FString Guide=FString::Printf(TEXT("%s   %.0f m   %s"),C.TrackBiome>=0?*RegionName(C.TrackBiome):Name(R,C.GoalM),D.Size2D()/100.,(C.TrackBiome>=0?D.Size2D()<240.:C.MiraNear(C.GoalM))?TEXT("na miejscu"):FMath::Abs(Angle)<12?TEXT("prosto"):FMath::Abs(Angle)>160?TEXT("za tobą"):Angle>0?TEXT("w prawo"):TEXT("w lewo"));
    if(Mouth)Guide=FString(TEXT("Wejście   /   "))+Guide;
    FString Air=R==6?FString::Printf(TEXT("    Pył %d%%    %s %d s   Filtr %d s"),M.Dust/10,M.Time<50?TEXT("Burza za"):TEXT("Burza"),M.Time<50?50-M.Time:90-M.Time,M.Shield):FString();
    if(M.Dust>0) DrawRect(FLinearColor(.44,.21,.08,M.Dust*.00034f),0,0,W,H);
    if(!C.MiraOpen){
        X=W*.5f-215*S;Y=68;
        for(int K=0;K<10;++K){
            const auto& Watch=M.Convoy[K].Post;
            const int Hurt=Watch.Patient();
            const int Bleed=M.Convoy[K].Medic.Body.Bleed*(M.Convoy[K].Medic.OnLitter()?2:1);
            if(Bleed){
                Box(0,92,430,30,Ink);
                Line(FString::Printf(TEXT("%s   •   Medyk   •   Noś / Ochrona 27   •   %d s"),*RegionName(K),(Bleed+999)/1000),9,96,1.14f,Gold,410);
            }
            const auto& Store=M.Convoy[K].Pharmacy;
            if(Store.Trail.Body.Bleed){
                Box(0,184,430,29,Ink);
                Line(FString::Printf(TEXT("%s   •   Zielarz   •   Na ratunek 27   •   %d s"),*RegionName(K),Store.Trail.Seconds(M.Convoy[K].Medic.Load==6)),9,188,1.08f,Gold,410);
            }
            else if(Store.Trail.Phase&&C.PageM==26&&C.TrackBiome==K&&C.GuardTab==7){
                const auto& Trip=Store.Trail;
                const TCHAR* Status=Trip.Phase==4?TEXT("Odwołano. Powrót do lecznicy"):
                    Trip.Halt==1?TEXT("Bestia w pobliżu! Oczyść drogę"):Trip.Halt==2?TEXT("Podejdź do zielarza na 9 m"):
                    Trip.Phase==1?TEXT("Osłaniaj zielarza"):Trip.Phase==2?TEXT("Chroń zielarza przy zbiorze"):TEXT("Odprowadź zielarza do lecznicy");
                Box(0,184,430,29,Ink);Line(Status,9,188,1.08f,Mint,410);
            }
            if(M.Convoy[K].Clinic&&!Store.Available()&&(Store.Trail.Body.Bleed||Bleed||Hurt>=0||M.Convoy[K].Urgent()>=0)&&C.Valley.IsValid()){
                const auto Clinic=MiraRoad::At(K,MiraRoad::Infirmary.X,MiraRoad::Infirmary.Y);
                if(FVector::Dist2D(C.GetActorLocation()-C.Valley->ValleyOrigin,FVector(Clinic.X,Clinic.Y,Clinic.Z))<4800.){
                    Box(0,154,430,29,Ink);
                    Line(Store.Hired&&!Store.Trail.Phase?FString::Printf(TEXT("Brak leków   •   Mikstura za %d s   •   Magazyn str. 27"),Store.SecondsLeft()):
                        FString(TEXT("Brak leków   •   Uzupełnij magazyn lecznicy na str. 27")),9,158,1.1f,Gold,410);
                }
            }
            if((!Watch.Active()&&Hurt<0)||!C.Valley.IsValid())continue;
            const auto Base=Store.Plot.Siege?MiraRoad::At(K,Store.Plot.Gate().X,Store.Plot.Gate().Y):MiraRoad::Goal(K,M.After[K].Step);
            const double Gap=FVector::Dist2D(C.GetActorLocation()-C.Valley->ValleyOrigin,FVector(Base.X,Base.Y,Base.Z));
            if(Gap>4800.)continue;
            if(Hurt>=0){
                Box(0,61,430,30,Ink);
                Line(FString::Printf(TEXT("%s   •   %s   •   Ratunek str. 27   •   %d s"),*RegionName(K),
                    Hurt==2?TEXT("Łucznik"):Hurt?TEXT("Włócznik II"):TEXT("Włócznik I"),(((Watch.Evac==Hurt||M.Convoy[K].Medic.Load==Hurt+3)?2:1)*Watch.Crew[Hurt].Bleed+999)/1000),9,65,1.14f,Gold,410);
            }
            if(!Watch.Active()||Gap>(Store.Plot.Siege?4000.:2500.))continue;
            if(Store.Plot.Siege){
                const auto& Beds=Store.Plot;
                Box(0,0,430,60,Ink);
                Line(FString::Printf(TEXT("Obrona ogrodu   •   %s   •   %.0f m"),*RegionName(K),Gap/100.),9,5,1.12f,Gold,410);
                Line(Watch.Warning?FString::Printf(TEXT("Atak za %d s"),(Watch.Warning+999)/1000):
                    (Beds.LurePhase==1||Beds.LurePhase==2)?FString::Printf(TEXT("%s   •   %d s"),Beds.LurePhase==1?TEXT("Bestia biegnie do atrapy"):TEXT("Bestia podąża do pułapki"),(6999-Beds.LureMs)/1000):
                    Beds.SideStep==4?FString::Printf(TEXT("Przerwij niszczenie pułapki!   •   %d%%"),Beds.BreakMs/15):
                    FString::Printf(TEXT("Pułapka %d s   •   Płot %d%%   •   Grządki %d%%"),(Beds.DelayMs+999)/1000,100*FMath::Max(0,Beds.Fence)/Beds.FenceMax(),100-100*Beds.Damage/Beds.Durability()),9,30,1.1f,Paper,410);
                Box(0,57,430.f*(Beds.Durability()-Beds.Damage)/Beds.Durability(),3,Mint);
                return;
            }
            Box(0,0,430,60,Ink);
            Line(FString::Printf(TEXT("Nocna warta   •   %s   •   Fala %d/2"),*RegionName(K),Watch.Repelled+1),9,5,1.12f,Gold,410);
            const FString Alert=Watch.Warning?FString::Printf(TEXT("Atak za %d s"),(Watch.Warning+999)/1000):
                Gap>1200.?TEXT("Wróć pod dom"):TEXT("Broń wejścia");
            Line(FString::Printf(TEXT("%s   •   Wytrzymałość %d/%d s"),*Alert,(Watch.Strength+999)/1000,Watch.Capacity()/1000),9,30,1.1f,Paper,410);
            Box(0,57,430.f*Watch.Strength/Watch.Capacity(),3,Mint);
            if((Watch.Evac>=0||M.Convoy[K].Medic.Evacuating||M.Convoy[K].Pharmacy.Trail.Hero)&&C.PageM==26&&C.GuardTab==1&&C.TrackBiome==K&&M.Convoy[K].Clinic){
                Box(0,123,430,29,Ink);
                Line(FString(TEXT("Lecznica   •   "))+Guide,9,128,1.1f,Mint,410);
            }
            return;
        }
        Box(0,0,430,29,Ink);Line(FString(TEXT("G   Listy Miry    /    "))+Guide+Air,9,5,1.12f,Gold,410);
        if(!C.PromptM.IsEmpty()){
            Box(0,30,430,29,Ink);Line(C.PromptM,9,35,1.14f,Mint,410);
        }else if(!C.SupplyM.IsEmpty()){
            Box(0,30,430,29,Ink);Line(C.SupplyM,9,35,1.08f,Paper,410);
        }
        return;
    }
    Box(0,0,880,568,Ink); Box(0,0,880,4,Gold);
    Line(FString(TEXT("LISTY MIRY    /    "))+Realm[R],30,19,1.65f,Gold,500);
    Line(FString::Printf(TEXT("Poz. %d      %d PD      %d złota"),C.Inventory->HeroStats().Level(),C.Inventory->HeroStats().Total(),M.Gold),575,23,1.23f,Paper,280);
    int Total=0,Extras=M.Completed()+M.DebtCount()+M.AshCount()+M.AfterCount()+M.GuardCount()+M.VowsDone()+M.RestoredCount()+M.DefendedCount()+M.RecruitmentCount()+M.RescueCount()+M.GuardRevengeCount()+M.MedicCount()+M.ProtectionCount()+M.VigilCount()+M.DeliveryCount()+M.HerbalistCount()+M.HerbEscortCount()+M.HerbRescueCount()+M.HerbVengeanceCount()+M.GardenCount()+M.GardenRaidCount()+M.SecurityCount()+M.UpgradeCount()+M.WorkshopCount()+M.MaskCount()+M.LureCount()+M.TrickCount()+M.ConfusionCount();
    for(int I=0;I<7;I++){Total+=M.Stage[I];Extras+=M.SideDone[I]+M.Cache[I]+int(M.Race[I]>0);}
    for(int I:M.Local)Extras+=I;
    for(int I:M.Trace)Extras+=int(I>=4)+int(I>=6)+int(I>=8);
    for(int I:M.Route)Extras+=int(I==3);
    int Hunts=M.GreatCount();for(int Done:M.Contract)Hunts+=int(Done==2);
    Line(FString::Printf(TEXT("Główne %d/58     Poboczne %d/522    Łowy %d/30    Pieczęć %d/%d%s"),Total,Extras,Hunts,M.Stage[R],Limit(R),*Air),30,60,1.12f,Mint);
    const TCHAR* Category=P==0?TEXT("Fabuła"):P==1?TEXT("Listy"):P<7?TEXT("Osady"):P==7?TEXT("Bieg"):P==8?TEXT("Skrytka"):P==9?TEXT("Portal"):P<16?TEXT("Wyprawy"):P==16?TEXT("Sprzęt"):P==17?TEXT("Warsztat"):P==18?TEXT("Łowy"):P==19?TEXT("Ślady"):P==20?TEXT("Przysięgi"):P==21?TEXT("Długi zmarłych"):P==22?TEXT("Księga popiołu"):P==23?TEXT("Wyrok"):P==24?TEXT("Cena wyroku"):P==25?TEXT("Epilog"):TEXT("Eskorta i obrona");
    Line(FString::Printf(TEXT("%02d / 27    %s    •    %s"),P+1,Category,*C.TitleM),30,99,1.42f,Paper);
    Wrap(C.HintM,141,91,Paper);
    if(P==0&&R==6&&M.Stage[R]==8){
        for(int I=0;I<25;I++)Line(FString::Chr(I==C.KiteM?'@':Sky[I/5][I%5]),605+(I%5)*30,215+I/5*22,1.32f,I==C.KiteM?Gold:Mint);
    }
    if(P==16)for(int I=0;I<4;I++){
        FString Gear=M.Power[I]?FString::Printf(TEXT("%s +%d (%s)"),Loot[I][M.Item[I]],M.Power[I],Quality[M.Grade[I]]):TEXT("—");
        Line(Gear,30+410*(I%2),225+32*(I/2),1.18f,Mint,390);
    }
    if(P==17){
        for(int I=0;I<8;I++){
            float L=30+(I/4)*412,B=199+(I%4)*23;
            if(C.RecipeM==I)Box(L-3,B-1,398,21,FLinearColor(.14,.08,.031));
            Line(FString::Printf(TEXT("%s %d   >   %s %d"),MiraTags[10+I],C.MiraRaw(I),Product[I],M.Made[I]),L,B,1.08f,C.RecipeM==I?Gold:Mint,389);
        }
    }
    if(!C.SupplyM.IsEmpty()){
        Box(30,242,815,37,FLinearColor(.046,.068,.053));
        Line(C.SupplyM,42,249,1.28f,Mint);
    }
    Line(C.ChoiceM,30,299,1.23f,Gold,P==0&&R==6?520:810);
    Box(30,338,820,1,FLinearColor(.23,.2,.11));
    Line(Guide,30,355,1.32f,Mint,400);
    Line(C.ActionM.IsEmpty()?FString():FString(TEXT("V    "))+C.ActionM,455,355,1.32f,Gold,390);
    if(C.NoteTimeM>0)Wrap(C.NoteM,401,92,Gold);
    if(P==18){
        Line(TEXT("← →   Patrole / Alfa / Boss       T   Biom       V   Przyjmij lub odbierz nagrodę"),30,487,1.14f,Mint);
        Line(TEXT("PgUp / PgDn   Strony       G   Zamknij       F5   Zapis"),30,526,1.14f,Paper);
        return;
    }
    if(P>=20){
        Line(P==26&&C.GuardTab==7?(C.GuardPick>=26?TEXT("↑ ↓  Zapach / Wygląd / Dezorientacja / Trop / Na ratunek     T  Biom     V  Potwierdź"):C.GuardPick>=22?TEXT("↑ ↓  Przynęta / Atrapa / Wabienie / Podstęp / Zapach / Wygląd / Dezorientacja"):C.GuardPick>=17?TEXT("↑ ↓  Kolce / Sidła / Ogień / Produkcja / Maskowanie / Przynęta / Atrapa / Wabienie"):C.GuardPick>=13?TEXT("↑ ↓  Ogrodzenie / Pułapki / Zabezpieczenie / Umocnienia / Zatrute kolce …"):C.GuardPick>=9?TEXT("↑ ↓  Obrona / Odbudowa / Warta I / II / Ogrodzenie / Pułapki / Zabezpieczenie"):C.GuardPick>=5?TEXT("↑ ↓  Straż I / II / Ogród / Uprawa / Obrona ogrodu / Odbudowa ogrodu / Warta I / II"):TEXT("↑ ↓  Rozbudowa / Zaopatrzenie / Zielarz / Magazyn / Wyprawa / Straż … Ogród / Uprawa")):P==26&&C.GuardTab==1?TEXT("Noś   •   ↑ ↓  Medyk / Strażnik / Mieszkaniec / Zielarz    T  Biom    V  Podnieś lub odłóż"):P==26&&C.GuardTab>=9?TEXT("← →  Medyk / Żałoba / Odwet / Buduj / Warta / Zaciąg / Trening / Broń / Pancerz / Ratunek / Ochrona   ↑ ↓"):P==26?TEXT("← → Eskorta / Noś / Bandaż / Warz / Podaj / Zemsta / Nosze / Lecznica / Odbudowa / Medyk / Żałoba … Ochrona"):TEXT("19 Łowy   20 Ślady   21 Przysięgi   22 Długi   23 Księga   24 Wyrok   25 Cena wyroku   26 Epilog   27 Eskorta"),30,487,P==26?1.f:1.14f,Mint);
        Line(TEXT("PgUp / PgDn   Strony       T   Biom       Lewo / prawo   Wybór       V   Potwierdź       G   Zamknij"),30,526,1.14f,Paper);
        return;
    }
    Line(TEXT("1 Fabuła     2 Listy     3–7 Zlecenia    8 Bieg    9 Skrytka    10 Portal    11–16 Wyprawy    17 Sprzęt    18 Warsztat    19–27 Historie biomów"),30,487,1.04f,Mint);
    Line(TEXT("PgUp / PgDn   Strony       T   Wybór       V   Wykonaj       G   Zamknij       F5   Zapis"),30,526,1.16f,Paper);
}
#include "Components/CapsuleComponent.h"
void ASurvivalCharacter::MiraTestCaves(){
    int Clear=0,Walls=0;
    FCollisionQueryParams Trace(SCENE_QUERY_STAT(MiraCorridor),false,this);
    auto* Cap=GetCapsuleComponent();
    double Half=Cap->GetScaledCapsuleHalfHeight();
    auto Shape=FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),float(Half));
    for(int R=0;R<7;R++)for(int G=1;G<=4;G++){
        auto Axis=MiraLand::Forward(G);
        auto Side=FVector(-Axis.Y,Axis.X,0);
        auto Spot=[&](double X){
            auto V=MiraLand::Offset(R,G)+Axis*X;
            V.Z=MiraLand::Ground(V.X,V.Y)+Half+15;
            return Valley->ValleyOrigin+V;
        };
        bool Open=true;
        FHitResult Hit;
        for(int X=-1000;X<0;X+=25){
            if(GetWorld()->SweepSingleByChannel(Hit,Spot(X),Spot(X+25),FQuat::Identity,ECC_Pawn,Shape,Trace)){
                UE_LOG(LogTemp,Display,TEXT("MiraQA obstruction=%d,%d at=%d actor=%s part=%s"),R,G,X,*GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()));
                Open=false;break;
            }
        }
        Clear+=Open;
        // Probe at head height, following the terrain slope. A level ray through
        // the lectern or an uphill floor cannot measure the far rock face.
        for(auto Dir:{Side,-Side,FVector::UpVector,Axis}){
            const auto Begin=Spot(-230)+FVector(0,0,68);
            auto End=Begin+Dir*650.;
            if(Dir.Z==0.){
                const auto Q=End-Valley->ValleyOrigin;
                End.Z=Valley->ValleyOrigin.Z+MiraLand::Ground(Q.X,Q.Y)+Half+83;
            }
            if(GetWorld()->LineTraceSingleByChannel(Hit,Begin,End,ECC_Pawn,Trace)&&Hit.GetComponent()->ComponentHasTag(TEXT("MiraCave")))++Walls;
            else UE_LOG(LogTemp,Display,TEXT("MiraQA missing=%d,%d dir=%s part=%s"),R,G,*Dir.ToString(),*GetNameSafe(Hit.GetComponent()));
        }
    }
    UE_LOG(LogTemp,Display,TEXT("MiraQA corridor=%d/28 walls=%d/112"),Clear,Walls);
}

void ASurvivalCharacter::MiraQA(){
    using namespace MiraBook;
    if(!Valley.IsValid()||!Inventory)return;
    int F=++FrameM;
    bool Load=FParse::Param(FCommandLine::Get(),TEXT("MiraLoad"));
    if(F==6){if(Load)LoadWorld();else EnterWorld();}
    if(F==105){FPlatformMisc::RequestExit(false);return;}
    if(bStartingStyle)return;
    auto Press=[&](FKey Key){
        auto* PC=CastChecked<APlayerController>(GetController());
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Pressed,1.f,false,0));
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Released,0.f,false,0));
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("MiraWalk"))){
        auto Axis=MiraLand::Forward(2);
        auto Here=[&](int G,double X=0.){
            auto V=MiraLand::Offset(0,G)+(G==2?Axis:FVector::ForwardVector)*X;
            V.Z=MiraLand::Ground(V.X,V.Y)+101;
            SetActorLocation(Valley->ValleyOrigin+V,false,nullptr,ETeleportType::TeleportPhysics);
        };
        auto Shot=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);};
        if(F==8){
            if(Load){
                UE_LOG(LogTemp,Display,TEXT("MiraQA restored scroll=%d wood=%d beam=%d harvested=%d wait=%d accepted=%d"),Mira.Prologue,MiraRaw(3),Mira.Made[3],Mira.Harvested[3],Mira.Regrow[3],Mira.Accepted[0]);
                FPlatformMisc::RequestExit(false);return;
            }
            MiraTestCaves();
            Here(2,-1420);Controller->SetControlRotation(Axis.Rotation());
            MiraAction(true);
            UE_LOG(LogTemp,Display,TEXT("MiraQA outside=%d"),Mira.Prologue);
        }
        if(F==14)Shot(TEXT("Grota.png"));
        if(F>15&&F<=66 && (MiraPoint(0,2)-GetActorLocation()).Dot(Axis)>121)AddMovementInput(Axis,1.f);
        if(F==65)Controller->SetControlRotation(FRotator(-15,Axis.Rotation().Yaw,0));
        if(F==68)Shot(TEXT("Komora.png"));
        if(F==69)Press(EKeys::E);
        if(F==72){
            UE_LOG(LogTemp,Display,TEXT("MiraQA walked=%d scroll=%d"),MiraNear(2),Mira.Prologue);
            Here(13,-150);
        }
        if(F==74||F==76||F==78||F==80)Press(EKeys::E);
        if(F==82){
            UE_LOG(LogTemp,Display,TEXT("MiraQA collected wood=%d harvest=%d"),MiraRaw(3),Mira.Harvested[3]);
            Here(18,-197);Controller->SetControlRotation(FRotator(-14,0,0));
        }
        if(F==85)Shot(TEXT("Kuznia.png"));
        if(F==86)Press(EKeys::E);
        if(F==89){
            UE_LOG(LogTemp,Display,TEXT("MiraQA crafted wood=%d beam=%d"),MiraRaw(3),Mira.Made[3]);
            PageM=17;PickM=3;MiraOpen=true;
        }
        if(F==92)Shot(TEXT("Warsztat.png"));
        if(F==95){
            Here(5);PageM=2;MiraAction(true);
            SaveWorld();
        }
        if(F==98)FPlatformMisc::RequestExit(false);
        return;
    }
    bool Other=FParse::Param(FCommandLine::Get(),TEXT("MiraOther"));
    if(F==9)Press(EKeys::G);
    if(F==13)UE_LOG(LogTemp,Display,TEXT("MiraQA journal=%d"),MiraOpen);
    if(F==18)Press(EKeys::PageDown);
    if(F==21)UE_LOG(LogTemp,Display,TEXT("MiraQA page=%d"),PageM);
    if(F==22)Press(EKeys::PageUp);
    if(F==24&&!Load){SetActorLocation(MiraPoint(0,2)+FVector(0,0,120));Press(EKeys::V);}
    if(F==27&&!Load)UE_LOG(LogTemp,Display,TEXT("MiraQA scroll=%d"),Mira.Prologue);
    if(F==32)MiraOpen=true;
    if(F==57&&!Load){
        const auto Prior=Mira;const auto OldGoods=LocalGoods;const auto OldTraining=Inventory->Training;
        const FRotator OldView=Controller->GetControlRotation();
        int Checks=0;
        for(int I=0;I<10;++I){
            int K=DzHabitat::Order[I];
            PageM=20;PickM=I;MiraAction(false);
            auto Go=[&](){MiraAction(false); SetActorLocation(MiraDestination()+FVector(0,0,100));};
            Go();MiraAction(true);
            if(K%3==0){
                Mira.Seconds[K]=1;MiraOathSecond();if(Mira.Oath[K]!=0)continue;
                Go();MiraAction(true);Go();
            }else if(K%3==1){
                for(int N=0;N<6;N++)MiraOathSecond();
            }else Controller->SetControlRotation(FRotator(0,90*(K%4),0));
            MiraAction(true);if(Mira.Oath[K]!=2)continue;
            Go();OathChoice=1-MiraBook::Pacts[K].Answer;MiraAction(true);
            if(Mira.Oath[K]!=2)continue;
            OathChoice=1-OathChoice;MiraAction(true);
            if(Mira.Oath[K]!=3)continue;
            Go();LocalGoods.stock[K][0]=LocalGoods.stock[K][1]=0;
            MiraHunt(K,Mira.Threshold[K]-1);MiraAction(true);if(Mira.Oath[K]!=3||Mira.Defeated[K])continue;
            OathChoice=I%2;
            if(OathChoice){MiraHunt(K,60);MiraHunt(K,60);}
            else LocalGoods.stock[K][0]=LocalGoods.stock[K][1]=2;
            MiraAction(true);if(Mira.Oath[K]!=4||LocalGoods.stock[K][0]||LocalGoods.stock[K][1])continue;
            Go();OathChoice=I%2;MiraAction(true);int Paid=Mira.Gold;MiraAction(true);
            Checks+=Paid==Mira.Gold&&Mira.Oath[K]==5+I%2;
        }
        UE_LOG(LogTemp,Display,TEXT("MiraQA oaths=%d/10 jobs=%d allies=%d"),Checks,Mira.Completed(),Mira.Allies());
        Mira=Prior;LocalGoods=OldGoods;Inventory->Training=OldTraining;Controller->SetControlRotation(OldView);
        PageM=20;PickM=0;OathChoice=0;NoteTimeM=0;
    }
    if(F==53&&!Load){
        const auto SavedM=Mira;const auto SavedBag=LocalGoods;const auto SavedStats=Inventory->Training;
        int Passed=0;
        for(int I=0;I<10;++I){
            int K=DzHabitat::Order[I];
            PageM=19;PickM=I;MiraAction(true);
            for(int J=0;J<2;++J){
                MiraAction(false); SetActorLocation(MiraDestination()+FVector(0,0,100));
                MiraAction(true);
            }
            SetActorLocation(MiraPoint(Mira.World,18)+FVector(-130,0,110));
            MiraAction(true);MiraAction(true);
            auto& BagRow=LocalGoods.stock[K];
            for(int J=0;J<6;J++)BagRow[J]=0;
            MiraAction(true);if(Mira.Trace[K]!=5)continue;
            BagRow[K%2]=4;BagRow[2]=1;MiraAction(true);MiraAction(true);
            MiraAction(true);if(Mira.Trace[K]!=7)continue;
            BagRow[3]=3;MiraAction(true);
            int After=Mira.XP;MiraAction(true);
            Passed+=Mira.Trace[K]==8&&Mira.XP==After&&BagRow[2]==0&&BagRow[3]==3-Mira.Demand[K];
        }
        UE_LOG(LogTemp,Display,TEXT("MiraQA traces=%d/10"),Passed);
        Mira=SavedM;LocalGoods=SavedBag;Inventory->Training=SavedStats;PageM=19;PickM=1;
    }
    if(F==51&&!Load){
        int Good=0;
        const auto Snapshot=Mira;const auto Bag=LocalGoods;const auto Stats=Inventory->Training;
        for(int I=0;I<10;I++){
            Mira=Snapshot;LocalGoods=Bag;Inventory->Training=Stats;
            int K=DzHabitat::Order[I];Mira.Contract[K]=0;Mira.Trophies[K]=0;
            PageM=18;PickM=I;MiraAction(true);
            MiraHunt(K,Mira.MinEnemy[K]-1);MiraHunt((K+1)%10,60);
            if(Mira.Trophies[K])continue;
            for(int J=0;J<3;J++)MiraHunt(K,DzHabitat::High(K));
            for(int J=0;J<8;++J)LocalGoods.gather(K,J,90);
            int Num=LocalGoods.stock[K][0];
            SetActorLocation(MiraPoint(Mira.World,18)+FVector(-130,0,110));
            MiraAction(true);PickM=I;MiraAction(true);
            Good+=Mira.Contract[K]==2&&LocalGoods.stock[K][0]==Num-1&&Mira.XP==Snapshot.XP+25+5*I;
        }
        Mira=Snapshot;LocalGoods=Bag;Inventory->Training=Stats;PickM=1;
        UE_LOG(LogTemp,Display,TEXT("MiraQA contracts=%d/10"),Good);
    }
    if(F==50&&!Load){
        PageM=18;PickM=0;MiraAction(true);
        int K=DzHabitat::Order[0];int Before=Mira.XP;
        MiraHunt(K,Mira.MinEnemy[K]-1);MiraHunt(0,30);
        bool Filter=Mira.Trophies[K]==0;
        for(int I=0;I<3;I++)MiraHunt(K,15);
        LocalGoods.gather(K,4,90);LocalGoods.gather(K,5,90);
        SetActorLocation(MiraPoint(Mira.World,18)+FVector(-130,0,110));
        MiraAction(true);MiraAction(true);
        UE_LOG(LogTemp,Display,TEXT("MiraQA hunt=%d filter=%d consumed=%d once=%d"),Mira.Contract[K],Filter,LocalGoods.stock[K][0]==0&&LocalGoods.stock[K][1]==0,Mira.XP==Before+25);
        PageM=18;PickM=1;MiraAction(true);
        LocalGoods.gather(K,2,90);SaveWorld();
    }
    if(F==26&&Load){
        SetActorLocation(MiraPoint(Mira.World,0)+FVector(-720,0,120));
        Controller->SetControlRotation(FRotator(-6,0,0));
    }
    if(F==29&&Load)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Luk.png"),false,false);
    if(!Load&&(F==16||F==38||F==66)) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Mira%d.png"),F),false,false);
    if(F==26)MiraOpen=false;
    if(F==30 && !Load){
        auto At=[&](int G){SetActorLocation(MiraPoint(Mira.World,G)+FVector(0,0,120),false,nullptr,ETeleportType::TeleportPhysics);};
        auto Act=[&](int Page,int Pick){
            PageM=Page;PickM=Pick;MiraAction(false);At(GoalM);
            if(GoalM>=10&&GoalM<18&&Mira.Harvested[8*Mira.World+GoalM-10]==8){
                int N=8*Mira.World+GoalM-10;
                int RawBefore=MiraRaw(GoalM-10);
                MiraAction(true);
                bool Blocked=RawBefore==MiraRaw(GoalM-10);
                // The quest runner visits every station in a single frame. Advance
                // the standard game clock until the finite pickup recovers.
                int Wait=Mira.Regrow[N];
                for(int T=0;T<Wait;T++)MiraTick(1.f);
                UE_LOG(LogTemp,Display,TEXT("MiraQA exhausted=%d waited=%d renewed=%d"),Blocked,Wait,Mira.Harvested[N]==0);
            }
            MiraAction(true);
        };
        Act(9,1);
        UE_LOG(LogTemp,Display,TEXT("MiraQA locked=%d"),Mira.World==0);
        for(int I=0;I<80&&Mira.Prologue<14;I++)Act(0,0);
        for(int R=0;R<7;R++){
            if(R)Act(9,R);
            if(Mira.World!=R)break;
            for(int I=0;I<Limit(R);I++){
                if(R==6&&I==8){if(Other)Act(16,3);break;}
                if(R==0&&I==9){for(int A:{1,0,2})Act(0,A);}
                else if(R==3&&I==8){for(int A:{2,1,0})Act(0,A);}
                else if(R==4&&I==8){for(int A:{0,1,2})Act(0,A);}
                else if(R==5&&I==8){for(int A:{1,2,0})Act(0,A);}
                else for(int J=0;J<10&&Mira.Stage[R]==I;J++)Act(0,Other&&I==9?1:0);
            }
            for(int J=0;J<20;J++)Act(1,0);
            for(int I=0;I<5;I++)for(int J=0;J<9&&Mira.Local[5*R+I]<2;J++)Act(2+I,(30-R*2-I-1)%3);
            for(int J=0;J<3;J++)Act(7,0);
            Act(8,0);
            UE_LOG(LogTemp,Display,TEXT("MiraQA realm=%d main=%d side=%d xp=%d"),R,Mira.Stage[R],Mira.SideDone[R],Mira.XP);
        }
        PageM=0;At(0);
    }
    if(F==49&&!Load){
        auto Act=[&](int Page,int Pick){
            PageM=Page;PickM=Pick;MiraAction(false);SetActorLocation(MiraPoint(Mira.World,GoalM)+FVector(0,0,120));MiraAction(true);
        };
        for(int A:{0,0,0,1,1,1})Act(0,A);
        Act(0,0);
        for(int P=10;P<=15;P++)for(int J=0;J<8&&Mira.Route[P-10]<3;J++){
            PageM=P; MiraAction(false);
            if(TrackBiome>=0&&TrackNode>=0){LocalGoods.gather(TrackBiome,TrackNode,90);continue;}
            Act(P,0);
        }
        UE_LOG(LogTemp,Display,TEXT("MiraQA original=%d level=%d"),Mira.XP,Inventory->HeroStats().Level());
        PageM=16;
        int Before=Mira.Gold;PickM=4;MiraAction(true);
        UE_LOG(LogTemp,Display,TEXT("MiraQA coins=%d watch=%d post=%d filter=%d"),Before-Mira.Gold,Mira.Watch,Mira.Post,Mira.Filter);
        SaveWorld();
    }
    if(F==58 && Load && FParse::Param(FCommandLine::Get(),TEXT("MiraLegacy")))Press(EKeys::F5);
    if(F==75){
        UE_LOG(LogTemp,Display,TEXT("MiraQA level=%d stock=%d quest=%d active=%d"),Inventory->HeroStats().Level(),LocalGoods.stock[4][0],Mira.Contract[4],Mira.Contract[5]);
        UE_LOG(LogTemp,Display,TEXT("MiraQA endings=%d%d%d"),Mira.Watch,Mira.Post,Mira.Filter);
        UE_LOG(LogTemp,Display,TEXT("MiraQA load=%d xp=%d expected=2070 gold=%d world=%d end=%d"),Load,Mira.XP,Mira.Gold,Mira.World,Mira.Stage[6]);
        FPlatformMisc::RequestExit(false);
    }
}
