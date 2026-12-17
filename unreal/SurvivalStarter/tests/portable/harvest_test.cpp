#include "../../Source/SurvivalStarter/SurvivalHarvestModel.h"
#include <cassert>
#include <limits>
#include <iostream>

using namespace SurvivalHarvest;
using namespace SurvivalInventory;

/** Counts all items of a type across the actual bounded inventory model. */
static int Count(const Model& Pack,Item Type)
{
    int Total=0; for(int I=0;I<Slots;++I) if(Pack.Get(I).Type==Type) Total+=Pack.Get(I).Count;
    return Total;
}

/** Tests timing and invalid inputs at the exact original swing boundary. */
static void TestSwing()
{
    SwingGate Gate;
    assert(!Gate.Try(-1.) && !Gate.Try(NAN));
    assert(Gate.Try(0.) && !Gate.Try(.479) && Gate.Try(.48));
    assert(!Gate.Try(.8) && Gate.Try(1.));
}

/** Full standing-to-regrowing tree flow with partial pickups and atomic capacity failure. */
static void TestTree()
{
    Node Tree;
    Model Pack;
    assert(Tree.GetKind()==Kind::Tree && Tree.GetPhase()==Phase::Standing && Tree.GetRemaining()==3);
    assert(Tree.Strike(Tool::Pickaxe)==Result::WrongTool && Tree.GetRemaining()==3);
    assert(Tree.Collect(Pack)==Result::Empty);
    assert(Tree.Strike(Tool::Axe)==Result::Hit);
    assert(Tree.Strike(Tool::Axe)==Result::Hit);
    assert(Tree.Strike(Tool::Axe)==Result::Transition);
    assert(Tree.GetPhase()==Phase::Falling && Tree.GetTimer()==SettleSeconds);
    assert(Tree.Strike(Tool::Axe)==Result::Wait && Tree.Collect(Pack)==Result::Wait);
    Tree.Advance(-1.); Tree.Advance(NAN); assert(Tree.GetTimer()==SettleSeconds);
    Tree.Advance(1.); assert(Tree.GetPhase()==Phase::Falling);
    Tree.Advance(.5); assert(Tree.GetPhase()==Phase::Fallen && Tree.GetRemaining()==3);
    assert(Tree.Strike(Tool::Axe)==Result::Hit && Tree.GetLoot()==1);
    assert(Tree.Collect(Pack)==Result::Collected && Tree.GetPhase()==Phase::Fallen);
    assert(Count(Pack,Item::Wood)==1 && Count(Pack,Item::Bark)==1 && Count(Pack,Item::Branch)==1);
    assert(Tree.Collect(Pack)==Result::Empty);
    Tree.Strike(Tool::Axe); Tree.Strike(Tool::Axe);
    assert(Tree.GetPhase()==Phase::Debris && Tree.GetLoot()==2);
    assert(Tree.Strike(Tool::Axe)==Result::Empty);
    Model Full; Full.Add(Item::Stone,20);
    const int Weight=Full.Weight();
    assert(Tree.Collect(Full)==Result::Full && Full.Weight()==Weight && Tree.GetLoot()==2);
    assert(Tree.Collect(Pack)==Result::Collected && Tree.GetPhase()==Phase::Depleted);
    assert(Count(Pack,Item::Wood)==3 && Count(Pack,Item::Bark)==3 && Count(Pack,Item::Branch)==3);
    assert(Tree.GetTimer()==100. && Tree.Collect(Pack)==Result::Empty);
    Tree.Advance(99.); assert(Tree.GetPhase()==Phase::Depleted);
    Tree.Advance(1.,true); assert(Tree.GetPhase()==Phase::Depleted);
    Tree.Advance(.1); assert(Tree.GetPhase()==Phase::Standing && Tree.GetRemaining()==3);
}

/** Rock cycle: nine fragments, no early/duplicate credit, 60s regeneration. */
static void TestRock()
{
    Node Rock(Kind::Rock); Model Pack;
    assert(Rock.GetKind()==Kind::Rock && Rock.Strike(Tool::Axe)==Result::WrongTool);
    assert(Rock.Strike(Tool::Pickaxe)==Result::Hit);
    assert(Rock.Strike(Tool::Pickaxe)==Result::Hit);
    assert(Rock.Strike(Tool::Pickaxe)==Result::Transition && Pack.Weight()==0);
    assert(Rock.Collect(Pack)==Result::Wait);
    Rock.Advance(SettleSeconds);
    assert(Rock.GetPhase()==Phase::Debris && Rock.GetLoot()==9);
    Model MostlyFull; MostlyFull.Add(Item::Stone,15);
    assert(Rock.Collect(MostlyFull)==Result::Full && Count(MostlyFull,Item::Stone)==15);
    assert(Rock.Collect(Pack)==Result::Collected && Count(Pack,Item::Stone)==9);
    assert(Rock.Collect(Pack)==Result::Empty && Count(Pack,Item::Stone)==9);
    assert(Rock.GetTimer()==60.);
    Rock.Advance(59.); assert(Rock.GetPhase()==Phase::Depleted);
    Rock.Advance(1.); assert(Rock.GetPhase()==Phase::Standing && Rock.GetRemaining()==3);
}

/** All harvest materials have nonzero integer weights; atomic failure after a partial candidate add. */
static void TestAtomicBundle()
{
    Model Pack; Pack.Add(Item::Stone,19); // 1.5kg left: wood + bark fit, branch doesn't.
    Node Tree; Tree.Strike(Tool::Axe); Tree.Strike(Tool::Axe); Tree.Strike(Tool::Axe);
    Tree.Advance(2.); Tree.Strike(Tool::Axe);
    assert(UnitGrams(Item::Bark)==300 && UnitGrams(Item::Branch)==500);
    assert(Tree.Collect(Pack)==Result::Full && Count(Pack,Item::Wood)==0 && Count(Pack,Item::Bark)==0 && Tree.GetLoot()==1);
}

/** Runs portable lifecycle and inventory integration assertions. */
int main()
{
    TestSwing(); TestTree(); TestRock(); TestAtomicBundle();
    std::cout<<"Harvest lifecycle, cooldown and atomic inventory E2E: PASS\n";
}
