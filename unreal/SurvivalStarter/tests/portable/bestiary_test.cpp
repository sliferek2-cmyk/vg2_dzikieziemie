#include "SurvivalBestiary.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace {
/** Verify every shipped mesh, midpoint, normal and malformed-file guard. */
void Replay(const char* File){
    namespace fs=std::filesystem;
    const auto Content=fs::absolute(fs::path(__FILE__)).parent_path().parent_path().parent_path()/"Content";
    std::ifstream In(Content/File,std::ios::binary);
    std::vector<uint8_t> B((std::istreambuf_iterator<char>(In)),{});
    DzBestiary::Mesh M;
    assert(!B.empty() && M.Load(B.data(),B.size()));
    assert(M.Valid() && M.Bones>20 && M.Vertices.size()>30000);
    DzBestiary::Matrix Palette[128];
    for(int Clip=0;Clip<4;++Clip){
        for(float Phase:{0.f,.3f,.57f,1.f}){
            M.Sample(Clip,Phase,Palette);
            float Floor=999,Top=-999;
            for(const auto& V:M.Vertices){
                float P[3]={},N[3]={};
                DzBestiary::Skin(V,Palette,P,N);
                for(float Value:P) assert(std::abs(Value)<400);
                for(float Value:N) assert(std::abs(Value)<1.1f);
                Floor=std::min(Floor,P[2]);Top=std::max(Top,P[2]);
            }
            assert(Floor<70 && Top>0);
        }
    }
    M.Indices[0]=-1;assert(!M.Valid());
    assert(!M.Load(B.data(),B.size()-1));
    B[0]=0;assert(!M.Load(B.data(),B.size()));
    DzBestiary::Reader R{B.data(),1};int Value=0;
    assert(!R.Read(&Value,4) && R.Remaining==1);
}
}
/** Exercise all four converted assets. */
int main(){
    for(const char* Name:{"tarantula.dzb","werewolf.dzb","horned-demon.dzb","antler-wraith.dzb"}) Replay(Name);
    std::cout<<"Four skinned creature models PASS\n";
}
