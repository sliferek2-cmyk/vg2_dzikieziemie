#pragma once
#include "SurvivalInventoryModel.h"
#include <cmath>

namespace SurvivalBuild
{
    /** Construction footprints and material costs. */
    enum class Piece { Floor, Wall, Fence, StoneWall, Door, Roof, Field, Storage, Bed, Well, Market, Workshop, Pen, Hearth, Window, LowWall, Portal, Grille, Column, Paving, StoneWindow, LowStone, StoneArch, StoneDoor, Battlement, Palisade, Table, Bench, Chair, Shelf, Rack, Trough, Woodpile, Planter, Drying, Cart, Candelabra, Rug, Banner, Urn, Mosaic, Obelisk, Basin, Throne, Totem, Count };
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
            case Piece::StoneWall:return {Item::Stone,5,200.,35.,220.};
            case Piece::Door:return {Item::Wood,4,200.,16.,220.};
            case Piece::Roof:return {Item::Wood,4,200.,200.,15.};
            case Piece::Field:return {Item::Wood,2,170.,170.,8.};
            case Piece::Storage:return {Item::Wood,7,130.,80.,85.};
            case Piece::Bed:return {Item::Wood,3,90.,175.,40.};
            case Piece::Well:return {Item::Wood,3,105.,105.,90.};
            case Piece::Market:return {Item::Wood,5,175.,80.,100.};
            case Piece::Workshop:return {Item::Wood,8,160.,80.,90.};
            case Piece::Pen:return {Item::Wood,8,175.,175.,45.};
            case Piece::Hearth:return {Item::Stone,4,80.,80.,22.};
            case Piece::Window:return {Item::Wood,4,200,22,220};
            case Piece::LowWall:return {Item::Wood,2,200,20,105};
            case Piece::Portal:return {Item::Wood,3,200,22,220};
            case Piece::Grille:return {Item::Wood,4,200,18,220};
            case Piece::Column:return {Item::Wood,3,36,36,220};
            case Piece::Paving:return {Item::Stone,4,200,200,20};
            case Piece::StoneWindow:return {Item::Stone,5,200,32,220};
            case Piece::LowStone:return {Item::Stone,3,200,32,105};
            case Piece::StoneArch:return {Item::Stone,5,200,32,220};
            case Piece::StoneDoor:return {Item::Stone,4,200,32,220};
            case Piece::Battlement:return {Item::Stone,4,200,34,135};
            case Piece::Palisade:return {Item::Wood,5,200,24,190};
            case Piece::Table:return {Item::Wood,4,142,78,76};
            case Piece::Bench:return {Item::Wood,2,148,46,48};
            case Piece::Chair:return {Item::Wood,2,52,54,98};
            case Piece::Shelf:return {Item::Wood,5,140,38,170};
            case Piece::Rack:return {Item::Wood,4,134,55,135};
            case Piece::Trough:return {Item::Wood,3,148,56,58};
            case Piece::Woodpile:return {Item::Wood,5,140,75,87};
            case Piece::Planter:return {Item::Wood,3,140,75,50};
            case Piece::Drying:return {Item::Wood,4,158,78,165};
            case Piece::Cart:return {Item::Wood,6,163,98,92};
            case Piece::Candelabra:return {Item::Wood,2,84,46,154};
            case Piece::Rug:return {Item::Bark,3,156,112,4};
            case Piece::Banner:return {Item::Wood,3,116,48,184};
            case Piece::Urn:return {Item::Clay,3,64,64,102};
            case Piece::Mosaic:return {Item::Stone,3,154,154,6};
            case Piece::Obelisk:return {Item::Stone,5,68,68,184};
            case Piece::Basin:return {Item::Stone,4,94,94,104};
            case Piece::Throne:return {Item::Wood,7,95,94,158};
            case Piece::Totem:return {Item::Wood,4,94,68,166};
            default:return {Item::None,0,0.,0.,0.};
        }
    }
    /** Additional costs. Bark substitutes for the old fibre item. */
    inline Recipe Extra(Piece Type) {
        using SurvivalInventory::Item;
        switch(Type){
            case Piece::StoneDoor:return {Item::Wood,3,0,0,0};
            case Piece::Drying:return {Item::Bark,2,0,0,0};
            case Piece::Workshop:return {Item::Stone,4,0,0,0};
            case Piece::Storage:case Piece::Market:return {Item::Stone,2,0,0,0};
            case Piece::Bed:case Piece::Pen:return {Item::Bark,2,0,0,0};
            case Piece::Well:return {Item::Stone,7,0,0,0};
            default:return {Item::None,0,0,0,0};
        }
    }
    /** Floors share the same height and the same edge sockets. */
    inline bool Slab(Piece P){return P==Piece::Floor || P==Piece::Paving;}
    inline bool Doorway(Piece P){return P==Piece::Door || P==Piece::StoneDoor;}
    /** Only full height frames support a roof. */
    inline bool Frame(Piece P){
        return P==Piece::Wall || P==Piece::StoneWall || Doorway(P) || P==Piece::Window ||
            P==Piece::StoneWindow || P==Piece::Portal || P==Piece::StoneArch || P==Piece::Grille;
    }
    inline bool OnEdge(Piece P){
        return Frame(P) || P==Piece::Fence || P==Piece::LowWall || P==Piece::LowStone ||
            P==Piece::Battlement || P==Piece::Palisade;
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
    /** Material variants keep a stable id separate from the construction blueprint. */
    constexpr int Finishes=7;
    constexpr int Stride=64;
    static_assert(int(Piece::Count)<Stride);
    inline bool ValidCode(int Code){
        return Code>=0 && Code/Stride<Finishes && Code%Stride<int(Piece::Count);
    }
    inline int Code(Piece Kind,int Finish){return int(Kind)+Stride*Finish;}
    inline Recipe Price(Piece Type,int Finish,int Slot){
        using SurvivalInventory::Item;
        Recipe Main=Definition(Type), More=Extra(Type);
        if(Finish<0 || Finish>=Finishes || !Main.Amount) return {};
        const Item Materials[]={Item::None,Item::Clay,Item::Wood,Item::Stone,Item::CopperOre,Item::IronOre};
        if(Finish>=1 && Finish<=5){
            Main.Material=Materials[Finish];
            if(Finish==4 || Finish==5) Main.Amount=(Main.Amount+1)/2;
            if(More.Material==Main.Material){Main.Amount+=More.Amount;More={};}
        }
        if(Slot==0) return Main;
        if(Slot==1) return More;
        if(Slot==2 && Finish==6) return {Item::Gold,1,0,0,0};
        return {};
    }
    /** Material of the structural core. Decorative gold never replaces the core. */
    inline int Strength(Piece P,int Finish){
        using SurvivalInventory::Item;
        const auto Main=Price(P,Finish,0);
        if(!Main.Amount) return 0;
        int Base=120;
        switch(Main.Material){
            case Item::Clay: Base=80;break;
            case Item::Bark: Base=60;break;
            case Item::Stone: Base=200;break;
            case Item::CopperOre: Base=240;break;
            case Item::IronOre: Base=320;break;
            default:break;
        }
        return P>=Piece::Candelabra?Base*3/4:Base;
    }
    /** Axe works best on wood or bark. Pickaxe works best on mineral cores. */
    inline int Impact(Piece P,int Finish,bool Axe){
        using SurvivalInventory::Item;
        const auto R=Price(P,Finish,0);
        if(!R.Amount) return 0;
        return Axe==(R.Material==Item::Wood || R.Material==Item::Bark)?40:16;
    }
    /** Keep the final point on a loaded support until the dependent part is removed. */
    inline int Strike(Piece P,int Finish,int Wear,bool Axe,bool Loaded){
        const int Limit=Strength(P,Finish);
        if(Wear<0 || Wear>=Limit) return Wear;
        return std::min(Limit-int(Loaded),Wear+Impact(P,Finish,Axe));
    }
    /** One unit of the actual core restores up to half of maximum integrity. */
    inline bool Repair(SurvivalInventory::Model& Pack,Piece P,int Finish,int& Wear){
        const int Limit=Strength(P,Finish);
        if(Wear<=0 || Wear>=Limit) return false;
        if(!Pack.RemoveType(Price(P,Finish,0).Material,1)) return false;
        Wear=std::max(0,Wear-(Limit+1)/2);
        return true;
    }

    /** Compute the limiting ingredient after merging duplicate material requirements. */
    inline int Available(const SurvivalInventory::Model& Pack,Piece Type,int Finish=0){
        if(!Price(Type,Finish,0).Amount) return 0;
        int N=10000;
        for(int I=0;I<3;++I){
            const auto Cost=Price(Type,Finish,I);
            if(Cost.Amount) N=std::min(N,Pack.Count(Cost.Material)/Cost.Amount);
        }
        return N;
    }
    inline bool CanBuild(const SurvivalInventory::Model& Pack,Piece Type,int Finish=0){
        return Available(Pack,Type,Finish)>0;
    }
    /** Atomic transactions use the exact variant that was placed. */
    inline bool Spend(SurvivalInventory::Model& Pack,Piece Type,int Finish=0){
        if(!CanBuild(Pack,Type,Finish)) return false;
        auto Copy=Pack;
        for(int I=0;I<3;++I){
            const auto R=Price(Type,Finish,I);
            if(R.Amount && !Copy.RemoveType(R.Material,R.Amount)) return false;
        }
        Pack=Copy;return true;
    }
    /** Validate and pay for a complete slab strip, preserving the original pack on failure. */
    inline bool SpendStrip(SurvivalInventory::Model& Pack,Piece Type,int Finish,int Count){
        if(!Slab(Type) || Count<2 || Count>3) return false;
        auto NextPack=Pack;
        for(int I=0;I<Count;++I) if(!Spend(NextPack,Type,Finish)) return false;
        Pack=NextPack;
        return true;
    }
    inline bool Refund(SurvivalInventory::Model& Pack,Piece Type,int Finish=0,int Wear=0){
        const int Limit=Strength(Type,Finish);
        if(Wear<0 || Wear>=Limit) return false;
        auto Copy=Pack;
        for(int I=0;I<3;++I){
            const auto R=Price(Type,Finish,I);
            const int Count=R.Amount*(Limit-Wear)/(2*Limit);
            if(Count && Copy.Add(R.Material,Count)!=Count) return false;
        }
        Pack=Copy;return true;
    }
}
