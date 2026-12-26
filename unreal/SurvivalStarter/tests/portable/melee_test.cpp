#include "SurvivalMelee.h"
#include "SurvivalChain.h"
#include "SurvivalLanProfile.h"
#include <cassert>
using namespace DzCombat;
int main(){
    using namespace DzMelee;
    for(Item w:{Item::Fists,Item::StoneAxe,Item::WoodenSword,Item::BattleAxe,Item::StoneSpear,Item::StoneMace,Item::WoodenClub,Item::WoodenStaff,Item::StoneKnife,Item::WarChain}){
        const auto s=Stats(w);
        assert(damage(w,s.Reach,1,true)>0 && damage(w,s.Reach+1,1,true)==0);
        assert(damage(w,90,-1,true)==0 && damage(w,90,1,false)==0);
        for(int hz:{30,60,120}){
            Action a;
            float stamina=100;
            assert(a.Begin(w,stamina) && stamina==100-s.Cost && !a.Begin(w,stamina));
            int hits=0;
            for(int i=0;i<2*hz;++i){
                auto p=motion(w,a.Mode,a.Time);
                assert(std::isfinite(p.x+p.y+p.z+p.pitch+p.yaw));
                hits+=a.Step(1.f/hz,w,false,false,stamina)==Event::Strike;
            }
            assert(hits==1 && a.Mode==Phase::Idle);
        }
        const auto end=motion(w,Phase::Windup,s.Contact);
        const auto start=motion(w,Phase::Recover,0);
        assert(end.hit==1 && start.hit==1 && std::abs(end.x-start.x)<.001);
        assert(motion(w,Phase::Recover,s.Recovery).x==0);
    }
    for(double sign:{-1.,1.}){
        auto strike=motion(Item::Fists,Phase::Recover,0,sign);
        assert(strike.x>30 && strike.y*sign<0);
    }
    assert(multiplier(Item::WarChain,127)==.5f && multiplier(Item::WarChain,128)==1.f);
    assert(multiplier(Item::WarChain,190)==1.f && multiplier(Item::WarChain,191)==1.3f);
    assert(multiplier(Item::StoneSpear,124)==.72f && multiplier(Item::StoneSpear,125)==1.f);
    assert(multiplier(Item::StoneSpear,203)==1.f && multiplier(Item::StoneSpear,204)==1.22f);
    assert(damage(Item::WarChain,213,1,true)>damage(Item::WarChain,96,1,true));
    assert(damage(Item::StoneSpear,250,.8f,true)==0);
    assert(stress(Item::BattleAxe)==2 && stress(Item::StoneAxe)==1);
    auto mesh=DzForge::chain(0,1,0);
    assert(mesh.faces.size()>1000);
    for(auto f:mesh.faces)assert(std::isfinite(DzForge::length(f.a)));
    using namespace SurvivalEquipment;
    DzWorld::Snapshot game;game.Story.Begin();
    assert(game.Pack.Add(Item::Fists,1)==0);
    for(auto c:Definition(ChainRecipe).Cost)assert(game.Pack.Add(c.Type,c.Count)==c.Count);
    assert(Craft(game.Pack,ChainRecipe) && game.Gear.EquipTo(game.Pack,0,Slot::Weapon));
    DzWorld::Stream saved;assert(game.Save(saved) && saved.Words[0]==14);
    DzWorld::Snapshot loaded;saved.Reading=true;assert(loaded.Save(saved) && loaded.Gear.Get(6)==Item::WarChain);
    DzWorld::Stream lan;assert(DzLan::Transfer(lan,game));
    assert(DzLan::Decode(lan.Words,loaded) && loaded.Gear.Get(6)==Item::WarChain);
    saved.Offset=0;saved.Words[0]=13;assert(!loaded.Save(saved));
}
