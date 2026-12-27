#pragma once
#include "SurvivalCombatModel.h"

/** Stable encounter IDs. The first four retain the original stats and combat rules. */
namespace DzNight {
using DzCombat::Species;
using DzCombat::Intent;
using DzCombat::Profile;
struct Record {const char* Name;int Rig,Percent;};
constexpr Record List[]={
#define DZ_NIGHT(N,R,S) {N,R,S},
#include "SurvivalNightList.inl"
#undef DZ_NIGHT
};
constexpr int Count=4+sizeof(List)/sizeof(List[0]);
static_assert(Count==68);
enum class Gift {Venom,Leech,Shell,Fury,Drain,Push,Regen,Double,Shield,Revive,Plain};
/** Wrap both directions and clamp invalid menu entries to the default. */
inline int cycle(int id,int step){return ((id+step)%Count+Count)%Count;}
/** Resolve a stable roster ID to the existing animation skeleton. */
inline Species rig(int id){return id<0||id>=Count?Species::Spider:id<4?Species(id):Species(List[id-4].Rig);}
/** Uniform body and collision scale. */
inline float sizeOf(int id){return id>=4 && id<Count?List[id-4].Percent*.01f:1.f;}
struct Enemy: DzCombat::Monster {
    int Id=0,Poison=0,Level=0,HuntRank=0;
    float RiposteTime=0;
    /** Open a personal counter window only for an actual player parry. */
    void recordDefense(int loss){RiposteTime=loss==0?1.2f:0.f;}
    /** Consume the bonus on a confirmed sword contact before armour mitigation. */
    float swordDamage(){
        const float base=DzCombat::Stats(DzCombat::Item::WoodenSword).Damage;
        if(RiposteTime<=0 || Health<=0)return base;
        RiposteTime=0;
        return base*1.5f;
    }
    float Quiet=0,VenomClock=0,Time=0;
    bool Broken=false,Returned=false,Combo=false;
    Gift Ability=Gift::Plain;
    int Style=-1;
    unsigned rhythm=1;
    int streak=0;
    bool left=false,high=false,follow=false;
    /** A double attack returns with the opposite limb, including its recovery pose. */
    bool leadLeft()const{return left!=follow;}
    /** Bias the strike centre by about eight degrees toward the attacking claw. */
    float strikeFacing(float forward,float lateral)const{
        return forward*.990268f+(leadLeft()?-1.f:1.f)*lateral*.139173f;
    }
    /** Lock a species-biased lead and height through contact. Never repeat a side three times. */
    void chooseLead(){
        rhythm=1664525u*rhythm+1013904223u;
        const unsigned bias=35u+unsigned(Id%5)*7u;
        const bool next=streak>=2?!left:(rhythm>>16)%100u<bias;
        streak=next==left?streak+1:1;
        follow=false;left=next;high=(rhythm&8192u)!=0;
    }
    /** Balance by size while retaining a readable warning on every strike. */
    Profile profile()const{
        auto p=DzCombat::Traits(Form);
        if(Id<4)return p;
        const float k=sizeOf(Id);
        p.HP=int(p.HP*k+12);
        p.Damage=int(p.Damage*(.62f+.38f*k)+.5f);
        p.Speed/=std::sqrt(k);
        p.Reach*=.6f+.4f*k;p.Start*=.6f+.4f*k;
        // Level zero retains the authored balance for arena and scripted fights.
        if(Level>0){
            p.HP=int(p.HP*(.68f+.022f*Level)+.5f);
            p.Damage=int(p.Damage*(.72f+.016f*Level)+.5f);
            p.Chip=int(p.Chip*(.8f+.012f*Level)+.5f);
        }
        // Contract creatures keep their species gift and gain reach for the larger rig.
        if(HuntRank){
            p.HP=p.HP*(HuntRank==2?3:2);
            p.Damage=int(p.Damage*(HuntRank==2?1.35f:1.15f)+.5f);
            p.Reach+=18.f*HuntRank;p.Start+=18.f*HuntRank;
            // Phase two closes the gap faster without shortening the strike warning.
            if(HuntRank==2&&Health<=p.HP*.5f){p.Speed*=1.2f;p.Recovery*=.8f;}
        }
        if(Ability==Gift::Fury && Health<p.HP*.5f){p.Speed*=1.33f;p.Recovery*=.54f;}
        // The small sickle spider reaches about 110 cm from its centre, plus player radius.
        if(Id==40){p.Start=150.f;p.Reach=152.f;}
        if(Combo)p.Warning=.38f;
        return p;
    }
    /** Initialize all one-shot and periodic effects on a new encounter. */
    void select(int id){
        *this=Enemy{};Id=id>=0 && id<Count?id:0;
        Reset(rig(Id));rhythm=unsigned(Id+1)*2654435761u;
        if(Id>=64){constexpr Gift gifts[]={Gift::Regen,Gift::Venom,Gift::Drain,Gift::Push};Ability=gifts[Id-64];Style=Id-64;}
        else if(Id>=4){Ability=Gift(Id>=54?Id-54:(Id-4)/5);Style=(Id-4)%5;}
        Health=float(profile().HP);
    }
    /** Resolve mitigation, stagger and the single resurrection before awarding gold. */
    bool wound(float damage,bool projectile){
        if(Health<=0||damage<=0)return false;
        Quiet=0;
        if(Ability==Gift::Shield && projectile)damage*=.35f;
        if(Ability==Gift::Shell && !Broken){
            Broken=damage>=35;
            if(!Broken)damage*=.5f;
        }
        const bool was=Telegraph;
        const bool killed=Hurt(damage);
        if(was && !Telegraph)Stunned=true;
        if(!Telegraph && Delay>0)Combo=false;
        if(killed && Ability==Gift::Revive && !Returned){
            Returned=true;Health=std::ceil(profile().HP*.3f);Delay=1;Telegraph=false;return false;
        }
        return killed;
    }
    /** Tick poison only during the encounter. Return damage due, including long frames. */
    int pulse(float dt){
        if(Health<=0)return 0;
        RiposteTime=std::max(0.f,RiposteTime-dt);
        Time+=dt;
        const float healing=std::min(dt,std::max(0.f,Quiet+dt-4.f));Quiet+=dt;
        if(Ability==Gift::Regen)Health=std::min(float(profile().HP),Health+4*healing);
        int harm=0;
        if(Poison>0){
            VenomClock-=dt;
            while(Poison>0 && VenomClock<=0){--Poison;VenomClock+=1;harm+=3;}
        }
        return harm;
    }
    /** Apply secondary effects only to a full hit. Return horizontal shove speed. */
    float contact(int loss,float& energy){
        auto p=profile();
        if(loss==0){Stunned=true;Combo=false;Telegraph=false;Delay=2.2f;return 0;}
        if(loss!=p.Damage)return 0;
        if(Ability==Gift::Venom){Poison=3;VenomClock=1;}
        if(Ability==Gift::Leech)Health=std::min(float(p.HP),Health+.5f*loss);
        if(Ability==Gift::Drain || (Id<4 && Form==Species::Wraith))
            energy=std::max(0.f,energy-(Id<4?24.f:32.f));
        return Ability==Gift::Push?540.f:0.f;
    }
    /** Retain the timing and stamina cost of shield parries against scaled hits. */
    int defend(float facing,bool guard,float age,float& energy)const{
        const auto p=profile();
        if(!guard || facing<.5f || energy<p.GuardCost)return p.Damage;
        energy-=p.GuardCost;
        return age<=.23f?0:p.Chip;
    }
    /** Approach speed in cm/s; the stalking cycle always returns to pursuit. */
    float speed(float range)const{
        float k=1;
        if(Style==0 && range<500)k=1.65f;
        if(Style==4)k=std::fmod(Time,2.4f)<1.5f?.55f:1.9f;
        if(Id<4 && Form==Species::Hound && range<480)k=1.45f;
        return profile().Speed*k;
    }
    /** Tangential weight fades near contact, allowing the hunter to close. */
    float flank(float range)const{
        if(range<=320)return 0;
        if(Style==1)return 1.08f*std::sin(Time*4);
        if(Style==2)return -.94f;
        return Id<4 && Form==Species::Wraith?.62f*std::sin(Time*3):0;
    }
    /** Backstep only at the beginning of natural recovery, never during a parry stun. */
    bool retreat()const{
        const float recovery=profile().Recovery;
        return Style==3 && !Telegraph && Delay<=recovery && Delay>recovery-.28f && !Stunned;
    }
    bool Stunned=false;
    /** Lock heading on the tell; validate range, arc and cover again for each hit. */
    Intent decide(float dt,float range,float facing,bool clear){
        if(Id<4){
            // Think owns the timer on the four original rigs. Release their movement lock too.
            const bool before=Telegraph;
            const auto intent=Think(dt,range,facing,clear);
            if(!before && Telegraph)chooseLead();
            if(Delay<=0 || Telegraph)Stunned=false;
            return intent;
        }
        const auto p=profile();
        Delay=std::max(0.f,Delay-dt);
        if(Health<=0)return Intent::Rest;
        if(Delay>0)return Telegraph?Intent::Warn:Intent::Rest;
        Stunned=false;
        if(Telegraph){
            const bool hit=clear && range<=p.Reach && facing>p.Arc;
            Combo=hit && Ability==Gift::Double && !Combo;
            if(Combo)follow=true;
            Telegraph=Combo;Delay=Combo?.38f:p.Recovery;
            return hit?Intent::Bite:Intent::Rest;
        }
        if(!clear || range>p.Start)return Intent::Chase;
        chooseLead();Telegraph=true;Delay=p.Warning;return Intent::Warn;
    }
};
}
