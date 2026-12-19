#include "SurvivalMineExplorationModel.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace DzMineExplore;
/** Closed, partially open, fully open, repeated request and invalid delta. */
void TestDoor(){
    Door d;d.Advance(50);assert(!d.Open()&&d.Progress==0);
    assert(d.Request());assert(!d.Request());
    d.Advance(.4);assert(!d.Open());
    d.Advance(-1);d.Advance(std::numeric_limits<double>::quiet_NaN());assert(!d.Open());
    d.Advance(.8);assert(d.Open());d.Advance(100);assert(d.Progress==1);
}
/** Partial-capacity repeated interactions retain stock and never duplicate. */
void TestCache(){
    Cache c;int capacity=3,total=0;
    auto accept=[&](Loot,int n){int got=std::min(n,capacity);capacity-=got;total+=got;return got;};
    auto a=c.Take(accept);assert(a.Iron==3&&a.Copper==0&&c.Remaining().Iron==1);
    a=c.Take(accept);assert(a.Iron==0&&a.Copper==0&&c.Remaining().Copper==2);
    capacity=3;a=c.Take(accept);assert(a.Iron==1&&a.Copper==2&&total==6);
    capacity=100;a=c.Take(accept);assert(a.Iron==0&&a.Copper==0&&total==6);
}
/** Guard nested interaction and invalid callback bounds. */
void TestReentrant(){
    Cache c;
    auto a=c.Take([&](Loot,int){auto b=c.Take([](Loot,int n){return n;});assert(!b.Iron&&!b.Copper);return -1;});
    assert(!a.Iron&&!a.Copper&&c.Remaining().Iron==4);
}
int main(){TestDoor();TestCache();TestReentrant();std::cout<<"PASS: one-way door, partial capacity, empty retry and reentrant cache guard\n";}
