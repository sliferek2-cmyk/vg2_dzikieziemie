#include "SurvivalInventoryComponent.h"
#include "SurvivalVitalsComponent.h"
#include "SurvivalBiomes.h"
#include "Engine/World.h"

/** Restart the feedback window even when the same item was collected twice. */
void USurvivalInventoryComponent::SetNotice(const FString& Text)
{
    Notice=Text;
    NoticeUntil=GetWorld()?GetWorld()->GetTimeSeconds()+4.:0.;
}

/** Read the world clock without enabling component ticking. */
bool USurvivalInventoryComponent::NoticeFresh() const
{
    return !Notice.IsEmpty() && GetWorld() && GetWorld()->GetTimeSeconds()<NoticeUntil;
}

/** Adds only items accepted by the bounded model and reports pickup result. */
int32 USurvivalInventoryComponent::AddItem(ESurvivalItem Type,int32 Quantity)
{
    const int32 Accepted=Model.Add(static_cast<SurvivalInventory::Item>(Type),Quantity);
    SetNotice(Accepted>0 ? FString::Printf(TEXT("Picked up %d x %s%s"),Accepted,*ItemName(Type),Accepted<Quantity?TEXT(" (backpack full)"):TEXT("")) : TEXT("No room / invalid item"));
    if(Accepted>0) ReportProgress(Story.ObserveGathering(Model));
    return Accepted;
}

/** Removes one consumable only if it can replenish survival stats. */
bool USurvivalInventoryComponent::UseItem(int32 Slot,USurvivalVitalsComponent* Vitals)
{
    const auto Stack=Model.Get(Slot);
    if(!IsValid(Vitals) || Stack.Count==0) { SetNotice(TEXT("Empty slot")); return false; }
    const auto State=Vitals->GetVitals();
    if(State.Health<=0.f) { SetNotice(TEXT("Cannot use items while dead")); return false; }
    const bool Food=Stack.Type==SurvivalInventory::Item::Food;
    const bool Water=Stack.Type==SurvivalInventory::Item::Water;
    if(!Food && !Water) { SetNotice(TEXT("Material - not consumable")); return false; }
    if(!GetWorld()) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    if(Now<ServingReady) return false;
    const float Gain=Model.TakeServing(Slot,State.Health,State.Hunger,State.Thirst,Now,ServingReady);
    if(Gain<=0.f) {
        SetNotice(Food?TEXT("Already full - berries kept"):TEXT("Not thirsty - water kept"));
        return false;
    }
    Vitals->Consume(Food?Gain:0.f,Water?Gain:0.f);
    SetNotice(FString::Printf(TEXT("%s +%.1f %s  |  %d left"),Food?TEXT("Ate berries"):TEXT("Drank water"),
        Gain,Food?TEXT("FOOD"):TEXT("WATER"),Model.Count(Stack.Type)));
    return true;
}

/** Removes only available inventory quantity. */
bool USurvivalInventoryComponent::RemoveItem(int32 Slot,int32 Count) { return Model.Remove(Slot,Count); }

/** Moves stack and publishes result. */
bool USurvivalInventoryComponent::MoveItem(int32 From,int32 To)
{
    const bool Done=Model.Move(From,To);
    SetNotice(Done?TEXT("Przeniesiono przedmioty"):TEXT("Nie można przenieść stosu"));
    return Done;
}

FString USurvivalInventoryComponent::PieceName(SurvivalInventory::Item Id)
{
    const int32 RankId=SurvivalInventory::HarnessRank(Id);
    const int32 SuitId=SurvivalInventory::Historical(Id);
    if(SuitId>=0)return FString::Printf(TEXT("%s • %s (%d%%)"),UTF8_TO_TCHAR(SurvivalInventory::HarnessName(Id)),
        UTF8_TO_TCHAR(SurvivalInventory::Houses[SuitId]),SurvivalInventory::Protection(Id));
    if(RankId<0)return ItemName(static_cast<ESurvivalItem>(Id));
    return FString::Printf(TEXT("%s • %s (%d%%)"),UTF8_TO_TCHAR(SurvivalInventory::HarnessName(Id)),
        UTF8_TO_TCHAR(DzHabitat::Names[DzHabitat::Order[RankId]]),SurvivalInventory::Protection(Id));
}

