#include "Engine/Texture2D.h"
#include "Misc/Crc.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalHUD.h"
#include "InputCoreTypes.h"
#include "SurvivalFieldUI.h"
#include "SurvivalTreeView.h"
#include "SurvivalHarvestActor.h"
#include "SurvivalResourceActor.h"
#include "SurvivalCharacter.h"
#include "MiraRoad.h"
#include "SurvivalBuildActor.h"
#include "SurvivalSceneryActor.h"
#include "SurvivalValleyModel.h"
#include "SurvivalBiomes.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

/** North is +X. Relief follows the collision mesh, visibility follows the exploration log. */
void ASurvivalHUD::DrawValley(const ASurvivalCharacter& Hero)
{
    using namespace DzValley;
    const auto* Land=Hero.Valley.Get();
    if(!Land) return;
    const auto Here=Hero.GetActorLocation()-Land->ValleyOrigin;
    using Cursor=DzFieldUI::MapSelection;
    const int LocalBiome=DzHabitat::Nearest(Here.X,Here.Y);
    const auto Territory=[](int Id){
        return FString::Printf(TEXT("%s   •   poz. %d–%d"),UTF8_TO_TCHAR(DzHabitat::Names[Id]),DzHabitat::Low(Id),DzHabitat::High(Id));
    };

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
        if(!Hero.Exploration.visible(Offset.X,Offset.Y))return;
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
        LedgerText(FString::Printf(TEXT("M  Mapa    U  Zbieraj    N  %+.0f m    E  %+.0f m"),Here.X/100.,Here.Y/100.),Paper,Left,24);
        if(Pin>=0){
            const auto Target=FVector(Cursor::North(Pin),Cursor::East(Pin),0)-Here;
            const auto Turn=FRotator::NormalizeAxis(Target.Rotation().Yaw-View.Yaw);
            const TCHAR* Side=Target.Size2D()<250?TEXT("na miejscu"):FMath::Abs(Turn)<14?TEXT("prosto"):
                FMath::Abs(Turn)>155?TEXT("za tobą"):Turn>0?TEXT("w prawo"):TEXT("w lewo");
            LedgerText(FString::Printf(TEXT("Cel    %.0f m    %s"),Target.Size2D()/100.,Side),Gold,Left,44);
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
    if(Hero.Workshop){
        const int K=DzHabitat::Order[Hero.RecipeRank],R=Hero.RecipeChoice;
        const auto& Stock=Hero.LocalGoods.stock[K];
        const TCHAR* Groups[]={TEXT("BROŃ"),TEXT("PANCERZ"),TEXT("PRZEDMIOT"),TEXT("RELIKT"),TEXT("BROŃ BIOMU"),TEXT("ZBROJA BIOMU"),TEXT("ŁUK + KOŁCZAN + STRZAŁY"),TEXT("TARCZA BIOMU")};
        const auto NameOf=[&](int Idx){return USurvivalInventoryComponent::ItemName(static_cast<ESurvivalItem>(DzExpedition::Products[K][Idx]));};
        const auto Teal=FLinearColor(.028f,.105f,.091f);
        Label(TEXT("Warsztat"),0,2,1.95f,Paper);
        Label(TEXT("LEWO / PRAWO    •    ZMIEŃ BIOM"),375,2,.9f,DzTree::Patina);
        Label(FString::Printf(TEXT("<    %02d    %s    >"),Hero.RecipeRank+1,UTF8_TO_TCHAR(DzHabitat::Names[K])),375,32,1.34f,Gold);
        Box(0,78,806,1,DzTree::Wire);
        for(int Q=0;Q<DzExpedition::Recipes;++Q){
            const int Top=98+Q*DzExpedition::RowHeight;
            Box(0,Top,335,DzExpedition::RowHeight-2,Q==R?Teal:DzTree::Shadow);
            if(Q==R)Box(0,Top,4,DzExpedition::RowHeight-2,Gold);
            Label(Groups[Q],16,Top+3,.79f,Q==R?Gold:DzTree::Patina);
            Label(NameOf(Q),16,Top+19,1.02f,Paper);
            if(DzExpedition::ready(Hero.LocalGoods,K,Q))Label(TEXT("+"),302,Top+21,1.25f,Gold);
        }
        Label(TEXT("Góra / dół    Wybierz przepis"),0,476,.91f,Paper);
        Label(TEXT("Plus oznacza komplet składników"),0,503,.84f,DzTree::Patina);
        Label(TEXT("F    Wróć do mapy"),0,537,1.f,Gold);
        Label(NameOf(R),375,102,1.42f,Paper);
        const auto KindId=DzExpedition::Products[K][R];
        const auto Specs=DzCombat::Stats(KindId);
        FString Desc=TEXT("Gotowy przedmiot trafi do plecaka");
        if(Specs.Damage>0)Desc=FString::Printf(TEXT("Obrażenia  %.0f     •     Koszt energii  %.0f"),Specs.Damage,Specs.Cost);
        if(SurvivalInventory::OrcGear(KindId))Desc=FString::Printf(TEXT("Ochrona tułowia    •    Trwałość  %d/3"),SurvivalInventory::Plates(KindId));
        if(SurvivalInventory::LocalMail(KindId))Desc=FString::Printf(TEXT("Redukcja obrażeń   %d%%"),SurvivalInventory::GuardPercent(KindId));
        if(SurvivalInventory::LocalWeapon(KindId))Desc=FString::Printf(TEXT("Obrażenia  %.0f     •     Koszt energii  %.1f"),Specs.Damage,Specs.Cost);
        if(SurvivalInventory::LocalShield(KindId)){
            Desc=FString::Printf(TEXT("Po bloku −%d%% obrażeń    •    Koszt −%d%%"),SurvivalInventory::BlockBonus(KindId),SurvivalInventory::EnergySaving(KindId));
            Label(FString::Printf(TEXT("Parada +%d ms    •    Biom poz. %d–%d"),SurvivalInventory::ParryMs(KindId),DzHabitat::Low(K),DzHabitat::High(K)),375,169,.92f,Gold);
        }
        if(SurvivalInventory::LocalBow(KindId)){
            Desc=FString::Printf(TEXT("Obrażenia %.0f   •   %.0f m/s   •   Energia %.1f"),Specs.Damage,DzCombat::Speed(KindId,1.f)/100.f,Specs.Cost);
            Label(FString::Printf(TEXT("Pełny naciąg +%d%%   •   Kolejny strzał po %.2f s"),SurvivalInventory::DrawBonus(KindId),Specs.Recovery),375,169,.88f,Gold);
        }
        Label(Desc,375,144,.94f,DzTree::Patina);
        if(SurvivalInventory::Grade(KindId)>=0)Label(FString::Printf(TEXT("Komplet   +%d%% obrażeń broni"),SurvivalInventory::PairPercent(KindId)),375,169,.92f,Gold);
        Label(TEXT("Z SAKWY"),375,200,.9f,Gold);
        Label(TEXT("MASZ / KOSZT"),656,200,.86f,Gold);
        Box(375,226,425,1,DzTree::Wire);
        int LineNo=0;
        for(int T=0;T<6;++T){
            const int Need=DzExpedition::Cost[R][T];
            if(!Need)continue;
            const int YPos=240+LineNo++*38;
            Label(UTF8_TO_TCHAR(DzLoot::Goods[K][T]),375,YPos,1.04f,Paper);
            Label(FString::Printf(TEXT("%d  /  %d"),Stock[T],Need),660,YPos,1.03f,Stock[T]>=Need?DzTree::Patina:FLinearColor(1.f,.32f,.2f));
        }
        const bool Have=DzExpedition::ready(Hero.LocalGoods,K,R);
        Box(372,444,433,54,Have?Teal:DzTree::Shadow);
        Label(Have?TEXT("Enter    Wytwórz  1 szt."):TEXT("Brak składników"),398,458,1.12f,Have?Gold:Paper);
        Label(Hero.WorkshopNote,375,520,1.f,Gold);
        return;
    }

    const auto& Fog=Hero.Exploration;
    constexpr int Res=512;
    // Bake relief once. The heights come from the same triangles as the collision mesh.
    if(Relief.IsEmpty()){
        Relief.SetNumUninitialized(Res*Res);
        TArray<float> Heights;Heights.SetNumUninitialized(Res*Res);
        for(int V=0;V<Res;++V)for(int U=0;U<Res;++U)
            Heights[V*Res+U]=float(SurfaceZ(50000.-(V+.5)*100000./Res,(U+.5)*100000./Res-50000.));
        for(int V=0;V<Res;++V)for(int U=0;U<Res;++U){
            const int Idx=V*Res+U;
            const double North=50000.-(V+.5)*100000./Res,East=(U+.5)*100000./Res-50000.;
            const float Ht=Heights[Idx];
            const float Rise=Heights[FMath::Min(V+1,Res-1)*Res+FMath::Min(U+1,Res-1)]-Heights[FMath::Max(V-1,0)*Res+FMath::Max(U-1,0)];
            const float Level=FMath::Clamp((Ht+300.f)/1800.f,0.f,1.f);
            const float Tint=FMath::Clamp(.80f+Rise*.0045f,.52f,1.32f);
            const float Iso=FMath::Abs(Ht)>50 && FMath::Fmod(FMath::Abs(Ht),200.f)<12.f?.70f:1.f;
            const int Habitat=DzHabitat::At(North,East);
            static const FLinearColor BiomeTones[]={{.84f,.57f,.23f},{.16f,.53f,.52f},{.77f,.88f,.95f},{.55f,.34f,.65f},
                {.51f,.72f,.28f},{.12f,.4f,.24f},{.85f,.42f,.19f},{.76f,.29f,.42f},{.28f,.61f,.9f},{.54f,.34f,.26f}};
            FLinearColor Tone=FLinearColor::LerpUsingHSV(FLinearColor(.12f,.34f,.29f),FLinearColor(.86f,.72f,.42f),Level);
            if(Habitat>=0)Tone=Tone*.39f+BiomeTones[Habitat]*.61f;
            if(FMath::Min(FMath::Abs(North),FMath::Abs(East))<520.)Tone=FLinearColor(.79f,.68f,.44f);
            FColor Pixel=(Tone*(Tint*Iso)).ToFColor(false);Pixel.A=255;
            Relief[Idx]=Pixel;
        }
    }
    const uint32 CurrentCRC=FCrc::MemCrc32(Fog.bits,sizeof(Fog.bits));
    if(!TerrainMap || ChartCRC!=CurrentCRC){
        TArray<FColor> Pixels;Pixels.SetNumUninitialized(Res*Res);
        for(int V=0;V<Res;++V)for(int U=0;U<Res;++U){
            const int Idx=V*Res+U;
            const float Wave=FMath::Sin(U*.052f+V*.033f)+FMath::Cos(V*.08f+FMath::Sin(U*.063f)*2.f);
            const uint8 Mist=uint8(24+Wave*3);
            FColor Pixel(Mist-9,Mist+5,Mist+10,255);
            if(Fog.seen(U/2,V/2)){
                int Visible=0;
                for(int Dy=-2;Dy<=2;++Dy)for(int Dx=-2;Dx<=2;++Dx)
                    Visible+=int(Fog.seen(U/2+Dx,V/2+Dy));
                const auto& C=Relief[Idx];
                const int Blend=FMath::Clamp(2*Visible-25,0,25);
                Pixel=FColor((C.R*Blend+Pixel.R*(25-Blend))/25,(C.G*Blend+Pixel.G*(25-Blend))/25,(C.B*Blend+Pixel.B*(25-Blend))/25,255);
            }
            Pixels[Idx]=Pixel;
        }
        TerrainMap=UTexture2D::CreateTransient(Res,Res,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*4));
        if(TerrainMap){
            TerrainMap->NeverStream=true;TerrainMap->SRGB=true;TerrainMap->Filter=TF_Bilinear;TerrainMap->UpdateResource();
            ChartCRC=CurrentCRC;
        }
    }
    if(TerrainMap)DrawTexture(TerrainMap,X,Y,520*S,520*S,0,0,1,1);
    Box(536,0,1,520,DzTree::Wire);
    const auto Disc=[&](float A,float B,int Radius,FLinearColor C){
        for(int L=-Radius;L<=Radius;++L){
            const float Ext=FMath::Sqrt(float(Radius*Radius-L*L));
            Box(A-Ext,B+L,Ext*2+1,1.15f,C);
        }
    };
    const auto Dot=[&](FVector P,int Radius,FLinearColor C){
        if(Fog.visible(P.X,P.Y))Disc(DzFieldUI::MapCoord(P.Y,Radius),DzFieldUI::MapCoord(-P.X,Radius),Radius,C);
    };
    for(TActorIterator<ASurvivalBuildActor> It(GetWorld());It;++It)
        if(It->IsPlayerBuilt())Dot(It->GetActorLocation()-Land->ValleyOrigin,3,DzTree::Patina);
    if(Best>=0)Dot(Focus,4,Gold);
    const bool BagOpen=GetOwningPlayerController()->IsInputKeyDown(EKeys::LeftShift);
    const bool Known=Cursor::Cell(Hover) && Fog.visible(Cursor::North(Hover),Cursor::East(Hover));
    const int PreviewBiome=Known?DzHabitat::Nearest(Cursor::North(Hover),Cursor::East(Hover)):LocalBiome;
    if(BagOpen)for(int N=0;N<DzLoot::Nodes;++N){
        const auto Node=DzLoot::Spot(PreviewBiome,N);
        Dot(FVector(Node.x,Node.y,0),2,Hero.LocalGoods.wait[PreviewBiome][N]?DzTree::Wire:Gold);
    }
    if(Cursor::Cell(Hover)){
        Box(Cursor::X(Hover)-6,Cursor::Y(Hover),13,1,Paper);
        Box(Cursor::X(Hover),Cursor::Y(Hover)-6,1,13,Paper);
    }
    if(Hero.MiraBuilt){
        for(int K=0;K<DzHabitat::Count;++K){
            const int Step=Hero.Mira.After[K].Step;
            const auto& Family=Hero.Mira.Convoy[K];
            if(Family.Lost()==MiraRoad::People)continue;
            const auto Place=MiraRoad::Position(Family,K,Step,Hero.Mira.RoadMs[K],Family.Leader());
            const FVector LocalParty(Place.X,Place.Y,Place.Z);
            const FLinearColor Mark=Step==5?FLinearColor(.29f,.95f,.50f):Step==6?FLinearColor(.98f,.23f,.16f):Gold;
            if(Family.Urgent()>=0)Dot(LocalParty,10,FLinearColor(.90f,.02f,.08f));
            else if(Hero.ConvoyAlert[K]==2)Dot(LocalParty,8,FLinearColor(1.f,.23f,.03f));
            Dot(LocalParty,5,Ink);Dot(LocalParty,3,Mark);
        }
        const auto Aim=Hero.MiraDestination()-Land->ValleyOrigin;
        for(int RingStep=0;RingStep<24;RingStep++){
            double A=RingStep*UE_PI/12;
            Dot(Aim+FVector(FMath::Cos(A),FMath::Sin(A),0)*1800.,3,FLinearColor(1.f,.33f,.22f));
        }
    }
    if(Pin>=0){
        Disc(Cursor::X(Pin),Cursor::Y(Pin),6,Gold);
        Disc(Cursor::X(Pin),Cursor::Y(Pin),3,Ink);
    }
    const float PX=DzFieldUI::MapCoord(Here.Y,8),PY=DzFieldUI::MapCoord(-Here.X,8);
    const auto Heading=View.Vector().GetSafeNormal2D();
    DrawLine(X+PX*S,Y+PY*S,X+(PX+Heading.Y*16)*S,Y+(PY-Heading.X*16)*S,Paper,3*S);
    Disc(PX,PY,8,Ink);Disc(PX,PY,6,Paper);Disc(PX,PY,4,FLinearColor(.03f,.74f,.79f));
    Label(TEXT("Mapa doliny"),550,3,1.52f,Paper);
    Label(FString::Printf(TEXT("Odkryto  %.1f%%"),100.*Fog.known/65536.),550,48,1.12f,Gold);
    Label(TEXT("Północ"),0,-28,.91f,Gold);
    Label(TEXT("M    Zamknij      •      F    Warsztat      •      Lewy Shift    Sakwa"),0,540,.97f,Paper);
    Label(TEXT("LPM / Enter   Cel     •     Del   Usuń     •     Strzałki   Przesuń cel"),0,568,.88f,DzTree::Patina);
    Box(425,-19,52,2,Gold);Label(TEXT("100 m"),482,-27,.82f,Gold);
    Label(TEXT("Twoja pozycja"),575,97,.95f,Paper);
    Disc(558,105,4,FLinearColor(.03f,.74f,.79f));
    Label(FString::Printf(TEXT("N  %+.0f m     E  %+.0f m"),Here.X/100.,Here.Y/100.),550,127,1.f,Paper);
    Label(Territory(PreviewBiome),550,168,.91f,DzTree::Patina);
    if(BagOpen){
        Label(TEXT("SAKWA BIOMU"),550,208,1.15f,Gold);
        for(int B=0;B<DzLoot::Columns;++B){
            const int LootRow=267+B*33+(B>=3?35:0);
            if(B==0 || B==3)Label(B==0?TEXT("ZBIÓR U    •    1 z 2 + bonus"):TEXT("POLOWANIE    •    1 losowanie"),550,LootRow-27,.87f,DzTree::Patina);
            Label(UTF8_TO_TCHAR(DzLoot::Goods[PreviewBiome][B]),550,LootRow,.89f,Paper);
            Label(FString::Printf(TEXT("%d%%"),DzLoot::Chance[B]),709,LootRow,.85f,Gold);
            Label(FString::Printf(TEXT("x%d"),Hero.LocalGoods.stock[PreviewBiome][B]),757,LootRow,.83f,Paper);
        }
        Label(TEXT("20% polowań bez łupu"),550,510,.87f,Paper);
        Label(TEXT("Zwolnij Shift, aby wrócić"),550,548,.96f,Gold);
        return;
    }
    Label(TEXT("TROP ZASOBÓW"),550,205,.96f,Gold);
    for(int K=0;K<4;++K){
        if(Hover==100+K || Hero.Survey==K+2)Box(542,229+K*30,270,29,FLinearColor(.028f,.105f,.091f));
        Label(Targets[K+2],561,236+K*30,1,Hero.Survey==K+2?Gold:Paper);
    }
    Label(TEXT("Twój cel"),575,371,.94f,Paper);
    Disc(558,378,4,Gold);
    if(Cursor::Cell(Hover)){
        if(Known)Label(FString::Printf(TEXT("Wysokość   %.1f m"),SurfaceZ(Cursor::North(Hover),Cursor::East(Hover))/100.),550,408,.94f,Paper);
        else Label(TEXT("Teren nieodkryty"),550,408,.94f,DzTree::Patina);
    }
    if(Pin>=0)Label(FString::Printf(TEXT("Do celu   %.0f m"),(FVector(Cursor::North(Pin),Cursor::East(Pin),0)-Here).Size2D()/100.),550,451,1,Gold);
    Box(544,493,281,30,Hover==105?DzTree::Wire:DzTree::Shadow);
    Label(Guide,550,500,FMath::Min(.94f,31.f/FMath::Max(1,Guide.Len())),Gold);
    Label(TEXT("M / Esc / PPM    Zamknij mapę"),550,544,1.f,Gold);
}
