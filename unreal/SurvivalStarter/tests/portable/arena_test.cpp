#include "SurvivalEquipmentModel.h"
#include <cassert>
#include <iostream>
/** Reproduce the packaged training inventory with existing save-compatible models. */
int main(){
    using namespace SurvivalEquipment;
    Outfit Gear;
    SurvivalInventory::Model Bag;
    assert(Bag.Add(Item::Food,2)==2 && Bag.Add(Item::Water,2)==2);
    assert(Gear.GrantStarterTools());
    assert(Gear.SupplyArsenal(Bag,true)==0);
    assert(Gear.Get(int(Slot::Weapon))==Item::WoodenSword);
    assert(Gear.Get(int(Slot::BackupWeapon))==Item::HuntingBow);
    assert(Gear.Get(int(Slot::Shield))==Item::WoodenShield);
    assert(Bag.Add(Item::Branch,10)==10);
    assert(Bag.Add(Item::Stone,4)==4);
    assert(Bag.RemoveType(Item::Branch,1));
    assert(Bag.Add(Item::Gold,1)==1);
    assert(Gear.SupplyArsenal(Bag,true)==0);
    std::cout<<"Training gear, ammo and reward PASS\n";
}
