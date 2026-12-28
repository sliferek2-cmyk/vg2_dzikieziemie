#pragma once
#include <algorithm>
#include <cmath>

namespace SurvivalAvatar {
    enum class Ancestry { Human, Orc, Elf, Gnome };
    enum Field { Body, Height, Build, Shoulders, Waist, Jaw, Face, Nose, Skin, Eyes, Hair, Dye, Beard, Tunic, Leather, Proportion, Chest, Bust, Cheeks, Thigh, Calf, NeckWidth, ForearmSize, EyeSpan, EyeOpening, BrowLift, LipWidth, ChinDepth, NoseSpan, LipVolume, BrowArch, Freckles, FlushTone, EyeShade, FaceOval, EyeTilt, NoseTipLift, LipCorners, ChinLength, Race, Count };
    constexpr int Options[]={2,11,9,9,9,9,9,9,6,6,7,6,5,6,6,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,4};
    constexpr const char* Labels[]={"Body","Height","Build","Shoulders","Waist","Jaw","Face width","Nose","Skin","Eyes","Hair","Hair colour","Beard","Tunic","Leather","Legs / torso","Rib cage","Bust","Cheekbones","Thighs","Calves","Neck width","Forearms","Eye spacing","Eye opening","Brow height","Mouth width","Chin projection","Nose width","Lip fullness","Brow arch","Freckles","Cheek warmth","Eye shadow","Face oval","Eye tilt","Nose tip height","Mouth corners","Chin length","Race"};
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
        int Value[Count]={0,5,4,4,4,4,4,4,2,2,3,1,0,0,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,0};
        /** Reject invalid fields and wrap palette choices. */
        void Set(int I,int N) {
            if(I>=0 && I<Count) Value[I]=((N%Options[I])+Options[I])%Options[I];
        }
        /** Convert height selector to absolute standing height, independent of collision. */
        Ancestry Kind() const {return static_cast<Ancestry>(Value[Race]);}
        int Cm() const {
            switch(Kind()){
                case Ancestry::Orc:return 180+4*Value[Height];
                case Ancestry::Elf:return 168+3*Value[Height];
                case Ancestry::Gnome:return 110+3*Value[Height];
                default:return 155+4*Value[Height];
            }
        }
        /** Filter cap, bun, loose hair and facial hair independently. */
        bool Show(int M) const {
            if(M==10) return Value[Hair]!=0;
            if(M==11) return Value[Hair]==2;
            if(M==12) return Value[Hair]==3;
            if(M==13) return Value[Beard]==1;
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
        const double Cheek=.105*(V[Cheeks]-4)*Blend((T-.918)/.032)
            *Blend((std::abs(S)-5.)/4.85)*Blend((F-10.)/10.);
        return {Rib*(F-4.)+Breast+Cheek+LegDepth(P,T,F),Rib*S+(S<0?-Cheek:Cheek),Shift(T,V[Proportion])};
    }
    /** Deform in anatomical coordinates and convert to UE forward/right/up. */
    inline Point Fit(const Profile& P,double Side,double Front,double Z) {
        const auto* V=P.Value;
        const double H=V[Body]?174.813:160.542,T=Z/H,Scale=P.Cm()/H;
        const double Head=Blend((T-.94)/.087);
        const double Lower=Blend((H-Z-(V[Body]?18.:17.1))/6.45)*Blend((Front-8.)/12.);
        const double Torso=Falloff((T-.64)/.24)*Falloff(Side/46.);
        const double Width=1.+.025*(V[Build]-4)*Torso+.018*(V[Shoulders]-4)*Falloff((T-.78)/.12)
            +.025*(V[Waist]-4)*Falloff((T-.58)/.09)*Falloff(Side/33.)
            +.021*(V[Face]-4)*Head+.019*(V[Jaw]-4)*Lower;
        const double Tip=Falloff(Side/2.1)*Falloff((H-Z-13.5)/2.8)*Falloff((Front-(V[Body]?17.:15.5))/3.);
        const Point D=Shape(P,Side,Front,T);
        Point result{(D.X+Front*(1.+.026*(V[Build]-4)*Torso)+Tip*.23*(V[Nose]-4))*Scale,(Side*Width+D.Y)*Scale,(Z+H*D.Z)*Scale};
        // Apply the same frame to the body, hair, fitted kit and face details.
        if(P.Kind()==Ancestry::Human)return result;
        // Coordinates are normalized before posing. Carry fabric, skin and hair
        // through the same map, with no displacement at the sole or crown.
        const double trunk=Blend((T-.68)/.22);
        const double shoulder=Blend((T-.786)/.105);
        const double neck=Blend((T-.851)/.061)*Blend(Side/19.);
        const double pelvis=Blend((T-.49)/.39);
        const double leg=Blend((T-.255)/.31);
        const double jaw=Blend((H-Z-(V[Body]?19.3:18.3))/5.3);
        if(P.Kind()==Ancestry::Orc){
            // Heavy shoulder girdle, raised trapezius, powerful neck and square mandible.
            result.Y*=1.+.155*trunk+.125*shoulder+.31*neck+.075*leg+.19*jaw+.045*Head;
            result.X*=1.+.15*trunk+.085*shoulder+.16*neck+.09*leg+.078*Lower;
            result.Z+=P.Cm()*(.022*shoulder*Blend(Side/26.)-.017*pelvis);
        }else if(P.Kind()==Ancestry::Elf){
            // Long legs, slim waist and a jaw tapering below the cheekbones.
            result.Y*=1.-.092*trunk-.085*Blend((T-.60)/.112)-.085*leg-.156*jaw;
            result.X*=1.-.075*trunk-.065*leg;
            result.Z+=P.Cm()*.043*pelvis;
        }else if(P.Kind()==Ancestry::Gnome){
            // Lower the hips, keep the shoulders clear of the enlarged head.
            const double crown=Blend((T-.94)/.176);
            const double belly=Blend((T-.61)/.18);
            result.Y*=1.+.19*trunk+.135*belly+.255*leg+.325*crown;
            result.X*=1.+.19*trunk+.14*belly+.19*leg+.24*crown;
            result.Z-=.29*(P.Cm()-result.Z)*crown+P.Cm()*(.064*pelvis+.034*shoulder);
        }
        return result;
    }
}

