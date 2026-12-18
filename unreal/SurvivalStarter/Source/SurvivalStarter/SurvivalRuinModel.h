#pragma once
#include <algorithm>
#include <cstdlib>
#include <array>
#include <cstdint>
#include <vector>
#include <string_view>

/** Portable, centimetre-scale ruin kit. No engine state or random global state. */
namespace DzRuin {
constexpr int Tile=300, Storey=300, Thickness=28, DoorWidth=180, DoorHeight=240;
enum class Kind { Watchtower, Chapel, Manor, Fort, Catacomb, Sanctuary, Count };
enum class Surface { Stone, Timber, Cache };
enum class AnchorType { Entrance, Cache, Ladder, Clue };
struct Point { int X=0,Y=0,Z=0; };
struct Box { Point Center, Size; Surface Material; };
struct Anchor { AnchorType Type; Point Position; };
struct Plan { std::vector<std::string_view> Ground, Upper; };
struct Layout { std::vector<Box> Parts; std::vector<Anchor> Anchors; };

/** Both levels share the local origin; e=entrance west, c=cache, r=roofed room,
 * h=hall, s=stair (two consecutive cells), u=upper stair landing, k=clue.
 * A dot is open terrain. Other letters are walkable rooms. */
inline Plan Blueprint(Kind K) {
    switch(K) {
        case Kind::Watchtower: return {{"essaa","h..ac","hhhhh"},{"...ua","...ac"}};
        case Kind::Chapel: return {{"..c..","ehhhk","..r.."},{}};
        case Kind::Manor: return {{"ehhrr","h.c.r","hhhhh","..c.."},{}};
        case Kind::Fort: return {{"essaaa","h..acc","hhhhhh","h.c..h","hhhhhh"},{"...uaa","...a.c","...aaa"}};
        case Kind::Catacomb: return {{"err..","..r.c","..rrr","..r..","..k.."},{}};
        case Kind::Sanctuary: return {{"..c..","ehhhk","..h.h","..hhh","....c"},{}};
        default:return {};
    }
}
/** Safe tile lookup also handles ragged row lengths and negative offsets. */
inline char Cell(const std::vector<std::string_view>& Rows,int X,int Y) {
    if(Y<0 || Y>=static_cast<int>(Rows.size()) || X<0 || X>=static_cast<int>(Rows[Y].size())) return '.';
    return Rows[Y][X];
}
/** Stable bounded hash for the broken wall-cap profile, independent of global RNG. */
inline unsigned Sample(unsigned Seed,int X,int Y,int Z,int Side) {
    std::uint32_t N=Seed^((std::uint32_t(X)+1u)*73856093u)^((std::uint32_t(Y)+1u)*19349663u)
        ^((std::uint32_t(Z)+1u)*83492791u)^(std::uint32_t(Side)*2654435761u);
    N^=N>>16;N*=0x7feb352du;N^=N>>15;N*=0x846ca68bu;return N^(N>>16);
}
/** Append an axis-aligned solid part with positive extent. */
inline void Add(Layout& L,Point P,Point D,Surface M=Surface::Stone) {
    if(D.X>0 && D.Y>0 && D.Z>0) L.Parts.push_back({P,D,M});
}
/** Edge in cell-local coordinates. East/west use Y as their tangent. */
inline Point Edge(int X,int Y,int Z,int Side,int Along,int Height) {
    return {X*Tile+(Side==0?0:Side==1?Tile:Along),
            Y*Tile+(Side==2?0:Side==3?Tile:Along),Z+Height};
}
/** A single wall strip; no collision hull spans a doorway. */
inline void Strip(Layout& L,int X,int Y,int Z,int Side,int Along,int Width,int Bottom,int Top) {
    Add(L,Edge(X,Y,Z,Side,Along,(Bottom+Top)/2),
        {Side<2?Thickness:Width,Side<2?Width:Thickness,Top-Bottom});
}
/** A boundary/internal wall: masonry base, broken cap or a full-height clear doorway. */
inline void Wall(Layout& L,int X,int Y,int Z,int Side,bool Door,bool Full,unsigned Seed) {
    if(Door) {
        const int Jamb=(Tile-DoorWidth)/2;
        Strip(L,X,Y,Z,Side,Jamb/2,Jamb,0,Storey);
        Strip(L,X,Y,Z,Side,Tile-Jamb/2,Jamb,0,Storey);
        Strip(L,X,Y,Z,Side,Tile/2,DoorWidth,DoorHeight,Storey);
        return;
    }
    const int Base=Full?Storey:210;
    Strip(L,X,Y,Z,Side,Tile/2,Tile,0,Base);
    if(!Full) for(int I=0;I<3;++I) {
        const int Rise=24+static_cast<int>(Sample(Seed,X,Y,Z,Side*3+I)%67);
        Strip(L,X,Y,Z,Side,50+I*100,100,Base,Base+Rise);
    }
}
/** Chest geometry is a static prop; Anchor is consumed by a future authoritative loot actor. */
inline void Chest(Layout& L,int X,int Y,int Z) {
    const Point P{X*Tile+247,Y*Tile+247,Z};
    Add(L,{P.X,P.Y,P.Z+24},{72,48,48},Surface::Cache);
    Add(L,{P.X,P.Y,P.Z+52},{78,54,8},Surface::Timber);
    for(int D:{-24,24}) Add(L,{P.X+D,P.Y,P.Z+58},{8,54,4},Surface::Stone);
    L.Anchors.push_back({AnchorType::Cache,{P.X,P.Y,P.Z+58}});
}
/** Two tiles of 20 solid steps: 15 cm rise, 30 cm tread. Width clears the door. */
inline void Stairs(Layout& L,int X,int Y) {
    for(int I=0;I<20;++I) {
        const int Height=15*(I+1);
        // Solid risers stacked as adjacent columns, no collision undercut.
        Add(L,{X*Tile+15+I*30,Y*Tile+Tile/2,Height/2},{30,DoorWidth,Height});
    }
}
/** Ladder marker and wooden model on a wall, not a climbable gameplay component yet. */
inline void Ladder(Layout& L,int X,int Y,int Z) {
    const int PX=X*Tile+Tile-36,PY=Y*Tile+Tile/2;
    for(int Offset:{-34,34}) Add(L,{PX,PY+Offset,Z+150},{12,10,300},Surface::Timber);
    for(int I=0;I<10;++I) Add(L,{PX,PY,Z+20+I*28},{12,66,8},Surface::Timber);
    L.Anchors.push_back({AnchorType::Ladder,{PX-60,PY,Z}});
}
/** Decide whether a shared edge gets a doorway, solid wall or continuous room. */
inline int Partition(char A,char B,bool AlongStair) {
    if(A=='s'||B=='s') return AlongStair?0:2;
    if(A==B && A!='c' && A!='k') return 0;
    return 1;
}
/** Build a single storey; only one owner emits each shared wall. */
inline void Level(Layout& L,const Plan& P,int Z,unsigned Seed) {
    const auto& Rows=Z==0?P.Ground:P.Upper;
    constexpr int DX[]={-1,1,0,0},DY[]={0,0,-1,1};
    for(int Y=0;Y<static_cast<int>(Rows.size());++Y) for(int X=0;X<static_cast<int>(Rows[Y].size());++X) {
        const char A=Cell(Rows,X,Y); if(A=='.') continue;
        Add(L,{X*Tile+Tile/2,Y*Tile+Tile/2,Z-10},{Tile,Tile,20});
        if(A=='e') L.Anchors.push_back({AnchorType::Entrance,{X*Tile-80,Y*Tile+Tile/2,Z}});
        if(A=='c') Chest(L,X,Y,Z);
        if(A=='k') L.Anchors.push_back({AnchorType::Clue,{X*Tile+Tile/2,Y*Tile+Tile/2,Z}});
        if(A=='s' && Cell(Rows,X-1,Y)!='s') Stairs(L,X,Y);
        // Roof preserves a low-light exploration room; never covers a staircase.
        if(A=='r' && Cell(P.Upper,X,Y)=='.' && Z==0)
            Add(L,{X*Tile+Tile/2,Y*Tile+Tile/2,Z+Storey-10},{Tile,Tile,20});
        for(int Side=0;Side<4;++Side) {
            const char B=Cell(Rows,X+DX[Side],Y+DY[Side]);
            if(B=='.') {
                const bool Opening=(A=='e'||A=='u')&&Side==0;
                // Wall under an upper floor is full height; damaged exterior otherwise.
                Wall(L,X,Y,Z,Side,Opening,A=='r'||Cell(P.Upper,X,Y)!='.'||A=='s',Seed);
            } else if(Side==1||Side==3) {
                const int Part=Partition(A,B,Side==1);
                if(Part!=0) Wall(L,X,Y,Z,Side,Part==1,true,Seed);
            }
        }
        // Optional wood prop, intentionally separate from the traversable stairs.
        if(Z==0&&A=='a'&&Cell(Rows,X+1,Y)=='.'&&Cell(P.Upper,X,Y)!='.') Ladder(L,X,Y,Z);
    }
}
/** Generate geometry and world-placement anchors with no side effects. */
inline Layout Build(Kind K,unsigned Seed) {
    Layout L;const auto P=Blueprint(K);Level(L,P,0,Seed);Level(L,P,Storey,Seed);return L;
}
/** Query point versus open interior of a solid. Useful for geometry clearance checks. */
inline bool Contains(const Box& B,Point P) {
    return 2*std::abs(P.X-B.Center.X)<B.Size.X && 2*std::abs(P.Y-B.Center.Y)<B.Size.Y &&
        2*std::abs(P.Z-B.Center.Z)<B.Size.Z;
}
}
