#include "night_trees.h"
#include <cstring>
constexpr int F=1120, horizon=424;
constexpr double eye=1.68;
struct Plant{double x,z,h;int type;};
vector<Plant> forest;
constexpr int A=768,B=704,K=18;
vector<C> atlas[3][K+1];
constexpr double leafRange[]={5,15,30,60,100},branchRange[]={10,25,50,100,150},grassRange[]={20,40,80,120,180},farRange[]={100,200,350,600,1000},shadowRange[]={20,50,100,150,250};
/** Build one world with a clear sight line to the instrumented birch. */
extern "C" int setup(){
 landscape();seed=893;
 forest={{5,0,13,0},{-9,3,13,1},{13,5,16,2},{-16,15,15,2},{-4,17,9,0}};
 while(forest.size()<1000){
  double z=rnd()*465-197,x=(rnd()-.5)*422;
  if(abs(x)<(z<14?15.:6.) || (z<0&&abs(x)<19))continue;
  forest.push_back({x,z,8+rnd()*11,int(rnd()*3)});
 }
 sort(forest.begin(),forest.end(),[](Plant a,Plant b){return a.z>b.z;});
 for(int j=0;j<3;j++)for(int k=0;k<=K;k++){
  memset(pix,0,sizeof(pix));loadWind=k*1.35/K;now=0;
  tree(j,960,800,j==0?518:j==1?403:610);
  auto& v=atlas[j][k];v.resize(A*B);
  for(int y=0;y<B;y++)for(int x=0;x<A;x++){
    C b=pix[800-B+y][960-A/2+x];
    if(!b.r)continue;
    double val=sat((.38*b.r+.62*b.g-30.)/174.);
    C tint=mix(col(0x040a12),col(0x487378),val*val);
    if(b.b>105)tint=mix(tint,col(0xb4c9d1),.59);
    v[y*A+x]=tint;
  }
 }
 return int(forest.size());
}
/** Response curves for the accelerated weather demonstration. */
double timeNow,wet,ice,snow,storm,rain,flakes,cam,avatarZ,walkCycle,gust;
double stepAt(double t,double a,double b){return ease((t-a)/(b-a));}
/** Integrate walking and running distance continuously at the two transitions. */
double distanceAt(double t){return .76*t+.54*clamp(t-5.,0.,4.8);}
/** Set a continuous sequence of rain, freezing, drifting snow and thaw. */
void climate(double t){
 timeNow=t;wet=stepAt(t,0,4);ice=stepAt(t,5.5,8.4)*(1-stepAt(t,19,22));
 snow=stepAt(t,9.3,17)*(1-.96*stepAt(t,18.3,23.9));
 storm=stepAt(t,11,14)*(1-stepAt(t,16.3,19.5));
 rain=(.23+.77*stepAt(t,1,3.8))*(1-stepAt(t,4.7,6.6))+.20*stepAt(t,21,23);
 flakes=stepAt(t,8,11)*(1-stepAt(t,16.6,19.2));
 avatarZ=-14-distanceAt(t);
 cam=avatarZ-3.68;
 walkCycle=t<5?t:t<9.8?5+(t-5)/.8:11+(t-9.8);
}
/** One signed wind for the forest, particles, scarf and coat. */
double field(double x,double z,double t){
 double u=t-.054*x-.018*z;
 double s=stepAt(t,11,14)*(1-stepAt(t,16.3,19.5));
 return (.67+.25*sin(2.62*u)+.18*sin(5.4*u+.17*z)+.10*cos(u*1.35))*(.5+.46*stepAt(t,1,4)-.51*stepAt(t,5.8,8.5)+.87*s-.24*stepAt(t,20,23));
}

