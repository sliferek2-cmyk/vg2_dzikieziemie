#pragma once
#include "SurvivalInventoryModel.h"
#include <cmath>

namespace SurvivalBuild
{
    /** Construction footprints and material costs. */
    enum class Piece { Floor, Wall, Fence, StoneWall, Door, Roof, Field, Storage, Bed, Well, Market, Workshop, Pen, Hearth, Count };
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
            case Piece::Door:return {Item::Wood,4,100.,16.,215.};
            case Piece::Roof:return {Item::Wood,4,200.,200.,15.};
            case Piece::Field:return {Item::Wood,2,170.,170.,8.};
            case Piece::Storage:return {Item::Wood,7,130.,80.,85.};
            case Piece::Bed:return {Item::Wood,3,90.,175.,40.};
            case Piece::Well:return {Item::Wood,3,105.,105.,90.};
            case Piece::Market:return {Item::Wood,5,175.,80.,100.};
            case Piece::Workshop:return {Item::Wood,8,160.,80.,90.};
            case Piece::Pen:return {Item::Wood,8,175.,175.,45.};
            case Piece::Hearth:return {Item::Stone,4,80.,80.,22.};
            default:return {Item::None,0,0.,0.,0.};
        }
    }
    /** Additional costs. Bark substitutes for the old fibre item. */
    inline Recipe Extra(Piece Type) {
        using SurvivalInventory::Item;
        switch(Type){
            case Piece::Workshop:return {Item::Stone,4,0,0,0};
            case Piece::Storage:case Piece::Market:return {Item::Stone,2,0,0,0};
            case Piece::Bed:case Piece::Pen:return {Item::Bark,2,0,0,0};
            case Piece::Well:return {Item::Stone,7,0,0,0};
            default:return {Item::None,0,0,0,0};
        }
    }
    /** Cycles construction choices without exposing an invalid recipe. */
    inline Piece Next(Piece Type)
    {
        return static_cast<Piece>((static_cast<int>(Type)+1)%static_cast<int>(Piece::Count));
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
        const auto Second=Extra(Type);
        return Recipe.Amount>0 && Pack.Count(Recipe.Material)>=Recipe.Amount && (!Second.Amount || Pack.Count(Second.Material)>=Second.Amount);
    }
    /** Removes the full recipe only when all materials exist. */
    inline bool Spend(SurvivalInventory::Model& Pack,Piece Type)
    {
        const auto Recipe=Definition(Type);
        if(!CanBuild(Pack,Type)) return false;
        const auto Second=Extra(Type);
        auto Copy=Pack;
        if(!Copy.RemoveType(Recipe.Material,Recipe.Amount) || (Second.Amount && !Copy.RemoveType(Second.Material,Second.Amount))) return false;
        Pack=Copy;return true;
    }
    /** Original demolition refund: half the paid amount rounded down, all or nothing. */
    inline bool Refund(SurvivalInventory::Model& Pack,Piece Type)
    {
        const auto Recipe=Definition(Type);
        if(Recipe.Amount<=0) return false;
        auto Candidate=Pack;
        if(Candidate.Add(Recipe.Material,Recipe.Amount/2)!=Recipe.Amount/2) return false;
        const auto Second=Extra(Type);
        if(Second.Amount && Candidate.Add(Second.Material,Second.Amount/2)!=Second.Amount/2) return false;
        Pack=Candidate; return true;
    }
}
