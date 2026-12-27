#include "SurvivalLanProfile.h"
#include "SurvivalHarness.h"
#include <cassert>
#include <iostream>
int main(){
    namespace I=SurvivalInventory;
    namespace D=DzExpedition;
    namespace E=SurvivalEquipment;
    for(int k=0;k<I::HistoricalCount;k++){
        DzWorld::Snapshot game;game.Story.Begin();
        for(int p=0;p<6;p++){
            auto plan=D::smith(k,p);
            auto& bag=game.Goods;
            for(int i=0;i<6;i++)bag.stock[plan.site][i]=plan.local.cost[i];
            assert(D::forge(bag,game.Pack,k,p)==D::Result::Missing);
            assert(game.Pack.Add(plan.material,plan.units)==plan.units);
            if(plan.gold)assert(game.Pack.Add(I::Item::Gold,plan.gold)==plan.gold);
            assert(D::forge(bag,game.Pack,k,p)==D::Result::Done);
            for(int i=0;i<6;i++)assert(!bag.stock[plan.site][i]);
            assert(game.Pack.Get(0).Type==I::HistoricalPart(k,p));
            assert(game.Gear.EquipTo(game.Pack,0,E::Slot(p)));
            auto& m=DzHarness::historicalModel(k,p);
            assert(!m.vertices.empty());
            for(auto& v:m.vertices)assert(std::isfinite(DzForge::length(v.pos)));
            for(int i:m.indices)assert(i>=0 && i<int(m.vertices.size()));
        }
        assert(game.Gear.MatchingBonus()==1+I::HouseRank(k));
        int protection=game.Gear.HarnessGuard();
        assert(game.Gear.Absorb(100)==100-protection);
        std::cout<<I::Houses[k]<<" "<<game.Gear.ArmourGrams()<<" "<<protection<<"\n";
        DzWorld::Stream saved,lan;
        assert(game.Save(saved) && saved.Words[0]==(k<6?19:20));
        DzWorld::Snapshot restored,remote;
        saved.Reading=true;assert(restored.Save(saved));
        assert(DzLan::Transfer(lan,game) && lan.Words[0]==(k<6?9:10));
        assert(DzLan::Decode(lan.Words,remote));
        for(auto* g:{&restored,&remote})for(int p=0;p<6;p++)assert(g->Gear.Get(p)==I::HistoricalPart(k,p));
        assert(game.Gear.Unequip(game.Pack,0) && !game.Gear.MatchingBonus());
    }
}
