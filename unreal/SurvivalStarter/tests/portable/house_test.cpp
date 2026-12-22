#include "../../Source/SurvivalStarter/HousePlan.h"
#include "../../Source/SurvivalStarter/SurvivalWorldModel.h"
#include <cassert>
#include <iostream>
using namespace House50;
using P=SurvivalBuild::Piece;
struct Foot { double X,Y,HX,HY; };
/** Floor and roof must tile the entire footprint exactly once. */
static void CheckTiles(const std::vector<Foot>& tiles){
    assert(tiles.size()==15);
    for(int x=-250;x<250;x++)for(int y=-500;y<500;y++){
        int n=0;
        for(auto& t:tiles) if(std::abs(x+.5-t.X)<t.HX && std::abs(y+.5-t.Y)<t.HY) ++n;
        assert(n==1);
    }
}
int main(){
    const auto plan=Plan();
    std::vector<Foot> floors,roof,furniture;
    DzWorld::Snapshot a;
    assert(a.Story.Begin());
    int windows=0,doors=0,frames=0;
    for(const auto& item:plan){
        assert(Allowed(item.Type,item.Profile));
        DzWorld::Record r;
        r.Type=SurvivalBuild::Code(item.Type,item.Finish);
        r.Profile=item.Profile;
        r.At={item.X,item.Y,item.Base,item.Yaw};
        r.Lit=item.Type==P::Candelabra;
        a.Objects[0].push_back(r);
        auto def=SurvivalBuild::Definition(item.Type);
        if(Half(item.Profile)) def.Width*=.5;
        if(item.Yaw!=0) std::swap(def.Width,def.Depth);
        Foot box{double(item.X),double(item.Y),def.Width/2,def.Depth/2};
        if(item.Type==P::Floor) floors.push_back(box);
        else if(item.Type==P::Roof) roof.push_back(box);
        else if(SurvivalBuild::Frame(item.Type)){
            ++frames;if(item.Type==P::Window) ++windows;if(item.Type==P::Door) ++doors;
        }else{
            assert(std::abs(box.X)+box.HX<=235 && std::abs(box.Y)+box.HY<=485);
            for(const auto& o:furniture){
                if(std::abs(box.X-o.X)<box.HX+o.HX && std::abs(box.Y-o.Y)<box.HY+o.HY){
                    std::cerr<<"overlap "<<item.X<<" "<<item.Y<<" vs "<<o.X<<" "<<o.Y<<"\n";
                    assert(false);
                }
            }
            furniture.push_back(box);
        }
    }
    CheckTiles(floors);CheckTiles(roof);
    assert(frames==16 && windows==7 && doors==1);
    assert(!Allowed(P::Floor,RoofWest) && !Allowed(P::Window,Linen));
    DzWorld::Stream s;assert(a.Save(s));s.Reading=true;
    DzWorld::Snapshot b;assert(b.Save(s) && b.Objects[0].size()==plan.size());
    for(size_t i=0;i<plan.size();++i){
        auto r=b.Objects[0][i];
        assert(r.Profile==plan[i].Profile && r.Type==a.Objects[0][i].Type && r.Lit==a.Objects[0][i].Lit);
        assert(r.At.X==plan[i].X && r.At.Y==plan[i].Y && r.At.Yaw==plan[i].Yaw);
    }
    std::cout<<"PASS 500000 cm2 floor, 500000 cm2 ceiling, no gaps or duplicate tiles, "<<furniture.size()<<" nonoverlapping furnishings, "<<plan.size()<<" objects restored\n";
}
