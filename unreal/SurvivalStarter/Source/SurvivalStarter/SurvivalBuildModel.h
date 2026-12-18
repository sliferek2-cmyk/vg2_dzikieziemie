#pragma once
#include "SurvivalInventoryModel.h"
#include <cmath>

namespace SurvivalBuild
{
    /** Four construction types and original engine.js material costs. */
    enum class Piece { Floor, Wall, Fence, StoneWall };
    struct Recipe { SurvivalInventory::Item Material; int Amount; double Width,Depth,Height; };
    constexpr double Grid=200.;
    /** Returns dimensions in UE centimeters and complete cost; invalid types have zero cost. */
    inline Recipe Definition(Piece Type)
    {
        using SurvivalInventory::Item;
        switch(Type) {
            case Piece::Floor:return {Item::Wood,3,200.,200.,20.};
            case Piece::Wall:return {Item::Wood,4,200.,24.,220.};
            case Piece::Fence:return {Item::Wood,2,200.,20.,100.};
            case Piece::StoneWall:return {Item::Stone,5,200.,35.,180.};
            default:return {Item::None,0,0.,0.,0.};
        }
    }
    /** Cycles construction choices without exposing an invalid recipe. */
    inline Piece Next(Piece Type)
    {
        return Type==Piece::Floor?Piece::Wall:Type==Piece::Wall?Piece::Fence:Type==Piece::Fence?Piece::StoneWall:Piece::Floor;
    }
    /** Grid snapping works symmetrically including negative world coordinates. */
    inline double Snap(double Coordinate)
    {
        return std::isfinite(Coordinate)?std::round(Coordinate/Grid)*Grid:0.;
    }
    /** True if a complete cost is available, even across split stacks. */
    inline bool CanBuild(const SurvivalInventory::Model& Pack,Piece Type)
    {
        const auto Recipe=Definition(Type);
        return Recipe.Amount>0 && Pack.Count(Recipe.Material)>=Recipe.Amount;
    }
    /** Removes the full recipe only when all materials exist. */
    inline bool Spend(SurvivalInventory::Model& Pack,Piece Type)
    {
        const auto Recipe=Definition(Type);
        return Recipe.Amount>0 && Pack.RemoveType(Recipe.Material,Recipe.Amount);
    }
    /** Original demolition refund: half the paid amount rounded down, all or nothing. */
    inline bool Refund(SurvivalInventory::Model& Pack,Piece Type)
    {
        const auto Recipe=Definition(Type);
        if(Recipe.Amount<=0) return false;
        auto Candidate=Pack;
        if(Candidate.Add(Recipe.Material,Recipe.Amount/2)!=Recipe.Amount/2) return false;
        Pack=Candidate; return true;
    }
}