namespace SurvivalAvatar {
        inline constexpr unsigned Shades[][6]={
            {0xf6d5bd,0xe7ae87,0xbd8261,0x965c44,0x71412f,0x482b24},
            {0x235a59,0x835238,0x713238,0x404f75,0x596136,0xb6a27c},
            {0x302725,0x482f23,0x75452a,0x382e36,0x6a5237,0x292d32},
            {0x513423,0x667344,0x397676,0x46709a,0x848682,0xab762b},
            {0x201916,0x382119,0x814429,0xc99454,0x867a6b,0xd4cabc}};

    inline unsigned SwatchColor(const Profile& p,int palette,int index){
        constexpr unsigned orcSkin[]={0xacc58a,0x93af70,0x759953,0x64865b,0x507360,0x3e5541};
        return palette==0 && p.Kind()==Ancestry::Orc?orcSkin[index]:Shades[palette][index];
    }
    inline constexpr int Order[]={Body,Height,Race,Build,Shoulders,Waist,Proportion,
        Chest,Bust,Thigh,Calf,NeckWidth,ForearmSize, Jaw,Face,Nose,Cheeks,Skin,Eyes, Hair,Dye,Beard,Tunic,Leather,
        EyeSpan,EyeOpening,BrowLift,LipWidth,ChinDepth,FaceOval,
        NoseSpan, LipVolume, BrowArch, Freckles, FlushTone, EyeShade,
        EyeTilt,NoseTipLift,LipCorners,ChinLength};
    inline constexpr int Starts[]={0,7,13,19,24,30,36,Count};
    inline constexpr int Pages=sizeof(Starts)/sizeof(*Starts)-1;
    static_assert(sizeof(Order)/sizeof(*Order)==Count && sizeof(Options)/sizeof(*Options)==Count);
    inline constexpr int Page(int field){
        for(int p=0;p<Pages;++p)for(int j=Starts[p];j<Starts[p+1];++j)
            if(Order[j]==field)return p;
        return -1;
    }
    inline constexpr int RowHeight(int page){return page==0 || page==4?56:65;}
    inline bool PortraitField(int field){
        return Page(field)==2 || Page(field)>=4 || field==Hair || field==Dye || field==Beard;
    }
    inline void facePreset(Profile& p,int which){
        constexpr int keys[]={Jaw,Face,Nose,Cheeks,EyeSpan,EyeOpening,BrowLift,LipWidth,ChinDepth,FaceOval};
        constexpr int values[][10]={{3,3,3,5,5,6,5,4,3,6},{6,5,6,5,3,3,2,5,6,3},{4,6,4,5,5,4,4,6,3,7}};
        if(which<0 || which>=3)return;
        for(int i=0;i<10;++i)p.Set(keys[i],values[which][i]);
    }
    inline int MoveField(int field,int delta){
        for(int j=0;j<Count;++j)if(Order[j]==field)return Order[(j+delta+Count)%Count];
        return Body;
    }
    inline int PaletteIndex(int field){
        return field==Skin?0:field==Tunic?1:field==Leather?2:field==Eyes?3:field==Dye?4:-1;
    }
    inline bool Slider(int field){return Options[field]>=9;}
    inline int Step(int field,int value,int delta){
        const int n=Options[field];
        return Slider(field)?std::clamp(value+delta,0,n-1):(value+delta+n)%n;
    }
    // Only the editable values belong to the history. Equipment comes from inventory.
    struct History {
        int entries[33][Count]={};
        int pos=0,last=0;
        void begin(const Profile& p){
            pos=last=0;
            std::copy_n(p.Value,Count,entries[0]);
        }
        void record(const Profile& p){
            if(std::equal(p.Value,p.Value+Count,entries[pos]))return;
            if(pos==32){
                for(int i=1;i<=32;++i)std::copy_n(entries[i],Count,entries[i-1]);
                --pos;
            }
            last=++pos;
            std::copy_n(p.Value,Count,entries[pos]);
        }
        void restore(Profile& p,int delta){
            pos=std::clamp(pos+delta,0,last);
            std::copy_n(entries[pos],Count,p.Value);
        }
    };
}
