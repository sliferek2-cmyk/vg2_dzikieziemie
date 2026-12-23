#include "SurvivalNight.h"
#include "SurvivalSwordSweep.h"
#include <cassert>

/** Verify guard timing, resource failure and resets across the roster. */
void defense(){
    for(int id=0;id<DzNight::Count;id++){
        DzNight::Enemy e;e.select(id);
        float energy=100;
        e.recordDefense(e.defend(1,true,.24f,energy));
        assert(e.swordDamage()==26);
        energy=0;
        e.recordDefense(e.defend(1,true,.1f,energy));
        assert(e.swordDamage()==26);
        energy=100;
        e.recordDefense(e.defend(1,true,.23f,energy));
        assert(e.RiposteTime>0);
        e.pulse(1.2f);
        assert(e.swordDamage()==26);
        e.recordDefense(0);e.select(id);
        assert(e.RiposteTime==0);
    }
}
/** Block one hound and swing through three, checking expiry, cover and consumption. */
void duel(bool cover){
    DzNight::Enemy pack[3];
    for(auto& e:pack)e.select(9);
    auto& e=pack[1];
    float energy=100;
    const int loss=e.defend(1,true,.12f,energy);
    e.recordDefense(loss);e.contact(loss,energy);
    assert(loss==0 && e.Stunned);
    DzSword::Targets targets{{{120,80,0,true},{145,0,0,!cover},{120,-80,0,true}}};
    DzCombat::Action action;DzSword::Sweep swing;
    assert(action.Begin(DzCombat::Item::WoodenSword,energy));swing.begin();
    for(int frame=0;frame<30;frame++){
        action.Step(.02f,DzCombat::Item::WoodenSword,false,false,energy);
        auto hits=swing.step(action,targets);
        for(int i=0;i<hits.count;i++){
            auto& target=pack[hits.list[i].slot];
            target.wound(target.swordDamage(),false);
        }
        for(auto& target:pack)target.pulse(.02f);
    }
    assert(pack[0].Health==74 && pack[2].Health==74);
    assert(e.Health==(cover?100:61));
    assert(e.swordDamage()==(cover?39:26));
    assert(e.swordDamage()==26);
}
/** Run both pack arrangements and the roster boundary tests. */
int main(){defense();duel(false);duel(true);}
