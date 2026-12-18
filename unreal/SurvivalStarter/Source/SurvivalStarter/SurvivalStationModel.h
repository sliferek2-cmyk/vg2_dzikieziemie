#pragma once
#include "SurvivalBuildModel.h"
#include <vector>
namespace DzStation {
/** Local coordinates in centimetres, measured up from ground level. */
struct Block {double X,Y,Z,W,D,H;bool Stone=false;};
/** Shared outlines used by the runtime and geometry bounds tests. */
inline std::vector<Block> Parts(SurvivalBuild::Piece Type){
    using SurvivalBuild::Piece;
    std::vector<Block> Out;
    switch(Type){
    case Piece::Storage:
        Out={{0,0,37,126,76,72},{0,0,79,130,80,10},{0,-39,65,16,2,20,true}};
        for(int X:{-46,46}) Out.push_back({double(X),-39,37,6,2,72,true});
        break;
    case Piece::Bed:
        Out={{0,0,15,88,174,14},{0,0,27,84,170,10},{0,57,36,64,32,8,true}};
        break;
    case Piece::Workshop:case Piece::Market:{
        const double W=Type==Piece::Market?175.:160.;
        const double H=Type==Piece::Market?100.:90.;
        for(int X:{-1,1}) for(int Y:{-1,1}) Out.push_back({X*(W/2-9),Y*31.,(H-10)/2,12,12,H-10});
        Out.push_back({0,0,H-5,W,80,10});
        Out.push_back({0,0,22,W-12,65,5,Type==Piece::Workshop});
        break;
    }
    case Piece::Pen:case Piece::Well:case Piece::Hearth:{
        const bool Fence=Type==Piece::Pen;
        const double W=Fence?175.:Type==Piece::Well?105.:80.;
        const double H=Fence?45.:Type==Piece::Well?90.:22.;
        for(int Sign:{-1,1}){
            Out.push_back({Sign*(W/2-6),0,H/2,12,W,H,!Fence});
            Out.push_back({0,Sign*(W/2-6),H/2,W-24,12,H,!Fence});
        }
        if(!Fence) Out.push_back({0,0,H*.25,W-24,W-24,H*.45});
        break;
    }
    case Piece::Field:
        for(int I=-3;I<=3;++I) Out.push_back({I*24.,0,4,19,170,8,true});
        break;
    case Piece::Door:Out={{0,0,107,99,13,214},{36,-7,98,8,2,9,true}};break;
    case Piece::Roof:
        for(int I=0;I<8;++I) Out.push_back({I*25.-87.5,0,7.5,24,200,15});
        break;
    default:break;
    }
    return Out;
}
}
