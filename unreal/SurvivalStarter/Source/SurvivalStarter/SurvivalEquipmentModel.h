#pragma once
namespace DzWorld { struct Codec; }
#include "SurvivalInventoryModel.h"
#include <array>

namespace SurvivalEquipment
{
    using SurvivalInventory::Item;
    using SurvivalInventory::Model;
    /** Fixed equipment slots, distinct from the twelve backpack slots. */
    enum class Slot : int { Head=0, Chest, Legs, Feet, Hands, Cloak, Weapon, Shield, Axe, Pickaxe, Utility, BackupWeapon, Count };
    /** Equipment shortcuts follow the existing keyboard bindings 5 through 8. */
    inline Slot QuickGear(int Key)
    {
        constexpr Slot Gear[]={Slot::Axe,Slot::Pickaxe,Slot::Weapon,Slot::BackupWeapon};
        return Key>=5 && Key<=8?Gear[Key-5]:Slot::Count;
    }
    constexpr int Slots=static_cast<int>(Slot::Count);
    constexpr int ChainRecipe=26;
    constexpr int HarnessRecipe=ChainRecipe+1;
    constexpr int Recipes=HarnessRecipe+18;
    /** Keep both weapon slots adjacent in the HUD without renumbering persisted item slots. */
    inline Slot SlotAtRow(int Row) {
        constexpr std::array<Slot,Slots> Order={Slot::Head,Slot::Chest,Slot::Legs,Slot::Feet,Slot::Hands,Slot::Cloak,
            Slot::Weapon,Slot::BackupWeapon,Slot::Shield,Slot::Axe,Slot::Pickaxe,Slot::Utility};
        return Row>=0 && Row<Slots?Order[Row]:Slot::Count;
    }
    /** An ingredient with exact item and quantity. */
    struct Ingredient { Item Type=Item::None; int Count=0; };
    /** One portable personal-crafting recipe. */
    struct Recipe { Item Output=Item::None; int Count=0; std::array<Ingredient,3> Cost{}; };

    /** Item to equipment slot; non-equippable items return Count (invalid). */
    inline Slot EquipmentSlot(Item Type)
    {
        if(SurvivalInventory::Harness(Type))return Slot(SurvivalInventory::HarnessPart(Type));
        if(SurvivalInventory::LocalMail(Type) || SurvivalInventory::OrcGear(Type))return Slot::Chest;
        if(SurvivalInventory::LocalShield(Type))return Slot::Shield;
        if(SurvivalInventory::IsWeapon(Type)) return Slot::Weapon;
        switch(Type) {
            case Item::Cap:return Slot::Head;
            case Item::Tunic:return Slot::Chest;
            case Item::Trousers:return Slot::Legs;
            case Item::Boots:return Slot::Feet;
            case Item::Gloves:return Slot::Hands;
            case Item::Cloak:return Slot::Cloak;
            case Item::WoodenShield:return Slot::Shield;
            case Item::StoneAxe:return Slot::Axe;
            case Item::StonePickaxe:return Slot::Pickaxe;
            case Item::Torch:return Slot::Utility;
            case Item::StoneHammer:return Slot::Utility;
            case Item::WoodenHoe:return Slot::Utility;
            case Item::WoodenShovel:return Slot::Utility;
            case Item::WovenHood:return Slot::Head;
            case Item::FiberVest:return Slot::Chest;
            case Item::BarkSandals:return Slot::Feet;
            default:return Slot::Count;
        }
    }

    /** Allows every weapon family in either universal weapon slot; all other slots are strict. */
    inline bool CanEquipInSlot(Item Type,Slot Target)
    {
        if(Target==Slot::Weapon || Target==Slot::BackupWeapon) return SurvivalInventory::IsWeapon(Type);
        const auto Default=EquipmentSlot(Type);
        return Default!=Slot::Count && Default==Target;
    }

