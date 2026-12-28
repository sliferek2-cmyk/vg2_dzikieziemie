#pragma once
#include "SurvivalPortrait.h"
#include <array>
#include <vector>
#include <map>

namespace SurvivalAvatar::Studio {
// Immutable, shared per source mesh. All construction happens before posing or
// applying the profile. Coordinates stay in the source order and hundredths of cm.
struct FaceSurface {
    using Vertex=std::array<double,3>;
    using Triangle=std::array<int,4>;
    std::vector<Vertex> points;
    std::vector<Triangle> triangles;

    // Cache surface coordinates for the brow fibres. Their anchors follow
    // the same posed triangles as the forehead, even with extreme sliders.
    struct Anchor {
        int a=-1,b=-1,c=-1;
        double u=0,v=0,w=0,coverage=0;
    };
    static constexpr int BrowSteps=72,BrowRows=9;
    std::array<Anchor,2*BrowSteps*BrowRows> brows{};
    void bindBrows(double height){
        const bool male=height>170.;
        std::vector<Triangle> patch;
        for(const auto& t:triangles){
            const auto& q=points[t[1]];
            if(t[0]==0 && q[1]>700 && std::abs(height-q[2]*.01-8.8)<3.)patch.push_back(t);
        }
        for(int bank=0;bank<2;++bank)for(int j=0;j<BrowSteps;++j){
            const double t=double(j)/(BrowSteps-1),side=bank?1.:-1.;
            const double centre=(male?9.32:9.12)-(male?.48:.62)*std::sin(3.55*t)+.07*side*t;
            const double thick=(male?.392:.325)*(.52+.48*Smooth(t*8))*(1.-.85*Smooth((t-.42)/.6));
            for(int r=0;r<BrowRows;++r){
                auto& hit=brows[(bank*BrowSteps+j)*BrowRows+r];
                const double y=2.*r/(BrowRows-1)-1.;
                const double x=side*(1.00+4.83*t+.115*y*(1.-t));
                const double z=height-centre+thick*y;
                const double strand=.5+.5*std::sin(j*2.42-r*.47+side+.7*std::sin(j*7.));
                hit.coverage=Smooth(t*8.)*Smooth((1.-t)*9.)*Smooth((1.-std::abs(y))/.55)*(.77+.23*strand);
                double best=0;
                for(const auto& tri:patch){
                    const auto& a=points[tri[1]];const auto& b=points[tri[2]];const auto& c=points[tri[3]];
                    const double bx=b[0]-a[0],bz=b[2]-a[2],cx=c[0]-a[0],cz=c[2]-a[2];
                    const double det=bx*cz-cx*bz;
                    if(std::abs(det)<1.e-6)continue;
                    const double dx=x*100.-a[0],dz=z*100.-a[2];
                    const double v=(dx*cz-dz*cx)/det,w=(bx*dz-bz*dx)/det,u=1.-v-w;
                    if(std::min({u,v,w})< -1.e-6)continue;
                    const double front=u*a[1]+v*b[1]+w*c[1];
                    if(front>best){
                        best=front;
                        hit={tri[1],tri[2],tri[3],u,v,w,hit.coverage};
                    }
                }
            }
        }
    }

