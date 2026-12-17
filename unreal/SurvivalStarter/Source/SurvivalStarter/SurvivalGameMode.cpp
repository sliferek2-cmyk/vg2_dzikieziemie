#include "SurvivalGameMode.h"
#include "SurvivalCharacter.h"
#include "SurvivalHUD.h"

/** Configures the playable survival pawn and native health dashboard. */
ASurvivalGameMode::ASurvivalGameMode()
{
    DefaultPawnClass = ASurvivalCharacter::StaticClass();
    HUDClass = ASurvivalHUD::StaticClass();
}
