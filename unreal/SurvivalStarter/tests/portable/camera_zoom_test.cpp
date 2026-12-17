#include "../../Source/SurvivalStarter/SurvivalCameraZoom.h"
#include <cassert>
#include <limits>
#include <iostream>
/** Exercises the exact portable camera helper used by the UE actor. */
int main()
{
    using namespace SurvivalCameraZoom;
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
