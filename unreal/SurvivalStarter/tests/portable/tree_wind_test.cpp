/** Run the actual scalar shader calculations with a minimal C++ vector adapter. */
#include "SurvivalTreeWind.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>

namespace WindTest {
using std::clamp;
using std::min;
using std::max;
using std::sin;
using std::sqrt;
struct float3 {
    float x,y,z;
    /** HLSL constructor. */
    float3(float X,float Y,float Z):x(X),y(Y),z(Z){}
    /** Uniform conversion from normalized coordinates to cm. */
    float3 operator*(float s) const {return {x*s,y*s,z*s};}
};
/** Euclidean length in cm. */
float length(float3 a){return sqrt(a.x*a.x+a.y*a.y+a.z*a.z);}
/** Clamp a shader factor. */
float saturate(float x){return clamp(x,0.f,1.f);}
/** HLSL cubic transition. */
float smoothstep(float a,float b,float v){
    const float x=saturate((v-a)/(b-a));
    return x*x*(3.f-2.f*x);
}
/** HLSL linear interpolation. */
float lerp(float a,float b,float x){return a+(b-a)*x;}
/** Evaluate the same source embedded in all four Unreal materials. */
float3 Offset(float Strength,float Radius,float3 Axis,float3 Vertex,float3 Root,float3 EyeDelta,float Seconds){
#include "../../Art/TreeWind.ush"
}
/** Execute the grass vertex expression with the same coordinate system as the pine. */
float3 Grass(float Strength,float Radius,float3 Axis,float3 Vertex,float3 Root,float3 EyeDelta,float Seconds){
#include "../../Art/MeadowWind.ush"
}
/** Check root lock, directional consistency, range fade and changing gusts. */
void GrassMotion(){
    const float3 zero(0,0,0),tip(0,0,36);
    assert(length(Grass(.1f,10000,tip,zero,zero,zero,0))==0);
    assert(length(Grass(.1f,5000,tip,tip,zero,{3400,0,0},0))==0);
    assert(length(Grass(.1f,10000,tip,tip,zero,{4800,0,0},0))==0);
    for(int i=0;i<1000;++i){
        const float t=i*.025f;
        const auto a=Grass(.105f,10000,tip,tip,zero,zero,t);
        assert(a.x>0 && a.x<8 && std::abs(.75f*a.x-a.y)<.0001f);
        assert(a.x>Grass(.105f,10000,tip,tip,zero,{4200,0,0},t).x);
        assert(a.x>Grass(.028f,10000,tip,tip,zero,zero,t).x);
    }
}
/** Exercise one vertical trunk at a given range and scale. */
float3 Sample(float z,float time,float distance=100.f,float scale=1.f,float radius=15000.f){
    return Offset(.105f,radius,{0,0,426*scale},{0,0,z*scale},{230,-530,0},{distance,0,0},time);
}
/** Check fixed base, exact two-link lengths and bounded target over many gusts. */
void Chain(){
    const float span=426*.82f, start=426-span;
    for(int i=0;i<1000;++i){
        const float t=i*.073f;
        const auto m=Sample(start+span*.5f,t), e=Sample(426,t);
        assert(length(Sample(0,t))==0 && length(Sample(68,t))==0);
        assert(std::abs(length({m.x,m.y,m.z+span*.5f})-span*.5f)<.001f);
        assert(std::abs(length({e.x-m.x,e.y-m.y,e.z-m.z+span*.5f})-span*.5f)<.001f);
        assert(e.x>0 && e.x<=.105f*span*.8f && e.z<=0);
        assert(std::abs(Sample(426,t,100,1.56f).x-1.56f*e.x)<.001f);
    }
}
/** Check shader guards, gust range, camera transition and low-quality motion. */
void Limits(){
    using namespace DzTreeWind;
    using SurvivalScenery::Effect;
    assert(Radius(0)==0 && Radius(1)==5000 && Radius(2)==10000 && Radius(3)==15000 && Radius(4)==15000);
    assert(Gust(Effect::Clear)<Gust(Effect::Snow) && Gust(Effect::Snow)<Gust(Effect::Rain) && Gust(Effect::Rain)<Gust(Effect::Wind));
    const float3 zero(0,0,0),tip(0,0,426);
    assert(length(Offset(.1f,5000,{426,0,0},tip,zero,zero,1))==0);
    assert(length(Offset(0,5000,tip,tip,zero,zero,1))==0);
    assert(length(Offset(.1f,5000,zero,tip,zero,zero,1))==0);
    assert(Sample(426,1,16000).x==Sample(426,1,100,1,0).x);
    assert(Sample(426,1,16000).x!=Sample(426,2,16000).x);
    assert(std::abs(Sample(426,1,14999).x-Sample(426,1,15001).x)<.001f);
    assert(Sample(426,1,100).z<0 && Sample(426,1,16000).z==0);
    assert(saturate(2)==1 && saturate(-1)==0 && smoothstep(0,1,.5f)==.5f && lerp(1,3,.5f)==2);
}
}
/** Portable regression entry point. */
int main(){
    WindTest::Chain();WindTest::Limits();WindTest::GrassMotion();
    std::cout<<"TreeWind OK: 1000 gust samples\n";
}