    /** Predictable left-click behavior; right-click always requests unequip independently. */
    enum class ClickAction { None, Equip, Unequip };
    /** Computes the action for a selected backpack stack and the clicked equipment slot. */
    inline ClickAction ActionForClick(SurvivalInventory::Stack Selected,Item Existing,Slot Target)
    {
        if(Target<Slot::Head || Target>=Slot::Count) return ClickAction::None;
        if(Selected.Count>0 && Selected.Type!=Existing && CanEquipInSlot(Selected.Type,Target)) return ClickAction::Equip;
        return Existing!=Item::None ? ClickAction::Unequip : ClickAction::None;
    }

    /** Early-game recipes use currently harvestable materials, not yet textile stations. */
    inline Recipe Definition(int Index)
    {
        if(Index>=HarnessRecipe && Index<Recipes){
            const int k=(Index-HarnessRecipe)/6,p=(Index-HarnessRecipe)%6;
            constexpr int bulk[]={2,4,3,2,1,2};
            const Item shell=k==0?Item::Bark:k==1?Item::CopperOre:Item::IronOre;
            return {SurvivalInventory::HarnessAt(k,p),1,{{{shell,bulk[p]},{Item::Rope,1+(p==1 || p==5)},
                {k==0?Item::Branch:Item::Bark,1+k}}}};
        }
        switch(Index) {
            case 0:return {Item::Rope,1,{{{Item::Bark,2},{},{}}}};
            case 1:return {Item::Torch,1,{{{Item::Wood,1},{Item::Bark,1},{}}}};
            case 2:return {Item::StoneKnife,1,{{{Item::Stone,1},{Item::Branch,1},{Item::Rope,1}}}};
            case 3:return {Item::Cap,1,{{{Item::Bark,2},{Item::Rope,1},{}}}};
            case 4:return {Item::Tunic,1,{{{Item::Bark,3},{Item::Rope,2},{}}}};
            case 5:return {Item::Trousers,1,{{{Item::Bark,3},{Item::Rope,1},{}}}};
            case 6:return {Item::Boots,1,{{{Item::Bark,2},{Item::Branch,1},{Item::Rope,1}}}};
            case 7:return {Item::Gloves,1,{{{Item::Bark,1},{Item::Rope,1},{}}}};
            case 8:return {Item::Cloak,1,{{{Item::Bark,4},{Item::Rope,2},{}}}};
            case 9:return {Item::WoodenClub,1,{{{Item::Wood,2},{Item::Rope,1},{}}}};
            case 10:return {Item::WoodenShield,1,{{{Item::Wood,3},{Item::Rope,2},{}}}};
            case 11:return {Item::StoneAxe,1,{{{Item::Stone,2},{Item::Branch,1},{Item::Rope,1}}}};
            case 12:return {Item::StonePickaxe,1,{{{Item::Stone,3},{Item::Branch,1},{Item::Rope,1}}}};
            case 13:return {Item::WoodenSword,1,{{{Item::Wood,2},{Item::Rope,1},{}}}};
            case 14:return {Item::StoneSpear,1,{{{Item::Branch,2},{Item::Stone,1},{Item::Rope,1}}}};
            case 15:return {Item::HuntingBow,1,{{{Item::Branch,2},{Item::Rope,2},{}}}};
            case 16:return {Item::BattleAxe,1,{{{Item::Stone,3},{Item::Wood,1},{Item::Rope,1}}}};
            case 17:return {Item::WoodenStaff,1,{{{Item::Branch,2},{Item::Rope,1},{}}}};
            case 18:return {Item::StoneMace,1,{{{Item::Stone,2},{Item::Branch,1},{Item::Rope,1}}}};
            case 19:return {Item::Sling,1,{{{Item::Bark,2},{Item::Rope,1},{}}}};
            case 20:return {Item::StoneHammer,1,{{{Item::Stone,2},{Item::Branch,1},{Item::Rope,1}}}};
            case 21:return {Item::WoodenHoe,1,{{{Item::Wood,1},{Item::Branch,1},{Item::Rope,1}}}};
            case 22:return {Item::WoodenShovel,1,{{{Item::Wood,2},{Item::Branch,1},{Item::Rope,1}}}};
            case 23:return {Item::WovenHood,1,{{{Item::Bark,3},{Item::Rope,1},{}}}};
            case 24:return {Item::FiberVest,1,{{{Item::Bark,4},{Item::Rope,2},{}}}};
            case ChainRecipe:return {Item::WarChain,1,{{{Item::IronOre,3},{Item::Wood,1},{Item::Rope,1}}}};
            case 25:return {Item::BarkSandals,1,{{{Item::Bark,2},{Item::Rope,1},{}}}};
            default:return {};
        }
    }

