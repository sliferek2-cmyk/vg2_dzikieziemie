#include "SurvivalMineLiftModel.h"
#include <cassert>
#include <iostream>
using namespace DzMineLift;
/** Emulate swept motion, including a blocked step. */
static void Step(State& s,double dt,bool clear=true,bool blocked=false){
    auto desired=s.Advance(dt,clear);
    if(s.Mode==Phase::Moving)assert(s.Confirm(blocked?s.Pos:desired));
}
/** Move until the requested floor is reached, with safe gate state on every step. */
static void Trip(State& s,bool top){
    assert(s.Request(top));
    for(int i=0;i<1000&&s.Mode!=Phase::Docked;i++){
        Step(s,.05);
        if(s.Mode!=Phase::Docked)assert(!s.BottomOpen()&&!s.TopOpen());
    }
    assert(top?s.TopOpen():s.BottomOpen());
}
int main(){
    State s;assert(s.BottomOpen()&&!s.TopOpen());assert(!s.Request(false));
    assert(s.Request(true));assert(!s.Request(false));Step(s,.3);Step(s,.3,false);assert(s.Mode==Phase::Closing&&s.Pos==0);
    Step(s,.6);assert(s.Mode==Phase::Moving);Step(s,1,true,true);assert(s.Pos==0&&!s.TopOpen());
    Step(s,1);assert(s.Pos==150);assert(!s.Confirm(29999));Step(s,-1);assert(s.Pos==150);
    for(int i=0;i<500&&s.Mode!=Phase::Docked;i++)Step(s,.05);
    assert(s.TopOpen()&&s.Pos==3000);Trip(s,false);Trip(s,true);Trip(s,false);
    State a,b;assert(a.Request(true)&&b.Request(true));for(int i=0;i<100;i++)Step(a,.1);for(int i=0;i<200;i++)Step(b,.05);
    assert(std::abs(a.Pos-b.Pos)<1e-6);
    State c;assert(c.Request(true));Step(c,.6);Step(c,100);assert(c.TopOpen());
    std::cout<<"PASS: initial, invalid request, obstruction, gate interlocks, overshoot, round trips, frame partition\n";
}
