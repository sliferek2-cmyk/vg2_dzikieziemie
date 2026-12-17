#include "../../Source/SurvivalStarter/SurvivalInventoryModel.h"
#include <cassert>
#include <climits>
#include <iostream>

/** Verify partial servings, invalid targets, double-clicks and stack depletion. */
static void TestMeals() {
    using namespace SurvivalInventory;
    assert(ServingGain(Item::Food,30,100)==25 && ServingGain(Item::Water,100,30)==30);
    assert(ServingGain(Item::Wood,10,10)==0 && ServingGain(Item::Food,99.6f,10)==0);
    Model Bag; double Ready=0;
    assert(Bag.Add(Item::Food,2)==2 && Bag.Add(Item::Water,1)==1);
    assert(!Bag.TakeServing(-1,100,0,0,0,Ready));
    assert(!Bag.TakeServing(0,0,10,10,0,Ready));
    assert(!Bag.TakeServing(1,100,10,100,0,Ready));
    assert(Bag.TakeServing(0,100,96,10,0,Ready)==4 && Ready==.8);
    assert(!Bag.TakeServing(0,100,10,10,.1,Ready) && Bag.Count(Item::Food)==1);
    assert(Bag.TakeServing(1,100,100,89,.8,Ready)==11 && Bag.Count(Item::Water)==0);
    assert(Bag.TakeServing(0,100,5,5,2,Ready)==25 && Bag.Weight()==0);
}

/** Tests all inventory-model methods and a conservation flow without Unreal. */
int main()
{
    TestMeals();
    using namespace SurvivalInventory;
    Model M;
    assert(UnitGrams(Item::Food)==250 && UnitGrams(Item::Water)==500 && UnitGrams(Item::Wood)==1000 && UnitGrams(Item::Stone)==1500);
    assert(UnitGrams(Item::None)==0 && UnitGrams(static_cast<Item>(99))==0);
    assert(M.Used()==0 && M.Weight()==0);
    assert(M.Get(-1).Count==0 && M.Get(12).Count==0);
    assert(M.Add(Item::Food,25)==25);
    assert(M.Get(0).Count==20 && M.Get(1).Count==5 && M.Used()==2);
    assert(M.Weight()==6250);
    assert(M.Add(Item::Stone,INT_MAX)==15);
    assert(M.Weight()==28750);
    assert(M.Add(Item::Stone,1)==0);
    assert(M.Add(Item::None,1)==0 && M.Add(Item::Food,-1)==0);
    assert(!M.Remove(0,21) && !M.Remove(-1,1) && !M.Remove(0,0));
    assert(M.Remove(0,20) && M.Get(0).Type==Item::None);
    assert(M.Move(1,0) && M.Get(0).Count==5 && M.Get(1).Count==0);
    assert(!M.Move(1,0) && !M.Move(0,0) && !M.Move(-1,0));
    const auto Weight=M.Weight();
    assert(M.Move(0,2) && M.Get(0).Type==Item::Stone && M.Get(2).Type==Item::Food && M.Weight()==Weight);
    Model N;
    assert(N.Add(Item::Food,25)==25 && !N.Move(1,0));
    assert(N.Remove(0,7) && N.Move(1,0) && N.Get(0).Count==18 && N.Get(1).Count==0);
    assert(N.Remove(0,1)&&N.Add(Item::Food,1)==1&&N.Get(0).Count==18);
    Model P; assert(P.Add(Item::Wood,1000)==30 && P.Weight()==30000);
    assert(P.Add(Item::Water,1)==0 && P.Remove(0,1) && P.Add(Item::Water,2)==2);
    Model S; assert(S.Add(Item::Food,20)==20 && S.Split(0) && S.Get(0).Count==10 && S.Get(1).Count==10);
    assert(S.Weight()==5000 && !S.Split(-1));
    for(int i=0;i<10;++i) {int j=0; while(j<Slots && S.Get(j).Count<2) ++j; assert(j<Slots && S.Split(j));}
    assert(S.Used()==Slots && S.Weight()==5000);
    assert(!S.Split(0) && S.Add(Item::Wood,1)==0);
    const int InitialMass=S.Weight();
    assert(S.MergeSpareStacks()==8 && S.Used()==4);
    assert(S.Weight()==InitialMass && S.Count(Item::Food)==20 && S.MergeSpareStacks()==0);
    Model Quick;
    assert(Quick.Add(Item::Water,5)==5 && Quick.Add(Item::Bark,6)==6);
    assert(Quick.Move(1,5) && Quick.Split(5) && Quick.Move(1,7));
    assert(Quick.MergeSpareStacks()==1 && Quick.Get(0).Type==Item::Water);
    assert(!Quick.Get(1).Count && Quick.Get(5).Count==6);
    std::cout << "Inventory and quick-slot conservation passed\n";
}
