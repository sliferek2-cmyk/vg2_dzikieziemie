#pragma once
#include <cmath>
#include <algorithm>
/** Stable site IDs preserve the first four groves. Order is the difficulty progression. */
namespace DzHabitat {
struct Site {int x,y;};
constexpr int FirstDen=60,FirstSpecies=64,Count=10,Groups=9;
constexpr int NativeSpecies[]={64,65,66,67,5,9,23,34,26,19};
constexpr int Order[]={4,5,0,6,1,7,2,8,3,9};
constexpr Site Locations[]={{22500,44200},{40500,38000},{-31500,-27800},{-13500,-34000},
    {5100,5100},{-13500,5100},{22500,5100},{-13500,23100},{22500,-12900},{40500,-30900}};
constexpr const char* Names[]={"Złota Brzezina","Wierzbowe Moczary","Szronowy Bór","Cierniowe Uroczysko",
    "Kwietne Łąki","Sosnowa Knieja","Miedziany Step","Rubinowy Sad","Błękitne Iglice","Popielisko"};
constexpr Site Centre(int i){return Locations[i];}
constexpr int Rank(int i){for(int r=0;r<Count;++r)if(Order[r]==i)return r;return -1;}
constexpr int Low(int i){return Rank(i)==0?1:10+5*Rank(i);}
constexpr int High(int i){return 15+5*Rank(i);}
/** Each den has a stable roll, including inclusive endpoints and distinct pack mates. */
constexpr int PackSize(int k,int g){return 1+(g+Rank(k))%3;}
constexpr int Level(int k,int member){return Low(k)+(member+Rank(k)*3)%(High(k)-Low(k)+1);}
/** Count occupied slots only, so all levels are present even in the 15-level starter area. */
constexpr int Ordinal(int k,int group,int slot){
    for(int g=0;g<group;++g)slot+=PackSize(k,g);
    return slot;
}
/** Anchor a 60 m square hunting ground on a 20 m lattice. */
constexpr Site Anchor(int k,int group){
    auto c=Centre(k);
    return {c.x+(group%3-1)*2000,c.y+(group/3-1)*2000};
}
/** Fade across an irregular treeline, preserving the original plains beyond the fringe. */
inline double Cover(int i,double x,double y){
    const auto c=Centre(i);
    const double r=std::hypot(x-c.x,y-c.y)+340*std::sin(x/810.)+290*std::cos(y/570.);
    return std::clamp((5650.-r)/1450.,0.,1.);
}
/** -1 denotes a connecting part of the valley. */
inline int At(double x,double y){
    for(int i=0;i<Count;++i){
        auto c=Centre(i);
        if(std::abs(x-c.x)<6400 && std::abs(y-c.y)<6400 && Cover(i,x,y)>.4)return i;
    }
    return -1;
}
/** Outlying packs inherit the nearest site's difficulty. */
inline int Nearest(double x,double y){
    double best=1.e20;int id=4;
    for(int i=0;i<Count;++i){
        auto c=Centre(i);
        double d=(x-c.x)*(x-c.x)+(y-c.y)*(y-c.y);
        if(d<best){best=d;id=i;}
    }
    return id;
}
}
