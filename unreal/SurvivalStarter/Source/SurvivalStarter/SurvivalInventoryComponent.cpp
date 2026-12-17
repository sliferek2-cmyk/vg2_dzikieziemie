#include "SurvivalInventoryComponent.h"
#include "SurvivalVitalsComponent.h"

/** Adds only items accepted by the bounded model and reports pickup result. */
int32 USurvivalInventoryComponent::AddItem(ESurvivalItem Type,int32 Quantity)
{
    const int32 Accepted=Model.Add(static_cast<SurvivalInventory::Item>(Type),Quantity);
    SetNotice(Accepted>0 ? FString::Printf(TEXT("Picked up %d x %s%s"),Accepted,*ItemName(Type),Accepted<Quantity?TEXT(" (backpack full)"):TEXT("")) : TEXT("No room / invalid item"));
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
    if((Food && State.Hunger>=100.f) || (Water && State.Thirst>=100.f)) { SetNotice(TEXT("Already full")); return false; }
    if(!Model.Remove(Slot,1)) return false;
    Vitals->Consume(Food?25.f:0.f,Water?30.f:0.f);
    SetNotice(Food?TEXT("Ate berries +25 FOOD"):TEXT("Drank water +30 WATER"));
    return true;
}

/** Removes only available inventory quantity. */
bool USurvivalInventoryComponent::RemoveItem(int32 Slot,int32 Count) { return Model.Remove(Slot,Count); }

/** Moves stack and publishes result. */
bool USurvivalInventoryComponent::MoveItem(int32 From,int32 To)
{
    const bool Done=Model.Move(From,To);
    SetNotice(Done?TEXT("Stack moved / merged"):TEXT("Cannot move stack"));
    return Done;
}

/** Maps stable identifiers into readable labels. */
FString USurvivalInventoryComponent::ItemName(ESurvivalItem Type)
{
    switch(Type) {
        case ESurvivalItem::Food: return TEXT("Berries");
        case ESurvivalItem::Water: return TEXT("Water");
        case ESurvivalItem::Wood: return TEXT("Wood");
        case ESurvivalItem::Stone: return TEXT("Stone");
        case ESurvivalItem::Bark: return TEXT("Bark");
        case ESurvivalItem::Branch: return TEXT("Branch");
        case ESurvivalItem::IronOre: return TEXT("Iron ore");
        case ESurvivalItem::CopperOre: return TEXT("Copper ore");
        case ESurvivalItem::Rope: return TEXT("Rope");
        case ESurvivalItem::Torch: return TEXT("Torch");
        case ESurvivalItem::StoneKnife: return TEXT("Stone knife");
        case ESurvivalItem::Cap: return TEXT("Cap");
        case ESurvivalItem::Tunic: return TEXT("Tunic");
        case ESurvivalItem::Trousers: return TEXT("Trousers");
        case ESurvivalItem::Boots: return TEXT("Boots");
        case ESurvivalItem::Gloves: return TEXT("Gloves");
        case ESurvivalItem::Cloak: return TEXT("Cloak");
        case ESurvivalItem::WoodenClub: return TEXT("Wooden club");
        case ESurvivalItem::WoodenShield: return TEXT("Wooden shield");
        case ESurvivalItem::StoneAxe: return TEXT("Stone axe");
        case ESurvivalItem::StonePickaxe: return TEXT("Stone pickaxe");
        case ESurvivalItem::WoodenSword: return TEXT("Wooden sword");
        case ESurvivalItem::StoneSpear: return TEXT("Stone spear");
        case ESurvivalItem::HuntingBow: return TEXT("Hunting bow");
        case ESurvivalItem::BattleAxe: return TEXT("Battle axe");
        default: return TEXT("Empty");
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
    return Node.Collect(Model);
}


/** Crafts one item while retaining all input resources if output cannot fit. */
bool USurvivalInventoryComponent::Craft(int32 Index)
{
    const bool Done=SurvivalEquipment::Craft(Model,Index);
    const auto Def=SurvivalEquipment::Definition(Index);
    SetNotice(Done?FString::Printf(TEXT("Crafted %s"),*ItemName(static_cast<ESurvivalItem>(Def.Output))):TEXT("Missing materials or backpack space"));
    return Done;
}

/** Equips a equipment item with safe replacement of an existing item. */
bool USurvivalInventoryComponent::Equip(int32 Slot)
{
    const auto Stack=Model.Get(Slot);
    const bool Done=Outfit.Equip(Model,Slot);
    SetNotice(Done?FString::Printf(TEXT("Equipped %s"),*ItemName(static_cast<ESurvivalItem>(Stack.Type))):TEXT("Cannot equip this item"));
    return Done;
}

/** Equips to a compatible explicit slot, retaining both items if the swap cannot fit. */
bool USurvivalInventoryComponent::EquipTo(int32 Slot,int32 Target)
{
    const auto Stack=Model.Get(Slot);
    const bool Done=Outfit.EquipTo(Model,Slot,static_cast<SurvivalEquipment::Slot>(Target));
    SetNotice(Done?FString::Printf(TEXT("Equipped %s"),*ItemName(static_cast<ESurvivalItem>(Stack.Type))):TEXT("Cannot equip in this slot"));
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
        case SurvivalEquipment::Slot::Head:return TEXT("Head");
        case SurvivalEquipment::Slot::Chest:return TEXT("Torso");
        case SurvivalEquipment::Slot::Legs:return TEXT("Legs");
        case SurvivalEquipment::Slot::Feet:return TEXT("Feet");
        case SurvivalEquipment::Slot::Hands:return TEXT("Hands");
        case SurvivalEquipment::Slot::Cloak:return TEXT("Cloak");
        case SurvivalEquipment::Slot::Weapon:return TEXT("Weapon 1");
        case SurvivalEquipment::Slot::BackupWeapon:return TEXT("Weapon 2");
        case SurvivalEquipment::Slot::Shield:return TEXT("Shield");
        case SurvivalEquipment::Slot::Axe:return TEXT("Axe");
        case SurvivalEquipment::Slot::Pickaxe:return TEXT("Pickaxe");
        case SurvivalEquipment::Slot::Utility:return TEXT("Utility");
        default:return TEXT("-");
    }
}

