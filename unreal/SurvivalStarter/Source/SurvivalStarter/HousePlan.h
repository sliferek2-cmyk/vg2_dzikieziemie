#pragma once
#include "SurvivalBuildModel.h"
#include <vector>
namespace House50 {
using SurvivalBuild::Piece;
enum Shape { Plain, Narrow, Front, Back, Side, ShortSide, RoofWest, RoofEast, Ridge, WestEnd, EastEnd, RidgeEnd, WestStart, EastStart, RidgeStart, Linen, Furnished, Threshold, Last };
struct Part { Piece Type; int X,Y,Base,Yaw,Profile,Finish; };
/** Profiles are reserved for this scenario. Only narrow modules change the footprint. */
inline bool Half(int N){return N==Narrow || N==ShortSide || N==Ridge || N==RidgeStart || N==RidgeEnd;}
/** Limit saved profiles to their matching module family. */
inline bool Allowed(Piece P,int N){
    if(N==Plain) return true;
    if(N==Narrow) return P==Piece::Floor;
    if(N>=Front && N<=ShortSide) return SurvivalBuild::Frame(P);
    if(N>=RoofWest && N<=RidgeStart) return P==Piece::Roof;
    if(N==Linen) return P==Piece::Bed;
    if(N==Threshold) return P==Piece::Door;
    return N==Furnished && (P==Piece::Shelf || P==Piece::Table);
}
/** Ground-relative coordinates in cm. The long ridge runs along the Y axis. */
inline std::vector<Part> Plan(){
    using P=Piece;
    std::vector<Part> V;
    auto put=[&](P Type,int X,int Y,int Yaw=0,int Style=Plain,int Finish=0,int Bottom=20){
        V.push_back({Type,X,Y,Bottom,Yaw,Style,Finish});
    };
    for(int y=-400;y<=400;y+=200){
        for(int x:{-150,0,150}) put(P::Floor,x,y,0,x?Plain:Narrow,0,0);
        const bool Ends=std::abs(y)==400;
        put(!y?P::Door:Ends?P::Wall:P::Window,-250,y,90,!y?Threshold:Front);
        put(Ends?P::Wall:P::Window,250,y,90,Back);
        put(P::Roof,-150,y,0,y==-400?WestStart:y==400?WestEnd:RoofWest,0,240);
        put(P::Roof,150,y,0,y==-400?EastStart:y==400?EastEnd:RoofEast,0,240);
        put(P::Roof,0,y,0,y==-400?RidgeStart:y==400?RidgeEnd:Ridge,0,240);
    }
    for(int y:{-500,500}){
        put(P::Window,-150,y,0,Side);
        put(P::Wall,0,y,0,ShortSide);
        put(P::Wall,150,y,0,Side);
    }
    // West end dining space. Chairs face the table and leave a path by the wall.
    put(P::Table,0,-262,0,Furnished);
    for(int x:{-41,41}) put(P::Chair,x,-181);
    put(P::Bench,0,-346);
    put(P::Shelf,212,-310, -90,Furnished);
    put(P::Candelabra,-189,-419,90);
    put(P::Hearth,165,-86);
    put(P::Candelabra,86,-82,90);
    // Bedding, storage and a rug in the east wing.
    put(P::Bed,161,374,0,Linen);
    put(P::Bed,39,374,0,Linen);
    put(P::Storage,-166,417);
    put(P::Rug,-91,231);
    put(P::Candelabra,-191,129,90);
    put(P::Rack,191,148,90);
    put(P::Urn,196,250);
    put(P::Rug,-55,0);
    return V;
}
}
