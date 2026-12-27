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
            assert(mesh.indices.size()>120 && mesh.indices.size()%3==0);
            assert(mesh.vertices.size()<mesh.indices.size());
            std::vector<DzForge::V> normals(mesh.vertices.size());
            for(size_t i=0;i<mesh.indices.size();i+=3){
                int a=mesh.indices[i],b=mesh.indices[i+1],c=mesh.indices[i+2];
                auto n=DzForge::cross(mesh.vertices.at(b).pos-mesh.vertices.at(a).pos,
                                      mesh.vertices.at(c).pos-mesh.vertices.at(a).pos);
                assert(std::isfinite(DzForge::length(n)) && DzForge::length(n)>1.e-9);
                for(int j:{a,b,c})normals[j]=normals[j]+n;
            }
            for(auto n:normals)assert(std::isfinite(DzForge::length(n)) && DzForge::length(n)>1.e-9);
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
