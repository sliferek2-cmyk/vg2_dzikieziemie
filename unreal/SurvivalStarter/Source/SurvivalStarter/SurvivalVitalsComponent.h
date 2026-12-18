#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SurvivalVitalsComponent.generated.h"

/** Replicable collection of normalized survival resources (0..100). */
USTRUCT(BlueprintType)
struct FSurvivalVitals
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Survival") float Health = 100.f;
    UPROPERTY(BlueprintReadOnly, Category="Survival") float Hunger = 100.f;
    UPROPERTY(BlueprintReadOnly, Category="Survival") float Thirst = 100.f;
    UPROPERTY(BlueprintReadOnly, Category="Survival") float Stamina = 100.f;
};

/** Owns deterministic vital decay, exhaustion and damage rules. */
UCLASS(ClassGroup=(Survival), meta=(BlueprintSpawnableComponent))
class SURVIVALSTARTER_API USurvivalVitalsComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    /** Initializes the component and enables fixed-time gameplay updates. */
    USurvivalVitalsComponent();

    /** Advances resource simulation by a nonnegative amount of time. */
    UFUNCTION(BlueprintCallable, Category="Survival")
    void AdvanceVitals(float DeltaSeconds, bool bSprinting);

    /** Applies direct damage without allowing negative health. */
    UFUNCTION(BlueprintCallable, Category="Survival")
    void ApplySurvivalDamage(float Amount);

    /** Restores hunger and thirst from a consumable. */
    UFUNCTION(BlueprintCallable, Category="Survival")
    void Consume(float Food, float Water);

    /** Returns the current normalized resource snapshot. */
    UFUNCTION(BlueprintPure, Category="Survival")
    FSurvivalVitals GetVitals() const { return Vitals; }

    /** Returns true when the character has enough energy to sprint. */
    UFUNCTION(BlueprintPure, Category="Survival")
    bool CanSprint() const { return Vitals.Stamina > 1.f && Vitals.Health > 0.f; }

    /** Broadcasts a vitals change to UMG or Blueprint consumers. */
    DECLARE_MULTICAST_DELEGATE(FOnVitalsUpdated);
    FOnVitalsUpdated OnVitalsUpdated;

    /** World seconds required to lose one hunger point. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Survival|Balance", meta=(ClampMin="1.0"))
    float HungerSecondsPerPoint = 12.f;

    /** World seconds required to lose one thirst point. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Survival|Balance", meta=(ClampMin="1.0"))
    float ThirstSecondsPerPoint = 8.f;

protected:
    /** Runs the active simulation while the actor is in the level. */
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
    friend class ASurvivalCharacter;
    /** Maintains the valid 0..100 range of every vital. */
    static float Bounded(float Value);

    /** Holds the current vital values, initialized to full. */
    UPROPERTY(VisibleAnywhere, Category="Survival")
    FSurvivalVitals Vitals;

    /** Tracks sprint requests from the owning character. */
    bool bWantsSprint = false;

public:
    /** Updates whether stamina should drain while moving. */
    void SetWantsSprint(bool bInSprint) { bWantsSprint = bInSprint; }
};
