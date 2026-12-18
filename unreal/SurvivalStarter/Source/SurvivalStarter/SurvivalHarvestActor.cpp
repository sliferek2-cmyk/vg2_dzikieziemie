#include "SurvivalHarvestActor.h"
#include "SurvivalInventoryComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

using namespace SurvivalHarvest;

/** Sets up a trunk, crown and rock using engine primitives only. */
ASurvivalHarvestActor::ASurvivalHarvestActor()
{
    PrimaryActorTick.bCanEverTick=true;
    Base=CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
    SetRootComponent(Base);
    Trunk=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trunk"));
    Crown=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Crown"));
    Rock=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Rock"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(Cylinder.Succeeded()) Trunk->SetStaticMesh(Cylinder.Object);
    if(Sphere.Succeeded()) {Crown->SetStaticMesh(Sphere.Object); Rock->SetStaticMesh(Sphere.Object);}
    for(UStaticMeshComponent* Mesh : {Trunk.Get(),Crown.Get(),Rock.Get()}) {
        Mesh->SetupAttachment(Base);
        Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    }
    Trunk->SetRelativeScale3D(FVector(.32,.32,2.4));
    Crown->SetRelativeScale3D(FVector(1.3));
    Rock->SetRelativeScale3D(FVector(1.2,1.1,.85));
}

/** Applies the editor-configured type after spawn. */
void ASurvivalHarvestActor::BeginPlay()
{
    Super::BeginPlay();
    Model=Node(bRock?Kind::Rock:Kind::Tree);
    RefreshVisual();
}

/** Prevents hidden meshes blocking an interaction trace. */
void ASurvivalHarvestActor::SetMeshActive(UStaticMeshComponent& Mesh,bool Active)
{
    Mesh.SetVisibility(Active);
    Mesh.SetCollisionEnabled(Active?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
}

/** Draws an interpolated tilt and reduced debris without simulating rigid bodies. */
void ASurvivalHarvestActor::RefreshVisual()
{
    const Phase P=Model.GetPhase();
    const bool Tree=!bRock;
    SetMeshActive(*Trunk,Tree && P!=Phase::Depleted);
    SetMeshActive(*Crown,Tree && (P==Phase::Standing || P==Phase::Falling));
    SetMeshActive(*Rock,bRock && P!=Phase::Depleted);
    if(Tree) {
        const double Alpha=P==Phase::Standing?0. : P==Phase::Falling?1.-Model.GetTimer()/SettleSeconds:1.;
        const double Angle=FMath::Clamp(Alpha,0.,1.)*1.5707963267948966;
        const FVector Axis(FMath::Sin(Angle),0.,FMath::Cos(Angle));
        const double Length=P==Phase::Debris?90.:240.;
        Trunk->SetRelativeScale3D(FVector(.32,.32,Length/100.));
        Trunk->SetRelativeLocation(Axis*(Length*.5)+FVector(0,0,18.*Alpha));
        Trunk->SetRelativeRotation(FQuat(FVector::YAxisVector,Angle));
        Crown->SetRelativeLocation(Axis*225.+FVector(0,0,18.*Alpha));
    } else {
        const double Scale=P==Phase::Debris?.5:P==Phase::Falling?.75:1.;
        Rock->SetRelativeScale3D(FVector(1.2,1.1,.85)*Scale);
        Rock->SetRelativeLocation(FVector(0,0,42.5*Scale));
    }
}

/** Avoids regenerating a resource on the position of a nearby player. */
bool ASurvivalHarvestActor::IsOccupied() const
{
    if(!GetWorld()) return false;
    for(TActorIterator<APawn> It(GetWorld()); It; ++It)
        if(FVector::DistSquared2D(It->GetActorLocation(),GetActorLocation())<FMath::Square(90.)) return true;
    return false;
}

/** Runs resource timers only on authority; this prototype is solo, not replicated. */
void ASurvivalHarvestActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!HasAuthority()) return;
    const Phase Before=Model.GetPhase();
    Model.Advance(DeltaSeconds,Before==Phase::Depleted && IsOccupied());
    if(Before==Phase::Falling || Before!=Model.GetPhase()) RefreshVisual();
}

/** Performs a legal tool action, with no direct inventory credit. */
FString ASurvivalHarvestActor::Strike(Tool Equipped)
{
    if(!HasAuthority()) return TEXT("Resource action requires authority");
    const Result R=Model.Strike(Equipped);
    RefreshVisual();
    if(R==Result::WrongTool) return bRock?TEXT("Select pickaxe (6)"):TEXT("Select axe (5)");
    if(R==Result::Wait) return TEXT("Wait for resource to settle");
    if(R==Result::Empty) return TEXT("Collect debris with E");
    return Describe();
}

/** Transfers all loot or leaves it untouched when backpack capacity is insufficient. */
FString ASurvivalHarvestActor::Collect(USurvivalInventoryComponent& Inventory)
{
    if(!HasAuthority()) return TEXT("Resource action requires authority");
    const int32 Count=Model.GetLoot();
    const Result R=Inventory.CollectHarvest(Model);
    RefreshVisual();
    if(R==Result::Full) return TEXT("Backpack full - loot remains");
    if(R==Result::Wait) return TEXT("Wait for resource to settle");
    if(R==Result::Empty) return TEXT("Use the appropriate tool first");
    return bRock?FString::Printf(TEXT("Collected %d stone"),Count):FString::Printf(TEXT("Collected %d wood, bark and branch"),Count);
}

/** Reports actionable state rather than a misleading generic pickup prompt. */
FString ASurvivalHarvestActor::Describe() const
{
    switch(Model.GetPhase()) {
        case Phase::Standing: return FString::Printf(TEXT("%s | %d hits left"),bRock?TEXT("Rock"):TEXT("Tree"),Model.GetRemaining());
        case Phase::Falling: return bRock?TEXT("Rock breaking..."):TEXT("Tree falling...");
        case Phase::Fallen: return FString::Printf(TEXT("Fallen trunk | %d cuts left | %d bundles"),Model.GetRemaining(),Model.GetLoot());
        case Phase::Debris: return FString::Printf(TEXT("Debris | %d %s | E collect"),Model.GetLoot(),bRock?TEXT("stone"):TEXT("bundles"));
        default: return TEXT("Regrowing");
    }
}
