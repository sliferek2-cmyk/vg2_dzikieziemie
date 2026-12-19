#include "SurvivalMineMotionModel.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace DzMineMotion;
/** Verify travelled-distance sampling and pause/reverse behavior. */
void PhaseTest() {
    assert(ClimbPhase(0)==0&&ClimbPhase(30)==.5&&ClimbPhase(60)==0);
    assert(ClimbPhase(90)==.5&&ClimbPhase(120)==0);
    assert(ClimbPhase(-15)==.75&&ClimbPhase(std::numeric_limits<double>::quiet_NaN())==0);
    for(int i=0;i<3000;++i)assert(ClimbPhase(i)>=0&&ClimbPhase(i)<1);
}
/** Sweep both ways, checking exact cable endpoints and expected angular travel. */
void WinchTest() {
    for(int direction:{1,-1})for(int i=0;i<=3000;++i){
        const double z=direction==1?i:3000-i;
        const auto p=Winch(z);
        assert(std::abs(p.CenterZ+p.Length/2-3615)<1e-8);
        assert(std::abs(p.CenterZ-p.Length/2-(z+265))<1e-8);
        assert(p.Length>=350&&p.Angle>=0&&p.Angle<360);
    }
    assert(Winch(-1).Length==3350&&Winch(4000).Length==350);
    assert(Winch(std::numeric_limits<double>::infinity()).Length==3350);
    assert(std::abs(Winch(45).Angle-180/3.14159265358979323846)<1e-8);
}
int main(){PhaseTest();WinchTest();std::cout<<"PASS: phase range, reversal, invalid input, 6002 rope endpoint/angle samples\n";}
