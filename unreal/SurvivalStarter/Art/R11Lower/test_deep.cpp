#include "SurvivalLadderModel.h"
#include "SurvivalMineLiftModel.h"
#include "SurvivalMineMotionModel.h"
#include <cassert>
#include <iostream>
/** Exhaustively walk both directions through 11 landings with held-key interlocks. */
void Ladder(double h) {
    DzLadder::State s;assert(s.Begin(0,h));
    const int n=int(h/600);
    assert(!s.Begin(n+1,h));assert(!s.Begin(0,4000));
    for(int dir:{1,-1})for(int k=1;k<=n;k++){
        int i=dir==1?k:n-k;
        assert(DzLadder::CanMount(150,0,i*600+5,true,true,h));
        for(int j=0;j<1000&&s.Pos!=i*600;j++){
            auto p=s.Advance(dir,.07);assert(s.Confirm(p,p));
        }
        assert(s.Pos==i*600);assert(s.Advance(dir,.1)==s.Pos);s.Advance(0,.1);
    }
    assert(s.Pos==0);
}
/** Round trip, gate interlocks, blocked movement and cable connection at both dock heights. */
void Lift(double h) {
    DzMineLift::State s;assert(s.Configure(h));assert(!s.Configure(4000));
    for(bool up:{true,false}){
        assert(s.Request(up));assert(!s.Configure(3000));
        s.Advance(.4,false);assert(s.Mode==DzMineLift::Phase::Closing);
        auto p=s.Advance(.7,true);assert(s.Confirm(s.Pos));assert(!s.TopOpen()&&!s.BottomOpen());
        for(int j=0;j<2000&&s.Mode!=DzMineLift::Phase::Docked;j++){
            p=s.Advance(.05,true);assert(s.Confirm(p));
            auto rope=DzMineMotion::Winch(s.Pos,h);
            assert(std::abs(rope.CenterZ+rope.Length/2-(h+615))<1e-8);
            assert(std::abs(rope.CenterZ-rope.Length/2-(s.Pos+265))<1e-8);
        }
        assert(up?s.TopOpen():s.BottomOpen());
    }
}
/** Verify both old and new shaft lengths with the same simulation. */
int main(){for(double h:{3000.,6000.}){Ladder(h);Lift(h);}std::cout<<"PASS 30/60m ladder and lift round trips, 11 docks, rope and gate interlock\n";}
