#include "SurvivalScabbard.h"
#include <cassert>
#include <iostream>
int main(){
    using namespace DzCarry;
    assert(blade(Item::WoodenSword)==0 && blade(Item::BattleAxe)<0 && blade(Item::StoneSpear)<0);
    for(int k=0;k<4;++k){
        auto& m=scabbard(k);
        assert(!m.vertices.empty());
        for(int i:m.indices)assert(i>=0 && i<int(m.vertices.size()));
        for(auto v:m.vertices)assert(DzForge::length(v.pos)<110);
    }
    for(int hz:{30,60,120}){
        State s;
        const double dt=1./hz;
        for(int i=0;i<hz*2;++i){
            s.tick(dt,true,true,false);
            if(s.slide()>0)assert(s.grip()==1);
            if(s.turn()>0)assert(s.slide()==1);
            if(s.shieldLift()>0)assert(s.shieldGrip()==1);
        }
        assert(s.turn()==1 && s.shieldLift()==1);
        for(int i=0;i<hz;++i)s.tick(dt,true,false,false);
        const double before=s.time;
        assert(before>0 && before<1.34);
        s.tick(dt,true,true,false);
        assert(s.time>before && s.time<=before+dt);
        for(int i=0;i<hz*2;++i)s.tick(dt,true,false,false);
        assert(!s.time && !s.grip() && !s.shieldGrip());
        for(int i=0;i<hz/10;++i)s.tick(dt,true,true,true);
        assert(s.turn()==1 && s.shieldLift()==1);
        s.tick(dt,false,false,false);assert(s.time==0);
    }
    std::cout<<"Carry, reverse, interruptions and scabbards OK\n";
}
