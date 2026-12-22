#include "../../Source/SurvivalStarter/SurvivalWorldModel.h"
#include <cassert>
#include <iostream>
using namespace SurvivalBuild;
using SurvivalInventory::Item;
int main(){
    DzWorld::Snapshot original,loaded;
    assert(original.Story.Begin());
    {
        using namespace SurvivalHarvest;
        SurvivalInventory::Model pack; Node rock(Kind::Rock);
        for(int i=0;i<Hits;i++) rock.Strike(Tool::Pickaxe);
        rock.Advance(SettleSeconds);
        assert(pack.Add(Item::Wood,16)==16);
        assert(rock.Collect(pack)==Result::Full && !pack.Count(Item::Stone));
        assert(pack.RemoveType(Item::Wood,16));
        assert(rock.Collect(pack)==Result::Collected && pack.Count(Item::Clay)==3);
        assert(rock.Collect(pack)==Result::Empty && pack.Count(Item::Clay)==3);
    }
    assert(original.Pack.Add(Item::Gold,2)==2);
    assert(original.Pack.Add(Item::Clay,3)==3);
    int cases=0;
    for(int f=0;f<Finishes;f++) for(int id=0;id<int(Piece::Count);id++){
        auto kind=Piece(id);
        const int n=Code(kind,f);
        assert(ValidCode(n)&&n%Stride==id&&n/Stride==f);
        DzWorld::Record r;r.Type=n;original.Objects[0].push_back(r);
        SurvivalInventory::Model pack;
        assert(!Spend(pack,kind,f));
        int totals[37]{};
        for(int slot=0;slot<3;slot++){
            auto cost=Price(kind,f,slot);
            if(!cost.Amount)continue;
            assert(int(cost.Material)>0&&int(cost.Material)<37);
            assert(!totals[int(cost.Material)]);
            totals[int(cost.Material)]=cost.Amount;
            assert(pack.Add(cost.Material,cost.Amount)==cost.Amount);
        }
        assert(totals[int(Item::Gold)]==(f==6));
        assert(Available(pack,kind,f)==1);
        assert(Spend(pack,kind,f)&&!Spend(pack,kind,f));
        for(int i=1;i<=36;i++) assert(pack.Count(Item(i))==0);
        assert(Refund(pack,kind,f));
        for(int i=1;i<=36;i++) assert(pack.Count(Item(i))==totals[i]/2);
        ++cases;
    }
    DzWorld::Stream s;
    assert(original.Save(s));s.Reading=true;
    assert(loaded.Save(s));
    assert(loaded.Pack.Count(Item::Gold)==2&&loaded.Pack.Count(Item::Clay)==3);
    assert(loaded.Objects[0].size()==cases);
    for(int i=0;i<cases;i++) assert(loaded.Objects[0][i].Type==original.Objects[0][i].Type);
    assert(!ValidCode(-1)&&!ValidCode(45)&&!ValidCode(448));
    std::cout<<"OK "<<cases<<" recipes | costs, spend, refund, checkpoint round trip\n";
}
