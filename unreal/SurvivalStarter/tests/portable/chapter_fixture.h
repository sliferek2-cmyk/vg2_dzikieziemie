#pragma once
#include "../../Source/SurvivalStarter/SurvivalWorldModel.h"
#include <cassert>

/** Recreate the v1-v3 chapter layout for fixtures with plain buildings and no drops or nodes. */
static DzWorld::Stream LegacyChapter(DzWorld::Snapshot S,int Version) {
    assert(Version>=1 && Version<=3 && S.Objects[1].empty() && S.Objects[2].empty());
    DzWorld::Stream Data;
    assert(S.Save(Data) && Data.Words[0]==5);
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
