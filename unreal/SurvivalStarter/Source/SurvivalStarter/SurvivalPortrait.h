#pragma once
#include "SurvivalAvatarModel.h"

namespace SurvivalAvatar {
namespace Studio {
constexpr double Circle=6.283185307179586;
inline double HeightOf(const Profile& p){return p.Value[Body]?174.813:160.542;}
inline double Sat(double u){return std::clamp(u,0.,1.);}
inline double Smooth(double u){u=Sat(u);return u*u*(3.-2.*u);}
inline double Sq(double x){return x*x;}
struct Tone { double r,g,b; };
inline Tone Mix(Tone a,Tone b,double w){
    return {a.r+(b.r-a.r)*w,a.g+(b.g-a.g)*w,a.b+(b.b-a.b)*w};
}
inline Tone ScaleTone(Tone a,double k){return {a.r*k,a.g*k,a.b*k};}
// Work in authored centimetres so that eyelids, brows and lips follow the same deformation.
inline Point Sculpt(const Profile& p,double s,double f,double z,int m){
    const bool male=p.Value[Body]!=0;
    const double h=HeightOf(p),d=h-z,a=std::abs(s);
    if(d<26 && a<14){
        const double mask=Smooth((f-4.)/6.);
        // Pull the upper helix out of the original ear, keeping its root attached.
        if(m==0 && p.Kind()!=Ancestry::Human){
            const double rim=Smooth((a-(male?7.46:7.13))/1.18)*Blend((f-(male?4.1:3.25))/3.1);
            if(p.Kind()==Ancestry::Gnome){
                // Wide, round pinnae with a low lobe.
                const double pad=rim*Blend((d-12.18)/4.3);
                s+=std::copysign(2.18*pad,s);
                z+=.58*(12.42-d)*pad;
                f+=.65*pad;
            }else{
                const bool elf=p.Kind()==Ancestry::Elf;
                const double point=rim*Blend((d-11.12)/(elf?2.54:3.26));
                s+=std::copysign((elf?6.25:3.16)*point,s);
                f-=(elf?3.85:1.55)*point;
                z+=(elf?5.58:1.25)*point;
            }
        }
        // Move eyelids, eye surfaces and their highlights in the same rest space.
        const double eyeLine=male?10.78:10.68;
        const double orbit=Smooth((f-5.)/5.)*Smooth(a/1.6)*Smooth((8.-a)/3.)*Smooth((4.3-std::abs(d-eyeLine))/2.1);
        const double lidBand=Smooth((2.15-std::abs(d-eyeLine))/1.35);
        const double browBand=Blend((d-eyeLine+2.35)/1.63);
        s+=std::copysign(.13,s)*(p.Value[EyeSpan]-4)*orbit;
        // Remap the socket, globe, iris and catchlight together in rest space.
        const double eyeCentre=male?2.93:2.88;
        const double across=a-eyeCentre;
        if(p.Kind()==Ancestry::Gnome){
            const double lens=orbit*Blend(across/2.95)*Blend((d-eyeLine)/2.65);
            s+=std::copysign(.28,s)*orbit+.17*std::copysign(1.,s)*across*lens;
            z+=.24*(eyeLine-d)*lens;
        }else if(p.Kind()==Ancestry::Elf){
            s+=.18*std::copysign(1.,s)*across*orbit*Blend(across/3.1);
            z+=.156*across*orbit*lidBand;
        }else if(p.Kind()==Ancestry::Orc){
            f-=.37*orbit*Blend((d-eyeLine)/1.62);
            z+=.095*across*orbit*lidBand;
        }
        // The eyeball and its catchlight move together, never stretch with the lids.
        if(m>=4 && m<=6){
            z-=male?.095:.025;
            return Fit(p,s,f,z);
        }
        // Tilt the palpebral opening around the iris, keeping the globe stationary.
        const double eyeOffset=a-(male?2.93:2.88);
        z+=.032*(p.Value[EyeTilt]-4)*eyeOffset*Blend(eyeOffset/3.1)*orbit*lidBand;
        const double upper=Smooth((eyeLine+.1-d)/.45);
        const double lidRelax=male?.055*upper:-.075*upper+.033*(1.-upper);
        z+=orbit*((eyeLine-d)*.052*(p.Value[EyeOpening]-4)*lidBand+
            lidRelax*lidBand*Blend((a-2.95)/1.8)+.145*(p.Value[BrowLift]-4)*browBand);
        // Local deformations also carry adjacent skin, facial hair and the lip seam.
        const double arch=Blend((a-4.1)/2.05)-.28*Blend((a-1.6)/1.25);
        z+=.115*(p.Value[BrowArch]-4)*arch*browBand*mask;
        const double wing=Blend((d-14.15)/2.1)*Smooth((3.45-a)/1.85)*Smooth((f-8.)/4.);
        const double tip=Blend(a/1.82)*Blend((d-(male?14.5:13.75))/1.85)*Smooth((f-10.)/3.);
        z+=.084*(p.Value[NoseTipLift]-4)*tip;
        s*=1.+.065*(p.Value[NoseSpan]-4)*wing;
        const double malar=Blend((a-4.72)/3.45)*Blend((d-13.35)/3.25)*mask;
        const double brow=Blend((d-8.98)/1.58)*Blend((a-2.85)/3.48)*mask;
        const double muzzleBand=Blend((d-17.84)/4.1)*Smooth((6.3-a)/3.8)*mask;
        if(p.Kind()==Ancestry::Orc){
            // Recessed nasal bridge, shelf over the eyes and projecting lower jaw.
            s*=1.+.35*wing+.145*muzzleBand;
            f+=1.02*brow+.41*malar+1.32*muzzleBand-.85*tip
                -.67*Blend(a/1.82)*Blend((d-12.15)/2.5)*mask;
            z+=.48*wing-.32*brow-.36*muzzleBand;
            z-=.12*(eyeLine-d)*lidBand*orbit;
        }else if(p.Kind()==Ancestry::Gnome){
            const double bulb=Blend(a/2.23)*Blend((d-14.)/2.15)*mask;
            s*=1.+.245*wing+.073*malar-.10*muzzleBand;
            f+=1.24*bulb+.46*tip+.91*malar-.29*muzzleBand;
            z+=.42*tip+.58*muzzleBand+.17*malar;
        }else if(p.Kind()==Ancestry::Elf){
            s*=1.-.17*wing+.064*malar-.064*muzzleBand;
            f+=.52*malar+.34*Blend(a/1.32)*Blend((d-12.7)/2.65)*mask;
            z+=.24*malar+.34*brow-.34*tip-.50*Blend(a/3.)*Blend((d-20.)/2.4)*mask;
        }
        const double seam=d-(male?17.14:16.87);
        // Use rest coordinates across the lip/skin boundary, including facial hair.
        const double corner=Blend((a-2.37)/1.78)*Blend(seam/1.65)*mask;
        z+=.084*(p.Value[LipCorners]-4)*corner;
        const double volume=Blend(seam/1.53)*Blend(a/3.6)*mask*(p.Value[LipVolume]-4);
        f+=.094*volume;
        z-=.122*seam*volume;
        const double lowerFace=Smooth((f-6.)/5.)*Smooth((6.-a)/2.8);
        s+=s*.055*(p.Value[LipWidth]-4)*Blend((d-16.85)/2.5)*lowerFace;
        const double chinLine=male?20.85:19.6;
        f+=.19*(p.Value[ChinDepth]-4)*Blend((d-chinLine)/4.3)*lowerFace;
        const double cheek=Blend((d-12.65)/3.2)*Blend((a-4.9)/3.3)*mask;
        const double jaw=Blend((d-17.8)/5.5)*mask;
        const double lip=Blend((d-16.75)/2.25)*Blend(s/4.5)*mask;
        z+=lip*((male?.10:.23)+.48*Smooth(a/2.5))+.16*cheek;
        // Fill the hollow below the zygoma and ease the jaw into a rounded chin.
        // Changes fade both toward the neck and toward the facial midline.
        const double oval=(p.Value[FaceOval]-4)*.25;
        const double sidePlane=Smooth((f-2.8)/4.8)*Smooth((8.5-a)/2.)*Smooth(a/3.8);
        const double cushion=Blend((d-(male?16.45:15.8))/5.4)*sidePlane;
        const double taper=Blend((d-chinLine)/4.65)*Smooth((f-4.)/6.);
        const double chinPad=Blend(a/4.55)*taper;
        f+=.095*cheek-.07*jaw+.10*lip+(.34+.23*oval)*cushion+.14*chinPad;
        s*=1.+(.050+.061*oval)*cushion-(male?.044:.025)*taper+.014*oval*chinPad;
        z-=.125*(p.Value[ChinLength]-4)*Blend((d-chinLine-.42)/3.35)*Blend(a/5.6)*mask;
        z-=.15*chinPad+.10*cushion;
        z+=taper*Smooth(a/4.3)*(.22+.17*oval);
        // Soften the philtrum, nose tip and transition into the lower lip.
        const double muzzle=Blend(a/3.5)*Blend((d-16.2)/2.25)*mask;
        f-=muzzle*(male?.10:.33);
        f+=.115*Blend((d-17.35)/.78)*Blend(a/2.5)*mask;
        f-=(male?.31:.20)*Blend((d-(male?14.5:13.6))/2.7)*Blend(a/2.1)*mask;
        z+=.115*wing-.088*Blend(a/.57)*Blend((d-16.35)/.64)*mask;
        if(m==10){
            // Break up the even line of the fringe and sweep it away from the brows.
            const double fringe=Smooth((f-8)/5)*Smooth((d-1)/5);
            z+=fringe*(.78+.41*std::sin(.84*s)+.17*std::sin(2.5*s));
            // Tuck the coarse ends into the hairline, leaving the finer locks in front.
            const double ends=fringe*Smooth((d-4.1)/2.4);
            f-=ends*(male?.48:.93);
            z+=ends*.36;
            s+=fringe*(.78+.22*std::cos(.72*s));
            if(p.Value[Hair]>=4){
                z+=fringe*(p.Value[Hair]==6?.65:1.55);
                f-=fringe*(male?.45:.76);
            }
        }
        if(m==13 && male)z-=1.5*Smooth((d-17.)/3.);
    }
    // Smooth deltoid, hip and calf volumes without displacing joints or feet.
    const double t=z/h;
    const double neckBand=Blend((d-25.)/5.5)*Smooth((11.-a)/4.);
    s*=1.+neckBand*(p.Value[NeckWidth]-4)*.042;
    f+=(f-2.)*neckBand*(p.Value[NeckWidth]-4)*.027;
    // Taper around the elbow and wrist, without shifting the hand anchor.
    const double forearm=Blend((a/h-.263)/.049)*Blend((t-.623)/.090);
    const double centre=5.+(a/h-.23)*276.;
    f+=(f-centre)*forearm*.051*(p.Value[ForearmSize]-4);
    const double arm=Smooth((a-14.)/8.);
    const double outer=Blend((t-.79)/.072)*arm;
    const double hip=Blend((t-.515)/.077)*Blend((a-12.)/10.);
    const double calf=Blend((t-.178)/.082)*Blend((a-10.)/10.);
    s*=1.+.029*outer+(male?.014:.032)*hip;
    f+=.039*outer*(f-4.)+.033*hip*(f-3.)-.54*calf;
    if(m==0 && male){
        const double collar=Smooth((d-22.8)/3.)*Smooth((30.-d)/2.)*Smooth((12.-f)/4.);
        s*=1.-.27*collar;
        f=2.+(f-2.)*(1.-.19*collar);
        z-=1.65*collar;
    }
    if(m==2){
        const double covered=Smooth((t-.405)/.058);
        s*=1.-.19*covered;
        f=3.+(f-3.)*(1.-.12*covered);
    }
    if(m==1 && male)z+=1.26*Blend((d-27.)/5.)*Blend((std::abs(s)-11.)/9.);
    return Fit(p,s,f,z);
}
// Relax the arms only in the fitting room. The combat rig owns the hands in play.
inline Point Rest(Point q,double height){
    const double a=std::abs(q.Y)/height,t=q.Z/height;
    const double weight=Smooth((a-.122)/.048)*Smooth((.825-t)/.16)*Smooth((t-.40)/.11);
    const double y=std::abs(q.Y)-.11*height,z=q.Z-.80*height;
    const double angle=.30*weight;
    const double dy=y*(std::cos(angle)-1.)+z*std::sin(angle);
    q.Y+=std::copysign(1.,q.Y)*dy;
    q.Z+=z*(std::cos(angle)-1.)-y*std::sin(angle);
    q.X-=height*.034*weight;
    return q;
}
inline Tone Pigment(const Profile& p,int m,double s,double f,double z,Tone base,Tone skin,Tone hair){
    const bool male=p.Value[Body]!=0;
    const double d=HeightOf(p)-z,a=std::abs(s);
    const double grain=std::sin(35.6*s+13.4*d+17.1*f);
    const double x=a-(male?2.93:2.88),y=d-(male?10.78:10.68);
    if(m==4){
        const double corner=Smooth((std::abs(x)-.64)/.85);
        const double occlusion=Smooth((.18-y)/.75);
        return ScaleTone(Mix(base,{.52,.29,.26},.42*corner),.59-.32*occlusion-.135*corner);
    }
    if(m==5){
        const double r=std::sqrt(x*x+y*y),rim=Smooth((r-.44)/.125);
        const double angle=std::atan2(y,x);
        const double ray=.72*std::cos(18.*angle+4*r)+.28*std::sin(31.*angle-6*r);
        Tone iris=ScaleTone(base,(.67+.47*y+.15*ray+.04*grain)*(1.-.82*rim));
        return Mix(iris,{.19,.095,.028},.27*Blend((r-.30)/.115));
    }
    if(m==6){
        const double spot=Blend((s-(s>0?1.:-1.)*(male?2.93:2.88)+.105)/.138)*Blend((y+.115)/.13);
        return Mix({.004,.005,.008},{1.,1.,.98},spot);
    }
    if(m==7){
        const double taper=Smooth((a-4.1)/2.25);
        return ScaleTone(Mix(hair,{.026,.015,.011},.68),.66+.11*grain+.21*taper);
    }
    if(m>=10 && m<=13){
        const double root=Smooth((d-3.)/6.)*Smooth((11.-d)/4.);
        const double flow=std::atan2(s,f-3.1)+.027*d;
        const double fibres=.12*std::sin(83.*flow)+.065*std::sin(134.*flow+d*.3);
        return ScaleTone(hair,.89-.19*root+.045*grain+fibres);
    }
    if((m!=0 && m!=8) || d>25 || f<4.)return base;
    // Shaded roots follow the cranium underneath the hair and soften the part.
    if(m==0 && p.Value[Hair]!=0 && d<8.5){
        const double tied=p.Value[Hair]>=4?(p.Value[Hair]==6?.45:1.04):0.;
        const double line=5.1-tied+.044*a*a+.14*std::sin(s*1.04)+.06*grain;
        const double root=Smooth((line+.42-d)/.80)*Smooth((f-4.)/3.);
        if(root>0.)return Mix(skin,ScaleTone(hair,.63+.12*grain),root);
    }
    const double blush=Blend((a-4.5)/3.25)*Blend((d-13.25)/2.6);
    const double socket=Blend(x/2.6)*Blend((y+.22)/1.66);
    const double lashLine=(male?.24:.36)-.145*x*x+.026*x;
    const double lid=Blend((y+lashLine)/.175)*Blend(x/1.88);
    const double crease=Blend((y+lashLine+.365)/.175)*Blend(x/1.87);
    const double underEye=Blend((y-.98)/.88)*Blend(x/2.42);
    const double shade=.265*socket+.46*lid+.16*crease+.031*p.Value[EyeShade]*underEye+
        .14*Blend((d-15.35)/.8)*Blend(a/1.8);
    const double texture=.012*grain+.009*std::sin(5.2*s+d*3.1)*std::sin(f*3.7-d);
    Tone c=ScaleTone(skin,1.-shade+texture);
    c=Mix(c,{skin.r*.53,skin.g*.37,skin.b*.43},.19*socket+.22*underEye);
    const double temple=Smooth((a-4.9)/2.5)*Blend((d-10.5)/7.);
    c=ScaleTone(c,1.-.095*temple-.12*Blend((d-21.7)/2.3)*Blend(a/5.));
    const double tint=Blend(a/1.86)*Blend((d-(male?14.5:13.75))/1.65);
    c.g*=1.-.128*tint;c.b*=1.-.074*tint;
    const double noseWing=Blend((d-14.9)/.95)*Blend((a-1.07)/.82);
    const double chinFold=Blend((d-18.2)/.72)*Blend(a/2.1);
    c=ScaleTone(c,1.-.18*noseWing-.105*chinFold+.045*Blend((d-12.65)/1.8)*Blend(a/1.25));
    const double warmth=blush*p.Value[FlushTone]*.25;
    c.g*=1.-.155*warmth;c.b*=1.-.105*warmth;
    const double mouth=d-(male?17.09:16.87);
    const double bow=.112*Blend((a-.75)/.85);
    const double contour=Sq(a/2.63)+Sq((mouth+bow)/(male?.68:.75));
    if(m==8 || contour<1.4){
        const double line=mouth+(male?.095:.069)+bow-.18*Smooth(a/2.7);
        const double lip=Smooth((1.26-contour)*1.38)*(male?.71:.80);
        const double top=Smooth((.11-line)/.41);
        const Tone vermilion{skin.r*(.79-.115*top),skin.g*(.51-.085*top),skin.b*(.62-.10*top)};
        c=Mix(c,vermilion,lip);
        c=ScaleTone(c,1.-.52*Blend(line/.168)*Smooth((2.68-a)/.72));
    }
    if(p.Value[Beard]==2 || (p.Value[Beard]==1 && !male)){
        const double line=18.35-.76*a-.48*Blend(a/2.);
        const double beard=Smooth((d-line)*1.6)*Smooth((23.-d)*1.2)*Smooth((f-5.)/3.)*
            (1.-Smooth((1.42-contour)*2.));
        // Short roots cast a cool shadow. Limit the dye contribution on blond and grey hair.
        const double light=.21*hair.r+.72*hair.g+.07*hair.b;
        const double density=beard*(male?.58:.42)*(1.-.40*light)*(.88+.12*grain);
        const Tone roots=Mix({.023,.019,.018},ScaleTone(hair,.24),.32);
        const Tone shadow=Mix({skin.r*.38,skin.g*.47,skin.b*.57},roots,.56);
        c=Mix(c,shadow,density);
    }
    return c;
}
inline Point Add(Point a,Point b){return {a.X+b.X,a.Y+b.Y,a.Z+b.Z};}
inline Point Mul(Point a,double k){return {a.X*k,a.Y*k,a.Z*k};}
inline Point Cross(Point a,Point b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
inline Point Unit(Point a){return Mul(a,1./std::sqrt(1.e-14+a.X*a.X+a.Y*a.Y+a.Z*a.Z));}
// Scatter using the projected area of each rest triangle. Density only reveals
// additional marks, so dragging the slider never reshuffles an existing pattern.
template<class Emit>
void Scatter(const Profile& p,Point a,Point b,Point c,unsigned seed,Emit emit){
    if(!p.Value[Freckles] || a.X<5. || std::abs(a.Y)>9. || std::abs(HeightOf(p)-a.Z-13.3)>4.)return;
    const Point n=Cross(Add(b,Mul(a,-1)),Add(c,Mul(a,-1)));
    const double area=.5*std::abs(n.X);
    if(area<.0001)return;
    auto random=[&](){
        seed=1664525u*seed+1013904223u;
        return double(seed>>8)/16777216.;
    };
    const int count=std::min(16,int(6.5*area+random()));
    for(int i=0;i<count;i++){
        const double t=std::sqrt(random());
        const double u=1.-t,v=t*random(),w=t-v;
        const Point q=Add(Mul(a,u),Add(Mul(b,v),Mul(c,w)));
        const double line=13.25+.32*std::cos(q.Y*.71);
        const double band=Smooth((7.35-std::abs(q.Y))/2.)*Smooth((1.8-std::abs(HeightOf(p)-q.Z-line))/1.38);
        const double threshold=random();
        const double radius=.054+.075*random();
        const double opacity=.43+.42*random();
        if(threshold<band*p.Value[Freckles]/8.)emit(q,u,v,w,radius,opacity,n.X>0.?1.:-1.);
    }
}
// Sweep tapered bundles along their centreline, carrying the local ring frame.
template<class Emit,class Connect>
void Detail(const Profile& p,Emit emit,Connect connect){
    const bool male=p.Value[Body]!=0;
    const int cut=p.Value[Hair],beard=p.Value[Beard];
    const double h=HeightOf(p);
    auto tube=[&](auto curve,auto radius,int n,int sides,int material,double tone){
        Point u{0,1,0};
        int previous=0;
        for(int i=0;i<=n;++i){
            const double t=double(i)/n;
            const Point q=curve(t);
            const Point tangent=Unit(Add(curve(std::min(1.,t+.001)),Mul(curve(std::max(0.,t-.001)),-1.)));
            if(i==0 && std::abs(tangent.Y)>.87)u={0,0,1};
            const Point v=Unit(Cross(tangent,u));
            u=Unit(Cross(v,tangent));
            const double r=std::max(.005,radius(t));
            int first=0;
            for(int j=0;j<sides;++j){
                const double a=Circle*j/sides;
                const Point pt=Add(q,Add(Mul(u,r*std::cos(a)),Mul(v,r*std::sin(a))));
                const int k=emit(Sculpt(p,pt.Y,pt.X,h+pt.Z,0),material,tone*(.91+.13*std::cos(3.*a+t*3)));
                if(!j)first=k;
            }
            if(i)for(int j=0;j<sides;++j){
                const int next=(j+1)%sides;
                connect(previous+j,previous+next,first+j);
                connect(first+j,previous+next,first+next);
            }
            previous=first;
        }
    };
    // Ivory tusks start inside the lower lip and curve up past the corners.
    if(p.Kind()==Ancestry::Orc){
        for(double side:{-1.,1.}){
            tube([&](double t){
                const double depth=(male?17.95:17.65)-3.36*t;
                const double front=(male?15.57:12.97)+2.48*std::sin(2.06*t);
                return Point{front,side*(1.84+.78*t),-depth};
            },[](double t){return .54*(1.-t*t);},16,12,4,.93);
        }
    }
    // Stagger the tips across the forehead. Start inside the cap, follow its
    // curvature and apply the same profile deformation as the base hairstyle.
    if(cut!=0){
        for(int j=0;j<52;++j){
            const double phase=j*2.39996323;
            const double endSide=(j-25.5)*.242+.12*std::sin(phase);
            const double lift=cut>=4?(cut==6?.6:1.26):0.;
            const double length=5.48+.043*endSide*endSide-.86*lift+.23*std::sin(phase)+.12*std::cos(2.2*endSide);
            const double bend=(cut==6?1.35:.63)+.32*std::cos(phase);
            tube([&](double t){
                const double depth=.42+(length-.42)*t;
                const double lateral=endSide*(.71+.29*t)+bend*(1.-t)+.2*std::sin(3.14*t);
                const double skull=(male?15.18:13.6)-.082*lateral*lateral-.00105*Sq(Sq(lateral))
                    -.118*Sq(std::max(0.,6.-depth));
                const double front=skull+.74*std::sin(3.14*t)-.18*Smooth((t-.74)/.26);
                return Point{front,lateral,-depth};
            },[&](double t){return (.195+.036*std::cos(phase))*(1.-t*t*t);},10,5,7,.82+.21*std::sin(phase));
        }
    }
    for(double side:{-1.,1.}){
        if(cut==4){
            for(int j=0;j<3;++j)tube([&](double t){
                const double a=Circle*(t*3.6+j/3.);
                return Point{2.+11.8*Smooth(t*1.52)+1.04*std::sin(a),side*(7.15+3.*std::sin(3.14*t)+1.28*std::cos(a)),-10.-28*t};
            },[](double t){return (1.20-.43*t)*Smooth((1.-t)*7);},64,8,7,.82+.12*j);
            tube([&](double t){return Point{13.8,side*8.46,-34.-1.05*t};},
                [](double t){return 1.71*Smooth(t*8)*Smooth((1-t)*8);},8,14,9,1.);
        }
        if(cut==5 || cut==4){
            // Fine, tapered locks split the hard outer silhouette at each temple.
            for(int j=0;j<4;++j)tube([&](double t){
                const double wave=std::sin(4.5*t+.45*j);
                return Point{(male?11.8:10.45)+.75*wave-.15*j,
                    side*(6.55+.24*j+1.62*std::sin(3.*t)+.24*wave),-5.3-(9.5+1.42*j+side)*t};
            },[](double t){return .144*(1.-t*t);},17,5,7,.66+.12*j);
            tube([&](double t){return Point{(male?12.:10.8)+.82*std::sin(6*t),side*(6.6+1.57*std::sin(3*t)),-5.-(side>0?13.:10.)*t};},
                [](double t){return .67*(1-t);},16,7,7,.93);
        }
        if(beard==3 || beard==4 || (beard==1 && !male)){
            for(int j=0;j<5;++j)tube([&](double t){
                return Point{(male?16.58:14.81)-2.34*t*t+.06*j,side*(.04+3.46*t),-15.81-1.42*t*t-.101*j+.16*std::sin(4*t)};
            },[](double t){return .204*(1.-t*t*t);},13,6,7,.78+.07*j);
        }
        if(beard==4 || (beard==1 && !male)){
            for(int j=0;j<10;++j)tube([&](double t){
                const double b=j*.265;
                const double curl=.10*std::sin(6.*t+j*.72)*t;
                const double length=5.1-.27*b*b+.16*std::cos(j*3.);
                return Point{(male?15.57:13.58)-.12*b*b+.69*std::sin(3.9*t)+curl,
                    side*(b*(1.-.47*t)+curl),-17.91+.1*b-length*t};
            },[](double t){return .42*std::sin(3.14159265*std::pow(t,.61));},13,6,7,.81+.02*j);
        }
    }
    if(cut==5){
        for(int j=0;j<13;++j)tube([&](double t){
            const double a=Circle*j/13.+.66*std::sin(6.*t);
            return Point{-4.-9.*Smooth(t*2.7)+2.*std::sin(a)*std::sin(3*t),3.7*std::cos(a)*(.34+.68*std::sin(3*t))+1.8*std::sin(t*5),
                -4.+5.7*std::sin(t*4.2)-(22.+j%5)*t*t};
        },[](double t){return (1.12+.6*std::sin(3*t))*Smooth((1-t)*5);},32,8,7,.82+.12*(j%3));
    }
    if(cut==6){
        for(int j=0;j<18;++j)tube([&](double t){
            const double b=j/17.;
            return Point{(male?15.:14.)-3.1*Sq(2*b-1)-15.*t,(-6.+12*b)*(1.-.3*t)+3.6*std::sin(3.14*t),
                -5.9+(6.76+.51*std::sin(b*5.))*std::sin(t*2.65)-2.*Sq(2*b-1)};
        },[](double t){return 1.27*std::pow(std::max(0.,std::sin(t*3.14159)),.46);},22,8,7,.76+.12*(j%4));
    }
}
}
}
