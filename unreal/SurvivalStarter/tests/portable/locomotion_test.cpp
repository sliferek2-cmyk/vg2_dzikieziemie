#include "SurvivalLocomotion.h"
#include "SurvivalNightMesh.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
namespace LocTest {
using namespace DzLocomotion;
/** Check stride phase, lateral motion and airborne support release. */
void steps(Species form){
    for(float dt:{1.f/30,1.f/60,1.f/120})for(float speed:{90.f,315.f}){
        Stride g;
        for(int i=0;i<240;i++)advance(g,form,dt,speed,0,0,false);
        int supports=0;
        auto sample=[&](){return form==Species::Spider?step(g,0,false):foot(g,pattern(form),0);};
        for(int i=0;i<180;i++){
            const auto before=sample();
            advance(g,form,dt,speed,0,0,false);
            const auto after=sample();
            assert(after.Z>=0 && std::isfinite(after.X));
            if(before.Z==0 && after.Z==0){
                assert(std::abs(after.X-before.X+speed*dt)<.02f);
                ++supports;
            }
        }
        assert(supports>0);
        for(int i=0;i<120;i++)advance(g,form,dt,0,0,0,false);
        assert(length(sample())<.001f);
    }
    auto p=pattern(form);Stride s;
    advance(s,form,.25f,p.cycle,p.cycle,0,false);
    assert(std::abs(s.phase-.25f)<.001f);
    assert(foot(s,p,1).Z>0 && foot(s,p,0).Z==0 && foot(s,p,1).X==0);
    advance(s,form,.25f,p.cycle,0,180,true);
    assert(length(foot(s,p,0))==0);
    assert(p.flight<=DzCombat::Traits(form).Warning && p.dodge>0);
}
/** Test the real decision loop at impact, including cover, facing, escape and parry. */
void encounter(int id,int mode){
    DzNight::Enemy b;b.select(id);
    assert(!launch(b,300,false) && !launch(b,50,true) && !launch(b,400,true));
    assert(launch(b,300,true) && !launch(b,300,true));
    float energy=100;
    for(int frame=0;frame<160;frame++){
        auto move=b.decide(1.f/120,mode==1?500:130,mode==2?-1:1,mode!=3);
        if(move==DzCombat::Intent::Warn)continue;
        if(mode>=1 && mode<=3){assert(move==DzCombat::Intent::Rest);return;}
        assert(move==DzCombat::Intent::Bite);
        int loss=b.defend(1,mode==4,.02f,energy);
        b.contact(loss,energy);
        if(mode==4){
            assert(loss==0 && b.Stunned && !b.Combo);
            assert(!launch(b,300,true));
            for(int i=0;i<140;i++)b.decide(1.f/60,300,1,true);
            assert(launch(b,300,true));
        }
        else assert(loss>0);
        return;
    }
    assert(false);
}
/** Check side commitment, attack geometry and the mirrored sickle paths on every rig. */
void sides(int id,const DzBestiary::Mesh& mesh){
    DzNight::Enemy b;b.select(id);
    int lefts=0,highs=0;
    for(int k=0;k<36;k++){
        b.chooseLead();assert(b.streak<=2);
        lefts+=b.left;highs+=b.high;
        assert(b.strikeFacing(.7f,b.left?-.7f:.7f)>.7f);
        assert(b.strikeFacing(.7f,b.left?.7f:-.7f)<.7f);
    }
    assert(lefts && lefts<36 && highs && highs<36);
    b.select(id);assert(launch(b,300,true));
    auto seed=b.rhythm;
    b.decide(.01f,130,1,true);assert(b.rhythm==seed);
    bool side=b.leadLeft();assert(b.decide(2,130,1,true)==DzCombat::Intent::Bite);
    if(b.Combo)assert(side!=b.leadLeft());
    M a[128]{},c[128]{};
    mesh.Sample(2,.57f,a);mesh.Sample(2,.57f,c);
    Drive d;d.weight=1;d.time=First;
    if(id==Id){pose(a,d);pose(c,d);}
    b.follow=false;b.left=false;strike(a,b,.57f,d);b.left=true;strike(c,b,.57f,d);
    assert(std::memcmp(a,c,sizeof(a))!=0);
    if(id==Id){swapClaws(c);assert(std::memcmp(a,c,sizeof(a))==0);}
    if(b.Form!=Species::Spider){
        int j=b.Form==Species::Hound?14:12;
        auto bind=Bind[int(b.Form)-1];
        assert(Apply(c[j+2],bind[j+2]).X>Apply(a[j+2],bind[j+2]).X);
        assert(Apply(a[j+20],bind[j+20]).X>Apply(c[j+20],bind[j+20]).X);
        for(int k:{j,j+18})assert(length(Apply(a[k],bind[k+1])-Apply(a[k+1],bind[k+1]))<.1f);
    }
}
/** The knee and hock must remain coincident across the parent/child transforms. */
void continuity(const M* bones,Species form){
    const V* bind=Bind[int(form)-1];
    const int first=form==Species::Hound?9:7;
    for(int side:{0,18})for(int i:{1,2}){
        int j=first+side+i;
        assert(length(Apply(bones[j-1],bind[j])-Apply(bones[j],bind[j]))<.15f);
    }
}
/** Sample native combat, landing, slopes, evasion and impact on the actual skinned model. */
void replay(int id,const DzBestiary::Mesh& source){
    auto mesh=source;assert(DzNight::sculpt(mesh,id));
    auto form=DzNight::rig(id);Stride s;M bones[128]{};
    for(int i=0;i<60;i++){
        if(i==45)s.hit({-1,1,0});
        advance(s,form,1.f/30,190,i<12?190:0,300-10*i,i>=20 && i<36);
        bool attack=i>=25 && i<45 && id!=Id;
        mesh.Sample(attack?2:0,attack?(i-25)/20.f:i/60.f,bones);
        int samples=0;
        animate(bones,id,s,{},attack,[&](V x){++samples;return x.X*.32f+5*std::sin(x.Y*.08f);},attack?(i-25)/20.f:0.f,i%2?1.f:-1.f);
        assert(samples==(form==Species::Spider?8:2));
        if(form!=Species::Spider)continuity(bones,form);
        for(unsigned j=0;j<mesh.Bones;j++)for(float v:bones[j].M)assert(std::isfinite(v));
        for(size_t j=0;j<mesh.Vertices.size();j+=97){
            float p[3]{},n[3]{};DzBestiary::Skin(mesh.Vertices[j],bones,p,n);
            for(float q:p)assert(std::isfinite(q) && std::abs(q)<600);
        }
    }
}
}
/** Replay every actual bestiary variant, including the four base rigs. */
int main(){
    using namespace LocTest;
    const char* files[]={"tarantula","werewolf","horned-demon","antler-wraith"};
    int total=0;
    for(int rig=0;rig<4;rig++){
        steps(Species(rig));
        auto root=std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
        std::ifstream in(root/"Content"/(std::string(files[rig])+".dzb"),std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
        DzBestiary::Mesh mesh;assert(mesh.Load(bytes.data(),bytes.size()));
        for(int id=0;id<DzNight::Count;id++)if(int(DzNight::rig(id))==rig){
            for(int mode=0;mode<5;mode++)encounter(id,mode);
            sides(id,mesh);replay(id,mesh);++total;
        }
    }
    assert(total==DzNight::Count);
}
