#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SurvivalCombatModel.h"
#include "SurvivalBrood.generated.h"

class UStaticMeshComponent;
/** A solo spider with a blocking capsule and eight articulated legs. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalBrood : public ACharacter
{
    GENERATED_BODY()
public:
    /** Construct the rooted body and non-colliding limbs. */
    ASurvivalBrood();
    /** Apply surface materials after loading the level. */
    virtual void BeginPlay() override;
    /** Alternate pairs while walking and raise the forelegs before biting. */
    void PoseLegs(float Dt);
    DzCombat::Spider Brain;
private:
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
    double Stride=0;
};
