#include "SurvivalLanProfile.h"
#include <cassert>
#include <iostream>

/** Encode a server frame after the mentor lesson with a distinct practice history. */
static DzWorld::Stream Owner(int Path){
    DzWorld::Snapshot A;
    assert(A.Story.Begin() && A.Story.Talk(A.Pack));
    if(Path==DzHero::Wood) A.Hero.Earn(Path,6,A.Story);
    else for(int I=0;I<6;++I) A.Hero.Earn(Path,1,A.Story);
    assert(!DzLan::Spend(A.Hero,A.Story,Path,false,1));
    assert(DzLan::Spend(A.Hero,A.Story,Path,false,0));
    assert(!DzLan::Spend(A.Hero,A.Story,Path,false,0));
    assert(DzLan::Spend(A.Hero,A.Story,Path,true,0));
    assert(!DzLan::Spend(A.Hero,A.Story,-1,true,0));
    assert(!DzLan::Spend(A.Hero,A.Story,4,false,0));
    A.Hero.Advance(Path==0?10:20);
    assert(DzLan::Spend(A.Hero,A.Story,5,false,0));
    assert(!DzLan::Spend(A.Hero,A.Story,5,false,0));
    A.Hero.Earn(Path,Path==0?5:1,A.Story);
    DzWorld::Stream Out;
    assert(DzLan::Transfer(Out,A));
    return Out;
}

/** Two owners reconnect in reverse order. Reject malformed or overspent updates atomically. */
int main(){
    auto A=Owner(DzHero::Wood),B=Owner(DzHero::Ore);
    DzWorld::Snapshot Guest,Host;
    assert(DzLan::Decode(B.Words,Guest) && DzLan::Decode(A.Words,Host));
    assert(Host.Hero.Mastery(0,0)==2 && Guest.Hero.Mastery(1,0)==1);
    auto Old=A.Words;
    Old.resize(Old.size()-60);
    Old.front()=2;
    DzWorld::Snapshot Legacy;
    assert(DzLan::Decode(Old,Legacy) && Legacy.Hero.Mastery(0,0)==1 && Legacy.Hero.Bonus(0)==6);
    auto Bad=A.Words;
    Bad.back()=1;
    assert(!DzLan::Decode(Bad,Guest));
    assert(Host.Hero.Level()==2 && Guest.Hero.Level()==3);
    assert(Host.Hero.Total()==10 && Guest.Hero.Total()==20);
    assert(Host.Hero.Attributes[0]==1 && Host.Hero.Attributes[1]==0);
    assert(Guest.Hero.Talents[1]==1 && Guest.Hero.Talents[0]==0);
    for(size_t N=0;N<A.Words.size();++N){
        std::vector<int> Short(A.Words.begin(),A.Words.begin()+N);
        assert(!DzLan::Decode(Short,Guest));
    }
    A.Words.push_back(1);
    assert(!DzLan::Decode(A.Words,Guest));
    A.Words.pop_back();
    A.Words.back()=3;
    assert(!DzLan::Decode(A.Words,Guest));
    A.Words.resize(DzLan::MaxWords+1);
    assert(!DzLan::Decode(A.Words,Guest));
    assert(Guest.Hero.Total()==20 && Guest.Hero.Attributes[1]==1);
    std::cout<<"PASS: personal frames, reversed joins, duplicate purchases, invalid rank and corrupt data\n";
}
