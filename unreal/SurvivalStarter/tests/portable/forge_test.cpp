#include "SurvivalWorldModel.h"
#include "SurvivalForgeModel.h"
#include "SurvivalCombatModel.h"
#include <cassert>
#include <set>
static std::vector<double> shape(const DzForge::Mesh& m){
    std::vector<double> points;
    for(auto& f:m.faces){
        assert(length(cross(f.b-f.a,f.c-f.a))>.0000001);
        for(auto v:{f.a,f.b,f.c}){
            assert(std::isfinite(length(v)));
            points.insert(points.end(),{v.x,v.y,v.z});
        }
    }
    assert(points.size()>900);
    return points;
}
int main(){
    using namespace SurvivalInventory;
    using SurvivalEquipment::Slot;
    std::set<std::vector<double>> weapons,armours;
    for(int r=0;r<10;r++){
        int k=DzHabitat::Order[r];
        auto w=DzExpedition::Products[k][4],a=DzExpedition::Products[k][5];
        assert(w==WeaponAt(r) && a==MailAt(r));
        assert(weapons.insert(shape(DzForge::weapon(r))).second);
        SurvivalAvatar::Profile profile;
        assert(armours.insert(shape(DzForge::armour(r,profile))).second);
        profile.Set(SurvivalAvatar::Body,1);
        shape(DzForge::armour(r,profile));
        auto stats=DzCombat::Stats(w);
        assert(stats.Damage==24+4*r && stats.Cost==17-.5*r);
        for(int j=0;j<10;j++)assert(std::abs(PairStrike(w,MailAt(j),100)-(j==r?105+2*r:100))<.001);
        DzWorld::Snapshot game;game.Story.Begin();
        assert(game.Pack.Add(w,1)==1 && game.Gear.EquipTo(game.Pack,0,Slot::Weapon));
        assert(game.Pack.Add(a,1)==1 && game.Gear.EquipTo(game.Pack,0,Slot::Chest));
        assert(game.Gear.Absorb(100)==92-3*r);
        DzWorld::Stream saved;assert(game.Save(saved) && saved.Words[0]==12);
        saved.Reading=true;DzWorld::Snapshot loaded;assert(loaded.Save(saved));
        assert(loaded.Gear.Get(6)==w && loaded.Gear.Get(1)==a);
    }
}
