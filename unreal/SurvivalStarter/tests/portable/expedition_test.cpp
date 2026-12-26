#include "SurvivalWorldModel.h"
#include <cassert>
#include <cstring>
int main(){
    using namespace DzExpedition;
    for(int k=0;k<10;++k)for(int r=0;r<Recipes;++r){
        DzLoot::Bag b;
        for(auto& row:b.stock)for(int& n:row)n=6;
        auto initial=b;
        auto no=[](Item){return false;};
        assert(make(b,k,r,no)==Result::Full && !std::memcmp(&initial,&b,sizeof(b)));
        for(int i=0;i<6;++i)if(Cost[r][i]){
            auto trial=b;trial.stock[k][i]=Cost[r][i]-1;
            auto before=trial;
            assert(make(trial,k,r,no)==Result::Missing && !std::memcmp(&before,&trial,sizeof(b)));
        }
        SurvivalInventory::Model pack;
        const auto output=Products[k][r];
        assert(make(b,k,r,[&](Item product){return pack.Add(product,1)==1;})==Result::Done);
        assert(pack.Count(output)==1);
        if(!r)assert(SurvivalInventory::IsWeapon(output));
        for(int j=0;j<10;++j)for(int i=0;i<6;++i)assert(b.stock[j][i]==6-(k==j?Cost[r][i]:0));
    }
    DzWorld::Snapshot a;
    a.Story.Begin();
    auto& c=a.Exploration;
    assert(!c.visible(0,0));
    c.explore(0,0);
    int known=c.known;
    assert(c.visible(0,8000) && !c.visible(0,10000));
    c.explore(0,0);assert(known==c.known);
    c.explore(50000,-50000);
    assert(c.seen(0,0) && !c.seen(255,255) && known<c.known);
    c.explore(-50000,50000);assert(c.seen(255,255));
    a.Goods.stock[4][1]=13;
    DzWorld::Stream saved;assert(a.Save(saved) && saved.Words[0]==11);
    saved.Reading=true;DzWorld::Snapshot b;
    assert(b.Save(saved) && b.Goods.stock[4][1]==13 && b.Exploration.known==c.known);
    assert(!std::memcmp(b.Exploration.bits,c.bits,sizeof(c.bits)));
    saved.Offset=0;saved.Words.back()=65536;assert(!b.Save(saved));
    saved.Offset=0;saved.Good=true;saved.Words.resize(saved.Words.size()-4096);saved.Words[0]=10;
    assert(b.Save(saved) && !b.Exploration.known && b.Goods.stock[4][1]==13);
}
