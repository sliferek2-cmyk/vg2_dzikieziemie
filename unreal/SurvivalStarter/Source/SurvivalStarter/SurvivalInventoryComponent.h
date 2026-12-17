#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SurvivalInventoryModel.h"
#include "SurvivalHarvestModel.h"
#include "SurvivalBuildModel.h"
#include "SurvivalInventoryComponent.generated.h"

class USurvivalVitalsComponent;

/** Item definitions exposed to level designers. */
UENUM(BlueprintType)
enum class ESurvivalItem : uint8 { None=0, Food=1, Water=2, Wood=3, Stone=4, Bark=5, Branch=6, IronOre=7, CopperOre=8 };

/** Owns the inventory and exposes safe operations to character, HUD and pickups. */
UCLASS(ClassGroup=(Survival), meta=(BlueprintSpawnableComponent))
class SURVIVALSTARTER_API USurvivalInventoryComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    /** Adds items and returns actual accepted quantity. */
    UFUNCTION(BlueprintCallable, Category="Inventory")
    int32 AddItem(ESurvivalItem Type, int32 Quantity);

    /** Consumes one useful item only when it can restore a depleted vital. */
    bool UseItem(int32 Slot, USurvivalVitalsComponent* Vitals);

    /** Removes items after another action succeeds. */
    bool RemoveItem(int32 Slot,int32 Count);

    /** Splits a stack into an empty slot. */
    bool SplitItem(int32 Slot);

    /** Moves, merges or swaps stacks. */
    bool MoveItem(int32 From,int32 To);

    /** Atomically receives the resource node loot, retaining materials on failure. */
    SurvivalHarvest::Result CollectHarvest(SurvivalHarvest::Node& Node);

    /** Checks whether the complete construction recipe is available. */
    bool CanBuild(SurvivalBuild::Piece Type) const {return SurvivalBuild::CanBuild(Model,Type);}
    /** Pays the complete construction recipe only if possible. */
    bool SpendBuild(SurvivalBuild::Piece Type) {return SurvivalBuild::Spend(Model,Type);}
    /** Refunds half the cost only if the whole refund fits. */
    bool RefundBuild(SurvivalBuild::Piece Type) {return SurvivalBuild::Refund(Model,Type);}
    /** Provides a read-only copy of the slot for the HUD. */
    SurvivalInventory::Stack GetSlot(int32 Slot) const { return Model.Get(Slot); }

    /** Total mass in grams. */
    int32 GetWeight() const { return Model.Weight(); }

    /** Number of occupied slots. */
    int32 GetUsedSlots() const { return Model.Used(); }

    /** Human-readable item name. */
    static FString ItemName(ESurvivalItem Type);

    /** Records last inventory action for the HUD. */
    void SetNotice(const FString& Text) { Notice=Text; }

    /** Reads feedback from the last inventory action. */
    const FString& GetNotice() const { return Notice; }

private:
    SurvivalInventory::Model Model;
    FString Notice;
};
