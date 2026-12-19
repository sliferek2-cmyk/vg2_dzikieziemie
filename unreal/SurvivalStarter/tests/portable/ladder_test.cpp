#include "SurvivalLadderModel.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace DzLadder;

/** Check dock bounds, entry zones and standing requirement. */
void TestEntry() {
    for(int i=0;i<6;++i) {
        assert(Dock(i*Spacing)==i);
        assert(CanMount(150,0,i*Spacing+FootGap,true,true));
    }
    assert(Dock(300)==-1 && Dock(-100)==-1 && Dock(3100)==-1);
    assert(!CanMount(0,0,5,true,true) && !CanMount(200,0,5,true,true));
    assert(!CanMount(150,21,5,true,true) && !CanMount(150,0,5,false,true));
    assert(!CanMount(150,0,5,true,false) && !CanMount(150,0,200,true,true));
    assert(!CanMount(std::numeric_limits<double>::quiet_NaN(),0,5,true,true));
}
/** Move to one floor using a simulated clear sweep, then test held input interlock. */
void Floor(State& s,int target,int dir,double dt) {
    for(int i=0;i<2000&&s.Pos!=target*Spacing;++i) {
        const double desired=s.Advance(dir,dt);assert(s.Confirm(desired,desired));
    }
    assert(s.Pos==target*Spacing);
    for(int i=0;i<10;++i)assert(s.Advance(dir,dt)==s.Pos);
    assert(s.Advance(0,dt)==s.Pos);
}
/** Full 30-m ascent and descent at variable simulated frame rates. */
void RoundTrip(double dt) {
    State s;assert(s.Begin(0));
    for(int i=1;i<=5;++i)Floor(s,i,1,dt);
    for(int i=4;i>=0;--i)Floor(s,i,-1,dt);
    assert(s.Advance(-1,dt)==0);
}
/** Test state validation, partially blocked sweeps, immediate reversal and pause. */
void Obstruction() {
    State s;assert(!s.Begin(-1)&&!s.Begin(6));assert(s.Begin(2));
    double next=s.Advance(1,.1);assert(next==1211);
    assert(s.Confirm(next,1200));assert(s.Pos==1200);
    assert(s.Confirm(next,1204));assert(s.Pos==1204);
    assert(!s.Confirm(next,1212));assert(!s.Confirm(next,1199));
    assert(s.Advance(0,.1)==1204);assert(s.Advance(-1,.1)==1200);
    assert(s.Advance(1,-.1)==1204);
    assert(s.Advance(std::numeric_limits<double>::quiet_NaN(),.1)==1204);
    assert(s.Begin(5)&&s.Advance(1,.1)==Height);
}
int main() {
    TestEntry();Obstruction();RoundTrip(.016);RoundTrip(.031);RoundTrip(.1);
    std::cout<<"PASS: 6 docks, entry rejection, obstruction, partial sweep, reverse, pause, 3 complete 30m round trips\n";
}
