#include "SurvivalWorldModel.h"
#include "SurvivalEcology.h"
#include <cassert>
int main(){
    static DzEco::World w;w.seedHunts();
    DzWorld::Snapshot a;a.Story.Begin();
    for(int k=0;k<10;++k){
        assert(w.dens[w.patrols[k][4]].species==DzHabitat::NativeSpecies[k]);
        for(int i=0;i<16;++i){
            auto p=DzLoot::Spot(k,i);assert(DzHabitat::At(p.x,p.y)==k);
            for(int j=0;j<i;++j){
                auto q=DzLoot::Spot(k,j);
                assert(std::hypot(p.x-q.x,p.y-q.y)>500.);
            }
        }
        assert(a.Goods.gather(k,7,90));
        a.Goods.carcass(k,1,2,0);a.Goods.carcass(k,2,1,1);
        assert(a.Goods.stock[k][3]==3 && a.Goods.stock[k][4]==3 && a.Goods.stock[k][5]==1);
        a.Goods.stock[k][3]=DzLoot::Limit-1;
        a.Goods.carcass(k,2,0,0);assert(a.Goods.stock[k][3]==DzLoot::Limit);
    }
    for(int version:{10,16}){
        if(version==16)assert(a.Goods.gather(9,15,2));
        DzWorld::Stream data;assert(a.Save(data) && data.Words.front()==version);
        data.Reading=true;DzWorld::Snapshot b;assert(b.Save(data));
        for(int k=0;k<10;++k)assert(b.Goods.wait[k][7]==120);
        assert(b.Goods.wait[9][15]==(version==16?120:0));
    }
}
