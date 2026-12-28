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
    for(int k=0;k<3;k++){
        facePreset(profile,k);
        for(int oval=0;oval<=8;oval+=4){
            profile.Set(FaceOval,oval);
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
