#include "SurvivalPortrait.h"
#include <cassert>
using namespace SurvivalAvatar;
int main(){
    static_assert(Calf==20 && NeckWidth==21);
    bool seen[Count]={};
    for(int i=0;i<Pages;i++){
        assert(Starts[i+1]-Starts[i]<=6);
        for(int j=Starts[i];j<Starts[i+1];j++){
            assert(!seen[Order[j]] && Page(Order[j])==i);
            seen[Order[j]]=true;
        }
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
        const double samples[][3]={{4,6,H-25},{.263*H,18,.623*H},{3,11,H-11},{3,11,H-11.4},
            {3,11,H-8.5},{2,11,H-16.85},{1,11,H-20}};
        for(int i=NeckWidth;i<Count;i++){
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
    }
}
