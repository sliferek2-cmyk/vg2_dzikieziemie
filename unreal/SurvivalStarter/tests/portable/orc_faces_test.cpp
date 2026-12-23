#include "SurvivalOrcFaces.h"
#include <fstream>
#include <iterator>
#include <cassert>
#include <cstdio>
using namespace DzIron;
/** Exercise the three brushes, UV refinement and animated tangent frames on production geometry. */
int main(){
    std::ifstream file("Content/IronOrc.dzb",std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
    assert(bell(0,1)==1 && bell(3,1)<.01f);
    assert(skullMask({15,0,78})==1 && skullMask({10,25,78})==0);
    V crowns[3]{};
    for(int rank=0;rank<3;rank++){
        Bust b;
        assert(b.load(bytes.data(),bytes.size()));
        auto raw=b.samples.size();
        auto tint=sculpt(b,rank);
        assert(tint.size()==b.samples.size() && tint.size()>raw);
        for(auto index:b.faces)assert(size_t(index)<tint.size());
        int cuts=0;
        float high=0;
        for(auto a:b.samples){
            high=std::max(high,a.p.Z);
            if(wound(a.p,rank).Y>.75f)cuts++;
            assert(std::abs(length(a.n)-1)<.002f && std::abs(length(a.t)-1)<.002f);
            assert(std::abs(dot(a.n,a.t))<.003f);
            V color=complexion(a.p,rank);
            assert(std::min({color.X,color.Y,color.Z})>=0 && std::max({color.X,color.Y,color.Z})<=255);
        }
        std::printf("rank %d vertices %zu cuts %d crown %.2f\n",rank,tint.size(),cuts,high);
        assert(cuts>10);
        crowns[rank]=sculptPoint({8,0,88},rank);
        V anchor{15.9f,4.1f,78.65f};
        assert(length(sculptPoint(anchor,rank)-anchor)<.45f);
        assert(length(sculptPoint({10,0,20},rank)-V{10,0,20})==0);
    }
    for(int i=0;i<3;i++)assert(length(crowns[i]-crowns[(i+1)%3])>2);
}
