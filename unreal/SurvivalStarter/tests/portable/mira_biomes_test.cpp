#include "SurvivalWorldModel.h"
#include <cassert>
int main(){
    DzWorld::Snapshot A;
    A.Story.Begin();A.WithMira=true;
    A.Mira.Made[1]=7;
    A.Hero.Advance(310);
    for(int K=0;K<10;K++){
        A.Mira.Debt[K].Step=K%7;A.Mira.Debt[K].Floor=K+1;
        A.Mira.Oath[K]=K%7;A.Mira.Seconds[K]=K+1;A.Mira.Threshold[K]=K+5;A.Mira.Trace[K]=K%9;A.Mira.Demand[K]=K%3+1;A.Mira.Contract[K]=1;
        A.Mira.Required[K]=3;
        A.Mira.Trophies[K]=2;
        A.Mira.MinEnemy[K]=DzHabitat::Low(K);
        for(int N=0;N<8;N++)assert(A.Goods.gather(K,N,15));
        for(int R:{0,51,78})assert(A.Goods.hunt(K,R)>=0);
    }
    DzWorld::Stream Data;assert(A.Save(Data)&&Data.Words[0]==15);
    Data.Reading=true;
    DzWorld::Snapshot B;assert(B.Save(Data));
    assert(B.Hero.Level()==32&&B.Mira.Made[1]==7);
    for(int K=0;K<10;K++){
        assert(B.Mira.Debt[K].Step==K%7&&B.Mira.Debt[K].Floor==K+1);
        assert(B.Mira.Oath[K]==K%7&&B.Mira.Seconds[K]==K+1&&B.Mira.Threshold[K]==K+5);
        assert(B.Mira.Trace[K]==K%9&&B.Mira.Demand[K]==K%3+1);
        assert(B.Mira.MinEnemy[K]==DzHabitat::Low(K)&&B.Mira.Trophies[K]==2);
        for(int I=0;I<6;I++)assert(B.Goods.stock[K][I]>0);
        for(int N=0;N<8;N++)assert(B.Goods.wait[K][N]==120);
    }
    FMiraState Cases;
    for(int K=0;K<10;++K){
        auto& D=Cases.Debt[K];
        for(int Step=0;Step<=6;++Step){
            D.Step=Step;
            const int Expected[]={0,0,1,2,2,3,3};
            assert(D.Count()==Expected[Step]);
        }
    }
    assert(Cases.DebtCount()==30);
    auto& Knock=Cases.Debt[0];
    assert(!Knock.Beat(0,1)&&Knock.Progress==0);
    assert(!Knock.Beat(0,0)&&!Knock.Beat(0,0)&&Knock.Beat(0,1));
    assert(!Knock.Beat(7,1)&&!Knock.Beat(7,0)&&Knock.Beat(7,1));
    Cases.Debt[3].Step=1;Cases.Debt[3].Floor=53;
    Cases.DebtKill(3,52);assert(Cases.Debt[3].Progress==0);
    Cases.DebtKill(3,53);assert(Cases.Debt[3].Progress==1);
    Cases.Debt[5].Step=1;Cases.Debt[5].Progress=2;
    Cases.DebtKill(4,20);assert(Cases.Debt[5].Progress==2);
    Cases.DebtKill(5,20);assert(Cases.Debt[5].Progress==0);
    for(int K=9;K>=0;--K)Data.Words.erase(Data.Words.begin()+1+10*K,Data.Words.begin()+5+10*K);
    Data.Words[0]=14;Data.Offset=0;assert(B.Save(Data)&&B.Mira.DebtCount()==0&&B.Mira.Oath[1]==1);
    B.Mira.OathKill(3,7);assert(!B.Mira.Defeated[3]);B.Mira.OathKill(3,8);assert(B.Mira.Defeated[3]==1);
    for(int K=9;K>=0;--K)Data.Words.erase(Data.Words.begin()+1+6*K,Data.Words.begin()+5+6*K);
    Data.Words[0]=13;Data.Offset=0;assert(B.Save(Data)&&B.Mira.Oath[1]==0&&B.Mira.Trace[1]==1);
    Data.Words.erase(Data.Words.begin()+1,Data.Words.begin()+21);Data.Words[0]=12;
    Data.Offset=0;assert(B.Save(Data)&&B.Mira.Trace[1]==0&&B.Mira.Trophies[1]==2);
    Data.Offset=0;Data.Words[1]=3;assert(!B.Save(Data));
}
