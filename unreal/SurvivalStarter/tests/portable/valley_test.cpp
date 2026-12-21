#include "../../Source/SurvivalStarter/SurvivalValleyModel.h"
#include "../../Source/SurvivalStarter/SurvivalBuildModel.h"
#include <cassert>
#include <iostream>

int main(){
    using namespace DzValley;
    assert(Inside(50000,-50000) && !Inside(50001,0) && !Inside(49950,0,100));
    assert(Index(50000)==9 && Index(-50000)==0);
    int Counts[4]={};
    for(int I=0;I<10;I++) for(int J=0;J<10;J++){
        ++Counts[Kind(I,J)];
        assert(Index(Hub(I))==I);
        assert(Height(Hub(I),Hub(J))==Height(Hub(I)+500.,Hub(J)+500.));
    }
    for(int N:Counts) assert(N>=20 && N<=30);
    for(int X=-Half;X<=Half;X+=Step){
        assert(Height(0,X)==0 && Height(X,0)==0);
        for(int Y=-Half;Y<=Half;Y+=Step){
            const auto H=Height(X,Y);
            assert(std::isfinite(H) && H>=-1000 && H<2000);
            if(X<Half) assert(std::abs(Height(X+Step,Y)-H)<Step);
            if(Y<Half) assert(std::abs(Height(X,Y+Step)-H)<Step);
        }
    }
    using namespace SurvivalBuild;
    using SurvivalInventory::Item;
    for(int Finish=0;Finish<Finishes;++Finish) for(auto Type:{Piece::Floor,Piece::Paving}){
        SurvivalInventory::Model Pack;
        const auto Price0=Price(Type,Finish,0);
        Pack.Add(Price0.Material,Price0.Amount*2);
        if(Finish==6) Pack.Add(Item::Gold,2);
        assert(!SpendStrip(Pack,Type,Finish,3));
        assert(Pack.Count(Price0.Material)==2*Price0.Amount);
        assert(SpendStrip(Pack,Type,Finish,2));
        assert(!Pack.Count(Price0.Material) && !Pack.Count(Item::Gold));
    }
    std::cout<<"100 sectors, 63001 terrain samples, 14 atomic strip recipes PASS\n";
}
