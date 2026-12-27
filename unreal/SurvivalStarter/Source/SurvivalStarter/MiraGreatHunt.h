#pragma once
#include "SurvivalBiomes.h"

// Each biome has one active quarry. Ordinary patrols never occupy a quarry slot.
struct FMiraGreatHunt {
    int Stage[2]{},Level[2]{}; // available, tracking, slain, paid

    // Stable IDs from SurvivalNightList, ordered by biome.
    static int Species(int K,int Tier){
        static constexpr int Targets[2][10]={
            {11,8,25,22,36,14,39,50,47,33},
            {64,60,66,67,65,56,59,53,42,29}};
        return Targets[Tier][K];
    }
    // Opposite edges of the local hunting ground, away from the central patrol.
    static DzHabitat::Site Lair(int K,int Tier){
        const auto C=DzHabitat::Centre(K);
        const int Side=Tier?1:-1;
        return {C.x+Side*3500,C.y+(K%2?1:-1)*Side*1150};
    }
    // Lock difficulty when accepted. Bosses may exceed the local ceiling by five.
    static int TargetLevel(int K,int Tier,int Hero){
        const int Cap=DzHabitat::High(K);
        return std::clamp(Hero+2+3*Tier,Tier?Cap:DzHabitat::Low(K)+2,Cap+5*Tier);
    }
    // The alpha trophy opens the boss contract.
    bool Accept(int K,int Tier,int Hero){
        if(Tier<0||Tier>1||Stage[Tier]||(Tier&&Stage[0]!=3))return false;
        Level[Tier]=TargetLevel(K,Tier,Hero);Stage[Tier]=1;return true;
    }
    int Active()const{return Stage[0]==1?0:Stage[1]==1?1:-1;}
    // Called only for a personal killing blow in a reserved encounter.
    bool Slay(int K,int Rank,int Id){
        const int Tier=Active();
        if(Tier<0||Rank!=Tier+1||Id!=Species(K,Tier))return false;
        Stage[Tier]=2;return true;
    }
    // Never pay twice, including after a checkpoint reload.
    bool Claim(int Tier){
        if(Tier<0||Tier>1||Stage[Tier]!=2)return false;
        Stage[Tier]=3;return true;
    }
    template<class Archive> void Save(Archive& S){
        for(int I=0;I<2;++I){S.Field(Stage[I],0,3);S.Field(Level[I],0,65);}
    }
};
