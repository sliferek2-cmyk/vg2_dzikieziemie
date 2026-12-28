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
    // Compare proportions at equal normalized height, without colour or hair.
    struct Metrics {double shoulders=0,chin=0,ears=0,nose=0,hips=0;};
    Metrics sizes[4];
    for(int race=0;race<Options[Race];++race){
        Profile subject=profile;
        subject.Set(Race,race);
        auto& m=sizes[race];
        const double h=HeightOf(subject);
        for(const auto& tri:mesh.triangles){
            if(tri[0]>2)continue;
            const auto& q=mesh.points[tri[1]];
            const double a=std::abs(q[0]*.01),d=h-q[2]*.01,t=q[2]*.01/h;
            const auto v=Mul(Sculpt(subject,q[0]*.01,q[1]*.01,q[2]*.01,tri[0]),h/subject.Cm());
            assert(std::isfinite(v.X+v.Y+v.Z));
            if(t>.76 && t<.81 && a<23.)m.shoulders=std::max(m.shoulders,std::abs(v.Y));
            if(t>.48 && t<.50)m.hips=std::max(m.hips,v.Z);
            if(tri[0]!=0)continue;
            if(d>17. && d<21. && q[1]>800)m.chin=std::max(m.chin,std::abs(v.Y));
            if(d>10. && d<14.)m.ears=std::max(m.ears,std::abs(v.Y));
            if(d>12. && d<15. && a<1.)m.nose=std::max(m.nose,v.X);
        }
    }
    const auto& human=sizes[0];
    assert(sizes[1].shoulders>human.shoulders*1.14 && sizes[1].chin>human.chin*1.1);
    assert(sizes[2].chin<human.chin*.94 && sizes[2].ears>human.ears*1.4 && sizes[2].hips>human.hips+5.);
    assert(sizes[3].nose>human.nose*1.2 && sizes[3].hips<human.hips-8.);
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
