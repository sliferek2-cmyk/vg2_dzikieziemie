#pragma once
#include "SurvivalBuildModel.h"
#include <vector>
namespace DzStation {
/** Local coordinates in centimetres, measured up from ground level. */
struct Block {double X,Y,Z,W,D,H;bool Stone=false; int Finish=0;};
/** Shared outlines used by the runtime and geometry bounds tests. */
inline std::vector<Block> Parts(SurvivalBuild::Piece Type){
    using SurvivalBuild::Piece;
    std::vector<Block> Out;
    switch(Type){
    case Piece::Candelabra:
        Out={{0,0,6,46,46,12,true},{0,0,64,10,10,104},{0,0,111,84,11,8,false,1}};
        for(int I:{-1,0,1}){
            Out.push_back({I*34.,0,119,15,15,8,false,1});
            Out.push_back({I*34.,0,136,9,9,26,false,4});
            Out.push_back({I*34.,0,151,3,3,5,false,1});
        } break;
    case Piece::Rug:
        Out={{0,0,1,156,112,2,false,3},{0,0,2.4,139,95,.8,false,1},{0,0,3,132,88,.8,false,3}};
        for(int I:{-1,0,1}) Out.push_back({I*39.,0,3.7,18,18,.5,false,1});
        break;
    case Piece::Banner:
        Out={{0,0,5,48,48,10,true},{0,0,92,9,9,184},{0,0,172,116,8,8,false,1},{0,-7,115,98,4,108,false,3},{0,-10,116,15,2,106,false,1},{0,-10,130,96,2,12,false,1}};
        break;
    case Piece::Urn:
        Out={{0,0,6,32,32,12,false,2},{0,0,20,42,42,16,false,2},{0,0,50,53,53,44,false,2},{0,0,75,42,42,6,false,1},{0,0,87,27,27,18,false,2},{0,0,99,36,36,6,false,2}};
        for(int I:{-1,1}) Out.push_back({I*29.,0,65,6,11,29,false,1});
        break;
    case Piece::Mosaic:
        Out={{0,0,1,154,154,2,true}};
        for(int X=-2;X<=2;++X)for(int Y=-2;Y<=2;++Y)
            Out.push_back({X*30.,Y*30.,4,29,29,4,true,(std::abs(X)+std::abs(Y))%2?5:1});
        break;
    case Piece::Obelisk:
        for(int I=0;I<4;++I) Out.push_back({0,0,7.+14*I,68.-8*I,68.-8*I,14,true});
        Out.push_back({0,0,111,31,31,110,true});
        Out.push_back({0,0,170,42,42,8,false,1});
        Out.push_back({0,0,179,22,22,10,true});break;
    case Piece::Basin:
        Out={{0,0,7,62,62,14,true},{0,0,47,24,24,66,true},{0,0,85,94,94,10,true}};
        for(int I:{-1,1}){
            Out.push_back({I*43.,0,97,8,94,14,true});
            Out.push_back({0,I*43.,97,78,8,14,true});
        } break;
    case Piece::Throne:
        Out={{0,0,23,86,86,46},{0,0,51,86,86,10,false,3},{0,38,103,88,10,110},{0,30,102,65,6,83,false,3},{0,38,152,95,16,10,false,1}};
        for(int I:{-1,1}) {
            Out.push_back({I*39.,0,67,14,94,22});
            Out.push_back({I*39.,-39,80,14,16,6,false,1});
        } break;
    case Piece::Totem:
        Out={{0,0,8,68,68,16,true},{0,0,82,28,28,132},{0,0,131,56,48,48},{0,0,101,94,18,12},{0,0,160,63,54,10,false,1},{0,-28,123,12,10,16,false,2}};
        for(int I:{-1,1})Out.push_back({I*15.,-26,137,12,6,9,true,5});
        break;


    case Piece::Floor:
        for(int I=0;I<8;++I) Out.push_back({I*25.-87.5,0,10,24.8,200,20});
        break;
    case Piece::Wall:case Piece::LowWall:{
        const double H=Type==Piece::Wall?220.:105.;
        for(int I=0;I<8;++I) Out.push_back({I*25.-87.5,0,H*.5,24.7,14,H});
        for(int I:{-1,1}) Out.push_back({0,I*8.5,H*.75,200,3,12});
        for(int I:{-1,1}) Out.push_back({0,I*8.5,H*.22,200,3,12});
        break;}
    case Piece::Fence:case Piece::Palisade:{
        const bool Tall=Type==Piece::Palisade;
        for(int I=0;I<(Tall?10:4);++I){
            const double H=Tall?190.-(I%3)*7:100.;
            Out.push_back({Tall?I*20.-90.:I*62.-93.,0,H*.5,Tall?18.:14.,14,H});
        }
        for(int I:{0,1}) Out.push_back({0,-8.5,(Tall?40.:26.)+I*(Tall?99.:51.),200,3,14});
        break;}
    case Piece::StoneWall:case Piece::LowStone:case Piece::Battlement:{
        const int Rows=Type==Piece::StoneWall?6:3;
        const double Step=(Type==Piece::StoneWall?220.:105.)/Rows;
        for(int J=0;J<Rows;++J) for(int I=0;I<4;++I)
            Out.push_back({I*50.-75.,0,(J+.5)*Step,49.85,31.-(I+J)%2,Step-.13,true});
        if(Type==Piece::Battlement) for(int I:{-1,0,1}) Out.push_back({I*80.,0,120,40,33,30,true});
        break;}
    case Piece::Paving:
        for(int X=0;X<3;++X)for(int Y=0;Y<3;++Y) Out.push_back({(X-1)*200./3,(Y-1)*200./3,10,66.45,66.45,20,true});
        break;
    case Piece::Window:case Piece::StoneWindow:{
        const bool Rock=Type==Piece::StoneWindow;
        const double D=Rock?28.:18.;
        Out={{0,0,42,200,D,84,Rock},{0,0,196,200,D,48,Rock},{0,0,87,122,D+4,6,Rock}};
        for(int I:{-1,1}) Out.push_back({I*78.,0,128,44,D,88,Rock});
        if(!Rock) Out.push_back({0,0,130,6,12,84});
        break;}
    case Piece::Portal:case Piece::StoneArch:{
        const bool Rock=Type==Piece::StoneArch;
        const double D=Rock?32.:22.;
        Out={{-84,0,99,32,D,198,Rock},{84,0,99,32,D,198,Rock},{0,0,209,200,D,22,Rock}};
        for(int I:{-1,1}) Out.push_back({I*62.,0,192,12,D,12,Rock});
        break;}
    case Piece::Grille:
        for(int I=-4;I<=4;++I) Out.push_back({I*23.,0,110,10,12,196});
        for(int I:{0,1}) Out.push_back({0,0,6.+208*I,200,18,12});
        break;
    case Piece::Column:
        Out={{0,0,110,24,24,196},{0,0,6,36,36,12,true},{0,0,214,36,36,12}};
        break;
    case Piece::StoneDoor:
        Out={{-76,0,101,48,32,202,true},{76,0,101,48,32,202,true},{0,0,211,200,32,18,true},{0,0,101,104,10,202}};
        break;
    case Piece::Table:case Piece::Bench:case Piece::Chair:{
        const auto D=SurvivalBuild::Definition(Type);
        const double H=Type==Piece::Table?76.:48.;
        for(int I:{-1,1})for(int J:{-1,1}) Out.push_back({I*(D.Width/2-9),J*(D.Depth/2-9),H/2-4,9,9,H-8});
        Out.push_back({0,0,H-4,D.Width,D.Depth,8});
        if(Type==Piece::Chair) {
            for(int I:{-1,1})Out.push_back({I*21.,23,73,8,8,50});
            Out.push_back({0,23,87,34,7,18});
        }
        break;}
    case Piece::Shelf:
        for(int I:{-1,1}) Out.push_back({I*66.,0,85,8,38,170});
        for(int I=0;I<4;++I) Out.push_back({0,0,12.+I*51.,124,38,8});
        break;
    case Piece::Rack:
        for(int I:{-1,1}) {Out.push_back({I*58.,0,67,10,10,134});Out.push_back({I*58.,0,4,18,55,8});}
        for(int I:{0,1}) Out.push_back({0,0,26.+99*I,106,9,12});
        for(int I=-2;I<=2;++I) Out.push_back({I*18.,-11,126,5,20,5});
        break;
    case Piece::Trough:case Piece::Planter:{
        const bool Box=Type==Piece::Planter;
        const double W=Box?140.:148.,D=Box?75.:56.,H=Box?50.:58.;
        Out.push_back({0,0,H-27,W,D,6});
        for(int I:{-1,1}){
            Out.push_back({I*(W/2-3),0,H-12,6,D,24});
            Out.push_back({0,I*(D/2-3),H-12,W-12,6,24});
            Out.push_back({I*(W/2-23),0,(H-30)*.5,12,D,H-30});
        }
        if(Box) Out.push_back({0,0,36,128,63,14,true});
        break;}
    case Piece::Woodpile:
        for(int I:{-1,1})Out.push_back({I*48.,0,5,14,75,10});
        for(int I=0;I<4;++I)for(int J=0;J<4-I;++J)Out.push_back({0,(J-1.5+I*.5)*18,19.+18*I,140,17,17});
        break;
    case Piece::Drying:
        for(int I:{-1,1}){
            Out.push_back({I*70.,0,82,10,10,164});
            Out.push_back({I*70.,0,5,15,78,10});
        }
        for(int I=0;I<4;++I)Out.push_back({0,0,40.+40*I,130,7,8});
        break;
    case Piece::Cart:
        Out={{-24,0,44,115,74,8},{-77,0,70,9,74,44},{-59,0,20,10,14,40}};
        for(int I:{-1,1}){
            Out.push_back({-20,I*34.,67,106,6,38});
            Out.push_back({28,I*21.,38,106,7,7});
            Out.push_back({-5,I*43.,24,48,10,26,true});
            Out.push_back({-5,I*43.,24,26,10,48,true});
            Out.push_back({-5,I*48.,24,12,2,12});
        }
        break;


    case Piece::Door:
        Out={{-76,0,101,48,16,202},{76,0,101,48,16,202},{0,0,211,200,16,18},{0,0,101,104,8,202}};
        break;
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
    case Piece::Roof:
        for(int I=0;I<8;++I) Out.push_back({I*25.-87.5,0,7.5,24,200,15});
        break;
    default:break;
    }
    return Out;
}
}
