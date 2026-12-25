#pragma once
#include "../../Source/SurvivalStarter/SurvivalWorldModel.h"
#include <cassert>

/** Rebuild a v5 fixture by removing precisely the v9 hero payload after the world records. */
inline DzWorld::Stream VersionFive(DzWorld::Snapshot S) {
    DzWorld::Stream Data, Hero;
    assert(S.Save(Data) && Data.Words.front()==9);
    S.Hero.Transfer(Hero,9);
    assert(Hero.Good && Hero.Words.size()==77 && Data.Words.size()>Hero.Words.size());
    const auto Tail=Data.Words.end()-Hero.Words.size();
    assert(std::equal(Hero.Words.begin(),Hero.Words.end(),Tail));
    Data.Words.erase(Tail,Data.Words.end());
    Data.Words.front()=5;
    return Data;
}

/** Recreate the v1-v3 chapter layout for fixtures with plain buildings and no drops or nodes. */
inline DzWorld::Stream LegacyChapter(DzWorld::Snapshot S,int Version) {
    assert(Version>=1 && Version<=3 && S.Objects[1].empty() && S.Objects[2].empty());
    auto Data=VersionFive(S);
    auto& W=Data.Words;
    W[0]=Version;
    W.erase(W.begin()+1); // No builder kit field until v4.
    auto End=W.size()-2; // Drop and resource counts.
    for(auto N=S.Objects[0].size();N>0;--N){
        assert(S.Objects[0][N-1].Type!=int(SurvivalBuild::Piece::Candelabra));
        assert(W[End-1]==0 && W[End-2]==0);
        W.erase(W.begin()+End-2,W.begin()+End); // Wear and profile.
        End-=7;
    }
    assert(W[End-1]==int(S.Objects[0].size()));
    Data.Reading=true;
    return Data;
}
