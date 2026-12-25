#include "SurvivalFinisher.h"
#include "SurvivalNight.h"
#include <cassert>
#include <cmath>

using namespace DzFinish;
using namespace DzSword;

/** Every input maps to the matching motion and opposite inputs cancel. */
void inputs(){
    Chain c;c.start();c.start();
    assert(select(true,false,false,false)==Cut::Left && direction(Cut::Left,c)==1);
    assert(select(false,true,false,false)==Cut::Right && direction(Cut::Right,c)==-1);
    assert(select(false,false,true,false)==Cut::Down && vertical(Cut::Down));
    assert(select(false,false,false,true)==Cut::Up && vertical(Cut::Up));
    assert(select(true,true,true,true)==Cut::Auto && direction(Cut::Auto,c)==-1);
    assert(!vertical(Cut::Left) && !vertical(Cut::Right));
    assert(pose(Cut::Left,c,Phase::Windup,.08f).Side>pose(Cut::Right,c,Phase::Windup,.08f).Side);
    assert(pose(Cut::Auto,c,Phase::Windup,.08f).Side==c.pose(Phase::Windup,.08f).Side);
    for(auto cut:{Cut::Up,Cut::Down}){
        float sign=cut==Cut::Down?1.f:-1.f;
        assert(elevation(cut,Phase::Windup,.08f)*sign>.9f);
        assert(elevation(cut,Phase::Recover,.12f)*sign<-.9f);
        assert(pose(cut,c,Phase::Windup,.08f).Pitch*sign>0);
        assert(pose(cut,c,Phase::Recover,.12f).Pitch*sign<0);
        assert(pose(cut,c,Phase::Idle,0).Forward==0);
    }
}
/** Cover, excessive range and late hits cannot execute a target. */
void boundaries(){
    Down d;Target p{180,0,0,true};
    assert(!d.begin(false,120) && !d.begin(true,151) && d.begin(true,150));
    assert(!d.begin(true,100) && !d.exposed() && d.weight()==1);
    d.tick(.70f);assert(d.exposed() && d.finish(Cut::Down,p));
    for(auto cut:{Cut::Up,Cut::Auto,Cut::Left,Cut::Right})assert(!d.finish(cut,p));
    assert(!d.finish(Cut::Down,{181,0,0,true}));
    assert(!d.finish(Cut::Down,{100,0,0,false}));
    assert(!d.finish(Cut::Down,{100,40,0,true}));
    Targets t{{{100,0,0,true},p,{50,80,0,true}}};
    assert(nearest(t)==0);t[0].visible=false;assert(nearest(t)==1);
    t[1].visible=false;assert(nearest(t)==-1);
    d.tick(1.46f);assert(!d.finish(Cut::Down,p) && d.weight()>.49f && d.weight()<.51f);
    d.tick(1);assert(d.weight()==0 && d.begin(true,100));
}
/** Three live hounds, one shield impact, a flank bite and a single lethal contact. */
void pack(){
    DzNight::Enemy enemies[3];for(auto& b:enemies)b.select(9);
    Targets t{{{90,116,0,true},{119,0,0,true},{90,-116,0,true}}};
    Bash shield;Down d;Action sword;float energy=100,hp=100;
    assert(shield.begin(energy));int kills=0;
    for(int k=47;k<130;k++){
        d.tick(.02f);
        if(shield.tick(.02f)){
            int slot=shield.pick(t);assert(slot==1 && d.begin(true,t[slot].forward));
        }
        if(k==96)assert(sword.Begin(Item::WoodenSword,energy));
        if(k==105)hp-=enemies[0].defend(1,false,0,energy);
        if(sword.Step(.02f,Item::WoodenSword,false,false,energy)==Event::Strike){
            int slot=nearest(t);assert(slot==1 && d.finish(Cut::Down,t[slot]));
            auto& target=enemies[slot];kills+=target.wound(2*target.Health,false);
        }
    }
    assert(kills==1 && hp==82 && energy==66);
    assert(enemies[0].Health==100 && enemies[1].Health==0 && enemies[2].Health==100);
}
/** Run isolated pose tests and a timed combat sequence. */
int main(){inputs();boundaries();pack();}
