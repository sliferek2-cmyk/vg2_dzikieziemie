#include "SurvivalMineLift.h"
#include "SurvivalMineMotionModel.h"
#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "UObject/ConstructorHelpers.h"

/** Construct on a static reference frame. All moving parts are child components. */
ASurvivalMineLift::ASurvivalMineLift()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PrePhysics;
    Root=CreateDefaultSubobject<USceneComponent>(TEXT("ShaftOrigin")); SetRootComponent(Root);
    Platform=MakeBox(TEXT("Platform"),Root,FVector(0,0,-12),FVector(195,195,12));
    Platform->CanCharacterStepUpOn=ECB_Yes;
    FloorVisual=MakeCube(TEXT("FloorFallback"),Platform,FVector::ZeroVector,FVector(390,390,24),false);
    CabinVisual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CabinVisual"));
    CabinVisual->SetupAttachment(Platform); CabinVisual->SetRelativeLocation(FVector(0,0,12));
    CabinVisual->SetMobility(EComponentMobility::Movable);
    CabinVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MakeBox(TEXT("CageNorth"),Platform,FVector(0,185,132),FVector(195,9,120));
    MakeBox(TEXT("CageSouth"),Platform,FVector(0,-185,132),FVector(195,9,120));
    MakeBox(TEXT("CageRoof"),Platform,FVector(0,0,263),FVector(195,195,10));
    FallbackRails.Add(MakeCube(TEXT("NorthFallback"),Platform,FVector(0,185,132),FVector(390,18,240),false));
    FallbackRails.Add(MakeCube(TEXT("SouthFallback"),Platform,FVector(0,-185,132),FVector(390,18,240),false));
    FallbackRails.Add(MakeCube(TEXT("RoofFallback"),Platform,FVector(0,0,263),FVector(390,390,20),false));
    CabinWest=MakeCube(TEXT("CabinWest"),Platform,FVector(-185,0,132),FVector(18,350,240),true);
    CabinEast=MakeCube(TEXT("CabinEast"),Platform,FVector(185,0,132),FVector(18,350,240),true);
    DockTop=MakeCube(TEXT("TopDockGate"),Root,FVector(-220,0,3120),FVector(18,440,240),true);
    DockBottom=MakeCube(TEXT("BottomDockGate"),Root,FVector(220,0,120),FVector(18,440,240),true);
    WinchPivot=CreateDefaultSubobject<USceneComponent>(TEXT("WinchPivot"));
    WinchPivot->SetupAttachment(Root);WinchPivot->SetRelativeLocation(FVector(0,0,3615));
    auto* Drum=MakeCylinder(TEXT("WinchDrum"),WinchPivot);
    Drum->SetRelativeRotation(FRotator(0,0,90));Drum->SetRelativeScale3D(FVector(.9,.9,.45));
    MakeCube(TEXT("WinchSpokeHorizontal"),WinchPivot,FVector(0,-29,0),FVector(135,9,9),false);
    MakeCube(TEXT("WinchSpokeVertical"),WinchPivot,FVector(0,-29,0),FVector(9,9,135),false);
    Rope=MakeCylinder(TEXT("WinchRope"),Root);
    UpdateMechanism();
}
/** Cube mesh in centimetres, with explicit collision and mobility. */
UStaticMeshComponent* ASurvivalMineLift::MakeCube(const TCHAR* Name,USceneComponent* Parent,FVector Loc,FVector Size,bool bCollide)
{
    auto* C=CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));C->SetupAttachment(Parent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cube.Succeeded()) C->SetStaticMesh(Cube.Object);
    C->SetMobility(EComponentMobility::Movable); C->SetRelativeLocation(Loc); C->SetRelativeScale3D(Size/100.0);
    C->SetCollisionProfileName(bCollide?TEXT("BlockAll"):TEXT("NoCollision"));
    C->SetGenerateOverlapEvents(false); C->CanCharacterStepUpOn=ECB_No;
    return C;
}
/** Invisible physics box, used for the actual cabin, independent of decorative mesh. */
UBoxComponent* ASurvivalMineLift::MakeBox(const TCHAR* Name,USceneComponent* Parent,FVector Loc,FVector Half)
{
    auto* C=CreateDefaultSubobject<UBoxComponent>(FName(Name)); C->SetupAttachment(Parent);
    C->SetMobility(EComponentMobility::Movable);C->SetRelativeLocation(Loc);C->SetBoxExtent(Half);
    C->SetCollisionProfileName(TEXT("BlockAll"));C->SetGenerateOverlapEvents(false);
    C->CanCharacterStepUpOn=ECB_No;return C;
}
/** Assign optional artistic cabin and keep fallback usable if import is absent. */
void ASurvivalMineLift::BeginPlay()
{
    Super::BeginPlay();
    if(!Lift.Configure(bDeepShaft?6000.:3000.)){bFaulted=true;return;}
    DockTop->SetRelativeLocation(FVector(-220,0,Lift.Travel+120));
    WinchPivot->SetRelativeLocation(FVector(0,0,Lift.Travel+615));
    UpdateMechanism();
    if(CabinVisual->GetStaticMesh()){
        FloorVisual->SetVisibility(false);
        for(const auto& C:FallbackRails) C->SetVisibility(false);
    }
    ApplyGates();
}
/** A closed gate is both visible and physically blocking. */
void ASurvivalMineLift::SetGate(UStaticMeshComponent* Gate,bool bOpen)
{
    Gate->SetVisibility(!bOpen);Gate->SetCollisionEnabled(bOpen?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryAndPhysics);
}
/** Only the correct dock and cabin gate may be open simultaneously. */
void ASurvivalMineLift::ApplyGates()
{
    // During closing delay, leave the prior dock open until the threshold is clear.
    const bool bWait=Lift.Mode==DzMineLift::Phase::Closing;
    const bool bBottom=Lift.BottomOpen() || (bWait && Lift.Pos==0);
    const bool bTop=Lift.TopOpen() || (bWait && Lift.Pos==Lift.Travel);
    SetGate(DockBottom,bBottom);SetGate(CabinEast,bBottom);
    SetGate(DockTop,bTop);SetGate(CabinWest,bTop);
}
/** Query character capsules at gate apertures before closing; no overlap delegates. */
bool ASurvivalMineLift::GatesClear() const
{
    if(!GetWorld()) return false;
    FCollisionObjectQueryParams Objects(ECC_Pawn);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(MineLiftGate),false,this);
    for(const auto* G:{CabinWest.Get(),CabinEast.Get(),DockTop.Get(),DockBottom.Get()}){
        const FVector Half=G->GetRelativeScale3D()*50.0+FVector(12,5,5);
        if(GetWorld()->OverlapAnyTestByObjectType(G->GetComponentLocation(),G->GetComponentQuat(),Objects,FCollisionShape::MakeBox(Half),Params)) return false;
    }
    return true;
}
/** Position in local shaft frame; caller must stand near actual threshold or cabin. */
int32 ASurvivalMineLift::InteractionZone(const ACharacter& Character) const
{
    const FVector P=GetActorTransform().InverseTransformPosition(Character.GetActorLocation());
    const double Feet=P.Z-Character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if(FMath::Abs(P.X)<165 && FMath::Abs(P.Y)<165 && FMath::Abs(Feet-Lift.Pos)<35) return 2;
    if(P.X>=225 && P.X<=390 && FMath::Abs(P.Y)<210 && FMath::Abs(Feet)<45) return 0;
    if(P.X<=-225 && P.X>=-390 && FMath::Abs(P.Y)<210 && FMath::Abs(Feet-Lift.Travel)<45) return 1;
    return -1;
}
/** Standalone only: do not introduce unsynchronized movement into LAN. */
FString ASurvivalMineLift::TryOperate(const ACharacter& Character)
{
    if(GetNetMode()!=NM_Standalone || !HasAuthority())return TEXT("Mine lift: solo test only");
    if(bFaulted)return TEXT("Lift stopped - restart test map");
    const int32 Zone=InteractionZone(Character);
    if(Zone<0)return TEXT("Approach the dock gate or stand inside the cabin");
    if(Lift.Mode!=DzMineLift::Phase::Docked)return TEXT("Lift busy");
    const bool bTop=Zone==2?Lift.BottomOpen():Zone==1;
    if(!Lift.Request(bTop))return TEXT("Cabin at this floor - step inside");
    return TEXT("Lift requested - keep the gates clear");
}
/** Text displayed by existing HUD interaction trace. */
FString ASurvivalMineLift::Describe() const
{
    if(GetNetMode()!=NM_Standalone)return TEXT("Mine lift - solo test only");
    if(bFaulted)return TEXT("Lift stopped - restart test map");
    return Lift.Mode==DzMineLift::Phase::Docked?TEXT("[E] Call lift / ride from inside"):TEXT("Lift moving or closing gates");
}
/** Sweep platform, confirm actual position rather than assuming success. */
void ASurvivalMineLift::MovePlatform(double Desired)
{
    const double Delta=Desired-Lift.Pos;
    if(FMath::Abs(Delta)<.00001)return;
    FHitResult Hit;
    Platform->MoveComponent(GetActorTransform().TransformVectorNoScale(FVector(0,0,Delta)),
        Platform->GetComponentQuat(),true,&Hit,MOVECOMP_NoFlags,ETeleportType::None);
    const double Actual=Platform->GetRelativeLocation().Z+12;
    if(!Lift.Confirm(Actual)){bFaulted=true;UE_LOG(LogTemp,Error,TEXT("Mine lift position outside permitted travel"));}
}
/** State model advances only after doors are clear; gate interlock precedes motion. */
void ASurvivalMineLift::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(GetNetMode()!=NM_Standalone || bFaulted || Lift.Mode==DzMineLift::Phase::Docked)return;
    const bool bClear=GatesClear();
    const double Desired=Lift.Advance(FMath::Min(DeltaSeconds,.05f),bClear);
    ApplyGates();
    MovePlatform(Desired);
    if(!bFaulted){ApplyGates();UpdateMechanism();}
}

/** Cosmetic cylinder only; it cannot interfere with capsule/shaft collision. */
UStaticMeshComponent* ASurvivalMineLift::MakeCylinder(const TCHAR* Name,USceneComponent* Parent)
{
    auto* C=CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));C->SetupAttachment(Parent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if(Cylinder.Succeeded())C->SetStaticMesh(Cylinder.Object);
    C->SetMobility(EComponentMobility::Movable);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetGenerateOverlapEvents(false);return C;
}

/** Rotate inside the authored stationary guide ring and keep the cable attached to the roof. */
void ASurvivalMineLift::UpdateMechanism()
{
    if(!Rope||!WinchPivot)return;
    const auto P=DzMineMotion::Winch(Lift.Pos,Lift.Travel);
    Rope->SetRelativeLocation(FVector(0,0,P.CenterZ));
    Rope->SetRelativeScale3D(FVector(.055,.055,P.Length/100.));
    WinchPivot->SetRelativeRotation(FRotator(P.Angle,0,0));
}
