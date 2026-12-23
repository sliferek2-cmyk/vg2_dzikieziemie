#pragma once
#include "SurvivalOrcFaces.h"
#include "SurvivalOrcVoice.h"

/** Combat-driven facial rig. All coordinates are centimetres in the sculpt's bind space. */
namespace DzIron {
/** Smooth approach to a clamped endpoint. */
inline float easeFace(float x){
    x=std::clamp(x,0.f,1.f);
    return x*x*(3-2*x);
}
/** Independent channels so a hit can interrupt a shout without snapping the jaw shut. */
struct Expression {float anger=0,pain=0,roar=0,jaw=0,squint=0;};
/** Detect real HP loss and a rising attack edge, including the frame that starts ragdoll. */
struct Acting {
    float health=-1,hurtAge=5,cryAge=5,strength=0,anger=0,rest=0;
    bool attacking=false;
    Expression face;
    DzVoice::Call cue=DzVoice::Call::Silent;
    float deathAge=5;
    /** Advance in game seconds. Repeated samples at the same time cause no double trigger. */
    void step(float dt,float hp,bool attack,bool down,int rank){
        using DzVoice::Call;
        cue=Call::Silent;
        const float loss=health<0?0:std::max(0.f,health-hp);
        health=hp;
        hurtAge+=dt;cryAge+=dt;deathAge+=dt;
        const bool active=attack && !down && hp>0;
        if(loss>0){
            hurtAge=0;cryAge=5;strength=std::min(1.f,.46f+loss*.022f);
            cue=hp<=0?Call::Death:Call::Pain;
            if(hp<=0)deathAge=0;
        }else if(active && !attacking && cryAge>.65f){
            cryAge=0;hurtAge=5;cue=Call::Roar;
        }
        attacking=active;
        anger=std::clamp(anger+(active?7.f:-4.2f)*dt,0.f,1.f);
        rest=std::clamp(rest+(hp<=0?1.7f:-3.f)*dt,0.f,1.f);
        face.pain=strength*DzVoice::envelope(Call::Pain,hurtAge,rank);
        face.anger=easeFace(anger)*(1-face.pain);
        face.roar=DzVoice::envelope(Call::Roar,cryAge,rank)*(1-face.pain)*(1-rest);
        const float cry=DzVoice::envelope(Call::Death,deathAge,rank);
        face.jaw=std::min(1.f,face.roar+.14f*face.anger+
            std::max(.62f*face.pain,.83f*cry)+.12f*rest);
        face.squint=std::min(1.f,face.pain+face.anger*.29f+rest);
    }
};
/** Hinge around the mandibular condyles, behind the lower tusks. */
inline V hinge(V p,float opening){
    const float a=.39f*opening,c=std::cos(a),s=std::sin(a);
    const float x=p.X-5,z=p.Z-74;
    return {5+c*x+s*z,p.Y,74-s*x+c*z};
}
/** Separate upper lip, lower lip, brow and cheek motion with smooth spatial weights. */
inline V gesture(V p,const Expression& e,int rank){
    const float y=p.Y,z=p.Z+4,u=std::abs(y);
    const float w=skullMask(p)*easeFace((p.X-5)/8);
    if(w==0)return p;
    const float side=(rank==1?-y:y)>0?1.f:.64f;
    const float brow=bell(z-84.7f-.13f*u,1.9f)*bell(u-3.6f,4.7f);
    const float cheek=bell(z-79.5f,2.4f)*bell(u-5,3);
    const float snarl=bell(z-75.8f,1.8f)*bell(u-4.1f,3.8f);
    const float lip=easeFace((74-z)/2.8f)*easeFace((12-u)/5);
    V q=hinge(p,e.jaw*lip*w);
    q.Z+=w*(brow*(side*e.pain*1.6f-1.55f*e.anger)
             +cheek*(side*1.55f*e.pain+.59f*e.anger)
             +snarl*(1.9f*side*e.pain+1.24f*e.anger+.45f*e.roar));
    q.X+=w*(brow*e.anger+cheek*.69f*e.pain-3.6f*bell(z-73,1.28f)*bell(y,6.6f)*e.jaw);
    q.Y+=w*(side*e.pain*1.2f*snarl-y*.16f*e.anger*brow);
    return q;
}
/** Cache positional and shading deltas at spawn for three independent blend shapes. */
struct Delta {V p,n,t;};
/** Differentiate the deformed patch so normal maps follow moving creases. */
inline Delta target(Sample a,const Expression& e,int rank){
    auto d=[&](V axis){return gesture(a.p+axis*.09f,e,rank)-gesture(a.p-axis*.09f,e,rank);};
    V t=unit(d(a.t)),n=unit(cross(t,d(cross(a.n,a.t))));
    return {gesture(a.p,e,rank)-a.p,n-a.n,t-a.t};
}
/** Only the local face stores morph data. */
struct Morph {size_t index;Delta angry,hurt,open;};
/** Build sparse targets once per individual after static sculpting. */
inline std::vector<Morph> prepareFace(const Bust& bust,int rank){
    std::vector<Morph> result;
    for(size_t i=0;i<bust.samples.size();i++){
        const auto& a=bust.samples[i];
        if(a.p.X<=5 || a.p.Z>87 || skullMask(a.p)==0)continue;
        result.push_back({i,target(a,{1,0,0,0,0},rank),target(a,{0,1,0,0,0},rank),target(a,{0,0,1,1,0},rank)});
    }
    return result;
}
/** Blend from untouched bind vertices and restore an orthonormal tangent frame. */
inline Sample perform(Sample a,const Morph& m,const Expression& e){
    auto add=[&](const Delta& d,float weight){
        a.p=a.p+d.p*weight;a.n=a.n+d.n*weight;a.t=a.t+d.t*weight;
    };
    add(m.angry,e.anger);add(m.hurt,e.pain);add(m.open,e.jaw);
    a.n=unit(a.n);a.t=unit(a.t-a.n*dot(a.n,a.t));
    return a;
}
/** Move mouth lining, tongue, lower teeth and eyelids in the same frame as the skin. */
inline void feature(V& p,V& n,int tag,const Expression& e){
    if(tag==1){
        const float scale=1-.94f*e.squint;
        p.Z=78.65f+(p.Z-78.65f)*scale;
        p.X-=.58f*e.squint;
        n.Z/=scale;n=unit(n);
    }else if(tag==2){
        p=hinge(p,e.jaw);
        n=unit(hinge(n+V{5,0,74},e.jaw)-V{5,0,74});
    }else if(tag==3){
        const float scale=.12f+e.jaw;
        p.Z=69.6f+(p.Z-69.6f)*scale-2.8f*e.jaw;
        n.Z/=scale;n=unit(n);
    }
}
}
