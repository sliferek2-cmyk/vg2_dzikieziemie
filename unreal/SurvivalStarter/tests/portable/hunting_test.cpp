#include "SurvivalEcology.h"
#include "SurvivalValleyModel.h"
#include <cassert>
#include <set>
#include <cstdio>

int main(){
    using namespace DzEco;
    World w;w.seedHunts();
    assert(w.used<=Capacity && DzHabitat::Nearest(0,0)==4);
    std::set<int> ids;
    for(int r=0;r<10;++r){
        const int k=DzHabitat::Order[r];
        assert(DzHabitat::Rank(k)==r);
        assert(DzHabitat::Low(k)==(r?10+5*r:1) && DzHabitat::High(k)==15+5*r);
        int n=0;std::set<int> levels;
        for(int g=0;g<9;++g){
            const int d=w.patrols[k][g];
            assert(d>=0 && d<w.used && ids.insert(d).second);
            const auto& den=w.dens[d];
            assert(den.biome==k && den.patrol==g && den.count>=1 && den.count<=3);
            assert(DzHabitat::At(den.home.x,den.home.y)==k);
            if(g%3)assert(distance(den.home,w.dens[w.patrols[k][g-1]].home)==2000);
            if(g>=3)assert(distance(den.home,w.dens[w.patrols[k][g-3]].home)==2000);
            n+=den.count;
            for(int j=0;j<den.count;++j){
                const auto& a=w.animals[d*Slots+j];
                assert(a.live() && a.brain.Health==a.brain.profile().HP);
                levels.insert(a.brain.Level);
                assert(a.brain.Level>=DzHabitat::Low(k) && a.brain.Level<=DzHabitat::High(k));
            }
        }
        assert(n==18 && int(levels.size())==DzHabitat::High(k)-DzHabitat::Low(k)+1);
    }
    assert(ids.size()==90);
    for(int tick=0;tick<600;++tick){
        w.tick(tick<300?12:23);
        for(int d:ids)for(int j=0;j<w.dens[d].count;++j){
            auto& a=w.animals[d*Slots+j];
            assert(a.live() && DzValley::Inside(a.pos.x,a.pos.y));
            assert(DzHabitat::At(a.pos.x,a.pos.y)==w.dens[d].biome);
            if(tick==280 || tick==580)assert(distance(w.bed(d*Slots+j),a.pos)>50);
        }
    }
    const int first=w.patrols[4][4]*Slots;
    auto& animal=w.animals[first];
    int level=animal.brain.Level;
    w.die(first,{});
    for(int j=0;j<3000 && !animal.live();++j)w.tick(14);
    assert(animal.live() && animal.brain.Level==level);
    for(int id=4;id<DzNight::Count;++id){
        DzNight::Enemy e;e.select(id);
        e.Level=1;auto easy=e.profile();
        e.Level=60;auto hard=e.profile();
        assert(hard.HP>easy.HP && hard.Damage>easy.Damage);
    }
    printf("PASS 10 biomes, 90 hunting groups, 180 roaming monsters, day/night and respawn\n");
}
