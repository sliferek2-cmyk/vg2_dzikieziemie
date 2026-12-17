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

/** Tests all eight recipes, invalid requests, and exact transaction conservation. */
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
    for(int I=0;I<SurvivalEquipment::Slots;++I) {
        assert(static_cast<int>(ClothingSlot(Garments[I]))==I);
        Pack.Add(Garments[I],1); assert(Worn.Equip(Pack,Find(Pack,Garments[I])));
        assert(Worn.Get(I)==Garments[I]);
    }
    assert(ClothingSlot(Item::Wood)==Slot::Count);
    Model Filled; Outfit Head;
    Filled.Add(Item::Cap,1); assert(Head.Equip(Filled,Find(Filled,Item::Cap)));
    FillSlots(Filled);
    assert(!Head.Unequip(Filled,0) && Head.Get(0)==Item::Cap && Filled.Count(Item::Cap)==0);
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
int main()
{
    TestCraft(); TestOutfit(); TestMovement();
    std::cout<<"Personal crafting, outfit conservation and crouch gating: PASS\n";
}