/** Fade wind layers before crossing their quality-dependent distance. */
double fade(double d,double limit){return ease((limit-d)/(.22*limit));}
/** Project a wind pose into the meadow and mix neighboring branch configurations. */
void paintTree(const Plant &p,double d,double t,int q){
 double sc=F/d,cx=960+p.x*sc,base=horizon+eye*sc;
 double ratio=p.h*sc/(p.type==1?556.:620.);
 if(cx+ratio*A*.5<0||cx-ratio*A*.5>W)return;
 double force=max(0.,field(p.x,p.z,t))*fade(d,farRange[q]);
 double detail=fade(d,branchRange[q]),flutter=fade(d,leafRange[q]);
 double level=clamp(force*detail*K/1.35,0.,K-.001);
 int k=int(level);double w=level-k;
 auto &lo=atlas[p.type][k],&hi=atlas[p.type][k+1];
 double fog=1-exp(-d*.0079);
 C mist=col(0x708fa4);
 double sh=fade(d,shadowRange[q]);
 if(false && sh>.5&&d<50)for(int i=0;i<15;i++){
  double u=i/15.,x=cx+u*ratio*98,y=base+u*ratio*63;
  oval(x,y,ratio*(20+u*87),ratio*4,mix(col(0x142331),col(0x101a24),sh*.75));
 }
 int top=max(0,int(base-ratio*B));
 for(int y=top;y<min(double(H),base);y++){
  double v=(base-y)/ratio;
  int row=B-1-int(v);if(row<0||row>=B)continue;
  double sway=force*(1-detail)*v*v*.00012;
  double x0=cx+(sway-A*.5+flutter*2.9*sin(.057*v+6*t)*min(1.,v*.003))*ratio;
  for(int x=max(0,int(x0));x<min(double(W),x0+ratio*A);x++){
   int u=int((x-x0)/ratio);if(u<0||u>=A)continue;
   int ix=row*A+u;
   C a=lo[ix],b=hi[ix];
   if(!a.r&&!b.r)continue;
   C under=pix[y][x];
   C out=a.r&&b.r?mix(mix(a,b,w),mist,fog):mix(under,mix(a.r?a:b,mist,fog),a.r?1-w:w);
   if(snow>.01&&a.g>27&&row>2&&lo[ix-2*A].r==0)out=mix(out,col(0xb9cfd9),.77*snow);
   pix[y][x]=out;
  }
 }
}
/** Place rooted grass tufts in world rows. Thin the same set for cheaper presets. */
void grass(double z,double d,double t,int q){
 double s=F/d,mag=fade(d,grassRange[q]);
 seed=uint32_t((z+400)*2017+419);
 for(int j=0;j<680;j++){
  double x=(rnd()-.5)*114,offset=rnd(),h=.11+rnd()*.47,lean=(rnd()-.55)*.76,lit=rnd(),pick=rnd();
  if(pick>min(1.,.25+.25*q)||abs(x)>d*.91)continue;
  double y=horizon+eye*F/(d+offset*.35),sx=960+x*F/(d+offset*.35);
  double ht=h*s*(1-.74*snow);
  double track=abs(x-0.);
  if(track<1.45)continue;
  double wave=field(x,z,t)*mag;
  double a=lean+wave*(.98+.14*sin(x*3+z*2+t*5));
  double m=sx+ht*.5*sin(a*.64),v=y-ht*.5*cos(.64*a);
  double X=m+ht*.5*sin(1.3*a),Y=v-ht*.5*cos(1.3*a);
  C c=mix(col(0x030713),col(0x395861),.16+.48*lit+.14*sin(x*1.6+z*.44)+wave*.24);
  c=mix(c,col(0x6a8195),snow*.64);
  double w=max(.7,s*.008);
  line(sx,y,m,v,w,w*.8,c);line(m,v,X,Y,w*.8,.4,mix(c,col(0x749396),lit*.28));
  if(lit>.96&&ht>11)line(X,Y,X+sin(a)*ht*.16,Y-cos(a)*ht*.16,w*1.3,.7,lit>.994?col(0x9ac4c3):col(0x4c6972));
 }
}
/** Stylized timber gable with log courses and accumulating roof snow. */
void cottage(double X,double Z,double scale,int id){
 double d=Z-cam;if(d<2.1)return;
 double S=F/d,cx=960+X*S,base=horizon+eye*S;S*=scale;
 if(cx+S*4<0||cx-S*4>W)return;
 double fog=1-exp(-d*.015);
 auto tint=[&](int c){return mix(col(c),col(0x688698),fog);};
 auto beam=[&](double x,double y,double u,double v,double r,C c){
  line(cx+x*S,base-y*S,cx+u*S,base-v*S,r*S,r*S,c);
 };
 double sign=X<0?1:-1;
 // Receding wall and roof facing the road.
 for(int i=140;i>=0;i--){
  double v=i/140.,q=d/(d+v*5.);
  double x=(cx+sign*2.88*S-960)*q+960, y=horizon+(base-horizon)*q;
  for(int j=0;j<20;j++)line(x,y-j*.15*S*q,x,y-(j+1)*.15*S*q,3,3,tint(j%2?0x201e25:0x28232a));
  line(x,y-2.85*S*q,(cx-960)*q+960,y-5.3*S*q,3,3,mix(tint(0x171f2d),tint(0x879db3),snow));
 }
 for(int k=0;k<8;k++)beam(-2.+k*.078,3.9,-2.+k*.078,5.15,.048,tint(0x262633));
 for(int j=0;j<104;j++){
  double y=j*.05,w=min(2.88,(5.2-y)*1.24);
  beam(-w,y,w,y,.031,tint(j%4?0x392f31:0x1e1e28));
 }
 for(double x:{-2.78,-.72,.72,2.78})beam(x,0,x,3,.084,tint(0x191c24));
 for(int k=-6;k<=6;k++)beam(k*.096,.0,k*.096,2.15,.052,tint(k%2?0x29242a:0x231e21));
 beam(-.68,2.16,.68,2.16,.08,tint(0x11151e));oval(cx+.36*S,base-.93*S,S*.048,S*.048,tint(0xc89144));beam(-2.8,2.82,2.8,2.82,.095,tint(0x101925));
 for(int j:{-1,1}){
  for(int m=0;m<8;m++){
   double x=j*1.78+(m-3.5)*.11;
   beam(x,1.05,x,1.96,.061,tint(m%4==0?0xc06530:0xffb757));
  }
  beam(j*1.78,1.04,j*1.78,1.99,.035,tint(0x382020));
  beam(j*1.78-.48,1.49,j*1.78+.48,1.49,.033,tint(0x412123));
  beam(j*1.78-.54,.99,j*1.78+.54,.99,.064,tint(0x201e24));
  beam(0,5.27,3.26*j,2.58,.22,tint(0x151b26));
  beam(0,5.43,3.27*j,2.75,.07,tint(0x4b5560));
  if(snow>.01)beam(0,5.42+snow*.13,3.22*j,2.76+snow*.10,.145*snow,tint(0xd0dfeb));
  for(int k=0;k<30;k++){
   double x=k*.108,y=5.28-.826*x;
   if(ice>.2)beam(x*j,y,x*j,y-ice*(.08+.31*hashN(id+k,4)),.012,tint(0x839db3));
  }
  double u=cx+j*1.78*S,v=base-1.54*S;
  for(int y=max(0,int(v-S));y<min(double(H),v+S);y++)for(int x=max(0,int(u-S));x<min(double(W),u+S);x++){
   double q=((u-x)*(u-x)+(v-y)*(v-y))/(S*S);
   pix[y][x]=mix(pix[y][x],col(0xff973f),.31*exp(-q*3)*(1-fog));
  }
 }
 if(snow>.05)for(int j=0;j<26;j++)oval(cx+(j*.24-3)*S,base,.43*S,snow*S*(.18+.36*hashN(j,id)),tint(0x9ab3c9));
}
/** Raised banks at the sides of the trail, with a bright windward edge. */
void drifts(){
 if(snow<.002)return;

 for(int side:{-1,1})for(int y=448;y<H;y++){
  double d=eye*F/(y-horizon),z=cam+d,scale=F/d;
  if(d>45)continue;
  double u=2.05+.31*sin(.82*z)+.27*noise(.51*z,side*27),w=.49+.47*noise(.35*z+2,side);
  double height=.04+.42*noise(.67*z,side)+.035*sin(4*z);
  for(double a=u-w;a<=u+w;a+=1/scale){
   int x=960+side*a*scale;if(x<0||x>=W)continue;
   double v=(a-u)/w,k=1-v*v,amt=ease(snow*k*(.36+3.1*noise(z*.68,side)));
   double h=height*k*snow;
   C tint=mix(col(0x3f5069),col(0xd4e3ec),.49+.28*cos(v*2.7+.75*side)+.05*hashN(x,y));
   int top=y-h*scale;
   for(int j=max(0,top);j<=min(y,top+int(5+scale*.048));j++)pix[j][x]=mix(pix[j][x],tint,amt);
  }
 }
}

