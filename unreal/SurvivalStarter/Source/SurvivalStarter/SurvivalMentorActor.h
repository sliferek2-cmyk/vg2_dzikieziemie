#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalMentorActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UProceduralMeshComponent;

/** Stationary story guide. Visual orientation is local and never changes the talk target. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalMentorActor : public AActor
{
    GENERATED_BODY()
public:
    /** Create the guide and the two visibility trace targets. */
    ASurvivalMentorActor();
protected:
    /** Build the clothed avatar once when its material is available. */
    virtual void BeginPlay() override;
    /** Face a nearby player without rotating the replicated actor. */
    virtual void Tick(float DeltaSeconds) override;
private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Avatar;
};
