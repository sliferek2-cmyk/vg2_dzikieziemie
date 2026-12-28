#include "SurvivalPortrait.h"
#include <cassert>
using namespace SurvivalAvatar;
int main(){
    static_assert(Calf==20 && NeckWidth==21);
    bool seen[Count]={};
    for(int i=0;i<Pages;i++){
        assert((Starts[i+1]-Starts[i])*RowHeight(i)<404);
        for(int j=Starts[i];j<Starts[i+1];j++){
            assert(!seen[Order[j]] && Page(Order[j])==i);
            seen[Order[j]]=true;
        }
    }
    static_assert(ChinLength==38 && Race==39 && Options[Race]==4);
    for(int body:{0,1}){
        Profile avatar;
        avatar.Set(Body,body);
        avatar.Set(Hair,0);
        History changes;
        changes.begin(avatar);
        assert(avatar.Kind()==Ancestry::Human && avatar.Cm()==175);
        for(int race=0;race<Options[Race];++race){
            avatar.Set(Race,race);
            changes.record(avatar);
            const bool orc=avatar.Kind()==Ancestry::Orc;
            assert((SwatchColor(avatar,0,2)!=Shades[0][2])==orc);
            int count=0,last=0;
            for(int i=0;i<Options[Height];++i){
                avatar.Set(Height,i);
                assert(avatar.Cm()>last && Fit(avatar,0,0,0).Z==0.);
                last=avatar.Cm();
            }
            avatar.Set(Height,5);
            Studio::Detail(avatar,[&](Point q,int m,double){
                assert(m==4 && std::isfinite(q.X+q.Y+q.Z));
                return count++;
            },[&](int a,int b,int c){
                assert(a>=0 && a<count && b>=0 && b<count && c>=0 && c<count);
            });
            assert(orc?count>0:count==0);
            const auto ear=Studio::Sculpt(avatar,body?8.8:8.3,body?4.1:3.25,Studio::HeightOf(avatar)-11.1,0);
            if(avatar.Kind()==Ancestry::Elf)assert(ear.Y>12.);
        }
        changes.restore(avatar,-1);
        assert(avatar.Kind()==Ancestry::Elf && avatar.Cm()==183);
        changes.restore(avatar,1);
        assert(avatar.Kind()==Ancestry::Gnome && avatar.Cm()==125);
    }
    Profile p;
    History h;
    h.begin(p);
    for(int k=0;k<3;k++){
        facePreset(p,k);
        h.record(p);
        assert(p.Value[Skin]==2 && p.Value[Dye]==1 && p.Value[Tunic]==0);
        h.restore(p,-1);
        assert(p.Value[Jaw]==4);
        h.restore(p,1);
        assert(p.Value[Jaw]!=4 || p.Value[Face]!=4);
        h.restore(p,-1);
    }
    for(int body=0;body<2;body++){
        p.Set(Body,body);
        const double H=Studio::HeightOf(p);
        for(int m=4;m<=6;m++){
            p.Set(EyeOpening,0);
            auto q=Studio::Sculpt(p,3.,12.,H-10.45,m);
            p.Set(EyeOpening,8);
            auto r=Studio::Sculpt(p,3.,12.,H-10.45,m);
            assert(q.X==r.X && q.Y==r.Y && q.Z==r.Z);
            p.Set(EyeOpening,4);
        }
        const double samples[][3]={{4,6,H-25},{.263*H,18,.623*H},{3,11,H-11},{3,11,H-11.4},
            {3,11,H-8.5},{2,11,H-16.85},{1,11,H-20},{1,12,H-14.15},{1,12,H-17},{4.1,12,H-8.5}};
        static_assert(ChinDepth==27 && NoseSpan==28);
        assert(p.Value[Freckles]==0);
        for(int i=NeckWidth;i<Freckles;i++){
            assert(p.Value[i]==4 && Slider(i));
            const auto& q=samples[i-NeckWidth];
            auto sample=[&](int n,int sign){
                p.Set(i,n);
                return Studio::Sculpt(p,q[0]*sign,q[1],q[2],0);
            };
            auto a=sample(0,1),b=sample(8,1),c=sample(8,-1);
            assert(a.X!=b.X || a.Y!=b.Y || a.Z!=b.Z);
            assert(b.X==c.X && b.Y==-c.Y && b.Z==c.Z);
            p.Set(i,4);
        }
        p.Set(FaceOval,0);
        const auto lean=Studio::Sculpt(p,5.,9.,H-16.,0);
        p.Set(FaceOval,8);
        const auto rounder=Studio::Sculpt(p,5.,9.,H-16.,0);
        assert(rounder.Y>lean.Y && rounder.X>lean.X);
        p.Set(FaceOval,4);
        int previous=0;
        for(int level=0;level<=8;level++){
            p.Set(Freckles,level);
            int marks=0;
            for(unsigned seed=1;seed<100;seed++)
                Studio::Scatter(p,{12,3,H-13},{12,4,H-13},{12,3,H-14},seed*7351u,
                    [&](Point q,double u,double v,double w,double r,double opacity,double facing){
                        assert(q.X>11 && std::abs(u+v+w-1.)<1e-8 && r>0 && r<.13 && opacity<1 && facing==-1.);
                        ++marks;
                    });
            assert(level?marks>previous:marks==0);
            previous=marks;
        }
        p.Set(Freckles,0);
        for(int i=FlushTone;i<FaceOval;i++){
            int changed=0;
            const int initial=p.Value[i];
            for(int v=0;v<120;v++){
                auto pigment=[&](int n){
                    p.Set(i,n);
                    return Studio::Pigment(p,0,3.+v*.02,12,H-(i==EyeShade?11.8:13.2),{},{.6,.4,.32},{});
                };
                const auto a=pigment(0),b=pigment(8),c=pigment(8);
                assert(c.g==b.g && b.g<=a.g && b.g>=0);
                if(a.g>b.g)++changed;
            }
            assert(changed>0);
            p.Set(i,initial);
        }
    }
}
