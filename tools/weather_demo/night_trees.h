#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
using namespace std;
constexpr int W=1920,H=1080;
struct C{unsigned char r,g,b;};
C pix[H][W],bg[H][W];
uint32_t seed=123;
double now,loadWind;
/** Deterministic random stream for the static botanical geometry. */
double rnd(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed/4294967296.;}
/** Saturate interpolation fractions. */
double sat(double a){return clamp(a,0.,1.);}
/** Linear-light-inspired palette interpolation in display space. */
C mix(C a,C b,double s){s=sat(s);return {(uint8_t)(a.r+(b.r-a.r)*s),(uint8_t)(a.g+(b.g-a.g)*s),(uint8_t)(a.b+(b.b-a.b)*s)};}
/** Parse an RGB swatch. */
C col(int v){return {(uint8_t)(v>>16),(uint8_t)(v>>8),(uint8_t)v};}
/** Fast horizontal span with viewport clipping. */
void span(int x,int e,int y,C c){if(y>=0&&y<H&&x<W&&e>=0&&x<=e)fill(pix[y]+max(x,0),pix[y]+min(e+1,W),c);}
/** Ellipsoidal leaf or stone. */
void oval(double x,double y,double w,double h,C c,double skew=0){
 int a=max(0,int(ceil(y-h))),b=min(H-1,int(y+h));
 for(int j=a;j<=b;j++){double p=(j-y)/h,d=w*sqrt(max(0.,1-p*p)),m=x+p*skew;span(int(m-d),int(m+d),j,c);}
}
/** Tapered brush stroke with anchored ends. */
void line(double x,double y,double X,double Y,double r,double s,C c){
 double dx=X-x,dy=Y-y;
 int n=max(1,int(ceil(max(abs(dx),abs(dy)))));
 if(r<=1.05&&s<=1.05){
  double u=x,v=y;
  for(int j=0;j<=n;j++,u+=dx/n,v+=dy/n)if(unsigned(int(u))<W&&unsigned(int(v))<H)pix[int(v)][int(u)]=c;
 }else if(abs(dy)>=abs(dx)){
  for(int j=0;j<=n;j++){double t=double(j)/n,m=x+t*dx,w=(r+(s-r)*t);span(int(m-w),int(m+w),int(y+t*dy),c);}
 }else{
  for(int j=0;j<=n;j++){double t=double(j)/n,m=y+t*dy,w=r+(s-r)*t;int u=int(x+t*dx);if(unsigned(u)<W)for(int v=max(0,int(m-w));v<=min(H-1,int(m+w));v++)pix[v][u]=c;}
 }
}
/** Smooth arrival and decay of a gust. */
double ease(double t){t=sat(t);return t*t*(3-2*t);}
/** Shared advected field; x is position, z is distance toward the camera. */
double wind(double x,double z,double t){
 double u=t-x/810.-z*.42;
 double b=ease((u-1.1)/2.1)*.23+.46*ease((u-5)/1.7)+.39*ease((u-9.2)/1.1);
 b*=1-.96*ease((u-13.25)/2.55);
 return b*(.83+.18*sin(u*3.1)+.105*sin(u*5.7+z*2)+.06*cos(x*.012-u*4.1+z*9))+.016*sin(x*.02+t*1.6);
}
/** Irregular distant mountain ridge. */
double ridge(double x,double k){return sin(x*.004+k)*51+cos(x*.009-k)*23+sin(x*.024+2*k)*9+sin(x*.059+k)*4+sin(x*.18)*1.8;}
/** Layered sunset, mountain haze, lake and far conifer silhouettes. */
/** Seeded lattice noise for torn clouds and ground mist. */
double hashN(int x,int y){
 uint32_t v=uint32_t(x)*73856093u ^ uint32_t(y)*19349663u;
 v=(v^(v>>16))*0x7feb352du;v=(v^(v>>15))*0x846ca68bu;
 return (v^(v>>16))*(1./4294967296.);
}
/** Bilinear sample with eased cell boundaries. */
double noise(double x,double y){
 int i=floor(x),j=floor(y);double u=ease(x-i),v=ease(y-j);
 return (1-v)*((1-u)*hashN(i,j)+u*hashN(i+1,j))+v*((1-u)*hashN(i,j+1)+u*hashN(i+1,j+1));
}
/** Draw an aged moon disk and layered blue-black sky. */
void nightSky(){
 for(int y=0;y<560;y++)for(int x=0;x<W;x++){
  double r=hypot(x-856.,y-202.);
  C a=mix(col(0x050817),col(0x41627b),y/535.);
  a=mix(a,col(0x7199ae),.73*exp(-r*r/137000.));
  a=mix(a,col(0xbbdae0),.9*exp(-r*r/15200.));
  if(r<72){
   double fleck=.47*noise(x*.041,y*.041)+.29*noise(x*.116,y*.116)+.24*noise(.37*x,.37*y);
   a=mix(col(0xabc7cc),col(0xfffbe0),sat(.23+fleck+.22*(x-856.)/72));
  }else if(r>175 && rnd()<.0014)a=mix(a,col(0xe1f8fa),.15+.7*rnd());
  pix[y][x]=a;
 }
}
/** Layer advected wisps across the moon. */
void veil(double t){
 for(int y=0;y<370;y+=3)for(int x=0;x<W;x+=3){
  double u=x-17*t;
  double n=.48*noise(u/297,y/59.)+.28*noise(u/152,y/21.)+.16*noise(u/63,y/12.)+.08*noise(u/27,y/5.);
  double f=ease((n-.29)/.48)*.87*ease((370.-y)/90);
  for(int j=y;j<y+3;j++)for(int i=x;i<x+3;i++)pix[j][i]=mix(pix[j][i],col(0x081020),f);
 }
}
/** Draw a silhouette of a derelict watchtower on the ridgeline. */
void ruin(int x,int y,int w,int h){
 C rock=col(0x1a2c40);
 for(int i=-w;i<=w;i++){
  int top=y-h+int(4*hashN(i,1))+((i+w)%10<5?7:0)+int(max(0,i-w/3)*1.3);
  line(x+i,top,x+i,y,1,1,rock);
 }
 for(int j=-1;j<2;j++)line(x+j*w*.52,y-h*.70,x+j*w*.52,y-h*.57,1,1,j==0?col(0xff9950):col(0x0b1621));
}
/** Depth-lit mist in the valley with a dark frame edge. */
void haze(double t){
 for(int y=0;y<H;y+=4)for(int x=0;x<W;x+=4){
  double mist=0.,u=x-40*t;
  if(y>425&&y<795){
   double a=.56*noise(u/243,y/45.)+.32*noise(u/121,y/20.)+.12*noise(u/45,y/12.);
   double v=(y-592-41*sin(.007*x-.41*t))/89.;
   mist=(.045+.53*ease((a-.21)/.65))*exp(-v*v);
  }
  double a=(x-960)/990.,b=(y-570)/610.;
  double edge=.46*ease((a*a+b*b-.32)/1.62);
  for(int j=y;j<y+4;j++)for(int i=x;i<x+4;i++)
   pix[j][i]=mix(mix(pix[j][i],col(0x9ebfc7),mist),col(0x030611),edge);
 }
}
/** Draw a world-anchored waylight and its warm falloff. */
void lantern(double z,double camera,double t){
 double d=z-camera;if(d<9||d>125)return;
 double side=sin(z*.5)>0?1:-1;
 double scale=1120/d,x=960+(1.6*sin(z*.078)+side*1.72)*scale,y=558+5.5*scale;
 double top=y-1.42*scale;
 line(x,y,x,top,.046*scale,.042*scale,col(0x160f16));
 line(x-.14*scale,top,x+.14*scale,top,.038*scale,.038*scale,col(0x100f16));
 double fire= .89+.06*sin(9*t+z)+.05*sin(18*t+.2*z);
 for(int j=max(0,int(top-2*scale));j<min(1080.,y+scale*.85);j++)
 for(int i=int(x-2*scale);i<=int(x+2*scale);i++){
  if(i<0||i>=1920)continue;
  double a=(i-x)/scale,b=(j-top)/scale;
  double r=a*a+(b+.18)*(b+.18);
  double f=fire*(.66*exp(-r*9)+.20*exp(-r*1.65)+.39*exp(-a*a*.89-(b-1.42)*(b-1.42)*8));
  pix[j][i]=mix(pix[j][i],col(0xff8133),f);
 }
 oval(x,top-.17*scale,.09*scale,.16*scale,col(0xffdd94));
 line(x-.14*scale,top-.34*scale,x+.14*scale,top-.34*scale,.032*scale,.032*scale,col(0x26171b));
}
/** Airborne points above the grass, moved by the same wind direction. */
void sparks(double t){
 seed=552;
 for(int k=0;k<69;k++){
  double x=fmod(rnd()*W+t*23+4*sin(3*t+k),W),y=560+rnd()*390+12*sin(t+k);
  double f=pow(.5+.5*sin(k+2*t),3);
  if(f<.08)continue;
  for(int i=int(x)-6;i<=int(x)+6;i++)if(i>=0&&i<W)for(int j=int(y)-6;j<=int(y)+6;j++){
   double a=i-x,b=j-y;
   pix[j][i]=mix(pix[j][i],col(0xffc46a),f*(.93*exp(-(a*a+b*b)*.62)+.19*exp(-(a*a+b*b)*.055)));
  }
 }
}

