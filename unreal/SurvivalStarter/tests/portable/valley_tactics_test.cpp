#include "SurvivalValleyTactics.h"
#include <cassert>
using namespace DzTactics;
/** Verify reactions to distance, resources, recovery and competing threats. */
int main(){
    View v{210,45,-1,true,false,false,true,true,true,false,0,1};
    assert(decide(v)==Move::Approach);
    v.distance=115;assert(decide(v)==Move::Bash);
    v.tell=.38f;assert(decide(v)==Move::Bash);v.tell=-1;
    v.stamina=17;assert(decide(v)==Move::Retreat);v.stamina=45;
    v.nearby=2;assert(decide(v)==Move::Slash);
    v.prone=true;assert(decide(v)==Move::Wait);
    v.exposed=true;assert(decide(v)==Move::Finish);
    v.tell=.1f;
    const Move defence[]={Move::Shield,Move::Blade,Move::Roll,Move::Slip,Move::Shield};
    for(int i=0;i<5;i++){v.threats=i;assert(decide(v)==defence[i]);}
    v.stamina=7;assert(decide(v)==Move::Retreat);
    v.free=false;assert(decide(v)==Move::Wait);
}
