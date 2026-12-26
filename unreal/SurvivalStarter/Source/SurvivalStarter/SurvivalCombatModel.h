#pragma once
#include "SurvivalInventoryModel.h"

/** Solo combat rules. Time in seconds, distances in centimetres. */
namespace DzCombat {
using SurvivalInventory::Item;
struct Weapon {float Damage,Reach,Cost,Contact,Recovery;};
/** Reach, timing and stamina distinguish the existing weapon slots. */
inline Weapon Stats(Item W){
    if(SurvivalInventory::LocalBow(W)){
        const int r=SurvivalInventory::BowRank(W);
        return {56.f+3*r,0,17.f-.5f*r,0,.50f-.02f*r};
    }
    if(SurvivalInventory::LocalWeapon(W)){
        const int r=SurvivalInventory::Grade(W);
        constexpr float reach[]={175,192,264,188,183,224,210,270,205,235};
        return {24.f+4*r,reach[r],17.f-.5f*r,.21f,.36f};
    }
    switch(W){
    case Item::Fists:return {11,146,6,.12f,.21f};
    case Item::StoneAxe:return {25,168,15,.25f,.40f};
    case Item::WarChain:return {34,258,23,.39f,.55f};
    case Item::StoneKnife:return {16,140,8,.12f,.25f};
    case Item::StoneSpear:return {29,290,17,.29f,.49f};
    case Item::WoodenClub:return {21,180,13,.24f,.4f};
    case Item::WoodenStaff:return {20,235,12,.19f,.42f};
    case Item::StoneMace:return {37,185,22,.35f,.61f};
    case Item::BattleAxe:return {44,205,27,.42f,.66f};
    case Item::WoodenSword:return {26,215,14,.2f,.37f};
    case Item::HuntingBow:return {54,0,18,0,.52f};
    case Item::Sling:return {32,0,10,0,.37f};
    default:return {};
    }
}
/** Horizontal aim, real separation and solid cover gate melee contact. */
inline bool StrikeHits(Item W,float Range,float Aim,bool Clear){
    const float Reach=Stats(W).Reach;
    return Reach>0 && Range<=Reach && Aim>.72f && Clear;
}
enum class Phase {Idle,Windup,Draw,Recover};
enum class Event {None,Strike,Fire};
struct Action {
    Phase Mode=Phase::Idle;
    Item Equipped=Item::None;
    float Time=0,Power=0;
    /** Reserve a single attack. Ranged stamina is paid only on release. */
    bool Begin(Item W,float& Energy){
        const auto S=Stats(W);
        if(Mode!=Phase::Idle || S.Damage<=0 || Energy<S.Cost) return false;
        Equipped=W;Time=Power=0;
        Mode=S.Reach>0?Phase::Windup:Phase::Draw;
        if(S.Reach>0) Energy-=S.Cost;
        return true;
    }
    /** Cancel on equipment changes, preserve cooldown and emit only one impact. */
    Event Step(float Dt,Item W,bool Held,bool HasAmmo,float& Energy){
        if(Mode==Phase::Idle) return Event::None;
        Time+=Dt;
        const auto S=Stats(Equipped);
        if(Mode==Phase::Recover){
            if(Time>=S.Recovery) Mode=Phase::Idle;
            return Event::None;
        }
        if(W!=Equipped){Mode=Phase::Idle;return Event::None;}
        if(Mode==Phase::Draw){
            Power=std::min(1.f,Time/1.1f);
            if(Held) return Event::None;
            if(Time<.15f || !HasAmmo || Energy<S.Cost){Mode=Phase::Idle;return Event::None;}
            Energy-=S.Cost;
        }else if(Time<S.Contact) return Event::None;
        Mode=Phase::Recover;Time=0;
        return S.Reach>0?Event::Strike:Event::Fire;
    }
};
constexpr int BiteDamage=22;
constexpr int MaxSpiderHP=105;
enum class Species { Spider,Hound,Warden,Wraith,Count };
/** Cycle only playable opponents, keeping the spider as the default. */
inline Species Next(Species S){return Species((int(S)+1)%int(Species::Count));}
struct Profile {
    int HP,Damage,GuardCost,Chip;
    float Speed,Start,Reach,Warning,Recovery,Arc,Interrupt;
};
/** World units are centimetres and seconds. */
inline Profile Traits(Species S){
    switch(S){
    case Species::Hound:return {82,17,11,2,315,148,212,.45f,.86f,.66f,28};
    case Species::Warden:return {156,38,28,8,194,182,251,1.14f,1.78f,.45f,50};
    case Species::Wraith:return {116,20,14,3,242,176,232,.88f,1.26f,.58f,32};
    default:return {MaxSpiderHP,BiteDamage,16,4,265,165,205,.72f,1.35f,.7f,35};
    }
}
/** Only an unguarded spectral hit consumes additional stamina. */
inline float Drain(Species S,int Loss,float Energy){
    return S==Species::Wraith && Loss==Traits(S).Damage?std::max(0.f,Energy-24.f):Energy;
}
/** Time-stamped, bounded HUD history. No timers or per-hit actors. */
struct Feedback {
    enum class Kind {Dealt,Taken,Block,Parry};
    struct Point {
        Kind Type=Kind::Dealt;
        int Amount=0;
        double Start=0;
        /** Hold for readability, then fade out during the final third. */
        float Opacity(double Now) const {
            return Amount>0 && Now>=Start?float(std::clamp((1.05-(Now-Start))/.35,0.,1.)):0.f;
        }
    };
    Point Recent[6]{};
    /** Store newest first, skipping zero-damage and empty events. */
    void Push(Kind Type,int Amount,double Now){
        if(Amount<=0) return;
        for(int I=5;I>0;--I) Recent[I]=Recent[I-1];
        Recent[0]={Type,Amount,Now};
    }
    /** Match the rounded HP readout even on fractional and lethal hits. */
    void Damage(Kind Type,float Before,float After,double Now){
        Push(Type,int(std::ceil(Before))-int(std::ceil(After)),Now);
    }
    /** Count only damage prevented by defense, independently of remaining HP. */
    void Defense(int Loss,double Now,int Incoming=BiteDamage){
        Push(Loss==0?Kind::Parry:Kind::Block,Incoming-Loss,Now);
    }
};
/** A fresh block parries, sustained guard leaks damage. Rear attacks bypass the shield. */
inline int Defend(float Facing,bool Guard,float Age,float& Energy,Species S=Species::Spider){
    const auto P=Traits(S);
    if(!Guard || Facing<.5f || Energy<P.GuardCost) return P.Damage;
    Energy-=P.GuardCost;
    return Age<=.23f?0:P.Chip;
}
/** Camera-space grip displacement (cm) and blade rotation (degrees). */
struct CutPose {float Forward,Side,Up,Pitch,Roll;};
/** Ease into a pose with zero velocity at both ends. */
inline CutPose BlendCut(CutPose A,CutPose B,float T){
    const float U=std::clamp(T,0.f,1.f);
    const float F=U*U*(3.f-2.f*U);
    return {A.Forward+(B.Forward-A.Forward)*F,A.Side+(B.Side-A.Side)*F,
            A.Up+(B.Up-A.Up)*F,A.Pitch+(B.Pitch-A.Pitch)*F,A.Roll+(B.Roll-A.Roll)*F};
}
/** Positive Y is screen right. Sweep through the reticle at the damage event. */
inline CutPose SwordArc(Phase Mode,float Time){
    const auto S=Stats(Item::WoodenSword);
    const CutPose Right={-4,9,13,4,30},Center={10,-30,18,-13,-2},Left={5,-53,8,-14,-50};
    if(Mode==Phase::Windup){
        const float T=Time/S.Contact;
        return T<.4f?BlendCut({},Right,T/.4f):BlendCut(Right,Center,(T-.4f)/.6f);
    }
    if(Mode!=Phase::Recover) return {};
    const float T=Time/S.Recovery;
    return T<.32f?BlendCut(Center,Left,T/.32f):BlendCut(Left,{},(T-.32f)/.68f);
}
enum class Intent {Chase,Warn,Bite,Rest};
struct Monster {
    Species Form=Species::Spider;
    /** Reset health and pending telegraph whenever a new creature is created. */
    void Reset(Species S){Form=S;Health=float(Traits(S).HP);Delay=0;Telegraph=false;}
    float Health=MaxSpiderHP,Delay=0;
    bool Telegraph=false;
    /** Lock heading on warning. A dodge during the warning consumes the bite. */
    Intent Think(float Dt,float Range,float Facing,bool Clear){
        const auto P=Traits(Form);
        Delay=std::max(0.f,Delay-Dt);
        if(Health<=0) return Intent::Rest;
        if(Telegraph){
            if(Delay>0) return Intent::Warn;
            Telegraph=false;Delay=P.Recovery;
            return Clear && Range<=P.Reach && Facing>P.Arc?Intent::Bite:Intent::Rest;
        }
        if(Delay>0) return Intent::Rest;
        if(!Clear || Range>P.Start) return Intent::Chase;
        Telegraph=true;Delay=P.Warning;return Intent::Warn;
    }
    /** Heavy impacts interrupt a telegraphed bite. Reward only the lethal transition. */
    bool Hurt(float Damage){
        if(Health<=0 || Damage<=0) return false;
        Health=std::max(0.f,Health-Damage);
        if(Damage>=Traits(Form).Interrupt && Telegraph){Telegraph=false;Delay=.75f;}
        return Health==0;
    }
};
/** Existing branches and stones are consumed without extending the save format. */
inline Item Ammunition(Item W){
    return SurvivalInventory::IsBow(W)?Item::Branch:W==Item::Sling?Item::Stone:Item::None;
}
/** Analytic drop within a single collision segment. */
inline double Drop(double GravityZ,double Seconds){return .5*GravityZ*Seconds*Seconds;}
/** Initial speed and impact power for arrows or sling stones. */
inline float Speed(Item W,float Power){return (SurvivalInventory::LocalBow(W)?4400.f+200*SurvivalInventory::BowRank(W):W==Item::HuntingBow?4200.f:2900.f)*(.38f+.62f*Power);}
/** Weak releases retain a fraction of full damage. */
inline float Impact(Item W,float Power){return Stats(W).Damage*(.32f+.68f*Power)*(Power>=1.f?1.f+.01f*SurvivalInventory::DrawBonus(W):1.f);}
}
