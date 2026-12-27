#pragma once
#include "SurvivalWorldModel.h"

/** Same bounded player payload on disk and on the owner-only connection. */
namespace DzLan {
constexpr int Format=10;
constexpr int MaxWords=4096;
/** Transfer only personal progress, never world objects or a second player's state. */
inline bool Transfer(DzWorld::Stream& S,DzWorld::Snapshot& State){
    int Version=!S.Reading && DzWorld::Codec::UsesChain(State.Pack,State.Gear,State.Story)?4:3;
    if(!S.Reading && DzWorld::Codec::UsesShield(State.Pack,State.Gear))Version=5;
    if(!S.Reading && DzWorld::Codec::UsesHarness(State.Pack,State.Gear,State.Story))Version=6;
    if(!S.Reading && DzWorld::Codec::UsesRegional(State.Pack,State.Gear))Version=7;
    if(!S.Reading && State.Gear.ArmourCut)Version=8;
    if(!S.Reading && DzWorld::Codec::UsesHistorical(State.Pack,State.Gear))Version=9;
    if(!S.Reading && DzWorld::Codec::UsesHistorical(State.Pack,State.Gear,6))Version=10;
    S.Field(Version,1,Format);
    DzWorld::Codec::Player(S,State.Pack,State.Gear,State.Story,State.Look,SurvivalStory::LastStage,Version>=10?357:Version>=9?321:Version>=7?285:Version>=6?105:Version>=5?87:Version>=4?76:45);
    if(Version>=8)S.Field(State.Gear.ArmourCut,0,4);
    else if(S.Reading)State.Gear.ArmourCut=0;
    State.Hero.Transfer(S,Version+6);
    return S.Good && State.Story.GetMode()==SurvivalStory::Mode::Story &&
        S.Words.size()<=MaxWords && (!S.Reading || S.Offset==S.Words.size());
}
/** Decode into a candidate to prevent partial updates on invalid input. */
inline bool Decode(const std::vector<int>& Words,DzWorld::Snapshot& Out){
    if(Words.empty() || Words.size()>MaxWords) return false;
    DzWorld::Stream In;
    In.Words=Words;
    In.Reading=true;
    DzWorld::Snapshot Candidate;
    if(!Transfer(In,Candidate)) return false;
    Out=Candidate;
    return true;
}
/** Only the server spends points. Expected rank makes retries idempotent. */
inline bool Spend(DzHero::Progress& P,const SurvivalStory::Model& Story,int Row,bool Attribute,int Expected){
    if(!Attribute && Row>=4 && Row<8)return P.Explore(Row-4,Expected,Story);
    if(Row<0 || Row>=DzHero::Count || !DzHero::Discovered(Attribute?int(DzHero::Wood):Row,Story)) return false;
    if(Attribute) return Expected==P.Attributes[Row] && P.Invest(Row,Story);
    return Expected==P.Talents[Row] && P.Train(Row);
}
}
