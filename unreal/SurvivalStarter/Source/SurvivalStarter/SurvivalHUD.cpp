#include "SurvivalHUD.h"
#include "SurvivalCharacter.h"
#include "SurvivalVitalsComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

/** Draws one HUD progress bar with a contrasting background and value label. */
void ASurvivalHUD::DrawVital(const FString& Label, float Value, float Y, const FLinearColor& Color)
{
    const float SafeValue = FMath::Clamp(Value, 0.f, 100.f);
    DrawRect(FLinearColor(0.03f, 0.06f, 0.07f, 0.82f), 24.f, Y, 244.f, 23.f);
    DrawRect(Color, 26.f, Y + 2.f, 2.4f * SafeValue, 19.f);
    DrawText(FString::Printf(TEXT("%s  %.0f/100"), *Label, SafeValue), FLinearColor::White, 30.f, Y + 3.f, nullptr, 1.f, false);
}

/** Samples the local player's live component and displays four readable bars. */
void ASurvivalHUD::DrawHUD()
{
    Super::DrawHUD();
    const APlayerController* PC = GetOwningPlayerController();
    const ASurvivalCharacter* Character = PC ? Cast<ASurvivalCharacter>(PC->GetPawn()) : nullptr;
    if (!Character || !Character->Vitals) return;
    const FSurvivalVitals Data = Character->Vitals->GetVitals();
    DrawVital(TEXT("HEALTH"), Data.Health, 25.f, FLinearColor(0.75f, 0.16f, 0.17f));
    DrawVital(TEXT("FOOD"), Data.Hunger, 53.f, FLinearColor(0.85f, 0.56f, 0.12f));
    DrawVital(TEXT("WATER"), Data.Thirst, 81.f, FLinearColor(0.10f, 0.47f, 0.87f));
    DrawVital(TEXT("STAMINA"), Data.Stamina, 109.f, FLinearColor(0.17f, 0.76f, 0.36f));
    DrawText(TEXT("WASD - MOVE  |  MOUSE - LOOK  |  SHIFT - SPRINT  |  E - USE"), FLinearColor::White, 24.f, Canvas->SizeY - 38.f);
}
