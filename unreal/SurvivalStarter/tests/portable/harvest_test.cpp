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

/** Test the exact contact frame, cancellation, late frames and distinct swing arcs. */
static void TestMotion()
{
    assert(Ease(-1)==0 && Ease(.5)==.5 && Ease(2)==1);
    assert(Bob(1.,0.).Side==0 && Bob(1.,1.).Side>0);
    assert(Stroke(Tool::Hands,.12).Pitch==0);
    for(auto T:{Tool::Axe,Tool::Pickaxe,Tool::Hammer}) {
        const double Hit=ContactTime(T);
        assert(Stroke(T,0.).Forward==0 && Stroke(T,Hit*.52).Pitch>0);
        assert((T==Tool::Axe || Stroke(T,Hit).Up<0) && Stroke(T,Hit).Forward>0 && Stroke(T,Hit).Pitch<0);
        assert(Stroke(T,SwingSeconds).Side==0);
        // The working stroke must travel right to left through impact, without reversing early.
        const double End=T==Tool::Hammer?.31:SwingSeconds;
        const double Finish=Hit+.34*(End-Hit);
        const auto Ready=Stroke(T,Hit*.52),Impact=Stroke(T,Hit),Past=Stroke(T,Finish);
        assert(Ready.Side>0 && Ready.Roll>0 && Impact.Side<0 && Past.Side<Impact.Side-18);
        assert(Past.Roll<Impact.Roll && Past.Yaw<Impact.Yaw);
        double Last=Ready.Side;
        for(int I=1;I<=80;++I) {
            const double Side=Stroke(T,Hit*.52+(Finish-Hit*.52)*I/80.).Side;
            assert(Side<=Last+1e-8);Last=Side;
        }
        assert(Stroke(T,End).Side==0 && Stroke(T,End).Roll==0);
        StrokeClock Clock;Clock.Begin(T,3.);
        assert(!Clock.Contact(3.+Hit-.001) && Clock.Contact(3.+Hit));
        assert(!Clock.Contact(4.));
        Clock.Begin(T,5.);Clock.Cancel();assert(!Clock.Contact(6.));
        Clock.Begin(T,7.);assert(Clock.Contact(8.) && !Clock.Contact(9.));
    }
    assert(ContactTime(Tool::Hammer)<ContactTime(Tool::Axe));
    assert(ContactTime(Tool::Axe)<ContactTime(Tool::Pickaxe));
}

/** Delayed mining at several frame rates with one payout and no hammer exploit. */
static void TestTimedMining()
{
    for(int Rate:{12,30,60,144}) {
        Node Rock(Kind::Rock);Model Pack;SwingGate Gate;StrokeClock Clock;
        assert(Rock.Strike(Tool::Hammer)==Result::WrongTool);
        for(int I=0;I<Hits;++I) {
            const double Now=I*.5;
            assert(Gate.Try(Now));Clock.Begin(Tool::Pickaxe,Now);
            int Events=0;
            for(int F=0;F<Rate/2;++F) {
                if(Clock.Contact(Now+double(F)/Rate)) {
                    assert(double(F)/Rate>=ContactTime(Tool::Pickaxe));
                    ++Events;Rock.Strike(Clock.Current);
                }
            }
            assert(Events==1 && Rock.GetRemaining()==Hits-I-1);
        }
        Rock.Advance(SettleSeconds);
        assert(Count(Pack,Item::Stone)==0 && Rock.Collect(Pack)==Result::Collected);
        assert(Count(Pack,Item::Stone)==RockFragments && Rock.Collect(Pack)==Result::Empty);
    }
}

/** Runs portable lifecycle and inventory integration assertions. */
int main()
{
    TestMotion(); TestTimedMining(); TestSwing(); TestTree(); TestRock(); TestAtomicBundle();
    std::cout<<"Harvest lifecycle, cooldown and atomic inventory E2E: PASS\n";
}
