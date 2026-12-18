#include "../../Source/SurvivalStarter/SurvivalEquipmentVisualModel.h"
#include <cassert>
#include <limits>
#include <iostream>

using namespace SurvivalEquipmentVisual;

/** Verifies all model mappings, invalid types, normalized scaling, and longest axis selection. */
static void TestMetadata(){
    for(Item Type:{Item::StoneAxe,Item::StonePickaxe,Item::WoodenShield,Item::HuntingBow,Item::Torch,Item::StoneKnife,Item::WoodenClub,Item::WoodenSword,Item::StoneSpear,Item::BattleAxe,Item::WoodenStaff,Item::StoneMace,Item::Sling,Item::StoneHammer,Item::WoodenHoe,Item::WoodenShovel}){
        auto D=Definition(Type);assert(ForgeName(Type));assert(D.Mesh && D.Surface && D.Length>0);
    }
    assert(!Definition(Item::None).Mesh && !Definition(Item::Food).Mesh);
    assert(Scale(10,80)==4 && Scale(0,80)==0 && Scale(-1,80)==0 && Scale(5,-1)==0);
    assert(Scale(std::numeric_limits<double>::quiet_NaN(),80)==0);
    assert(LongAxis(5,2,1)==0 && LongAxis(1,5,2)==1 && LongAxis(1,2,5)==2);
    assert(LongAxis(4,4,4)==0);
}

/** Full actual inventory sequence: select starter tools, equip a weapon in either slot, swap and unequip. */
static void TestSelection(){
    using Tool=SurvivalHarvest::Tool;
    SurvivalEquipment::Outfit gear;SurvivalInventory::Model pack;
    assert(ActiveItem(gear,-1,Tool::Axe)==Item::None);
    assert(gear.GrantStarterTools());
    assert(ActiveItem(gear,-1,Tool::Hammer)==Item::None);
    assert(pack.Add(Item::StoneHammer,1)==1 && gear.EquipTo(pack,0,Slot::Utility));
    assert(ActiveItem(gear,-1,Tool::Hammer)==Item::StoneHammer);
    assert(ActiveItem(gear,-1,Tool::Axe)==Item::StoneAxe);
    assert(ActiveItem(gear,-1,Tool::Pickaxe)==Item::StonePickaxe);
    assert(ActiveItem(gear,-1,Tool::Hands)==Item::None);
    assert(ActiveItem(gear,8,Tool::Axe)==Item::None);
    const int first=static_cast<int>(Slot::Weapon),second=static_cast<int>(Slot::BackupWeapon);
    assert(pack.Add(Item::WoodenStaff,1)==1 && gear.EquipTo(pack,0,Slot::Weapon));
    assert(pack.Add(Item::StoneKnife,1)==1 && gear.EquipTo(pack,0,Slot::BackupWeapon));
    assert(ActiveItem(gear,first,Tool::Axe)==Item::WoodenStaff);
    assert(ActiveItem(gear,second,Tool::Hands)==Item::StoneKnife);
    assert(gear.Unequip(pack,first));
    assert(ActiveItem(gear,first,Tool::Hands)==Item::None);
    assert(ActiveItem(gear,second,Tool::Hands)==Item::StoneKnife);
    assert(gear.Unequip(pack,static_cast<int>(Slot::Axe)));
    assert(ActiveItem(gear,-1,Tool::Axe)==Item::None);
}
/** Check adult-sized lengths, forward-facing edges and preservation of other hand poses. */
static void TestGrip(){
    for(Item Type:{Item::StoneAxe,Item::StonePickaxe}){
        const auto P=HeldPose(Type);
        assert(P.X>0 && P.Y>0 && P.Z<0 && P.Roll<0);
        assert(P.Yaw<0 && P.Yaw>-40 && P.Pitch<0 && P.Pitch>-25);
        assert(P.Length==(Type==Item::StoneAxe?76.:90.));
        assert(P.Length>Definition(Type).Length*.62);
    }
    const auto Pick=HeldPose(Item::StonePickaxe);
    const double Span=74.*Scale(41.,Pick.Length)*Pick.Width;
    assert(Span>54 && Span<58);
    assert(HeldPose(Item::StoneAxe).Width==1.);
    assert(HeldPose(Item::Torch).Length>40);
    assert(HeldPose(Item::None).Length==0.);
    for(auto T:{Item::StoneAxe,Item::StonePickaxe,Item::StoneHammer}) {
        const auto Grip=GripFor(T);
        const auto P=HeldPose(T);
        assert(Grip.Visible && Grip.Z<0 && std::abs(Grip.Z)+6.7<P.Length*.5);
    }
    assert(!GripFor(Item::None).Visible && GripFor(Item::Torch).Visible);
    assert(GripFor(Item::StoneAxe).X<GripFor(Item::StonePickaxe).X);
}
/** Equip each utility through the actual inventory and verify the off-hand policy. */
static void TestUtility(){
    using namespace SurvivalInventory;
    for(Item I:{Item::Torch,Item::WoodenHoe,Item::WoodenShovel,Item::StoneHammer}) {
        Model Pack; SurvivalEquipment::Outfit Gear;
        assert(Pack.Add(I,1)==1 && Gear.EquipTo(Pack,0,Slot::Utility));
        assert(ActiveItem(Gear,-1,SurvivalHarvest::Tool::Hammer)==I);
        assert(GripFor(I).Visible && !AllowsShield(I));
    }
    assert(AllowsShield(Item::WoodenSword) && !AllowsShield(Item::HuntingBow));
    assert(!ForgeName(Item::Food));
}
int main(){TestUtility();TestGrip();TestMetadata();TestSelection();std::cout<<"Equipment visual metadata, bounds and equip/unequip E2E: PASS\n";}
