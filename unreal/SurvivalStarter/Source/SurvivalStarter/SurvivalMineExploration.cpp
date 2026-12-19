#include "SurvivalMineExploration.h"
#include "SurvivalInventoryComponent.h"
#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

/** Match the exact dedicated test map, including the Unreal PIE prefix. */
bool DzMineExplore::IsTestWorld(const UWorld* World)
{
    if(!World)return false;
    const FString Name=World->GetMapName();
    return Name==TEXT("R11SecretTest")||(Name.StartsWith(TEXT("UEDPIE_"))&&Name.EndsWith(TEXT("_R11SecretTest")));
}
/** The panel is cosmetic; the authoritative solid box spans the authored aperture. */
ASurvivalMineSecretDoor::ASurvivalMineSecretDoor()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    Anchor=CreateDefaultSubobject<USceneComponent>(TEXT("Anchor"));SetRootComponent(Anchor);
    Blocker=CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));Blocker->SetupAttachment(Anchor);
    Blocker->SetBoxExtent(FVector(18,91,120));Blocker->SetRelativeLocation(FVector(0,0,120));
    Blocker->SetCollisionProfileName(TEXT("BlockAll"));Blocker->SetGenerateOverlapEvents(false);
    Panel=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panel"));Panel->SetupAttachment(Anchor);
    Panel->SetMobility(EComponentMobility::Movable);Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
/** Only enable in the isolated solo map. */
FString ASurvivalMineSecretDoor::TryOpen()
{
    if(!HasAuthority()||GetNetMode()!=NM_Standalone||!DzMineExplore::IsTestWorld(GetWorld()))return TEXT("Secret door: isolated solo test only");
    if(!State.Request())return State.Open()?TEXT("Passage already open"):TEXT("Secret passage opening");
    SetActorTickEnabled(true);return TEXT("You discovered a hidden passage");
}
/** Never disable collision until the visual panel clears the entire doorway. */
void ASurvivalMineSecretDoor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    State.Advance(DeltaSeconds);
    Panel->SetRelativeLocation(FVector(0,0,245*State.Progress));
    if(State.Open()){
        Panel->SetVisibility(false);Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        SetActorTickEnabled(false);
    }
}
/** Hint when directly looked at, rather than advertising the secret through walls. */
FString ASurvivalMineSecretDoor::Describe() const
{
    return State.Open()?TEXT("Passage open"):State.Requested?TEXT("Rock panel moving..."):TEXT("[E] Inspect cracked rock");
}
/** The body uses authored simple collision, lid is a visual hinge. */
ASurvivalMineCache::ASurvivalMineCache()
{
    PrimaryActorTick.bCanEverTick=false;
    Anchor=CreateDefaultSubobject<USceneComponent>(TEXT("Anchor"));SetRootComponent(Anchor);
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));Body->SetupAttachment(Anchor);
    Body->SetCollisionProfileName(TEXT("BlockAll"));Body->SetGenerateOverlapEvents(false);
    Lid=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lid"));Lid->SetupAttachment(Anchor);
    Lid->SetRelativeLocation(FVector(0,-41,80));Lid->SetMobility(EComponentMobility::Movable);
    Lid->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
/** Accepted quantity is subtracted from stock; unaccepted ore stays in the chest. */
FString ASurvivalMineCache::Collect(USurvivalInventoryComponent& Inventory)
{
    if(!HasAuthority()||GetNetMode()!=NM_Standalone||!DzMineExplore::IsTestWorld(GetWorld()))return TEXT("Cache: isolated solo test only");
    Lid->SetRelativeRotation(FRotator(0,0,-75));
    const auto Got=Stock.Take([&](DzMineExplore::Loot Type,int Quantity){
        return int(Inventory.AddItem(Type==DzMineExplore::Loot::Iron?ESurvivalItem::IronOre:ESurvivalItem::CopperOre,Quantity));
    });
    const auto Left=Stock.Remaining();
    if(!Got.Iron&&!Got.Copper)return Left.Iron||Left.Copper?TEXT("Backpack full - loot retained"):TEXT("Cache empty");
    return FString::Printf(TEXT("Loot: %d iron / %d copper | left %d / %d"),Got.Iron,Got.Copper,Left.Iron,Left.Copper);
}
/** Current finite stock in a readable HUD prompt. */
FString ASurvivalMineCache::Describe() const
{
    const auto Left=Stock.Remaining();
    return Left.Iron||Left.Copper?FString::Printf(TEXT("[E] Cache | iron %d / copper %d"),Left.Iron,Left.Copper):TEXT("Cache empty");
}

/** Inherit the existing harvest implementation, avoiding a second source of ore rules. */
ASurvivalMineOre::ASurvivalMineOre(){bRock=true;Mineral=1;}
