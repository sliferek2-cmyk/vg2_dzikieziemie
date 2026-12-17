#pragma once
#include "SurvivalInventoryModel.h"
#include <array>

namespace SurvivalEquipment
{
    using SurvivalInventory::Item;
    using SurvivalInventory::Model;
    /** Fixed clothing slots, distinct from the twelve backpack slots. */
    enum class Slot : int { Head=0, Chest, Legs, Feet, Hands, Count };
    constexpr int Slots=static_cast<int>(Slot::Count);
    constexpr int Recipes=8;
    /** An ingredient with exact item and quantity. */
    struct Ingredient { Item Type=Item::None; int Count=0; };
    /** One portable personal-crafting recipe. */
    struct Recipe { Item Output=Item::None; int Count=0; std::array<Ingredient,3> Cost{}; };

    /** Index to clothing slot; non-clothing items return Count (invalid). */
    inline Slot ClothingSlot(Item Type)
    {
        switch(Type) {
            case Item::Cap:return Slot::Head;
            case Item::Tunic:return Slot::Chest;
            case Item::Trousers:return Slot::Legs;
            case Item::Boots:return Slot::Feet;
            case Item::Gloves:return Slot::Hands;
            default:return Slot::Count;
        }
    }

    /** Early-game recipes use currently harvestable materials, not yet textile stations. */
    inline Recipe Definition(int Index)
    {
        switch(Index) {
            case 0:return {Item::Rope,1,{{{Item::Bark,2},{},{}}}};
            case 1:return {Item::Torch,1,{{{Item::Wood,1},{Item::Bark,1},{}}}};
            case 2:return {Item::StoneKnife,1,{{{Item::Stone,1},{Item::Branch,1},{Item::Rope,1}}}};
            case 3:return {Item::Cap,1,{{{Item::Bark,2},{Item::Rope,1},{}}}};
            case 4:return {Item::Tunic,1,{{{Item::Bark,3},{Item::Rope,2},{}}}};
            case 5:return {Item::Trousers,1,{{{Item::Bark,3},{Item::Rope,1},{}}}};
            case 6:return {Item::Boots,1,{{{Item::Bark,2},{Item::Branch,1},{Item::Rope,1}}}};
            case 7:return {Item::Gloves,1,{{{Item::Bark,1},{Item::Rope,1},{}}}};
            default:return {};
        }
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

    /** Owns worn items; each slot supports exactly one garment. */
    class Outfit
    {
        std::array<Item,Slots> Worn{};
    public:
        /** Safe lookup, including invalid indices. */
        Item Get(int Index) const {return Index>=0 && Index<Slots?Worn[Index]:Item::None;}
        /** Total mass worn separately from backpack capacity. */
        int Weight() const {
            int Total=0; for(auto Type:Worn) Total+=SurvivalInventory::UnitGrams(Type); return Total;
        }
        /** Equips a garment and safely swaps any previously worn item into the backpack. */
        bool Equip(Model& Pack,int Index)
        {
            const auto Stack=Pack.Get(Index);
            const auto Target=ClothingSlot(Stack.Type);
            if(Stack.Count<=0 || Target==Slot::Count) return false;
            const int I=static_cast<int>(Target);
            auto Candidate=Pack;
            if(!Candidate.Remove(Index,1)) return false;
            if(Worn[I]!=Item::None && Candidate.Add(Worn[I],1)!=1) return false;
            Pack=Candidate; Worn[I]=Stack.Type; return true;
        }
        /** Removes a garment only if the backpack accepts it. */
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
