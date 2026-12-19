#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalMineExplorationModel.h"
#include "SurvivalHarvestActor.h"
#include "SurvivalMineExploration.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class USceneComponent;
class USurvivalInventoryComponent;
class UWorld;

/** Only the dedicated test map can use these session-only interactions and no stable saves. */
namespace DzMineExplore { bool IsTestWorld(const UWorld* World); }

/** One-way secret rock panel. Physical blocker stays until animated panel clears. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalMineSecretDoor : public AActor
{
    GENERATED_BODY()
public:
    /** Build the root, physical blocker and strictly cosmetic rock panel. */
    ASurvivalMineSecretDoor();
    /** Advance the one-way opening animation. */
    virtual void Tick(float DeltaSeconds) override;
    /** Called only by the validated character line trace. */
    FString TryOpen();
    /** Context prompt for the character HUD. */
    FString Describe() const;
    /** Imported mesh, assigned by opt-in map placement. */
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Mine") TObjectPtr<UStaticMeshComponent> Panel;
private:
    UPROPERTY() TObjectPtr<USceneComponent> Anchor;
    UPROPERTY() TObjectPtr<UBoxComponent> Blocker;
    DzMineExplore::Door State;
};

/** Session-only finite ore chest, with partial accepted inventory transfers. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalMineCache : public AActor
{
    GENERATED_BODY()
public:
    /** Create the imported base and hinged lid; base retains collision. */
    ASurvivalMineCache();
    /** Transfer only accepted inventory additions. */
    FString Collect(USurvivalInventoryComponent& Inventory);
    /** Display remaining contents without mutating state. */
    FString Describe() const;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Mine") TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Mine") TObjectPtr<UStaticMeshComponent> Lid;
private:
    UPROPERTY() TObjectPtr<USceneComponent> Anchor;
    DzMineExplore::Cache Stock;
};

/** Reuse the established pickaxe, settlement, collection and regrowth lifecycle. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalMineOre : public ASurvivalHarvestActor
{
    GENERATED_BODY()
public:
    /** Initialize as an iron deposit; editor may choose copper with Mineral=2. */
    ASurvivalMineOre();
};
