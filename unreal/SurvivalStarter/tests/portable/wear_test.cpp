#include "../../Source/SurvivalStarter/SurvivalWorldModel.h"
#include <cassert>
#include <iostream>
using namespace SurvivalBuild;
using SurvivalInventory::Item;
using SurvivalInventory::Model;

/** Every finish must use the paid core, never a currently selected variant. */
static void CheckPiece(Piece p,int f){
    const int limit=Strength(p,f);
    const auto core=Price(p,f,0);
    assert(limit>0 && limit<=320);
    if(f==6) assert(limit==Strength(p,0));
    int wear=0;
    for(bool axe:{false,true}){
        const auto step=Impact(p,f,axe);
        assert(step==16 || step==40);
        assert(Impact(p,f,!axe)!=step);
        assert(Strike(p,f,limit-1,axe,true)==limit-1);
        assert(Strike(p,f,limit-1,axe,false)==limit);
        assert(Strike(p,f,0,axe,false)==step);
    }
    Model pack;
    assert(pack.Add(Item::Gold,1)==1);
    wear=limit-1;
    assert(!Repair(pack,p,f,wear) && wear==limit-1);
    assert(pack.Add(core.Material,3)==3);
    assert(Repair(pack,p,f,wear) && wear==limit-1-(limit+1)/2);
    assert(Repair(pack,p,f,wear) && wear==0);
    assert(!Repair(pack,p,f,wear) && pack.Count(core.Material)==1);
    wear=limit;
    assert(!Repair(pack,p,f,wear) && pack.Count(core.Material)==1);
    assert(!Refund(pack,p,f,wear) && pack.Count(Item::Gold)==1);
    Model damaged;
    assert(Refund(damaged,p,f,limit/2));
    assert(damaged.Count(core.Material)==core.Amount*(limit-limit/2)/(2*limit));
    assert(Refund(damaged,p,f,limit-1));
    assert(damaged.Count(core.Material)==core.Amount*(limit-limit/2)/(2*limit));
}

/** Read v1-v3 records without consuming a word from the drop/resource lists. */
static void CheckSaves(){
    DzWorld::Snapshot a;
    assert(a.Story.Begin());
    DzWorld::Record r;
    r.Type=Code(Piece::Floor,6);r.Wear=80;
    a.Objects[0].push_back(r);
    DzWorld::Stream out;
    assert(a.Save(out) && out.Words[0]==5);
    for(int version:{1,2,3,4,5}){
        auto in=out;in.Reading=true;in.Words[0]=version;
        if(version<5) in.Words.erase(in.Words.end()-3);
        assert(in.Words[in.Words.size()-(version==5?4:3)]==80);
        if(version<4){in.Words.erase(in.Words.end()-3);in.Words.erase(in.Words.begin()+1);}
        DzWorld::Snapshot b;
        assert(b.Save(in) && b.Objects[0].size()==1 && b.Objects[0][0].Type==r.Type);
        assert(b.BuilderKit==(version<4));
        assert(b.Objects[0][0].Wear==(version>=4?80:0));
    }
    for(int n:{-1,120,9999}){
        auto in=out;in.Reading=true;in.Words[in.Words.size()-4]=n;
        DzWorld::Snapshot b;assert(!b.Save(in));
    }
    for(bool lit:{false,true}){
        DzWorld::Stream light;
        a.Objects[0][0].Type=Code(Piece::Candelabra,6);
        a.Objects[0][0].Lit=lit;
        assert(a.Save(light));light.Reading=true;
        DzWorld::Snapshot restored;
        assert(restored.Save(light) && restored.Objects[0][0].Lit==lit);
        assert(restored.Objects[0][0].Wear==80);
    }
    out.Words.pop_back();out.Reading=true;
    DzWorld::Snapshot b;assert(!b.Save(out));
}
int main(){
    for(int i=0;i<int(Piece::Count);++i) for(int f=0;f<Finishes;f++) CheckPiece(Piece(i),f);
    assert(Strength(Piece::Floor,1)==80 && Strength(Piece::Floor,2)==120);
    assert(Strength(Piece::Floor,3)==200 && Strength(Piece::Floor,4)==240 && Strength(Piece::Floor,5)==320);
    assert(Strength(Piece::Count,1)==0 && Strength(Piece::Floor,-1)==0);
    CheckSaves();
    std::cout<<"PASS 315 durability variants, impacts, supports, repair, salvage, checkpoint v1-v5, invalid wear\n";
}
