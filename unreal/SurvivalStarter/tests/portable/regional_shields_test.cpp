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
        constexpr int cost[]={3,2,1,3,1,0};
        auto& stock=game.Goods.stock[k];
        for(int i=0;i<6;++i)stock[i]=cost[i];
        for(int i=0;i<5;++i){
            --stock[i];
            assert(craft()==DzExpedition::Result::Missing);
            ++stock[i];
        }
        assert(DzExpedition::make(game.Goods,k,DzExpedition::ShieldRecipe,
            [](Item){return false;})==DzExpedition::Result::Full);
        for(int i=0;i<6;++i)assert(stock[i]==cost[i]);
        assert(craft()==DzExpedition::Result::Done);
        for(int qty:game.Goods.stock[k])assert(!qty);
        assert(game.Gear.EquipTo(game.Pack,0,SurvivalEquipment::Slot::Shield));
        DzWorld::Stream saved;assert(game.Save(saved) && saved.Words[0]==15);
        DzWorld::Snapshot loaded;saved.Reading=true;assert(loaded.Save(saved) && loaded.Gear.Get(7)==shield);
        DzWorld::Stream lan;assert(DzLan::Transfer(lan,game));
        assert(DzLan::Decode(lan.Words,loaded) && loaded.Gear.Get(7)==shield);
        DzShield::Guard g;g.gear=shield;
        assert(g.cost(p)<previous && BlockBonus(shield)==10+r*5);
        assert(EnergySaving(shield)==4+3*r && ParryMs(shield)==10+5*r);
        previous=g.cost(p);
        float energy=100;
        g.update(true,true,.239f+.005f*r);
        assert(g.defend(1,p,energy)==0);
        assert(g.defend(1,p,energy)==std::max(1,(p.Chip*(90-5*r)+50)/100));
        DzShield::Guard late;
        late.gear=shield;
        late.update(true,true,.241f+.005f*r);
        energy=100;
        assert(late.defend(1,p,energy)>0);
        assert(std::abs(energy-(100-g.cost(p)))<.0001f);
        for(int j=0;j<r;++j){
            bool distinct=false;
            for(int i=0;i<72;++i){
                const double angle=DzForge::Tau*i/72;
                if(DzForge::length(DzForge::shieldEdge(r,angle)-DzForge::shieldEdge(j,angle))>.1)
                    distinct=true;
            }
            assert(distinct);
        }
        auto mesh=DzForge::shield(r);
        assert(mesh.faces.size()>500);
        for(auto f:mesh.faces)for(auto v:{f.a,f.b,f.c})assert(std::isfinite(DzForge::length(v)));
    }
}
