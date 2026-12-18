#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SurvivalHUD.generated.h"

class ASurvivalCharacter;

/** Draws an immediately usable survival HUD without external UMG assets. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalHUD : public AHUD
{
    GENERATED_BODY()

public:
    /** Renders labeled survival bars and input hints. */
    virtual void DrawHUD() override;

    /** Resolves a mouse position into a backpack slot. */
    int32 InventorySlotAt(float X,float Y) const;

private:
    /** Draws the backpack overlay and permanent quick bar. */
    void DrawInventory(const ASurvivalCharacter& Character);
    /** Draws one slot at a screen position. */
    void DrawSlot(const ASurvivalCharacter& Character,int32 Index,float X,float Y,float W,float H);
    /** Draws the permanent quick bar. */
    void DrawQuickBar(const ASurvivalCharacter& Character);
    float GridX=0.f, GridY=0.f, CellW=0.f, CellH=0.f;
    bool bGridVisible=false;
    /** Draws one labeled vital bar with a clamped fill width. */
    void DrawVital(const FString& Label, float Value, float Y, const FLinearColor& Color);
};
