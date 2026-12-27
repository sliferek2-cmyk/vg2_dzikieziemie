#include "SurvivalAvatarModel.h"
#include <cassert>
int main(){
    using namespace SurvivalAvatar;
    Profile p;
    History h;
    h.begin(p);
    bool seen[Count]={};
    for(int j=0;j<Count;++j){
        int i=Order[j];
        assert(!seen[i]); seen[i]=true;
        assert(Page(i)>=0 && Page(i)<4);
        assert(MoveField(MoveField(i,1),-1)==i);
        if(PaletteIndex(i)>=0)assert(Options[i]==6);
        for(int d:{-1,1})for(int n=0;n<Options[i];++n){
            int k=Step(i,n,d);
            assert(k>=0 && k<Options[i]);
        }
    }
    assert(Step(Height,0,-1)==0 && Step(Height,10,1)==10);
    for(int j=0;j<65;++j){p.Set(Height,j);h.record(p);}
    assert(h.pos==32);
    h.restore(p,-1);assert(p.Value[Height]==64%11-1);
    h.restore(p,1);assert(p.Value[Height]==64%11);
    h.restore(p,-1);p.Set(Height,0);h.record(p);
    h.restore(p,1);assert(p.Value[Height]==0);
    h.begin(p);assert(h.pos==0 && h.last==0);
}
