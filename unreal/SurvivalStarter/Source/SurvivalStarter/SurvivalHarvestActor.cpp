#include "SurvivalHarvestActor.h"
#include "SurvivalFelling.h"
#include "Net/UnrealNetwork.h"
#include "SurvivalWorldModel.h"
#include "SurvivalArt.h"
#include "SurvivalInventoryComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

using namespace SurvivalHarvest;

/** Sets up a trunk, crown and rock using engine primitives only. */
ASurvivalHarvestActor::ASurvivalHarvestActor()
{
    bReplicates=true;
    SetReplicateMovement(true);
    PrimaryActorTick.bCanEverTick=true;
    Base=CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
    SetRootComponent(Base);
    Trunk=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trunk"));
    Crown=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Crown"));
    Rock=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Rock"));
    CrownA=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrownA"));
    CrownB=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrownB"));
    RockA=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RockA"));
    RockB=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RockB"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Stump=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stump"));
    Stump->SetupAttachment(Base);
    Stump->SetRelativeScale3D(FVector(.46,.46,.32));
    Stump->SetRelativeLocation(FVector(0,0,16));
    Stump->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Stump->SetVisibility(false);
    if(Cylinder.Succeeded()){
        Trunk->SetStaticMesh(Cylinder.Object);
        Stump->SetStaticMesh(Cylinder.Object);
    }
    if(Sphere.Succeeded()) for(UStaticMeshComponent* Mesh : {Crown.Get(),Rock.Get(),CrownA.Get(),CrownB.Get(),RockA.Get(),RockB.Get()}) Mesh->SetStaticMesh(Sphere.Object);
    for(UStaticMeshComponent* Mesh : {Trunk.Get(),Crown.Get(),Rock.Get(),CrownA.Get(),CrownB.Get(),RockA.Get(),RockB.Get()}) {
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
    if(!HasAuthority() && NetNode.Num()){GladeBasis=SurvivalArt::GladeRotation();OnRepNode();return;}
    Model=Node(!bRock?Kind::Tree:Mineral==1?Kind::Iron:Mineral==2?Kind::Copper:Kind::Rock);
    UpdateMaterials();
    GladeBasis=SurvivalArt::GladeRotation();
    // Keep the main sphere and trunk for reliable harvesting collision.
    if(!bRock) bPine=SurvivalArt::ApplyGlade(*Crown,TEXT("GladePine"),TEXT("Leaves"));
    else {
        SurvivalArt::ApplyGlade(*RockA,TEXT("GladeRock"),TEXT("Stone"));
        SurvivalArt::ApplyGlade(*RockB,Mineral?TEXT("GladeOre"):TEXT("GladeRock"),
            Mineral==1?TEXT("IronOre"):Mineral==2?TEXT("CopperOre"):TEXT("Stone"));
    }
    RefreshVisual();
}

/** Assign distinct bark, foliage, stone and exposed ore colors using engine materials. */
void ASurvivalHarvestActor::UpdateMaterials()
{
    const TCHAR* Ore=Mineral==1?TEXT("IronOre"):Mineral==2?TEXT("CopperOre"):TEXT("Stone");
    const auto Tint=[](UStaticMeshComponent& Mesh,const TCHAR* Surface,const FLinearColor& Color) {
        if(SurvivalArt::Apply(Mesh,Surface)) return;
        if(auto* Mat=Mesh.CreateDynamicMaterialInstance(0)) Mat->SetVectorParameterValue(TEXT("Color"),Color);
    };
    if(!bRock){
        Tint(*Trunk,TEXT("PineLog"),FLinearColor(.22f,.095f,.035f));
        SurvivalArt::Apply(*Stump,TEXT("PineLog"));
    }
    Tint(*Crown,TEXT("Leaves"),FLinearColor(.08f,.28f,.075f));
    Tint(*CrownA,TEXT("Leaves"),FLinearColor(.12f,.40f,.085f));
    Tint(*CrownB,TEXT("Leaves"),FLinearColor(.055f,.19f,.055f));
    Tint(*Rock,TEXT("Stone"),FLinearColor(.36f,.38f,.37f));
    const FLinearColor Fallback=Mineral==1?FLinearColor(.62f,.19f,.10f):Mineral==2?FLinearColor(.16f,.60f,.38f):FLinearColor(.30f,.34f,.37f);
    Tint(*RockA,Ore,Fallback); Tint(*RockB,Ore,Fallback);
}

