#include "SurvivalPackDuel.h"
#include <cassert>
#include <cstdio>

namespace PackTest {
using DzPack::Group;
using DzPack::View;
using DzEco::World;
/** Reject a duplicate claim, the wrong den and wounded or busy animals. */
void membership(){
    World w;w.seed();Group g;
    assert(!g.join(w,-1) && !g.join(w,DzEco::Population));
    assert(g.join(w,51) && !g.join(w,51) && !g.join(w,54));
    w.animals[52].rest=1;assert(!g.join(w,52));w.animals[52].rest=0;
    w.animals[52].prey=1;assert(!g.join(w,52));w.animals[52].prey=-1;
    assert(g.join(w,53) && g.join(w,52) && g.count==3);
    w.animals[52].brain.Health=37;
    w.tick(22);assert(!w.animals[52].live());
    g.active=0;assert(g.leave(w,51,true) && !g.leave(w,51,true) && w.kills==1);
    assert(g.active==-1 && g.find(52)==1 && g.pause>0);
    assert(g.leave(w,52,false) && w.animals[52].brain.Health==37 && w.animals[52].live());
    assert(g.leave(w,53,false) && g.count==0 && g.pause==0);
}
/** Aim priority, cover, approach timeout, abort and wing separation. */
void scheduling(){
    World w;w.seed();Group g;View v{};
    for(int i=0;i<3;i++){assert(g.join(w,51+i));v[i]={200.f+i*10,float(i)*.4f,true,true,false};}
    assert(g.focus(v,-1)==53);v[2].clear=false;assert(g.focus(v,53)==52);
    assert(g.choose(v,.02f)==0 && g.wing(1)==1 && g.wing(2)==-1 && g.wing(0)==0);
    g.finish(false,true);
    assert(g.choose(v,.3f)==0);v[0].clear=false;assert(g.choose(v,.02f)<0);
    assert(g.choose(v,.6f)==1);assert(g.choose(v,2.f)<0);
    assert(g.choose(v,.6f)==1);g.finish(true,false);v[1].committed=true;
    v[1].ready=false;v[1].clear=false;assert(g.choose(v,3)==1);
    g.finish(false,false);assert(g.choose(v,1)<0);
    assert(DzPack::bearing(1,0)==0 && DzPack::bearing(-1,0)==2);
    assert(DzPack::bearing(0,1)==1 && DzPack::bearing(0,-1)==-1);
}
/** Replay full decision and defence loops, with combo retention and target handover. */
void encounter(int den,int hz){
    World w;w.seed();Group g;int first=den*3;
    for(int i=0;i<w.dens[den].count;i++)assert(g.join(w,first+i));
    const float dt=1.f/hz;
    int hits=0,parries=0;float energy=100;
    bool seen[3]{};
    for(int frame=0;frame<24*hz;frame++){
        View view{};
        for(int i=0;i<3;i++)if(g.ids[i]>=0){
            auto& b=w.animals[g.ids[i]].brain;
            view[i]={130.f,float(i),true,b.Delay<=0&&!b.Stunned,b.Telegraph};
        }
        int turn=g.choose(view,dt);int warnings=0;
        for(int i=0;i<3;i++)if(g.ids[i]>=0){
            auto& b=w.animals[g.ids[i]].brain;b.pulse(dt);
            auto move=b.decide(dt,130,b.strikeFacing(1,0),i==turn);
            if(move==DzCombat::Intent::Bite){
                assert(i==turn);
                const int loss=b.defend(hits==1?0:1,true,hits==2?.04f:.8f,energy);
                if(hits==0)assert(loss==b.profile().Chip);
                if(hits==1)assert(loss==b.profile().Damage);
                if(hits==2){assert(loss==0);parries++;}
                b.contact(loss,energy);hits++;seen[i]=true;
            }
            if(i==turn)g.finish(b.Telegraph,b.Delay<=0&&!b.Stunned);
            warnings+=b.Telegraph;
        }
        assert(warnings<=1);
    }
    assert(parries==1 && hits>=3);
    for(int i=0;i<w.dens[den].count;i++)assert(seen[i]);
    while(g.count){
        int next=g.focus(View{},-1);assert(next>=0);
        assert(g.leave(w,next,true) && !g.leave(w,next,true));
    }
    assert(w.kills==w.dens[den].count);
}
}
/** Exercise every active den under four frame rates. */
int main(){
    PackTest::membership();PackTest::scheduling();
    for(int den=0;den<DzEco::Dens;den++)for(int hz:{10,30,60,120})PackTest::encounter(den,hz);
    std::puts("PASS 240 pack encounters");
}
