#include "../../Source/SurvivalStarter/SurvivalWolfProfile.h"
#include <cassert>
#include <limits>
#include <vector>

/** Check the spline's convex hull, pose validation, speed crossfades and loop seam. */
int main() {
    using namespace DzWolf;
    for(int I=0;I<=100;++I){
        const auto W=Profile(I/100.);
        assert(W.A>=0 && W.B>=0 && W.C>=0);
        assert(std::abs(W.A+W.B+W.C-1.)<1e-10);
    }
    assert(Profile(1.).B==Profile(0.).A && Profile(1.).C==Profile(0.).B);
    Motion M;
    std::vector<unsigned char> Bytes(sizeof(M.Data)+4);
    assert(!M.Load(Bytes.data(),int(Bytes.size())));
    std::memcpy(Bytes.data(),"DZW1",4);
    assert(!M.Load(Bytes.data(),int(Bytes.size()-1)));
    M.Data[0][59][25][2]=30;
    M.Data[1][0][25][2]=10;
    M.Data[2][0][25][2]=20;
    std::memcpy(Bytes.data()+4,M.Data,sizeof(M.Data));
    assert(M.Load(Bytes.data(),int(Bytes.size())) && M.Ready);
    assert(std::abs(M.Sample(25,2,59.5/60.,0.)-15.)<1e-8);
    assert(M.Sample(25,2,1.,340.)==10.);
    assert(M.Sample(25,2,0.,480.)==15.);
    assert(M.Sample(25,2,0.,820.)==20.);
    for(float Bad:{451.f,std::numeric_limits<float>::quiet_NaN()}){
        std::memcpy(Bytes.data()+4,&Bad,sizeof(Bad));
        assert(!M.Load(Bytes.data(),int(Bytes.size())) && !M.Ready);
    }
}
