#include "SurvivalBladeGuard.h"
#include "SurvivalNight.h"
#include <cassert>
using namespace DzBlade;

/** Verify bearing boundaries and the player's four wrist poses. */
void sectors(){
    assert(incoming(.49f,.87f,true)==Cut::Auto);
    assert(incoming(-1,0,false)==Cut::Auto);
    assert(incoming(.5f,.86f,false)==Cut::Right);
    assert(incoming(.5f,-.86f,true)==Cut::Left);
    assert(incoming(1,0,true)==Cut::Up && incoming(1,0,false)==Cut::Down);
    Guard g;auto neutral=g.pose();
    g.update(true,Cut::Left,.02f);assert(g.pose().Side<neutral.Side);
    g.update(true,Cut::Right,.02f);assert(g.pose().Side>neutral.Side);
    g.update(true,Cut::Up,.02f);assert(g.pose().Up>neutral.Up);
    g.update(true,Cut::Down,.02f);assert(g.pose().Up<neutral.Up);
}
/** Check late, early, mismatched and exhausted defences on every creature. */
void roster(){
    for(int id=0;id<DzNight::Count;id++){
        DzNight::Enemy e;e.select(id);auto p=e.profile();
        for(Cut side:{Cut::Up,Cut::Down,Cut::Left,Cut::Right}){
            Guard g;float energy=100;
            assert(g.defend(side,p,energy)==p.Damage);
            g.update(true,side,.18f);
            assert(g.defend(side,p,energy)==0 && energy==96-p.GuardCost);
            int chip=g.defend(side,p,energy);assert(chip>0 && chip<p.Damage);
            g.update(false,Cut::Auto,.01f);g.update(true,side,.01f);
            assert(g.defend(side,p,energy)==chip);
            g.update(false,Cut::Auto,.4f);g.update(true,side,.19f);energy=100;
            assert(g.defend(side,p,energy)==chip);
            g={};g.update(true,side,.02f);energy=100;
            assert(g.defend(side==Cut::Left?Cut::Right:Cut::Left,p,energy)==p.Damage && energy==100);
            assert(g.defend(Cut::Auto,p,energy)==p.Damage);
            g={};g.update(true,side,.02f);energy=p.GuardCost+3;
            assert(g.defend(side,p,energy)==p.Damage && energy==p.GuardCost+3);
        }
    }
}
/** Replay the five pack contacts, including the counter bonus. */
void pack(){
    DzNight::Enemy h[3];for(auto& e:h)e.select(9);
    Guard g;float hp=100,energy=100;
    const Cut sectors[]={Cut::Right,Cut::Left,Cut::Up,Cut::Right,Cut::Left};
    const Cut choices[]={Cut::Right,Cut::Auto,Cut::Up,Cut::Left,Cut::Left};
    const int slots[]={0,2,1,0,2},losses[]={0,6,0,18,0};
    for(int i=0;i<5;i++){
        g.update(false,Cut::Auto,.6f);g.update(true,choices[i],i==1?.36f:.14f);
        auto& e=h[slots[i]];
        int loss=g.defend(sectors[i],e.profile(),energy);assert(loss==losses[i]);
        e.recordDefense(loss);e.contact(loss,energy);hp-=loss;
        assert(e.swordDamage()==(loss==0?39:26));
        assert(e.swordDamage()==26);
    }
    assert(hp==76 && energy==40);
}
/** Run guard, profile and encounter regressions. */
int main(){sectors();roster();pack();}
