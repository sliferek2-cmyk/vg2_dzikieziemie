#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SurvivalHUD.generated.h"

/** Draws an immediately usable survival HUD without external UMG assets. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalHUD : public AHUD
{
    GENERATED_BODY()

public:
    /** Renders labeled survival bars and input hints. */
    virtual void DrawHUD() override;

private:
    /** Draws one labeled vital bar with a clamped fill width. */
    void DrawVital(const FString& Label, float Value, float Y, const FLinearColor& Color);
};
