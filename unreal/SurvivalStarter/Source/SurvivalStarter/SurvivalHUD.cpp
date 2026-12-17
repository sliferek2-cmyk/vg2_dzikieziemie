#include "SurvivalHUD.h"
#include "SurvivalCharacter.h"
#include "SurvivalVitalsComponent.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalClimateDirector.h"
#include "EngineUtils.h"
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
    bGridVisible=false;
    if(!Canvas) return;
    const APlayerController* PC = GetOwningPlayerController();
    const ASurvivalCharacter* Character = PC ? Cast<ASurvivalCharacter>(PC->GetPawn()) : nullptr;
    if (!Character || !Character->Vitals) return;
    const FSurvivalVitals Data = Character->Vitals->GetVitals();
    DrawVital(TEXT("HEALTH"), Data.Health, 25.f, FLinearColor(0.75f, 0.16f, 0.17f));
    DrawVital(TEXT("FOOD"), Data.Hunger, 53.f, FLinearColor(0.85f, 0.56f, 0.12f));
    DrawVital(TEXT("WATER"), Data.Thirst, 81.f, FLinearColor(0.10f, 0.47f, 0.87f));
    DrawVital(TEXT("STAMINA"), Data.Stamina, 109.f, FLinearColor(0.17f, 0.76f, 0.36f));
    /** Display the replicated world clock alongside the existing survival bars. */
    for (TActorIterator<ASurvivalClimateDirector> It(GetWorld()); It; ++It)
    {
        const FSurvivalClimateView Climate = It->GetClimate();
        const int32 Hour = FMath::FloorToInt(Climate.Hour);
        const int32 Minute = FMath::FloorToInt((Climate.Hour - Hour) * 60.f);
        DrawText(FString::Printf(TEXT("Year %d | Day %d/40 | %02d:%02d | %s | %s"),
            Climate.Year, Climate.DayOfYear, Hour, Minute, *Climate.Season.ToString(),
            *Climate.Weather.ToString()), FLinearColor(0.78f, 0.87f, 0.92f), 24.f, 145.f);
        break;
    }
    if(Character->Inventory) {
        DrawQuickBar(*Character);
        if(Character->IsInventoryOpen()) DrawInventory(*Character);
        else {
            DrawText(TEXT("E Collect   I / Tab Backpack   F Use   Scroll Zoom"), FLinearColor::White, 24.f, Canvas->SizeY - 28.f);
            DrawText(Character->IsBuildMode()?Character->GetBuildHint():FString::Printf(TEXT("Tool: %s | 5 Axe  6 Pickaxe  0 Hands | LMB Strike | B Build"),*Character->GetToolName()), FLinearColor::White,24.f,Canvas->SizeY-78.f);
            const FString Prompt=Character->GetHarvestPrompt();
            if(!Prompt.IsEmpty()) DrawText(Prompt,FLinearColor(1.f,.9f,.65f),Canvas->SizeX*.5f-100.f,Canvas->SizeY*.5f+20.f);
            DrawText(Character->Inventory->GetNotice(),FLinearColor(0.9f,0.82f,0.50f),24.f,Canvas->SizeY-52.f);
            const float X=Canvas->SizeX*0.5f,Y=Canvas->SizeY*0.5f;
            DrawRect(FLinearColor::White,X-5.f,Y,11.f,1.f);
            DrawRect(FLinearColor::White,X,Y-5.f,1.f,11.f);
        }
    }
}

/** Uses the same cell geometry for selection and rendering. */
int32 ASurvivalHUD::InventorySlotAt(float X,float Y) const
{
    if(!bGridVisible || CellW<=0.f || CellH<=0.f || X<GridX || Y<GridY) return -1;
    const int32 Col=FMath::FloorToInt((X-GridX)/CellW);
    const int32 Row=FMath::FloorToInt((Y-GridY)/CellH);
    if(Col<0 || Col>=4 || Row<0 || Row>=3) return -1;
    return Row*4+Col;
}

