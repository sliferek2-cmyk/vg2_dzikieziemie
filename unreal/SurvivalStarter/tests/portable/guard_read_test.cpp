#include "SurvivalGuardRead.h"
#include <cassert>
#include <cmath>
#include <cstdio>
namespace GuardTest {
using DzGuard::Read;
using DzGuard::Phase;
/** Two blocked contacts are necessary, and sight, ground and range are all checked. */
void gating(){
    DzNight::Enemy b;b.select(57);auto p=b.profile();
    Read r;
    r.observe(p.Chip,p);
    assert(!r.advance(b,.1f,130,true,true,true,1));
    r.observe(p.Damage,p);assert(!r.blocks);
    r.observe(p.Chip,p);r.observe(0,p);assert(!r.blocks);
    r.observe(p.Chip,p);r.observe(p.Chip,p);
    assert(!r.advance(b,.01f,130,true,true,false,1));
    assert(!r.advance(b,.01f,130,true,true,true,.2f));
    for(int k=0;k<4;k++){
        Read trial=r;
        assert(!trial.advance(b,k==3?9.f:.02f,k==0?500:130,k!=1,k!=2,true,1));
        assert(!trial.blocks);
    }
    assert(r.advance(b,.24f,130,true,true,true,1));
    assert(r.phase==Phase::Feint && std::abs(r.lift()-1)<.001f && r.speed(130)==0);
    r.advance(b,.25f,130,true,true,true,1);
    assert(r.phase==Phase::Circle && r.speed(130)>0 && !r.lift());
    r.cancel();assert(!r.blocks && r.phase==Phase::Ready);
    r.observe(p.Chip,p);r.observe(p.Chip,p);
    assert(!r.advance(b,.1f,130,true,true,true,1));
}
/** Simulate two blocks then a stationary guard, tracking guard, parry or range escape. */
void replay(int id,int fps,int response){
    DzNight::Enemy b;b.select(id);Read r;
    const auto p=b.profile();float dt=1.f/fps,angle=0,energy=100,warning=0;
    bool seen=false,circle=false,settled=false,commit=false;
    int hits=0;
    for(int i=0;i<fps*16;i++){
        b.pulse(dt);
        float facing=response==0?std::cos(angle):1.f;
        bool escape=commit&&response==3;
        float range=escape?500.f:130.f;
        if(r.advance(b,dt,range,true,true,true,facing)){
            assert(!b.Telegraph && hits==2);
            seen|=r.phase==Phase::Feint;circle|=r.phase==Phase::Circle;settled|=r.phase==Phase::Settle;
            angle+=dt*r.speed(range)/range;
            continue;
        }
        auto intent=b.decide(dt,range,b.strikeFacing(1,0),true);
        if(hits==2 && b.Telegraph){commit=true;warning+=dt;}
        if(escape&&!b.Telegraph){
            assert(intent!=DzCombat::Intent::Bite && warning+dt>=p.Warning-.001f);return;
        }
        if(intent!=DzCombat::Intent::Bite)continue;
        float before=energy;
        int loss=b.defend(facing,true,hits==2&&response==2?.09f:1.f,energy);
        float afterGuard=energy;r.observe(loss,b.profile());b.contact(loss,energy);
        if(++hits<3){assert(loss==p.Chip);continue;}
        assert(seen && circle && settled && warning+dt>=p.Warning-.001f);
        assert(response!=3);
        if(response==0)assert(loss==p.Damage && before==afterGuard);
        if(response==1)assert(loss==p.Chip);
        if(response==2)assert(loss==0 && b.Stunned && b.Delay>=2.19f);
        return;
    }
    assert(false);
}
}
/** Run all roster entries under four frame rates. */
int main(){
    GuardTest::gating();
    for(int id=0;id<DzNight::Count;id++)for(int hz:{10,30,60,120})for(int response=0;response<4;response++)
        GuardTest::replay(id,hz,response);
    std::puts("PASS guard behaviour across 1024 duels");
}
