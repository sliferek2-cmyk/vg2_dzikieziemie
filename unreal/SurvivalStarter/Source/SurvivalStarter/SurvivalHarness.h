#pragma once
#include "SurvivalForgeModel.h"
#include "SurvivalInventoryModel.h"
#include <array>

namespace DzHarness {
using DzForge::V;
using DzForge::Dye;
using DzForge::Tau;

constexpr DzForge::Palette colours[]={
    {0x397863,0xd4ac70,0x88efc2,0x153e37},
    {0x52769a,0xe6be76,0x74d9ff,0x1d385b},
    {0x535469,0xe2af5a,0xff6452,0x781c34}
};
struct Vertex {V pos; Dye dye;};
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<int> indices;
    // Share vertices along curved panels, including the wrap seam.
    template<class Surface> void grid(int cols,int rows,bool wrap,Surface surface){
        const int base=int(vertices.size()),width=wrap?cols:cols+1;
        for(int j=0;j<=rows;++j)for(int i=0;i<width;++i)
            vertices.push_back(surface(double(i)/cols,double(j)/rows));
        for(int j=0;j<rows;++j)for(int i=0;i<cols;++i){
            const int a=base+j*width+i,b=base+j*width+(i+1)%width;
            indices.insert(indices.end(),{a,b,b+width,a,b+width,a+width});
        }
    }
    void oval(V centre,V radius,Dye dye,int sides=20){
        grid(sides,10,true,[&](double u,double v){
            const double a=u*Tau,b=(v-.5)*3.12;
            return Vertex{centre+V{radius.x*std::cos(a)*std::cos(b),
                radius.y*std::sin(a)*std::cos(b),radius.z*std::sin(b)},dye};
        });
    }
    // A rolled lip follows the complete rim rather than a strip of flat triangles.
    void shell(V a,V b,double x,double y,double X,double Y,Dye shade,double dip=0,double bulge=0){
        grid(32,6,true,[&](double u,double v){
            const double t=Tau*u,w=std::sin(v*Tau*.5)*bulge;
            const double lip=(v==0 || v==1)?.48:0.;
            return Vertex{a+(b-a)*v+V{(x+(X-x)*v+w-lip)*std::cos(t),
                (y+(Y-y)*v+w-lip)*std::sin(t),-dip*std::cos(t)*std::cos(t)*(1-v)},shade};
        });
    }
    void rim(V centre,double x,double y,double radius,Dye dye,double dip=0){
        grid(32,6,true,[&](double u,double v){
            const double a=Tau*u,b=Tau*v,c=std::cos(b)*radius;
            return Vertex{centre+V{(x+c)*std::cos(a),(y+c)*std::sin(a),
                radius*std::sin(b)-dip*std::cos(a)*std::cos(a)},dye};
        });
    }
    // Parallel transport a round cord along a decorative seam.
    template<class Path> void cord(Path path,double radius,Dye dye,int segments=12){
        V axis{0,0,1},right{},up{};
        grid(7,segments,true,[&](double u,double v){
            if(u==0){
                const V tangent=DzForge::norm(path(std::min(1.,v+.001))-path(std::max(0.,v-.001)));
                if(DzForge::length(DzForge::cross(tangent,axis))<.02)axis={0,1,0};
                right=DzForge::norm(DzForge::cross(tangent,axis));
                up=DzForge::cross(right,tangent);
                axis=up;
            }
            return Vertex{path(v)+(right*std::cos(Tau*u)+up*std::sin(Tau*u))*radius,dye};
        });
    }
};
// Leaf, pine sprig, sun, swept feathers, reeds, ruby, ice, spires, thorns and cinders.
struct Style {int count,sides; double rise,sweep,spread,width,curve,scallop;};
constexpr Style styles[]={
    {3,12,10,5,4,3.8,2,4},{4,7,14,10,2,2.1,1,7},
    {5,8,12,1,7,2.0,0,3},{3,10,8,19,3,3.1,4,6},
    {5,8,15,7,2,1.35,3,9},{2,5,13,4,4,4.7,1,5},
    {4,5,16,5,5,2.6,0,8},{3,4,19,2,3,3.5,0,10},
    {4,7,12,12,6,2.4,-5,9},{3,9,17,9,5,3.6,6,7}};
