#include "SurvivalLanProfile.h"
#include "SurvivalShields.h"
#include "SurvivalShieldGuard.h"
#include "SurvivalExpedition.h"
#include <cassert>
int main(){
    using namespace SurvivalInventory;
    const auto p=DzCombat::Traits(DzCombat::Species::Warden);
    float previous=p.GuardCost;
    for(int r=0;r<10;++r){
        const int k=DzHabitat::Order[r];
        const Item shield=ShieldAt(r);
        DzWorld::Snapshot game;game.Story.Begin();
        auto craft=[&](){return DzExpedition::make(game.Goods,k,DzExpedition::ShieldRecipe,[&](Item w){return game.Pack.Add(w,1)==1;});};
        for(int& qty:game.Goods.stock[(k+1)%10])qty=8;
        assert(craft()==DzExpedition::Result::Missing);
        for(int i=0;i<6;i++)game.Goods.stock[k][i]=DzExpedition::Cost[7][i];
        assert(craft()==DzExpedition::Result::Done);
        for(int qty:game.Goods.stock[k])assert(!qty);
        assert(game.Gear.EquipTo(game.Pack,0,SurvivalEquipment::Slot::Shield));
        DzWorld::Stream saved;assert(game.Save(saved) && saved.Words[0]==15);
        DzWorld::Snapshot loaded;saved.Reading=true;assert(loaded.Save(saved) && loaded.Gear.Get(7)==shield);
        DzWorld::Stream lan;assert(DzLan::Transfer(lan,game));
        assert(DzLan::Decode(lan.Words,loaded) && loaded.Gear.Get(7)==shield);
        DzShield::Guard g;g.gear=shield;
        assert(g.cost(p)<previous && BlockBonus(shield)==10+r*5);
        previous=g.cost(p);
        float energy=100;
        g.update(true,true,.239f+.005f*r);
        assert(g.defend(1,p,energy)==0);
        assert(g.defend(1,p,energy)==std::max(1,(p.Chip*(90-5*r)+50)/100));
        auto mesh=DzForge::shield(r);
        assert(mesh.faces.size()>500);
        for(auto f:mesh.faces)for(auto v:{f.a,f.b,f.c})assert(std::isfinite(DzForge::length(v)));
    }
}
