#pragma once
#include "SurvivalBiomes.h"

namespace DzLoot {
// Stable site ID and column are the saved inventory key. Never index by difficulty.
constexpr int Columns=6, Nodes=8, Delay=120, Limit=999999;
constexpr const char* Goods[DzHabitat::Count][Columns]={
    {"Kora złotobrzozy","Złoty sok","Brzozowy bursztyn","Skóra złotorożca","Pozłacane poroże","Brosza Brzeziny"},
    {"Bagienny tatarak","Torf wierzbowy","Świetlisty zarodnik","Błona bagniska","Jad moczarów","Latarnia topielca"},
    {"Igły szronojodły","Śnieżny mech","Żywica mrozu","Futro szronopyska","Lodowy kieł","Klamra zamieci"},
    {"Cierniopęd","Fioletowy oset","Sok cierniowca","Płyta kolosa","Serce cierni","Korona Uroczyska"},
    {"Łąkowy len","Miodunka polna","Pyłek świtu","Skóra bagnika","Mleczny pazur","Wisiorek rosy"},
    {"Sosnowe łyko","Szyszka smolna","Balsam kniei","Skóra ogara","Krwawy kieł","Gwizdek tropiciela"},
    {"Stepowa ostnica","Malachit stepu","Miedziana róża","Ścięgno pustkowi","Róg burzy","Spinka wędrowca"},
    {"Rubinowe jabłko","Kora karminowa","Nektar sadu","Zamsz wisielca","Karmazynowy róg","Sygnet sadownika"},
    {"Błękitny kwarc","Lazurowy porost","Pryzmat iglic","Nić tkacza","Kryształowa łuska","Soczewka iglic"},
    {"Popielny wrzos","Czarny pumeks","Żarokwiat","Osmalona skóra","Obsydianowy kieł","Pieczęć pogorzelisk"}
};
constexpr int Chance[]={100,100,25,50,25,5};
constexpr DzHabitat::Site Spot(int k,int n){
    const auto c=DzHabitat::Centre(k);
    constexpr int dx[]={3200,2370,380,-2120,-3230,-2290,-370,2130};
    constexpr int dy[]={370,2140,3240,2390,-350,-2210,-3260,-2310};
    return {c.x+dx[n],c.y+dy[n]};
}
inline int Territory(int home,double px,double py,double tx,double ty){
    const int k=DzHabitat::At(tx,ty);
    return k>=0 && k==home && DzHabitat::At(px,py)==k?k:-1;
}
struct Bag {
    int stock[DzHabitat::Count][Columns]{};
    int wait[DzHabitat::Count][Nodes]{};
    void tick(){for(auto& row:wait)for(auto& t:row)if(t>0)--t;}
    bool empty()const{
        for(auto& row:stock)for(int v:row)if(v)return false;
        for(auto& row:wait)for(int t:row)if(t)return false;
        return true;
    }
    template<class Archive> void transfer(Archive& s){
        for(auto& row:stock)for(int& v:row)s.Field(v,0,Limit);
        for(auto& row:wait)for(int& v:row)s.Field(v,0,Delay);
    }
    // One mutually exclusive roll. The last 20 percent award nothing.
    int hunt(int k,int roll){
        if(k<0 || k>=DzHabitat::Count || roll<0 || roll>=100)return -1;
        for(int i=3;i<Columns;++i){
            if(roll<Chance[i]){
                if(stock[k][i]>=Limit)return -1;
                ++stock[k][i];return i;
            }
            roll-=Chance[i];
        }
        return -1;
    }
    bool gather(int k,int n,int roll){
        if(k<0 || k>=DzHabitat::Count || n<0 || n>=Nodes || wait[k][n] ||
            roll<0 || roll>=100 || stock[k][n%2]>=Limit)return false;
        ++stock[k][n%2];
        if(roll<Chance[2] && stock[k][2]<Limit)++stock[k][2];
        wait[k][n]=Delay;
        return true;
    }
};
}
