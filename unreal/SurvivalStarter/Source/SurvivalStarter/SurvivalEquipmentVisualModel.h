#pragma once
#include "SurvivalEquipmentModel.h"
#include "SurvivalHarvestModel.h"
#include <cmath>

namespace SurvivalEquipmentVisual
{
    using SurvivalInventory::Item;
    using SurvivalEquipment::Slot;
    /** A visual descriptor has a stable asset name, generated material, and target longest dimension in centimeters. */
    struct Descriptor {const char* Mesh=nullptr;const char* Surface=nullptr;double Length=0;};
    /** Resolves the selected slot against currently equipped items, never returning an unequipped item. */
    inline Item ActiveItem(const SurvivalEquipment::Outfit& Outfit,int WeaponSlot,SurvivalHarvest::Tool Tool) {
        if(WeaponSlot>=0) {
            if(WeaponSlot!=static_cast<int>(Slot::Weapon) && WeaponSlot!=static_cast<int>(Slot::BackupWeapon)) return Item::None;
            const auto Type=Outfit.Get(WeaponSlot);
            return SurvivalInventory::IsWeapon(Type)?Type:Item::None;
        }
        if(Tool==SurvivalHarvest::Tool::Hammer) return Outfit.Get(static_cast<int>(Slot::Utility));
        if(Tool==SurvivalHarvest::Tool::Axe && Outfit.Get(static_cast<int>(Slot::Axe))==Item::StoneAxe) return Item::StoneAxe;
        if(Tool==SurvivalHarvest::Tool::Pickaxe && Outfit.Get(static_cast<int>(Slot::Pickaxe))==Item::StonePickaxe) return Item::StonePickaxe;
        return Item::None;
    }
    /** Resolves every available equipment model to a project-controlled asset and sensible length. */
    inline Descriptor Definition(Item Type) {
        switch(Type) {
            case Item::StoneKnife:return {"Dagger","Stone",35};
            case Item::WoodenClub:return {"Club","Timber",65};
            case Item::WoodenShield:return {"WoodenShield","Timber",56};
            case Item::StoneAxe:return {"StoneAxe","Timber",62};
            case Item::StonePickaxe:return {"StonePickaxe","Timber",74};
            case Item::WoodenSword:return {"ShortSword","Timber",80};
            case Item::StoneSpear:return {"Spear","Stone",145};
            case Item::HuntingBow:return {"HuntingBow","Timber",110};
            case Item::BattleAxe:return {"SimpleAxe","Steel",94};
            case Item::WoodenStaff:return {"WoodenStaff","Timber",135};
            case Item::StoneMace:return {"StoneMace","Stone",73};
            case Item::Sling:return {"Sling","Leather",36};
            case Item::StoneHammer:return {"StoneHammer","Stone",65};
            case Item::WoodenHoe:return {"WoodenHoe","Timber",100};
            case Item::WoodenShovel:return {"WoodenShovel","Timber",105};
            case Item::Torch:return {"Torch","Timber",48};
            default:return {};
        }
    }
    /** Preserve legacy mesh names for projects without the latest optional import. */
    inline const char* ForgeName(Item Type) {
        switch(Type) {
            case Item::StoneKnife:return "FlintKnife";
            case Item::WoodenSword:return "PracticeSword";
            case Item::StoneSpear:return "FlintSpear";
            case Item::WoodenClub:return "OakClub";
            case Item::StoneMace:return "BoundMace";
            case Item::WoodenStaff:return "KnottedStaff";
            case Item::Torch:return "ResinTorch";
            case Item::Sling:return "HideSling";
            case Item::WoodenShield:return "RoundShield";
            default:return Definition(Type).Mesh;
        }
    }
    /** Keep the off hand free for two-handed items, gathering and construction. */
    inline bool AllowsShield(Item Type) {
        if(SurvivalInventory::LocalWeapon(Type))return true;
        return Type==Item::StoneKnife || Type==Item::WoodenSword || Type==Item::WoodenClub ||
               Type==Item::StoneMace || Type==Item::BattleAxe;
    }
    /** Camera-space bounds centre, angles in degrees, full length and lateral correction. */
    struct HandPose {double X,Y,Z,Pitch,Yaw,Roll,Length,Width;};
    /** Hold each tool in the right hand with its working end forward and inboard. */
    inline HandPose HeldPose(Item Type) {
        if(Type==Item::StoneHammer) return {77,34,-23,-10,-32,-11,53,1};
        if(Type==Item::StoneAxe) return {89,40,-26,-16,-31,-10,76,1};
        if(Type==Item::StonePickaxe) return {87,45,-29,-14,-24,-8,90,.69};
        if(Type==Item::HuntingBow) return {82,41,-14,-8,0,-6,96,1};
        if(Type==Item::StoneSpear || Type==Item::WoodenStaff) return {89,40,-18,-46,-15,-9,115,1};
        if(Type==Item::WoodenHoe || Type==Item::WoodenShovel) return {88,43,-23,-29,-23,-8,94,1};
        if(Type==Item::Sling) return {74,34,-32,-6,-12,-6,36,1};
        if(Type==Item::StoneKnife) return {71,33,-17,-24,-23,-8,35,1};
        return {83,38,-17,-20,-22,-9,Definition(Type).Length*.91,1};
    }
    /** Offset from the fitted mesh centre to the shaft, measured in tool space. */
    struct Handle {double X,Z;bool Visible;};
    /** Grip positions on Forge F3 handles. Never draw a fist without a matching tool. */
    inline Handle GripFor(Item Type) {
        if(Type==Item::StoneAxe) return {-12.,-6.,true};
        if(Type==Item::StonePickaxe) return {-1.3,-5.,true};
        if(Type==Item::StoneHammer) return {-.25,-4.,true};
        switch(Type) {
            case Item::StoneKnife:return {0,-10,true};
            case Item::WoodenSword:return {0,-25,true};
            case Item::HuntingBow:return {-6,0,true};
            case Item::Sling:return {0,12,true};
            case Item::BattleAxe:return {-9,-16,true};
            case Item::Torch:return {0,-9,true};
            case Item::StoneSpear:case Item::WoodenStaff:return {0,-17,true};
            case Item::WoodenHoe:return {-8,-10,true};
            case Item::WoodenShovel:return {0,-7,true};
            case Item::StoneMace:case Item::WoodenClub:return {0,-14,true};
            default:return {0,0,false};
        }
    }
    /** Returns a uniform scale for the imported mesh, or zero when bounds are unusable. */
    inline double Scale(double Extent,double DesiredLength) {
        if(!std::isfinite(Extent) || !std::isfinite(DesiredLength) || Extent<=1.e-6 || DesiredLength<=0) return 0;
        return DesiredLength/(2*Extent);
    }
    /** Determines which local axis most nearly follows the longest mesh dimension. */
    inline int LongAxis(double X,double Y,double Z) {return X>=Y && X>=Z?0:Y>=Z?1:2;}
}
