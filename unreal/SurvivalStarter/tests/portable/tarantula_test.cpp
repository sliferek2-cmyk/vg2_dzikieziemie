#include "SurvivalTarantula.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace {
using namespace DzTarantula;
/** Ensure the leg pivots stay connected and transforms preserve lengths. */
void Joints(){
    assert(Ease(-1)==0 && Ease(.5f)==.5f && Ease(2)==1);
    const Point O{1,2,3};
    auto R=Hinge(O,O,1,0,1.57079633f);
    const auto P=Apply(R,{2,2,3});
    assert(std::abs(P.X-1)<.001f && std::abs(P.Z-4)<.001f);
    Matrix Out[35]{};
    for(int Frame=0;Frame<=120;++Frame) for(int Row=0;Row<5;++Row) for(bool Right:{false,true}){
        Limb L=Left[Row];
        Fold(Out,L,Row,Right,Frame/60.f);
        if(Right){ L.First+=15;L.Knee.Y*=-1;L.Ankle.Y*=-1; }
        for(int I=0;I<2;++I){
            const auto Bind=I?L.Ankle:L.Knee;
            const auto A=Apply(Out[L.First+I],Bind),B=Apply(Out[L.First+I+1],Bind);
            assert(std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z)<.001f);
        }
        for(int I=0;I<3;++I){
            const auto* M=Out[L.First+I].M;
            for(int K=0;K<12;K+=4) assert(std::abs(std::hypot(M[K],M[K+1],M[K+2])-1)<.001f);
        }
    }
}
/** Replay lethal hits during idle, locomotion and threat on the shipped mesh. */
void Replay(){
    namespace fs=std::filesystem;
    const auto Content=fs::absolute(fs::path(__FILE__)).parent_path().parent_path().parent_path()/"Content";
    std::ifstream In(Content/"tarantula.dzb",std::ios::binary);
    std::vector<uint8_t> B((std::istreambuf_iterator<char>(In)),{});
    DzBestiary::Mesh Model;
    assert(Model.Load(B.data(),B.size()) && Model.Bones==35);
    Matrix Last[35],Current[35],Final[35];
    for(int Clip=0;Clip<3;++Clip){
        Model.Sample(Clip,.43f,Last);
        Pose(Last,Current,0);
        for(int I=0;I<35;++I) for(int J=0;J<12;++J)
            assert(std::abs(Last[I].M[J]-Current[I].M[J])<.001f);
        for(int Frame=0;Frame<=60;++Frame){
            Pose(Last,Current,Frame/30.f);
            float Width=0,Floor=1000;
            for(const auto& V:Model.Vertices){
                float Pos[3]={},N[3]={};
                DzBestiary::Skin(V,Current,Pos,N);
                for(float C:Pos) assert(std::abs(C)<200);
                Width=std::max(Width,std::abs(Pos[1]));
                Floor=std::min(Floor,Pos[2]);
            }
            if(Frame==60){
                std::cout<<"Clip "<<Clip<<" folded half-width "<<Width<<" cm; drop "<<Floor<<" cm\n";
                assert(Width<77 && Floor>1 && Floor<25);
            }
        }
        Pose(Last,Final,End);
        assert(std::memcmp(Final,Current,sizeof(Final))==0);
    }
}
}
/** Portable regression entry point. */
int main(){Joints();Replay();}
