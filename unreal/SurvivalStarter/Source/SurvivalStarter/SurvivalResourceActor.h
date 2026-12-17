#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalResourceActor.generated.h"

class UStaticMeshComponent;
class USurvivalVitalsComponent;

/** Simple collectible resource that replenishes food and/or water. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalResourceActor : public AActor
{
    GENERATED_BODY()

public:
    /** Creates an interactable mesh that can be configured from the editor. */
    ASurvivalResourceActor();

    /** Consumes the resource once and removes the actor from the level. */
    UFUNCTION(BlueprintCallable, Category="Survival")
    void Collect(USurvivalVitalsComponent* TargetVitals);

    /** Food points gained on collection. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Survival")
    float FoodRestore = 25.f;

    /** Water points gained on collection. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Survival")
    float WaterRestore = 0.f;

private:
    /** Visible collision-enabled collectible mesh. */
    UPROPERTY(VisibleAnywhere, Category="Survival")
    TObjectPtr<UStaticMeshComponent> Mesh;

    /** Guards against duplicate collection calls. */
    bool bCollected = false;
};
