#include "../../Source/SurvivalStarter/SurvivalCameraZoom.h"
#include <cassert>
#include <limits>
#include <iostream>
/** Exercises the exact portable camera helper used by the UE actor. */
int main()
{
    using namespace SurvivalCameraZoom;
    assert(EyeZoom(90,1)==85 && EyeZoom(85,-1)==90);
    assert(EyeZoom(90,20)==65 && EyeZoom(90,-20)==105);
    assert(EyeZoom(83,std::numeric_limits<float>::infinity())==83);
    assert(EyeZoom(std::numeric_limits<float>::quiet_NaN(),0)==DefaultFov);
    assert(DoorTarget(340,0)==62 && DoorTarget(340,500)==340);
    assert(DoorAdvance(340,340,0,0)==340);
    float arm=340;
    for(int x=-500;x<=500;x+=5) {
        const float next=DoorAdvance(arm,340,float(std::abs(x)),1.f/60);
        assert(std::abs(next-arm)<20 && next>=62 && next<=340);
        if(x==0) assert(next<70);
        arm=next;
    }
    assert(arm>330);
    assert(ClampDistance(0.f)==MinDistance);
    assert(ClampDistance(1000.f)==MaxDistance);
    assert(ClampDistance(std::numeric_limits<float>::quiet_NaN())==DefaultDistance);
    assert(ApplyWheel(DefaultDistance,1.f)==280.f);
    assert(ApplyWheel(DefaultDistance,-1.f)==400.f);
    assert(ApplyWheel(DefaultDistance,100.f)==MinDistance);
    assert(ApplyWheel(DefaultDistance,-100.f)==MaxDistance);
    assert(ApplyWheel(DefaultDistance,0.f)==DefaultDistance);
    assert(ApplyWheel(DefaultDistance,std::numeric_limits<float>::infinity())==DefaultDistance);
    float target=ApplyWheel(DefaultDistance,-1.f), current=Advance(DefaultDistance,target,0.016f);
    assert(current>DefaultDistance && current<target);
    assert(Advance(current,target,0.f)==current);
    assert(Advance(current,target,-1.f)==current);
    assert(Advance(current,target,std::numeric_limits<float>::quiet_NaN())==current);
    assert(std::abs(Advance(current,target,0.016f)-Advance(DefaultDistance,target,0.032f))<0.001f);
    for(int i=0;i<120;++i) current=Advance(current,target,0.016f);
    assert(std::abs(current-target)<0.1f);
    target=ApplyWheel(target,3.f);
    assert(Advance(current,target,0.016f)<current);
    std::cout << "16 assertions passed\n";
}
