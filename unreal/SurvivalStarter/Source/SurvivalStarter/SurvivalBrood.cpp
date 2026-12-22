#include "SurvivalBrood.h"
#include "SurvivalArt.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

/** Give the procedural body a single damage and movement volume. */
ASurvivalBrood::ASurvivalBrood()
{
    GetCapsuleComponent()->InitCapsuleSize(55.f,61.f);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    auto* Move=GetCharacterMovement();
    Move->bRunPhysicsWithNoController=true;
    Move->MaxWalkSpeed=265.f;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Spike(TEXT("/Engine/BasicShapes/Cone.Cone"));
    for(int32 I=0;I<40;++I){
        auto* Part=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Shell%d"),I));
        Part->SetupAttachment(GetCapsuleComponent());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        if(Ball.Succeeded()) Part->SetStaticMesh(I>=20 && Spike.Succeeded()?Spike.Object:Ball.Object);
        Part->SetVisibility(I<20);
        Pieces.Add(Part);
    }
    Pieces[0]->SetRelativeLocation(FVector(-21,0,1));
    Pieces[0]->SetRelativeScale3D(FVector(.94,.8,.76));
    Pieces[1]->SetRelativeLocation(FVector(30,0,-8));
    Pieces[1]->SetRelativeScale3D(FVector(.6,.64,.52));
    for(int32 I=2;I<4;++I){
        Pieces[I]->SetRelativeLocation(FVector(53,I==2?-12:12,-2));
        Pieces[I]->SetRelativeScale3D(FVector(.15));
    }
}

/** Stretch a unit sphere between two adjacent leg joints. */
static void DzLegSpan(UStaticMeshComponent* Piece,FVector A,FVector B,double Width)
{
    Piece->SetRelativeLocationAndRotation((A+B)*.5,(B-A).Rotation());
    Piece->SetRelativeScale3D(FVector((B-A).Size()*.011,Width,Width));
}

/** Use existing materials without requiring a new cooked skeletal asset. */
void ASurvivalBrood::BeginPlay()
{
    Super::BeginPlay();
    for(int32 I=0;I<20;++I)
        SurvivalArt::Apply(*Pieces[I],I==2 || I==3?TEXT("Timber"):TEXT("Stone"));
    PoseLegs(0);
}

/** Lock the front pair high during the warning, cycle the rest by speed. */
void ASurvivalBrood::PoseLegs(float Dt)
{
    const double Speed=GetVelocity().Size2D();
    Stride+=Speed*Dt*.065;
    Pulse+=Dt;
    const double Motion=FMath::Min(1.,Speed/180.);
    const double Raise=Brain.Telegraph?FMath::Clamp(1.-Brain.Delay/DzCombat::Traits(Brain.Form).Warning,0.,1.):0.;
    switch(Brain.Form){
    case DzCombat::Species::Hound:HoundPose(Motion,Raise);return;
    case DzCombat::Species::Warden:WardenPose(Motion,Raise);return;
    case DzCombat::Species::Wraith:WraithPose(Raise);return;
    default:break;
    }
    for(int32 I=0;I<8;++I){
        const int32 Row=I/2;
        const double Side=I%2?1.:-1., X=1.5-Row;
        const double Phase=Stride+((Row+I%2)%2)*PI;
        const double Load=FMath::Min(1.,Speed/180.);
        const double Lift=Brain.Telegraph && Row==0?65.:Load*FMath::Max(0.,FMath::Sin(Phase))*19.;
        const FVector Hip(X*15,Side*22,-8);
        const FVector Knee(X*39,Side*62,22+Lift*.5);
        const FVector Foot(X*58+Load*FMath::Cos(Phase)*18,Side*(95-13*FMath::Abs(X)),-60+Lift);
        DzLegSpan(Pieces[4+2*I],Hip,Knee,.125);
        DzLegSpan(Pieces[5+2*I],Knee,Foot,.082);
    }
}

/** One shared localized name for each HUD and selection entry. */
const TCHAR* ASurvivalBrood::Title(DzCombat::Species Form)
{
    switch(Form){
    case DzCombat::Species::Hound:return TEXT("Ogar otchłani");
    case DzCombat::Species::Warden:return TEXT("Rogaty strażnik");
    case DzCombat::Species::Wraith:return TEXT("Widmo");
    default:return TEXT("Pająk");
    }
}

