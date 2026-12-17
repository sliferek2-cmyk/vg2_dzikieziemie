#include "SurvivalClimateDirector.h"
#include "SurvivalClimateModel.h"
#include "Net/UnrealNetwork.h"

/** Configure weather time replication without changing character movement or saves. */
ASurvivalClimateDirector::ASurvivalClimateDirector()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    NetUpdateFrequency = 2.f;
}

/** Update only the server clock, preventing independent client weather timelines. */
void ASurvivalClimateDirector::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority() || !FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.f) return;
    const float SafeScale = FMath::Clamp(TimeScale, 0.f, 3600.f);
    ElapsedSeconds += DeltaSeconds * SafeScale;
}

/** Replicate the authoritative time; weather is reconstructed on each client. */
void ASurvivalClimateDirector::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ASurvivalClimateDirector, ElapsedSeconds);
}

/** Expose the portable climate model to Blueprints and the Canvas HUD. */
FSurvivalClimateView ASurvivalClimateDirector::GetClimate() const
{
    const SurvivalClimate::Snapshot Snapshot = SurvivalClimate::At(ElapsedSeconds);
    FSurvivalClimateView View;
    View.Year = Snapshot.Year;
    View.DayOfYear = Snapshot.DayOfYear;
    View.DayOfSeason = Snapshot.DayOfSeason;
    View.Hour = static_cast<float>(Snapshot.Hour);
    View.bNight = Snapshot.Night;
    View.Season = FName(UTF8_TO_TCHAR(SurvivalClimate::SeasonId(Snapshot.CurrentSeason)));
    View.Weather = FName(UTF8_TO_TCHAR(SurvivalClimate::WeatherId(Snapshot.CurrentWeather)));
    return View;
}
