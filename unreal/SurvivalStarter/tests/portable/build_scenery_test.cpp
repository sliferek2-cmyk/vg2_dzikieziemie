#include "../../Source/SurvivalStarter/SurvivalBuildModel.h"
#include "../../Source/SurvivalStarter/SurvivalHarvestModel.h"
#include "../../Source/SurvivalStarter/SurvivalSceneryModel.h"
#include <cassert>
#include <iostream>

using namespace SurvivalInventory;
using namespace SurvivalBuild;

/** Validates exact original construction recipe values and stable grid snapping. */
static void TestRecipes()
{
    assert(Definition(Piece::Floor).Amount==3 && Definition(Piece::Wall).Amount==4);
    assert(Definition(Piece::Fence).Amount==2 && Definition(Piece::StoneWall).Amount==5);
    assert(Definition(Piece::StoneWall).Material==Item::Stone);
    assert(Definition(static_cast<Piece>(-1)).Amount==0);
    assert(Next(Piece::Floor)==Piece::Wall && Next(Piece::Wall)==Piece::Fence);
    assert(Next(Piece::Fence)==Piece::StoneWall && Next(Piece::StoneWall)==Piece::Door && Next(Piece::Hearth)==Piece::Window && Next(Piece::Totem)==Piece::Floor);
    assert(Snap(99.)==0. && Snap(100.)==200. && Snap(-100.)==-200. && Snap(NAN)==0.);
}

/** Harvest to construction to demolition, including packed inventory and failed transactions. */
static void TestBuildFlow()
{
    using namespace SurvivalHarvest;
    Model Pack; Node Tree;
    assert(!CanBuild(Pack,Piece::Floor) && !Spend(Pack,Piece::Floor));
    for(int I=0;I<3;++I) Tree.Strike(Tool::Axe);
    Tree.Advance(SettleSeconds);
    for(int I=0;I<3;++I) Tree.Strike(Tool::Axe);
    assert(Tree.Collect(Pack)==Result::Collected && Pack.Count(Item::Wood)==3);
    assert(CanBuild(Pack,Piece::Floor) && Spend(Pack,Piece::Floor) && Pack.Count(Item::Wood)==0);
    assert(!Spend(Pack,Piece::Floor) && Pack.Count(Item::Wood)==0);
    assert(Refund(Pack,Piece::Floor) && Pack.Count(Item::Wood)==1);
    Pack.Add(Item::Wood,5); // Split wood into two stacks to exercise the all-stack transaction.
    int WoodSlot=-1; for(int I=0;I<Slots;++I) if(Pack.Get(I).Type==Item::Wood) WoodSlot=I;
    assert(WoodSlot>=0 && Pack.Split(WoodSlot) && Pack.Count(Item::Wood)==6);
    assert(Spend(Pack,Piece::Wall) && Pack.Count(Item::Wood)==2);
    assert(!Pack.RemoveType(Item::Wood,3) && Pack.Count(Item::Wood)==2);
    assert(!Pack.RemoveType(Item::None,1) && !Pack.RemoveType(Item::Wood,0));
    assert(Spend(Pack,Piece::Fence) && Pack.Count(Item::Wood)==0);
    Model Full; Full.Add(Item::Stone,20);
    assert(!Refund(Full,Piece::Wall) && Full.Count(Item::Wood)==0 && Full.Weight()==30000);
    assert(Spend(Full,Piece::StoneWall) && Full.Count(Item::Stone)==15);
    assert(Refund(Full,Piece::StoneWall) && Full.Count(Item::Stone)==17);
}

/** Ore variants preserve the mining lifecycle but deposit the correct material. */
static void TestMinerals()
{
    using namespace SurvivalHarvest;
    for(Kind K : {Kind::Iron,Kind::Copper}) {
        Model Pack; Node Ore(K);
        for(int I=0;I<3;++I) Ore.Strike(Tool::Pickaxe);
        Ore.Advance(SettleSeconds);
        assert(Ore.Collect(Pack)==Result::Collected);
        assert(Pack.Count(MineralItem(K))==9 && Pack.Count(Item::Stone)==0);
        assert(Pack.Count(Item::Gold)==(K==Kind::Copper?1:0));
        assert(Pack.Weight()==9*UnitGrams(MineralItem(K))+Pack.Count(Item::Gold)*UnitGrams(Item::Gold));
        assert(Ore.Collect(Pack)==Result::Empty);
    }
    assert(UnitGrams(Item::IronOre)==2200 && UnitGrams(Item::CopperOre)==1900);
}

/** Bounded deterministic scatter and particle wrapping, including invalid input. */
static void TestVisualModel()
{
    using namespace SurvivalScenery;
    assert(Wrap(1.25)==.25 && Wrap(-.25)==.75 && Wrap(NAN)==0.);
    assert(!OpenGround(0,0) && !OpenGround(400,50) && !OpenGround(-1350,620));
    assert(OpenGround(350,350) && OpenGround(-600,-600));
    assert(Grass(-1).X==0. && Particle(-1,0.,Effect::Rain).Z==0.);
    assert(Particle(0,0.,Effect::Clear).Z==0.);
    for(int I=0;I<GrassSamples;++I) {
        const auto P=Grass(I); assert(P.X>=-1100 && P.X<=1100 && P.Y>=-1100 && P.Y<=1100);
        assert(P.X==Grass(I).X && Sample(I,3)>=0. && Sample(I,3)<1.);
    }
    for(auto M : {Effect::Rain,Effect::Snow,Effect::Wind})
        for(int I=0;I<ParticleCount;++I) for(double T : {0.,1.,10000.,-1.,NAN+0.0}) {
            const auto P=Particle(I,T,M); assert(P.X>=-500. && P.X<=500. && P.Y>=-500. && P.Y<=500. && P.Z>=-180. && P.Z<=620.);
        }
    assert(Particle(0,0.,Effect::Rain).Z!=Particle(0,.1,Effect::Rain).Z);
}

/** Conservative 84 x 192 cm character envelope against upright cabin pieces. */
static bool CabinBlocked(double X,double Y,double Height)
{
    for(const auto& Part : SurvivalScenery::Cabin)
        if(Part.Roll==0 && Part.Z-Part.HZ<Height &&
           std::abs(X-Part.X)<Part.HX+42 && std::abs(Y-Part.Y)<Part.HY+42) return true;
    return false;
}

/** Walk from outside through the entrance and verify rear, sides, jambs and lintel. */
static void TestCabin()
{
    for(double X=-420;X<=195;X+=1) assert(!CabinBlocked(X,0,192));
    assert(CabinBlocked(260,0,192) && CabinBlocked(-260,0,225));
    for(int Sign : {-1,1}) {
        assert(CabinBlocked(0,Sign*206,192));
        assert(CabinBlocked(-260,Sign*125,192));
        assert(!CabinBlocked(-260,Sign*20,192));
    }
}

/** Executes the new construction/harvest/scenery regressions. */
int main()
{
    using SurvivalScenery::PineUp;
    assert(PineUp({0,214,1},{100,220,110}).Y==1);
    assert(PineUp({0,-214,1},{100,220,110}).Y==-1);
    assert(PineUp({0,0,214},{100,110,220}).Z==1);
    assert(PineUp({0,0,-214},{100,110,220}).Z==-1);
    assert(PineUp({-210,1,1},{220,110,110}).X==-1);
    assert(PineUp({0,0,0},{1,1,1}).Z==1);
    TestCabin(); TestRecipes(); TestBuildFlow(); TestMinerals(); TestVisualModel();
    std::cout<<"Build resource transaction, ore and scenery model tests: PASS\n";
}
