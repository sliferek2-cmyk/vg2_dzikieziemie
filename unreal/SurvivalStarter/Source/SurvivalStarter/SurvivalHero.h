#pragma once
#include <algorithm>
#include "SurvivalStoryModel.h"

/** Solo hero progression. All rates are derived, never accumulated on load. */
namespace DzHero {
enum Path : int { Wood, Ore, Craft, Battle, Count };
/** Four independent branches share a limited pool, separate from trade talents. */
enum Trait : int { Strength, Dexterity, Endurance, Intellect, TraitCount };
constexpr int Threshold[]={0,10,30,60,100,150};
constexpr int StudySteps[]={0,10,30,60,100};
constexpr int LegacyXP[]={0,10,30,65,140,270,450};
constexpr int Limit=150;

/** Returns the highest reached threshold, including exact boundary values. */
template<int N> inline int Reached(int Value,const int (&Steps)[N]){
    int I=0;
    while(I+1<N && Value>=Steps[I+1]) ++I;
    return I;
}

/** Mentor lessons govern discovery. Arena and sandbox practice cannot earn permanent XP. */
inline bool Discovered(int I,const SurvivalStory::Model& Story){
    if(I<0 || I>=Count || Story.GetMode()!=SurvivalStory::Mode::Story) return false;
    return Story.Knows(I==Craft?SurvivalStory::Skill::FiberCraft:SurvivalStory::Skill::Gathering);
}

/** Fixed slot order is part of checkpoint version six. */
struct Progress {
    int Practice[Count]{};
    int Talents[Count]{};
    int Attributes[TraitCount]{};
    int Field[4]{};
    int Experience=0;
    // One counter per unlocked node. A purchased node starts at level one.
    int Study[12][5]{};
    /** Number of unlocked skills in the book's branch order. */
    int Learned(int Branch) const {
        return Branch<4?Talents[Branch]:Branch<8?Attributes[Branch-4]:Field[Branch-8];
    }
    /** Thresholds are cumulative and independent of the character's level. */
    int Mastery(int Branch,int Node) const {
        if(Branch<0 || Branch>=12 || Node<0 || Node>=5 || Node>=Learned(Branch))return 0;
        return 1+Reached(Study[Branch][Node],StudySteps);
    }
    /** Each extra level adds one percentage point or one practice unit. */
    int Growth(int Branch) const {
        int Sum=0;
        for(int J=0;J<Learned(Branch) && J<5;++J)Sum+=Mastery(Branch,J)-1;
        return Sum;
    }
    /** Credit actual activity even at the character or profession cap. */
    void StudyBranch(int Branch,int Amount){
        if(Branch<0 || Branch>=12 || Amount<=0)return;
        for(int J=0;J<Learned(Branch) && J<5;++J){
            int& Value=Study[Branch][J];
            Value+=std::min(Amount,100-Value);
        }
    }
    /** Regular points serve combat, attributes and mobility. */
    int Free() const {
        int Left=Level()-Talents[Battle]-Field[2];
        for(int V:Attributes) Left-=V;
        return Left;
    }
    /** Each completed decade grants two passive choices. */
    int Passive() const {return 2*(Level()/10)-Field[0]-Field[3];}
    /** Gathering practice combines successful tree and deposit yields. */
    int Gather() const {return Practice[Wood]+Practice[Ore];}
    /** Return the budget of one wilderness branch. */
    int Budget(int I) const {
        if(I==1)return Reached(Gather(),Threshold)-Field[1];
        return I==2?Free():Passive();
    }
    /** Spend exactly one wilderness point after the mentor lesson. */
    bool Explore(int I,int Expected,const SurvivalStory::Model& Story){
        if(I<0 || I>=4 || Expected!=Field[I] || Expected>=5 || Budget(I)<=0 || !Discovered(Wood,Story))return false;
        ++Field[I];
        return true;
    }
    /** Travel and combat share level progress up to level fifty. */
    int Advance(int XP){
        if(XP<=0)return 0;
        const int Gain=XP>490-Experience?490-Experience:XP;
        Experience+=Gain;
        return Gain;
    }
    /** Only actual ground travel contributes whole hundred-metre blocks. */
    int Travel(float& Distance,float Cm,const SurvivalStory::Model& Story){
        if(!Discovered(Wood,Story) || !(Cm>0 && Cm<=1000))return 0;
        Distance+=Cm;
        if(Distance<10000)return 0;
        Distance-=10000;
        for(int B:{6,8,10,11})StudyBranch(B,1);
        return Advance(1);
    }
    /** Ground speed improves by three percent per mobility node. */
    float Speed() const {return 1.f+.01f*(3*Field[2]+Growth(10));}

