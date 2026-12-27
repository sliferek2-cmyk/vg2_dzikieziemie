#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SurvivalHUD.generated.h"

class ASurvivalCharacter;
class UTexture2D;

/** Draws an immediately usable survival HUD without external UMG assets. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalHUD : public AHUD
{
    GENERATED_BODY()

public:
    UPROPERTY(Transient) TObjectPtr<UTexture2D> IconSheet;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> TerrainMap;
    TArray<FColor> Relief;
    uint32 ChartCRC=0;
    int32 LoadedFinish=-1;
    /** One cached BGRA texture for the tree, sockets, symbols and both alphabets. */
    UPROPERTY(Transient) TObjectPtr<UTexture2D> SkillAtlas;
    uint8 SkillWidths[256]{};
    bool SkillAtlasAttempted=false;
    /** Use the compact text view if an older game package has no atlas. */
    bool DrawSkillAtlas(const ASurvivalCharacter& Player);
    /** Cache the offline-generated atlas once per HUD lifetime. */
    bool LoadSkillAtlas();
    /** Renders labeled survival bars and input hints. */
    /** Draw a charcoal surface with engraved corners on large panels. */
    void LedgerBox(FLinearColor Tint,float X,float Y,float W,float H);
    /** Use the book atlas for labels with an engine fallback. */
    void LedgerText(const FString& Value,FLinearColor Tint,float X,float Y,UFont* Font=nullptr,float Scale=1.f,bool Position=false);
    /** Draw one stamp without changing layout or hit targets. */
    void Stamp(int32 ID,float X,float Y,float Size,FLinearColor Tint);
    /** Use the viewport pointer only for visual feedback. */
    bool OverCell(float X,float Y,float W,float H);
    virtual void DrawHUD() override;
    void DrawMira(const ASurvivalCharacter& C);
    /** Render training, derived rates and the selected talent. */
    void DrawAttributeTree(const ASurvivalCharacter& Player,float X,float Y,float S);
    /** Draw the common ledger header and selected page. */
    void DrawHeroSheet(const ASurvivalCharacter& Player);

    /** Resolves a mouse position into a backpack slot. */
    int32 InventorySlotAt(float X,float Y) const;
    /** Resolves a click in the clothing panel or -1. */
    int32 EquipmentSlotAt(float X,float Y) const;
    /** Resolves a click in the crafting panel or -1. */
    int32 RecipeAt(float X,float Y) const;
    /** Cycles the recipe page only when the visible page control is clicked. */
    bool ChangeRecipePageAt(float X,float Y);
    /** True when a click falls inside the 3D preview. */
    bool IsPreviewAt(float X,float Y) const;
    /** Test the visible stack consolidation control. */
    bool MergeAt(float X,float Y) const;
    /** Pin or unpin one recipe for gathering. */
    void ToggleTracked(int32 Recipe);

    /** Return the clicked profile row or -1 outside the controls. */
    int32 StyleAt(float X,float Y) const;
    /** Left and right halves decrement and increment respectively. */
    int32 StyleDirection(float X) const {return X<StyleX+StyleW*.5f?-1:1;}
private:
    float StyleX=0,StyleY=0,StyleW=0,StyleH=0;
    /** Draw a full-size model alongside the appearance controls. */
    void DrawStyle(const ASurvivalCharacter& Character);
    /** Draws the active quest tracker and optional expanded journal. */
    /** Present shared stock, current action and both offers. */
    void DrawMarket(const ASurvivalCharacter& Hero);
    void DrawValley(const ASurvivalCharacter& Hero);
    void DrawStory(const ASurvivalCharacter& Character);
    /** Draws the backpack overlay and permanent quick bar. */
    void DrawInventory(const ASurvivalCharacter& Character);
    /** Loads and caches the original icon for an item (including missing-art results). */
    UTexture2D* GetItemIcon(int32 ItemID);
    UPROPERTY() TMap<int32,TObjectPtr<UTexture2D>> ItemIcons;
    /** Draws one slot at a screen position. */
    void DrawSlot(const ASurvivalCharacter& Character,int32 Index,float X,float Y,float W,float H);
    /** Draws the permanent quick bar. */
    void DrawQuickBar(const ASurvivalCharacter& Character);
    float GridX=0.f, GridY=0.f, CellW=0.f, CellH=0.f;
    bool bGridVisible=false;
    float EquipX=0,EquipY=0,EquipW=0,EquipH=0;
    int32 CraftPage=0,Tracked=-1;
    /** Build the live owned/needed line across all stacks. */
    FString Ingredients(const ASurvivalCharacter& Character,int32 Recipe) const;
    /** Draw a tracked recipe in the world HUD. */
    void DrawTracker(const ASurvivalCharacter& Character);
    /** Draw target health and transient, separate hit and defense readouts. */
    void DrawHuntLevels(const ASurvivalCharacter& Hero,bool Tour);
    void DrawDuel(const ASurvivalCharacter& Hero);
    /** Render one rising message with an outline and independent fade. */
    void DrawDuelPoint(const FString& Label,FLinearColor Tint,float X,float Y,float Alpha);
    /** Draw crafting rows and their explicit action labels. */
    void DrawRecipes(const ASurvivalCharacter& Character,float Scale);
    float CraftX=0,CraftY=0,CraftW=0,CraftH=0;
    float PreviewX=0,PreviewY=0,PreviewW=0,PreviewH=0;
    /** Draws one labeled vital bar with a clamped fill width. */
    void DrawVital(const FString& Label, float Value, float Y, const FLinearColor& Color);
};
