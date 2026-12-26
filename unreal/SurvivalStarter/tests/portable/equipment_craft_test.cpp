#include "../../Source/SurvivalStarter/SurvivalEquipmentModel.h"
#include "../../Source/SurvivalStarter/SurvivalMovementModel.h"
#include <cassert>
#include <iostream>

using namespace SurvivalInventory;
using namespace SurvivalEquipment;

/** Locates the first stack of a given item for player-like equip actions. */
static int Find(const Model& Pack,Item Type)
{
    for(int I=0;I<SurvivalInventory::Slots;++I) if(Pack.Get(I).Type==Type) return I;
    return -1;
}

/** Fills every remaining inventory slot by splitting food while keeping a bark stack intact. */
static void FillSlots(Model& Pack)
{
    Pack.Add(Item::Food,30);
    while(Pack.Used()<SurvivalInventory::Slots) {
        bool Done=false;
        for(int I=0;I<SurvivalInventory::Slots;++I)
            if(Pack.Get(I).Type==Item::Food && Pack.Get(I).Count>=2 && Pack.Split(I)) {Done=true;break;}
        assert(Done);
    }
}

/** Tests all catalogue recipes, invalid requests, and exact transaction conservation. */
static void TestCraft()
{
    for(int I=0;I<Recipes;++I) {
        Model Pack;
        const auto R=Definition(I);
        assert(R.Output!=Item::None && R.Count==1 && UnitGrams(R.Output)>0);
        assert(!CanCraft(Pack,I) && !Craft(Pack,I));
        for(auto Cost:R.Cost) if(Cost.Count) assert(Pack.Add(Cost.Type,Cost.Count)==Cost.Count);
        assert(CanCraft(Pack,I));
        assert(Craft(Pack,I) && Pack.Count(R.Output)==1);
        for(auto Cost:R.Cost) if(Cost.Count) assert(Pack.Count(Cost.Type)==0);
        assert(!Craft(Pack,I));
    }
    Model Pack; assert(!Craft(Pack,-1) && !CanCraft(Pack,Recipes));
    Pack.Add(Item::Bark,20); FillSlots(Pack);
    const int Weight=Pack.Weight(),Bark=Pack.Count(Item::Bark);
    assert(!CanCraft(Pack,0) && !Craft(Pack,0));
    assert(Pack.Weight()==Weight && Pack.Count(Item::Bark)==Bark && Pack.Count(Item::Rope)==0);
}

/** Full personal-crafting-to-wearing flow; no duplicate garment or material loss. */
static void TestOutfit()
{
    Model Pack; Outfit Worn;
    assert(Worn.Get(-1)==Item::None && Worn.Get(SurvivalEquipment::Slots)==Item::None && Worn.Weight()==0);
    assert(!Worn.Unequip(Pack,-1) && !Worn.Equip(Pack,-1));
    Pack.Add(Item::Bark,8);
    assert(Craft(Pack,0) && Craft(Pack,0) && Craft(Pack,4)); // rope, rope, tunic
    const int Mass=Pack.Weight();
    assert(Worn.Equip(Pack,Find(Pack,Item::Tunic)));
    assert(Worn.Get(static_cast<int>(Slot::Chest))==Item::Tunic && Pack.Count(Item::Tunic)==0);
    assert(Pack.Weight()+Worn.Weight()==Mass);
    assert(!Worn.Equip(Pack,Find(Pack,Item::Bark)));
    Pack.Add(Item::Tunic,1);
    assert(Worn.Equip(Pack,Find(Pack,Item::Tunic)) && Pack.Count(Item::Tunic)==1);
    assert(Worn.Unequip(Pack,static_cast<int>(Slot::Chest)) && Pack.Count(Item::Tunic)==2);
    assert(!Worn.Unequip(Pack,static_cast<int>(Slot::Chest)));
    const std::array<Item,5> Garments={Item::Cap,Item::Tunic,Item::Trousers,Item::Boots,Item::Gloves};
    for(int I=0;I<static_cast<int>(Garments.size());++I) {
        assert(static_cast<int>(EquipmentSlot(Garments[I]))==I);
        Pack.Add(Garments[I],1); assert(Worn.Equip(Pack,Find(Pack,Garments[I])));
        assert(Worn.Get(I)==Garments[I]);
    }
    assert(EquipmentSlot(Item::Wood)==Slot::Count);
    Model Filled; Outfit Head;
    Filled.Add(Item::Cap,1); assert(Head.Equip(Filled,Find(Filled,Item::Cap)));
    FillSlots(Filled);
    assert(!Head.Unequip(Filled,0) && Head.Get(0)==Item::Cap && Filled.Count(Item::Cap)==0);
}