extern "C" void landscape(){
 seed=391;nightSky();
 for(int i=0;i<5;i++){
  int pal[]={0x35485d,0x233349,0x1c2b43,0x0f2136,0x081525};
  for(int x=0;x<W;x++){
   double d=abs(x-845.)/970.,h=448+i*52-148*d+ridge(x,1.8*i+.6)*(1.-i*.11);
   C c=mix(col(pal[i]),col(0x799ab4),.43*exp(-pow((x-823)/420.,2)));
   for(int y=h;y<=692;y++)pix[y][x]=mix(c,col(0xabc1cd),.20*(y-h)/145);
   if(i>=2&&rnd()<.42){
    double size=(i-1)*(6+10*rnd());
    for(int q=0;q<int(size);q++){double w=q*.16*(.6+.6*rnd());span(x-w,x+w,h-size+q+4,c);}
   }
  }
 }
 for(int y=680;y<776;y++)for(int x=0;x<W;x++){
  C c=mix(col(0x58777a),col(0xb7af8f),(y-680)/95.);
  pix[y][x]=mix(c,col(0xffdc8c),exp(-pow((x-834)/(87.+rnd()*125),2))*(.4+rnd()*.6));
 }
 for(int i=0;i<2800;i++){
  int x=W*rnd(),y=681+rnd()*92;
  span(x,x+3+32*rnd(),y,mix(pix[y][x],rnd()<.5?col(0x385967):col(0xffdda3),.25*rnd()));
 }
 for(int x=0;x<W;x++){
  int y0=749-72*pow(abs(x-860.)/1100.,1.3)+sin(x*.011)*13;
  for(int y=y0;y<H;y++)pix[y][x]=mix(col(0x808243),col(0x182e2a),(y-y0)/315.);
 }
 for(int i=901;i<1221;i++){double a=(i-1058.)/160;line(i,459+a*a*98+noise(i*.077,3)*10,i,558,1,1,col(0x26374a));}ruin(1054,481,25,102);ruin(1090,482,16,72);ruin(1019,484,11,63);
 copy(&pix[0][0],&pix[0][0]+H*W,&bg[0][0]);
}
/** Draw an articulated broadleaf tree; each child inherits the moving parent endpoint. */
void branch(double x,double y,double length,double angle,double radius,int depth,int species,double force,double shade){
 double flex=(species==0?.23:species==1?.105:.29);
 double a=angle+force*flex*(.42+.5*rnd())*(.45+.55*abs(cos(angle)));
 double X=x+length*sin(a),Y=y-length*cos(a);
 C bark=species==0?col(0xd4c19e):col(0x3c3024);
 if(radius<2.8)bark=col(0x473d29);
 line(x,y,X,Y,radius,radius*.68,bark);
 if(radius>4){
  line(x-radius*.48,y,X-radius*.34,Y,radius*.33,radius*.2,species==0?col(0xf6deae):col(0x685033));
  if(species==0)for(int j=0;j<8;j++){double t=rnd();oval(x+(X-x)*t+radius*(rnd()-.55),y+(Y-y)*t,radius*.45,1.8,col(0x534531));}
 }
 if(depth==0){
  double q=species==0?13:species==1?21:15;
  C dark=col(species==0?0x4e642e:species==1?0x233d29:0x314725);
  C light=col(species==0?0xeed56a:species==1?0xabb247:0x93aa40);
  double flutter=sin(now*6+.03*x+.05*y)*force;
  for(int i=0;i<30;i++){
   double dx=(rnd()+rnd()-1)*q*1.6,dy=(rnd()+rnd()-1)*q*1.25;
   double v=shade+.3*rnd()-.22*dy/q+.11*dx/q+.05*flutter;
   C c=mix(dark,light,v);
   double size=species==0?2.1+rnd()*3:3+rnd()*5;
   oval(X+dx+flutter*3,Y+dy,size,size*.71,c,-1.7+flutter);
  }
  return;
 }
 int count=depth<3?3:2;
 double split=(species==0?.5:.79)*(.72+.42*rnd());
 for(int i=0;i<count;i++){
  double turn=i==0?-.75:i==1?.81:.02;
  double dir=angle*(species==0?.79:.84)+turn*split+(rnd()-.5)*.49;
  double f=force+.20*sin(now*3.4+x*.03+y*.011)*abs(force);
  branch(X,Y,length*(.63+.19*rnd()),dir,radius*.65,depth-1,species,f,shade+(rnd()-.49)*.31-turn*.045);
 }
}
/** Independent crowns rooted along a curved trunk; random topology stays fixed. */
void tree(int type,double x,double y,double height){
 seed=538+type*10;
 double f=loadWind,last=loadWind;
 double bend=(type==0?.19:type==1?.082:.112)*(.55*f+.45*last);
 double X=x,Y=y; double xxbuf[18],yybuf[18];
 for(int i=0;i<18;i++){
  double t=i/18.,a=bend*(.35+1.6*t)+.035*sin(10*t+type);
  double xx=X+sin(a)*height/18,yy=Y-cos(a)*height/18;
  double r=(type==0?10.:type==1?25.:12.)*(1-.89*t);
  C bark=col(type==0?0xe0cfa6:0x3c3024);
  line(X,Y,xx,yy,r,r*.94,bark);
  line(X+r*.55,Y,xx+r*.5,yy,r*.34,r*.32,col(type==0?0x847563:0x221f1c));
  if(type==0)for(int k=0;k<4;k++){double u=rnd();oval(X+(xx-X)*u+(rnd()-.5)*r,Y+(yy-Y)*u,r*.48,.6+1.5*rnd(),col(0x4d4834));}
  X=xx;Y=yy;xxbuf[i]=X;yybuf[i]=Y;
  if(type==2&&i>=3){
   for(int side:{-1,1}){
    double len=(1-t)*190*(.68+.46*rnd());
    double u=X,v=Y;
    for(int j=0;j<11;j++){
     double s=j/11.,dir=.52-.86*s-side*f*(.12+.19*s)+.06*sin(now*4+t*8)*f;
     double nx=u+side*len/11*cos(dir),ny=v+len/11*sin(dir);
     line(u,v,nx,ny,3,2,col(0x253929));
     for(int m=0;m<14;m++){
      double spread=(1-s)*len*.27+9;
      double dx=side*rnd()*spread*1.1,dy=(rnd()-.50)*spread*2.15;
      C c=mix(col(0x122f2c),col(0x80924b),.22+.24*rnd()-dy/spread*.46-.08*side);
      line(u,v,u+dx+f*7,v+dy+4,2.4,.4,c);
     }
     u=nx;v=ny;
    }
   }
  }else if(type!=2&&i>=(type==0?5:6)){
   for(int sign:{-1,1}){
    double length=(type==0?55:82)*(.87+.22*rnd())*(1.-max(0.,t-.5)*1.45);
    branch(X,Y,length,sign*(.70+.55*rnd())*(1.15-.41*t),r*.57,type==0?4:5,type,f,.16+.52*t-.06*sign);
   }
  }
 }
 seed=199+type;
 for(int k=0;k<23;k++){
  int j=type==2?4+k%14:6+k%10;
  double x0=xxbuf[j],y0=yybuf[j],side=k%2?1.:-1.;
  if(type==2){
   double len=(19-j)*7.9;
   for(int m=0;m<110;m++){
    double q=rnd(),px=x0+side*len*q*.72,py=y0+len*q*.21;
    C c=mix(col(0x133b32),col(0x6a8245),.6*rnd());
    line(px,py,px+f*10+(rnd()-.5)*(1-q)*len*.6,py+(.72-rnd())*(15+len*.6),2.1,.4,c);
   }
  }else{
   double len=(type==0?29.:46.)*(.72+.44*rnd());
   branch(x0,y0,len,side*(.35+1.42*rnd()),3.1,4,type,f,.24+.26*rnd());
  }
 }
}
