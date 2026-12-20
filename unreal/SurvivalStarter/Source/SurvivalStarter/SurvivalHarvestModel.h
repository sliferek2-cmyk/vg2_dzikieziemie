#pragma once
namespace DzWorld { struct Codec; }
#include "SurvivalInventoryModel.h"
#include <cmath>

namespace SurvivalHarvest
{
    /** Resource type and explicit lifecycle, independent of engine rendering. */
    enum class Kind { Tree, Rock, Iron, Copper };
    enum class Tool { Hands, Axe, Pickaxe, Hammer };
    enum class Phase { Standing, Falling, Fallen, Debris, Depleted };
    enum class Result { Hit, Transition, Collected, WrongTool, Wait, Empty, Full };
    constexpr int Hits=3, Cuts=3, RockFragments=9;
    constexpr double SwingSeconds=.48, TreeRegrow=100., RockRegrow=60., SettleSeconds=1.5;

    /** Camera-space additive translation (cm) and rotation (degrees). */
    struct Motion { double Forward,Side,Up,Pitch,Yaw,Roll; };
    /** Short hammer stroke, heavier pick and diagonal axe have different timing. */
    inline double ContactTime(Tool T) {
        return T==Tool::Hammer?.14:T==Tool::Pickaxe?.265:.225;
    }
    /** Smooth transition between keyframes with zero velocity at both ends. */
    inline double Ease(double X) {
        if(X<=0.) return 0.;
        if(X>=1.) return 1.;
        return X*X*(3.-2.*X);
    }
    /** Swing about the grip. Recovery finishes before the next permitted swing. */
    inline Motion Stroke(Tool T,double Age) {
        const double Hit=ContactTime(T),Lift=Hit*.52,End=T==Tool::Hammer?.31:SwingSeconds;
        if(T==Tool::Hands || Age<0. || Age>=End) return {};
        const double Wind=Ease(Age/Lift)*(1.-Ease((Age-Lift)/(Hit-Lift)));
        // Carry the head past the centre line before bringing it back to the right hip.
        const double Finish=Hit+.34*(End-Hit);
        const double Carry=Ease((Age-Hit)/(Finish-Hit));
        const double Recover=1.-Ease((Age-Finish)/(End-Finish));
        const double Follow=Carry*Recover;
        const double Blow=Ease((Age-Lift)/(Hit-Lift))*(1.-Carry)*Recover;
        if(T==Tool::Axe) return {19*Blow-5*Wind+9*Follow,14*Wind-27*Blow-56*Follow,7*Wind+9*Blow+7*Follow,
            11*Wind-10*Blow-14*Follow,8*Wind-13*Blow-24*Follow,16*Wind-23*Blow-38*Follow};
        if(T==Tool::Hammer) return {12*Blow-3*Wind+7*Follow,9*Wind-20*Blow-44*Follow,5*Wind-12*Blow-15*Follow,
            16*Wind-26*Blow-30*Follow,6*Wind-6*Blow-14*Follow,10*Wind-8*Blow-22*Follow};
        return {22*Blow+6*Wind+14*Follow,6*Wind-27*Blow-49*Follow,9*Wind-11*Blow-15*Follow,
            10*Wind-27*Blow-32*Follow,6*Wind-7*Blow-16*Follow,6*Wind-9*Blow-23*Follow};
    }
    /** Small gait offsets, scaled to zero at rest or while airborne. */
    inline Motion Bob(double PhaseAngle,double Strength) {
        const double S=Strength*std::sin(PhaseAngle);
        return {0.,1.2*S,.85*Strength*std::sin(2*PhaseAngle),0.,.6*S,1.3*S};
    }
    /** Consume impact once even if a slow frame skips the contact keyframe. */
    struct StrokeClock {
        Tool Current=Tool::Hands;
        double Start=0.;
        bool Pending=false;
        /** Reset the single pending action on a new accepted press. */
        void Begin(Tool T,double Now) {Current=T; Start=Now; Pending=T!=Tool::Hands;}
        /** Cancel if the player changes tool, opens UI or dies. */
        void Cancel() {Current=Tool::Hands; Pending=false;}
        /** Return exactly one contact event per swing. */
        bool Contact(double Now) {
            if(!Pending || Now-Start+1.e-9<ContactTime(Current)) return false;
            Pending=false;return true;
        }
    };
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
        friend struct DzWorld::Codec;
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
            } else {
                if(Candidate.Add(MineralItem(Type),Loot)!=Loot) return Result::Full;
                if(Type==Kind::Rock && Candidate.Add(Item::Clay,3)!=3) return Result::Full;
                if(Type==Kind::Copper && Candidate.Add(Item::Gold,1)!=1) return Result::Full;
            }
            Backpack=Candidate;
            Loot=0;
            if(State==Phase::Debris) {State=Phase::Depleted; Timer=Type==Kind::Tree?TreeRegrow:RockRegrow;}
            return Result::Collected;
        }
    };
}
