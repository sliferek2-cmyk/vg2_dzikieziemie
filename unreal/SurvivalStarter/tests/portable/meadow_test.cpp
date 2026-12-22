/** Check resource coverage, terrain contact and clear corridors across the full valley. */
#include "../../Source/SurvivalStarter/SurvivalValleyModel.h"
#include "../../Source/SurvivalStarter/SurvivalWorldModel.h"
#include <cassert>
#include <iostream>
using namespace DzValley;

/** Each sector has four additional independent, reachable sites. */
static void CheckSites(){
    int total[4]={};
    for(int i=0;i<10;++i) for(int j=0;j<10;++j){
        int seen=0;
        for(int k=0;k<4;++k){
            const auto p=Satellite(i,j,k);
            assert(Index(p.X)==i && Index(p.Y)==j && Inside(p.X,p.Y,2000));
            assert(std::min(std::abs(p.X),std::abs(p.Y))>2300 && std::hypot(p.X,p.Y)>3200);
            assert(std::hypot(p.X-Hub(i),p.Y-Hub(j))>2000);
            assert(NearSatellite(p.X,p.Y,1) && !MeadowAllowed(p.X,p.Y));
            assert(!NearSatellite(p.X+400,p.Y,310));
            assert(p.Type>=0 && p.Type<4);
            ++total[p.Type];seen|=1<<p.Type;
            for(int q=0;q<k;++q){
                const auto other=Satellite(i,j,q);
                assert(std::hypot(other.X-p.X,other.Y-p.Y)>2800);
            }
        }
        assert(seen==15);
    }
    for(int n:total) assert(n==100);
}

/** Match triangle barycentres, diagonal and grid vertices for positive and negative positions. */
static void CheckSurface(){
    const double d=Step/3.;
    for(int x=-Half;x<Half;x+=Step) for(int y=-Half;y<Half;y+=Step){
        const auto a=Height(x,y),b=Height(x+Step,y),c=Height(x,y+Step),e=Height(x+Step,y+Step);
        assert(std::abs(SurfaceZ(x,y)-a)<1.e-7);
        assert(std::abs(SurfaceZ(x+d,y+2*d)-(a+c+e)/3.)<1.e-7);
        assert(std::abs(SurfaceZ(x+2*d,y+d)-(a+b+e)/3.)<1.e-7);
        assert(std::abs(SurfaceZ(x+200,y+200)-(a+e)/2.)<1.e-7);
    }
    assert(std::abs(SurfaceZ(Half,Half)-Height(Half,Half))<1.e-7);
}

/** Verify sparse and dense patches, road clearance and quality limits. */
static void CheckCover(){
    assert(!MeadowAllowed(100,30000) && !MeadowAllowed(1100,1100) && MeadowAllowed(1800,1800));
    assert(!MeadowAllowed(5000,5000) && !MeadowAllowed(50000,5000));
    assert(MeadowSamples(0)==42000 && MeadowSamples(1)==68000);
    assert(MeadowSamples(2)==94000 && MeadowSamples(4)==120000);
    int sparse=0,dense=0;
    for(int x=-49000;x<49000;x+=500) for(int y=-49000;y<49000;y+=500){
        if(!MeadowAllowed(x,y)) continue;
        const double value=Meadow(x,y);
        assert(value>=0 && value<=1);
        sparse+=value<.15;dense+=value>.85;
    }
    assert(dense>1000 && sparse>1000);
}
/** Round-trip both legacy and expanded resource counts within the checkpoint byte cap. */
static void CheckSave(int expected){
    DzWorld::Snapshot a;
    a.Story.Begin();
    a.Gear.GrantStarterTools();
    for(int n=0;n<expected;++n){
        DzWorld::Record r;
        const auto p=Satellite(n/40%10,n/4%10,n%4);
        r.At.X=int(p.X);r.At.Y=int(p.Y);r.At.Z=int(SurfaceZ(p.X,p.Y));
        r.Node=SurvivalHarvest::Node(static_cast<SurvivalHarvest::Kind>(p.Type));
        if(n==expected-1) r.Node.Strike(p.Type?SurvivalHarvest::Tool::Pickaxe:SurvivalHarvest::Tool::Axe);
        a.Objects[2].push_back(r);
    }
    for(int n=0;n<303;++n){
        DzWorld::Record r;r.Type=4;r.Amount=6;
        a.Objects[1].push_back(r);
    }
    DzWorld::Stream data;
    assert(a.Save(data) && data.Words.size()<=262142);
    data.Reading=true;
    DzWorld::Snapshot b;
    assert(b.Save(data) && int(b.Objects[2].size())==expected && b.Objects[1].size()==303);
    assert(b.Objects[2].back().Node.GetRemaining()==2);
    DzWorld::Stream again;
    assert(b.Save(again) && data.Words==again.Words);
}

/** Portable end-to-end layout checks. */
int main(){
    CheckSites();CheckSurface();CheckCover();CheckSave(605);CheckSave(1005);
    std::cout<<"400 sites, 62500 cells and meadow clearance PASS\n";
}
