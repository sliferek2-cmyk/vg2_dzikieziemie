#include "SurvivalHUD.h"
#include "SurvivalHarvestActor.h"
#include "SurvivalResourceActor.h"
#include "SurvivalCharacter.h"
#include "SurvivalBuildActor.h"
#include "SurvivalSceneryActor.h"
#include "SurvivalValleyModel.h"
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
    const auto Sector=FString::Printf(TEXT("%c%d"),'A'+J,10-I);
    const auto Ink=FLinearColor(.012f,.026f,.022f,.96f),Paper=FLinearColor(.97f,.88f,.66f),Gold=FLinearColor(1.f,.64f,.18f);
    const float S=FMath::Min(Canvas->SizeY/800.f,Canvas->SizeX/1050.f);
    const float X=Canvas->SizeX*.5f-400*S,Y=Canvas->SizeY*.5f-280*S;
    const auto Box=[&](float A,float B,float W,float H,FLinearColor C){DrawRect(C,X+A*S,Y+B*S,W*S,H*S);};
    const auto Label=[&](const FString& T,float A,float B,float Size,FLinearColor C){DrawText(T,C,X+A*S,Y+B*S,nullptr,Size*S);};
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
    if(!Hero.Atlas){
        DrawRect(Ink,Canvas->SizeX*.5f-183,18,366,48);
        DrawText(FString::Printf(TEXT("Sektor %s    M  Mapa    U  Zbieraj    N  %+.0f m    E  %+.0f m"),*Sector,Here.X/100.,Here.Y/100.),Paper,Canvas->SizeX*.5f-172,24);
        DrawText(Guide,Gold,Canvas->SizeX*.5f-172,44);
        return;
    }
    Box(-24,-32,864,626,Ink);
    Box(-24,-32,864,3,Gold);
    constexpr float W=520.f,D=W/10;
    const FLinearColor Color[]={FLinearColor(.36f,.81f,.36f),FLinearColor(.8f,.77f,.64f),FLinearColor(.62f,.78f,.98f),FLinearColor(1.f,.43f,.21f)};
    const TCHAR* Names[]={TEXT("Sosny"),TEXT("Kamień i glina"),TEXT("Żelazo"),TEXT("Miedź i złoto")};
    const auto Symbol=[&](int Type,float A,float B){
        const auto C=Color[Type];
        if(Type==0){Box(A-1,B-4,2,11,C);Box(A-4,B-2,8,2,C);Box(A-6,B+2,12,2,C);}
        else if(Type==1) Box(A-4,B-4,8,8,C);
        else if(Type==2){Box(A-5,B-1,10,3,C);Box(A-1,B-5,3,11,C);}
        else {Box(A-4,B-4,3,9,C);Box(A+2,B-4,3,9,C);}
    };
    for(int A=0;A<10;++A){
        Label(FString::Chr('A'+A),22+A*D,-19,1,Paper);
        Label(FString::FromInt(A+1),-20,20+A*D,.94f,Paper);
        for(int B=0;B<10;++B){
            const int F=9-B;
            const float H=FMath::Clamp(float(Height(Hub(F),Hub(A))/1500.),0.f,1.f);
            const FLinearColor C(.04f+H*.17f,.128f+H*.07f,.077f+H*.044f);
            Box(A*D,B*D,D-1,D-1,(F==I && A==J)?FLinearColor(.31f,.23f,.09f):C);
            Symbol(Kind(F,A),A*D+26,B*D+26);
        }
    }
    Box(259,0,2,W,Paper);Box(0,259,W,2,Paper);
    const auto Dot=[&](FVector P,float Size,FLinearColor C){
        Box(260+P.Y*W/100000.-Size/2,260-P.X*W/100000.-Size/2,Size,Size,C);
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
    Dot(Here,13,Ink); Dot(Here,9,Gold);
    Label(TEXT("DZIKIE ZIEMIE"),550,4,1.55f,Paper);
    Label(TEXT("DOLINA    /    1 × 1 km"),550,39,1,Gold);
    Box(550,72,250,1,Paper);
    Label(TEXT("TWÓJ SEKTOR"),550,91,.9f,Paper);
    Label(Sector,550,112,2.1f,Gold);
    Label(FString::Printf(TEXT("N  %+.0f m     E  %+.0f m"),Here.X/100.,Here.Y/100.),550,154,1,Paper);
    Label(TEXT("GŁÓWNE ZASOBY"),550,206,.96f,Gold);
    for(int K=0;K<4;++K){Symbol(K,557,244+K*30);Label(Names[K],580,236+K*30,1,Paper);}
    Box(552,370,9,9,FLinearColor(.32f,.92f,.95f));Label(TEXT("Twoje budowle"),580,366,1,Paper);
    Label(TEXT("Pakunki w środku każdego pola."),550,422,.94f,Paper);
    Label(TEXT("U   Zbierz w promieniu 2,5 m"),550,447,.94f,Paper);
    Label(TEXT("5   Topór      6   Kilof"),550,472,.94f,Paper);
    Label(Guide,550,500,.94f,Gold);
    Label(TEXT("Północ u góry     /     1 pole = 100 m"),0,544,1,Paper);
    Label(TEXT("M    Zamknij mapę"),550,544,1.05f,Gold);
}
