#include "../../Source/SurvivalStarter/SurvivalRuinModel.h"
#include <cassert>
#include <iostream>
#include <set>
#include <tuple>
#include <queue>
#include <sstream>
using namespace DzRuin;

/** Test the primitive geometry, deterministic hash and partition rules. */
static void Units() {
    assert(Cell({"ab"},1,0)=='b' && Cell({"ab"},-1,0)=='.' && Cell({"ab"},2,0)=='.' && Cell({},0,0)=='.');
    assert(Sample(13,1,2,3,4)==Sample(13,1,2,3,4));
    assert(Sample(13,1,2,3,4)!=Sample(14,1,2,3,4));
    Layout L;Add(L,{0,0,0},{10,10,10});Add(L,{0,0,0},{0,10,10});
    assert(L.Parts.size()==1 && Contains(L.Parts[0],{0,0,0}) && !Contains(L.Parts[0],{5,0,0}));
    assert(Partition('s','h',false)==2 && Partition('s','s',true)==0 && Partition('h','h',true)==0 && Partition('h','c',true)==1);
    auto E=Edge(2,3,300,1,150,100);assert(E.X==900&&E.Y==1050&&E.Z==400);
    Wall(L,0,0,0,0,true,true,0);assert(L.Parts.size()==4);
    assert(!Contains(L.Parts.back(),{0,150,200}) && Contains(L.Parts.back(),{0,150,270}));
    assert(Build(Kind::Count,0).Parts.empty());
}
/** Test air clearance at a point in the generated solid layout. */
static bool Air(const Layout& L,Point P) {
    for(const auto& B:L.Parts) if(Contains(B,P)) return false;
    return true;
}
/** Sample standing-actor clearance along a horizontal corridor (84 cm diameter). */
static void Passage(const Layout& L,Point A,Point B) {
    const bool X=A.Y==B.Y;
    const int Len=std::abs(B.X-A.X)+std::abs(B.Y-A.Y);
    for(int I=0;I<=Len;I+=10) for(int Offset:{-42,0,42}) for(int H:{25,100,200}) {
        const int PX=A.X+(X?(B.X>=A.X?I:-I):Offset);
        const int PY=A.Y+(!X?(B.Y>=A.Y?I:-I):Offset);
        if(!Air(L,{PX,PY,A.Z+H})) {std::cerr<<"Blocked "<<PX<<","<<PY<<","<<A.Z+H<<" from "<<A.X<<","<<A.Y<<" to "<<B.X<<","<<B.Y<<"\n";std::abort();}
    }
}
/** Confirm every non-stair room is connected to its entry and that generated doorways really are clear. */
static void Reachable(const Layout& L,const std::vector<std::string_view>& Rows,int Z) {
    using XY=std::pair<int,int>;std::set<XY> Seen;std::queue<XY> Q;int Walkable=0;
    for(int Y=0;Y<static_cast<int>(Rows.size());++Y) for(int X=0;X<static_cast<int>(Rows[Y].size());++X) {
        char C=Cell(Rows,X,Y);if(C=='.'||C=='s') continue;++Walkable;
        if(C=='e'||C=='u') {
            Q.push({X,Y});Seen.insert({X,Y});
            Passage(L,{X*Tile-70,Y*Tile+150,Z},{X*Tile+150,Y*Tile+150,Z});
        }
    }
    while(!Q.empty()) {
        auto [X,Y]=Q.front();Q.pop();
        for(const auto& D:std::array<XY,4>{{{-1,0},{1,0},{0,-1},{0,1}}}) {
            int NX=X+D.first,NY=Y+D.second;char C=Cell(Rows,NX,NY);
            if(C=='.'||C=='s') continue;
            Passage(L,{X*Tile+150,Y*Tile+150,Z},{NX*Tile+150,NY*Tile+150,Z});
            if(Seen.insert({NX,NY}).second) Q.push({NX,NY});
        }
    }
    assert(static_cast<int>(Seen.size())==Walkable);
}
/** Traverse stair tread centers with standing clearance and verify the final landing is level. */
static void StairFlow(const Layout& L,const Plan& P) {
    if(P.Upper.empty()) return;
    assert(Cell(P.Ground,1,0)=='s'&&Cell(P.Ground,2,0)=='s'&&Cell(P.Upper,3,0)=='u');
    Passage(L,{150,150,0},{290,150,0});
    for(int I=0;I<20;++I) {
        int X=315+I*30,Z=15*(I+1);
        for(int Offset:{-42,0,42}) {
            assert(!Air(L,{X,150+Offset,Z-3}));
            for(int H:{10,100,200}) assert(Air(L,{X,150+Offset,Z+H}));
        }
    }
    Passage(L,{900,150,300},{1050,150,300});
}
/** Stable geometry digest, including dimensions, positions and material groups. */
static std::string Fingerprint(const Layout& L) {
    std::ostringstream S;
    for(const auto& B:L.Parts) S<<B.Center.X<<','<<B.Center.Y<<','<<B.Center.Z<<','<<B.Size.X<<','<<B.Size.Y<<','<<B.Size.Z<<','<<static_cast<int>(B.Material)<<';';
    for(const auto& A:L.Anchors) S<<static_cast<int>(A.Type)<<','<<A.Position.X<<','<<A.Position.Y<<','<<A.Position.Z<<';';
    return S.str();
}
/** Whole library regression: six unique layouts, seeds, connected rooms, anchors and collision clearance. */
static void Library() {
    std::set<std::string> Shapes;
    for(int I=0;I<static_cast<int>(Kind::Count);++I) {
        auto K=static_cast<Kind>(I);auto P=Blueprint(K); auto L=Build(K,23);
        assert(!L.Parts.empty() && L.Parts.size()<400 && Shapes.insert(Fingerprint(L)).second);
        assert(Fingerprint(L)==Fingerprint(Build(K,23)) && Fingerprint(L)!=Fingerprint(Build(K,24)));
        for(auto& B:L.Parts) assert(B.Size.X>0 && B.Size.Y>0 && B.Size.Z>0);
        int Entrance=0,Cache=0;
        for(auto& A:L.Anchors) {
            if(A.Type==AnchorType::Entrance) ++Entrance;
            if(A.Type==AnchorType::Cache) {++Cache;assert(Air(L,{A.Position.X,A.Position.Y,A.Position.Z+20}));}
        }
        assert(Entrance==1 && Cache>=1);
        Reachable(L,P.Ground,0);Reachable(L,P.Upper,Storey);StairFlow(L,P);
        std::cout<<"Variant "<<I<<": "<<L.Parts.size()<<" solids, "<<Cache<<" caches, "<<L.Anchors.size()<<" anchors PASS\n";
    }
}
/** Export the very same geometry used by the actor for the offline Blender review. */
static void Dump() {
    for(int I=0;I<static_cast<int>(Kind::Count);++I)
        for(const auto& B:Build(static_cast<Kind>(I),23).Parts)
            std::cout<<I<<','<<B.Center.X<<','<<B.Center.Y<<','<<B.Center.Z<<','<<B.Size.X<<','<<B.Size.Y<<','<<B.Size.Z<<','<<static_cast<int>(B.Material)<<'\n';
}
/** Run regression or produce an offline geometry artifact. */
int main(int Argc,char**) {if(Argc>1) Dump();else {Units();Library();}}
