#include "SurvivalBrood.h"
#include "SurvivalArt.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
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
    for(int32 I=0;I<20;++I){
        auto* Part=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Shell%d"),I));
        Part->SetupAttachment(GetCapsuleComponent());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        if(Ball.Succeeded()) Part->SetStaticMesh(Ball.Object);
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
    for(int32 I=0;I<Pieces.Num();++I)
        SurvivalArt::Apply(*Pieces[I],I==2 || I==3?TEXT("Timber"):TEXT("Stone"));
    PoseLegs(0);
}

/** Lock the front pair high during the warning, cycle the rest by speed. */
void ASurvivalBrood::PoseLegs(float Dt)
{
    const double Speed=GetVelocity().Size2D();
    Stride+=Speed*Dt*.065;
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
