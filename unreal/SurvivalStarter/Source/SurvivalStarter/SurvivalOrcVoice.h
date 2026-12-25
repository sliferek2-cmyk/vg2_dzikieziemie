#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

/** Original source-filter synthesis shared by the UE audio component and frame-locked recording. */
namespace DzVoice {
constexpr int Rate=48000,PerFrame=Rate/25;
constexpr float Tau=6.28318530718f;
enum class Call {Silent,Roar,Pain,Death};
struct Profile {float pitch,throat,rough,air;};
constexpr Profile Voices[]={{87,1.14f,.34f,.23f},{53,.80f,.76f,.38f},{68,.98f,.54f,.56f}};
/** Envelope used both by the mouth rig and the voiced excitation. */
inline float ramp(float x){
    x=std::clamp(x,0.f,1.f);
    return x*x*(3-2*x);
}
/** Limit phrase length to the facial action and death follow-through. */
inline float duration(Call call,int rank){
    if(call==Call::Death)return 1.28f;
    if(call==Call::Pain)return .61f;
    return call==Call::Roar?.67f+.06f*rank:0.f;
}
/** Matching attacks, double-pulsed dying breath, and an interrupted exhalation. */
inline float envelope(Call call,float t,int rank){
    const float end=duration(call,rank);
    if(t<0 || t>=end)return 0;
    if(call==Call::Pain)return ramp((t+.03f)/.095f)*ramp((end-t)/.46f);
    if(call==Call::Death)return ramp((t+.02f)/.105f)*ramp((end-t)/1.08f)*
        (.95f-.48f*std::exp(-85.f*(t-.49f)*(t-.49f)));
    return ramp(t/.16f)*ramp((end-t)/.29f)*(.89f+.11f*std::sin(t*24+rank));
}
/** Damped resonator tuned to one throat or mouth formant. */
struct Resonance {
    float a,b,g,y=0,z=0;
    /** Compute the pole pair once for the band's centre frequency and width. */
    Resonance(float hz,float width){
        const float radius=std::exp(-.5f*Tau*width/Rate);
        a=2*radius*std::cos(Tau*hz/Rate);b=radius*radius;
        g=2*(1-radius)*std::sin(Tau*hz/Rate);
    }
    /** Advance by one sample. */
    float filter(float x){
        const float out=g*x+a*y-b*z;
        z=y;y=out;return out;
    }
};
/** Generate a bounded mono PCM phrase. Variant seed changes breath, onset and pitch drift. */
inline std::vector<int16_t> speak(Call call,int rank,uint32_t seed,float force){
    if(call==Call::Silent || rank<0 || rank>2)return {};
    const auto v=Voices[rank];
    const bool dying=call==Call::Death,hurt=call==Call::Pain;
    const float span=duration(call,rank);
    const float pitch=v.pitch*(.96f+.013f*float(seed%7));
    Resonance chest(v.throat*152,83),low(v.throat*(hurt?645.f:470.f),146),
        high(v.throat*(dying?920.f:1150.f),236),air(v.throat*2270,750);
    std::vector<int16_t> pcm(size_t(Rate*span+.5f));
    float phase=0,jitter=0,rumble=0;
    for(size_t i=0;i<pcm.size();i++){
        const float t=float(i)/Rate,u=t/span;
        seed=1664525u*seed+1013904223u;
        const float noise=float(seed>>8)/8388608.f-1.f;
        jitter+=.004f*(noise-jitter);
        rumble+=.08f*(noise-rumble);
        const float shape=dying?1.39f-.93f*u:hurt?1.71f-.80f*u:1+.45f*std::sin(4.5f*u);
        phase+=Tau*pitch*(shape+.065f*std::sin(43*t)+jitter*1.35f)/Rate;
        const float fold=std::sin(phase)+v.rough*std::sin(.5f*phase)+.24f*std::sin(1.47f*phase);
        const float turbulence=v.air*(dying?.65f+1.9f*u:.75f);
        const float source=std::tanh(3.7f*fold+rumble*3.f+noise*turbulence);
        const float voiced=chest.filter(source)*.52f+low.filter(source)*1.02f+high.filter(source)*.86f;
        const float hiss=air.filter(noise)*turbulence;
        const float gain=envelope(call,t,rank)*ramp(t/.009f)*std::clamp(force,.2f,1.f);
        pcm[i]=int16_t(27500*gain*std::tanh((dying?1-.62f*u:1.f)*voiced+hiss));
    }
    return pcm;
}
/** Damped metal overtones or a short leather thump, followed by loose hardware on fracture. */
inline std::vector<int16_t> impact(int material,bool broken){
    const float hz=material==0?763.f:material==1?124.f:491.f;
    std::vector<int16_t> pcm(broken?Rate/2:Rate/4);
    uint32_t seed=79;
    for(size_t i=0;i<pcm.size();i++){
        const float t=float(i)/Rate;
        seed=1664525u*seed+1013904223u;
        const float noise=float(seed>>8)/8388608.f-1.f;
        float value=std::exp(-62*t)*(noise+.64f*std::sin(Tau*126*t));
        value+=std::exp(-(material==1?37.f:17.f)*t)*(.52f*std::sin(Tau*hz*t)+.33f*std::sin(Tau*hz*2.71f*t));
        if(broken)for(float delay:{.048f,.126f,.207f,.276f}){
            const float u=t-delay;
            if(u>0)value+=.56f*std::exp(-27*u)*(noise+.55f*std::sin(Tau*(1642-2380*delay)*u));
        }
        pcm[i]=int16_t(19100*std::tanh(value)*ramp(t/.0012f));
    }
    return pcm;
}
/** Deterministic recording of the very buffers submitted to UE, before device resampling. */
struct Recorder {
    std::vector<int16_t> tracks[3],effects;
    /** Layer simultaneous equipment impacts without interrupting the vocal tracks. */
    void clash(int frame,const std::vector<int16_t>& pcm){
        if(frame<0 || frame>=1800 || pcm.empty())return;
        const size_t start=size_t(frame)*PerFrame;
        effects.resize(std::max(effects.size(),start+pcm.size()));
        for(size_t i=0;i<pcm.size();++i)effects[start+i]=int16_t(std::clamp(int(effects[start+i])+pcm[i],-32000,32000));
    }
    /** Interrupt the old phrase of this actor only, preserving concurrent voices. */
    void submit(int frame,int rank,const std::vector<int16_t>& pcm){
        if(frame<0 || frame>=1800 || rank<0 || rank>=3 || pcm.empty())return;
        auto& dst=tracks[rank];
        const size_t offset=size_t(frame)*PerFrame;
        if(dst.size()>offset){
            const size_t fade=std::min(offset,size_t(240));
            for(size_t i=1;i<=fade;i++)dst[offset-i]=int16_t(dst[offset-i]*int(i)/int(fade));
        }
        dst.resize(offset);
        dst.insert(dst.end(),pcm.begin(),pcm.end());
    }
    /** Interleave a limited stereo PCM16 stem, with subtle separation for the three timbres. */
    std::vector<int16_t> mix(int frames)const{
        if(frames<=0 || frames>1800)return {};
        std::vector<int16_t> out(size_t(frames)*PerFrame*2);
        for(size_t i=0;i<out.size()/2;i++){
            float l=i<effects.size()?effects[i]/32768.f:0.f,r=l;
            for(int j=0;j<3;j++)if(i<tracks[j].size()){
                const float f=tracks[j][i]/32768.f;
                l+=f*(.92f-.19f*j);r+=f*(.54f+.19f*j);
            }
            out[i*2]=int16_t(31900*std::tanh(l*1.36f));
            out[i*2+1]=int16_t(31900*std::tanh(r*1.36f));
        }
        return out;
    }
};
}
