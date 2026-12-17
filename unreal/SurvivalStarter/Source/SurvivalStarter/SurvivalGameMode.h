#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SurvivalGameMode.generated.h"

/** Wires the survival character and its native HUD into the default game mode. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    /** Registers the default pawn and its on-screen HUD. */
    ASurvivalGameMode();
};
