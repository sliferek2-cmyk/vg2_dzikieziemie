#include "../../Source/SurvivalStarter/SurvivalStationModel.h"
#include "../../Source/SurvivalStarter/SurvivalIntent.h"
#include <cassert>
#include <iostream>
#include <random>
#include <string>
using namespace DzWorld;
/** Validate the server boundary, including negative indices and invented quantities. */
static void Requests(){
    assert(!Allowed(Intent::Use,-1,0) && Allowed(Intent::Use,11,1));
    assert(!Allowed(Intent::Equip,0,12) && Allowed(Intent::Remove,2,0));
    assert(!Allowed(Intent::Move,12,1) && !Allowed(Intent::Split,99,1));
    assert(Allowed(Intent::Merge,0,0) && !Allowed(Intent::Drop,0,3));
    assert(Allowed(Intent::Learn,SurvivalEquipment::ChainRecipe,1));
    assert(!Allowed(Intent::Learn,SurvivalEquipment::Recipes,1) && !Allowed(Intent::Craft,2,100));
    assert(Allowed(Intent::Interact,0,0) && !Allowed(Intent::Swing,-1,0));
    assert(!Allowed(Intent::Build,45,0) && Allowed(Intent::Demolish,0,0));
    assert(!Allowed(static_cast<Intent>(-1),0,0));
}
/** Check shape bounds and optionally export exactly the geometry used by the actor. */
static void Shapes(bool Export){
    assert(DzStation::Parts(Piece::Wall).size()>1);
    for(int I=0;I<static_cast<int>(Piece::Count);++I){
        const auto P=static_cast<Piece>(I);
        const auto D=SurvivalBuild::Definition(P);
        const auto Blocks=DzStation::Parts(P);
        assert(!Blocks.empty());
        for(const auto& B:Blocks){
            assert(B.W>0 && B.D>0 && B.H>0);
            assert(std::abs(B.X)+B.W*.5<=D.Width*.5 && std::abs(B.Y)+B.D*.5<=D.Depth*.5);
            assert(B.Z>=B.H*.5 && B.Z+B.H*.5<=D.Height);
            if(Export) std::cout<<I<<" "<<B.X<<" "<<B.Y<<" "<<B.Z<<" "<<B.W<<" "<<B.D<<" "<<B.H<<" "<<B.Stone<<" "<<B.Finish<<"\n";
        }
    }
}
/** Interleave withdrawals and deposits from ten independent inventories on one authority. */
static void Contention(){
    Sites B;B.Add(Piece::Storage);
    Town T;T.Stock[3]=100;
    Model Bags[10];
    std::mt19937 R(2026);
    for(int I=0;I<10000;++I){
        T.Apply(R()%2?Action::Deposit:Action::Withdraw,3,Bags[R()%10],B);
        int Total=T.Stock[3];
        for(auto& Pack:Bags) Total+=Pack.Count(Item::Wood);
        assert(Total==100 && T.Mass()<=Limit);
    }
}
/** Exercise the pure geometry and authority rules without an Unreal runtime. */
int main(int argc,char** argv){
    const bool Export=argc==2 && std::string(argv[1])=="--geometry";
    Shapes(Export);Requests();Contention();
    if(!Export) std::cout<<"45 building shapes, authority validation and 10000 transfers PASS\n";
}
