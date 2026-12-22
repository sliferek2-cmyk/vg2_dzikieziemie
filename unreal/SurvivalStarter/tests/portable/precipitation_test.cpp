#include "../../Source/SurvivalStarter/SurvivalSceneryModel.h"
#include <cassert>
#include <iostream>

using namespace SurvivalScenery;

/** Verify the size ramp and strict bounds at the camera and far from it. */
static void CheckSize(){
    assert(ParticleSize(-1,Effect::Snow,200).X==0.);
    assert(ParticleSize(ParticleCount,Effect::Rain,200).X==0.);
    assert(ParticleSize(1,Effect::Snow,NAN).X==0.);
    assert(ParticleSize(1,Effect::Clear,500).X==0.);
    double smallest=10.,largest=0.;
    for(int i=0;i<ParticleCount;++i){
        const auto snow=ParticleSize(i,Effect::Snow,250);
        const auto rain=ParticleSize(i,Effect::Rain,250);
        const auto wind=ParticleSize(i,Effect::Wind,250);
        assert(snow.X==snow.Y && snow.X>1.5 && snow.X<4.1);
        assert(rain.Y>15*rain.X && wind.X>5*wind.Y);
        assert(ParticleSize(i,Effect::Snow,52).X==0.);
        assert(ParticleSize(i,Effect::Snow,92).X<snow.X);
        assert(ParticleSize(i,Effect::Snow,145).X==snow.X);
        if(snow.X<smallest) smallest=snow.X;
        if(snow.X>largest) largest=snow.X;
    }
    assert(largest>smallest*2.);
}

/** Recover downward speed despite wraparound and check that snow drifts laterally. */
static void CheckMotion(){
    double lowest=800.,highest=0.;
    for(int i=0;i<ParticleCount;++i){
        auto fall=[i](Effect mode){
            double dz=Particle(i,2.,mode).Z-Particle(i,2.1,mode).Z;
            return (dz<0?dz+800.:dz)*10.;
        };
        const double snow=fall(Effect::Snow);
        assert(snow>70. && snow<150. && fall(Effect::Rain)>6.*snow);
        if(snow<lowest) lowest=snow;
        if(snow>highest) highest=snow;
        assert(Particle(i,0.,Effect::Snow).Y!=Particle(i,.4,Effect::Snow).Y);
    }
    assert(highest>lowest*1.6);
}

int main(){
    CheckSize();
    CheckMotion();
    std::cout<<"PASS 720 weather particles, near-plane sizes, drift, velocity and wrapping\n";
}
