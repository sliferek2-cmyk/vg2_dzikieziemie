#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SurvivalInventoryModel.h"
#include "SurvivalHarvestModel.h"
#include "SurvivalBuildModel.h"
#include "SurvivalEquipmentModel.h"
#include "SurvivalStoryModel.h"
#include "SurvivalHero.h"
#include "SurvivalEquipmentVisualModel.h"
#include "SurvivalInventoryComponent.generated.h"

class USurvivalVitalsComponent;

/** Item definitions exposed to level designers. */
UENUM(BlueprintType)
enum class ESurvivalItem : uint8 { None=0, Food=1, Water=2, Wood=3, Stone=4, Bark=5, Branch=6, IronOre=7, CopperOre=8, Rope=9, Torch=10, StoneKnife=11, Cap=12, Tunic=13, Trousers=14, Boots=15, Gloves=16, Cloak=17, WoodenClub=18, WoodenShield=19, StoneAxe=20, StonePickaxe=21, WoodenSword=22, StoneSpear=23, HuntingBow=24, BattleAxe=25, WoodenStaff=26, StoneMace=27, Sling=28, StoneHammer=29, WoodenHoe=30, WoodenShovel=31, WovenHood=32, FiberVest=33, BarkSandals=34, Clay=35, Gold=36, OrcIron1=37, OrcIron2=38, OrcIron3=39, OrcHide1=40, OrcHide2=41, OrcHide3=42, OrcBronze1=43, OrcBronze2=44, OrcBronze3=45, LilyBlade=46, PineAxe=47, SunLance=48, SteppeHammer=49, FenSickle=50, RubyRapier=51, FrostAxe=52, AzureFork=53, ThornMace=54, AshBlade=55, PetalMail=56, PineMail=57, SunMail=58, SteppeMail=59, FenMail=60, RubyMail=61, FrostMail=62, AzureMail=63, ThornMail=64, AshMail=65, LilyBow=66, PineBow=67, SunBow=68, SteppeBow=69, FenBow=70, RubyBow=71, FrostBow=72, AzureBow=73, ThornBow=74, AshBow=75, WarChain=76, LilyShield=78, PineShield=79, SunShield=80, SteppeShield=81, FenShield=82, RubyShield=83, FrostShield=84, AzureShield=85, ThornShield=86, AshShield=87, ScoutHelm=88, ScoutChest=89, ScoutLegs=90, ScoutBoots=91, ScoutGloves=92, ScoutCape=93, RangerHelm=94, RangerChest=95, RangerLegs=96, RangerBoots=97, RangerGloves=98, RangerCape=99, BastionHelm=100, BastionChest=101, BastionLegs=102, BastionBoots=103, BastionGloves=104, BastionCape=105 };

