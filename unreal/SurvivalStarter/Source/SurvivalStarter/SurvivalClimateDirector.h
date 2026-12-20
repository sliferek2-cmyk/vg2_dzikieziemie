#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalWorldModel.h"
#include "SurvivalClimateDirector.generated.h"

/** Blueprint-accessible weather and calendar values shared by the world and HUD. */
USTRUCT(BlueprintType)
struct FSurvivalClimateView
{
    GENERATED_BODY()

    /** The year number, starting at one. */
    UPROPERTY(BlueprintReadOnly, Category="Climate") int32 Year = 1;
    /** The day of the 40-day year, starting at one. */
    UPROPERTY(BlueprintReadOnly, Category="Climate") int32 DayOfYear = 1;
    /** The day of the active ten-day season. */
    UPROPERTY(BlueprintReadOnly, Category="Climate") int32 DayOfSeason = 1;
    /** Local game clock hour, using a fractional 24-hour scale. */
    UPROPERTY(BlueprintReadOnly, Category="Climate") float Hour = 6.f;
    /** Stable source identifier (summer, autumn, winter, spring). */
    UPROPERTY(BlueprintReadOnly, Category="Climate") FName Season = TEXT("summer");
    /** Stable source identifier (sun, rain, snow, wind, cloud, heat). */
    UPROPERTY(BlueprintReadOnly, Category="Climate") FName Weather = TEXT("sun");
    /** Whether the time is between 18:00 and 06:00. */
    UPROPERTY(BlueprintReadOnly, Category="Climate") bool bNight = false;
};

/** Replicates a server-owned world clock; weather is derived deterministically from the time. */
UCLASS(BlueprintType)
class SURVIVALSTARTER_API ASurvivalClimateDirector : public AActor
{
    GENERATED_BODY()

public:
    int32 DemoWeather=0;
    /** Initializes a replicated, ticking world clock for the active map. */
    ASurvivalClimateDirector();

    /** Advances the authoritative simulation clock; clients use the replicated time. */
    virtual void Tick(float DeltaSeconds) override;

    /** Registers replicated clock fields. */
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    /** Read current date and weather from the same pure rules used in JS. */
    UFUNCTION(BlueprintPure, Category="Climate") FSurvivalClimateView GetClimate() const;

    /** Shared server-owned settlement and derived station counts. */
    DzWorld::Town Settlement;
    DzWorld::Sites Stations() const;
    /** Compact shared status for connected clients. */
    UPROPERTY(Replicated)
    FString TownStatus;
    double TownAccumulator=0.;
    /** Simulation seconds elapsed since the first day of summer. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category="Climate", meta=(ClampMin="0.0"))
    float ElapsedSeconds = 0.f;

    /** Server-only calendar acceleration, default one real second per simulated second. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Climate", meta=(ClampMin="0.0", ClampMax="3600.0"))
    float TimeScale = 1.f;
};
