#pragma once
#include <algorithm>
#include <cmath>

namespace DzValley {
    constexpr int Half=50000, Cell=10000, Step=400, Segments=2*Half/Step;
    static_assert(Segments*Step==100000);
    inline double Smooth(double T){
        T=std::clamp(T,0.,1.);
        return T*T*(3.-2.*T);
    }
    inline double Hub(int I){ return (I-4.5)*Cell; }
    inline int Index(double D){return std::clamp(int((D+Half)/Cell),0,9);}
    inline int Kind(int I,int J){
        if(I==5 && J==5) return 0;
        return (3*I+J+I/3+J/4)%4;
    }
    /** Broad rolling ridges cut by two level trails. Each worksite has a flat clearing. */
    inline double Height(double X,double Y){
        const double D=std::hypot(X,Y);
        const double Road=Smooth((std::min(std::abs(X),std::abs(Y))-600.)/2400.);
        const auto Hills=[](double A,double B){
            return 500.+530.*std::sin(A/5900.)*std::cos(B/4300.)+330.*std::cos((A+B)/3200.)
                +150.*std::sin((A-2.*B)/2300.);
        };
        const double A=Hub(Index(X)), B=Hub(Index(Y));
        const double Blend=Smooth((std::hypot(X-A,Y-B)-1400.)/1600.);
        return (Hills(A,B)*(1.-Blend)+Hills(X,Y)*Blend)*Road*Smooth((D-3200.)/1950.);
    }
    inline bool Inside(double X,double Y,double Margin=0.){
        return std::abs(X)+Margin<=Half && std::abs(Y)+Margin<=Half;
    }
}
