#include "SurvivalMelee.h"
#include <cassert>
#include <iostream>

namespace DuelTests {
using namespace DzCombat;
/** Every eligible weapon has valid costs, timing and contact rules. */
void Weapons(){
    int Count=0;
    for(int I=0;I<=int(Item::Gold);++I){
        const Item W=Item(I);
        const auto S=Stats(W);
        assert((S.Damage>0)==(SurvivalInventory::IsWeapon(W) || W==Item::StoneAxe));
        if(S.Damage>0){assert(S.Cost>0 && S.Recovery>0);++Count;}
    }
    assert(Count==10);
    assert(!DzMelee::damage(Item::StoneKnife,175,1,true));
    assert(DzMelee::damage(Item::StoneSpear,275,1,true));
    assert(!DzMelee::damage(Item::StoneSpear,275,1,false));
    assert(!DzMelee::damage(Item::WoodenSword,150,-1,true));
    assert(!DzMelee::damage(Item::HuntingBow,0,1,true));
}
/** Check grip direction, impact continuity, overshoot and recovery. */
void Slash(){
    const auto S=Stats(Item::WoodenSword);
    assert(BlendCut({},{1,2,3,4,5},-1).Roll==0 && BlendCut({},{1,2,3,4,5},2).Roll==5);
    assert(SwordArc(Phase::Idle,1).Side==0);
    const auto Right=SwordArc(Phase::Windup,S.Contact*.4f);
    const auto Mid=SwordArc(Phase::Windup,S.Contact);
    const auto Left=SwordArc(Phase::Recover,S.Recovery*.32f);
    assert(Right.Side>0 && Right.Roll>0 && Left.Side<Mid.Side && Left.Roll<0);
    assert(std::abs(Mid.Side-SwordArc(Phase::Recover,0).Side)<.001f);
    for(int I=1;I<=60;++I){
        const float T=I/60.f,Prev=(I-1)/60.f;
        assert(SwordArc(Phase::Windup,S.Contact*(.4f+.6f*T)).Side<=SwordArc(Phase::Windup,S.Contact*(.4f+.6f*Prev)).Side);
        assert(SwordArc(Phase::Recover,S.Recovery*.32f*T).Side<=SwordArc(Phase::Recover,S.Recovery*.32f*Prev).Side);
    }
    assert(SwordArc(Phase::Recover,S.Recovery).Side==0);
}
/** A click produces one contact, without allowing swap or cooldown exploits. */
void Swing(){
    Action A;float E=14;
    const auto W=Item::WoodenSword;
    assert(!A.Begin(Item::BattleAxe,E));
    assert(A.Begin(W,E) && E==0 && !A.Begin(W,E));
    assert(A.Step(.1f,W,false,false,E)==Event::None);
    assert(A.Step(.12f,W,false,false,E)==Event::Strike);
    E=100;
    assert(!A.Begin(W,E));
    assert(A.Step(1,W,false,false,E)==Event::None);
    assert(A.Begin(W,E));
    assert(A.Step(.3f,Item::StoneKnife,false,false,E)==Event::None);
}
/** Quick releases, missing ammunition and fatigue cannot produce free arrows. */
void Ranged(){
    assert(Ammunition(Item::HuntingBow)==Item::Branch && Ammunition(Item::Sling)==Item::Stone);
    assert(Ammunition(Item::StoneKnife)==Item::None && Drop(-980,.5)==-122.5);
    for(Item W:{Item::HuntingBow,Item::Sling}){
        Action A;float E=100;
        assert(A.Begin(W,E));
        assert(A.Step(.08f,W,false,true,E)==Event::None);
        assert(A.Begin(W,E));
        assert(A.Step(.6f,W,false,false,E)==Event::None && E==100);
        assert(A.Begin(W,E));
        E=0;
        assert(A.Step(1,W,false,true,E)==Event::None);
        E=100;
        assert(A.Begin(W,E));
        assert(A.Step(2,W,true,true,E)==Event::None && A.Power==1);
        assert(A.Step(.01f,W,false,true,E)==Event::Fire && E==100-Stats(W).Cost);
        assert(Speed(W,1)>Speed(W,.5f) && Impact(W,1)>Impact(W,.4f));
    }
}
/** Check direction, timing and stamina. */
void Guard(){
    float E=32;
    assert(Defend(-1,true,.1f,E)==22 && E==32);
    assert(Defend(1,false,.1f,E)==22 && E==32);
    assert(Defend(1,true,.2f,E)==0 && E==16);
    assert(Defend(1,true,.5f,E)==4 && E==0);
    assert(Defend(1,true,.1f,E)==22);
}
/** Cover and dodges prevent a warned attack. A heavy hit cancels it. */
void Evade(){
    for(int Escape=0;Escape<4;++Escape){
        Monster S;
        assert(S.Think(.1f,151,1,false)==Intent::Chase);
        assert(S.Think(.1f,151,1,true)==Intent::Warn);
        if(Escape==3) assert(!S.Hurt(35) && !S.Telegraph);
        assert(S.Think(.73f,Escape==0?250:151,Escape==1?0:1,Escape!=2)==Intent::Rest);
    }
}
/** Play a complete rules-level encounter at several frame rates. */
void Duel(int Fps){
    const float Dt=1.f/Fps;
    float E=100,Range=1250;
    Monster S;Action A;
    SurvivalInventory::Model Pack;
    assert(Pack.Add(Item::Branch,1)==1);
    float Travel=0,ArrowPower=0;
    assert(A.Begin(Item::HuntingBow,E));
    int Hits=0,Parries=0,Rewards=0;
    for(int Frame=0;Frame<12*Fps && S.Health>0;++Frame){
        const Item W=Hits?Item::WoodenSword:Item::HuntingBow;
        const auto Move=S.Think(Dt,Range,1,true);
        if(Move==Intent::Chase) Range-=Dt*265;
        if(Move==Intent::Bite){assert(Defend(1,true,.12f,E)==0);++Parries;}
        if(Parries && A.Mode==Phase::Idle) assert(A.Begin(W,E));
        const auto Result=A.Step(Dt,W,Frame<2*Fps,Pack.Count(Item::Branch)>0,E);
        if(Result==Event::Fire){
            assert(Pack.RemoveType(Ammunition(W),1));
            ArrowPower=A.Power;
        }
        if(ArrowPower>0){
            Travel+=Speed(W,ArrowPower)*Dt;
            if(Travel>=Range){++Hits;Rewards+=S.Hurt(Impact(W,ArrowPower));ArrowPower=0;}
        }
        if(Result==Event::Strike){
            const auto damage=DzMelee::damage(W,Range,1,true);
            if(damage>0){++Hits;Rewards+=S.Hurt(damage);}
        }
    }
    assert(S.Health==0 && Hits==3 && Parries==1 && Rewards==1);
    assert(Pack.Count(Item::Branch)==0 && Pack.Add(Item::Gold,Rewards)==1);
    assert(!S.Hurt(20) && S.Think(1,100,1,true)==Intent::Rest);
}
}
/** Replay a shot, shield block, kill, parry and expiration in display order. */
static void CheckFeedback(){
    using namespace DzCombat;
    using K=Feedback::Kind;
    Feedback F;
    F.Damage(K::Dealt,MaxSpiderHP,51,0);
    assert(F.Recent[0].Amount==54 && F.Recent[0].Opacity(0)==1);
    assert(F.Recent[0].Opacity(.9)>0 && F.Recent[0].Opacity(.9)<1 && F.Recent[0].Opacity(1.1)==0);
    F.Defense(4,2);F.Damage(K::Taken,100,96,2);
    assert(F.Recent[1].Type==K::Block && F.Recent[1].Amount==18 && F.Recent[0].Amount==4);
    F.Defense(22,3);F.Damage(K::Taken,96,96,3);
    assert(F.Recent[0].Start==2);
    F.Defense(0,4);
    assert(F.Recent[0].Type==K::Parry && F.Recent[0].Amount==22);
    Monster S;S.Health=24.6f;
    const float Before=S.Health;
    assert(S.Hurt(26));
    F.Damage(K::Dealt,Before,S.Health,5);
    assert(F.Recent[0].Amount==25);
    for(int I=1;I<=8;++I) F.Push(K::Dealt,I,6);
    assert(F.Recent[0].Amount==8 && F.Recent[5].Amount==3);
}
/** Replay selection, telegraphs, counterplay, lethal damage and reward guards. */
static void Roster(){
    using namespace DzCombat;
    Species Form=Species::Spider;
    Monster M;
    for(int I=0;I<int(Species::Count);++I){
        assert(int(Form)==I);
        const auto P=Traits(Form);
        M.Reset(Form);
        assert(M.Health==P.HP && !M.Telegraph && M.Delay==0);
        assert(M.Think(.1f,P.Start+50,1,true)==Intent::Chase);
        assert(M.Think(.1f,P.Start,1,true)==Intent::Warn);
        assert(M.Think(P.Warning*.5f,P.Start,1,true)==Intent::Warn);
        assert(M.Think(P.Warning,P.Start,1,true)==Intent::Bite);
        float Energy=100;
        const int Loss=Defend(1,true,.5f,Energy,Form);
        assert(Loss==P.Chip && Energy==100-P.GuardCost);
        Feedback F;F.Defense(Loss,0,P.Damage);
        assert(F.Recent[0].Amount==P.Damage-P.Chip);
        assert(Defend(1,true,.1f,Energy,Form)==0);
        assert(Defend(-1,true,.1f,Energy,Form)==P.Damage);
        assert(Drain(Form,P.Damage,30)==(Form==Species::Wraith?6:30));
        assert(Drain(Form,P.Chip,30)==30 && Drain(Form,P.Damage,0)==0);
        assert(M.Think(P.Recovery+.01f,P.Start,1,true)==Intent::Warn);
        assert(M.Think(P.Warning+.01f,P.Start,0,true)==Intent::Rest);
        assert(!M.Hurt(54));
        int Kills=0;
        for(int J=0;J<6;++J) Kills+=M.Hurt(26);
        assert(Kills==1 && M.Health==0);
        Form=Next(Form);
    }
    assert(Form==Species::Spider);
}
/** Portable combat regression entry point. */
int main(){
    using namespace DuelTests;
    Roster();CheckFeedback();Weapons();Slash();Swing();Ranged();Guard();Evade();
    for(int Fps:{20,60,144}) Duel(Fps);
    std::cout<<"Duel: 10 inventory weapons, guard, dodge and 3 encounter rates PASS\n";
}