/** Render frozen pools, rain ripples and accumulating snow at stable world coordinates. */
extern "C" void view(double t,double range,int q,unsigned char* out){
 climate(t);memcpy(pix,bg,sizeof(pix));veil(t);
 for(int y=horizon;y<H;y++){
  double d=eye*F/(y-horizon+.01),z=cam+d;
  double fadeD=sat(1-d/75);
  C ground=mix(col(0x142125),col(0x6a8999),1-exp(-d/69));
  for(int x=0;x<W;x++){
   double a=(x-960)*d/F;
   double grain=hashN(x/2,y/2);
   C c=mix(ground,col(0x2a3943),grain*.4);
   if(abs(a)<2.05&&d<75){
    double n=noise(a*2.7,z*2.4),l=noise(a*1.1,z*1.05);
    double trail=ease((1.85-abs(a)+n*.32)/.62);
    C mud=mix(col(0x222334),col(0x847367),.27*n+.3*l+.27*grain);
    double pool=ease((.74*l+.26*n-.78+.37*wet)/.115);
    double rings=.5+.5*cos(62*hypot(a-.7*round(a/.7)+.21*sin(33*round(z/.7)),z-.7*round(z/.7)+.18*cos(22*round(a/.7)))-14*t);
    double ripple=rain*(.24*noise(a*35,z*121+t*10)+.07*rings);
    C water=mix(col(0x283d51),col(0xb0cddd),.16+.56*exp(-3*(a+.28)*(a+.28))+ripple);
    water=mix(water,col(0xff9a45),.61*exp(-45*pow(abs(a)-1.12,2))*(.36+.6*grain));
    water=mix(water,mix(col(0x607e98),col(0xb5dae4),n*.6+grain*.22),ice);
    c=mix(c,mix(mud,water,pool*wet),trail*fadeD);
   }
   double coverage=snow*(.68+.21*sat(abs(a)*.67)+.1*grain);
   pix[y][x]=mix(c,col(0xb4ccda),coverage);
  }
 }
 size_t i=0;
 for(int row=int((cam+143)/.34);row>=int((cam+2.35)/.34);--row){
  double z=row*.34,d=z-cam;
  while(i<forest.size()&&forest[i].z>=z){auto &p=forest[i++];paintTree(p,p.z-cam,t,q);}
  if(d<70)grass(z,d,t,q);
 }
 haze(t);
 cottage(6,3,.94,0);cottage(-6,-3,1,1);cottage(7,-11,1.12,2);cottage(-6.4,-17,1,3);cottage(7.7,-23,1.1,4);
 drifts();
 memcpy(out,pix,sizeof(pix));
}
