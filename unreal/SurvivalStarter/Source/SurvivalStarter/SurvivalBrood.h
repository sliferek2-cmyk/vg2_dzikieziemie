#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SurvivalCombatModel.h"
#include "SurvivalBrood.generated.h"

class UStaticMeshComponent;
/** A solo opponent with one collision capsule and procedural anatomy. */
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
    /** Set the movement, anatomy and combat tuning for one opponent. */
    void Configure(DzCombat::Species Form);
    /** Localized labels shared by selection and the live HUD. */
    static const TCHAR* Title(DzCombat::Species Form);
    /** Readable warning for the current attack. */
    const TCHAR* Warning() const;
    DzCombat::Monster Brain;
    /** Place a single scaled mesh in actor space. */
    void Shape(int32 Index,FVector At,FVector Size,FRotator Turn=FRotator::ZeroRotator);
    /** Build the wolf-like stride and snapping jaws. */
    void HoundPose(double Load,double Lift);
    /** Wind up both arms for a heavy overhead strike. */
    void WardenPose(double Load,double Lift);
    /** Animate floating shroud and grasping fingers. */
    void WraithPose(double Lift);
    double Pulse=0;
private:
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
    double Stride=0;
};
