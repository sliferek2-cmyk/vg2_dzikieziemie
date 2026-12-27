#pragma once
#include "SurvivalNight.h"
#include <array>
#include "SurvivalBiomes.h"

/** Deterministic two-dimensional population in valley centimetres, independent of rendering. */
namespace DzEco {
constexpr int Regions=25,Pairs=Regions*2,Dens=DzNight::Count-4,Slots=3,HuntBase=Dens+DzHabitat::Count*DzHabitat::Groups,
    Capacity=HuntBase+DzHabitat::Count,Population=Capacity*Slots;
// Scripted dens are outside used, so normal migration and respawn cannot replace a target.
constexpr int Quarry(int K){return (HuntBase+K)*Slots;}
constexpr float Step=.1f,Border=2200,Leash=4950;
struct Point {float x=0,y=0;};
/** Add a local displacement. */
inline Point operator+(Point a,Point b){return {a.x+b.x,a.y+b.y};}
/** Relative displacement in the ground plane. */
inline Point operator-(Point a,Point b){return {a.x-b.x,a.y-b.y};}
/** Scale a vector by distance. */
inline Point operator*(Point a,float k){return {a.x*k,a.y*k};}
/** Euclidean distance. */
inline float distance(Point a,Point b){return std::hypot(a.x-b.x,a.y-b.y);}
/** Return a zero vector for coincident points. */
inline Point direction(Point a,Point b){return (b-a)*(1.f/std::max(.001f,distance(a,b)));}
/** Normalized world hour for a night spanning midnight. */
inline bool night(float hour){return hour>=19 || hour<6;}
enum class Mode {Rest,Patrol,Hunt,Defend,Flee,Return,Dead,Duel};
/** Existing den pairs keep their positions. Extra dens join regions 1 through 10. */
constexpr int region(int d){return d<Pairs?d/2:d-Pairs+1;}
enum class Role { Free, Front, Left, Right };
struct Den {
    int formationTarget=-1,front=-1,opener=-1,last=-1;
    float spacing=0;
    Point axis{1,0};
    int leftWing=-1;
    float border=Border;
    Point home;
    int biome=-1,patrol=-1;
    int species=0,count=0,leader=-1,target=-1;
    float hunger=0,alarm=0;
    bool nocturnal=false;
};
struct Animal {
    DzNight::Enemy brain;
    Point pos,heading{1,0},impact{};
    Mode state=Mode::Rest;
    Role role=Role::Free;
    float wake=0,rest=0,stride=0;
    int prey=-1;
    float poisonDue=0;int poisonTicks=0;
    /** Reserved slots do not participate in encounters. */
    bool live()const{return brain.Health>0 && state!=Mode::Dead && state!=Mode::Duel;}
};
struct World {
    int used=Dens;
    int patrols[DzHabitat::Count][DzHabitat::Groups]{};
    std::array<Den,Capacity> dens{};
    std::array<Animal,Population> animals{};
    float seconds=0;
    int attacks=0,kills=0,births=0;
    // Reserve a single isolated slot, never a roaming member of the local pack.
    void summon(int K,int Id,int Rank,int Level,Point Home){
        const int I=Quarry(K);
        auto& DenInfo=dens[I/Slots];
        DenInfo.home=Home;DenInfo.biome=K;DenInfo.species=Id;DenInfo.count=1;
        auto& A=animals[I];A=Animal{};A.pos=Home;
        A.brain.select(Id);A.brain.HuntRank=Rank;A.brain.Level=Level;
        A.brain.Health=float(A.brain.profile().HP);
    }
    /** Offset each member from its den so waking creatures do not stack. */
    Point bed(int i)const{
        return dens[i/Slots].home+Point{float(i%Slots==0?130:-115),float(i%Slots==1?-185:i%Slots==2?185:0)};
    }
    /** Restore one population slot with no residual status effects. */
    void spawn(int i){
        auto& a=animals[i];a=Animal{};
        a.brain.select(dens[i/Slots].species);a.brain.rhythm+=unsigned(i+1)*7919u+unsigned(seconds);a.pos=bed(i);
        const auto& den=dens[i/Slots];
        if(den.biome>=0){
            a.brain.Level=DzHabitat::Level(den.biome,den.patrol<0?i:DzHabitat::Ordinal(den.biome,den.patrol,i%Slots));
            a.brain.Health=float(a.brain.profile().HP);
        }
        a.heading={(i/Slots)%2?-1.f:1.f,0};
    }
    /** Sixty-four species occupy paired or three-way territories, away from the starter crossroads. */
    void seed(){
        *this=World{};
        for(int i=Dens*Slots;i<Population;i++){animals[i].state=Mode::Dead;animals[i].wake=-1;}
        for(int d=0;d<Dens;++d){
            int zone=(region(d)+12)%Regions;
            Point centre{float((zone%5-2)*18000+4500),float((zone/5-2)*18000+5100)};
            auto& den=dens[d];
            den.home=centre+Point{d%2?1840.f:-1840.f,0};
            int member=(36+19*d)%50;
            den.species=4+member;
            den.count=d%2?3:2;
            den.nocturnal=d%2==0;
            den.hunger=d<2?.67f+.025f*d:.16f+.031f*((d*13)%24);
            if(d>=Pairs){
                constexpr int sizes[]={2,3,1,2,2,1,2,3,3,1,1,3,2,1};
                constexpr float radii[]={21,19,27,24,20,26,25,18,22,28,26,21,24,28};
                constexpr bool nightShift[]={true,true,false,false,true,false,false,true,true,true,false,true,true,false};
                const int k=d-Pairs;
                den.species=54+k;
                den.home=centre+Point{0,k%2?-3100.f:3100.f};
                den.count=sizes[k];den.nocturnal=nightShift[k];
                den.border=100*radii[k];den.hunger=std::min(.96f,.68f+.024f*k);
                if(d>=DzHabitat::FirstDen){
                    const auto site=DzHabitat::Centre(d-DzHabitat::FirstDen);
                    den.home={float(site.x),float(site.y)};
                }
            }
            for(int j=0;j<Slots;++j){
                int i=d*Slots+j;
                if(j<den.count)spawn(i);
                else {animals[i].state=Mode::Dead;animals[i].wake=-1;}
            }
        }
    }
    /** Integrate resident dens into the grid first, then fill unoccupied hunting grounds. */
    void seedHunts(){
        seed();
        for(auto& row:patrols)for(int& slot:row)slot=-1;
        for(int d=0;d<Dens;++d){
            auto& den=dens[d];
            const int k=DzHabitat::Nearest(den.home.x,den.home.y);
            den.biome=k;
            const auto c=DzHabitat::Centre(k);
            if(std::hypot(den.home.x-c.x,den.home.y-c.y)<5700){
                int pick=-1;float best=1e9f;
                for(int g=0;g<DzHabitat::Groups;++g){
                    if(patrols[k][g]>=0)continue;
                    auto s=DzHabitat::Anchor(k,g);
                    float gap=distance(den.home,{float(s.x),float(s.y)});
                    if(gap<best){best=gap;pick=g;}
                }
                if(pick>=0)patrols[k][pick]=d;
            }
        }
        constexpr int species[]={64,65,66,67,5,9,23,34,26,19};
        for(int k=0;k<DzHabitat::Count;++k)for(int g=0;g<DzHabitat::Groups;++g){
            int& id=patrols[k][g];
            if(id<0){
                id=used++;
                dens[id].species=g==4?species[k]:4+((13*k+7*g)%60);
            }
            auto& den=dens[id];
            auto site=DzHabitat::Anchor(k,g);
            den.home={float(site.x),float(site.y)};
            den.biome=k;den.patrol=g;den.count=DzHabitat::PackSize(k,g);
            den.nocturnal=false;den.border=850;
        }
        for(int d=0;d<used;++d)for(int j=0;j<Slots;++j){
            int i=d*Slots+j;
            if(j<dens[d].count)spawn(i);
            else {animals[i].state=Mode::Dead;animals[i].wake=-1;}
        }
    }
    /** Record a single death, with delayed repopulation and no reward for wildlife kills. */
    void die(int i,Point impulse){
        auto& a=animals[i];
        if(a.state==Mode::Dead)return;
        a.state=Mode::Dead;a.brain.Health=0;a.wake=seconds+100+13*(i%Slots);a.impact=impulse;
        a.prey=-1;++kills;
    }
    /** Stop abstract AI while the player drives this actor through the duel controller. */
    bool claim(int i){
        if(i<0||i>=Population||!animals[i].live())return false;
        auto& a=animals[i];a.state=Mode::Duel;a.prey=-1;
        a.brain.Telegraph=false;a.brain.Combo=false;a.brain.Delay=.6f;return true;
    }
    /** Return a disengaged opponent to its pack without duplicating it or refilling HP. */
    void release(int i){
        auto& a=animals[i];
        if(a.state==Mode::Duel){a.state=Mode::Return;a.rest=4;a.brain.Telegraph=false;a.brain.Combo=false;a.brain.Poison=0;}
    }
    /** Elect a living leader and share the closest eligible rival with the group. */
    void plan(int d,bool dark){
        auto& den=dens[d];den.leader=-1;den.target=-1;
        den.alarm=std::max(0.f,den.alarm-Step);
        bool active=dark==den.nocturnal;
        den.hunger=std::min(1.f,den.hunger+Step*(active?.009f:.002f));
        for(int j=0;j<den.count;++j){
            int i=d*Slots+j;
            auto& a=animals[i];
            if(a.state==Mode::Dead && a.wake>0 && seconds>=a.wake){spawn(i);++births;}
            if(ready(i) && (den.leader<0 || i==den.front))den.leader=i;
        }
        if(den.leader<0 || den.patrol>=0)return;
        const auto& leader=animals[den.leader];
        float best=1e6f;
        const int area=region(d);
        for(int r:{area*2,area*2+1,Pairs+area-1}){
            if(r==d || r>=Dens || region(r)!=area || dens[r].patrol>=0)continue;
            for(int j=0;j<dens[r].count;++j){
                const int index=r*Slots+j;
                const auto& other=animals[index];
                if(!other.live()||other.brain.Id==den.species)continue;
                const float home=distance(other.pos,den.home);
                if(home>Leash-250)continue;
                bool trespass=home<den.border && (active||home<1450);
                if(!trespass && den.alarm<=0 && !(active && den.hunger>=.65f))continue;
                float score=distance(leader.pos,other.pos)+other.brain.Health*2;
                if(r>=Pairs || d>=Pairs || (area>0 && area<=Dens-Pairs)){
                    if(trespass)score-=6000;
                    if(other.prey>=0 && other.prey/Slots==d)score-=300;
                }
                // Prefer a committed target when nearby rivals cross paths.
                if(index==den.formationTarget)score-=160;
                if(score<best){best=score;den.target=index;}
            }
        }
    }
    /** A wounded, claimed or resting member must not reserve a place in the attack. */
    bool ready(int i)const{
        const auto& a=animals[i];
        return a.live() && a.rest<=0 && (a.brain.HuntRank||a.brain.Health>=a.brain.profile().HP*.19f);
    }
    /** Keep the initial approach axis fixed so both wings do not spiral after the victim. */
    Point approach(int i)const{
        const auto& den=dens[i/Slots];const auto& a=animals[i];
        const Point goal=animals[den.target].pos;
        if(a.role==Role::Front || a.role==Role::Free)return goal;
        const float gap=distance(a.pos,goal);
        const float side=a.role==Role::Left?-1.f:1.f;
        const Point lateral{-den.axis.y,den.axis.x};
        const float width=std::min(350.f,a.brain.profile().Start*.77f+std::max(0.f,gap-210)*.23f);
        return goal+lateral*(side*width)+den.axis*std::min(58.f,gap*.16f);
    }
    /** Keep one front, allocate opposite wings and allow one fresh wind-up per interval.
     * Mid-combo attacks keep their existing clocks. A ready neighbour can replace a recovering striker.
     */
    void coordinate(int d){
        auto& den=dens[d];
        den.spacing=std::max(0.f,den.spacing-Step);den.opener=-1;
        const int base=d*Slots;
        for(int i=base;i<base+den.count;i++)animals[i].role=Role::Free;
        if(den.target<0){den.formationTarget=-1;den.front=-1;return;}
        const Point goal=animals[den.target].pos;
        if(den.front<0 || !ready(den.front) || den.formationTarget!=den.target){
            den.front=-1;den.leftWing=-1;den.formationTarget=den.target;
            for(int i=base;i<base+den.count;i++)if(ready(i)){den.front=i;break;}
            if(den.front<0)return;
            den.axis=direction(animals[den.front].pos,goal);
            if(distance({},den.axis)<.9f)den.axis={1,0};
        }
        den.leader=den.front;
        if(den.leftWing<0){
            float smallest=1e9f;
            for(int i=base;i<base+den.count;i++){
                if(i==den.front || !ready(i))continue;
                const Point off=animals[i].pos-animals[den.front].pos;
                const float projection=off.y*den.axis.x-off.x*den.axis.y;
                if(projection<smallest){smallest=projection;den.leftWing=i;}
            }
        }
        float best=1e6f;
        for(int i=base;i<base+den.count;i++){
            if(!ready(i))continue;
            auto& a=animals[i];
            a.role=i==den.front?Role::Front:i==den.leftWing?Role::Left:Role::Right;
            const float gap=distance(a.pos,goal);
            if(den.spacing>0 || a.brain.Telegraph || a.brain.Delay>Step || gap>a.brain.profile().Start)continue;
            const float score=gap+(i==den.last?500.f:0.f)-(i==den.front?40.f:0.f);
            if(score<best){best=score;den.opener=i;}
        }
    }
    /** Local steering separates pack mates and keeps them inside the pursuit limit. */
    void move(int i,Point goal,float speed){
        auto& a=animals[i];auto& den=dens[i/Slots];
        Point v=direction(a.pos,goal)*std::min(distance(a.pos,goal),speed*Step);
        for(int j=0;j<den.count;++j){
            const int k=i/Slots*Slots+j;
            if(k==i||!animals[k].live())continue;
            const auto p=animals[k].pos;
            v=v+direction(p,a.pos)*std::max(0.f,(156-distance(a.pos,p))*.25f);
        }
        Point next=a.pos+v;
        if(distance(next,den.home)>Leash)next=den.home+direction(den.home,next)*Leash;
        a.stride=distance(a.pos,next)/Step;
        if(a.stride>1)a.heading=direction(a.pos,next);
        a.pos=next;
    }
    /** Fight through the roster damage rules, including armour and resurrection. */
    void hit(int i,int j){
        auto& a=animals[i];auto& b=animals[j];
        const int loss=a.brain.profile().Damage;
        float energy=100;
        float shove=a.brain.contact(loss,energy);
        if(a.brain.Poison){b.poisonTicks=3;b.poisonDue=seconds+1;a.brain.Poison=0;}
        const Point impulse=direction(a.pos,b.pos);
        dens[j/Slots].alarm=4;++attacks;
        if(b.brain.wound(float(loss),false)){
            die(j,impulse);dens[i/Slots].hunger=.05f;
            for(int k=0;k<dens[i/Slots].count;++k)animals[i/Slots*Slots+k].rest=5;
        }else if(shove>0) b.pos=b.pos+impulse*95;
    }
    /** Abort a winding attack when its target changes, then re-evaluate range and facing. */
    void act(int i,bool dark){
        auto& a=animals[i];if(!a.live())return;
        auto& den=dens[i/Slots];auto& mind=a.brain;
        a.stride=0;
        a.rest=std::max(0.f,a.rest-Step);
        if(a.poisonTicks>0 && seconds>=a.poisonDue){
            --a.poisonTicks;a.poisonDue+=1;
            if(mind.wound(3,false)){die(i,{});return;}
        }
        mind.pulse(Step);
        if(mind.Health<mind.profile().HP*.19f)a.rest=std::max(a.rest,3.f);
        const float home=distance(a.pos,bed(i));
        int j=a.rest>0?-1:den.target;
        if(j>=0 && (!animals[j].live() || distance(animals[j].pos,den.home)>Leash))j=-1;
        if(a.prey!=j){
            if(mind.Telegraph)mind.Delay=.25f;
            mind.Telegraph=false;mind.Combo=false;a.prey=j;
        }
        if(j>=0){
            auto& victim=animals[j];Point toward=direction(a.pos,victim.pos);
            a.state=distance(victim.pos,den.home)<den.border?Mode::Defend:Mode::Hunt;
            float range=distance(a.pos,victim.pos);
            if(!mind.Telegraph)a.heading=toward;
            float aim=mind.strikeFacing(a.heading.x*toward.x+a.heading.y*toward.y,
                a.heading.x*toward.y-a.heading.y*toward.x);
            const bool committed=mind.Telegraph;
            const bool permitted=committed || den.opener==i || den.count==1;
            auto intent=mind.decide(Step,range,aim,permitted);
            if(!committed && mind.Telegraph){
                den.last=i;den.spacing=.48f;
            }
            if(intent==DzCombat::Intent::Chase){
                if(a.role!=Role::Front || range>mind.profile().Start)
                    move(i,approach(i),mind.speed(range));
                if(range<=mind.profile().Start)a.heading=toward;
            }else if(intent==DzCombat::Intent::Bite)hit(i,j);
            return;
        }
        if(mind.Delay>0)mind.Delay=std::max(0.f,mind.Delay-Step);
        if(a.rest>0||(den.patrol<0 && dark!=den.nocturnal)||den.leader<0||home>den.border+300){
            a.state=home<28?Mode::Rest:mind.Health<mind.profile().HP*.2f?Mode::Flee:Mode::Return;
            if(home>=28)move(i,bed(i),mind.profile().Speed*.85f);
            else mind.Health=std::min(float(mind.profile().HP),mind.Health+Step*6);
        }else{
            a.state=Mode::Patrol;
            float angle=seconds*.093f+i/Slots*1.7f;
            Point goal=den.home+Point{std::cos(angle),std::sin(angle)}*1160;
            if(den.patrol>=0){
                // Roam all day on wandering loops of 3–7 m, leaving the next pack room.
                const float t=seconds*(.18f+.019f*(i/Slots%5))+(den.patrol==4?-.58f:i/Slots*2.39f);
                const float radius=500.f+185.f*std::sin(t*1.73f);
                goal=den.home+Point{std::cos(t)*radius,std::sin(t)*radius};
            }
            if(i!=den.leader)goal=animals[den.leader].pos+(bed(i)-bed(den.leader));
            move(i,goal,mind.profile().Speed*.55f);
        }
    }
    /** One fixed simulation step. Alternate update priority to avoid first-pack bias. */
    void tick(float hour){
        seconds+=Step;const bool dark=night(hour);
        for(int d=0;d<used;++d)plan(d,dark);
        for(int d=0;d<used;++d)coordinate(d);
        for(int k=0;k<used*Slots;++k)act(int(seconds/Step)%2?k:used*Slots-1-k,dark);
    }
};
}