/** Checks every new slot, one-time starter gear, compatible weapon swaps and failure conservation. */
static void TestLoadout()
{
    Model Pack; Outfit Gear;
    assert(Gear.GrantStarterTools() && !Gear.GrantStarterTools());
    assert(Gear.Get(static_cast<int>(Slot::Axe))==Item::StoneAxe);
    assert(Gear.Get(static_cast<int>(Slot::Pickaxe))==Item::StonePickaxe);
    assert(Gear.Unequip(Pack,static_cast<int>(Slot::Axe)));
    assert(Gear.Get(static_cast<int>(Slot::Axe))==Item::None && !Gear.GrantStarterTools());
    assert(Gear.Equip(Pack,Find(Pack,Item::StoneAxe)));
    const std::array<Item,4> NewGear={Item::Cloak,Item::WoodenClub,Item::WoodenShield,Item::Torch};
    for(auto Type:NewGear) {
        const auto Target=EquipmentSlot(Type);
        assert(Target!=Slot::Count && Pack.Add(Type,1)==1);
        const int Mass=Pack.Weight()+Gear.Weight();
        assert(Gear.Equip(Pack,Find(Pack,Type)));
        assert(Gear.Get(static_cast<int>(Target))==Type && Pack.Weight()+Gear.Weight()==Mass);
    }
    assert(Gear.Get(static_cast<int>(Slot::Cloak))==Item::Cloak);
    assert(Gear.Get(static_cast<int>(Slot::Shield))==Item::WoodenShield);
    assert(Gear.Get(static_cast<int>(Slot::Utility))==Item::Torch);
    assert(Pack.Add(Item::StoneKnife,1)==1);
    assert(EquipmentSlot(Item::StoneKnife)==Slot::Weapon);
    const int Mass=Pack.Weight()+Gear.Weight();
    assert(Gear.Equip(Pack,Find(Pack,Item::StoneKnife)));
    assert(Gear.Get(static_cast<int>(Slot::Weapon))==Item::StoneKnife && Pack.Count(Item::WoodenClub)==1);
    assert(Pack.Weight()+Gear.Weight()==Mass);
    assert(CanEquipInSlot(Item::WoodenClub,Slot::BackupWeapon));
    assert(!CanEquipInSlot(Item::WoodenShield,Slot::BackupWeapon));
    assert(!CanEquipInSlot(Item::None,Slot::Count));
    assert(!Gear.EquipTo(Pack,Find(Pack,Item::WoodenClub),Slot::Shield));
    assert(Gear.EquipTo(Pack,Find(Pack,Item::WoodenClub),Slot::BackupWeapon));
    assert(Gear.Get(static_cast<int>(Slot::BackupWeapon))==Item::WoodenClub);
    assert(Gear.Get(static_cast<int>(Slot::Weapon))==Item::StoneKnife);
    assert(Pack.Weight()+Gear.Weight()==Mass);
    assert(Gear.Unequip(Pack,static_cast<int>(Slot::Shield)) && Pack.Count(Item::WoodenShield)==1);
    assert(!Gear.Unequip(Pack,static_cast<int>(Slot::Shield)));
    Model Full; Outfit Worn;
    assert(Full.Add(Item::WoodenClub,1)==1 && Worn.Equip(Full,Find(Full,Item::WoodenClub)));
    assert(Full.Add(Item::StoneKnife,2)==2);
    FillSlots(Full);
    const int Before=Full.Weight()+Worn.Weight();
    assert(!Worn.Equip(Full,Find(Full,Item::StoneKnife)));
    assert(!Worn.Unequip(Full,static_cast<int>(Slot::Weapon)));
    assert(Full.Count(Item::StoneKnife)==2 && Worn.Get(static_cast<int>(Slot::Weapon))==Item::WoodenClub);
    assert(Full.Weight()+Worn.Weight()==Before);
}

