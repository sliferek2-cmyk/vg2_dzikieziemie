/** Tapered mesh between two points, optionally with a contrasting underside. */
void pelt(V p,V q,double w,double h,int dye,int under=0,double taper=0){
 V z=q-p; z=z*(1./z.len()); V x=V{1,0,0}-z*z.x;x=x*(1./x.len());V y=z.cross(x);
 V g[13][21];
 for(int j=0;j<=12;j++)for(int i=0;i<=20;i++){
  double v=j*3.141593/12,u=i*.3141593,r=sin(v)*(1+taper*cos(v));
  V a=p+(q-p)*(.5-.5*cos(v))+x*(w*r*cos(u))+y*(h*r*sin(u));
  g[j][i]=a;
  if(i&&j){
   C c=col(under&&a.z<(p.z+q.z)*.5?under:dye);
   tri(g[j-1][i-1],g[j][i-1],a,c);tri(g[j-1][i-1],a,g[j-1][i],c);
  }
 }
}
/** Diagonally paired trot with a raised paw during recovery. */
void paw(V root,int side,bool fore,double phase){
 double a=6.283185*phase+(side>0?3.141593:0)+(fore?0:3.141593);
 V foot={root.x,root.y+.16*cos(a),.047+.135*max(0.,sin(a))};
 V joint=(root+foot)*.5+V{0,fore?.063:-.091,.028};
 pelt(root+V{0,0,.07},joint+V{0,0,-.074},.081,.094,0x645249);
 pelt(joint+V{0,0,.064},foot+V{0,0,-.022},.046,.048,0xc0ad98,0, .24);
 pelt(foot+V{0,.05,0},foot+V{0,-.123,0},.057,.05,0xb5a490);
}
/** Procedural woodland canine with a dark saddle, facial mask and pricked ears. */
void wolf(double t){
 double phase=walkCycle*1.25,b=.024*sin(12.566*phase),s=.03*sin(6.283*phase);
 V body={1.23+s,.05+.13*sin(t*1.6),.66+b};
 V center=project({body.x,body.y-.22,0});
 for(int j=-39;j<=39;j++)for(int i=-140;i<=140;i++){
  C &c=pix[int(center.y)+j][int(center.x)+i];c=mix(c,col(0x040915),.73*exp(-i*i/5600.-j*j/470.));
 }
 layer=2;animal=body;
 pelt(body+V{0,-.63,0},body+V{0,.62,0},.21,.246,0x564f4b,0x998579);
 pelt(body+V{0,.38,.08},body+V{.18*sin(t*4),1.04,-.3},.085,.102,0x53463f);
 for(int i:{-1,1})for(int fore:{0,1})paw(body+V{i*.129,fore?-.32:.36,-.038},i,fore,phase);
 V head=body+V{-.095+.045*sin(t*2),-.61,.215+.02*cos(phase*12.566)};
 pelt(body+V{0,-.26,-.175},head+V{0,0,.066},.237,.221,0x74675b,0xc4b39b);
 animal=head;layer=3;
 pelt(head+V{0,.24,.025},head+V{0,-.19,-.015},.182,.18,0x706459,0xc2b09a);
 for(int i:{-1,1}){
  V e=head+V{i*.111,0,.089};
  pelt(e+V{0,0,-.053},e+V{i*.059,.015,.213},.069,.048,0x514b49,0,.67);
  pelt(e+V{0,-.046,0},e+V{i*.049,-.018,.164},.039,.014,0x9d7770,0,.6);
  pelt(head+V{i*.073,-.123,.067},head+V{i*.204,.036,-.104},.051,.077,0xa79480);
 }
 pelt(head+V{0,-.03,.026},head+V{0,-.33,-.105},.092,.078,0x95816e,0xd1c4ad,.24);
 layer=0;
 pelt(head+V{0,-.267,-.077},head+V{0,-.345,-.077},.059,.038,0x161318);
 for(int i:{-1,1}){
  V e=head+V{i*.077,-.161,.018};
  pelt(e+V{0,.037,0},e+V{0,-.023,0},.037,.025,0x19161a);
  pelt(e+V{0,-.019,0},e+V{0,-.03,0},.018,.014,0xffbb4e);
  pelt(e+V{0,-.027,0},e+V{0,-.032,0},.006,.011,0x100f10);
 }
}
