#include "SurvivalWorldModel.h"
#include <cassert>
#include <set>
#include <string>
int main(){
    using namespace DzLoot;
    std::set<std::string> names;
    DzWorld::Snapshot game;
    game.Story.Begin();
    DzWorld::Stream old;assert(game.Save(old) && old.Words.front()==9);
    auto& bag=game.Goods;
    for(int k=0;k<DzHabitat::Count;++k){
        for(auto name:Goods[k])assert(names.insert(name).second);
        const auto c=DzHabitat::Centre(k);
        for(int j=0;j<DzHabitat::Count;++j){
            const auto d=DzHabitat::Centre(j);
            assert(Territory(k,d.x,d.y,d.x,d.y)==(j==k?k:-1));
            assert(Territory(k,c.x,c.y,d.x,d.y)==(j==k?k:-1));
        }
        assert(Territory(k,c.x,c.y,0,0)==-1 && Territory(k,0,0,c.x,c.y)==-1);
        for(int n=0;n<Nodes;++n){
            auto p=Spot(k,n);
            assert(DzHabitat::At(p.x,p.y)==k);
            assert(bag.gather(k,n,24) && !bag.gather(k,n,24));
        }
        assert(bag.stock[k][0]==Nodes/2 && bag.stock[k][1]==Nodes/2 && bag.stock[k][2]==Nodes);
        Bag fresh;
        for(int r=0;r<100;++r){
            assert(fresh.hunt(k,r)==(r<50?3:r<75?4:r<80?5:-1));
            Bag sample;assert(sample.gather(k,r%2,r));
            assert(sample.stock[k][2]==(r<25));
        }
        for(int j=0;j<10;++j)for(int i=3;i<6;++i)assert(fresh.stock[j][i]==(j==k?Chance[i]:0));
        assert(bag.hunt(k,79)==5);
    }
    assert(names.size()==60 && bag.hunt(-1,0)==-1);
    DzWorld::Stream data;assert(game.Save(data) && data.Words.front()==16);
    data.Reading=true;DzWorld::Snapshot restored;assert(restored.Save(data));
    DzWorld::Stream replay;assert(restored.Save(replay) && replay.Words==data.Words);
    for(int i=1;i<Delay;++i)restored.Goods.tick();
    assert(!restored.Goods.gather(4,0,0));
    restored.Goods.tick();assert(restored.Goods.gather(4,0,0));
    data.Offset=0;// The v16 cooldown table precedes the exploration bitmap.
    constexpr auto MapWords=DzExpedition::Chart::Side*DzExpedition::Chart::Side/16;
    data.Words[data.Words.size()-MapWords-1]=Delay+1;assert(!restored.Save(data));
    old.Reading=true;assert(restored.Save(old) && restored.Goods.empty());
}