/** Tests visible recipe ranges so the last page cannot expose invalid recipes. */
static void TestRecipePages()
{
    assert(RecipePages==4 && PageRows(0)==8 && PageRows(1)==8 && PageRows(2)==8 && PageRows(3)==3);
    assert(PageRows(-1)==0 && PageRows(4)==0);
    for(int I=0;I<Recipes;++I) assert(RecipeAtRow(I/RecipesPerPage,I%RecipesPerPage)==I);
    assert(RecipeAtRow(0,8)==-1 && RecipeAtRow(3,3)==-1);
    assert(RecipeAtRow(0,-1)==-1 && RecipeAtRow(-1,0)==-1);
}

/** E2E: craft cloak, shield and alternate weapons; equip, swap and return every item. */
static void TestCraftLoadout()
{
    Model Pack; Outfit Gear;
    for(int ID:{8,9,10,11,12,2,1}) {
        auto R=Definition(ID);
        for(auto Cost:R.Cost) if(Cost.Count) assert(Pack.Add(Cost.Type,Cost.Count)==Cost.Count);
        assert(Craft(Pack,ID));
        assert(Gear.Equip(Pack,Find(Pack,R.Output)));
        assert(Gear.Get(static_cast<int>(EquipmentSlot(R.Output)))==R.Output);
    }
    assert(Pack.Count(Item::WoodenClub)==1);
    int Mass=Pack.Weight()+Gear.Weight();
    for(int I=0;I<SurvivalEquipment::Slots;++I) {
        auto Type=Gear.Get(I);
        if(Type!=Item::None) assert(Gear.Unequip(Pack,I) && Pack.Count(Type)==1);
    }
    assert(Gear.Weight()==0 && Pack.Weight()==Mass);
}

