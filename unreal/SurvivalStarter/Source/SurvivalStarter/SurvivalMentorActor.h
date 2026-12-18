#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalMentorActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/** Original neutral mentor placeholder; no damage, AI navigation or inventory. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalMentorActor : public AActor
{
    GENERATED_BODY()
public:
    /** Creates a visible, interactable prototype NPC and nameplate. */
    ASurvivalMentorActor();
protected:
    /** Applies optional original material assets after spawning. */
    virtual void BeginPlay() override;
private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Label;
};
