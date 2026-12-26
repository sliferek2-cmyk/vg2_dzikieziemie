#include "SurvivalHUD.h"
#include "InputCoreTypes.h"
#include "SurvivalFieldUI.h"
#include "SurvivalTreeView.h"
#include "SurvivalHarvestActor.h"
#include "SurvivalResourceActor.h"
#include "SurvivalCharacter.h"
#include "SurvivalBuildActor.h"
#include "SurvivalSceneryActor.h"
#include "SurvivalValleyModel.h"
#include "SurvivalBiomes.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

/** North is +X. The grid uses the same sector indices and heights as the collision mesh. */
void ASurvivalHUD::DrawValley(const ASurvivalCharacter& Hero)
{
    using namespace DzValley;
    const auto* Land=Hero.Valley.Get();
    if(!Land) return;
    const auto Here=Hero.GetActorLocation()-Land->ValleyOrigin;
    const int I=Index(Here.X),J=Index(Here.Y);
    const int LocalBiome=DzHabitat::Nearest(Here.X,Here.Y);
    const auto Territory=[](int Id){
        return FString::Printf(TEXT("%s   •   poz. %d–%d"),UTF8_TO_TCHAR(DzHabitat::Names[Id]),DzHabitat::Low(Id),DzHabitat::High(Id));
    };
    const auto Sector=FString::Printf(TEXT("%c%d"),'A'+J,10-I);
    const auto Ink=FLinearColor(.012f,.026f,.022f,.96f),Paper=FLinearColor(.97f,.88f,.66f),Gold=FLinearColor(1.f,.64f,.18f);
    const float S=FMath::Min(Canvas->SizeY/800.f,Canvas->SizeX/1050.f);
    const float X=Canvas->SizeX*.5f-400*S,Y=Canvas->SizeY*.5f-280*S;
    const auto Box=[&](float A,float B,float W,float H,FLinearColor C){DrawRect(C,X+A*S,Y+B*S,W*S,H*S);};
    const auto Label=[&](const FString& T,float A,float B,float Size,FLinearColor C){LedgerText(T,C,X+A*S,Y+B*S,nullptr,Size*S);};
    const TCHAR* Targets[]={TEXT("Szukaj zasobów"),TEXT("Zapasy"),TEXT("Drzewo"),TEXT("Kamień"),TEXT("Żelazo"),TEXT("Miedź")};
    FVector Focus=FVector::ZeroVector;
    double Best=-1.;
    const auto Check=[&](const AActor& Candidate){
        const auto Offset=Candidate.GetActorLocation()-Land->ValleyOrigin;
        const double Distance=(Offset-Here).SizeSquared2D();
        if(Best<0 || Distance<Best){ Best=Distance; Focus=Offset; }
    };
    if(Hero.Survey==1){
        for(TActorIterator<ASurvivalResourceActor> It(GetWorld());It;++It)
            if(It->Quantity>0) Check(**It);
    } else if(Hero.Survey>1){
        for(TActorIterator<ASurvivalHarvestActor> It(GetWorld());It;++It)
            if((It->bRock?It->Mineral+3:2)==Hero.Survey && It->Available()) Check(**It);
    }
    const auto View=GetOwningPlayerController()->GetControlRotation();
    FString Guide=FString::Printf(TEXT("N    %s"),Targets[Hero.Survey]);
    if(Best>=0){
        const auto Angle=FRotator::NormalizeAxis((Focus-Here).Rotation().Yaw-View.Yaw);
        const TCHAR* Side=Best<250.*250.?TEXT("w pobliżu"):FMath::Abs(Angle)<14.?TEXT("na wprost"):
            FMath::Abs(Angle)>155.?TEXT("za tobą"):Angle>0?TEXT("w prawo"):TEXT("w lewo");
        Guide+=FString::Printf(TEXT("   %.0f m   %s"),FMath::Sqrt(Best)/100.,Side);
    } else if(Hero.Survey) Guide+=TEXT("   brak");
    const int Pin=Hero.MapChoice.Pin;
    if(!Hero.Atlas){
        const int Zone=DzHabitat::At(Here.X,Here.Y);
        if(Zone>=0)for(int N=0;N<DzLoot::Nodes;++N){
            const auto Site=DzLoot::Spot(Zone,N);
            const FVector Aim(Site.x,Site.y,SurfaceZ(Site.x,Site.y)+55.);
            const double Range=FVector::Dist(Aim,Here);
            const int Wait=Hero.LocalGoods.wait[Zone][N];
            if(Range>(Wait?350.:1800.))continue;
            FVector2D Screen;
            if(!GetOwningPlayerController()->ProjectWorldLocationToScreen(
                Land->ValleyOrigin+Aim+FVector(0,0,62),Screen,true))continue;
            const FString Action=Range<=250.?FString(TEXT("[U]")):FString::Printf(TEXT("%.0f m"),Range/100.);
            const FString Hint=Wait?FString::Printf(TEXT("Odrost  %d s"),Wait):
                FString::Printf(TEXT("%s   %s"),UTF8_TO_TCHAR(DzLoot::Goods[Zone][N%2]),
                    *Action);
            LedgerBox(Ink,Screen.X-82,Screen.Y,164,22);
            LedgerText(Hint,Wait?Paper:Gold,Screen.X-76,Screen.Y+3,nullptr,.84f);
        }
        const float Left=Canvas->SizeX*.5f-172;
        const bool Both=Pin>=0 && Hero.Survey!=0;
        LedgerBox(Ink,Left-21,18,386,Both?68:48);
        LedgerText(FString::Printf(TEXT("Sektor %s    M  Mapa    U  Zbieraj    N  %+.0f m    E  %+.0f m"),*Sector,Here.X/100.,Here.Y/100.),Paper,Left,24);
        if(Pin>=0){
            const auto Target=FVector(Hub(9-Pin/10),Hub(Pin%10),0)-Here;
            const auto Turn=FRotator::NormalizeAxis(Target.Rotation().Yaw-View.Yaw);
            const TCHAR* Side=Target.Size2D()<250?TEXT("na miejscu"):FMath::Abs(Turn)<14?TEXT("prosto"):
                FMath::Abs(Turn)>155?TEXT("za tobą"):Turn>0?TEXT("w prawo"):TEXT("w lewo");
            LedgerText(FString::Printf(TEXT("Cel %c%d    %.0f m    %s"),'A'+Pin%10,Pin/10+1,Target.Size2D()/100.,Side),Gold,Left,44);
        }
        if((Pin<0 && Hero.Survey) || Both)LedgerText(Guide,Both?DzTree::Patina:Gold,Left,Both?64:44);
        if(Pin<0 && !Hero.Survey)LedgerText(Territory(LocalBiome),Gold,Left,44);

        return;
    }
    DrawRect(FLinearColor(.001f,.005f,.008f,.72f),0,0,Canvas->SizeX,Canvas->SizeY);
    LedgerBox(Ink,X-35*S,Y-38*S,876*S,636*S);
    float MX=-1,MY=-1;
    Hero.PointerXY(MX,MY);
    const int Hover=Hero.MapChoice.Preview(DzFieldUI::Mouse{MX,MY,float(Canvas->SizeX),float(Canvas->SizeY)}.Map());
    Box(538,-9,1,540,DzTree::Wire);
    Stamp(20,X+785*S,Y+25*S,75*S,Gold);
    Stamp(23,X+260*S,Y-30*S,26*S,Gold);
    Box(-24,-32,864,3,Gold);
    constexpr float W=520.f,D=W/10;
    const FLinearColor Color[]={DzTree::Patina,FLinearColor(.8f,.77f,.64f),FLinearColor(.62f,.78f,.98f),FLinearColor(1.f,.43f,.21f)};
    const TCHAR* Names[]={TEXT("Sosny"),TEXT("Kamień i glina"),TEXT("Żelazo"),TEXT("Miedź i złoto")};
    const auto Symbol=[&](int Type,float A,float B){
        const auto C=Color[Type];
        constexpr int Marks[]={0,3,4,8};
        if(LoadSkillAtlas())Stamp(Marks[Type],X+A*S,Y+B*S,38*S,C);
        else Box(A-3,B-3,6,6,C);
    };
    for(int A=0;A<10;++A){
        Label(FString::Chr('A'+A),22+A*D,-19,1,A==J?Gold:Paper);
        Label(FString::FromInt(A+1),-20,20+A*D,.94f,A==9-I?Gold:Paper);
        for(int B=0;B<10;++B){
            const int F=9-B;
            const float H=FMath::Clamp(float(Height(Hub(F),Hub(A))/1500.),0.f,1.f);
            const FLinearColor C(.009f+H*.072f,.033f+H*.085f,.033f+H*.072f);
            Box(A*D,B*D,D-1,D-1,(F==I && A==J)?FLinearColor(.21f,.134f,.048f):C);
            const bool Over=Hover==10*B+A;
            if(Over)Stamp(28,X+(A*D+26)*S,Y+(B*D+26)*S,90*S,DzTree::Patina);
            if(Pin==10*B+A || Over)Stamp(29,X+(A*D+26)*S,Y+(B*D+26)*S,51*S,Over?DzTree::Patina:Gold);
            Symbol(Kind(F,A),A*D+26,B*D+26);
            if(Pin==10*B+A)Stamp(23,X+(A*D+43)*S,Y+(B*D+9)*S,17*S,Gold);
        }
    }
    Box(259,0,1,W,DzTree::Wire);Box(0,259,W,1,DzTree::Wire);
    const float Col=J*D,Row=(9-I)*D;
    for(float Edge:{0.f,D-2}){
        Box(Col+Edge,Row,2,D,Gold);
        Box(Col,Row+Edge,D,2,Gold);
    }
    const auto Dot=[&](FVector P,float Size,FLinearColor C){
        Box(DzFieldUI::MapCoord(P.Y,Size/2)-Size/2,DzFieldUI::MapCoord(-P.X,Size/2)-Size/2,Size,Size,C);
    };
    for(TActorIterator<ASurvivalBuildActor> It(GetWorld());It;++It)
        if(It->IsPlayerBuilt()) Dot(It->GetActorLocation()-Land->ValleyOrigin,6,FLinearColor(.32f,.92f,.95f));
    const auto Dir=GetOwningPlayerController()->GetControlRotation().Vector().GetSafeNormal2D();
    for(int K=0;K<12;++K) Dot(Here+Dir*(K*250.),4,Ink);
    for(int K=0;K<12;++K) Dot(Here+Dir*(K*250.),2,Gold);
    if(Best>=0){
        for(int K=0;K<32;++K){
            const double A=K*UE_PI/16.;
            Dot(Focus+FVector(FMath::Cos(A),FMath::Sin(A),0)*2350.,2,Gold);
        }
    }
    // Numbered hunting centres show the difficulty order, independent of resource symbols.
    for(int K=0;K<DzHabitat::Count;++K){
        const auto Site=DzHabitat::Centre(K);
        const float A=DzFieldUI::MapCoord(Site.y,12),B=DzFieldUI::MapCoord(-Site.x,12);
        Box(A-10,B-10,20,20,Ink);
        Label(FString::FromInt(1+DzHabitat::Rank(K)),A-5,B-7,.85f,Gold);
    }
    Stamp(28,X+DzFieldUI::MapCoord(Here.Y,5)*S,Y+DzFieldUI::MapCoord(-Here.X,5)*S,62*S,Gold);
    if(Hero.MiraBuilt){
        const auto Aim=Hero.MiraDestination()-Land->ValleyOrigin;
        for(int RingStep=0;RingStep<24;RingStep++){
            double A=RingStep*UE_PI/12;
            Dot(Aim+FVector(FMath::Cos(A),FMath::Sin(A),0)*1800.,3,FLinearColor(1.f,.33f,.22f));
        }
    }
    Dot(Here,13,Ink); Dot(Here,9,Gold);
    Label(TEXT("Mapa doliny"),550,4,1.55f,Paper);
    Label(TEXT("DZIKIE ZIEMIE    /    1 km²"),550,39,1,Gold);
    Box(550,72,250,1,Paper);
    Stamp(27,X+754*S,Y+133*S,82*S,DzTree::Bone);
    Symbol(Kind(I,J),754,133);
    Label(TEXT("TWÓJ SEKTOR"),550,91,.9f,Paper);
    Label(Sector,550,112,2.1f,Gold);
    Label(FString::Printf(TEXT("N  %+.0f m     E  %+.0f m"),Here.X/100.,Here.Y/100.),550,154,1,Paper);
    const int PreviewBiome=Hover>=0 && Hover<100?DzHabitat::Nearest(Hub(9-Hover/10),Hub(Hover%10)):LocalBiome;
    Label(Territory(PreviewBiome),550,178,.93f,DzTree::Patina);
    if(GetOwningPlayerController()->IsInputKeyDown(EKeys::LeftShift)){
        for(int N=0;N<DzLoot::Nodes;++N){
            const auto Node=DzLoot::Spot(PreviewBiome,N);
            Dot(FVector(Node.x,Node.y,0),4,Hero.LocalGoods.wait[PreviewBiome][N]?DzTree::Wire:Gold);
        }
        Label(TEXT("SAKWA BIOMU"),550,208,1.15f,Gold);
        for(int B=0;B<DzLoot::Columns;++B){
            const int LootRow=267+B*33+(B>=3?35:0);
            if(B==0 || B==3)Label(B==0?TEXT("ZBIÓR U    •    1 z 2 + bonus"):TEXT("POLOWANIE    •    1 losowanie"),550,LootRow-27,.87f,DzTree::Patina);
            Label(UTF8_TO_TCHAR(DzLoot::Goods[PreviewBiome][B]),550,LootRow,.89f,Paper);
            Label(FString::Printf(TEXT("%d%%"),DzLoot::Chance[B]),709,LootRow,.85f,Gold);
            Label(FString::Printf(TEXT("×%d"),Hero.LocalGoods.stock[PreviewBiome][B]),757,LootRow,.83f,Paper);
        }
        Label(TEXT("20% polowań bez łupu"),550,510,.87f,Paper);
        Label(TEXT("Zwolnij Shift, aby wrócić"),550,548,.96f,Gold);
        return;
    }
    Label(TEXT("GŁÓWNE ZASOBY"),550,206,.96f,Gold);
    for(int K=0;K<4;++K){
        if(Hover==100+K || Hero.Survey==K+2)Box(542,229+K*30,270,29,FLinearColor(.028f,.105f,.091f));
        Symbol(K,557,244+K*30);
        Label(Names[K],580,236+K*30,1,Hover==100+K?Gold:Paper);
    }
    Box(552,370,9,9,FLinearColor(.32f,.92f,.95f));Label(TEXT("Twoje budowle"),580,366,1,Paper);
    if(Hover>=0 && Hover<100){
        const int R=Hover/10,C=Hover%10;
        const auto Delta=FVector(Hub(9-R),Hub(C),0)-Here;
        Label(FString::Printf(TEXT("%c%d   •   %s"),'A'+C,R+1,Names[Kind(9-R,C)]),550,410,1.08f,Gold);
        Label(FString::Printf(TEXT("Do środka sektora   %.0f m"),Delta.Size2D()/100.),550,436,1,Paper);
        const TCHAR* Select=Hero.MapChoice.Focus>=0?TEXT("Enter"):TEXT("Enter / LPM");
        Label(FString::Printf(TEXT("%s   %s"),Select,Hover==Pin?TEXT("Usuń cel"):TEXT("Wyznacz cel")),550,462,1,DzTree::Patina);
    }else{
        const TCHAR* Help[]={TEXT("Sosny   •   Ścinaj toporem"),TEXT("Skały   •   Wydobywaj kilofem"),
            TEXT("Żelazo   •   Wydobywaj kilofem"),TEXT("Miedź   •   Wydobywaj kilofem")};
        Label(Hover>=100 && Hover<=103?Help[Hover-100]:TEXT("LPM   Wskaż sektor lub zasób"),550,410,.94f,Paper);
        Label(Hover>=100 && Hover<=103?TEXT("LPM   Śledź zasób lub wyłącz trop"):Hover==105?TEXT("Kliknij, aby zmienić trop"):TEXT("U   Zbierz w promieniu 2,5 m"),550,436,.94f,Paper);
        Label(Pin<0?FString(TEXT("Wybierz sektor strzałkami")):FString::Printf(TEXT("Cel   %c%d    •    Del   Usuń cel"),'A'+Pin%10,Pin/10+1),550,462,.95f,Gold);
    }
    Box(544,493,281,30,Hover==105?DzTree::Wire:DzTree::Shadow);
    Label(Guide,550,500,FMath::Min(.94f,31.f/FMath::Max(1,Guide.Len())),Gold);
    Label(TEXT("Strzałki   Wybór     •     Enter   Ustaw / usuń cel     •     Del   Usuń cel"),0,539,.94f,Paper);
    Label(TEXT("1 pole = 100 m     •     Przytrzymaj lewy Shift   /   Sakwa i szanse"),0,563,.93f,Gold);
    if(Hover==104)Box(542,534,270,44,DzTree::Wire);
    Label(TEXT("M / Esc / PPM    Zamknij mapę"),550,544,1.f,Gold);
}