/** Exhaustively exercises category routing, both weapon slots and deterministic click behavior. */
static void TestUniversalWeapons()
{
    std::array<bool,SurvivalEquipment::Slots> Seen{};
    for(int Row=0;Row<SurvivalEquipment::Slots;++Row) {
        const int ID=static_cast<int>(SlotAtRow(Row));
        assert(ID>=0 && ID<SurvivalEquipment::Slots && !Seen[ID]); Seen[ID]=true;
    }
    assert(SlotAtRow(6)==Slot::Weapon && SlotAtRow(7)==Slot::BackupWeapon);
    assert(SlotAtRow(-1)==Slot::Count && SlotAtRow(SurvivalEquipment::Slots)==Slot::Count);
    const std::array<Item,9> Weapons={Item::StoneKnife,Item::WoodenClub,Item::WoodenSword,Item::StoneSpear,Item::HuntingBow,Item::BattleAxe,Item::WoodenStaff,Item::StoneMace,Item::Sling};
    for(int ID=0;ID<=34;++ID) {
        const auto Type=static_cast<Item>(ID);
        const bool Weapon=std::find(Weapons.begin(),Weapons.end(),Type)!=Weapons.end();
        assert(IsWeapon(Type)==Weapon);
        assert(CanEquipInSlot(Type,Slot::Weapon)==Weapon);
        assert(CanEquipInSlot(Type,Slot::BackupWeapon)==Weapon);
        if(Weapon) assert(EquipmentSlot(Type)==Slot::Weapon && !CanEquipInSlot(Type,Slot::Axe));
    }
    assert(KindOfWeapon(Item::HuntingBow)==WeaponKind::Ranged);
    assert(KindOfWeapon(Item::WoodenSword)==WeaponKind::Melee);
    assert(KindOfWeapon(Item::StoneAxe)==WeaponKind::None);
    assert(!IsWeapon(static_cast<Item>(999)));
    assert(ActionForClick({Item::HuntingBow,1},Item::WoodenClub,Slot::Weapon)==ClickAction::Equip);
    assert(ActionForClick({Item::StoneSpear,1},Item::None,Slot::BackupWeapon)==ClickAction::Equip);
    assert(ActionForClick({Item::WoodenClub,1},Item::WoodenClub,Slot::Weapon)==ClickAction::Unequip);
    assert(ActionForClick({Item::Wood,1},Item::HuntingBow,Slot::Weapon)==ClickAction::Unequip);
    assert(ActionForClick({Item::Wood,1},Item::None,Slot::Weapon)==ClickAction::None);
    assert(ActionForClick({},Item::HuntingBow,Slot::Weapon)==ClickAction::Unequip);
    assert(ActionForClick({},Item::HuntingBow,Slot::Count)==ClickAction::None);
    for(auto Type:Weapons) for(auto Target:{Slot::Weapon,Slot::BackupWeapon}) {
        Model Pack; Outfit Gear;
        assert(Pack.Add(Type,1)==1);
        assert(Gear.EquipTo(Pack,Find(Pack,Type),Target));
        assert(Gear.Get(static_cast<int>(Target))==Type);
        assert(Gear.Unequip(Pack,static_cast<int>(Target)) && Pack.Count(Type)==1);
    }
    // Complete crafting, selection, exchange and inventory conservation with melee and ranged simultaneously.
    Model Pack; Outfit Gear;
    for(int ID:{13,14,15,16}) {
        const auto R=Definition(ID);
        for(auto C:R.Cost) if(C.Count) assert(Pack.Add(C.Type,C.Count)==C.Count);
        assert(Craft(Pack,ID));
    }
    const int Mass=Pack.Weight();
    assert(Gear.EquipTo(Pack,Find(Pack,Item::HuntingBow),Slot::Weapon));
    assert(Gear.EquipTo(Pack,Find(Pack,Item::WoodenSword),Slot::BackupWeapon));
    assert(Gear.EquipTo(Pack,Find(Pack,Item::StoneSpear),Slot::Weapon));
    assert(Gear.Get(static_cast<int>(Slot::Weapon))==Item::StoneSpear);
    assert(Gear.Get(static_cast<int>(Slot::BackupWeapon))==Item::WoodenSword);
    assert(Pack.Count(Item::HuntingBow)==1 && Pack.Weight()+Gear.Weight()==Mass);
    assert(Gear.EquipTo(Pack,Find(Pack,Item::HuntingBow),Slot::BackupWeapon));
    assert(Pack.Count(Item::WoodenSword)==1 && Pack.Weight()+Gear.Weight()==Mass);
    assert(Gear.Unequip(Pack,static_cast<int>(Slot::Weapon)));
    assert(Gear.Unequip(Pack,static_cast<int>(Slot::BackupWeapon)));
    assert(Pack.Weight()==Mass && Gear.Weight()==0);
}

/** Movement gating checks each independent restriction. */
static void TestMovement()
{
    using namespace SurvivalMovement;
    assert(WalkSpeed>SprintSpeed/2 && CrouchSpeed<WalkSpeed && SprintSpeed>WalkSpeed);
    assert(CanSprint(true,false,false,false,true,true));
    assert(!CanSprint(false,false,false,false,true,true));
    assert(!CanSprint(true,true,false,false,true,true));
    assert(!CanSprint(true,false,true,false,true,true));
    assert(!CanSprint(true,false,false,true,true,true));
    assert(!CanSprint(true,false,false,false,false,true));
    assert(!CanSprint(true,false,false,false,true,false));
}

