#include "../../Source/SurvivalStarter/SurvivalAvatarModel.h"
#include "../../Source/SurvivalStarter/SurvivalAvatarFemale.inl"
#include "../../Source/SurvivalStarter/SurvivalAvatarMale.inl"
#include <cassert>
#include <iostream>
using namespace SurvivalAvatar;
/** Validate both palettes and all geometry at minimum and maximum morph settings. */
template<size_t N,size_t F>
void TestModel(int Sex,const short (&P)[N][3],const unsigned short (&Faces)[F][4]) {
    Profile A;
    for(const auto& T:Faces) assert(T[0]<14 && T[1]<N && T[2]<N && T[3]<N);
    // Exercise every added selector on real mesh vertices in both directions.
    A.Set(Body,Sex);
    for(int I=Proportion;I<Count;++I) {
        Profile Low=A,High=A;
        Low.Set(I,0);High.Set(I,8);
        int Changed=0;
        for(const auto& V:P) {
            const double S=V[0]*.01,D=V[1]*.01,Z=V[2]*.01;
            const Point L=Fit(Low,S,D,Z),R=Fit(High,S,D,Z),M=Fit(A,S,D,Z);
            assert(std::abs(L.X+R.X-2*M.X)+std::abs(L.Y+R.Y-2*M.Y)+std::abs(L.Z+R.Z-2*M.Z)<1e-8);
            if(std::abs(L.X-R.X)+std::abs(L.Y-R.Y)+std::abs(L.Z-R.Z)>.1) ++Changed;
        }
        assert(Changed>20);
    }
    for(int Limit:{0,-1}) {
        for(int I=0;I<Count;++I) A.Set(I,Limit);
        A.Set(Body,Sex);
        assert(A.Cm()==(Limit?195:155));
        for(auto& V:P) {
            auto B=Fit(A,V[0]*.01,V[1]*.01,V[2]*.01);
            assert(std::abs(B.X)<80 && std::abs(B.Y)<100 && B.Z>=-2 && B.Z<203);
        }
    }
}
/** Check selector wraparound and visibility masks before exercising the meshes. */
int main(){
    assert(Blend(0)==1 && Blend(-1)==0 && Blend(2)==0);
    assert(Shift(.49,8)==.032 && Shift(.9,0)==0 && Shift(0,8)==0);
    Profile Outfit;
    for(int Pass:{0,1,0}) {
        for(auto& Flag:Outfit.Worn) Flag=Pass!=0;
        assert(Outfit.Fabric(1,0,.7)==(Pass?1:14));
        assert(Outfit.Fabric(2,10,.4)==(Pass?2:15));
        assert(Outfit.Fabric(3,10,.1)==(Pass?3:16));
        assert(Outfit.Fabric(0,-29,.55)==(Pass?3:0));
        assert(Outfit.Fabric(0,0,.92)==0);
    }
    Profile B;
    assert(LegDepth(B,.395,12)==0);
    B.Set(Thigh,8);assert(LegDepth(B,.395,12)>0 && LegDepth(B,.165,12)==0);
    B.Set(Calf,0);assert(LegDepth(B,.165,12)<0);
    B.Set(Bust,8);assert(Shape(B,8,16,.72).X>2 && Shape(B,8,-4,.72).X==0);
    B.Set(Chest,8);assert(Shape(B,10,5,.71).Y>0);
    B.Set(Cheeks,8);assert(Shape(B,-5,11,.918).Y<0);
    static_assert(Leather==14 && Count==21,"Preserve saved keys");
    Profile A; A.Set(Hair,-1);assert(A.Show(12) && !A.Show(11));
    A.Set(Hair,4);assert(!A.Show(10));A.Set(Beard,1);assert(A.Show(13));
    A.Set(-1,7);assert(Falloff(0)==1 && Falloff(1)==0);
    TestModel(0,femalePoints,femaleFaces);TestModel(1,malePoints,maleFaces);
    std::cout<<"Avatar profiles, geometry and palette PASS\n";
}
