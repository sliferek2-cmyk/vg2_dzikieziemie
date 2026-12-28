#include "SurvivalFaceSurface.h"
#include "SurvivalAvatarFemale.inl"
#include "SurvivalAvatarMale.inl"
#include <cassert>
#include <cstdio>
using namespace SurvivalAvatar;
using namespace SurvivalAvatar::Studio;
template<class Faces>
auto seams(const Faces& faces){
    std::map<std::pair<int,int>,int> counts;
    for(const auto& tri:faces){
        // Skin and lips share edges. Internal edges may be split across both materials.
        if(tri[0]!=0 && tri[0]!=8)continue;
        for(int j=0;j<3;j++){
            const int a=tri[1+j],b=tri[1+(j+1)%3];
            counts[std::minmax(a,b)]++;
        }
    }
    for(auto it=counts.begin();it!=counts.end();){
        if(it->second==2)it=counts.erase(it);
        else ++it;
    }
    return counts;
}
template<class V,class T>void checkFace(int body,const V& vertices,const T& faces){
    Profile profile;
    profile.Set(Body,body);
    FaceSurface mesh(vertices,faces,HeightOf(profile));
    for(auto anchor:mesh.brows)assert(anchor.a>=0 && anchor.u>=-1.e-6 && anchor.v>=-1.e-6 && anchor.w>=-1.e-6);
    assert(mesh.points.size()>std::size(vertices));
    assert(seams(faces)==seams(mesh.triangles));
    for(auto t:mesh.triangles)for(int j=1;j<=3;j++)assert(t[j]>=0 && std::size_t(t[j])<mesh.points.size());
    static_assert(FaceOval==34 && EyeTilt==35);
    for(int field:{EyeTilt,NoseTipLift,LipCorners,ChinLength}){
        assert(profile.Value[field]==4 && Slider(field) && PortraitField(field));
        Profile low=profile,high=profile;
        low.Set(field,0);
        high.Set(field,8);
        double peak[2]={};
        for(const auto& tri:mesh.triangles){
            const int material=tri[0];
            if(material!=0 && material!=8 && (material<4 || material>6))continue;
            const auto& q=mesh.points[tri[1]];
            const auto pose=[&](const Profile& p){
                return Sculpt(p,q[0]*.01,q[1]*.01,q[2]*.01,material);
            };
            const Point a=pose(low),b=pose(high);
            const double d=HeightOf(profile)-q[2]*.01;
            if((material>=4 && material<=6) || d>25.)
                assert(a.X==b.X && a.Y==b.Y && a.Z==b.Z);
            const double side=std::abs(q[0]*.01);
            const bool target=field==EyeTilt ? (side>3.6 && std::abs(d-10.7)<1.) :
                field==NoseTipLift ? (side<1. && std::abs(d-14.)<1.2) :
                field==LipCorners ? (material==8 && side>1.6 && std::abs(d-17.)<1.) :
                (side<2. && std::abs(d-20.5)<2.);
            const int bank=q[0]>0;
            if(target)peak[bank]=std::max(peak[bank],field==ChinLength?a.Z-b.Z:b.Z-a.Z);
        }
        assert(peak[0]>.12 && peak[1]>.12);
    }
    for(int k=0;k<3;k++){
        facePreset(profile,k);
        for(int oval=0;oval<=8;oval+=4){
            profile.Set(FaceOval,oval);
            for(int field:{EyeTilt,NoseTipLift,LipCorners,ChinLength})profile.Set(field,oval);
            for(auto q:mesh.points){
                const Point v=Sculpt(profile,q[0]*.01,q[1]*.01,q[2]*.01,0);
                assert(std::isfinite(v.X+v.Y+v.Z));
            }
        }
    }
    std::printf("Body %d: %zu -> %zu vertices, %zu -> %zu triangles\n",body,
        std::size(vertices),mesh.points.size(),std::size(faces),mesh.triangles.size());
}
int main(){
    checkFace(0,femalePoints,femaleFaces);
    checkFace(1,malePoints,maleFaces);
}