/** Runs crafting, equipment and movement-gating regressions. */
/** Simulate preview, partial batch, a blocked output and one newly available slot. */
static void TestBatch(){
    Model Pack;
    assert(!HasCosts(Pack,-1) && !HasCosts(Pack,0) && BatchCapacity(Pack,-1)==0);
    assert(Pack.Add(Item::Bark,17)==17 && Pack.Split(0));
    assert(HasCosts(Pack,0) && BatchCapacity(Pack,0)==5 && Pack.Count(Item::Bark)==17);
    assert(CraftBatch(Pack,0,0)==0 && CraftBatch(Pack,0,999)==5);
    assert(BatchCapacity(Pack,0)==3 && CraftBatch(Pack,0,5)==3);
    assert(Pack.Count(Item::Rope)==8 && Pack.Count(Item::Bark)==1 && !HasCosts(Pack,0));
    Model Full;
    assert(Full.Add(Item::Bark,3)==3 && Full.Add(Item::Food,20)==20);
    while(Full.Used()<SurvivalInventory::Slots) {
        int i=1;
        while(i<SurvivalInventory::Slots && Full.Get(i).Count<2) ++i;
        assert(Full.Split(i));
    }
    assert(HasCosts(Full,0) && BatchCapacity(Full,0)==0 && CraftBatch(Full,0,5)==0);
    assert(Full.Count(Item::Bark)==3 && Full.Remove(0,1));
    assert(BatchCapacity(Full,0)==1 && CraftBatch(Full,0,5)==1 && Full.Count(Item::Rope)==1);
}

/** Verify campaign isolation, actual starter capacity, both slots, retries and every weapon ID. */
static void TestArmory()
{
    Outfit Gear;
    Model Pack;
    assert(Gear.GrantStarterTools());
    assert(Pack.Add(Item::Water,2)==2 && Pack.Add(Item::Food,2)==2);
    assert(Gear.SupplyArsenal(Pack,false)==0 && Pack.Used()==2 && Gear.Weight()==3300);
    assert(Gear.SupplyArsenal(Pack,true)==0 && Pack.Used()==9);
    assert(Gear.Get(int(Slot::Weapon))==Item::WoodenSword && Gear.Get(int(Slot::BackupWeapon))==Item::HuntingBow);
    assert(Gear.Get(int(Slot::Shield))==Item::WoodenShield);
    const int Weight=Pack.Weight();
    assert(Gear.SupplyArsenal(Pack,true)==0 && Pack.Weight()==Weight);
    for(int I=1;I<=int(Item::BarkSandals);++I) {
        const auto Type=static_cast<Item>(I);
        if(!IsWeapon(Type)) continue;
        assert(Pack.Count(Type)+(Gear.Get(int(Slot::Weapon))==Type)+(Gear.Get(int(Slot::BackupWeapon))==Type)==1);
    }
    assert(Gear.EquipTo(Pack,Find(Pack,Item::Sling),Slot::Weapon));
    assert(Gear.SupplyArsenal(Pack,true)==0 && Gear.Get(int(Slot::Weapon))==Item::Sling);
    Outfit Other;
    Model Heavy;
    assert(Heavy.Add(Item::Stone,20)==20 && Other.SupplyArsenal(Heavy,true)==7);
    assert(Heavy.Remove(0,20) && Other.SupplyArsenal(Heavy,true)==0 && Heavy.Used()==7);
}

int main()
{
    using SurvivalEquipment::QuickGear;
    using GearSlot=SurvivalEquipment::Slot;
    assert(QuickGear(4)==GearSlot::Count && QuickGear(9)==GearSlot::Count);
    assert(QuickGear(5)==GearSlot::Axe && QuickGear(6)==GearSlot::Pickaxe);
    assert(QuickGear(7)==GearSlot::Weapon && QuickGear(8)==GearSlot::BackupWeapon);

    TestArmory(); TestBatch(); TestCraft(); TestOutfit(); TestLoadout(); TestRecipePages(); TestCraftLoadout(); TestUniversalWeapons(); TestMovement();
    std::cout<<"Crafting, 12 equipment slots, universal weapon routing, starter gear, recipe pages and crouch gating: PASS\n";
}