    /** Returns the number of recipe pages at eight visible rows per page. */
    constexpr int RecipesPerPage=8;
    constexpr int RecipePages=(Recipes+RecipesPerPage-1)/RecipesPerPage;
    /** Number of visible recipes on the requested page. */
    inline int PageRows(int Page) {
        return Page>=0 && Page<RecipePages ? std::min(RecipesPerPage,Recipes-Page*RecipesPerPage) : 0;
    }
    /** Maps a visible row to the stable recipe ID or -1. */
    inline int RecipeAtRow(int Page,int Row) {
        return Row>=0 && Row<PageRows(Page) ? Page*RecipesPerPage+Row : -1;
    }

    /** Construct a complete candidate transaction; no resources lost on insufficient capacity. */
    inline bool Craft(Model& Pack,int Index)
    {
        const auto R=Definition(Index);
        if(R.Output==Item::None || R.Count<=0) return false;
        auto Candidate=Pack;
        for(const auto& I:R.Cost) if(I.Count>0 && !Candidate.RemoveType(I.Type,I.Count)) return false;
        if(Candidate.Add(R.Output,R.Count)!=R.Count) return false;
        Pack=Candidate;
        return true;
    }

    /** Uses the same transaction on a copy to test whether a recipe is actionable. */
    inline bool CanCraft(const Model& Pack,int Index)
    {
        auto Candidate=Pack; return Craft(Candidate,Index);
    }

    /** Count successful transactions, including space freed by consumed inputs. */
    inline int CraftBatch(Model& Pack,int Index,int Requested) {
        int Made=0;
        while(Made<std::min(5,Requested) && Craft(Pack,Index)) ++Made;
        return Made;
    }
    /** Preview the same bounded batch without spending materials. */
    inline int BatchCapacity(Model Pack,int Index) {return CraftBatch(Pack,Index,5);}
    /** Distinguish missing ingredients from a full pack. */
    inline bool HasCosts(const Model& Pack,int Index) {
        const auto RecipeData=Definition(Index);
        if(RecipeData.Count<=0) return false;
        for(const auto& Part:RecipeData.Cost)
            if(Part.Count>0 && Pack.Count(Part.Type)<Part.Count) return false;
        return true;
    }

