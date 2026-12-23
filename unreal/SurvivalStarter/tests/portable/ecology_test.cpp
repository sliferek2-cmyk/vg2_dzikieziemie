#include "SurvivalEcology.h"
#include "SurvivalValleyModel.h"
#include <cassert>
#include <cstdio>
#include <set>
using namespace DzEco;
/** Check shared vector operations, clock boundaries and every den location. */
void geography(){
    assert(night(0) && night(19) && !night(18.99f) && !night(6));
    Point p{3,4};assert(distance(p,{})==5 && (p*2-p).x==3);
    assert(distance(direction({},p),{})==1 && direction(p,p).x==0);
    World w;w.seed();std::set<int> roster;int total=0;
    for(int d=0;d<Dens;++d){
        auto den=w.dens[d];roster.insert(den.species);
        assert(DzValley::Inside(den.home.x,den.home.y,Leash));
        for(int j=0;j<den.count;++j){
            int i=d*Slots+j;auto& a=w.animals[i];
            assert(a.live() && distance(w.bed(i),a.pos)==0);
            assert(a.brain.Id==den.species);++total;
        }
    }
    assert(roster.size()==60&&total==145);
}
/** Test leadership, detection, ally exclusion, refusal of a second claim and delayed respawn. */
void pack(){
    World w;w.seed();w.plan(0,true);
    assert(w.dens[0].leader==0 && w.dens[0].target>=3);
    assert(w.claim(0)&&!w.claim(0)&&!w.claim(-1)&&!w.claim(Population));
    w.plan(0,true);assert(w.dens[0].leader==1);
    auto& a=w.animals[0];a.brain.Health=36;w.release(0);
    assert(a.live() && a.brain.Health==36 && a.rest>0);
    w.die(0,{});w.die(0,{});assert(w.kills==1 && !w.claim(0));
    w.seconds=99;w.plan(0,true);assert(!a.live());
    w.seconds=100;w.plan(0,true);assert(a.live()&&w.births==1);
    w.dens[0].hunger=0;w.plan(0,true);assert(w.dens[0].target==-1);
    w.animals[3].pos=w.dens[0].home;w.plan(0,true);assert(w.dens[0].target==3);
    w.animals[3].brain.Id=w.dens[0].species;w.plan(0,true);assert(w.dens[0].target==-1);
    w.move(0,{500000,0},1e6f);assert(distance(a.pos,w.dens[0].home)<=Leash+.01f);
}
/** Poison belongs to the victim. A resurrecting rival grants no kill until the second defeat. */
void contactTest(){
    World w;w.seed();auto& a=w.animals[0];auto& b=w.animals[3];
    a.brain.select(4);b.brain.select(49);
    w.hit(0,3);assert(!a.poisonTicks && b.poisonTicks==3);
    auto hp=b.brain.Health;w.seconds=1;w.act(3,true);assert(b.brain.Health<hp);
    b.brain.Health=1;w.hit(0,3);assert(b.live() && b.brain.Returned && w.kills==0);
    b.brain.Health=1;w.hit(0,3);assert(!b.live() && w.kills==1 && w.dens[0].hunger<.1f);
}
/** Replay the exact accelerated dusk/night/dawn recording, then stress repeated day cycles. */
void replay(){
    World w;w.seed();bool chased=false,defended=false,fled=false,home=false,patrol=false;
    for(int i=0;i<400;++i){
        w.tick(i<20?18.f:i<340?22.f:7.f);
        auto& a=w.animals[1];
        chased|=w.animals[0].prey>=3 && w.animals[0].prey==a.prey;
        defended|=w.animals[4].state==Mode::Defend;
        fled|=a.state==Mode::Flee;
        home|=fled && a.state==Mode::Rest && distance(a.pos,w.bed(1))<30;
        patrol|=i>340 && w.animals[3].state==Mode::Patrol;
    }
    assert(chased && defended && fled && home && patrol && w.animals[0].state==Mode::Dead);
    for(int i=0;i<6000;++i){
        w.tick(float(i/20%24));
        for(int j=0;j<Population;++j){
            const auto& a=w.animals[j];if(!a.live())continue;
            assert(a.brain.Health>0 && a.brain.Health<=a.brain.profile().HP);
            assert(DzValley::Inside(a.pos.x,a.pos.y));
            assert(a.prey<0 || (region(j/Slots)==region(a.prey/Slots) && j/Slots!=a.prey/Slots));
        }
    }
    assert(w.births>0 && w.kills>=w.births);
    printf("6400 ticks, 60 dens, 145 creatures, %d attacks, %d deaths, %d respawns\n",w.attacks,w.kills,w.births);
}
/** All added packs can acquire either neighbour and eventually attack in their own active period. */
void contested(){
    World w;w.seed();
    for(int d=Pairs;d<Dens;d++){
        auto& den=w.dens[d];
        assert(den.species==54+d-Pairs && region(d)==d-Pairs+1);
        assert(den.border>=1800 && den.border<=2800);
        const int base=2*region(d);
        for(int r:{base,base+1}){
            World copy=w;
            auto& target=copy.animals[r*Slots];target.pos=den.home;
            copy.plan(d,!den.nocturnal);assert(copy.dens[d].target==r*Slots);
            copy.animals[d*Slots].pos=copy.dens[r].home;
            copy.plan(r,true);assert(copy.dens[r].target==d*Slots);
        }
    }
    std::set<int> hunts,windups;
    for(int t=0;t<900;t++){
        w.tick(t<420?22.f:9.f);
        for(int i=Pairs*Slots;i<Population;i++){
            const auto& a=w.animals[i];
            if(!a.live())continue;
            if(a.state==Mode::Hunt)hunts.insert(a.brain.Id);
            if(a.brain.Telegraph && a.prey>=0)windups.insert(a.brain.Id);
        }
    }
    assert(windups.size()==10 && hunts.size()==10);
}
/** Run deterministic portable tests without an Unreal installation. */
int main(){geography();contested();pack();contactTest();replay();}
