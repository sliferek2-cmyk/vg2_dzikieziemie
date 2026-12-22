#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalLadderModel.h"
#include "SurvivalMineLadder.generated.h"

class ACharacter;
class USceneComponent;

/** Local solo-only climb anchor. Place at shaft bottom, x=0 y=-325 cm, yaw only, unit scale. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalMineLadder : public AActor
{
    GENERATED_BODY()
public:
    /** Construct the non-colliding reference frame; mesh geometry is in the shaft kit. */
    ASurvivalMineLadder();
    /** Select the authored 60 m geometry rather than the default 30 m shaft. */
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Mine") bool bDeepShaft=false;
    /** Matching local travel in centimetres. */
    double ShaftHeight() const { return bDeepShaft?6000.:DzLadder::Height; }
    /** Safe entry query for the HUD and interaction. */
    bool CanMount(const ACharacter& Pawn) const;
    /** Move to the ladder using the standing capsule, then switch to flying mode. */
    bool TryMount(ACharacter& Pawn,DzLadder::State& State) const;
    /** Sweep a vertical increment and record actual collision-constrained travel. */
    bool Step(ACharacter& Pawn,DzLadder::State& State,double Axis,double Seconds) const;
    /** Exit only at a landing, along a clear path to supported floor. */
    bool TryExit(ACharacter& Pawn,const DzLadder::State& State) const;
private:
    /** Validate authority and authored transform. */
    bool Usable(const ACharacter& Pawn) const;
    /** Calculate capsule center for a local height with default foot clearance. */
    FVector Center(const ACharacter& Pawn,double X,double Z) const;
    /** Independently verify the full capsule segment before sweeping it. */
    bool ClearPath(const ACharacter& Pawn,const FVector& End) const;
    /** Move on a verified path, report whether destination was reached. */
    bool MoveExact(ACharacter& Pawn,const FVector& End) const;
    /** Confirm a solid floor directly under the destination. */
    bool Supported(const ACharacter& Pawn,const FVector& End) const;
    UPROPERTY() TObjectPtr<USceneComponent> Anchor;
};
