#include "SurvivalHands.h"
#include <cassert>
#include <iostream>
int main(){
    using namespace DzCombat;
    using namespace DzWrist;
    for(auto w:{Item::WoodenSword,Item::BattleAxe,Item::StoneSpear,Item::StoneMace,Item::StoneKnife,Item::WarChain,Item::WoodenStaff}){
        auto kind=DzMelee::style(w);
        assert(melee(kind,0,1,0,1,false).pressure>melee(kind,0,0,0,1,false).pressure);
        for(int i=0;i<101;++i){
            auto m=DzMelee::motion(w,Phase::Windup,Stats(w).Contact*i*.01);
            auto p=melee(kind,m.load,m.hit,m.follow,1,false);
            for(int j=0;j<4;++j)assert(p.finger(j)>.88 && p.finger(j)<=1.);
            assert(std::abs(p.turn)<=19);
        }
    }
    for(int tier=-1;tier<3;++tier){
        DzHarness::Mesh ref;
        DzHands::build(ref,1,tier,0,DzHarness::colours[0]);
        for(int i=0;i<=162;++i){
            auto a=i<110?bow(Phase::Draw,.01*i,i/110.,.52):bow(Phase::Recover,.01*(i-110),1.,.52);
            assert(a.pull>=0 && a.pull<=34);
            if(i==110)assert(a.fingers.hook==1 && a.vibration==34);
            if(i==120)assert(a.fingers.hook==0 && a.back>4);
            if(i==162)assert(a.pull==0 && a.vibration==0 && a.back==0);
            DzHarness::Mesh m;
            DzHands::build(m,1,tier,0,DzHarness::colours[0],a.fingers);
            assert(m.indices==ref.indices);
            for(auto& v:m.vertices)assert(DzForge::length(v.pos)<13);
        }
    }
    std::cout<<"Wrist tests passed\n";
}
