#include "SurvivalGameMode.h"
#include "SurvivalCharacter.h"
#include "SurvivalHUD.h"
#include "SurvivalClimateDirector.h"
#include "Engine/World.h"
#include "EngineUtils.h"

/** Select the playable character and Canvas HUD used by the existing project. */
ASurvivalGameMode::ASurvivalGameMode()
{
    DefaultPawnClass = ASurvivalCharacter::StaticClass();
    HUDClass = ASurvivalHUD::StaticClass();
}

/** Automatically provide the weather clock without requiring a new map asset. */
void ASurvivalGameMode::BeginPlay()
{
    Super::BeginPlay();
    UWorld* World = GetWorld();
    if (!World || !HasAuthority()) return;
    for (TActorIterator<ASurvivalClimateDirector> It(World); It; ++It) return;
    World->SpawnActor<ASurvivalClimateDirector>();
}
