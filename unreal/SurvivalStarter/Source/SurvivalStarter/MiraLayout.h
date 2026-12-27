#pragma once
#include "CoreMinimal.h"
#include "SurvivalValleyModel.h"

namespace MiraLand {
inline FVector Offset(int R,int G){
    static constexpr int Hub[][2]={{20,0},{350,250},{-350,-250},{250,-350},{-250,350},{350,0},{-350,0}};
    static constexpr int Site[][2]={{0,0},{0,27},{-37,-27},{36,-18},{15,35},{62,11},{-56,38},{-42,-53},{18,-65},{53,50},{16,-16},{-15,15},{26,17},{-27,0},{-12,-19},{1,-33},{-19,32},{43,-39},{5,4}};
    return FVector((Hub[R][0]+Site[G][0])*100.,(Hub[R][1]+Site[G][1])*100.,0.);
}
// Barycentric height on the actual two triangles of each valley grid cell.
inline double Ground(double X,double Y){
    constexpr double D=DzValley::Step;
    double A=FMath::FloorToDouble(X/D)*D,B=FMath::FloorToDouble(Y/D)*D;
    double U=(X-A)/D,V=(Y-B)/D;
    return DzValley::Height(A,B)*(1.-FMath::Max(U,V))+DzValley::Height(A+D,B+D)*FMath::Min(U,V)
        +(U>V?DzValley::Height(A+D,B)*(U-V):DzValley::Height(A,B+D)*(V-U));
}
inline FVector Forward(int G){return (Offset(0,G)-Offset(0,0)).GetSafeNormal2D();}
inline bool Cave(int G){return G>0&&G<5;}
inline bool Reserved(const FVector& Location){
    for(int R=0;R<7;R++){
        if(FVector::DistSquared2D(Location,Offset(R,0))>8500.*8500.)continue;
        for(int G=1;G<=18;G++){
            FVector Delta=Location-Offset(R,G);
            if(Cave(G)){
                if(Delta.SizeSquared2D()>1300.*1300.) continue;
                auto Axis=Forward(G);
                double X=Delta.Dot(Axis);
                if(X>-1150&&X<680&&FMath::Abs(Delta.X*Axis.Y-Delta.Y*Axis.X)<650)return true;
            }else if(Delta.SizeSquared2D()<265.*265.)return true;
        }
    }
    return false;
}
}
