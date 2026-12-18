#include "night_trees.h"
#include "front.h"
#include <cstring>
constexpr int F=1120,horizon=424;
constexpr double eye=1.68;
/** Actor space has X to the wearer's left, Y toward the tracking camera, Z up. */
struct V{double x,y,z;
 /** Sum of displacement vectors. */
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 /** Signed displacement. */
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 /** Scale a vector. */
 V operator*(double f)const{return {x*f,y*f,z*f};}
 /** Surface normal. */
 V cross(V a)const{return {y*a.z-z*a.y,z*a.x-x*a.z,x*a.y-y*a.x};}
 /** Euclidean length. */
 double len()const{return sqrt(x*x+y*y+z*z);}
};
struct Point{float x,y,z;};
struct Face{int a,b,c,m;};
vector<Point> samples[54];vector<Face> faces;vector<V> vertex;
float depth[H][W];
int n;double torsoX,wetCoat;
constexpr int rows=25,cols=33;
struct Spring{double angle=0,vel=0;
 /** Damped spring with velocity carried between substeps. */
 void drive(double aim,double rate,double dt){
  vel+=(rate*rate*(aim-angle)-1.48*rate*vel)*dt;
  angle+=dt*vel;
 }
};
Spring swing[3][rows],drag[3][rows];
/** Load immutable body samples and the six garment sockets. */
extern "C" void initmesh(){
 FILE* f=fopen("walker.bin","rb");assert(f);int nf;
 size_t count=fread(&n,4,1,f);count+=fread(&nf,4,1,f);
 assert(count==2&&n==30189&&nf==55184);
 faces.resize(nf);vertex.resize(n+6);
 count=fread(faces.data(),sizeof(Face),nf,f);assert(count==faces.size());
 for(auto &a:samples){a.resize(n+6);count=fread(a.data(),sizeof(Point),n+6,f);assert(count==a.size());}
 fclose(f);
}
/** Perspective projection with one shared camera for ground, cloth and body. */
V project(V a){
 double d=avatarZ-cam+a.y;return {960+F*(torsoX+a.x)/d,horizon+F*(eye-a.z)/d,d};
}
/** Flat-shaded depth-tested triangular facets. */
#include "layers.inc"
void tri(V a,V b,V c,C base,double intensity=1.){
 V normal=(b-a).cross(c-a);
 double len=normal.len();if(len<1e-10)return;
 normal=normal*(1/len);if(normal.y>0)normal=normal*(-1);
 double rim=pow(1-abs(normal.y),2);
 double light=.49+.47*max(0.,-.56*normal.x+.75*normal.z-.38*normal.y)+.20*rim;
 C color=mix(col(0x040810),base,light*intensity);
 color=mix(color,col(0xadd7f6),rim*.14+max(0.,normal.z)*.074);
 color=mix(color,col(0xffad5a),.12*max(0.,normal.x)*(.6+.4*sin(timeNow*1.9)));
 V start=a,side=b-a,down=c-a;
 a=project(a);b=project(b);c=project(c);
 V u=b-a,v=c-a;
 double det=u.x*v.y-u.y*v.x;
 if(abs(det)<.01)return;
 for(int y=max(0,int(ceil(min({a.y,b.y,c.y}))));y<=min(H-1,int(max({a.y,b.y,c.y})));y++){
  for(int x=max(0,int(ceil(min({a.x,b.x,c.x}))));x<=min(W-1,int(max({a.x,b.x,c.x})));x++){
   double i=((x-a.x)*v.y-(y-a.y)*v.x)/det,j=(u.x*(y-a.y)-u.y*(x-a.x))/det;
   if(i<-.00001||j<-.00001||i+j>1.00001)continue;
   double d=a.z+u.z*i+v.z*j;
   if(d<depth[y][x]){depth[y][x]=d;pix[y][x]=surface(color,start+side*i+down*j,normal);}
  }
 }
}
/** Blend the loop boundaries in vertex space with fixed connectivity. */
void sampleBody(double t){
 double phase=walkCycle-floor(walkCycle),run=stepAt(t,4.76,5.22)*(1-stepAt(t,9.58,10.02));
 auto pose=[phase](int i,int first,int size){
  int j=int(phase*size);double w=phase*size-j;
  auto a=samples[first+j][i],b=samples[first+(j+1)%size][i];
  return V{a.x,a.y,a.z}*(1-w)+V{b.x,b.y,b.z}*w;
 };
 for(int i=0;i<n+6;i++)vertex[i]=pose(i,0,30)*(1-run)+pose(i,30,24)*run;
 torsoX=-.57+.045*sin(.55*t)+.024*sin(6.283*walkCycle);
 wetCoat=.74*stepAt(t,0,5)*(1-.59*stepAt(t,8,14))+.26*stepAt(t,18,22);
}
/** Integrate three inertia chains with different stiffness and saturation under rain. */
void dynamics(double t){
 for(int s=0;s<6;s++){
  double time=t-(5-s)/144.;
  for(int m=0;m<3;m++)for(int j=0;j<rows;j++){
   double q=(j+1.)/rows;
   double w=field(torsoX,avatarZ,time-q*.36);
   double speed=.43+.46*stepAt(time,4.9,5.2)*(1-stepAt(time,9.6,9.95));
   double stride=sin(6.283185*walkCycle-q*3.5+m);
   double force=1.-.34*wetCoat;
   double target=force*w*(m==0?1.13:1.75)+.14*stride+.18*sin(6.8*time-6*q+m);
   double back=speed+.13*stride+w*.23;
   if(j){target=.61*target+.39*swing[m][j-1].angle;back=.54*back+.46*drag[m][j-1].angle;}
   swing[m][j].drive(target,(20-11*q)*(m==0?1.:1.55),1./144.);
   drag[m][j].drive(back,19-10*q,1./144.);
  }
 }
}
/** Suspended cloak and two brass-edged scarf tails. Fixed-length centreline links. */
void fabric(int m,double t){
 V grid[rows+1][cols];
 V neck=vertex[n+2],axis=vertex[n]-vertex[n+1];
 axis=axis*(1./axis.len());
 V root=neck+V{0,.137,-.017};
 if(m)root=neck+V{m==1?-.083:.065,-.145,-.016};
 V center=root;
 double total=m==0?1.06:m==1?.92:.69;
 for(int j=0;j<=rows;j++){
  double q=double(j)/rows;
  if(j){
   double wind=swing[m][j-1].angle,back=drag[m][j-1].angle;
   double push=wind*(m?.99:.86)*(.26+.74*q);
   V dir={push,m?(-.12-.14*back+.15*sin(t*7-q*5+m)):(max(.18,back)*.73),-1.+.42*min(1.7,abs(push))*q};
   V prev=center;center=center+dir*(total/rows/dir.len());
   assert(abs((center-prev).len()-total/rows)<1.e-6);
  }
  for(int i=0;i<cols;i++){
   double u=2.*i/(cols-1)-1;
   double fold=sin(u*14+q*2+.48*sin(6*t-q*7)*q);
   double width=m?.061:.16+.107*stepAt(q,0,.14)+.13*q;
   double off=(m?.009:.029)*fold*(.16+.84*q);
   V a=center+axis*(u*width);
   a.y+=off-(m?.005:.093)*u*u+.038*q*u*sin(4*t+3*q);
   a.z+=-.035*u*u+.058*q*q*sin(4*t-q*3+u*5)*(m?.45:1.)+.022*q*u;
   if(m)a.y-=.06*stepAt(q,0,.24);
   grid[j][i]=a;
  }
 }
 for(int j=0;j<rows;j++)for(int i=0;i<cols-1;i++){
  V a=grid[j][i],b=grid[j][i+1],c=grid[j+1][i+1],d=grid[j+1][i];
  bool hem=m?(i==1||i==30||j==22):(i==1||i==30||j==23||j==21);
  C base=hem?col(0xd9a256):m?col(0xcb6231):col(0x9d2937);
  if(!m&&j<4)base=mix(col(0x574339),col(0xebd2a0),hashN(i,j)*.62+snow*.24);
  if(!m&&j<7&&hashN(i,j)<snow*.34)base=mix(base,col(0xd3dfeb),.64);
  double light=(1.-wetCoat*.29)*(.94+.05*sin(i*1.3));
  tri(a,b,c,base,light);tri(a,c,d,base,light);
 }
}
/** Cast a soft contact shadow and dress the sampled R1 mesh. */
/** Wrap the two scarf roots with a pleated wool collar attached to the neck. */
void collar(){
 V ring[13][49];
 for(int j=0;j<=12;j++)for(int i=0;i<=48;i++){
  double u=i*6.283185307/48,q=j/12.,r=.122+.065*q+.009*sin(q*15+cos(u*3));
  V p=vertex[n+2]+V{r*sin(u),-r*cos(u),.027-q*(.083+.042*cos(u))+.012*sin(2*u+q)};
  ring[j][i]=p;
  if(i&&j){
   C c=j==11||j==3?col(0xd9a256):col(0xcb6231);
   tri(ring[j-1][i-1],ring[j][i-1],p,c);
   tri(ring[j-1][i-1],ring[j-1][i],p,c);
  }
 }
}
#include "wolf.inc"
void actor(double t){
 sampleBody(t);dynamics(t);
 V a=project({0,0,0});
 for(int y=max(0,int(a.y)-65);y<min(H,int(a.y)+68);y++)for(int x=int(a.x)-270;x<a.x+240;x++){
  double q=pow((x-a.x)/139.,2)+pow((y-a.y)/43.,2);
  pix[y][x]=mix(pix[y][x],col(0x040915),exp(-q)*.74);
 }
 fill(&depth[0][0],&depth[0][0]+H*W,100.f);
 int palette[]={0xc79573,0x735039,0x373542,0x56372b,0xd8ccae,0x2d8074,0x281411,0x44281e,0x832b26,0xcc8f43,0x492c1c,0x492c1c,0x492c1c,0x492c1c};
 for(auto f:faces){layer=f.m==0?0:1;tri(vertex[f.a],vertex[f.b],vertex[f.c],col(palette[f.m]),1.); } layer=1;
 collar();for(int m=0;m<3;m++)fabric(m,t);
}