/** Maps stable identifiers into readable labels. */
FString USurvivalInventoryComponent::ItemName(ESurvivalItem Type)
{
    const auto Regional=static_cast<SurvivalInventory::Item>(Type);
    if(SurvivalInventory::Harness(Regional))return FString::Printf(TEXT("%s (%d%%)"),
        UTF8_TO_TCHAR(SurvivalInventory::HarnessName(Regional)),SurvivalInventory::Protection(Regional));
    if(SurvivalInventory::LocalShield(Regional))return UTF8_TO_TCHAR(SurvivalInventory::ShieldName(Regional));
    if(SurvivalInventory::LocalBow(Regional))return UTF8_TO_TCHAR(SurvivalInventory::BowName(Regional));
    if(SurvivalInventory::Grade(Regional)>=0)return UTF8_TO_TCHAR(SurvivalInventory::LocalName(Regional));
    switch(Type) {
        case ESurvivalItem::Food: return TEXT("Jagody");
        case ESurvivalItem::Water: return TEXT("Woda");
        case ESurvivalItem::Wood: return TEXT("Drewno");
        case ESurvivalItem::Stone: return TEXT("Kamień");
        case ESurvivalItem::Bark: return TEXT("Kora");
        case ESurvivalItem::Branch: return TEXT("Gałąź");
        case ESurvivalItem::IronOre: return TEXT("Ruda żelaza");
        case ESurvivalItem::CopperOre: return TEXT("Ruda miedzi");
        case ESurvivalItem::Rope: return TEXT("Lina");
        case ESurvivalItem::Torch: return TEXT("Pochodnia");
        case ESurvivalItem::StoneKnife: return TEXT("Kamienny nóż");
        case ESurvivalItem::Cap: return TEXT("Czapka");
        case ESurvivalItem::Tunic: return TEXT("Tunika");
        case ESurvivalItem::Trousers: return TEXT("Spodnie");
        case ESurvivalItem::Boots: return TEXT("Buty");
        case ESurvivalItem::Gloves: return TEXT("Rękawice");
        case ESurvivalItem::Cloak: return TEXT("Płaszcz");
        case ESurvivalItem::WoodenClub: return TEXT("Pałka");
        case ESurvivalItem::WoodenShield: return TEXT("Tarcza");
        case ESurvivalItem::StoneAxe: return TEXT("Kamienna siekiera");
        case ESurvivalItem::WarChain: return TEXT("Łańcuch bojowy");
        case ESurvivalItem::StonePickaxe: return TEXT("Kilof");
        case ESurvivalItem::WoodenSword: return TEXT("Drewniany miecz");
        case ESurvivalItem::StoneSpear: return TEXT("Włócznia");
        case ESurvivalItem::HuntingBow: return TEXT("Łuk myśliwski");
        case ESurvivalItem::BattleAxe: return TEXT("Topór bojowy");
        case ESurvivalItem::WoodenStaff: return TEXT("Kostur");
        case ESurvivalItem::StoneMace: return TEXT("Buława");
        case ESurvivalItem::Sling: return TEXT("Proca");
        case ESurvivalItem::StoneHammer: return TEXT("Młot");
        case ESurvivalItem::WoodenHoe: return TEXT("Motyka");
        case ESurvivalItem::WoodenShovel: return TEXT("Łopata");
        case ESurvivalItem::WovenHood: return TEXT("Kaptur");
        case ESurvivalItem::FiberVest: return TEXT("Kamizelka");
        case ESurvivalItem::Clay:return TEXT("Glina");
        case ESurvivalItem::Gold:return TEXT("Złoto");
        case ESurvivalItem::OrcIron1:return TEXT("Żelazny kirys 1/3");
        case ESurvivalItem::OrcIron2:return TEXT("Żelazny kirys 2/3");
        case ESurvivalItem::OrcIron3:return TEXT("Żelazny kirys 3/3");
        case ESurvivalItem::OrcHide1:return TEXT("Skórzany kaftan 1/3");
        case ESurvivalItem::OrcHide2:return TEXT("Skórzany kaftan 2/3");
        case ESurvivalItem::OrcHide3:return TEXT("Skórzany kaftan 3/3");
        case ESurvivalItem::OrcBronze1:return TEXT("Pancerz z brązu 1/3");
        case ESurvivalItem::OrcBronze2:return TEXT("Pancerz z brązu 2/3");
        case ESurvivalItem::OrcBronze3:return TEXT("Pancerz z brązu 3/3");
        case ESurvivalItem::BarkSandals: return TEXT("Sandały");
        default: return TEXT("Puste");
    }
}

