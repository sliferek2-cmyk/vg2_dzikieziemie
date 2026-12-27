#include "SurvivalLanProfile.h"
#include "SurvivalHarness.h"
#include <cassert>
int main(){
    using namespace SurvivalInventory;
    namespace E=SurvivalEquipment;
    for(int k=0;k<3;++k){
        DzWorld::Snapshot game; game.Story.Begin();
        for(int p=0;p<6;++p){
            int id=E::HarnessRecipe+k*6+p;
            auto recipe=E::Definition(id);
            assert(recipe.Output==HarnessAt(k,p));
            assert(!E::Craft(game.Pack,id));
            for(auto i:recipe.Cost)assert(game.Pack.Add(i.Type,i.Count)==i.Count);
            assert(E::Craft(game.Pack,id));
            assert(!game.Gear.EquipTo(game.Pack,0,E::Slot((p+1)%6)));
            assert(game.Gear.EquipTo(game.Pack,0,E::Slot(p)));
            const auto& mesh=DzHarness::model(k,p);
            assert(mesh.faces.size()>40);
            for(auto f:mesh.faces)assert(std::isfinite(DzForge::length(DzForge::cross(f.b-f.a,f.c-f.a))));
        }
        assert(game.Gear.Weight()==4000*(k+1));
        assert(game.Gear.Absorb(100)==(k==0?82:k==1?72:60));
        DzWorld::Stream saved,lan;
        assert(game.Save(saved) && saved.Words[0]==16);
        DzWorld::Snapshot restored;
        saved.Reading=true;assert(restored.Save(saved));
        assert(DzLan::Transfer(lan,game) && lan.Words[0]==6);
        DzWorld::Snapshot remote;assert(DzLan::Decode(lan.Words,remote));
        for(int p=0;p<6;++p)assert(restored.Gear.Get(p)==HarnessAt(k,p) && remote.Gear.Get(p)==HarnessAt(k,p));
        assert(DzHarness::drape({-15,0,140},k,1,1,1,0,0,0).x==-15);
        assert(DzHarness::drape({-22,0,73},k,1,1,1,0,0,0).x<DzHarness::drape({-22,0,73},k,1,0,0,1,0,0).x);
    }
}