    template<std::size_t N,std::size_t F>
    FaceSurface(const short (&src)[N][3],const unsigned short (&faces)[F][4],double height){
        points.reserve(N+9000);
        triangles.reserve(F+18000);
        std::vector<double> weight(N);
        for(std::size_t i=0;i<N;++i){
            const auto& q=src[i];
            points.push_back({double(q[0]),double(q[1]),double(q[2])});
            const double a=std::abs(q[0]*.01),f=q[1]*.01,d=height-q[2]*.01;
            const double field=Smooth((d-4.)/4.)*Smooth((24.-d)/2.8)*Smooth((f-2.)/3.5);
            // Lock the eyelids, nose rim, mouth and ear attachments.
            const double eye=Smooth((2.55-std::abs(d-10.75))/1.55)*Smooth((6.3-a)/1.9);
            const double nose=Smooth((3.45-a)/1.82)*Smooth((3.9-std::abs(d-13.25))/1.6);
            const double mouth=Smooth((4.8-a)/1.9)*Smooth((2.37-std::abs(d-16.95))/1.2);
            const double ear=Smooth((a-6.55)/.95)*Smooth((6.6-f)/2.);
            const double lipDetail=.14*Blend((d-17.)/1.76)*Smooth((3.55-a)/.86)*Smooth((f-11.)/1.45);
            weight[i]=std::max(lipDetail,field*(1.-std::max({eye,nose,mouth,ear})));
        }
        struct Link {int opposite=-1,other=-1,mid=-1,count=0;};
        using Key=std::pair<int,int>;
        const auto key=[](int a,int b){return Key{std::min(a,b),std::max(a,b)};};
        std::map<Key,Link> edges;
        std::vector<std::vector<int>> ring(N);
        for(const auto& t:faces){
            if((t[0]!=0 && t[0]!=8) || !(weight[t[1]]+weight[t[2]]+weight[t[3]]>0.))continue;
            for(int j=0;j<3;j++){
                const int a=t[j+1],b=t[(j+1)%3+1],c=t[(j+2)%3+1];
                auto& edge=edges[key(a,b)];
                if(edge.count++==0){
                    edge.opposite=c;
                    ring[a].push_back(b);ring[b].push_back(a);
                }else edge.other=c;
            }
        }
        std::vector<int> active;
        for(const auto& item:edges)if(item.second.count!=2)
            weight[item.first.first]=weight[item.first.second]=0.;
        for(int i=0;i<int(N);i++)if(weight[i]>0. && ring[i].size()>=3)active.push_back(i);
        // Relax small ridges over a few rings. The final pass uses Loop's
        // valence-dependent even vertex mask paired with the edge stencil below.
        auto next=points;
        for(int pass=0;pass<4;++pass){
            for(int i:active){
                const double n=double(ring[i].size());
                const double alpha=pass==3?(n==3?.5625:.375):.34;
                for(int k=0;k<3;k++){
                    double sum=0.;
                    for(int j:ring[i])sum+=points[j][k];
                    next[i][k]=points[i][k]+weight[i]*alpha*(sum/n-points[i][k]);
                }
            }
            if(pass!=3)points.swap(next);
        }
        for(auto& item:edges){
            const int a=item.first.first,b=item.first.second;
            Link& e=item.second;
            const double w=.5*(weight[a]+weight[b]);
            if(e.count!=2 || w<=0.)continue;
            e.mid=int(next.size());
            Vertex v{};
            for(int k=0;k<3;k++){
                const double ends=points[a][k]+points[b][k];
                v[k]=.5*ends+.125*w*(points[e.opposite][k]+points[e.other][k]-ends);
            }
            next.push_back(v);
        }
        points.swap(next);
        // Split transition triangles on exactly the shared edges, leaving no T-junctions.
        for(const auto& t:faces){
            int mid[3]={-1,-1,-1},splits=0;
            if((t[0]==0 || t[0]==8) && (weight[t[1]]+weight[t[2]]+weight[t[3]]>0.)){
                for(int j=0;j<3;j++){
                    auto it=edges.find(key(t[j+1],t[1+(j+1)%3]));
                    if(it!=edges.end())mid[j]=it->second.mid;
                    if(mid[j]>=0)++splits;
                }
            }
            if(!splits){triangles.push_back({t[0],t[1],t[2],t[3]});continue;}
            if(splits==3){
                for(int j=0;j<3;j++)triangles.push_back({t[0],t[j+1],mid[j],mid[(j+2)%3]});
                triangles.push_back({t[0],mid[0],mid[1],mid[2]});
                continue;
            }
            int j=0;
            while((mid[j]>=0)!=(splits==1))++j;
            const int a=t[j+1],b=t[1+(j+1)%3],c=t[1+(j+2)%3];
            if(splits==1){
                triangles.push_back({t[0],a,mid[j],c});triangles.push_back({t[0],mid[j],b,c});
            }else{
                const int x=mid[(j+1)%3],y=mid[(j+2)%3];
                triangles.push_back({t[0],c,y,x});triangles.push_back({t[0],a,b,x});triangles.push_back({t[0],a,x,y});
            }
        }
        bindBrows(height);
    }
};
}
