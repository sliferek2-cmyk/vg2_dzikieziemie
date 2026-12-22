#pragma once
#include <algorithm>
#include <cmath>

namespace DzMineExplore {
/** One-way secret door: collision remains until animation has fully cleared the opening. */
struct Door {
    double Progress=0;
    bool Requested=false;
    /** Start exactly once. */
    bool Request(){if(Requested)return false;Requested=true;return true;}
    /** Advance with finite nonnegative elapsed seconds, bounded to completion. */
    void Advance(double seconds){
        if(Requested&&std::isfinite(seconds)&&seconds>0)Progress=std::min(1.,Progress+seconds/1.2);
    }
    /** Blocking is required during every partial animation frame. */
    bool Open()const{return Progress>=1.;}
};
enum class Loot { Iron,Copper };
struct Result { int Iron=0,Copper=0; };
/** Session cache with bounded quantities; inventory decides actual accepted amount. */
class Cache {
    int Iron=4,Copper=2;
    bool Busy=false;
public:
    /** Remaining stock is immutable to external callers. */
    Result Remaining()const{return{Iron,Copper};}
    /** Transfer only actual accepted items, preventing duplicates on partial/full backpack. */
    template<class Accept> Result Take(Accept&& accept){
        if(Busy)return{};
        Busy=true;
        struct Guard{bool& Value;~Guard(){Value=false;}} guard{Busy};
        Result got;
        if(Iron>0){got.Iron=std::clamp(accept(Loot::Iron,Iron),0,Iron);Iron-=got.Iron;}
        if(Copper>0){got.Copper=std::clamp(accept(Loot::Copper,Copper),0,Copper);Copper-=got.Copper;}
        return got;
    }
};
}