/** Announce the locked attack before damage is evaluated. */
const TCHAR* ASurvivalBrood::Warning() const
{
    switch(Brain.Form){
    case DzCombat::Species::Hound:return TEXT("KŁY!");
    case DzCombat::Species::Warden:return TEXT("ZMIAŻDŻENIE!");
    case DzCombat::Species::Wraith:return TEXT("WYSSANIE!");
    default:return TEXT("Ugryzienie!");
    }
}

/** Reuse the cooked engine shape material. Only three color instances per enemy. */
void ASurvivalBrood::Configure(DzCombat::Species Form)
{
    Brain.Reset(Form);
    GetCharacterMovement()->MaxWalkSpeed=DzCombat::Traits(Form).Speed;
    if(Form==DzCombat::Species::Spider) return;
    const bool Giant=Form==DzCombat::Species::Warden;
    const bool Ghost=Form==DzCombat::Species::Wraith;
    const float Half=Giant?116.f:Ghost?94.f:61.f;
    AddActorWorldOffset(FVector(0,0,Half-61.f));
    GetCapsuleComponent()->SetCapsuleSize(Giant?68.f:Ghost?43.f:55.f,Half);
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SurvivalArt/TreeWind/M_Brood.M_Brood"));
    if(!Surface) Surface=Pieces[20]->GetMaterial(0);
    const auto Tint=[&](FLinearColor Shade){
        auto* Mat=UMaterialInstanceDynamic::Create(Surface,this);
        if(Mat){
            Mat->SetVectorParameterValue(TEXT("BroodTint"),Shade);
            Mat->SetVectorParameterValue(TEXT("BroodGlow"),Shade.GetMax()>1.f?Shade:FLinearColor::Black);
        }
        return Mat;
    };
    auto* Hide=Tint(Ghost?FLinearColor(.028f,.018f,.074f):Giant?FLinearColor(.064f,.042f,.037f):FLinearColor(.024f,.018f,.024f));
    auto* Horn=Tint(Ghost?FLinearColor(.32f,.42f,.44f):FLinearColor(.48f,.33f,.18f));
    auto* Eye=Tint(Ghost?FLinearColor(.04f,3.f,5.f):FLinearColor(5.f,.09f,.012f));
    for(int32 I=0;I<Pieces.Num();++I){
        Pieces[I]->SetVisibility(false);
        Pieces[I]->SetMaterial(0,I==2 || I==3?Eye:I>=20 && I<26?Horn:Hide);
    }
    PoseLegs(0);
}

/** Set dimensions as diameters relative to the engine's one-metre primitive. */
void ASurvivalBrood::Shape(int32 Index,FVector At,FVector Size,FRotator Turn)
{
    auto* Part=Pieces[Index].Get();
    Part->SetVisibility(true);
    Part->SetRelativeLocationAndRotation(At,Turn);
    Part->SetRelativeScale3D(Size*.01);
}

/** Alternate diagonal legs and expose the lower jaw before the bite. */
void ASurvivalBrood::HoundPose(double Load,double Lift)
{
    const double Bob=3*Load*FMath::Sin(2*Stride);
    const double Head=24+Bob+15*Lift;
    Shape(0,{-7,0,2+Bob},{119,54,60});
    Shape(1,{43,0,Head},{57,54,54});
    Shape(4,{72,0,Head-6},{43,32,22});
    Shape(5,{69,0,Head-19-11*Lift},{41,28,12},FRotator(-24*Lift,0,0));
    Shape(6,{-77,0,12+Bob},{65,11,12},FRotator(-22,13*FMath::Sin(Pulse*6),0));
    Shape(7,{23,0,14+Bob},{58,69,72});
    for(int32 J=0;J<2;++J){
        const double Side=J?1.:-1.;
        Shape(2+J,{65,Side*14,Head+5},{9,12,6},FRotator(0,0,Side*18));
        Shape(20+J,{78,Side*10,Head-19},{8,7,21},FRotator(0,0,180));
        Shape(26+J,{36,Side*17,Head+29},{20,16,38},FRotator(16,0,Side*18));
        Shape(22+J,{21,Side*24,Head+23},{14,14,39},FRotator(44,0,Side*25));
    }
    for(int32 I=0;I<4;++I){
        const double X=I<2?32.:-42.,Y=I%2?19.:-19.;
        const double Step=Stride+((I%2)^(I/2))*PI;
        const FVector Hip(X,Y,Bob),Knee(X+(I<2?-6.:10.),Y,-29+Load*6*FMath::Sin(Step));
        const FVector Foot(X+Load*18*FMath::Cos(Step),Y,-56+Load*16*FMath::Max(0.,FMath::Sin(Step)));
        for(int32 K=0;K<2;++K) Pieces[8+I*2+K]->SetVisibility(true);
        DzLegSpan(Pieces[8+I*2],Hip,Knee,.24);
        DzLegSpan(Pieces[9+I*2],Knee,Foot,.13);
        Shape(16+I,Foot,{26,16,12});
    }
}