/** Splits selected stack while preserving weight and quantity. */
bool USurvivalInventoryComponent::SplitItem(int32 Slot)
{
    const bool Done=Model.Split(Slot);
    SetNotice(Done?TEXT("Stack split"):TEXT("Need two items and a free slot"));
    return Done;
}

/** Receives a complete loot bundle or keeps the node unchanged. */
SurvivalHarvest::Result USurvivalInventoryComponent::CollectHarvest(SurvivalHarvest::Node& Node)
{
    const int Units=Node.GetLoot();
    const auto Result=Node.Collect(Model);
    if(Result==SurvivalHarvest::Result::Collected) {
        PracticeHero(Node.GetKind()==SurvivalHarvest::Kind::Tree?DzHero::Wood:DzHero::Ore,Units);
        ReportProgress(Story.ObserveGathering(Model));
    }
    return Result;
}


/** Studies a recipe after its prerequisite knowledge has been acquired. */
bool USurvivalInventoryComponent::LearnRecipe(int32 Index)
{
    if(Story.LearnRecipe(Index)) {
        SetNotice(FString::Printf(TEXT("Recipe learned: %s"),*ItemName(static_cast<ESurvivalItem>(SurvivalEquipment::Definition(Index).Output))));
        return true;
    }
    SetNotice(Story.AllowsRecipe(Index)?TEXT("Recipe already known"):TEXT("Complete the required mentor lesson first"));
    return false;
}

/** Crafts one item while retaining all input resources if output cannot fit. */
bool USurvivalInventoryComponent::Craft(int32 Index,int32 Requested)
{
    if(!Story.AllowsRecipe(Index)) {
        if(Story.CanLearnRecipe(Index)) SetNotice(TEXT("Right-click the recipe to learn it first"));
        else SetNotice(FString::Printf(TEXT("Learn %s through quests"),UTF8_TO_TCHAR(SurvivalStory::SkillName(SurvivalStory::RequiredForRecipe(Index)))));
        return false;
    }
    const int32 Made=SurvivalEquipment::CraftBatch(Model,Index,Requested);
    const auto Def=SurvivalEquipment::Definition(Index);
    if(!Made) {
        SetNotice(HasIngredients(Index)?TEXT("No room for output - free a slot or reduce weight"):TEXT("Missing ingredients - check owned / required"));
        return false;
    }
    PracticeHero(DzHero::Craft,Made);
    const bool Advanced=Story.Crafted(Index);
    SetNotice(FString::Printf(TEXT("Crafted %d x %s%s"),Made*Def.Count,*ItemName(static_cast<ESurvivalItem>(Def.Output)),
        Advanced?TEXT("  |  Quest updated [J]"):TEXT("")));
    return true;
}

/** Preserve hotbar positions and report the number of slots actually freed. */
void USurvivalInventoryComponent::MergeBackpack()
{
    const int32 Freed=Model.MergeSpareStacks();
    SetNotice(FString::Printf(TEXT("Stacks combined   |   Slots freed: %d"),Freed));
}

/** Equips a equipment item with safe replacement of an existing item. */
bool USurvivalInventoryComponent::Equip(int32 Slot)
{
    const auto Stack=Model.Get(Slot);
    const bool Done=Outfit.Equip(Model,Slot);
    SetNotice(Done?FString::Printf(TEXT("Założono %s"),*PieceName(Stack.Type)):TEXT("Cannot equip this item"));
    if(Done) ReportProgress(Story.Equipped(Stack.Type));
    return Done;
}

/** Equips to a compatible explicit slot, retaining both items if the swap cannot fit. */
bool USurvivalInventoryComponent::EquipTo(int32 Slot,int32 Target)
{
    const auto Stack=Model.Get(Slot);
    const bool Done=Outfit.EquipTo(Model,Slot,static_cast<SurvivalEquipment::Slot>(Target));
    SetNotice(Done?FString::Printf(TEXT("Założono %s"),*PieceName(Stack.Type)):TEXT("Przedmiot nie pasuje do tego miejsca"));
    if(Done) ReportProgress(Story.Equipped(Stack.Type));
    return Done;
}

/** Moves an equipped item into a valid backpack stack. */
bool USurvivalInventoryComponent::Unequip(int32 Slot)
{
    const bool Done=Outfit.Unequip(Model,Slot);
    SetNotice(Done?TEXT("Equipment returned to backpack"):TEXT("Empty equipment slot or backpack full"));
    return Done;
}

