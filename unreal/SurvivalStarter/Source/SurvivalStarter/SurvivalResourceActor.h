#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalResourceActor.generated.h"

class UStaticMeshComponent;


/** Collectible stack of survival items. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalResourceActor : public AActor
{
    GENERATED_BODY()

public:
    /** Register authoritative world state. */
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    /** Refresh pickup material on clients. */
    UFUNCTION()
    void OnRepPickup();
    /** Creates an interactable mesh that can be configured from the editor. */
    ASurvivalResourceActor();

    /** Transfers as many items as fit, leaving excess in the world. */
    UFUNCTION(BlueprintCallable, Category="Survival")
    void Collect(USurvivalInventoryComponent* Inventory);
    /** Updates visual material after spawned item type is assigned. */
    void RefreshAppearance();

    /** Items in this pickup; None infers the type from legacy restore fields. */
    UPROPERTY(ReplicatedUsing=OnRepPickup, EditAnywhere, BlueprintReadWrite, Category="Inventory")
    ESurvivalItem ItemType = ESurvivalItem::None;

    /** Number of units in the pickup. */
    UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category="Inventory", meta=(ClampMin="1"))
    int32 Quantity = 1;
    UPROPERTY(Replicated)
    int32 RegionalId=0;

    /** Legacy food marker; used only when ItemType is None. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Survival")
    float FoodRestore = 25.f;

    /** Legacy water marker; used only when ItemType is None. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Survival")
    float WaterRestore = 0.f;

protected:
    /** Textures authored pickups when play begins. */
    virtual void BeginPlay() override;
private:
    /** Visible collision-enabled collectible mesh. */
    UPROPERTY(VisibleAnywhere, Category="Survival")
    TObjectPtr<UStaticMeshComponent> Mesh;

    /** Guards against duplicate collection calls. */
    bool bCollected = false;
};
