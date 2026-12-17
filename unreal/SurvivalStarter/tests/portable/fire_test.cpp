#include "../../Source/SurvivalStarter/SurvivalFireModel.h"
#include <cassert>
#include <limits>
#include <iostream>
using namespace SurvivalFire;
using SurvivalInventory::Item;
using SurvivalInventory::Model;
/** Verify wet fuel, shelter, limits and failure conservation. */
static void TestFuel(){
    Campfire F; Model P;
    assert(!F.Occupied() && !F.Feed(P,{}) && F.Light({})==Ignition::Empty);
    P.Add(Item::Wood,9);
    assert(F.Feed(P,{Weather::Rain}) && F.Read().Moisture==80);
    assert(F.Light({})==Ignition::Wet);
    F.Exposure({Weather::Snow,true},26);
    assert(F.Read().Moisture==15 && F.Light({Weather::Wind})==Ignition::Wind);
    assert(F.Light({Weather::Wind,true})==Ignition::Ready);
    assert(F.Light({})==Ignition::Burning);
    for(int I=0;I<8;++I) assert(F.Feed(P,{}));
    P.Add(Item::Wood,1);
    assert(!F.Feed(P,{}) && P.Count(Item::Wood)==1);
    F.Burn({},std::numeric_limits<double>::infinity());
    F.Exposure({},-1);
    assert(F.Read().Seconds==120);
    F.Burn({Weather::Wind},96);
    assert(F.Read().Logs==7 && F.Read().Seconds==120);
    F.Burn({},960);
    assert(!F.Occupied());
}
/** E2E interrupted cooking, relighting, failed delivery and exactly-once pickup. */
static void TestCooking(){
    Campfire F;Model P;int Eggs=0;
    assert(!F.Roast(Eggs)); Eggs=2;
    assert(F.Roast(Eggs) && !F.Roast(Eggs) && Eggs==1);
    P.Add(Item::Wood,2);
    F.Feed(P,{});F.Feed(P,{});F.Light({});
    F.Burn({},12);F.Exposure({Weather::Rain},18);F.Burn({},9);
    assert(F.Read().Cooked==12 && !F.Collect(P));
    F.Exposure({Weather::Rain},7);
    assert(F.Read().Seconds==0 && F.Occupied());
    F.Exposure({},60);assert(F.Light({})==Ignition::Ready);
    F.Burn({},8);F.Extinguish();
    P.Add(Item::Wood,29);P.Add(Item::Food,3);
    assert(!F.Collect(P) && P.Count(Item::Food)==3 && F.Read().HasEgg);
    assert(P.RemoveType(Item::Wood,1) && F.Collect(P));
    assert(!F.Collect(P) && P.Count(Item::Food)==5 && !F.Occupied());
}
/** Run all portable campfire tests. */
int main(){TestFuel();TestCooking();std::cout<<"Campfire PASS\n";}
