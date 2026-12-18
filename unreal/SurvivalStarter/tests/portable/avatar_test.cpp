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
    Profile A; A.Set(Hair,-1);assert(A.Show(12) && !A.Show(11));
    A.Set(Hair,4);assert(!A.Show(10));A.Set(Beard,1);assert(A.Show(13));
    A.Set(-1,7);assert(Falloff(0)==1 && Falloff(1)==0);
    TestModel(0,femalePoints,femaleFaces);TestModel(1,malePoints,maleFaces);
    std::cout<<"Avatar profiles, geometry and palette PASS\n";
}
