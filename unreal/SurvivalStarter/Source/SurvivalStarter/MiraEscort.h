#pragma once
#include "MiraRoad.h"
#include <cmath>

namespace MiraRoad {
struct XY { double X=0,Y=0; };
inline double Gap(XY A,XY B){return std::hypot(A.X-B.X,A.Y-B.Y);}
inline XY Stop(int DirectionSign,int I){
    return {double(Span*DirectionSign+(I-1)*122),double((I-1)*82-34)};
}
inline bool InLane(XY A){return std::abs(A.X)<=1920&&A.Y>=-490&&A.Y<=125;}
inline double SegmentGap(XY A,XY B,XY P){
    const double X=B.X-A.X,Y=B.Y-A.Y;
    const double T=std::clamp(((P.X-A.X)*X+(P.Y-A.Y)*Y)/std::max(.001,X*X+Y*Y),0.,1.);
    return Gap({A.X+T*X,A.Y+T*Y},P);
}
// Search from the actual position. A fresh sweep checks every edge, including the last partial step.
template<class Passable> XY Detour(XY Start,XY Goal,Passable Clear){
    if(Clear(Start,Goal))return Goal;
    // A blocked endpoint cannot be reached by any detour. Retry when it clears.
    if(!Clear(Goal,Goal))return Start;
    constexpr int W=65,H=21,N=W*H,Mid=N/2;
    int Queue[N],First[N]{};
    int Head=0,Tail=1;
    Queue[0]=Mid;First[Mid]=Mid;
    auto Cell=[&](int Id){return XY{Start.X+(Id%W-W/2)*62.,Start.Y+(Id/W-H/2)*62.};};
    const int Sign=Goal.X>=Start.X?1:-1;
    // Cache blocked cells for this query only. Dynamic obstacles may move between queries.
    bool Blocked[N]{};
    while(Head<Tail){
        const int U=Queue[Head++];
        const XY A=Cell(U);
        if(U!=Mid&&Gap(A,Goal)<95.&&Clear(A,Goal))return Cell(First[U]);
        for(int Move:{Sign,-W,W,-Sign}){
            const int V=U+Move;
            if(V<0||V>=N||First[V]||Blocked[V]||std::abs(V%W-U%W)>1)continue;
            const XY B=Cell(V);
            if(!InLane(B)){Blocked[V]=true;continue;}
            if(!Clear(A,B)){Blocked[V]=!Clear(B,B);continue;}
            Queue[Tail++]=V;First[V]=U==Mid?V:First[U];
        }
    }
    return Start;
}
constexpr XY Infirmary{825,120};
struct Outpost {
    int Guards=0,Drill=0,Enlist=0;
    int HirePrice()const{return 12+Guards*8;}
    int DrillPrice()const{return 10+Drill*10;}
    bool Hire(int& Coins,int& Meals){
        if(Active()||Breach||Guards>=2||Coins<HirePrice()||Meals<1)return false;
        Coins-=HirePrice();--Meals;++Guards;
        if(!Enlist)Enlist=1;
        return true;
    }
    bool Train(int& Coins,int& Supplies){
        if(Active()||Breach||!Guards||Drill>=3||Coins<DrillPrice()||Supplies<Drill+1)return false;
        Coins-=DrillPrice();Supplies-=Drill+1;++Drill;
        return true;
    }
    bool Prove(){
        if(Enlist!=1||!Guards||!Drill)return false;
        Enlist=2;return true;
    }
    bool PayRecruit(){
        if(Enlist!=2)return false;
        Enlist=3;return true;
    }
    int Delay(bool Bow)const{return Bow?2700-Drill*350:1950-Drill*250;}
    int Power(bool Bow)const{return (Bow?16:12)+Drill*6;}
    // Fort: home, storehouse, stockade, watchtower. Contract: open, won, paid.
    int Fort=0,Contract=0,Night=0,Repelled=0,Strength=0,Warning=0,Breach=0;
    static int Date(int Year,int Day,float Hour){
        return (Year-1)*40+Day+1-int(Hour<6.f);
    }
    int Capacity()const{return (Fort==3?90:Fort==2?75:Fort==1?45:30)*1000;}
    bool Active()const{return Night>0&&Repelled<2&&Strength>0&&!Breach;}
    void Dawn(){Strength=Warning=0;}
    bool Start(int DateId){
        if(DateId<=0||Night==DateId||Breach)return false;
        Night=DateId;Repelled=Fort==3?1:0;Strength=Capacity();Warning=Fort==3?9000:3000;
        return true;
    }
    bool Hit(int Delta){
        if(!Active()||Delta<=0)return false;
        Strength=std::max(0,Strength-Delta);
        if(Strength)return false;
        Breach=1;Warning=0;return true;
    }
    bool Kill(){
        if(!Active()||Warning)return false;
        if(++Repelled<2){Warning=3000;return true;}
        if(!Contract)Contract=1;
        return true;
    }
    bool Claim(){
        if(Contract!=1)return false;
        Contract=2;return true;
    }
    int Beams()const{return Breach?1:Fort==0?2:Fort==1?4:3;}
    int Stone()const{return Breach?0:Fort==2?3:1;}
    bool Build(int& Wood,int& Rock){
        if(Active()||(!Breach&&Fort>=3)||Wood<Beams()||Rock<Stone())return false;
        Wood-=Beams();Rock-=Stone();
        if(Breach)Breach=0;else ++Fort;
        return true;
    }
    template<class Archive> void Save(Archive& S){
        S.Field(Fort,0,3);S.Field(Contract,0,2);S.Field(Night,0,1000000000);
        S.Field(Repelled,0,2);S.Field(Strength,0,90000);S.Field(Warning,0,9000);S.Field(Breach,0,1);
    }
};
struct Journey {
    Outpost Post{};
    bool Inhabited()const{return (Stage>=3&&Lost()<People)||Repair==3;}
    int Clinic=0,Repair=0,RestMs=0;
    int HalfTick=0;
    // Treatment is local to the clinic. A patient on the road elsewhere cannot block it.
    int Attend(int Delta){
        if(!Clinic||Delta<=0||!Moving())return -1;
        RestMs=std::max(0,RestMs-Delta);
        if(RestMs)return -1;
        int Patient=-1;
        for(int I=0;I<People;++I){
            if(Bleed[I]<=0||Gap(Get(I),Infirmary)>365.)continue;
            if(Patient<0||Bleed[I]<Bleed[Patient])Patient=I;
        }
        if(Patient>=0){
            Bleed[Patient]=0;
            if(Carried==Patient)Carried=-1;
            Exposure=-8000;RestMs=4000;
        }
        return Patient;
    }
    // 0 not started, 1 to shelter/camp, 2 return for supplies, 3 arrived, 4 escort paid, 5 both paid.
    int Stage=0,Score=0;
    int X[People]{},Y[People]{};
    // Zero is healthy, positive is remaining bleed time, -1 is permanent loss.
    int Bleed[People]{},Raid=0,Dressing=1,Exposure=0;
    // Transport ends on load at the last checked ground position.
    int Carried=-1;
    int Vow=0,Slain=0,Quota=0;
    bool Swear(){
        if(Vow||!Lost())return false;
        Vow=1;Quota=Lost();Slain=0;return true;
    }
    void Avenge(){
        if(Vow==1&&++Slain>=Quota)Vow=2;
    }
    bool FinishVow(){
        if(Vow!=2)return false;
        Vow=3;return true;
    }
    bool Lift(){
        if(Carried>=0||!Moving()||Urgent()<0)return false;
        Carried=Urgent();return true;
    }
    int Lost()const{int N=0;for(int B:Bleed)N+=B<0;return N;}
    int Urgent()const{
        if(Carried>=0&&Carried<People&&Bleed[Carried]>0)return Carried;
        int Id=-1;
        for(int I=0;I<People;++I)if(Bleed[I]>0&&(Id<0||Bleed[I]<Bleed[Id]))Id=I;
        return Id;
    }
    int Leader()const{
        const int W=Urgent();
        return W>=0?W:Bleed[1]>=0?1:Bleed[0]>=0?0:2;
    }
    bool Moving()const{return Lost()<People&&(Stage==1||Stage==2);}
    void Risk(int Delta,int Target,bool Litter=false){
        if(!Moving()||Delta<=0)return;
        for(int I=0;I<People;++I){
            int& B=Bleed[I];
            if(B<=0)continue;
            int Cost=Delta;
            if(Litter&&Carried==I){
                Cost=(Delta+HalfTick)/2;HalfTick=(Delta+HalfTick)%2;
            }
            B=B<=Cost?-1:B-Cost;
        }
        if(Carried>=0&&Bleed[Carried]<=0)Carried=-1;
        if(Target<0||Target>=People||Bleed[Target]!=0){Exposure=std::min(0,Exposure+Delta);return;}
        if((Exposure+=Delta)>=4000){Bleed[Target]=45000;Exposure=-8000;}
    }
    template<class Count> bool Treat(Count& Stock){
        const int I=Urgent();
        if(I<0)return false;
        if(Dressing)--Dressing;
        else if(Stock>0)--Stock;
        else return false;
        Carried=-1;Bleed[I]=0;Exposure=-8000;return true;
    }
    template<class Archive> void SaveRisk(Archive& S){
        for(int& B:Bleed)S.Field(B,-1,45000);
        S.Field(Raid,0,1);S.Field(Dressing,0,1);S.Field(Exposure,-8000,3999);
    }
    int Done()const{return Stage>=4?Stage-3:0;}
    static int Reaction(double Nearest,bool Far){
        return Nearest<430.?3:Nearest<850.?2:Far?1:0;
    }
    XY Get(int I)const{return {X[I]*.1,Y[I]*.1};}
    void Put(int I,XY P){X[I]=int(std::round(P.X*10));Y[I]=int(std::round(P.Y*10));}
    void Begin(int Step,int Time){
        if(Stage||!Direction(Step))return;
        Stage=Time>=EndMs?2:1;
        for(int I=0;I<People;++I){
            XY P=Stop(0,I);P.X+=Distance(Time,I)*Direction(Step);Put(I,P);
        }
    }
    void Credit(bool NearFamily){
        if(Lost()<People&&Stage>0&&Stage<5)Score=std::min(2,Score+(NearFamily?2:1));
    }
    int Claim(){
        if(Lost()==People)return 0;
        if(Stage==3){Stage=4;return 1;}
        if(Stage==4&&Score==2){Stage=5;return 2;}
        return 0;
    }
    template<class Archive> void Save(Archive& S){
        S.Field(Stage,0,5);S.Field(Score,0,2);
        for(int I=0;I<People;++I){S.Field(X[I],-19200,19200);S.Field(Y[I],-4900,1250);}
    }
};
inline Point Position(const Journey& J,int K,int Step,int Ms,int I){
    if(!J.Stage)return Walker(K,Step,Ms,I);
    const XY P=J.Get(I);return At(K,P.X,P.Y);
}
}
