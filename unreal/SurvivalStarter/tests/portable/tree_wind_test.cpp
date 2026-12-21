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
using std::abs;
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
float3 Grass(float Strength,float Radius,float3 Axis,float3 Vertex,float3 Root,float3 EyeDelta,float Seconds,
    float3 Track0={0,0,-10000000},
    float3 Track1={0,0,-10000000},
    float3 Track2={0,0,-10000000},
    float3 Track3={0,0,-10000000},
    float3 Track4={0,0,-10000000},
    float3 Track5={0,0,-10000000},
    float3 Track6={0,0,-10000000},
    float3 Track7={0,0,-10000000}){
#include "../../Art/MeadowWind.ush"
}
/** Check root lock, directional consistency, range fade and changing gusts. */
void GrassMotion(){
    const float3 zero(0,0,0),tip(0,0,36);
    assert(length(Grass(.1f,10000,tip,zero,zero,zero,0))==0);
    for(int q=0;q<5;++q){
        const int radius=DzTreeWind::GrassRadius(q),stop=DzTreeWind::GrassCull(q)-500;
        assert(radius==(q==0?2500:q==1?5000:q==2?10000:15000));
        assert(stop==std::min(15000,radius*3/2));
        assert(Grass(.1f,radius,tip,tip,zero,{float(stop),0,0},1).x==0);
        assert(Grass(.1f,radius,tip,tip,zero,{float(stop-100),0,0},1).x>0);
    }
    const float3 foot(-10,0,90),none(0,0,-10000000);
    const auto full=Grass(.105f,10000,tip,tip,zero,zero,1,foot);
    const auto residual=Grass(.105f,10000,tip,tip,zero,zero,1,none,none,foot);
    const auto clear=Grass(.105f,10000,tip,tip,zero,zero,1);
    assert(full.x>residual.x && residual.x>clear.x && full.x<=36*.8191f);
    assert(std::abs(length({full.x,full.y,36+full.z})-36)<.001f);
    assert(Grass(.105f,10000,tip,tip,zero,zero,1,none,foot).x==full.x);
    assert(Grass(.105f,10000,tip,tip,zero,zero,1,{0,0,250}).x==clear.x);
    assert(Grass(.105f,10000,tip,tip,zero,{1000,0,0},1,foot).x==clear.x);
    assert(Grass(.105f,10000,tip,tip,zero,{10000,0,0},1).x>0);
    for(int i=0;i<1000;++i){
        const float t=i*.025f;
        const auto a=Grass(.105f,10000,tip,tip,zero,zero,t);
        assert(a.x>0 && a.x<8 && std::abs(.75f*a.x-a.y)<.0001f);
        assert(a.x>Grass(.105f,10000,tip,tip,zero,{14900,0,0},t).x);
        assert(a.x>Grass(.028f,10000,tip,tip,zero,zero,t).x);
    }
}
/** Replay a footstep through the same history and shader as the game. */
void TrailReplay(){
    const float3 none(0,0,-10000000),tip(0,0,36),root(0,0,0),foot(-10,0,90);
    float3 h[8]={none,none,none,none,none,none,none,none};
    for(int actor=0;actor<2;++actor){
        float previous=36;
        for(int i=0;i<5;++i){
            DzTreeWind::AdvanceTrail(h,i==0 && actor==0?foot:none,i==0 && actor==1?foot:none);
            const auto v=Grass(.028f,10000,tip,tip,root,root,1,h[0],h[1],h[2],h[3],h[4],h[5],h[6],h[7]);
            assert(v.x<previous);
            previous=v.x;
        }
        assert(previous==Grass(.028f,10000,tip,tip,root,root,1).x);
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
    WindTest::Chain();WindTest::Limits();WindTest::GrassMotion();WindTest::TrailReplay();
    std::cout<<"TreeWind OK: 1000 gust samples\n";
}
