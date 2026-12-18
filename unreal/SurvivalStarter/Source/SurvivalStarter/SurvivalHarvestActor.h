#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalHarvestModel.h"
#include "SurvivalHarvestActor.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class USurvivalInventoryComponent;

/** Designer-configurable source of timber or stone using an authoritative lifecycle. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalHarvestActor : public AActor
{
    GENERATED_BODY()
public:
    /** Creates the primitive debug geometry. */
    ASurvivalHarvestActor();
    /** Sets tree/rock before beginning play; default is tree. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Harvest")
    bool bRock=false;
    /** Updates the deterministic settling and regrowth timers. */
    virtual void Tick(float DeltaSeconds) override;
    /** Accepts a validated character swing and returns a readable result. */
    FString Strike(SurvivalHarvest::Tool Tool);
    /** Atomically retrieves available loot. */
    FString Collect(USurvivalInventoryComponent& Inventory);
    /** Describes type, phase and remaining work for the crosshair. */
    FString Describe() const;
protected:
    /** Initializes the resource according to designer settings. */
    virtual void BeginPlay() override;
private:
    /** Updates visibility, collision and simplified fall animation. */
    void RefreshVisual();
    /** Checks whether a nearby pawn should delay regrowth. */
    bool IsOccupied() const;
    /** Enables visibility and targeting consistently. */
    void SetMeshActive(UStaticMeshComponent& Mesh,bool Active);
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Base;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Trunk;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Crown;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Rock;
    SurvivalHarvest::Node Model;
};
