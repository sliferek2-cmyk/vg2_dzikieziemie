#include "SurvivalVitalsComponent.h"
#include "GameFramework/Actor.h"

USurvivalVitalsComponent::USurvivalVitalsComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

/** Clamps one survival value to its valid range. */
float USurvivalVitalsComponent::Bounded(float Value)
{
    return FMath::Clamp(Value, 0.f, 100.f);
}

/** Advances hunger, thirst, stamina, and starvation damage with frame-rate independent rates. */
void USurvivalVitalsComponent::AdvanceVitals(float DeltaSeconds, bool bSprinting)
{
    if (!FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.f || Vitals.Health <= 0.f) return;
    const float FoodPeriod = FMath::IsFinite(HungerSecondsPerPoint) ? FMath::Max(HungerSecondsPerPoint,1.f) : 12.f;
    const float WaterPeriod = FMath::IsFinite(ThirstSecondsPerPoint) ? FMath::Max(ThirstSecondsPerPoint,1.f) : 8.f;
    // Damage begins only after the first meter empties. A single event reports the final state.
    const float SafeTime = FMath::Min(Vitals.Hunger * FoodPeriod, Vitals.Thirst * WaterPeriod);
    const float HarmTime = FMath::Max(0.f,DeltaSeconds-SafeTime);
    const float AliveTime = FMath::Min(DeltaSeconds,SafeTime+Vitals.Health*.5f);
    Vitals.Hunger = Bounded(Vitals.Hunger - AliveTime / FoodPeriod);
    Vitals.Thirst = Bounded(Vitals.Thirst - AliveTime / WaterPeriod);
    Vitals.Stamina = Bounded(Vitals.Stamina + AliveTime * (bSprinting ? -14.f : 9.f));
    Vitals.Health = Bounded(Vitals.Health - HarmTime * 2.f);
    OnVitalsUpdated.Broadcast();
}

/** Applies finite positive damage to health and notifies the HUD. */
void USurvivalVitalsComponent::ApplySurvivalDamage(float Amount)
{
    if (!FMath::IsFinite(Amount) || Amount <= 0.f) return;
    Vitals.Health = Bounded(Vitals.Health - Amount);
    OnVitalsUpdated.Broadcast();
}

/** Consumes finite positive resources and clamps excess recovery. */
void USurvivalVitalsComponent::Consume(float Food, float Water)
{
    if (FMath::IsFinite(Food) && Food > 0.f) Vitals.Hunger = Bounded(Vitals.Hunger + Food);
    if (FMath::IsFinite(Water) && Water > 0.f) Vitals.Thirst = Bounded(Vitals.Thirst + Water);
    OnVitalsUpdated.Broadcast();
}

/** Connects component ticking to the reusable simulation. */
void USurvivalVitalsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(DeltaTime, TickType, TickFunction);
    if(GetOwner() && GetOwner()->HasAuthority()) AdvanceVitals(DeltaTime, bWantsSprint);
}