/** Draw rain and suspended snow with a deterministic wind displacement. */
void particles(double t){
 double g=field(torsoX,avatarZ,t);
 seed=14030;
 for(int k=0;k<5400;k++){
  double z=rnd(),x=rnd()*W,y=rnd()*H,f=rnd();
  if(k<1800&&rain>.001){
   double len=14+z*46;
   double X=fmod(x+t*(255+z*360)+46*sin(2.62*t),W),Y=fmod(y+t*(1250+z*780),H);
   for(int j=0;j<len;j++){
    int u=X-j*(.09+.37*g),v=Y-j;
    if(u>=0&&v>=0)pix[v][u]=mix(pix[v][u],col(0xd0e7f4),rain*(.16+.30*z)*(1-j/len));
   }
  }
  if(flakes>.01){
   double X=fmod(x+(t-7)*(98+z*204)+76*sin(2.62*t+z*.3)+54*sin(t*.9+f*7)+W,W);
   double Y=fmod(y+(t-7)*(67+z*130)+37*sin(2*t+f*9)+H,H);
   double alpha=flakes*(.21+z*.6)*sat((.37+.63*storm-f)*24);
   int rad=1+int(2.4*z*z*z);
   for(int a=-rad;a<=rad;a++)for(int b=-rad;b<=rad;b++){
    int u=X+a-b*g*.87,v=Y+b;
    if(unsigned(u)<W&&unsigned(v)<H)pix[v][u]=mix(pix[v][u],col(0xe4f6ff),alpha*sat(1.-(a*a+b*b)/double(rad*rad+1)));
   }
  }
 }
 if(storm>.01)for(int y=0;y<H;y++)for(int x=0;x<W;x++)pix[y][x]=mix(pix[y][x],col(0xb3cad7),storm*.19);
}
/** Composite the sky, settlement, live garment simulation and precipitation. */
extern "C" void composite(double t,unsigned char* data){
 memcpy(pix,data,sizeof(pix));climate(t);actor(t);wolf(t);particles(t);memcpy(data,pix,sizeof(pix));
}
