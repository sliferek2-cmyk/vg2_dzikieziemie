#include "SurvivalShieldGuard.h"
#include "SurvivalFootwork.h"
#include <cassert>
int main(){
    using namespace DzCombat;
    for(auto form:{Species::Spider,Species::Hound,Species::Warden,Species::Wraith}){
        const auto p=Traits(form);
        for(float fps:{30.f,60.f,144.f}){
            const float dt=1.f/fps;
            DzShield::Guard g;
            float stamina=100;
            g.update(true,true,dt);
            assert(g.defend(-1,p,stamina)==p.Damage && stamina==100);
            assert(g.defend(.49f,p,stamina)==p.Damage && stamina==100);
            assert(g.defend(.5f,p,stamina)==0 && stamina==100-p.GuardCost);
            assert(g.defend(1,p,stamina)==p.Chip && stamina==100-2*p.GuardCost);
            g.update(false,true,dt);g.update(true,true,dt);
            assert(!g.armed && g.held);
            g.update(false,true,.5f);g.update(true,true,dt);
            assert(g.armed);
            g.update(true,true,.24f);
            assert(!g.armed && g.defend(1,p,stamina)==p.Chip);
            stamina=p.GuardCost-1;
            assert(g.defend(1,p,stamina)==p.Damage && !g.held && stamina==p.GuardCost-1);
            g.update(true,true,.60f);assert(!g.held);
            g.update(true,true,.06f);assert(g.held && !g.armed);
            Action a;stamina=100;assert(a.Begin(Item::WoodenSword,stamina));
            g.update(true,DzFoot::canBreak(a),dt);assert(!g.held);
            a.Mode=Phase::Recover;a.Time=Stats(a.Equipped).Recovery*.56f;
            g.update(true,DzFoot::canBreak(a),dt);assert(g.held && !g.armed);
            g.update(false,true,dt);assert(!g.held);
        }
    }
}
