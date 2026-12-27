#include "SurvivalLanProfile.h"
#include "SurvivalHarness.h"
#include <cassert>
int main(){
    for(int cut=1;cut<=4;++cut){
        DzWorld::Snapshot game;game.Story.Begin();
        game.Gear.ArmourCut=cut;game.Gear.Fabric=3;game.Gear.Trim=8;
        DzWorld::Stream saved,lan;
        assert(game.Save(saved) && saved.Words[0]==18);
        saved.Reading=true;
        DzWorld::Snapshot restored,remote;
        assert(restored.Save(saved) && restored.Gear.ArmourCut==cut);
        assert(DzLan::Transfer(lan,game) && lan.Words[0]==8);
        assert(DzLan::Decode(lan.Words,remote) && remote.Gear.ArmourCut==cut);
        for(int r=-1;r<10;++r)for(int k=0;k<3;++k)for(int p=0;p<6;++p){
            auto& m=DzHarness::styledModel(k,p,r,cut);
            assert(!m.vertices.empty() && m.indices.size()%3==0);
            for(auto& v:m.vertices)assert(std::isfinite(DzForge::length(v.pos)));
            for(int i:m.indices)assert(i>=0 && i<int(m.vertices.size()));
        }
    }
}
