#include "SurvivalArrowAnchor.h"
#include "SurvivalArrowRecovery.h"
#include <cassert>
int main(){
    using namespace DzArrow;
    Anchor hit;
    hit.depth=1.00000001;
    auto trunk=[&](double x){
        hit.test(0,1,2,{x,-1,-1},{x,1,-1},{x,0,1},{0,0,0},{80,0,0},0.);
    };
    trunk(-1);trunk(81);assert(hit.a<0);
    trunk(80);assert(hit.depth==1.);
    trunk(20);trunk(40);assert(hit.depth==.25);
    for(int chance=0;chance<100;++chance){
        DzRecovery::Batch arrow;
        int draws=0;
        auto r=arrow.collect(1,[&](){++draws;return chance;},[](int){return 0;});
        if(chance<30){assert(r.broken==1 && r.saved==0);continue;}
        assert(!r.broken && !r.saved);
        r=arrow.collect(1,[&](){++draws;return 0;},[](int n){return n;});
        assert(r.saved==1 && !r.broken && draws==1);
    }
}
