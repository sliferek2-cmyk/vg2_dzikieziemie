#include "SurvivalPortrait.h"
#include <cassert>
using namespace SurvivalAvatar;
int main(){
    Profile p;
    const Studio::Tone skin{.62,.42,.3},hair{.12,.06,.02};
    for(int body:{0,1}){
        p.Set(Body,body);
        for(int cut=0;cut<Options[Hair];++cut){
            p.Set(Hair,cut);
            const auto forehead=[&](double d){
                return Studio::Pigment(p,0,1,13,Studio::HeightOf(p)-d,skin,skin,hair);
            };
            assert(cut?forehead(3).r<.2:forehead(3).r>.55);
            assert(forehead(7).r>.5);
            int count=0;
            Studio::Detail(p,[&](Point q,int,double k){
                assert(std::isfinite(q.X+q.Y+q.Z+k));
                return count++;
            },[&](int a,int b,int c){
                assert(a>=0 && a<count && b>=0 && b<count && c>=0 && c<count);
            });
            assert(cut?count>0:count==0);
        }
    }
}
