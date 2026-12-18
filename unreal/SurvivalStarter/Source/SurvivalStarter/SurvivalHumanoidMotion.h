#pragma once
#include "SurvivalHarvestModel.h"
#include <algorithm>
#include <cmath>

namespace SurvivalHumanoid {
    /** All exported animation channels in the reproducible rig manifest. */
    enum class Clip { Idle,Walk,Run,Sprint,CrouchIdle,CrouchWalk,Jump,ChopDown,PickDown,HammerDown,
        SlashRightLeft,SlashLeftRight,SlashUp,Thrust,Shovel,BowDraw,ShieldBlock,Eat,Drink,
        AxeRightLeft,SlashDown,SlingCast,HoePull,SickleSweep,Count };
    enum class Direction { RightToLeft,LeftToRight,Up,Down };
    struct Spec {const char* Name;int Frames,Contact;bool Loop;};
    constexpr Spec Specs[]={
        {"idle",60,-1,true},{"walk",32,-1,true},{"run",24,-1,true},{"sprint",20,-1,true},
        {"crouch_idle",60,-1,true},{"crouch_walk",44,-1,true},{"jump",32,-1,false},
        {"chop_down",32,19,false},{"pick_down",40,24,false},{"hammer_down",28,16,false},
        {"slash_r_to_l",30,17,false},{"slash_l_to_r",30,17,false},{"slash_up",30,17,false},
        {"thrust",30,17,false},{"shovel",44,23,false},{"bow_draw",48,33,false},{"shield_block",36,-1,false},
        {"eat",52,30,false},{"drink",56,32,false},{"axe_chop_r_to_l",32,19,false},{"slash_down",30,17,false},
        {"sling_cast",42,27,false},{"hoe_pull",44,23,false},{"sickle_sweep",34,20,false}};
    static_assert(sizeof(Specs)/sizeof(Spec)==static_cast<int>(Clip::Count));

    /** Keep every animation asset name, duration and contact time in one manifest-matched table. */
    inline const Spec& Info(Clip C) {
        const int I=static_cast<int>(C);
        return Specs[I>=0 && I<static_cast<int>(Clip::Count)?I:0];
    }
    /** Select a locomotion channel with airborne and crouch precedence. */
    inline Clip Locomotion(double Speed,bool Sprint,bool Crouch,bool Falling) {
        if(Falling) return Clip::Jump;
        if(!std::isfinite(Speed) || Speed<5.) return Crouch?Clip::CrouchIdle:Clip::Idle;
        if(Crouch) return Clip::CrouchWalk;
        if(Sprint) return Clip::Sprint;
        return Speed>=380.?Clip::Run:Clip::Walk;
    }
    /** Select the dedicated visual strike for an existing authoritative harvest tool. */
    inline Clip Harvest(SurvivalHarvest::Tool Tool) {
        using T=SurvivalHarvest::Tool;
        return Tool==T::Axe?Clip::AxeRightLeft:Tool==T::Pickaxe?Clip::PickDown:
               Tool==T::Hammer?Clip::HammerDown:Clip::Idle;
    }
    /** Convert a direction into the distinct one-handed melee clip. */
    inline Clip Slash(Direction D) {
        switch(D) {
        case Direction::LeftToRight:return Clip::SlashLeftRight;
        case Direction::Up:return Clip::SlashUp;
        case Direction::Down:return Clip::SlashDown;
        default:return Clip::SlashRightLeft;
        }
    }
    /** Weapon families share appropriate motions rather than forcing identical four-direction actions.
        This returns a cosmetic clip, never changes health, inventory or resource damage. */
    inline Clip Action(SurvivalInventory::Item Item,Direction D) {
        using I=SurvivalInventory::Item;
        switch(Item) {
        case I::StoneAxe:return D==Direction::Down?Clip::ChopDown:Clip::AxeRightLeft;
        case I::StonePickaxe:return Clip::PickDown;
        case I::StoneHammer:return Clip::HammerDown;
        case I::WoodenShovel:return Clip::Shovel;
        case I::WoodenHoe:return Clip::HoePull;
        case I::HuntingBow:return Clip::BowDraw;
        case I::Sling:return Clip::SlingCast;
        case I::StoneSpear:case I::WoodenStaff:return Clip::Thrust;
        case I::WoodenShield:return Clip::ShieldBlock;
        case I::WoodenClub:case I::StoneMace:return D==Direction::Down?Clip::HammerDown:Slash(D);
        case I::StoneKnife:case I::WoodenSword:case I::BattleAxe:return Slash(D);
        case I::Food:return Clip::Eat;
        case I::Water:return Clip::Drink;
        default:return Clip::Idle;
        }
    }
    /** Sample the exact impact pose on the frame where the original pending contact will fire.
        This only observes the existing clock and never consumes the contact. */
    inline double HarvestSample(const SurvivalHarvest::StrokeClock& Stroke,double Now) {
        const double Age=Now-Stroke.Start;
        const double Hit=SurvivalHarvest::ContactTime(Stroke.Current);
        return Stroke.Pending && Age+1.e-9>=Hit?Hit:Age;
    }
    /** Map the real authoritative harvest clock to the longer authored clip.
        A slow frame crossing the hit does not change hit count or timing. */
    inline double HarvestPosition(SurvivalHarvest::Tool Tool,double Age) {
        if(Tool==SurvivalHarvest::Tool::Hands || !std::isfinite(Age)) return 0.;
        const Spec& S=Info(Harvest(Tool));
        const double Hit=SurvivalHarvest::ContactTime(Tool);
        const double End=Tool==SurvivalHarvest::Tool::Hammer?.31:SurvivalHarvest::SwingSeconds;
        const double T=std::clamp(Age,0.,End),Contact=S.Contact/30.,Length=S.Frames/30.;
        return T<=Hit?Contact*T/Hit:Contact+(Length-Contact)*(T-Hit)/(End-Hit);
    }
}