inline Dye tint(Dye original,const DzForge::Palette& source,int fabric,int trim){
    if(fabric>0 && fabric<=10){
        if(original==source.base)return DzForge::Sets[fabric-1].base;
        if(original==source.cloth)return DzForge::Sets[fabric-1].cloth;
    }
    if(trim>0 && trim<=10){
        if(original==source.edge)return DzForge::Sets[trim-1].edge;
        if(original==source.stone)return DzForge::Sets[trim-1].stone;
    }
    return original;
}
// Cosmetic silhouettes share the same rest-space anchors and skinning as the equipment.
inline void dress(Mesh& m,int kind,int slot,int cut,int rank,DzForge::Palette p){
    const double size=1.+kind*.095;
    const double accent=rank<0?1.:.9+.025*rank;
    // Lenticular feather, scale or horn with curved spine and a polished ridge.
    auto blade=[&](V root,V delta,V bend,double width,double depth,Dye tone,bool horn=false){
        const auto axis=DzForge::norm(delta);
        const auto across=DzForge::norm(DzForge::cross(axis,V{1,0,0}));
        const auto normal=DzForge::cross(across,axis);
        const auto spine=[&](double v){return root+delta*v+bend*(4*v*(1-v));};
        const auto taper=[&](double v){return .035+(horn?1.-v:.22*(1.-v)+.8*std::sin(v*3.14159));};
        m.grid(12,12,true,[&](double u,double v){
            const auto offset=across*(std::sin(Tau*u)*width)+normal*(std::cos(Tau*u)*depth);
            return Vertex{spine(v)+offset*taper(v),v<.09 || v>.91?p.edge:tone};
        });
        m.cord([&](double v){return spine(v)+normal*(depth*taper(v));},.32,p.edge);
    };
    if(slot==0){
        if(cut==2){
            // Flared helmet skirt and a crescent crest.
            for(int i=0;i<3;i++){
                m.grid(32,5,false,[&](double u,double v){
                    double a=.94+(Tau-1.88)*u,r=14.+kind*.5+i*1.35+v*1.6;
                    return Vertex{{3+(r+3)*std::cos(a),r*std::sin(a),166-4.*i-4.6*v+1.4*std::cos(a)},
                        v>.79?p.edge:i==1?p.cloth:p.base};
                });
            }
        }
        if(cut==3){
            m.shell({4,0,167},{4,0,172},16.6,14.4,16.,14.,p.edge);
            m.rim({4,0,172},16.,14.,.7,p.stone);
            for(int i=0;i<10;i++){
                const double a=i*Tau/10,x=std::cos(a),y=std::sin(a);
                const V q{4+15*x,13.4*y,171};
                blade(q,{3*x,3*y,(i%2?10.:16.)*accent},{-x,-y,0},3.6,2.4,p.edge,true);
                m.oval(q+V{1.6*x,1.6*y,.5},{1.6,1.6,2.},p.stone,10);
            }
        }
        for(double s:{-1.,1.}){
            if(cut==1)for(int j=0;j<4;j++)
                blade({7.-3*j,s*12.3,164.-j},{-12.-3*j,s*(6+j),accent*(18.-4*j)},
                    {0,s*2.,3},3.,1.65,j%2?p.edge:p.base);
            if(cut==2)blade({19,s*1.8,168},{-3,s*22,19*accent},{1,s*5.5,-4},3.6,1.75,p.edge,true);
            if(cut==4){
                blade({3,12*s,167},{-20,9*s,22*accent},{2,6*s,-4},4.6,4.7,p.cloth,true);
                blade({6,12*s,161},{-15,7*s,3},{0,1.5*s,2},3.2,2.2,p.base,true);
                blade({19,s*1.2,165},{-6,11*s,4},{1,0,-.8},1.6,1.9,p.edge);
            }
        }
    }
    for(double s:{-1.,1.}){
        if(slot==1){
            if(cut==1)for(int j=0;j<5;j++)
                blade({5.-j,23*s,141.-j*2},{-14.-j,s*(10+kind*2),9.-j*4},
                    {0,3*s,4},3.8,2.4,j%2?p.cloth:p.base);
            if(cut==2)for(int j=0;j<5;j++){
                const double z=143.-j*5.4,y=s*(26.+j*1.65+kind);
                m.shell({3,y,z-6},{3,y-s*2,z+2},14,6,12,5,j%2?p.cloth:p.base,1,.6);
                m.rim({3,y,z-6},14,6,.72,p.edge,1);
                for(double x:{-6.,0.,6.})m.oval({3+x,y+s*5.5,z-3},{.85,.85,1.35},p.stone,8);
            }
            if(cut==3){
                for(int j=0;j<11;j++){
                    double a=Tau*j/11;
                    m.oval({3+11*std::cos(a),s*(24+kind+8*std::sin(a)),137+2*std::sin(3*a)},
                        {4.7,4.6,6.1},j%2?p.edge:0xe9dcc1,12);
                }
                m.oval({18,21*s,134},{2.5,4.6,4.6},p.edge);
                m.oval({19.8,21*s,134},{1.6,3,3},p.stone);
            }
            if(cut==4)for(int j=0;j<4;j++)
                blade({8.-4*j,s*(25+kind),139.-j},{-4.-j,s*(10.+j),size*(14.-2*j)},
                    {0,2*s,-2},3.9,3.8,j%2?p.base:p.cloth,true);
            // Scalloped scales or a pair of ceremonial chains across the breastplate.
            if(cut==3){
                for(int j=0;j<2;j++)m.cord([&](double v){
                    double a=v*.82;
                    return V{3+25.7*std::cos(a),s*26.2*std::sin(a),122.-3*j+11.*v*v};},.65,p.edge,20);
            }else for(int j=0;j<3;j++)
                blade({25.-j, s*(7.+j*2),130.-5*j},{-5,s*(10.+kind),cut==1?6.:-5.},
                    {1,0,cut==2?0.:1.8},cut==4?4.:2.2,1.35,j%2?p.cloth:p.base);
        }
        if(slot>=2 && slot<=4){
            const V q=slot==2?V{11,22*s,49}:slot==3?V{10,24*s,33}:V{4,15*s,10};
            const double a=slot==4?.55:.85;
            if(cut==3)m.oval(q,{3*a,3*a,5*a},p.edge,12);
            for(int i=0;i<(cut==3?1:3);++i){
                const V direction=cut==1?V{-7,s*3,11}:cut==2?V{1,s*3,-6}:cut==3?V{1,s*3,8}:V{-3,s*6,7};
                blade(q+V{-2.*i,0,-3.*i}*a,direction*a,{0,s*a,0},a*(cut==2?4.:2.4),a*2,
                    i==1?p.edge:p.base,cut==4);
            }
        }
    }
}
inline constexpr DzForge::Palette finishes[]={
    {0xcdb689,0xffe6af,0x765034,0x405850},{0x834426,0xd39853,0xead6a1,0x393126},
    {0xb96537,0xf5bd77,0x70c2b9,0x194643},{0x535f6c,0xafbac2,0xdfb66f,0x29354a},
    {0x899ca9,0xdbe6ee,0x293947,0x163663},{0xb78a34,0xffdf83,0xb51b33,0x65132b},
    {0x396543,0xd3b570,0xaccf71,0x15382e},{0x634932,0xc5ac86,0xe7d8b8,0x302d2d},
    {0x842337,0xe8c271,0x9ca6ad,0x341828},{0x1d626b,0xefaf62,0x77d6cc,0x112e3e},
    {0x333743,0x92a4b9,0xc72d3c,0x191c24},{0xe1dfd1,0xd9a343,0x61bddf,0x24386c}
};
// Second workshop collection. The seams and plates follow the curved rest mesh.
inline void guildDetail(Mesh& m,int suit,int slot,const DzForge::Palette& p){
    const auto fur=[&](V root,double x,double y,double size,int count){
        for(int i=0;i<count;i++){
            const double a=Tau*i/count;
            m.oval(root+V{x*std::cos(a),y*std::sin(a),.18*size*std::sin(7*a)},
                {size,size,size*(1.15+.28*std::sin(11*a))},i%3?0x99816b:0xc2ad91,10);
        }
    };
    const auto feather=[&](V q,double side,double scale,int i){
        const auto axis=[&](double v){return q+V{-(7+i*2.7)*v*v,side*(3+i)*v,(20-3.5*i)*v+2.5*std::sin(v*3.14)}*scale;};
        m.grid(10,12,true,[&](double u,double v){
            const double w=(.05+std::sin(3.14*v))*scale;
            return Vertex{axis(v)+V{2.8*w*std::cos(Tau*u),side*w*std::sin(Tau*u),0},i%2?p.base:p.edge};
        });
        m.cord([&](double v){return axis(v)+V{0,side*scale*std::sin(3.14*v),0};},.3*scale,p.edge);
    };
    if(slot==0){
        if(suit==6){
            const auto hood=[&](double u,double v){
                const double a=u*Tau,b=std::cos(a),f=std::max(0.,b);
                return V{3-13*v*v+(18+3*f)*b*(1-.98*std::pow(v,3)),
                         (17.5-17*v*v)*std::sin(a),143+40*v+25*f*f*(1-v)};
            };
            m.grid(48,18,true,[&](double u,double v){return Vertex{hood(u,v),p.base};});
            m.cord([&](double u){return hood(u,0);},.86,p.edge,48);
            m.oval({-10,0,182},{2.5,2.4,2.4},p.base);
        }else if(suit==7){
            fur({4,0,167},15,12.6,3.3,25);
            m.oval({3,0,176},{12,10,6},p.cloth);
        }else if(suit==8){
            m.shell({3,0,161},{3,0,171},23,22,14.7,13,p.stone,-3,1.3);
            m.rim({3,0,161},23,22,.95,p.edge,-3);
            m.oval({3,0,171},{15,13.8,9.7},p.stone);
            m.rim({3,0,170},15.5,14.1,1.35,p.base);
        }else if(suit==9){
            m.shell({4,0,166},{3,0,185},16.6,14.4,1,1,p.base,0,2.9);
            m.oval({3,0,185},{2.6,2.6,2.6},p.edge);
            for(int j=0;j<4;j++)m.grid(28,4,false,[&](double u,double v){
                double a=1.05+u*(Tau-2.1),r=15.+j*.8+v;
                return Vertex{{3+(r+1)*std::cos(a),r*std::sin(a),166-4.7*(v+j)},v>.74?p.edge:p.cloth};});
            m.cord([](double v){return V{3-23*v,0,185+4*std::sin(v*3.14)-11*v*v};},2.1,p.stone,22);
        }else if(suit==10){
            m.grid(44,14,true,[&](double u,double v){
                const double a=Tau*u,b=std::cos(a),r=std::cos(v*1.56);
                return Vertex{{3+(18.+13*std::pow(std::max(0.,-b),3)*(1.-v))*r*b,
                    15*r*std::sin(a),160+21*std::sin(1.56*v)+5*b*(1-v)},p.base};});
            for(double s:{-1.,1.}){
                m.oval({20.3,5.7*s,162},{1.35,6.1,1.55},0x090d11);
                m.cord([&](double t){return V{21.-5*t*t,12*s*t,164+2*t};},.63,p.edge);
            }
        }else for(double s:{-1.,1.}){
            for(int j=0;j<4;j++)feather({5.-j*2,s*13,165.-j},s,1.1,j);
            m.oval({5,13.7*s,165},{4,2,4},p.edge);
            m.oval({5,15*s,165},{2.4,1.5,2.4},p.stone);
        }
    }
    if(slot==1){
        const auto front=[](double a,double t,double d){
            double w=std::sin(t*3.14),c=std::cos(a);
            return V{3+(20-6*t+6.65*w+d)*c,(22-5*t+6*w+d)*std::sin(a),114+30*t-6*c*c*(1-t)};
        };
        if(suit==6 || suit==7){
            if(suit==7)fur({2,0,141},17.7,22.,5.6,27);
            else{
                m.shell({3,0,134},{3,0,149},24,30,15,16,p.cloth,3);
                m.rim({3,0,134},24,30,.8,p.edge,3);
            }
            m.grid(6,30,false,[&](double u,double v){
                return Vertex{front(-.87+1.79*v+.26*(u-.5),v,.84),u==0||u==1?p.edge:0x502e20};});
            m.oval(front(0,.49,1.5),{1.5,4,4},p.edge);
            m.oval(front(0,.49,2.6),{1,2.5,2.5},p.stone);
        }
        if(suit==8){
            for(int j=0;j<5;j++)for(int i=-5;i<=5;i++){
                double a=(i+.45*(j%2))*.21,t=.11+j*.18;
                for(double d:{-.037,.037})m.oval(front(a+d,t,.44),{.69,.67,.67},p.edge,8);
            }
            for(double t:{.24,.76})m.cord([&](double v){return front(-1.12+2.24*v,t,.42);},.63,p.cloth,32);
        }
        if(suit==9)for(int j=0;j<5;j++)for(int i=-5;i<=5;i++){
            double a=i*.207,t=.035+j*.18;
            m.grid(5,6,false,[&](double u,double v){
                return Vertex{front(a+(u-.5)*.199,t+v*.189,.55+(1-v)*1.12),
                    v==0?p.edge:((i+j)%2?p.base:p.cloth)};});
            for(double d:{-.05,.05})m.oval(front(a+d,t+.126,1.1),{.56,.56,.65},p.edge,8);
        }
        if(suit>=10){
            for(double s:{-1.,1.}){
                for(int j=0;j<6;j++)m.cord([&](double t){
                    return front(s*(.055+j*.124)*(.35+1.19*t),.04+t*.92,.66);
                },j%2?.44:.79,p.edge,20);
                if(suit==11)for(int j=0;j<4;j++)feather({4.-j*2,s*(27+j),139.-j},s,.74,j);
                if(suit==10)for(int j=0;j<4;j++){
                    double z=138.-j*4;
                    m.shell({3,s*(24+j),z},{3,s*(23+j),z+5},16,12,13,9,p.base,4,.65);
                    m.rim({3,s*(24+j),z},16,12,.55,p.edge,4);
                }
            }
            m.oval({28,0,125},{1.65,4.2,6.6},p.edge);
            m.oval({29.1,0,125},{1.55,3.1,4.8},p.stone);
        }
    }
    if(slot>=2 && slot<=4)for(double s:{-1.,1.}){
        const V q=slot==2?V{18.7,s*14.5,48}:slot==3?V{14.6,s*17.,30}:V{7.3,s*10.,10};
        const double scale=slot==4?.64:1.;
        if(suit==7)fur(slot==2?V{5,14.5*s,54}:slot==3?V{3,17*s,40}:V{0,10*s,15},slot==4?7.:11.,slot==4?7.:9.,2.2*scale,16);
        else if(suit==8 || suit==9)for(int i=-1;i<=1;i++)for(double h:{-1.,1.})
            m.oval(q+V{-.27*i*i,scale*3*i,h*scale*2.6},{.9,.95,suit==9?2.45:.9},p.edge,8);
        else for(double sign:{-1.,1.})for(int i=0;i<(suit==6?1:3);i++)
            m.cord([&](double t){return q+V{-.6,sign*(1.+3.*std::sin(t*3.14)),(t-.5)*10.-2.*i}*scale;},.66*scale,p.edge);
    }
}

