#include "SurvivalDirectionalDeath.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <filesystem>
using namespace DzFall;
/** Check pivot invariance, affine order and species timing. */
void Geometry(){
    Point P{1,2,3},Q{4,6,3};
    auto A=Upright(P,Q);
    assert(std::abs(Apply(A,Q).Z-8)<.001f);
    assert(std::abs(Apply(Roll(P,0,1,1),{2,2,3}).Y-1)<.001f);
    assert(Apply(Upright(P,P),Q).X==4);
    assert(std::abs(Apply(Compose(Hinge(P,Q,1,0,0),A),Q).X-4)<.001f);
    assert(ProfileFor(Species::Hound).Duration<ProfileFor(Species::Warden).Duration);
}
/** Replay all live clips into four impacts on the actual packaged skeleton. */
void Replay(Species S,const char* Name){
    std::ifstream In(std::filesystem::path(__FILE__).parent_path().parent_path().parent_path()/"Content"/Name,std::ios::binary);
    std::vector<uint8_t> B((std::istreambuf_iterator<char>(In)),{});
    DzBestiary::Mesh Model;
    assert(Model.Load(B.data(),B.size()));
    const auto R=ProfileFor(S);
    Matrix Last[128],Out[128];
    for(int Clip=0;Clip<3;++Clip) for(Point D:{Point{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{-.37f,.929f,0}}){
        Model.Sample(Clip,.4f,Last);
        for(int I=0;I<=100;++I){
            Animate(S,Model,Last,Out,I*R.Duration/90,D.X,D.Y,44);
            for(unsigned J=0;J<Model.Bones;++J) for(int K=0;K<12;++K){
                assert(std::isfinite(Out[J].M[K]));
                if(!I) assert(Last[J].M[K]==Out[J].M[K]);
            }
            if(I==90 && Clip==0){
                float Low=1000;
                for(const auto& V:Model.Vertices){
                    float Pos[3]{},Normal[3]{};
                    DzBestiary::Skin(V,Out,Pos,Normal);
                    Low=std::min(Low,Pos[2]);
                }
                const float Height=Apply(Out[1],R.Hip).Z-Low;
                assert(Height>0 && Height<50.f);
            }
            if(I>=90){
                auto H=Apply(Out[5],R.Head),P=Apply(Out[1],R.Hip);
                assert((H.X-P.X)*D.X+(H.Y-P.Y)*D.Y>40);
                assert(std::abs(P.X-R.Hip.X-D.X*R.Travel)<.01f);
            }
        }
    }
}
/** Run geometry and packaged data checks. */
int main(){
    Geometry();
    Replay(Species::Hound,"werewolf.dzb");
    Replay(Species::Warden,"horned-demon.dzb");
    Replay(Species::Wraith,"antler-wraith.dzb");
}
