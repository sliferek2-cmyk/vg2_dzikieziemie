#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalRuinActor.generated.h"

class UInstancedStaticMeshComponent;
class USceneComponent;

/** Authored world-map ruin variants; ordinal matches portable model. */
UENUM(BlueprintType)
enum class ESurvivalRuinKind : uint8
{
    Watchtower, Chapel, Manor, Fort, Catacomb, Sanctuary
};

/** Place in a level, set variant and seed. Local origin is ground at the west entrance row. */
UCLASS(Blueprintable)
class SURVIVALSTARTER_API ASurvivalRuinActor : public AActor
{
    GENERATED_BODY()
public:
    /** Three shared static-mesh batches, with solid per-instance collision. */
    ASurvivalRuinActor();
    /** Editor property/transform changes regenerate deterministic local geometry. */
    virtual void OnConstruction(const FTransform& Transform) override;
    /** Runtime generation also resolves materials imported after the map was saved. */
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ruin")
    ESurvivalRuinKind Variant=ESurvivalRuinKind::Watchtower;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ruin", meta=(ClampMin="0"))
    int32 Seed=1;
    /** Optional persistent author-chosen ID for future quest/loot binding. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Ruin")
    FName RuinId=NAME_None;

    /** World-space entrance positions. */
    UFUNCTION(BlueprintPure, Category="Ruin")
    TArray<FVector> EntranceLocations() const;
    /** World-space cache markers; does not award loot. */
    UFUNCTION(BlueprintPure, Category="Ruin")
    TArray<FVector> CacheLocations() const;
    /** World-space ladder approach markers; no climbing interaction yet. */
    UFUNCTION(BlueprintPure, Category="Ruin")
    TArray<FVector> LadderLocations() const;
    /** World-space story clue markers. */
    UFUNCTION(BlueprintPure, Category="Ruin")
    TArray<FVector> ClueLocations() const;
private:
    /** Replace all batch instances; never accumulate duplicates. */
    void Rebuild();
    /** Transform deterministic model anchors into world coordinates. */
    TArray<FVector> Locations(int32 Type) const;
    UPROPERTY(VisibleAnywhere, Category="Ruin")
    TObjectPtr<USceneComponent> RuinRoot;
    UPROPERTY(VisibleAnywhere, Category="Ruin")
    TObjectPtr<UInstancedStaticMeshComponent> Stone;
    UPROPERTY(VisibleAnywhere, Category="Ruin")
    TObjectPtr<UInstancedStaticMeshComponent> Timber;
    UPROPERTY(VisibleAnywhere, Category="Ruin")
    TObjectPtr<UInstancedStaticMeshComponent> Caches;
};
