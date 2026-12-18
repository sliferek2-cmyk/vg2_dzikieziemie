#include "duo.cpp"
/** Sample a fixed patch on the crown under each weather condition. */
int brightness(double t){
 climate(t);layer=3;animal={0,0,0};
 C c=surface(col(0x885544),{0,0,.2},{0,0,1});
 return c.r+c.g+c.b;
}
/** Exercise material response, protected eyes, paw placement and all mesh paths. */
int main(){
 initmesh();
 int dry=brightness(0),damp=brightness(5),white=brightness(17),melt=brightness(24);
 printf("%d %d %d %d\n",dry,damp,white,melt);
 assert(damp<dry&&white>dry&&melt<white);
 climate(17); layer=0;assert(surface(col(0x331122),{},{}).r==51);
 for(int i=0;i<576;i++){
  climate(i/24.); sampleBody(i/24.);dynamics(i/24.);
  V p=project({1.23,.05+.13*sin(i/24.*1.6)-.22,0});
  assert(p.x>150&&p.x<W-150&&p.y>41&&p.y<H-41);
  if(i%72==0){
   actor(i/24.);wolf(i/24.);
   V h=project(animal);
   assert(depth[int(h.y)][int(h.x)]<h.z);
  }
 }
}
