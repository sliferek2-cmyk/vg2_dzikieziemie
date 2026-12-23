#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>

namespace DzWolf {
    /** Quadratic uniform spline weights, with clamped end controls at the tips. */
    struct Blend { double A,B,C; };
    inline Blend Profile(double T) {
        const double A=.5*(1.-T)*(1.-T),C=.5*T*T;
        return {A,1.-A-C,C};
    }

    /** Optional local retarget data: body, head, six tail links and two 5+4 leg chains.
        Each of three looping clips holds 60 frames in forward/right/up centimetres. */
    struct Motion {
        static constexpr int Frames=60, Points=26;
        float Data[3][Frames][Points][3]{};
        bool Ready=false;

        /** Reject wrong versions, partial files and non-finite or out-of-range poses. */
        bool Load(const unsigned char* Bytes,int Size) {
            Ready=false;
            if(!Bytes || Size!=int(sizeof(Data)+4) || std::memcmp(Bytes,"DZW1",4)!=0) return false;
            std::memcpy(Data,Bytes+4,sizeof(Data));
            for(const auto& Clip:Data) for(const auto& Frame:Clip)
                for(const auto& Point:Frame) for(float X:Point)
                    if(!std::isfinite(X) || std::abs(X)>450) return false;
            Ready=true;
            return true;
        }

        /** Sample cyclically and crossfade idle, trot and run without changing topology. */
        double Sample(int Point,int Axis,double Phase,double Speed) const {
            const double T=(Phase-std::floor(Phase))*Frames;
            const int I=int(T)%Frames,J=(I+1)%Frames;
            const int Clip=Speed<=340.?0:1;
            const double Alpha=std::clamp(Clip?(Speed-340.)/280.:Speed/155.,0.,1.);
            const auto Value=[&](int K) {
                return Data[K][I][Point][Axis]+(T-std::floor(T))*(Data[K][J][Point][Axis]-Data[K][I][Point][Axis]);
            };
            return Value(Clip)*(1.-Alpha)+Value(Clip+1)*Alpha;
        }
    };
}
