#include "SurvivalEvasion.h"
#include "SurvivalSwordSweep.h"
#include "SurvivalNight.h"
#include <cassert>
#include <cmath>

/** Check cost, normalized time, lockout and total travel across frame rates. */
void movement(bool roll,int fps){
    DzEvade::Motion m;
    float energy=roll?24.f:13.f;
    assert(!m.begin(roll,energy));
    energy=60;
    assert(m.begin(roll,energy) && m.phase()==0 && !m.avoids());
    assert(!m.begin(!roll,energy) && energy==(roll?35:46));
    float distance=0;
    assert(m.advance(-1)==0);
    for(int i=0;i<fps;i++)distance+=m.advance(1.f/fps);
    assert(std::abs(distance-(roll?190:95))<.002f);
    assert(m.phase()==1 && !m.avoids() && m.remaining==0);
    assert(m.begin(!roll,energy));
}
/** Verify startup, exposed landing and shared cooldown independently of travel. */
void timing(bool roll){
    for(float t:{.01f,.04f,.10f,.19f,.20f,.39f,.40f,.60f}){
        float energy=100;
        DzEvade::Motion m;assert(m.begin(roll,energy));m.advance(t);
        assert(m.avoids()==(roll?(t>=.10f&&t<.40f):(t>=.04f&&t<.20f)));
    }
    DzEvade::Motion m;float energy=100;
    assert(m.begin(roll,energy));m.advance(roll?.65f:.35f);
    assert(!m.begin(!roll,energy));
    m.advance(.23f);assert(m.begin(!roll,energy));
}
/** Replay the recorded attack ticks against three hounds and resolve two sweeps. */
void encounter(){
    DzNight::Enemy pack[3];for(auto& e:pack)e.select(9);
    DzEvade::Motion m;DzSword::Sweep sweep;DzCombat::Action attack;
    DzSword::Targets targets{{{90,110,0,true},{147,0,0,true},{90,-110,0,true}}};
    float energy=100,hp=100,y=0;
    int hits=0,avoided=0;
    for(int k=0;k<210;k++){
        if(k==58 || k==104)assert(m.begin(k==104,energy));
        y+=m.advance(.02f)*(m.roll?-1:1);
        if(k==63 || k==114 || k==169){
            if(m.avoids())++avoided;
            else{
                int loss=pack[1].defend(1,false,0,energy);
                hp-=loss;pack[1].contact(loss,energy);
            }
        }
        if(k==145 || k==178){
            assert(!m.remaining && attack.Begin(DzCombat::Item::WoodenSword,energy));
            sweep.begin();
        }
        attack.Step(.02f,DzCombat::Item::WoodenSword,false,false,energy);
        auto contacts=sweep.step(attack,targets);
        for(int i=0;i<contacts.count;i++){
            auto& e=pack[contacts.list[i].slot];e.wound(e.swordDamage(),false);++hits;
        }
    }
    assert(avoided==2 && hits==6 && hp==82 && energy==33 && std::abs(y+95)<.01f);
    assert(pack[0].Health==48 && pack[1].Health==57 && pack[2].Health==48);
}
/** Execute the motion tests and three-enemy replay. */
int main(){
    for(bool roll:{true,false}){
        timing(roll);
        for(int fps:{1,4,30,50,60,144,240})movement(roll,fps);
    }
    encounter();
}
