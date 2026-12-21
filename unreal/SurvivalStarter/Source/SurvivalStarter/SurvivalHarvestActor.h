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
    /** Register authoritative world state. */
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(ReplicatedUsing=OnRepNode)
    TArray<int32> NetNode;
    /** Decode only complete lifecycle records. */
    UFUNCTION()
    void OnRepNode();
    /** Creates the primitive debug geometry. */
    ASurvivalHarvestActor();
    /** Sets tree/rock before beginning play; default is tree. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Harvest")
    bool bRock=false;
    /** Mineral variant for rocks: 0 stone, 1 iron, 2 copper. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Harvest", meta=(ClampMin="0",ClampMax="2"))
    int32 Mineral=0;
    /** Updates the deterministic settling and regrowth timers. */
    virtual void Tick(float DeltaSeconds) override;
    /** Accepts a validated character swing and returns a readable result. */
    FString Strike(SurvivalHarvest::Tool Tool,bool& bConnected,const FVector* Cutter=nullptr);
    /** Atomically retrieves available loot. */
    FString Collect(USurvivalInventoryComponent& Inventory);
    /** Describes type, phase and remaining work for the crosshair. */
    FString Describe() const;
    /** Exclude exhausted nodes from the valley compass until regrowth. */
    bool Available() const { return Model.GetPhase()!=SurvivalHarvest::Phase::Depleted; }
    /** Holding the mouse must stop on settlement, depletion or tool mismatch. */
    bool CanContinue(SurvivalHarvest::Tool Tool) const {
        return Tool==(bRock?SurvivalHarvest::Tool::Pickaxe:SurvivalHarvest::Tool::Axe) &&
            (Model.GetPhase()==SurvivalHarvest::Phase::Standing || Model.GetPhase()==SurvivalHarvest::Phase::Fallen);
    }
protected:
    /** Initializes the resource according to designer settings. */
    virtual void BeginPlay() override;
private:
    friend class ASurvivalCharacter;
    /** Imported canopy follows the felling angle. */
    bool bPine=false;
    /** Imported basis cached once before felling animation. */
    FQuat GladeBasis=FQuat::Identity;
    /** Applies per-part material tints. */
    void UpdateMaterials();
    /** Resource label used in collection feedback. */
    FString ResourceName() const;
    /** Updates visibility, collision and simplified fall animation. */
    void RefreshVisual();
    /** Cache terrain under the current log until the node changes state. */
    void SampleLog(double Length);
    double ContactLength=0,ContactSlope=0,ContactBase=22;
    /** Checks whether a nearby pawn should delay regrowth. */
    bool IsOccupied() const;
    /** Enables visibility and targeting consistently. */
    void SetMeshActive(UStaticMeshComponent& Mesh,bool Active);
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Base;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Trunk;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Stump;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Crown;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Rock;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CrownA;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CrownB;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> RockA;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> RockB;
    SurvivalHarvest::Node Model;
};
