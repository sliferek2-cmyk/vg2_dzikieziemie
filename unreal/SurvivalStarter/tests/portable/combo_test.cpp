#include "SurvivalSwordSweep.h"
#include <cassert>
#include <cmath>
using namespace DzSword;

/** Confirm alternating wrist motion, finisher strength, timeout and restart. */
void sequence(){
    Chain c;c.start();
    assert(c.sign()==1 && c.damage(26)==26);
    auto a=c.pose(Phase::Windup,.08f);
    c.tick(.7f);c.start();
    auto b=c.pose(Phase::Windup,.08f);
    assert(c.sign()==-1 && c.damage(26)==26 && b.Side<a.Side && b.Roll==-a.Roll);
    c.start();
    assert(c.sign()==1 && c.damage(26)==39 && c.pose(Phase::Windup,.08f).Up>a.Up);
    assert(c.pose(Phase::Recover,.12f).Up<SwordArc(Phase::Recover,.12f).Up);
    c.start();assert(c.stage==1);
    c.tick(1.1f);c.start();assert(c.stage==1);
}
/** Test payment, shield extension, range, cover, angle and cooldown. */
void shield(){
    Bash b;float stamina=19;
    assert(!b.begin(stamina));stamina=70;
    assert(b.begin(stamina) && stamina==50 && !b.begin(stamina));
    assert(!b.tick(.08f) && b.lift()==.5f);
    assert(b.tick(.08f) && b.lift()==1);
    assert(!b.tick(.4f) && !b.active && !b.begin(stamina));
    assert(!b.tick(1.2f) && b.begin(stamina) && b.tick(2.f) && !b.tick(.1f));
    Targets t{{{165,0,0,true},{90,90,0,true},{110,20,0,true}}};
    assert(b.pick(t)==2);t[2].visible=false;assert(b.pick(t)==0);
    t[0].forward=166;assert(b.pick(t)==-1);
    t[0].forward=-100;assert(b.pick(t)==-1);
    for(int fps:{1,4,30,60,240}){
        b.pushTime=.32f;float d=0;
        for(int i=0;i<fps;i++)d+=b.push(1.f/fps);
        assert(std::abs(d-135)<.002f);
    }
}
/** Replay the shield opening and validate ordered contacts across three swings. */
void replay(){
    Bash bash;Chain chain;Sweep sweep;Action action;
    Targets t{{{90,118,0,true},{140,0,0,true},{90,-118,0,true}}};
    float stamina=100;
    int order[]={0,2,2,0,0,1,2},count=0,dmg[3]={};
    for(int k=0;k<185;k++){
        chain.tick(.02f);
        if(k==47)assert(bash.begin(stamina));
        t[1].forward+=bash.push(.02f);
        if(bash.tick(.02f)){
            assert(bash.pick(t)==1);
            bash.pushTime=.32f;
        }
        if(k>118)t[1].forward=std::max(140.f,t[1].forward-5);
        if(k==73 || k==106 || k==139){
            assert(!bash.active && action.Begin(Item::WoodenSword,stamina));
            chain.start();sweep.begin(chain.sign());
        }
        action.Step(.02f,Item::WoodenSword,false,false,stamina);
        auto hits=sweep.step(action,t);
        for(int i=0;i<hits.count;i++){
            int slot=hits.list[i].slot;
            assert(count<7 && order[count]==slot);
            assert(slot==1 || (hits.list[i].angle>0)==(slot==0));
            ++count;dmg[slot]+=int(chain.damage(26));
        }
    }
    assert(count==7 && dmg[0]==91 && dmg[1]==39 && dmg[2]==91 && stamina==38);
}
/** Run isolated and encounter-level checks. */
int main(){sequence();shield();replay();}
