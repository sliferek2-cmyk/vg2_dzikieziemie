#include "SurvivalLanProfile.h"
#include "SurvivalHarness.h"
#include <cassert>
#include <set>
int main(){
    using namespace SurvivalInventory;
    namespace E=SurvivalEquipment;
    namespace D=DzExpedition;
    std::set<int> ids;
    for(int rank=0;rank<10;++rank)for(int kind=0;kind<3;++kind){
        DzWorld::Snapshot game; game.Story.Begin();
        int site=DzHabitat::Order[rank];
        for(int p=0;p<6;++p){
            auto& bag=game.Goods;
            auto plan=D::pattern(site,kind,p);
            auto add=[&](Item it){return game.Pack.Add(it,1)==1;};
            assert(ids.insert(int(plan.output)).second);
            assert(D::sew(bag,site,kind,p,add)==D::Result::Missing);
            for(int i=0;i<6;i++)bag.stock[site][i]=plan.cost[i];
            assert(D::sew(bag,site,kind,p,[](Item){return false;})==D::Result::Full);
            assert(D::sew(bag,site,kind,p,add)==D::Result::Done);
            for(int i=0;i<6;i++)assert(!bag.stock[site][i]);
            assert(game.Gear.EquipTo(game.Pack,0,E::Slot(p)));
            auto& m=DzHarness::regionalModel(kind,p,rank);
            for(auto& v:m.vertices)assert(std::isfinite(DzForge::length(v.pos)));
            for(int idx:m.indices)assert(idx>=0 && idx<int(m.vertices.size()));
        }
        assert(game.Gear.MatchingBonus()==rank+1);
        assert(game.Gear.HarnessGuard()==(kind==0?18:kind==1?28:40)+2*(rank+1));
        assert(game.Gear.Absorb(100)==100-game.Gear.HarnessGuard());
        game.Gear.Fabric=10;game.Gear.Trim=8;
        DzWorld::Stream saved,lan;
        assert(game.Save(saved) && saved.Words[0]==17);
        DzWorld::Snapshot restored;
        saved.Reading=true;assert(restored.Save(saved));
        assert(DzLan::Transfer(lan,game) && lan.Words[0]==7);
        DzWorld::Snapshot remote;assert(DzLan::Decode(lan.Words,remote));
        for(auto* g:{&restored,&remote}){
            assert(g->Gear.Fabric==10 && g->Gear.Trim==8);
            for(int p=0;p<6;p++)assert(g->Gear.Get(p)==RegionalPart(rank,kind,p));
        }
        assert(game.Gear.Unequip(game.Pack,0) && !game.Gear.MatchingBonus());
    }
    assert(ids.size()==180);
}
