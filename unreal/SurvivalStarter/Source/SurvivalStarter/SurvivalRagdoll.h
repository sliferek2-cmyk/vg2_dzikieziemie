#pragma once
#include "SurvivalDirectionalDeath.h"
#include "SurvivalLandmarks.h"

/** Position based dynamics in the frozen mesh frame. Distances in cm, fixed 90 Hz. */
namespace DzRag {
using V=DzTarantula::Point;
using M=DzBestiary::Matrix;
using DzTarantula::Apply;
using DzCombat::Species;
constexpr float Dt=1.f/90.f;
/** Vector sum. */
inline V operator+(V a,V b){return {a.X+b.X,a.Y+b.Y,a.Z+b.Z};}
/** Relative displacement. */
inline V operator-(V a,V b){return {a.X-b.X,a.Y-b.Y,a.Z-b.Z};}
/** Scale displacement. */
inline V operator*(V a,float k){return {a.X*k,a.Y*k,a.Z*k};}
/** Projection product. */
inline float dot(V a,V b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
/** Rotation axis. */
inline V cross(V a,V b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
/** Euclidean length. */
inline float length(V a){return std::sqrt(dot(a,a));}
/** Normalize with a finite fallback. */
inline V unit(V a){return a*(1.f/std::max(.00001f,length(a)));}
/** Shortest arc quaternion, including the antiparallel limit. */
inline V swing(V a,V b,V p){
    a=unit(a);b=unit(b);
    V q=cross(a,b);
    float w=1+dot(a,b);
    if(w<.00001f){q=unit(cross(a,std::abs(a.X)<.8f?V{1,0,0}:V{0,1,0}));w=0;}
    return p+cross(q,p*w+cross(q,p))*(2.f/(dot(q,q)+w*w));
}
struct Particle {V rest,p,old;float radius,inv;};
/** Velocity in cm/s and equal opposite impulse in kg cm/s for the obstacle. */
struct Exchange {V velocity,impulse;};
/** Solve a closing contact with inelastic normal response and bounded friction.
 * The inverse mass of a prescribed moving platform is zero.
 */
inline Exchange collide(V velocity,V surface,V normal,float invJoint,float invSurface){
    V relative=velocity-surface;
    float speed=dot(relative,normal);
    if(speed>=0 || invJoint<=0 || invSurface<0)return {velocity,{}};
    V tangent=relative-normal*speed;
    float friction=std::min(.21f,-.58f*speed/std::max(.0001f,length(tangent)));
    V impulse=(normal*speed+tangent*friction)*(1.f/(invJoint+invSurface));
    return {velocity-impulse*invJoint,impulse};
}
struct Link {int a,b;float low,high;};
struct Segment {int a,b,first,last;};
struct Body {
    std::vector<Particle> nodes;
    std::vector<Link> links;
    std::vector<Segment> parts;
    int sideA=0,sideB=0;
    bool spider=false;
    float elapsed=0;
    /** Convert the relative solver weights into inverse kilograms. */
    float inverseScale=1;
    /** Capture a joint from the last visible pose. */
    int add(V p,float r,float inv=1){
        nodes.push_back({p,p,p,r,inv});return int(nodes.size())-1;
    }
    /** Limit a chord length to bound a joint angle without locking the limb. */
    void link(int a,int b,float lo=1,float hi=1){
        float d=length(nodes[a].rest-nodes[b].rest);
        links.push_back({a,b,d*lo,d*hi});
    }
    /** Register a rigid segment and its dependent skin bones. */
    void bone(int a,int b,int first,int last){
        link(a,b);parts.push_back({a,b,first,last});
    }
    /** Build the two shoulder, hip and distal chains from the imported pivots. */
    void upright(Species s,const M* pose,int count){
        const auto* bind=Bind[int(s)-1];
        const float k=s==Species::Warden?1.18f:(s==Species::Wraith?.86f:1.f);
        auto joint=[&](int i,float r,float mass){return add(Apply(pose[i],bind[i]),r*k,mass);};
        joint(1,17,.30f);joint(3,19,.26f);joint(5,16,.55f);
        bone(0,1,0,3);bone(1,2,4,s==Species::Hound?8:6);link(0,2,.87f,1.04f);
        const int start=s==Species::Hound?9:7;
        for(int i:{start,start+18}){
            int h=joint(i,10,.45f),n=joint(i+1,10,.8f),a=joint(i+2,8,1),t=joint(i+3,6,1);
            link(0,h);link(1,h);bone(h,n,i,i);bone(n,a,i+1,i+1);bone(a,t,i+2,i+3);
            link(h,a,.56f,1.09f);link(n,t,.73f,1.15f);link(0,n,.65f,1.10f);
            int u=joint(i+5,11,.48f),e=joint(i+6,8,1),w=joint(i+7,9,1);
            bone(1,u,i+4,i+4);link(0,u);link(2,u,.85f,1.15f);
            bone(u,e,i+5,i+5);bone(e,w,i+6,i+17);
            link(u,w,.46f,1.05f);link(1,e,.63f,1.45f);
        }
        sideA=7;sideB=14;
        link(3,10);link(7,14);link(3,14);link(10,7);link(3,7);link(10,14);
        int prev=0,prior=1;
        for(int i=start+36;i<count;++i){
            int tip=joint(i,5,1.4f);
            if(i==start+36)link(prev,tip);
            else bone(prev,tip,i-1,i==count-1?i:i-1);
            link(prior,tip,.70f,1.18f);prior=prev;prev=tip;
        }
    }
    /** Rigid abdomen with ten individually articulated appendages. */
    void arachnid(const M* pose){
        add(Apply(pose[1],{-24,0,28}),22,.25f);
        add(Apply(pose[1],{24,0,26}),18,.25f);
        bone(0,1,0,4);
        for(bool right:{false,true}) for(auto l:DzTarantula::Left){
            if(right){l.First+=15;l.Hip.Y*=-1;l.Knee.Y*=-1;l.Ankle.Y*=-1;}
            int f=l.First;
            int h=add(Apply(pose[f],l.Hip),5,.3f);
            int n=add(Apply(pose[f+1],l.Knee),5);
            int a=add(Apply(pose[f+2],l.Ankle),4);
            V tip=l.Ankle+unit(V{l.Ankle.X-l.Knee.X,l.Ankle.Y-l.Knee.Y,-42})*l.Tip;
            int t=add(Apply(pose[f+2],tip),3);
            link(0,h);link(1,h);
            if(h>2)link(2,h);
            if(h>22)link(22,h);
            bone(h,n,f,f);bone(n,a,f+1,f+1);bone(a,t,f+2,f+2);
            link(h,a,.45f,1.13f);link(n,t,.42f,1.12f);
        }
        sideA=2;sideB=22;
    }
    /** Initialize Verlet velocity from the final horizontal hit and lever height. */
    void start(Species s,const M* pose,int count,V dir,float damage){
        *this=Body{};spider=s==Species::Spider;
        if(spider) arachnid(pose); else upright(s,pose,count);
        float sum=0;
        for(const auto& q:nodes)sum+=1.f/q.inv;
        const float mass=spider?38.f:(s==Species::Warden?235.f:(s==Species::Hound?105.f:60.f));
        inverseScale=sum/mass;
        const float speed=(s==Species::Warden?155.f:210.f)+std::min(damage,60.f)*2;
        for(auto& q:nodes){
            float arm=std::clamp(q.p.Z/(spider?46.f:145.f),0.f,1.35f);
            q.old=q.p-(dir*(speed*arm)+V{0,0,42*arm})*Dt;
        }
    }
    /** Project one distance constraint according to inverse masses. */
    void project(Link l){
        auto& a=nodes[l.a];auto& b=nodes[l.b];V d=b.p-a.p;float len=length(d);
        if(len<.0001f)return;
        V correction=d*((len-std::clamp(len,l.low,l.high))/(len*(a.inv+b.inv)));
        a.p=a.p+correction*a.inv;b.p=b.p-correction*b.inv;
    }
    /** Contract each tarsus toward its own root with a staggered onset. */
    void curl(){
        for(int h=2;h<42;h+=4){
            float phase=elapsed-.07f*((h-2)/4%5)-(h>=22?.09f:0.f);
            float amount=DzTarantula::Ease(phase/.98f);
            float reach=length(nodes[h+3].rest-nodes[h].rest);
            const float limit=reach*(1-amount)+(h==18||h==38?15.f:31.f)*amount;
            project({h,h+3,0,limit});
        }
    }
    /** Adapter for fixed terrain queries. Retain the original tangential damping. */
    template<class Sweep> void step(Sweep sweep){
        advance([&](Particle& q,float){
            V n{},p=q.p;
            if(sweep(q.old,p,q.radius,n)){
                V v=p-q.old;
                q.p=p;q.old=p-(v-n*dot(v,n))*.79f;
            }
        });
    }
    /** Advance gravity and internal constraints with a per-joint contact resolver. */
    template<class Resolve> void advance(Resolve resolve){
        elapsed+=Dt;
        for(auto& q:nodes){
            V p=q.p;q.p=p+(p-q.old)*.994f+V{0,0,-980*Dt*Dt};q.old=p;
        }
        for(int pass=0;pass<8;++pass){
            if(spider)curl();
            for(auto l:links)project(l);
            if(pass%2==0)for(int i=0;i<int(nodes.size());++i)for(int j=0;j<i;++j){
                float r=.88f*(nodes[i].radius+nodes[j].radius);
                if(length(nodes[i].p-nodes[j].p)<r && length(nodes[i].rest-nodes[j].rest)>r)
                    project({i,j,r,10000});
            }
            if(pass==3 || pass==7)for(auto& q:nodes)resolve(q,q.inv*inverseScale);
        }
    }
    /** Carry the original bone frame with a segment, using shoulder width to recover torso twist. */
    M transform(Segment b)const{
        auto& a=nodes[b.a];auto& end=nodes[b.b];
        V from=end.rest-a.rest,to=end.p-a.p,axis=unit(to);
        V before=swing(from,to,nodes[sideB].rest-nodes[sideA].rest);
        V after=nodes[sideB].p-nodes[sideA].p;
        before=before-axis*dot(before,axis);after=after-axis*dot(after,axis);
        auto rotate=[&](V v){
            V u=swing(from,to,v);
            return b.a==0 && b.b==1?swing(before,after,u):u;
        };
        V x=rotate({1,0,0}),y=rotate({0,1,0}),z=rotate({0,0,1}),p=a.p-rotate(a.rest);
        return M{{x.X,y.X,z.X,p.X,x.Y,y.Y,z.Y,p.Y,x.Z,y.Z,z.Z,p.Z}};
    }
    /** Skin all bones from simulated frames, including fingers and ears. */
    void skin(const M* pose,M* out)const{
        for(auto b:parts){
            M m=transform(b);
            for(int i=b.first;i<=b.last;++i)out[i]=DzFall::Compose(m,pose[i]);
        }
    }
};
}