    /** Owns worn items; each slot supports exactly one compatible item. */
    class Outfit
    {
        friend struct DzWorld::Codec;
        std::array<Item,Slots> Worn{};
        bool StarterGranted=false;
    public:
        /** Grants the two existing starter tools once per character, directly into their slots. */
        bool GrantStarterTools() {
            if(StarterGranted || Get(static_cast<int>(Slot::Axe))!=Item::None ||
                Get(static_cast<int>(Slot::Pickaxe))!=Item::None) return false;
            Worn[static_cast<int>(Slot::Axe)]=Item::StoneAxe;
            Worn[static_cast<int>(Slot::Pickaxe)]=Item::StonePickaxe;
            StarterGranted=true;
            return true;
        }
        /** Safe lookup, including invalid indices. */
        Item Get(int Index) const {return Index>=0 && Index<Slots?Worn[Index]:Item::None;}
        /** Issue only missing weapons. Empty gear slots take priority over bag space. */
        int SupplyArsenal(Model& Pack,bool Sandbox) {
            if(!Sandbox) return 0;
            int Missing=0;
            for(Item Type:{Item::WoodenSword,Item::HuntingBow,Item::WoodenShield,Item::StoneKnife,
                           Item::WoodenClub,Item::StoneSpear,Item::BattleAxe,Item::WoodenStaff,Item::StoneMace,Item::Sling}) {
                if(Pack.Count(Type)>0 || std::find(Worn.begin(),Worn.end(),Type)!=Worn.end()) continue;
                auto Target=EquipmentSlot(Type);
                if(Target==Slot::Weapon && Get(static_cast<int>(Target))!=Item::None) Target=Slot::BackupWeapon;
                if(Target!=Slot::Count && Get(static_cast<int>(Target))==Item::None && CanEquipInSlot(Type,Target))
                    Worn[static_cast<int>(Target)]=Type;
                else if(Pack.Add(Type,1)!=1) ++Missing;
            }
            return Missing;
        }
        /** Wear the equipped cuirass only after guard and evasion have resolved. */
        int Fabric=0,Trim=0,ArmourCut=0;
        int MatchingBonus()const{
            const int rank=SurvivalInventory::HarnessRank(Worn[0]);
            if(rank<0)return 0;
            const int suit=SurvivalInventory::Historical(Worn[0]);
            for(int i=1;i<6;++i){
                const auto expected=suit>=0?SurvivalInventory::HistoricalPart(suit,i):
                    SurvivalInventory::RegionalPart(rank,SurvivalInventory::HarnessKind(Worn[0]),i);
                if(Worn[i]!=expected)return 0;
            }
            return SurvivalInventory::SetBonus(rank);
        }
        int HarnessGuard()const{
            int total=MatchingBonus();
            for(int i=0;i<6;++i)total+=SurvivalInventory::Protection(Worn[i]);
            return total;
        }
        int Absorb(int loss){
            const int hit=int(SurvivalInventory::Dent(Worn[int(Slot::Chest)],float(loss)));
            return hit<=0?hit:std::max(1,int(std::round(hit*(100-HarnessGuard())*.01)));
        }
        // The first six slots are clothing. Neither tools nor backpack contents drive the pose.
        int ArmourGrams() const {
            int grams=0;
            for(int i=0;i<6;++i)grams+=SurvivalInventory::UnitGrams(Worn[i]);
            return grams;
        }
        /** Total mass worn separately from backpack capacity. */
        int Weight() const {
            int Total=0; for(auto Type:Worn) Total+=SurvivalInventory::UnitGrams(Type); return Total;
        }
        /** Equips an item and safely swaps any previously worn item into the backpack. */
        bool Equip(Model& Pack,int Index)
        {
            return EquipTo(Pack,Index,EquipmentSlot(Pack.Get(Index).Type));
        }
        /** Equips into an explicitly chosen compatible slot, atomically swapping any old item. */
        bool EquipTo(Model& Pack,int Index,Slot Target)
        {
            const auto Stack=Pack.Get(Index);
            if(Stack.Count<=0 || !CanEquipInSlot(Stack.Type,Target)) return false;
            const int I=static_cast<int>(Target);
            auto Candidate=Pack;
            if(!Candidate.Remove(Index,1)) return false;
            if(Worn[I]!=Item::None && Candidate.Add(Worn[I],1)!=1) return false;
            Pack=Candidate; Worn[I]=Stack.Type; return true;
        }
        /** Removes an item only if the backpack accepts it. */
        bool Unequip(Model& Pack,int Index)
        {
            const auto Type=Get(Index);
            if(Type==Item::None) return false;
            auto Candidate=Pack;
            if(Candidate.Add(Type,1)!=1) return false;
            Pack=Candidate; Worn[Index]=Item::None; return true;
        }
    };
}