/** Resource label remains consistent with the harvest model. */
FString ASurvivalHarvestActor::ResourceName() const
{
    return !bRock?TEXT("Tree"):Mineral==1?TEXT("Iron ore"):Mineral==2?TEXT("Copper ore"):TEXT("Stone");
}

/** Prevents hidden meshes blocking an interaction trace. */
void ASurvivalHarvestActor::SetMeshActive(UStaticMeshComponent& Mesh,bool Active)
{
    Mesh.SetVisibility(Active);
    Mesh.SetCollisionEnabled(Active?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
}

/** Trace terrain at both ends and along the trunk. A second pass accounts for foreshortening. */
void ASurvivalHarvestActor::SampleLog(double Length)
{
    using namespace DzFelling;
    double Floor[Intervals+1]={};
    const auto Origin=GetActorLocation(),Forward=GetActorForwardVector();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(TrunkSupport),false,this);
    double Span=Length;
    for(int Pass=0;Pass<2;++Pass){
        for(int I=0;I<=Intervals;++I){
            const auto XY=Origin+Forward*(48.+Span*I/Intervals);
            FHitResult Hit;
            if(GetWorld()->LineTraceSingleByObjectType(Hit,XY+FVector(0,0,350),XY-FVector(0,0,450),
                FCollisionObjectQueryParams(ECC_WorldStatic),Query)) Floor[I]=Hit.ImpactPoint.Z-Origin.Z;
        }
        const auto C=Fit(Floor,Span);
        ContactSlope=C.Slope;ContactBase=C.Base;
        Span=Length/FMath::Sqrt(1.+C.Slope*C.Slope);
    }
    ContactLength=Length;
    if(FParse::Param(FCommandLine::Get(),TEXT("TreeQA")))
        UE_LOG(LogTemp,Display,TEXT("TrunkSupport length=%.0f slope=%.4f base=%.2f yaw=%.1f"),Length,ContactSlope,ContactBase,GetActorRotation().Yaw);
}

