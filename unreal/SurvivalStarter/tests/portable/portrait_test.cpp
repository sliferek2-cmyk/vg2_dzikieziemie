#include "SurvivalPortrait.h"
#include <cassert>
#include <vector>
int main(){
    using namespace SurvivalAvatar;
    for(int body=0;body<2;++body)for(int cut=0;cut<Options[Hair];++cut)
    for(int beard=0;beard<Options[Beard];++beard){
        Profile p;p.Set(Body,body);p.Set(Hair,cut);p.Set(Beard,beard);
        std::vector<Point> pts;
        int triangles=0;
        Studio::Detail(p,[&](Point q,int m,double k){
            q=Studio::Rest(q,p.Cm());
            assert(std::isfinite(q.X+q.Y+q.Z+k) && (m==7 || m==9));
            assert(q.Z>p.Cm()*.65 && q.Z<p.Cm()*1.08);
            pts.push_back(q);
            return int(pts.size())-1;
        },[&](int a,int b,int c){
            assert(a>=0 && b>=0 && c>=0 && a!=b && a!=c && b!=c);
            assert(std::max({a,b,c})<int(pts.size()));++triangles;
        });
        if(cut>=4 || beard>=3)assert(triangles>100);
        assert(p.Show(10)==(cut!=0));
        assert(p.Show(13)==(beard==1));
    }
}