/** Draws item label, quantity, selection and color without external assets. */
void ASurvivalHUD::DrawSlot(const ASurvivalCharacter& Character,int32 Index,float X,float Y,float W,float H)
{
    const auto Stack=Character.Inventory->GetSlot(Index);
    const bool Selected=Character.GetSelectedSlot()==Index;
    const bool Marked=Character.GetMarkedSlot()==Index;
    const FLinearColor Border=Marked?FLinearColor(0.20f,0.85f,0.6f):Selected?FLinearColor(0.95f,0.72f,0.28f):FLinearColor(0.17f,0.23f,0.24f);
    DrawRect(Border,X,Y,W-4.f,H-4.f);
    DrawRect(FLinearColor(0.075f,0.10f,0.11f,0.96f),X+2.f,Y+2.f,W-8.f,H-8.f);
    DrawText(FString::FromInt(Index+1),FLinearColor(0.58f,0.68f,0.68f),X+7.f,Y+5.f,nullptr,0.85f);
    if(Stack.Count<=0) { DrawText(TEXT("-"),FLinearColor(0.42f,0.48f,0.48f),X+W*0.5f,Y+H*0.44f); return; }
    const ESurvivalItem Type=static_cast<ESurvivalItem>(Stack.Type);
    FLinearColor Color(0.62f,0.60f,0.55f);
    switch(Type) {
        case ESurvivalItem::Food: Color=FLinearColor(0.85f,0.28f,0.32f); break;
        case ESurvivalItem::Water: Color=FLinearColor(0.18f,0.55f,0.9f); break;
        case ESurvivalItem::Wood: Color=FLinearColor(0.65f,0.38f,0.18f); break;
        case ESurvivalItem::Bark: Color=FLinearColor(.45f,.26f,.13f); break;
        case ESurvivalItem::Branch: Color=FLinearColor(.38f,.58f,.25f); break;
        default: break;
    }
    DrawRect(Color,X+9.f,Y+H*0.38f,8.f,H*0.35f);
    DrawText(USurvivalInventoryComponent::ItemName(Type),FLinearColor::White,X+22.f,Y+H*0.30f,nullptr,0.9f);
    DrawText(FString::Printf(TEXT("x%d"),Stack.Count),FLinearColor(0.83f,0.88f,0.88f),X+22.f,Y+H*0.62f,nullptr,0.85f);
}

/** Renders quick slots 1-4 near the bottom of the viewport. */
void ASurvivalHUD::DrawQuickBar(const ASurvivalCharacter& Character)
{
    const float W=FMath::Min(108.f,Canvas->SizeX*0.22f);
    const float X=(Canvas->SizeX-W*4.f)*0.5f;
    const float Y=Canvas->SizeY-120.f;
    for(int32 I=0;I<4;++I) DrawSlot(Character,I,X+I*W,Y,W,58.f);
}

/** Lays out the backpack, weight, current selection and controls. */
void ASurvivalHUD::DrawInventory(const ASurvivalCharacter& Character)
{
    const float W=FMath::Min(650.f,Canvas->SizeX*0.90f);
    const float H=FMath::Min(455.f,Canvas->SizeY*0.83f);
    if(W<280.f || H<220.f) return;
    const float X=(Canvas->SizeX-W)*0.5f,Y=(Canvas->SizeY-H)*0.5f;
    DrawRect(FLinearColor(0.015f,0.025f,0.032f,0.96f),X,Y,W,H);
    DrawRect(FLinearColor(0.19f,0.52f,0.40f),X,Y,W,3.f);
    DrawText(TEXT("BACKPACK"),FLinearColor::White,X+18.f,Y+16.f,nullptr,1.35f);
    const float Mass=Character.Inventory->GetWeight()/1000.f;
    DrawText(FString::Printf(TEXT("Slots %d/12  |  %.2f / 30 kg"),Character.Inventory->GetUsedSlots(),Mass),FLinearColor(0.81f,0.87f,0.85f),X+18.f,Y+44.f);
    DrawRect(FLinearColor(0.13f,0.19f,0.20f),X+18.f,Y+64.f,W-36.f,6.f);
    DrawRect(FLinearColor(0.21f,0.65f,0.42f),X+18.f,Y+64.f,(W-36.f)*FMath::Clamp(Mass/30.f,0.f,1.f),6.f);
    GridX=X+18.f; GridY=Y+80.f; CellW=(W-36.f)/4.f; CellH=(H-155.f)/3.f;
    bGridVisible=true;
    for(int32 I=0;I<SurvivalInventory::Slots;++I) DrawSlot(Character,I,GridX+(I%4)*CellW,GridY+(I/4)*CellH,CellW,CellH);
    const float Footer=GridY+3.f*CellH+6.f;
    DrawText(TEXT("Click / arrows: select   F: use   G: drop one   H: drop stack"),FLinearColor::White,X+18.f,Footer,nullptr,0.85f);
    DrawText(TEXT("M: move / merge   N: split   I / Tab: close"),FLinearColor(0.75f,0.83f,0.82f),X+18.f,Footer+18.f,nullptr,0.85f);
    DrawText(Character.Inventory->GetNotice(),FLinearColor(0.95f,0.78f,0.38f),X+18.f,Footer+38.f,nullptr,0.9f);
}