/** Maps stable equipment slot IDs to labels. */
FString USurvivalInventoryComponent::EquipmentSlotName(int32 Slot)
{
    switch(static_cast<SurvivalEquipment::Slot>(Slot)) {
        case SurvivalEquipment::Slot::Head:return TEXT("Głowa");
        case SurvivalEquipment::Slot::Chest:return TEXT("Tułów");
        case SurvivalEquipment::Slot::Legs:return TEXT("Nogi");
        case SurvivalEquipment::Slot::Feet:return TEXT("Stopy");
        case SurvivalEquipment::Slot::Hands:return TEXT("Dłonie");
        case SurvivalEquipment::Slot::Cloak:return TEXT("Płaszcz");
        case SurvivalEquipment::Slot::Weapon:return TEXT("Broń I");
        case SurvivalEquipment::Slot::BackupWeapon:return TEXT("Broń II");
        case SurvivalEquipment::Slot::Shield:return TEXT("Tarcza");
        case SurvivalEquipment::Slot::Axe:return TEXT("Topór");
        case SurvivalEquipment::Slot::Pickaxe:return TEXT("Kilof");
        case SurvivalEquipment::Slot::Utility:return TEXT("Narzędzie");
        default:return TEXT("-");
    }
}



/** Authoritatively checks knowledge and cost before a paid building action advances the chapter. */
bool USurvivalInventoryComponent::AllowsConstruction() const
{
    return Story.AllowsBuild() || (GetOwner() && GetOwner()->GetNetMode()==NM_Standalone);
}
/** Charge for materials before progressing the story. */
bool USurvivalInventoryComponent::SpendBuild(SurvivalBuild::Piece Type,int32 Finish)
{
    if(!AllowsConstruction() || !SurvivalBuild::Spend(Model,Type,Finish)) return false;
    ReportProgress(Story.Built(Type)); return true;
}

/** Leaves progression disabled until a fresh play session. */
bool USurvivalInventoryComponent::EnterSandbox()
{
    const bool Changed=Story.EnterSandbox();
    if(Changed) SetNotice(TEXT("SANDBOX: all recipes unlocked; story frozen until restart"));
    return Changed;
}

/** Never switch the story mode implicitly on an armory request. */
void USurvivalInventoryComponent::RequestArsenal()
{
    if(Story.GetMode()!=SurvivalStory::Mode::Sandbox) {
        SetNotice(TEXT("Armory requires F9 sandbox (pauses story until restart)"));
        return;
    }
    const int32 Missing=Outfit.SupplyArsenal(Model,true);
    if(Missing>0) SetNotice(FString::Printf(TEXT("Missing %d items | Free space or weight, press K again"),Missing));
    else SetNotice(TEXT("9 weapons + shield ready | 7 / 8 draw | Tab to swap"));
}

/** Mentor advances intro/report; repeat conversations provide current advice only. */
void USurvivalInventoryComponent::TalkToMentor()
{
    Story.Talk(Model);
    SetNotice(FString(TEXT("Mentor: "))+UTF8_TO_TCHAR(SurvivalStory::Dialogue(Story.GetStage())));
}

/** Shows a new milestone when its underlying transaction succeeds. */
void USurvivalInventoryComponent::ReportProgress(bool Changed)
{
    if(Changed) SetNotice(FString::Printf(TEXT("Quest updated: %s"),UTF8_TO_TCHAR(SurvivalStory::Title(Story.GetStage()))));
}


/** Training rooms and film captures cannot generate campaign rewards. */
void USurvivalInventoryComponent::PracticeHero(int Discipline,int Units)
{
    if(!GetOwner() || !GetOwner()->HasAuthority() ||
        FParse::Param(FCommandLine::Get(),TEXT("DuelArena")) ||
        FParse::Param(FCommandLine::Get(),TEXT("DZGroundMovie"))) return;
    const int Before=Training.Level();
    const int Gain=Training.Earn(Discipline,Units,Story);
    if(!Gain || !GetWorld()) return;
    TrainingMessage=Before!=Training.Level()?FString::Printf(TEXT("Awans na poziom %d   +1 punkt postaci   [Insert]"),Training.Level()):
        Discipline==DzHero::Battle?FString::Printf(TEXT("+%d PD postaci   [Insert]"),Gain):FString::Printf(TEXT("+%d praktyki   [Insert]"),Gain);
    TrainingUntil=GetWorld()->GetTimeSeconds()+3.;
}