inline void historicDetail(Mesh& m,int suit,int slot,const DzForge::Palette& p){
    if(suit>=6){guildDetail(m,suit,slot,p);return;}
    constexpr Dye dark=0x291e1a,strap=0x54311e;
    if(slot==0){
        if(suit==0 || suit==1){
            for(int i=0;i<8;i++){
                double a=i*Tau/8;
                m.cord([&](double v){return V{4+15.2*std::cos(a)*std::cos(v*1.56),12.8*std::sin(a)*std::cos(v*1.56),
                    165+(13.9+1.4*std::cos(a)*(1-v))*std::sin(v*1.56)+1.4*std::cos(a)*(1-v)};},.37,suit?strap:p.edge);
            }
            if(suit==1){
                m.shell({4,0,166},{4,0,170},16,13.4,15.1,13,strap);
                for(int i=0;i<14;i++)m.oval({4+15.7*std::cos(Tau*i/14),13.3*std::sin(Tau*i/14),168},{.72,.72,.72},p.edge,8);
            }
        }else if(suit==2){
            m.shell({3,0,161},{4,0,170},24,21,15,12,p.base,-1.7);
            m.rim({3,0,161},24,21,.85,p.edge,-1.7);
        }else if(suit==3){
            m.shell({4,0,166},{3,0,185},16.5,14,1.3,1.3,p.base,0,2.1);
            m.oval({3,0,185},{1.6,1.6,1.4},p.stone);
            for(int i=0;i<6;i++)m.cord([&](double v){
                double a=Tau*i/6,r=2.2*std::sin(v*3.14);
                return V{4-v+((16.8-15.5*v)+r)*std::cos(a),(14.3-13*v+r)*std::sin(a),166+19*v};
            },.42,p.edge);
        }else if(suit==4){
            m.shell({4,0,147},{4,0,179},17.5,15,16.3,14,p.base);
            m.oval({4,0,178},{16.5,14.4,3.8},p.base);
            for(double z:{148.,165.,178.})m.rim({4,0,z},17.5-.038*(z-147),15.-.03*(z-147),.85,p.edge);
            for(double s:{-1.,1.}){
                m.oval({20.6,5*s,162},{1.35,5.,1.65},0x101419);
                for(int i=0;i<3;i++)m.oval({21.7-i*.45,s*(3.+i*2.7),154},{.9,.72,3.4},dark,10);
            }
            m.oval({21.6,0,162},{.95,1.3,14},p.edge);
        }else{
            m.oval({4,0,180},{4.,4.,3.6},p.edge);
            for(int i=-2;i<=2;++i)m.grid(10,20,true,[&](double u,double v){
                double r=.35+3.1*std::sin(3.14*v);
                return Vertex{{4-22*v*v+r*std::cos(Tau*u),i*3.3*v+r*std::sin(Tau*u),
                    181+15*std::sin(v*2.75)-i*i*v},i==0?p.edge:i%2?p.stone:p.cloth};
            });
        }
    }
    if(slot==1){
        // Evaluate the decorated front directly on the fitted convex breastplate.
        const auto front=[](double a,double t,double d){
            double w=6.65*std::sin(t*3.14),c=std::cos(a);
            return V{3+(20-6*t+w+d)*c,(22-5*t+w*6/6.65+d)*std::sin(a),114+30*t-6*c*c*(1-t)};
        };
        if(suit==0 || suit==4 || suit==5){
            for(int i=-6;i<=6;++i)m.cord([&](double v){
                return front(i*.17*(suit==0?1.:.43+.64*v),v,.3);
            },suit==0?.33:.56,suit==0?0x997953:p.edge,18);
            if(suit==0)for(int j=1;j<=6;j++)m.cord([&](double v){return front(-1.1+2.2*v,j/7.,.3);},.31,0x997953,32);
        }
        if(suit==1)for(double s:{-1.,1.}){
            m.grid(4,26,false,[&](double u,double v){
                return Vertex{front(s*(1.55*v-.7+.18*(u-.5)),v,.9+.2*s),u==0||u==1?p.edge:strap};
            });
            for(int i=1;i<=6;i++)m.oval(front(s*(1.55*i/7.-.7),i/7.,1.35),{.64,.64,.64},p.edge,8);
        }
        if(suit==2)for(int j=0;j<6;++j)for(int i=-5;i<=5;++i){
            const double a=(i+.45*(j%2))*.211,t=.11+j*.147;
            m.grid(8,4,false,[&](double u,double v){
                double x=u*2-1;
                return Vertex{front(a+.105*x,t+.12*v-.085*(1-v)*(1-x*x),.42+1.45*(1-v)),
                    v==0?p.edge:(i+j)%2?p.base:0x9b4726};
            });
        }
        if(suit==3)for(int j=0;j<12;++j)for(int i=-9;i<=9;++i){
            auto centre=front((i+.5*(j%2))*.128,.065+j*.078,.68);
            m.grid(9,4,true,[&](double u,double v){
                double a=Tau*u,b=Tau*v;
                return Vertex{centre+V{.36*std::sin(b)+.45*std::cos(a),
                    (1.55+.32*std::cos(b))*std::cos(a),(1.6+.32*std::cos(b))*std::sin(a)},j%2?p.edge:0x818e99};
            });
        }
        if(suit==4 || suit==5)for(double s:{-1.,1.})for(int i=0;i<3;i++){
            const double y=s*(23.+i*1.9),z=131.-4.7*i;
            m.shell({3,y,z},{3,y-s*2,z+6},15,10,14,9,p.base,2);
            m.rim({3,y,z},15,10,.63,p.edge,2);
        }
        if(suit==5)for(int j=0;j<9;++j){
            double a=Tau*j/9;
            m.oval({28,6.6*std::sin(a),123+6.6*std::cos(a)},{1.5,1.5,1.5},p.edge,10);
        }
    }
    if(slot>=2 && slot<=4)for(double s:{-1.,1.}){
        const V q=slot==2?V{18.7,s*14.5,48}:slot==3?V{14.6,s*17.,30}:V{7.3,s*10.,10};
        const double scale=slot==4?.63:1.;
        for(int i=-1;i<=1;i++){
            const double y=i*scale*3.6;
            if(suit<2)m.oval(q+V{-.48*std::abs(i),y,0},{.9,.85,.85},p.edge,8);
            else if(suit<=3)m.oval(q+V{-.45*std::abs(i),y,0},{1.1,2.1*scale,(suit==2?4.:2.)*scale},i?p.base:p.edge,12);
            else m.cord([&](double t){return q+V{-.6*std::abs(i)-1.4*std::pow(2*t-1,2),y*(.6+t*.55),(t-.5)*scale*12};},suit==4?.45:.76,p.edge);
        }
    }
}
inline Mesh make(int kind,int slot,int rank=-1,int cut=0,int suit=-1){
    Mesh m;
    const auto p=suit>=0?finishes[suit]:rank<0?colours[kind]:DzForge::Sets[rank];
    const auto style=styles[rank<0?0:rank];
    const Dye leather=0x513428,bronze=0x95633c;
    if(slot==0){
        const double r=12.4+.42*kind;
        // A continuous curved crown, with a swept brow and a cutout around the face.
        m.grid(40,12,true,[&](double u,double v){
            const double a=u*Tau,b=v*1.56;
            return Vertex{{4+(r+2.5)*std::cos(a)*std::cos(b),r*std::sin(a)*std::cos(b),
                165+(13.5+kind)*std::sin(b)+1.4*std::cos(a)*std::cos(b)},p.base};
        });
        m.grid(32,8,false,[&](double u,double v){
            const double cut=.79+.35*(1-v),a=cut+u*(Tau-2*cut);
            const double back=.5-.5*std::cos(a);
            return Vertex{{4+(r+2.6+back*(1-v))*std::cos(a),(r+1.2*(1-v))*std::sin(a),
                153-9*back+(13+9*back+1.4*std::cos(a))*v},kind?p.base:p.cloth};
        });
        m.cord([&](double u){return V{4+(r+2.6)*std::cos(Tau*u),r*std::sin(Tau*u),
            165.6+1.4*std::cos(Tau*u)};},.85,p.edge,40);
        for(double s:{-1.,1.}){
            m.cord([&](double v){const double a=.79+.35*(1-v),back=.5-.5*std::cos(a);
                return V{4+(r+2.6+back*(1-v))*std::cos(a),s*(r+1.2*(1-v))*std::sin(a),
                    153-9*back+(13+9*back+1.4*std::cos(a))*v};},.55,p.edge);
            m.oval({5,s*r,161},{2.5,.9,2.5},p.edge,12);
            if(kind==2 && rank<0 && !cut && suit<0){
                m.grid(12,10,true,[&](double u,double v){
                    double w=3.1*(1-v)+.18;
                    return Vertex{{3-14*v*v+w*std::cos(Tau*u),s*(11+7*std::sin(v*2))+w*std::sin(Tau*u),
                        166+17*v},v<.3?bronze:p.edge};
                });
            }
        }
        if(kind){
            m.cord([&](double v){double a=v*3.1;
                return V{4+(r+2.7)*std::cos(a),0,165+(14.+kind)*std::sin(a)+1.4*std::cos(a)};},1.05,p.edge,22);
            m.oval({19,0,162},{1.4,1.3,6.6},p.edge);
        }
        m.oval({19.1,0,167.5},{1.25,2.2,2.75},bronze);
        m.oval({20,0,167.5},{.9,1.55,2.05},p.stone);
        if(kind==2 && suit!=4){
            m.grid(24,6,false,[&](double u,double v){
                double a=(u-.5)*2.27;
                return Vertex{{5+(14.5+v)*std::cos(a),13.3*std::sin(a),148+10*v+2*std::sin(a)*std::sin(a)},p.base};
            });
            for(int i=-3;i<=3;i++){
                double a=i*.19;
                m.cord([&](double v){return V{5+(15.+.65*v)*std::cos(a),13.55*std::sin(a),150+6*v+2*std::sin(a)*std::sin(a)};},.42,0x191d29,5);
            }
        }
    }else if(slot==1){
        m.shell({3,0,78},{3,0,96},23.8,29.3,18,22,p.cloth,4);
        m.rim({3,0,78},23.7,29.3,.76,p.edge,4);
        m.shell({3,0,91},{3,0,137},17,20,20,23,p.cloth,0,1.6);
        for(int i=0;i<3;i++){
            const double z=100+5*i;
            m.shell({3,0,z},{3,0,z+7},18.5+i,21+i,18.+i,21.+i,kind?p.base:leather,2,.55);
            m.rim({3,0,z},18.5+i,21+i,.54,kind?p.edge:bronze,2);
        }
        m.shell({3,0,94},{3,0,100},19.3,22.7,19,22,leather,0,.4);
        m.oval({23,0,97},{1.3,5,3.8},p.edge);
        m.oval({24,0,97},{1,3.6,2.4},bronze);
        // Fitted breastplate and a high padded gorget.
        m.grid(40,16,true,[&](double u,double v){
            double a=Tau*u,dome=std::sin(3.14*v);
            return Vertex{{3+(20-6*v+6.65*dome)*std::cos(a),(22-5*v+6*dome)*std::sin(a),
                114+30*v-6*std::cos(a)*std::cos(a)*(1-v)},p.base};
        });
        m.rim({3,0,114},20,22,.95,p.edge,6);
        m.shell({3,0,140},{3,0,148},16,18,13,15,p.cloth,0,1);
        m.rim({3,0,147},13.4,15.4,.95,p.edge);
        for(double s:{-1.,1.}){
            for(int i=0;i<kind+1;i++){
                double z=141.-i*4.6,x=10.4+kind*1.7-i*.7,y=7.8+kind*1.9-i*.7;
                V centre{3,s*(21.5+kind),z-6};
                m.grid(28,8,true,[&](double u,double v){
                    const double a=Tau*u,b=1.55*v;
                    return Vertex{centre+V{x*std::cos(a)*std::cos(b),y*std::sin(a)*std::cos(b),
                        (9+kind)*std::sin(b)-2*std::cos(a)*std::cos(a)*(1-v)},kind?p.base:leather};
                });
                m.rim(centre,x,y,.74,p.edge,2);
            }
            for(int i=0;i<3;i++){
                const double a=.64+i*.23;
                m.oval({3+19.5*std::cos(a),s*22.6*std::sin(a),97},{.7,.7,.7},p.edge,8);
            }
            if(suit<0)for(int i=0;i<=kind;++i)m.cord([&](double v){
                const double t=.4+.44*v-.09*i,a=(.88+.09*i)*v;
                const double d=std::sin(3.14*t);
                return V{3+(20.4-6*t+6.65*d)*std::cos(a),s*(22.4-5*t+6*d)*std::sin(a),
                    114+30*t-6*std::cos(a)*std::cos(a)*(1-t)};
            },i?.43:.85,p.edge);
        }
        if(suit<0 || suit==5){
        m.oval({26.9,0,123},{1.6,5.1,6.4},bronze);
        m.oval({28,0,123},{1.25,4.2,5.45},p.edge);
        m.oval({29,0,123},{1.15,3.1,4.2},p.stone);
        }
    }else if(slot==5){
        const auto cloth=[&](double u,double v){
            const double fold=std::cos(u*3.5*Tau);
            return V{-16-11*v-4*std::sin(v*3.14)+fold*(1.15+1.6*v)+3*u*u,
                u*(19+(cut==2?-3.:cut==3?14.:10.)*v),142+
                std::pow(v,3)*(suit==6?21*u*u:suit==7?10.+4*std::cos(u*5*Tau):suit==8?14.:
                    suit==9?21.*std::exp(-u*u*22.):suit==10?20.*std::abs(u):suit==11?8.*std::cos(u*2*Tau):cut==1?23.*(1.-std::abs(u)):cut==2?13.:cut==3?-8.+6*u*u:
                    cut==4?14.*std::abs(std::sin(u*3.14159*3.)):0.)-(66+12*kind)*v+u*u*(8*v-4)+.55*fold*v+
                    (rank<0?0.:style.scallop*std::pow(v,4)*(.5-.5*std::cos(u*style.count*3.14159)))};
        };
        m.grid(48,24,false,[&](double u,double v){
            return Vertex{cloth(u*2-1,v),p.cloth};
        });
        auto thread=[&](auto curve,double width,Dye tone,int steps){
            m.grid(steps,1,false,[&](double u,double v){
                V a=curve(std::max(0.,u-.001)),b=curve(std::min(1.,u+.001));
                const double t=std::atan2(b.z-a.z,b.y-a.y);
                const V q=curve(u);
                const double dx=-std::sin(t)*(v-.5)*width,dy=std::cos(t)*(v-.5)*width;
                return Vertex{cloth(q.y+dx/25,q.z+dy/78)+V{-.55,0,0},tone};
            });
        };
        for(double s:{-1.,1.}){
            for(double d:{.975,.89})thread([&](double v){return V{0,s*d,v*.963};},d>.9?1.2:.45,p.edge,30);
            for(int i=0;i<3;i++){
                thread([&](double v){
                    double x=std::sin(v*1.57),y=std::sin(v*3.14);
                    if(suit==6)return V{0,s*(.57-.13*i)*y,.26+.36*v-.055*i};
                    if(suit==7)return V{0,s*(.12+.14*i+.09*y),.32+.25*v+.03*i};
                    if(suit==8)return V{0,s*.58*v,.55-.105*i-.18*v};
                    if(suit==9)return V{0,s*(.57-.14*i)*(1.-std::abs(2*v-1)),.16+.56*v};
                    if(suit==10)return V{0,s*(.06+i*.095)*y,.16+.52*v};
                    if(suit==11)return V{0,s*(.05+.68*v),.55-.08*i-.26*v+.1*y};
                    if(suit>=0)return V{0,s*(.58-.11*i)*std::sin(v*3.14159),.2+.49*v+.045*std::sin((suit+1)*v*3.14159)};
                    if(cut==1)return V{0,s*(.04+(.70-.12*i)*x),.52-.07*i-.23*v+.08*y};
                    if(cut==2)return V{0,s*(.53-.11*i)*y,.19+.48*v};
                    if(cut==3)return V{0,s*(.18+i*.16)*v,.51-.20*v+.04*std::sin(v*Tau)};
                    if(cut==4)return V{0,s*(.06+.6*v),.29+.09*i+.12*y-.065*v};
                    if(kind==0)return V{0,s*(.02+.46*x-.07*i),.57-.10*i-.17*v+.045*y};
                    if(kind==1)return V{0,s*(.06+.60*v-.085*i),.44+.07*i-.21*v+.07*y};
                    return V{0,s*(.02+.48*x-.08*i),.49-.09*i-.16*v+.09*y};
                },1.65,p.edge,28);
            }
        }
        for(double t:{.935,.969})thread([&](double u){return V{0,2*u-1,t};},t>.95?1.3:.52,p.edge,48);
        thread([&](double v){return V{0,0,.18+v*.49};},1.6,p.edge,24);
        thread([&](double v){return V{0,.146*std::sin(Tau*v),.34+.076*std::cos(Tau*v)};},1.1,p.stone,36);
    }else for(double s:{-1.,1.}){
        const double y=(slot==2?14.5:slot==3?17.:10.)*s;
        if(slot==2){
            m.shell({5,y,48},{3,y,84},11,9,13,9.5,p.cloth,0,.65);
            for(int i=0;i<=kind;++i){
                const double z=69.-7*i;
                m.shell({5,y,z},{4,y,z+10},14.-i,10,12.-i,9.3,p.base,2,.75);
                m.rim({5,y,z},14.-i,10,.66,p.edge,2);
            }
            m.oval({14,y,48},{4,7.4,8.7},p.edge);
            m.oval({15.3,y,48},{3.6,6.6,7.8},kind?p.base:leather);
        }else if(slot==3){
            m.shell({4,y,8},{3,y,41},9,7.9,11.6,9.8,p.base,1,.6);
            m.rim({3,y,41},11.7,9.8,.93,p.edge,1);
            for(int i=0;i<=kind;++i){
                double z=34.-8*i;
                m.rim({3.4,y,z},11.9-.5*i,10.-i*.5,.68,kind?bronze:leather,2);
            }
            m.shell({10,y,.8},{10,y,6},20,9,20,9,leather,0,.5);
            m.rim({10,y,2},20.2,9.2,.7,p.edge);
            m.grid(30,8,true,[&](double u,double v){
                const double a=Tau*u,b=1.56*v;
                return Vertex{{10-4*v+20.4*std::cos(a)*std::cos(b),y+9.4*std::sin(a)*std::cos(b),
                    5.5+10*std::sin(b)},kind?p.base:leather};
            });
            m.oval({24,y,7.6},{8.5,8.7,6.8},kind?p.base:bronze);
        }else if(slot==4){
            m.shell({0,y,-4},{0,y,18},5.2,5.2,7.6,7.6,p.base,0,.42);
            for(int i=0;i<=kind+1;++i)m.rim({0,y,17.-i*6},7.6-i*.56,7.6-i*.56,.62,p.edge);
            m.oval({0,y,-6},{5.45,5.45,6.25},kind?p.base:leather);
        }
    }
    if(rank>=0){
        // Tapered relief with a separate ridge on each wing of the helmet and pauldrons.
        const auto plume=[&](V root,double sign,double order,double scale){
            const auto path=[&](double v){
                const double arc=std::sin(v*3.14159);
                return root+V{-style.sweep*v+order*4*v,
                    sign*((style.spread+order)*v+arc*style.curve*.48),
                    (style.rise-std::abs(order)*2)*v+arc*style.curve}*scale;
            };
            m.grid(style.sides,10,true,[&](double u,double v){
                const double width=scale*style.width*(.045+.53*(1-v)+.65*std::sin(v*3.14159));
                return Vertex{path(v)+V{width*std::cos(Tau*u),width*.68*std::sin(Tau*u),0},
                    v<.2?p.edge:v>.89?p.stone:rank==6 || rank==7?p.stone:p.base};
            });
            m.cord([&](double v){
                return path(v)+V{scale*style.width*(.045+.53*(1-v)+.65*std::sin(v*3.14159)),0,0};
            },.38*scale,p.edge);
        };
        for(double s:{-1.,1.}){
            for(int i=0;!cut && i<style.count;++i){
                const double o=i-(style.count-1)*.5;
                if(slot==0)plume({4+o*4,s*(10+kind*.48),169.-std::abs(o)},s,o,.92+.13*kind);
                if(slot==1)plume({3+o*4,s*(25+kind),140.-std::abs(o)},s,o,.5+kind*.16);
            }
            if(slot==0)m.oval({6,s*(12.7+.42*kind),166},{4,1.7,3.5},p.stone,12);
            if(slot==1)m.oval({5,s*(30.5+kind*2.),134},{5,2.1,4},p.edge,12);
        }
        // Repeat the sigil in relief on the breast, knees, greaves and bracers.
        const auto sigil=[&](V centre,double radius){
            m.cord([&](double v){
                const double a=v*Tau,d=radius*(1+.22*std::cos((rank+3)*a));
                return centre+V{0,d*std::cos(a),d*std::sin(a)};
            },radius*.12,p.edge,64);
            m.oval(centre,{.92,radius*.61,radius*.72},p.stone,12);
        };
        if(slot==1)sigil({29.1,0,123},6.6);
        for(double s:{-1.,1.}){
            if(slot==2)sigil({18.8,14.5*s,48},4.75);
            if(slot==3)sigil({14.6,17*s,32},4.);
            if(slot==4)sigil({7.1,10*s,11},3.5);
        }
        if(slot==5)for(auto& vertex:m.vertices){
            const double drop=std::clamp((138.-vertex.pos.z)/80.,0.,1.);
            vertex.pos.y*=1.+drop*(rank-4.5)*.032;
        }
    }
    if(suit>=0)historicDetail(m,suit,slot,p);
    if(cut) dress(m,kind,slot,cut,rank,p);
    return m;
}
inline const Mesh& model(int k,int p){
    static const auto meshes=[](){
        std::array<Mesh,18> all;
        for(int i=0;i<18;i++)all[i]=make(i/6,i%6);
        return all;
    }();
    return meshes[6*k+p];
}
inline const Mesh& regionalModel(int kind,int part,int rank){
    if(rank<0 || rank>=10)return model(kind,part);
    // Construct only the sections requested by the game thread.
    static std::array<Mesh,180> cache;
    auto& entry=cache[rank*18+kind*6+part];
    if(entry.vertices.empty())entry=make(kind,part,rank);
    return entry;
}
inline const Mesh& styledModel(int kind,int part,int rank,int cut){
    if(cut<=0 || cut>4)return regionalModel(kind,part,rank);
    // Keep only the active six custom components per game thread.
    struct Entry {int code=-1;Mesh mesh;};
    static thread_local std::array<Entry,6> last;
    auto& e=last[part];
    const int key=((rank+1)*3+kind)*5+cut;
    if(e.code!=key){e.mesh=make(kind,part,rank,cut);e.code=key;}
    return e.mesh;
}
inline const Mesh& historicalModel(int suit,int slot){
    static std::array<Mesh,SurvivalInventory::HistoricalCount*6> pieces;
    auto& piece=pieces[suit*6+slot];
    if(piece.vertices.empty())piece=make(SurvivalInventory::HistoricalClass(suit),slot,-1,0,suit);
    return piece;
}
inline V drape(V q,int k,double time,double wind,double speed,double wet,double snow,double lateral){
    const double t=std::clamp((140-q.z)/(64+12*k),0.,1.);
    const double power=(1-.19*k)*(1-.32*wet-.23*snow);
    const double ripple=std::sin(time*5.2-6*t+q.y*.06)+.32*std::sin(time*8.4-11*t);
    const double drag=t*t*power*(speed*37+wind*(17+5*ripple)+3+2*ripple);
    q.x-=drag;
    q.y+=t*t*power*(wind*(13+5*ripple)-lateral*18);
    q.z+=drag*.38;
    return q;
}
}