/** Match the authoritative harvest timer without accumulating a separate simulation clock. */
void ASurvivalHarvestActor::RefreshVisual()
{
    const Phase P=Model.GetPhase();
    const bool Tree=!bRock;
    SetMeshActive(*Trunk,Tree && P!=Phase::Depleted);
    SetMeshActive(*Crown,Tree && (P==Phase::Standing || P==Phase::Falling));
    SetMeshActive(*Rock,bRock && P!=Phase::Depleted);
    SetMeshActive(*CrownA,Tree && (P==Phase::Standing || P==Phase::Falling));
    SetMeshActive(*CrownB,Tree && (P==Phase::Standing || P==Phase::Falling));
    SetMeshActive(*RockA,bRock && P!=Phase::Depleted);
    SetMeshActive(*RockB,bRock && P!=Phase::Depleted);
    Stump->SetVisibility(Tree && P!=Phase::Standing);
    if(Tree) {
        const double Alpha=P==Phase::Standing?0. : P==Phase::Falling?1.-Model.GetTimer()/SettleSeconds:1.;
        const double Length=P==Phase::Debris?90.:240.;
        if(P==Phase::Standing) ContactLength=0;
        else if(P!=Phase::Depleted && ContactLength!=Length) SampleLog(Length);
        const auto Pose=DzFelling::Sample({ContactSlope,ContactBase},Alpha);
        const double Angle=Pose.Angle;
        const FVector Axis(FMath::Sin(Angle),0.,FMath::Cos(Angle));
        const FVector Hinge(Pose.Start,0.,P==Phase::Standing?0.:Pose.Height);
        Trunk->SetRelativeScale3D(FVector(.44,.44,Length/100.));
        Trunk->SetRelativeLocation(Axis*(Length*.5)+Hinge);
        Trunk->SetRelativeRotation(FQuat(FVector::YAxisVector,Angle));
        Crown->SetRelativeLocation(Axis*235.+FVector(0,0,18.*Alpha));
        Crown->SetRelativeScale3D(FVector(1.45,1.35,1.25));
        CrownA->SetRelativeLocation(Axis*195.+FVector(0,52,18.*Alpha));
        CrownA->SetRelativeScale3D(FVector(1.15,.95,1.15));
        CrownB->SetRelativeLocation(Axis*202.+FVector(0,-55,18.*Alpha));
        CrownB->SetRelativeScale3D(FVector(1.,1.15,1.));
        CrownA->SetRelativeRotation(FRotator(0,30,18));
        CrownB->SetRelativeRotation(FRotator(20,-30,0));
        if(bPine) {
            Crown->SetRelativeLocation(Hinge+Axis*68.);
            Crown->SetRelativeScale3D(FVector(.9));
            Crown->SetRelativeRotation(FQuat(FVector::YAxisVector,Angle)*GladeBasis);
            Crown->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            SetMeshActive(*CrownA,false);
            SetMeshActive(*CrownB,false);
        }
    } else {
        const double Scale=P==Phase::Debris?.5:P==Phase::Falling?.75:1.;
        Rock->SetRelativeScale3D(FVector(1.2,1.1,.85)*Scale);
        Rock->SetRelativeLocation(FVector(0,0,42.5*Scale));
        Rock->SetRelativeRotation(FRotator(10,25,12));
        RockA->SetRelativeLocation(FVector(42,-22,35)*Scale);
        RockA->SetRelativeScale3D(FVector(.65,.55,.48)*Scale);
        RockA->SetRelativeRotation(FRotator(25,65,20).Quaternion()*GladeBasis);
        RockB->SetRelativeLocation(FVector(-40,22,44)*Scale);
        RockB->SetRelativeScale3D(FVector(.48,.65,.42)*Scale);
        RockB->SetRelativeRotation(FRotator(-25,40,22).Quaternion()*GladeBasis);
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
    if(GetNetMode()!=NM_Standalone){
        DzWorld::Stream Data;
        DzWorld::Codec::Resource(Data,Model);
        NetNode.Reset();
        for(int N:Data.Words) NetNode.Add(N);
    }
}

/** Performs a legal tool action, with no direct inventory credit. */
FString ASurvivalHarvestActor::Strike(Tool Equipped,bool& bConnected,const FVector* Cutter)
{
    bConnected=false;
    if(!HasAuthority()) return TEXT("Resource action requires authority");
    const Result R=Model.Strike(Equipped);
    if(!bRock && Cutter && R==Result::Transition && Model.GetPhase()==Phase::Falling && GetNetMode()==NM_Standalone){
        const auto Direction=(GetActorLocation()-*Cutter).GetSafeNormal2D();
        if(!Direction.IsNearlyZero()) SetActorRotation(Direction.Rotation());
        ContactLength=0;
    }
    bConnected=R==Result::Hit || R==Result::Transition;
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
    if(Model.GetKind()==Kind::Rock) return FString::Printf(TEXT("Kamień +%d   Glina +3"),Count);
    if(Model.GetKind()==Kind::Copper) return FString::Printf(TEXT("Ruda miedzi +%d   Złoto +1"),Count);
    return bRock?FString::Printf(TEXT("Collected %d %s"),Count,*ResourceName()):FString::Printf(TEXT("+%d Wood   +%d Bark   +%d Branch"),Count,Count,Count);
}

/** Reports actionable state rather than a misleading generic pickup prompt. */
FString ASurvivalHarvestActor::Describe() const
{
    const FString Name=ResourceName();
    switch(Model.GetPhase()) {
        case Phase::Standing: return FString::Printf(TEXT("%s  %d/%d   |   %s   Hold LMB"),*Name,Hits-Model.GetRemaining(),Hits,bRock?TEXT("[6] Pickaxe"):TEXT("[5] Axe"));
        case Phase::Falling: return bRock?TEXT("Rock breaking..."):TEXT("Tree falling...");
        case Phase::Fallen: return FString::Printf(TEXT("Hold LMB  |  %d cuts left  |  [E] %d bundles"),Model.GetRemaining(),Model.GetLoot());
        case Phase::Debris: return FString::Printf(TEXT("Debris | %d %s | E collect"),Model.GetLoot(),bRock?*Name:TEXT("bundles"));
        default: return TEXT("Regrowing");
    }
}

/** Register authoritative world state. */
void ASurvivalHarvestActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const {
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ASurvivalHarvestActor,NetNode);
}
/** Apply the server lifecycle, including remaining loot and tool requirements. */
void ASurvivalHarvestActor::OnRepNode(){
    DzWorld::Stream Input;
    Input.Reading=true;
    for(int32 N:NetNode) Input.Words.push_back(N);
    SurvivalHarvest::Node NextNode;
    DzWorld::Codec::Resource(Input,NextNode);
    if(!Input.Good || Input.Offset!=Input.Words.size()) return;
    Model=NextNode;
    bRock=Model.GetKind()!=Kind::Tree;
    Mineral=Model.GetKind()==Kind::Iron?1:Model.GetKind()==Kind::Copper?2:0;
    UpdateMaterials();RefreshVisual();
}
