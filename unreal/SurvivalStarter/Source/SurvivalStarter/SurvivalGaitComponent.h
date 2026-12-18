#pragma once
#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "SurvivalGaitComponent.generated.h"

/** Optional R1 body. Apply leg IK before the engine publishes the evaluated pose. */
UCLASS()
class USurvivalGaitComponent : public USkeletalMeshComponent
{
    GENERATED_BODY()
public:
    /** Record game-thread movement once per character update. Zero span disables IK. */
    void SetStride(double Span, double Clearance, double Lean=0., double Elbow=0.);
protected:
    /** Adjust only the pending component-space buffer. */
    virtual void FinalizeBoneTransform() override;
private:
    /** Aim the two links and translate the ankle subtree without changing foot pitch. */
    void PoseLeg(bool Right, double Drop);
    /** Rotate a complete branch around the joint in component space. */
    void RotateBranch(int32 Joint, const FQuat& Rotation);
    /** Aim a bone and carry all children with it. */
    void AimLink(int32 Joint, int32 Child, const FVector& Target);
    /** Synchronize the chest and empty hands with the left ankle. */
    void PoseUpperBody(double Offset);
    double ChestLean = 0., ElbowBias = 0.;
    FVector Previous = FVector::ZeroVector;
    FVector Heading = FVector::ForwardVector;
    double Phase = 0., HalfSpan = 0., Height = 0.;
};
