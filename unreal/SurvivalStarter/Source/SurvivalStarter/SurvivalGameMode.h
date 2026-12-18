#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SurvivalGameMode.generated.h"

/** Sets up player/HUD and automatically starts the world calendar. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    /** Registers the playable pawn and the native survival HUD. */
    ASurvivalGameMode();

protected:
    /** Spawns one server-owned climate director when a level starts. */
    virtual void BeginPlay() override;
};
