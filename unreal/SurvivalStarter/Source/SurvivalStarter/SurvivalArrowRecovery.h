#pragma once
namespace DzRecovery {
constexpr int BreakPercent=30;
struct Result { int saved=0,broken=0; };
// Sort the arrows only once. Uncollected intact shafts stay in the body.
struct Batch {
    bool sorted=false;
    template<class Roll,class Accept>
    Result collect(int count,Roll roll,Accept accept){
        Result r;
        if(!sorted){
            sorted=true;
            for(int i=0;i<count;++i)if(roll()<BreakPercent)++r.broken;
        }
        const int good=count-r.broken;
        if(good>0)r.saved=accept(good);
        return r;
    }
};
}