/** Lift two heavy fists and crown the brow with outward-swept horns. */
void ASurvivalBrood::WardenPose(double Load,double Lift)
{
    const double Bob=Load*5*FMath::Sin(Stride);
    Shape(0,{0,0,13+Bob},{88,119,124});
    Shape(1,{25,0,69+Bob},{65,67,72});
    Shape(4,{48,0,54+Bob},{38,55,33});
    Shape(5,{0,0,-24+Bob},{70,83,60});
    for(int32 I=0;I<2;++I){
        const double Side=I?1.:-1.,Step=Stride*.55+PI*I;
        Shape(2+I,{55,Side*13,75+Bob},{9,15,7},FRotator(0,0,Side*20));
        Shape(20+I,{16,Side*47,97+Bob},{26,26,79},FRotator(13,0,Side*48));
        Shape(22+I,{60,Side*18,59+Bob},{10,10,26});
        Shape(26+I,{0,Side*62,72+Bob},{28,32,62},FRotator(21,0,Side*30));
        const FVector Shoulder(0,Side*58,40+Bob);
        const FVector Elbow(7+30*Lift,Side*82,4+Bob+69*Lift);
        const FVector Fist(35+22*Lift,Side*(74-27*Lift),-31+Bob+141*Lift);
        const FVector Foot(Load*24*FMath::Cos(Step),Side*30,-104+Load*14*FMath::Max(0.,FMath::Sin(Step)));
        Shape(6+I,Shoulder,{66,63,61});
        Shape(8+I,Fist,{46,43,51});
        Shape(10+I,Foot,{55,37,25});
        for(int32 K=0;K<3;++K) Pieces[12+I*3+K]->SetVisibility(true);
        DzLegSpan(Pieces[12+I*3],Shoulder,Elbow,.44);
        DzLegSpan(Pieces[13+I*3],Elbow,Fist,.38);
        DzLegSpan(Pieces[14+I*3],FVector(0,Side*24,-24),Foot,.44);
    }
}

/** A bone mask inside a hood, trailing ribbons and reaching clawed hands. */
void ASurvivalBrood::WraithPose(double Lift)
{
    const double Bob=7*FMath::Sin(Pulse*3.4);
    Shape(0,{0,0,13+Bob},{55,75,97});
    Shape(1,{3,0,60+Bob},{58,62,69});
    Shape(4,{25,0,56+Bob},{24,46,53});
    Shape(20,{34,0,57+Bob},{21,40,49},FRotator(0,0,180));
    for(int32 I=0;I<2;++I){
        const double Side=I?1.:-1.;
        Shape(2+I,{43,Side*8,61+Bob},{7,11,6},FRotator(0,0,Side*23));
        const FVector Palm(30+47*Lift,Side*(60-30*Lift),16+Bob+27*Lift);
        Shape(5+I,Palm,{21,18,26});
        Pieces[7+I]->SetVisibility(true);
        DzLegSpan(Pieces[7+I],FVector(0,Side*25,36+Bob),Palm,.23);
        for(int32 J=0;J<2;++J)
            Shape(21+2*I+J,Palm+FVector(13,Side*(J*11-6),-4),{6,6,36},FRotator(-106,0,0));
    }
    for(int32 I=0;I<9;++I){
        const double Phase=Pulse*3+I;
        Shape(26+I,{-15.+7*FMath::Cos(Phase),(I-4)*8.,-28+Bob+7*FMath::Sin(Phase)},
            {39,18,103},FRotator(154+9*FMath::Cos(Phase),0,(I-4)*-5.));
    }
}