/** Owns the inventory and exposes safe operations to character, HUD and pickups. */
UCLASS(ClassGroup=(Survival), meta=(BlueprintSpawnableComponent))
class SURVIVALSTARTER_API USurvivalInventoryComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    /** Adds items and returns actual accepted quantity. */
    UFUNCTION(BlueprintCallable, Category="Inventory")
    int32 AddItem(ESurvivalItem Type, int32 Quantity);

    /** Consumes one useful item only when it can restore a depleted vital. */
    bool UseItem(int32 Slot, USurvivalVitalsComponent* Vitals);

    /** Removes items after another action succeeds. */
    bool RemoveItem(int32 Slot,int32 Count);

    /** Splits a stack into an empty slot. */
    bool SplitItem(int32 Slot);

    /** Moves, merges or swaps stacks. */
    bool MoveItem(int32 From,int32 To);

    /** Atomically receives the resource node loot, retaining materials on failure. */
    SurvivalHarvest::Result CollectHarvest(SurvivalHarvest::Node& Node);

    /** Checks whether the complete construction recipe is available. */
    bool AllowsConstruction() const;
    bool CanBuild(SurvivalBuild::Piece Type,int32 Finish=0) const {return AllowsConstruction() && SurvivalBuild::CanBuild(Model,Type,Finish);}
    /** Pays the complete construction recipe only if possible. */
    int32 Copies(SurvivalBuild::Piece P,int32 Finish) const {return SurvivalBuild::Available(Model,P,Finish);}
    bool SpendBuild(SurvivalBuild::Piece Type,int32 Finish=0);
    /** Refunds half the cost only if the whole refund fits. */
    bool RefundBuild(SurvivalBuild::Piece Type,int32 Finish=0,int32 Wear=0) {return SurvivalBuild::Refund(Model,Type,Finish,Wear);}
    /** Checks whether the complete personal crafting recipe can be made. */
    bool CanCraft(int32 Index) const {return Story.AllowsRecipe(Index) && SurvivalEquipment::CanCraft(Model,Index);}
    /** Crafts one item using a transactional recipe. */
    bool Craft(int32 Index,int32 Requested=1);
    /** Preview legal output for a shift click. */
    int32 CraftLimit(int32 Index) const {return Story.AllowsRecipe(Index)?SurvivalEquipment::BatchCapacity(Model,Index):0;}
    /** Inspect costs independently from available slots. */
    bool HasIngredients(int32 Index) const {return SurvivalEquipment::HasCosts(Model,Index);}
    /** Merge duplicates without changing the quick bar assignments. */
    void MergeBackpack();
    /** Studies one eligible recipe without changing inventory. */
    bool LearnRecipe(int32 Index);
    /** Equips the selected equipment stack, swapping an existing item safely. */
    bool Equip(int32 Slot);
    /** Apply a landed melee hit to the torso slot. */
    int32 AbsorbOrcHit(int32 Loss){return Outfit.Absorb(Loss);}
    /** Equips a selected item into a compatible explicit equipment slot. */
    bool EquipTo(int32 Slot,int32 Target);
    /** Unequips a garment into the backpack. */
    bool Unequip(int32 Slot);
    /** Returns the current item for an equipment slot. */
    ESurvivalItem GetWorn(int32 Slot) const {return static_cast<ESurvivalItem>(SurvivalInventory::BasePiece(Outfit.Get(Slot)));}
    SurvivalInventory::Item WornId(int32 Slot) const {return Outfit.Get(Slot);}
    int32 ArmourCutIndex()const{return Outfit.ArmourCut;}
    int32 FabricIndex()const{return Outfit.Fabric;}
    int32 TrimIndex()const{return Outfit.Trim;}
    int32 ArmourGuard()const{return Outfit.HarnessGuard();}
    int32 CollectArmour(int32 Id,int32 Count){
        const auto Piece=static_cast<SurvivalInventory::Item>(Id);
        return SurvivalInventory::HarnessRank(Piece)<0?0:Model.Add(Piece,Count);
    }
    int32 RawCount(SurvivalInventory::Item Id)const{return Model.Count(Id);}
    static FString PieceName(SurvivalInventory::Item Id);
    /** Grants the original starter tools once, preserving existing key controls. */
    bool GrantStarterTools() {return Outfit.GrantStarterTools();}
    /** Returns the separate worn mass. */
    int32 ArmourGrams()const{return Outfit.ArmourGrams();}
    int32 GetWornWeight() const {return Outfit.Weight();}
    /** Name of a equipment slot. */
    static FString EquipmentSlotName(int32 Slot);
    /** Starts the narrative once after the starter inventory is created. */
    bool BeginStory() {return Story.Begin();}
    /** Enables an irreversible test mode for this pawn session. */
    bool EnterSandbox();
    /** Issue missing sandbox weapons without changing campaign rewards. */
    void RequestArsenal();
    /** Mentor conversation; rewards are knowledge milestones, not duplicated items. */
    void TalkToMentor();
    /** Resolves the selected item against authoritative worn slots. */
    ESurvivalItem GetActiveVisualItem(int32 Slot,SurvivalHarvest::Tool Tool) const {return static_cast<ESurvivalItem>(SurvivalEquipmentVisual::ActiveItem(Outfit,Slot,Tool));}
    /** Exposes immutable stats to vitals and HUD. */
    const DzHero::Progress& HeroStats() const {return Training;}
    /** Awards practice only in an authoritative solo world. */
    void PracticeHero(int Discipline,int Units=1);
    /** Ephemeral feedback, excluded from persistent saves. */
    FString TrainingMessage;
    double TrainingUntil=0.;
    /** Current quest/knowledge state for HUD and integration tests. */
    const SurvivalStory::Model& GetStory() const {return Story;}
    /** Current carried count of a material. */
    int32 CountItem(ESurvivalItem Type) const {return Model.Count(static_cast<SurvivalInventory::Item>(Type));}
    /** Provides a read-only copy of the slot for the HUD. */
    SurvivalInventory::Stack GetSlot(int32 Slot) const { return Model.Get(Slot); }

    /** Total mass in grams. */
    int32 GetWeight() const { return Model.Weight(); }

    /** Number of occupied slots. */
    int32 GetUsedSlots() const { return Model.Used(); }

    /** Human-readable item name. */
    static FString ItemName(ESurvivalItem Type);

    /** Records last inventory action for the HUD. */
    void SetNotice(const FString& Text);
    /** Expire world feedback while keeping the last action inside the inventory. */
    bool NoticeFresh() const;

    /** Reads feedback from the last inventory action. */
    const FString& GetNotice() const { return Notice; }

private:
    friend class ASurvivalCharacter;
    /** Adds a completion notice only when a real objective changed. */
    void ReportProgress(bool Changed);
    SurvivalStory::Model Story;
    DzHero::Progress Training;
    /** Earliest world time at which another serving may be used. */
    double ServingReady=0.;
    SurvivalInventory::Model Model;
    SurvivalEquipment::Outfit Outfit;
    FString Notice;
    double NoticeUntil=0.;
};