    /** Shared character budget. */
    int AttributePoints() const {return Free();}
    /** Each tier requires its corresponding character level. */
    int Required(int Index) const {
        return Index>=0 && Index<TraitCount && Attributes[Index]<5?1+Attributes[Index]:0;
    }
    /** Accept one permanent investment only after the first lesson. */
    bool Invest(int Index,const SurvivalStory::Model& Story){
        if(!Discovered(Wood,Story) || !Required(Index) || Level()<Required(Index) || AttributePoints()<=0) return false;
        ++Attributes[Index];
        return true;
    }
    /** Damage before armour. Wounded melee fighters and fresh archers gain separate mastery effects. */
    float StrikePower(float Base,bool Arrow,float Health,float Energy) const {
        const int Tier=Attributes[Arrow?Dexterity:Strength];
        const int Extra=Tier>=3 && (Arrow?Energy>=70.f:Health<=35.f)?8:0;
        return Base*(1.f+(Tier*4+Extra+Growth(Arrow?5:4))*.01f);
    }
    /** Endurance mastery slows injury from hunger or dehydration. */
    float Starvation() const {return Attributes[Endurance]>=3?1.5f:2.f;}
    /** Reward only completed actions. Cap units before multiplication to avoid overflow. */
    int RewardFor(int I,int Units) const {
        if(I<0 || I>=Count || Units<=0) return 0;
        const int N=Units>Limit?Limit:Units;
        if(I==Craft) return N*(2+Attributes[Intellect]+Growth(7));
        if(I==Ore) return (Attributes[Intellect]>=3?7:5)+Field[1]+Growth(9);
        return I==Battle?10:N*(2+Field[1]+Growth(9));
    }

    /** Character experience excludes trade practice. */
    int Total() const {return Experience;}
    /** Ten experience points per level. */
    int Level() const {return 1+Total()/10;}
    /** A discipline has five practice ranks. */
    int Rank(int I) const {return I>=0 && I<Count?Reached(Practice[I],Threshold):0;}
    /** One actual bundle, finished craft unit or defeated opponent per event. */
    int Earn(int I,int Units,const SurvivalStory::Model& Story){
        if(!Discovered(I,Story) || Units<=0) return 0;
        const int Reward=RewardFor(I,Units);
        // Fixed training credit avoids a feedback loop from boosted gathering yields.
        const int Credit=I==Battle?10:I==Ore?5:2*std::min(Units,50);
        StudyBranch(I,Credit);
        if(I==Wood || I==Ore)StudyBranch(9,Credit);
        if(I==Craft)StudyBranch(7,Credit);
        if(I==Battle){StudyBranch(4,Credit);StudyBranch(5,Credit);}
        int Gain=Limit-Practice[I];
        if(Gain>Reward) Gain=Reward;
        Practice[I]+=Gain;
        return I==Battle?Advance(Reward):Gain;
    }
    /** Professions consume their own ranks, combat consumes character points. */
    bool Eligible(int I) const {
        return I>=0 && I<Count && Talents[I]<5 && (I==Battle?Free()>0:Rank(I)>Talents[I]);
    }
    /** Reject a purchase without consuming its point. */
    bool Train(int I){
        if(!Eligible(I)) return false;
        ++Talents[I];
        return true;
    }
    /** Contribution in percentage points, capped at fifty per stat. */
    int Bonus(int I) const {return I>=0 && I<Count?Rank(I)+5*Talents[I]+Growth(I):0;}
    /** Convert reductions to a duration multiplier, preserving exact depletion times. */
    float Period(int I) const {return 100.f/(100-Bonus(I)-3*Field[0]-Growth(8));}
    /** Base stamina rates stay unchanged for a fresh hero. */
    float Stamina(bool Running) const {
        return Running?-14.f*(1.f-(Bonus(Craft)+4*Attributes[Endurance]+Growth(6))*.01f):9.f*(1.f+(Bonus(Battle)+4*Field[3]+Growth(11))*.01f);
    }
    /** Check every pool independently, including decoded LAN states. */
    bool Valid() const {
        if(Experience<0 || Experience>490)return false;
        for(int I=0;I<4;++I){
            if(Practice[I]<0 || Practice[I]>Limit || Talents[I]<0 || Talents[I]>5)return false;
            if(I!=Battle && Talents[I]>Rank(I))return false;
            if(Attributes[I]<0 || Attributes[I]>5 || Field[I]<0 || Field[I]>5)return false;
        }
        for(int B=0;B<12;++B)for(int J=0;J<5;++J)
            if(Study[B][J]<0 || Study[B][J]>100 || (J>=Learned(B) && Study[B][J]))return false;
        return Free()>=0 && Passive()>=0 && Budget(1)>=0;
    }
    /** Preserve old levels and cover any already spent combat points. */
    void Migrate(){
        int Old=1+Reached(Practice[0]+Practice[1]+Practice[2]+Practice[3],LegacyXP);
        int Used=Talents[Battle];
        for(int V:Attributes) Used+=V;
        Experience=10*((Used>Old?Used:Old)-1);
    }
    /** Append character experience and four field ranks to v7. */
    template<class Archive> void Transfer(Archive& Data,int Version=9){
        for(int& Value:Practice) Data.Field(Value,0,Limit);
        for(int& Value:Talents) Data.Field(Value,0,Version>=8?5:2);
        for(int& Value:Attributes){
            if(Version>=7) Data.Field(Value,0,Version>=8?5:3);
            else Value=0;
        }
        if(!Data.Good)return;
        if(Version>=8){
            Data.Field(Experience,0,490);
            for(int& Value:Field)Data.Field(Value,0,5);
        }else{
            for(int& Value:Field)Value=0;
            Migrate();
        }
        for(auto& Branch:Study)for(int& Value:Branch){
            if(Version>=9)Data.Field(Value,0,100);
            else Value=0;
        }
        if(!Data.Good || !Valid()) Data.Good=false;
    }
};
}
