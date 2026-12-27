#pragma once
#include "SurvivalBiomes.h"
#include "SurvivalValleyModel.h"

namespace MiraRoad {
struct Site { int X,Y,Angle; };
// Local X follows the road. Positive local Y is kept clear for the buildings.
constexpr Site Sites[]={
    {21736,48533,190},
    {36784,39733,245},
    {-29767,-31516,25},
    {-9647,-35402,70},
    {3732,8859,200},
    {-13500,1000,0},
    {18603,6917,245},
    {-9647,21698,70},
    {21387,-8747,195},
    {39098,-27047,200}
};
static_assert(sizeof(Sites)/sizeof(Sites[0])==DzHabitat::Count);
constexpr int People=3, EndMs=16800, Span=1560;
struct Point { double X,Y,Z; };
inline Point At(int K,double X,double Y){
    const auto& S=Sites[K];
    const double A=S.Angle*0.017453292519943295;
    const double U=S.X+X*std::cos(A)-Y*std::sin(A),V=S.Y+X*std::sin(A)+Y*std::cos(A);
    return {U,V,DzValley::SurfaceZ(U,V)};
}
inline bool Reserved(double X,double Y){
    for(const auto& S:Sites){
        const double U=X-S.X,V=Y-S.Y;
        if(std::abs(U)>2350||std::abs(V)>2350)continue;
        const double A=S.Angle*0.017453292519943295;
        if(std::abs(U*std::cos(A)+V*std::sin(A))<2180&&std::abs(V*std::cos(A)-U*std::sin(A))<620)return true;
    }
    return false;
}
inline int Direction(int Step){return Step==5?-1:Step==6?1:0;}
inline int Advance(int Step,int Time,int Delta,bool Nearby){
    if(!Direction(Step))return 0;
    if(!Time&&!Nearby)return 0;
    return std::min(EndMs,Time+std::clamp(Delta,0,1000));
}
inline double Distance(int Time,int Person){
    return Span*std::clamp((Time-900*Person)/15000.,0.,1.);
}
inline Point Walker(int K,int Step,int Time,int Person){
    return At(K,(Person-1)*122.+Direction(Step)*Distance(Time,Person),(Person-1)*82.-34.);
}
inline Point Party(int K,int Step,int Time){return Walker(K,Step,Time,1);}
inline Point Goal(int K,int Step){return At(K,Direction(Step)*Span,0);}
}
