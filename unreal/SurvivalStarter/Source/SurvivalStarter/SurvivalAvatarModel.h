#pragma once
#include <algorithm>
#include <cmath>

namespace SurvivalAvatar {
    enum Field { Body, Height, Build, Shoulders, Waist, Jaw, Face, Nose, Skin, Eyes, Hair, Dye, Beard, Tunic, Leather, Count };
    constexpr int Options[]={2,11,9,9,9,9,9,9,6,6,4,6,2,6,6};
    constexpr const char* Labels[]={"Body","Height","Build","Shoulders","Waist","Jaw","Face width","Nose","Skin","Eyes","Hair","Hair colour","Beard","Tunic","Leather"};
    /** A local visual profile. All sliders use bounded integral steps. */
    struct Profile {
        int Value[Count]={0,5,4,4,4,4,4,4,2,2,3,1,0,0,1};
        /** Reject invalid fields and wrap palette choices. */
        void Set(int I,int N) {
            if(I>=0 && I<Count) Value[I]=((N%Options[I])+Options[I])%Options[I];
        }
        /** Convert height selector to absolute standing height, independent of collision. */
        int Cm() const {return 155+Value[Height]*4;}
        /** Filter cap, bun, loose hair and facial hair independently. */
        bool Show(int M) const {
            if(M==10) return Value[Hair]!=0;
            if(M==11) return Value[Hair]==2;
            if(M==12) return Value[Hair]==3;
            if(M==13) return Value[Beard]!=0;
            return true;
        }
    };
    struct Point { double X,Y,Z; };
    /** Smooth local influence for fitting adjacent garments with the same profile. */
    inline double Falloff(double D){return std::max(0.,1.-D*D);}
    /** Deform in anatomical coordinates and convert to UE forward/right/up. */
    inline Point Fit(const Profile& P,double Side,double Front,double Z) {
        const auto* V=P.Value;
        const double H=V[Body]?174.813:160.542,T=Z/H,Scale=P.Cm()/H;
        const double Head=Falloff((T-.94)/.08);
        const double Torso=Falloff((T-.64)/.24)*Falloff(Side/46.);
        const double Width=1.+.025*(V[Build]-4)*Torso+.018*(V[Shoulders]-4)*Falloff((T-.78)/.12)
            +.025*(V[Waist]-4)*Falloff((T-.58)/.09)*Falloff(Side/33.)
            +.021*(V[Face]-4)*Head+.025*(V[Jaw]-4)*Falloff((H-Z-17)/4.);
        const double Tip=Falloff(Side/2.1)*Falloff((H-Z-13.5)/2.8)*Falloff((Front-(V[Body]?17.:15.5))/3.);
        return {(Front*(1.+.026*(V[Build]-4)*Torso)+Tip*.23*(V[Nose]-4))*Scale,Side*Width*Scale,Z*Scale};
    }
}
