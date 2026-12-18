int layer;V animal;
/** Shade fibres in moving local coordinates. Exposed ridges retain more powder. */
C surface(C c,V p,V normal){
 if(!layer)return c;
 V v=layer>=2?p-animal:p-vertex[n+2];
 double u=v.x*35+v.y*8,h=v.z*36+v.y*13;
 double grain=hashN(int(u*11+999),int(h*10+999));
 double patch=noise(u*.67,h*.67)*.57+noise(u*2,h*2)*.28+.15*grain;
 double up=sat(normal.z);
 double exposure=layer==3?sat((v.z-.018)*9):layer==2?sat((v.z+.09)*3.2):max(sat((v.z+.22)*5),sat((abs(v.x)-.115)*8)*sat((v.z+.52)*3));
 if(layer==1&&v.z>.052)exposure=sat((v.z-.135)*14);
 double soak=wet*(1-.83*stepAt(timeNow,7,13))+.72*stepAt(timeNow,18.3,22);
 double glint=sat((grain-.9)*12)*(.24+.76*up);
 c=mix(c,col(0x040a14),soak*(.28+.31*patch));
 c=mix(c,col(0xbde2ff),soak*(.36*glint+.16*up));
 double frost=sat((snow*(.48*exposure+.27*up+.28)+patch*.78-1.005)*8);
 if(layer==3&&v.z<.05)frost*=.08;
 return mix(c,mix(col(0x98b4d2),col(0xffffff),.29+.32*grain+.39*up),frost);
}
