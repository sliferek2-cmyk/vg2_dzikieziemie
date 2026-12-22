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

    /** Interpolate the actual two triangles generated per terrain cell, in centimetres. */
    inline double SurfaceZ(double X,double Y){
        const double A=std::min(double(Half-Step),std::floor(X/Step)*Step);
        const double B=std::min(double(Half-Step),std::floor(Y/Step)*Step);
        const double U=(X-A)/Step,V=(Y-B)/Step;
        const double Edge=U>V?Height(A+Step,B):Height(A,B+Step);
        return (1.-std::max(U,V))*Height(A,B)+std::abs(U-V)*Edge+
               std::min(U,V)*Height(A+Step,B+Step);
    }

    struct Outcrop { double X,Y; int Type; };
    /** One site per quadrant, with a rotating resource assignment and stable jitter. */
    inline Outcrop Satellite(int I,int J,int K){
        const int Seed=I*101+J*37+K*53;
        const double DX=1460.+(Seed*127)%1120,DY=1490.+(Seed*251)%1100;
        return {Hub(I)+(K%2?DX:-DX),Hub(J)+(K<2?-DY:DY),(I+3*J+K)%4};
    }

    /** Keep decorative props off harvest sites without searching the entire valley. */
    inline bool NearSatellite(double X,double Y,double Margin){
        for(int K=0;K<4;++K){
            const auto Site=Satellite(Index(X),Index(Y),K);
            const double DX=X-Site.X,DY=Y-Site.Y;
            if(DX*DX+DY*DY<Margin*Margin) return true;
        }
        return false;
    }

    /** Low-frequency meadow patches with a smaller band of variation along the edges. */
    inline double Meadow(double X,double Y){
        return Smooth(.5+.32*std::sin(X/910.+std::cos(Y/620.))+
                      .24*std::cos((X-Y)/520.)+.14*std::sin((X+Y)/230.));
    }

    /** Leave the road, landing area and supply piles visible even at high density. */
    inline bool MeadowAllowed(double X,double Y){
        return Inside(X,Y,110.) && std::min(std::abs(X),std::abs(Y))>=280. &&
            X*X+Y*Y>=1750.*1750. &&
            std::hypot(X-Hub(Index(X)),Y-Hub(Index(Y)))>=450. && !NearSatellite(X,Y,125.);
    }

    /** Fixed placement budget per quality level, independent of the save seed. */
    inline int MeadowSamples(int Quality){
        return Quality<=0?42000:Quality==1?68000:Quality==2?94000:120000;
    }
}
