#pragma once
#include "SurvivalInventoryModel.h"
#include <cmath>

namespace SurvivalHarvest
{
    /** Resource type and explicit lifecycle, independent of engine rendering. */
    enum class Kind { Tree, Rock, Iron, Copper };
    enum class Tool { Hands, Axe, Pickaxe };
    enum class Phase { Standing, Falling, Fallen, Debris, Depleted };
    enum class Result { Hit, Transition, Collected, WrongTool, Wait, Empty, Full };
    constexpr int Hits=3, Cuts=3, RockFragments=9;
    constexpr double SwingSeconds=.48, TreeRegrow=100., RockRegrow=60., SettleSeconds=1.5;

    /** Cooldown across all node hits for one actor. */
    class SwingGate
    {
        double Next=0.;
    public:
        /** Rejects invalid timestamps and strikes before the original .48s interval. */
        bool Try(double Now) {
            if(!std::isfinite(Now)||Now<Next) return false;
            Next=Now+SwingSeconds; return true;
        }
    };

    /** Chooses the mineral payout for non-tree deposits. */
    inline SurvivalInventory::Item MineralItem(Kind Type) {
        using SurvivalInventory::Item;
        return Type==Kind::Iron?Item::IronOre:Type==Kind::Copper?Item::CopperOre:Item::Stone;
    }

    /** Single authoritative node. Loot is held here until an atomic inventory deposit. */
    class Node
    {
        Kind Type;
        Phase State=Phase::Standing;
        int Remaining=Hits;
        int Loot=0;
        double Timer=0.;
    public:
        /** Initializes a fresh resource node. */
        explicit Node(Kind InKind=Kind::Tree):Type(InKind) {}
        /** Reads the node kind. */
        Kind GetKind() const {return Type;}
        /** Reads the lifecycle phase. */
        Phase GetPhase() const {return State;}
        /** Remaining strikes/cuts. */
        int GetRemaining() const {return Remaining;}
        /** Uncollected rock units or sets of tree materials. */
        int GetLoot() const {return Loot;}
        /** Time until the next eligible transition. */
        double GetTimer() const {return Timer;}

        /** Accepts only the correct tool; last hit starts a settling transition. */
        Result Strike(Tool Equipped)
        {
            if(Equipped!=(Type==Kind::Tree?Tool::Axe:Tool::Pickaxe)) return Result::WrongTool;
            if(State==Phase::Falling) return Result::Wait;
            if(State!=Phase::Standing && State!=Phase::Fallen) return Result::Empty;
            --Remaining;
            if(State==Phase::Fallen) {
                ++Loot;
                if(Remaining==0) State=Phase::Debris;
                return Result::Hit;
            }
            if(Remaining==0) {State=Phase::Falling; Timer=SettleSeconds; return Result::Transition;}
            return Result::Hit;
        }

        /** Advances settling or regrowth; occupancy can delay regeneration. */
        void Advance(double Seconds,bool Occupied=false)
        {
            if(!std::isfinite(Seconds)||Seconds<=0.) return;
            if(State!=Phase::Falling && State!=Phase::Depleted) return;
            Timer=std::max(0.,Timer-Seconds);
            if(Timer>0.) return;
            if(State==Phase::Falling) {
                if(Type==Kind::Tree) {State=Phase::Fallen; Remaining=Cuts;}
                else {State=Phase::Debris; Loot=RockFragments;}
            } else if(!Occupied) {State=Phase::Standing; Remaining=Hits;}
        }

        /** Transfers all available materials or none; partial tree cuts can be collected. */
        Result Collect(SurvivalInventory::Model& Backpack)
        {
            if(State==Phase::Falling) return Result::Wait;
            if(Loot<=0) return Result::Empty;
            auto Candidate=Backpack;
            using Item=SurvivalInventory::Item;
            if(Type==Kind::Tree) {
                if(Candidate.Add(Item::Wood,Loot)!=Loot || Candidate.Add(Item::Bark,Loot)!=Loot ||
                   Candidate.Add(Item::Branch,Loot)!=Loot) return Result::Full;
            } else if(Candidate.Add(MineralItem(Type),Loot)!=Loot) return Result::Full;
            Backpack=Candidate;
            Loot=0;
            if(State==Phase::Debris) {State=Phase::Depleted; Timer=Type==Kind::Tree?TreeRegrow:RockRegrow;}
            return Result::Collected;
        }
    };
}
