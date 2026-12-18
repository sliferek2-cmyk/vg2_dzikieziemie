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
    void SetStride(double Span, double Clearance);
protected:
    /** Adjust only the pending component-space buffer. */
    virtual void FinalizeBoneTransform() override;
private:
    /** Aim the two links and translate the ankle subtree without changing foot pitch. */
    void PoseLeg(bool Right, double Drop);
    FVector Previous = FVector::ZeroVector;
    FVector Heading = FVector::ForwardVector;
    double Phase = 0., HalfSpan = 0., Height = 0.;
};
