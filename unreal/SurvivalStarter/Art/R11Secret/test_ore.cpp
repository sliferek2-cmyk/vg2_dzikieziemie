#include "SurvivalHarvestModel.h"
#include <cassert>
#include <iostream>
using namespace SurvivalHarvest;
/** Existing authoritative lifecycle for both new deposit variants. */
void TestOre(Kind kind){
    Node n(kind);SurvivalInventory::Model bag;
    assert(n.Strike(Tool::Axe)==Result::WrongTool);
    for(int i=1;i<Hits;i++)assert(n.Strike(Tool::Pickaxe)==Result::Hit);
    assert(n.Strike(Tool::Pickaxe)==Result::Transition);
    assert(n.Collect(bag)==Result::Wait);
    n.Advance(SettleSeconds);assert(n.GetLoot()==RockFragments);
    assert(n.Collect(bag)==Result::Collected);
    assert(bag.Count(MineralItem(kind))==RockFragments);
    assert(n.GetLoot()==0&&n.Collect(bag)==Result::Empty);
    assert(n.GetPhase()==Phase::Depleted);
    n.Advance(RockRegrow,true);assert(n.GetPhase()==Phase::Depleted);
    n.Advance(1,false);assert(n.GetPhase()==Phase::Standing);
}
int main(){TestOre(Kind::Iron);TestOre(Kind::Copper);std::cout<<"PASS: iron/copper harvest, settle, collect once, occupied regrowth\n";}
