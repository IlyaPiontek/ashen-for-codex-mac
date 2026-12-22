#pragma once
// World units are metres. The car points east (+X), left side towards +Y.
namespace finish{
constexpr V ink={9,11,13}, soot={27,28,30}, ash={57,59,61},nickel={196,195,182},bright={234,237,235},gun={95,99,104},redWine={86,12,16},bronze={172,106,51},saddle={159,87,46},khaki={66,63,51},amberLight={326,179,73},seal={22,22,20},forest={48,74,60};
enum {BASIC=0,SHINY=1,COAT=2,SADDLE=3,BULB=4,SLAB=5,STONE=6,TYRE=8,SATIN=9,TWEED=11,CAST=13,VERN=14,TOOL=15,NAPPA=16,BLACKSTEEL=17,PANE=20,CRYSTAL=21,UNDER=22,REFLECTOR=23,MIST=25,PRINT=26,DIAL=27,MURAL=28,STAMP=29,CREDIT=30,ARC=31,INLAY=32,GRILL=33,PISTON=34};
}
using namespace finish;
float length3(V v){return simd_length(v);}
float sm(float x,float y){return ramp(x,y,T);}
float frameTime(){return T*30;}
float turn(float x){return tau*x;}
V arcPoint(float a){return Y*cosf(a)+Z*sinf(a);}
void faceUV(V c,V a,V b,int left,int top,int width,int height,int m=PRINT,V tint=bright){
 auto corner=[&](int i,int j){
  Vertex out=point(c+a*(i*2.f-1.f)+b*(1.f-j*2.f),unit(crossv(a,b)),tint,m);
  out.local=V4{(left+width*i+.5f)/4096,(top+height*j+.5f)/4096,0,1};return out;
 };
 Vertex tl=corner(0,0),tr=corner(1,0),br=corner(1,1),bl=corner(0,1);
 tri(tl,bl,br);tri(br,tr,tl);
}
void fastener(V p,V axis,float size,V col=nickel){
 disc(p,axis,size*1.12,size*.27,gun,SATIN,12);
 disc(p+axis*size*.43,axis,size*.84,size*.73,col,SHINY,6);
 disc(p+axis*size*.81,axis,size*.36,size*.06,ink,BASIC,6);
}
void marque(V p,V a,V b,float radius){
 V n=unit(crossv(a,b));int res=radius>.08?84:32;
 disc(p,n,radius,.16f*radius,ink,BLACKSTEEL,res);
 ring(p+n*.068f*radius,n,.977*radius,.019*radius,gun,SATIN,res,6);
 faceUV(p+n*.083f*radius,a*.971*radius,b*.971*radius,1601,1,1251,1251,INLAY);
}
void script(V p,V r,V up,float w,int line=0){
 if(!line)faceUV(p,r*w,up*w*.177,44,1690,1512,284,STAMP);
 if(line==1)faceUV(p,r*w,up*w*.247,1700,1320,1240,301,STAMP);
 if(line==2)faceUV(p,r*w,up*w*.301,1780,1681,880,278,STAMP);
}
// Continuous rolled profiles, with the tangent interpolated across successive radii.
struct Lathe{float along,rad;};
void spun(V origin,V axis,initializer_list<Lathe> shape,V tint,int mat,int count=48){
 V a,b;axes(axis,a,b);
 auto samples=shape.begin();
 for(int i=1;i<int(shape.size());i++){
  auto pt=[&](int j,V v){
    Lathe s=samples[j],p=samples[max(0,j-1)],q=samples[min(int(shape.size())-1,j+1)];
    V n=unit((q.along-p.along)*v-(q.rad-p.rad)*axis);
    return point(origin+v*s.rad+axis*s.along,n,tint,mat);
  };
  Vertex A=pt(i-1,a),D=pt(i,a);
  for(int k=1;k<=count;k++){
    float phi=turn(float(k)/count);V v=cosf(phi)*a+sinf(phi)*b;
    Vertex B=pt(i-1,v),C=pt(i,v);tri(A,B,D);tri(D,B,C);A=B;D=C;
  }
 }
}
void tube(V p,V q,float d,V color=gun,int mat=SATIN){rod(p,q,d,color,mat,12);}
void stitch(V p,V q,int count,float d=.00075f,V col=saddle){
 for(int i=0;i<count;i++)rod(mixv(p,q,i/float(count)),mixv(p,q,(i+.62f)/count),d,col,BASIC,5);
}
