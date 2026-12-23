#pragma once
#include "SurvivalIronOrc.h"
#include <unordered_map>

/** Deterministic bind-space sculpture. No tessellation or brush evaluation during combat. */
namespace DzIron {
/** Smooth brush with radius measured in centimetres. */
inline float bell(float distance,float radius){
    const float d=distance/radius;
    return std::exp(-d*d);
}
/** Confine all tools to the skull, excluding shoulder plates. */
inline float skullMask(V p){
    const float v=std::clamp((p.Z-61.f)/5.f,0.f,1.f)*std::clamp((16.f-std::abs(p.Y))/4.f,0.f,1.f);
    return v*v*(3-2*v);
}
/** Distance and falloff for a split brow, diagonal cheek cleft or paired claw furrows. */
inline V wound(V p,int rank){
    const float y=p.Y,z=p.Z+4;
    float d=0,fade=0;
    if(rank==0){
        d=y+4+.43f*(z-82)+.23f*std::sin(z*1.6f);
        fade=bell(z-82,8);
    }else if(rank==1){
        d=z-76.3f-.83f*y+.28f*std::sin(y*2);
        fade=bell(y-4,5.6f);
    }else{
        d=std::abs(y-4+.31f*(z-81)+.21f*std::sin(z*1.3f))-1.22f;
        fade=bell(z-81,7);
    }
    const float front=std::clamp((p.X-7)/6.f,0.f,1.f)*skullMask(p)*fade;
    const float cut=bell(d,.49f)*front,lip=bell(std::abs(d)-.84f,.34f)*front;
    return {-1.06f*cut+.32f*lip,cut,lip};
}
/** Sculpt the silhouette, protecting eyelid and tooth contact patches. */
inline V sculptPoint(V p,int rank){
    const float mask=skullMask(p);
    if(mask==0)return p;
    const float y=p.Y,z=p.Z+4,u=std::abs(y);
    const float crown=std::clamp((z-83)/9.f,0.f,1.f);
    const float jaw=bell(z-69,4.7f);
    const float face=std::clamp((p.X-6)/7.f,0.f,1.f);
    const float nose=bell(y,2.4f)*bell(z-80,2.2f)*face;
    const float eye=bell(u-4.1f,2.2f)*bell(z-82.65f,1.1f);
    const float brow=bell(z-84.8f-.18f*u,1.6f)*face;
    const float mouth=bell(z-73.2f,2.4f)*bell(y,6.6f);
    V offset{};
    if(rank==0){
        offset={2.2f*nose+1.6f*brow-.85f*jaw,1.9f*crown-1.42f*nose-.14f*y*jaw,
                3.65f*crown-.9f*jaw+.12f*y*brow};
    }else if(rank==1){
        const float bulge=bell(y-5,4)*bell(z-86,4);
        offset={2.3f*jaw+2.1f*brow+bulge,.26f*y*jaw+.18f*y*crown+1.5f*nose,
                -1.65f*crown-1.45f*bulge-.85f*nose};
    }else{
        const float dent=bell(y+6,3.8f)*bell(z-87,4.5f);
        offset={2.45f*brow-2.2f*dent+1.4f*nose,-2.1f*crown+2.4f*jaw+1.5f*dent,
                1.4f*crown-1.7f*dent+.14f*y*jaw};
    }
    const float fold=bell(z-87.1f-.045f*y*y-.25f*std::sin(1.7f*y),.4f)
                    +bell(u-3.1f-.54f*(80-z),.42f)*bell(z-77,3);
    const float grain=.095f*std::sin(y*3.1f+z)*std::sin(z*2.7f-y);
    offset.X+=face*(grain-.31f*fold);
    V result=p+offset*(mask*(1-.98f*eye)*(1-.96f*mouth));
    result.X+=wound(p,rank).X*(1-.7f*eye);
    return result;
}
/** Recompute the tangent basis from the local differential of the displacement field. */
inline Sample carve(Sample a,int rank){
    if(skullMask(a.p)==0)return a;
    auto derivative=[&](V axis){
        return sculptPoint(a.p+axis*.08f,rank)-sculptPoint(a.p-axis*.08f,rank);
    };
    const V t=derivative(a.t),b=derivative(cross(a.n,a.t));
    if(length(t)>.0001f && length(cross(t,b))>.0001f){
        a.n=unit(cross(t,b));a.t=unit(t);
    }
    a.p=sculptPoint(a.p,rank);
    return a;
}
/** Vary melanin, healed scar edges and underlying bruises in the vertex tint. */
inline V complexion(V p,int rank){
    constexpr V tones[]={{206,221,195},{253,194,163},{160,198,200}};
    constexpr V skin[]={{117,156,121},{166,104,75},{214,193,157}};
    const float weight=skullMask(p);
    const V mark=wound(p,rank);
    const float freckles=.83f+.1f*std::sin(2.3f*p.Y+p.Z)*std::sin(p.Z*3.3f)+.12f*std::cos(p.Y*5-p.Z);
    V base=tones[rank]*(1-weight)+skin[rank]*(weight*freckles);
    return base*(1-.86f*mark.Y-.52f*mark.Z)+V{38,6,6}*mark.Y+V{133,55,42}*mark.Z;
}
/** Split shared edges once per pass while preserving independent UV islands. */
inline void refine(Bust& bust,float threshold){
    std::unordered_map<uint64_t,int32_t> cache;
    auto middle=[&](int32_t i,int32_t j){
        if(i>j)std::swap(i,j);
        uint64_t key=(uint64_t(i)<<32)|uint32_t(j);
        auto found=cache.find(key);
        if(found!=cache.end())return found->second;
        const auto a=bust.samples[i],b=bust.samples[j];
        V n=unit(a.n+b.n);
        if(length(n)<.9f)n=a.n;
        V t=unit((a.t+b.t)-n*dot(a.t+b.t,n));
        if(length(t)<.9f)t=unit(cross(n,std::abs(n.X)<.8f?V{1,0,0}:V{0,1,0}));
        int32_t id=int32_t(bust.samples.size());
        bust.samples.push_back({(a.p+b.p)*.5f,n,(a.u+b.u)*.5f,(a.v+b.v)*.5f,t,a.sign});
        cache.emplace(key,id);
        return id;
    };
    std::vector<int32_t> result;
    for(size_t i=0;i<bust.faces.size();i+=3){
        int32_t a=bust.faces[i],b=bust.faces[i+1],c=bust.faces[i+2];
        V p=bust.samples[a].p,q=bust.samples[b].p,r=bust.samples[c].p;
        if(std::max({p.Z,q.Z,r.Z})<=threshold || std::min({std::abs(p.Y),std::abs(q.Y),std::abs(r.Y)})>=16){
            result.insert(result.end(),{a,b,c});continue;
        }
        int32_t d=middle(a,b),e=middle(b,c),f=middle(c,a);
        result.insert(result.end(),{a,d,f,d,b,e,f,e,c,d,e,f});
    }
    bust.faces.swap(result);
}
/** Return colour data only once, before the first mesh section upload. */
inline std::vector<V> sculpt(Bust& bust,int rank){
    for(int pass=0;pass<3;++pass)refine(bust,61.f);
    std::vector<V> tint;
    tint.reserve(bust.samples.size());
    for(auto& a:bust.samples){
        tint.push_back(complexion(a.p,rank));
        a=carve(a,rank);
    }
    return tint;
}
}
