#pragma once
#include <algorithm>
#include <cmath>

namespace SurvivalAvatar {
    enum Field { Body, Height, Build, Shoulders, Waist, Jaw, Face, Nose, Skin, Eyes, Hair, Dye, Beard, Tunic, Leather, Proportion, Chest, Bust, Cheeks, Thigh, Calf, Count };
    constexpr int Options[]={2,11,9,9,9,9,9,9,6,6,4,6,2,6,6,9,9,9,9,9,9};
    constexpr const char* Labels[]={"Body","Height","Build","Shoulders","Waist","Jaw","Face width","Nose","Skin","Eyes","Hair","Hair colour","Beard","Tunic","Leather","Legs / torso","Rib cage","Bust","Cheekbones","Thighs","Calves"};
    /** A local visual profile. All sliders use bounded integral steps. */
    struct Profile {
        // Preview-only snapshot of head, torso, legs, feet, hands and cloak.
        bool Worn[6]={};
        /** Map authored surfaces to fitted clothing, retaining a plain base outfit. */
        int Fabric(int M,double Side,double T) const {
            if(M==1 && !Worn[1]) return 14;
            if(M==2 && !Worn[2]) return 15;
            if(M==3 && T<.26 && !Worn[3]) return 16;
            if(M==0 && Worn[4] && std::abs(Side)>19 && T<.64) return 3;
            return M;
        }
        int Value[Count]={0,5,4,4,4,4,4,4,2,2,3,1,0,0,1,4,4,4,4,4,4};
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
    /** Compact smooth weight with zero slope at both edges. */
    inline double Blend(double D) {
        const double W=Falloff(D);
        return W*W;
    }
    /** Move the pelvis up to 3.2 percent of height, anchoring feet and neck. */
    inline double Shift(double T,int Setting) {
        return .008*(Setting-4)*Blend((T-.49)/(T<.49?.46:.34));
    }
    /** Change depth around local leg centres without moving the feet or knees. */
    inline double LegDepth(const Profile& P,double T,double Front) {
        return .035*(P.Value[Thigh]-4)*Blend((T-.395)/.125)*(Front-4.)
             + .04*(P.Value[Calf]-4)*Blend((T-.165)/.095)*(Front-3.);
    }
    /** Fit clothing and skin in the same rest coordinates. */
    inline Point Shape(const Profile& P,double S,double F,double T) {
        const auto* V=P.Value;
        const double Rib=.023*(V[Chest]-4)*Blend((T-.711)/.113)*Blend(S/26.);
        const double Breast=.58*(V[Bust]-4)*Blend((T-.72)/.066)
            *Blend((std::abs(S)-8.)/9.)*Blend((F-16.)/15.);
        const double Cheek=.16*(V[Cheeks]-4)*Blend((T-.918)/.023)
            *Blend((std::abs(S)-5.)/5.)*Blend((F-11.)/10.);
        return {Rib*(F-4.)+Breast+Cheek+LegDepth(P,T,F),Rib*S+(S<0?-Cheek:Cheek),Shift(T,V[Proportion])};
    }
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
        const Point D=Shape(P,Side,Front,T);
        return {(D.X+Front*(1.+.026*(V[Build]-4)*Torso)+Tip*.23*(V[Nose]-4))*Scale,(Side*Width+D.Y)*Scale,(Z+H*D.Z)*Scale};
    }
}
