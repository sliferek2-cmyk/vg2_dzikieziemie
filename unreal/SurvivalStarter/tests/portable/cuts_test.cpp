#include "SurvivalArmourCuts.h"
#include <cassert>
/** Check normals, index bounds, profile scaling and intact-to-broken transitions. */
int main(){
    using namespace DzCuts;
    assert(modulation({53,0,0}).X<modulation({100,0,0}).X);
    assert(modulation({210,0,0}).Y==255);
    SurvivalAvatar::Profile style;
    for(int body:{0,1})for(int setting:{0,8}){
        style.Set(SurvivalAvatar::Body,body);
        for(int field:{1,2,3,4,15,16,17})style.Set(field,setting);
        for(int id=36;id<=45;id++)for(int part=0;part<3;part++){
            auto cut=make(Item(id),part,&style);
            auto raw=make(Item(id),part);
            assert(cut.mesh.samples.empty()==(part>=SurvivalInventory::Plates(Item(id))));
            assert(cut.mesh.faces==raw.mesh.faces && cut.dye.size()==cut.mesh.samples.size());
            for(auto index:cut.mesh.faces){
                const auto& a=cut.mesh.samples.at(index);
                assert(a.u==raw.mesh.samples[index].u && a.v==raw.mesh.samples[index].v);
                assert(a.u>=0 && a.u<=(part?2:3));
                assert(a.p.Z>style.Cm()*.44 && a.p.Z<style.Cm()*.90);
                assert(DzRag::length(a.n)>.99f && DzRag::length(a.t)>.99f);
                assert(part==0 || (part==1?a.p.Y<0:a.p.Y>0));
            }
        }
    }
    for(int i=0;i<3;i++){
        const auto a=make(Item(39),i),b=make(Item(42),i),c=make(Item(45),i);
        assert(a.mesh.faces!=b.mesh.faces && b.mesh.faces!=c.mesh.faces && a.mesh.faces!=c.mesh.faces);
    }
}
