#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalMineLiftModel.h"
#include "SurvivalMineLift.generated.h"

class USceneComponent;
class UBoxComponent;
class UStaticMeshComponent;
class ACharacter;

/** Experimental solo shaft lift. Actor origin is lower finished floor, yaw only. */
UCLASS(Blueprintable)
class SURVIVALSTARTER_API ASurvivalMineLift : public AActor
{
    GENERATED_BODY()
public:
    /** Construct platform, cage, independent dock gates and visual fallback. */
    ASurvivalMineLift();
    /** Match the 60 m authored shaft; false preserves shaft A. */
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Mine") bool bDeepShaft=false;
    /** Advance only verified physical movement; no network or save integration. */
    virtual void Tick(float DeltaSeconds) override;
    /** Use from a dock gate or inside a parked cabin; returns HUD notice. */
    FString TryOperate(const ACharacter& Character);
    /** Describe available interaction without mutating state. */
    FString Describe() const;
    /** Optional imported cage visual; no collision on that decorative mesh. */
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Mine") TObjectPtr<UStaticMeshComponent> CabinVisual;
protected:
    /** Bind imported art if present, initialize gate interlocks. */
    virtual void BeginPlay() override;
private:
    /** Construct a non-colliding cylinder aligned to local Z. */
    UStaticMeshComponent* MakeCylinder(const TCHAR* Name,USceneComponent* Parent);
    /** Derive rope length and wheel rotation directly from confirmed cabin height. */
    void UpdateMechanism();
    UPROPERTY() TObjectPtr<USceneComponent> WinchPivot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rope;
    /** Create a visible cube whose collision matches its authored size. */
    UStaticMeshComponent* MakeCube(const TCHAR* Name,USceneComponent* Parent,FVector Loc,FVector Size,bool bCollide);
    /** Create an invisible collision volume for the moving cage. */
    UBoxComponent* MakeBox(const TCHAR* Name,USceneComponent* Parent,FVector Loc,FVector Half);
    /** Apply safety gates according to state; never open off-level. */
    void ApplyGates();
    /** Set collision & visibility together on one gate. */
    static void SetGate(UStaticMeshComponent* Gate,bool bOpen);
    /** Pawn overlap test of all closing gates; do not close on a player. */
    bool GatesClear() const;
    /** Limit interaction to the cabin or one of its two docking approaches. */
    int32 InteractionZone(const ACharacter& Character) const;
    /** Move platform via a swept primitive and acknowledge only its actual height. */
    void MovePlatform(double Desired);
    UPROPERTY() TObjectPtr<USceneComponent> Root;
    UPROPERTY() TObjectPtr<UBoxComponent> Platform;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FloorVisual;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> CabinWest;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> CabinEast;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> DockTop;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> DockBottom;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FallbackRails;
    DzMineLift::State Lift;
    bool bFaulted=false;
};
