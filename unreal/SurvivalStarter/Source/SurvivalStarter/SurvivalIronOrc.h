#pragma once
#include "SurvivalSentinelRag.h"

/** CC0 Mint Orc Warrior upper body adapted to the sentinel pelvis, chest and head. */
namespace DzIron {
using namespace DzSentinel;
/** Tangent handedness is stored separately so mirrored UV seams remain sharp. */
struct Sample {V p,n;float u,v;V t;float sign;};
static_assert(sizeof(Sample)==48);
/** Immutable local geometry, indexed independently from the moving equipment. */
struct Bust {
    std::vector<Sample> samples;
    std::vector<int32_t> faces;
    /** Validate the little-endian ORC1 file before allowing an upload to UE. */
    bool load(const uint8_t* bytes,size_t size){
        samples.clear();faces.clear();
        if(!bytes || size<12)return false;
        uint32_t header[3];
        std::memcpy(header,bytes,12);
        const auto count=header[1],indices=header[2];
        if(header[0]!=0x3143524f || !count || count>50000 || !indices || indices>180000 ||
            indices%3 || size!=12+count*sizeof(Sample)+indices*4)return false;
        std::vector<Sample> points(count);
        std::vector<int32_t> triangles(indices);
        std::memcpy(points.data(),bytes+12,count*sizeof(Sample));
        std::memcpy(triangles.data(),bytes+12+count*sizeof(Sample),indices*4);
        for(auto index:triangles)if(index<0 || uint32_t(index)>=count)return false;
        for(const auto& a:points){
            if(!(length(a.p)<130 && std::abs(length(a.n)-1)<.01f && std::abs(length(a.t)-1)<.01f &&
                 std::abs(a.sign)==1 && std::isfinite(a.u) && std::isfinite(a.v)))return false;
        }
        samples.swap(points);faces.swap(triangles);
        return true;
    }
};
/** Blend the torso into the last live neck frame, then apply ragdoll rotations. */
inline Sample place(Sample a,const Pose& pose,const Frames* physical){
    const float h=a.p.Z;
    const float waist=std::clamp(h/45.f,0.f,1.f);
    const float neck=std::clamp((h-51)/14.f,0.f,1.f);
    const V axis=pose[Chest]-pose[Pelvis];
    a.p=pose[Pelvis]+axis*waist+V{a.p.X,a.p.Y,std::max(0.f,h-45)};
    if(physical){
        const auto& torso=(*physical)[Torso];
        const auto& head=(*physical)[Helmet];
        auto transform=[&](V v){return Apply(torso,v)*(1-neck)+Apply(head,v)*neck;};
        V origin=transform({});
        a.p=transform(a.p);
        a.n=unit(transform(a.n)-origin);
        V tangent=transform(a.t)-origin;
        a.t=unit(tangent-a.n*dot(tangent,a.n));
    }
    return a;
}
}
