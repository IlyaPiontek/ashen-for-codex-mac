#pragma once
#include <simd/simd.h>
#include <cmath>
#include <algorithm>
#include <vector>
#include <string>
#include <cstdio>
#include <fstream>
#include <chrono>
#include <dispatch/dispatch.h>
using V=simd_float3;using V4=simd_float4;using namespace std;
constexpr float filmPi=3.14159265f,tau=2*filmPi;
constexpr V X={1,0,0},Y={0,1,0},Z={0,0,1},O={0,0,0};
float sat(float v){return clamp(v,0.f,1.f);}
float ease(float x){x=sat(x);return x*x*(3-2*x);}
float ramp(float a,float b,float t){return ease((t-a)/(b-a));}
float pulse(float t,float t0,float w){float v=(t-t0)/w;return expf(-v*v);}
float rnd(int n){unsigned x=n*2654435761u;x=(x^(x>>16))*2246822519u;return (x>>8)/16777216.f;}
V mixv(V a,V b,float u){return a+(b-a)*u;}
V unit(V a){return a/max(.0000001f,simd_length(a));}
V crossv(V a,V b){return simd_cross(a,b);}
V rot(V p,V axis,float a){return p*cosf(a)+crossv(axis,p)*sinf(a)+axis*simd_dot(axis,p)*(1-cosf(a));}
V4 v4(V p,float w){return V4{p.x,p.y,p.z,w};}
struct Vertex{V4 p,n,c,local;};
struct Camera{V4 eye,r,u,f,info,fx,lamp,extra,dust[10];};
struct Pose{V x=X,y=Y,z=Z,o=O;V dir(V a){return x*a.x+y*a.y+z*a.z;}V pt(V a){return dir(a)+o;}};
struct Scene{vector<Vertex> v;Camera cam;Pose pose;};
Scene *sc;
struct Place{
 Pose save;
 Place(V o,V ax=Z,float a=0,float scale=1){save=sc->pose;sc->pose={save.dir(rot(X,ax,a))*scale,save.dir(rot(Y,ax,a))*scale,save.dir(rot(Z,ax,a))*scale,save.pt(o)};}
 ~Place(){sc->pose=save;}
};
int S;float t,u,T,dur,shake;bool fast=false;
float E(float a,float b){return ramp(a,b,t);}
float U(float a,float b){return ramp(a,b,u);}
float cameraDrift=0;
bool fineBevels=false;
#if __has_include(<camera_motion.h>)
#include <camera_motion.h>
#else
inline void moveCamera(V &eye,V at){
 if(cameraDrift>0){float w=cameraDrift*min(1.f,simd_length(at-eye));eye+=V{w*sinf(T*6),w*cosf(T*5),w*sinf(T*8)};}
}
#endif
void camera(V eye,V at,float lens=40,float aperture=4,float focus=0){
 moveCamera(eye,at);
 V f=unit(at-eye),r=unit(crossv(f,Z)),up=crossv(r,f);
 sc->cam.eye=v4(eye,focus>0?focus:simd_length(at-eye));sc->cam.r=v4(r,lens/36.f);sc->cam.u=v4(up,lens/1000.f/2/aperture);sc->cam.f=v4(f,0);
}
const V coal={19,22,25},rub={27,31,34},blk={6,8,11},steel={121,136,148},alloy={166,175,181},tin={68,79,86},tanC={144,79,42},copper={187,101,47},gold={206,157,77},blue={56,168,246},red={139,28,21},amber={255,150,52},white={213,225,230},paint={54,68,79},glove={30,26,24},boot={67,36,23};
enum {MAT,IRON,PAINT,LEATHER,LIT,FLOOR,WALL,GLASS,RUBBER,BRUSH,FIRE,SMOKE,TEXT,CLOTH,GRATE,MIRROR,WOOD,HIDE,SKIN,LENS,GLAZING,OXIDE,POLISHED,CHROME};
Vertex point(V p,V n,V c,int m){return {v4(sc->pose.pt(p),float(m)),v4(unit(sc->pose.dir(n)),0),v4(c,0),v4(p,1)};}
void tri(Vertex a,Vertex b,Vertex c){sc->v.push_back(a);sc->v.push_back(b);sc->v.push_back(c);}
void quad(V a,V b,V c,V d,V col,int m=0){
 V n=unit(crossv(b-a,c-a));auto A=point(a,n,col,m),B=point(b,n,col,m),C=point(c,n,col,m),D=point(d,n,col,m);
 tri(A,B,C);tri(A,C,D);
}
void rect(V p,V a,V b,V col,int m=0){quad(p-a-b,p+a-b,p+a+b,p-a+b,col,m);}
// A rounded cuboid is the offset surface of the inset box.
void box(V p,V size,V c,int m=0,float bevel=0){
 V h=size*.5f;
 float r=min(.995f*simd_reduce_min(h),bevel);
 for(int k=0;k<3;k++){
  V n=k==0?X:k==1?Y:Z,a=k==0?Y:k==1?Z:X,b=crossv(n,a);
  for(float sign:{-1.f,1.f}){
   if(r<=0){rect(p+n*sign*h,a*h,b*h,c,m);continue;}
   int q=r>.019f||(fineBevels&&r>.005f)?2:1;
   V inner=h-r;
   auto coord=[&](int i,float extent){return i<=q?-extent+r*float(i)/q:extent-r*float(2*q+1-i)/q;};
   Vertex grid[6][6];
   for(int i=0;i<2*q+2;i++)for(int j=0;j<2*q+2;j++){
    V d=n*sign*h+a*coord(i,simd_dot(a,h))+b*coord(j,simd_dot(b,h));
    V u=simd_max(-inner,simd_min(d,inner)),v=unit(d-u);
    grid[i][j]=point(p+u+r*v,v,c,m);
    if(i&&j){tri(grid[i-1][j-1],grid[i][j-1],grid[i][j]);tri(grid[i-1][j-1],grid[i][j],grid[i-1][j]);}
   }
  }
 }
}
void axes(V n,V &a,V &b){a=unit(crossv(n,fabsf(n.z)<.87?Z:X));b=crossv(n,a);}
void cyl(V p,V end,float r,V c,int m=IRON,int N=20,float r2=-1,bool cap=true){
 V n=unit(end-p),a,b;axes(n,a,b);if(r2<0)r2=r;
 auto A=point(p,-n,c,m),B=point(end,n,c,m);
 V v=a;
 for(int j=1;j<=N;j++){
  float ang=tau*j/N;V w=a*cosf(ang)+b*sinf(ang);
  V q=p+v*r,Q=end+v*r2,h=p+w*r,H=end+w*r2;
  auto l=point(q,v,c,m),k=point(Q,v,c,m),g=point(h,w,c,m),d=point(H,w,c,m);
  tri(l,k,d);tri(l,d,g);
  if(cap){tri(A,point(q,-n,c,m),point(h,-n,c,m));tri(B,point(Q,n,c,m),point(H,n,c,m));}
  v=w;
 }
}
void disc(V p,V axis,float r,float h,V c,int m=IRON,int N=40){cyl(p-axis*h*.5f,p+axis*h*.5f,r,c,m,N);}
void rod(V a,V b,float r,V c,int m=IRON,int n=9){cyl(a,b,r,c,m,n,-1,false);}
void ring(V p,V axis,float r,float d,V c,int m=IRON,int N=44,int M=7){
 N=max(N,3);M=clamp(M,3,31);
 V a,b;axes(axis,a,b);
 Vertex row[32],old[32];
 for(int i=0;i<=N;i++){
 float h=tau*i/N;V v=a*cosf(h)+b*sinf(h);
 for(int j=0;j<=M;j++){
 float q=tau*j/M;V n=v*cosf(q)+axis*sinf(q);
 row[j]=point(p+v*r+n*d,n,c,m);
 if(i&&j){tri(old[j-1],row[j-1],row[j]);tri(old[j-1],row[j],old[j]);}
 }
 for(int j=0;j<=M;j++)old[j]=row[j];
 }
}
void ball(V p,V size,V c,int m=0,int N=16,float power=1){
 N=clamp(N,4,126);
 Vertex old[128],row[128];
 for(int i=0;i<=N/2;i++){
 float a=filmPi*(float(i)/(N/2)-.5f);
 for(int j=0;j<=N;j++){
 float b=tau*j/N;V n={cosf(a)*cosf(b),cosf(a)*sinf(b),sinf(a)},v=n;
 if(power!=1)for(int k=0;k<3;k++){v[k]=copysignf(powf(fabsf(n[k]),power),n[k]);n[k]=copysignf(powf(fabsf(n[k]),2-power),n[k]);}
 row[j]=point(p+size*v,unit(n/size),c,m);
 if(i&&j){tri(old[j-1],row[j-1],row[j]);tri(old[j-1],row[j],old[j]);}
 }
 for(int j=0;j<=N;j++)old[j]=row[j];
 }
}
void cable(V a,V b,V c,V d,float r,V col,int m=RUBBER,int N=22){
 Vertex prev[17],row[17];V side=O;
 for(int i=0;i<=N;i++){
 float q=float(i)/N,g=1-q;V p=a*(g*g*g)+b*(3*g*g*q)+c*(3*g*q*q)+d*(q*q*q);
 V tangent=unit((b-a)*g*g+2*g*q*(c-b)+q*q*(d-c));
 if(simd_length(tangent)<.9f)tangent=unit(d-a);
 if(!i)side=unit(crossv(tangent,fabsf(tangent.z)<.87?Z:X));
 side=unit(side-tangent*simd_dot(side,tangent));V up=crossv(tangent,side);
 for(int j=0;j<=16;j++){V n=side*cosf(tau*j/16)+up*sinf(tau*j/16);
 row[j]=point(p+n*r,n,col,m);
 if(i&&j){tri(prev[j-1],row[j-1],row[j]);tri(prev[j-1],row[j],prev[j]);}}
 copy(row,row+17,prev);
 }
}
// Thin monoline type. Coordinates A..Y on a 5 by 5 grid.
string glyph(char c){
 switch(c){
 case 'A':return "UKC OY KO";case 'B':return "UADJOXU KO";case 'C':return "EBAFPUXY";case 'D':return "UADJO TXU";case 'E':return "EAUY KN";case 'F':return "EAU KN";case 'G':return "EBFKPVXYOM";case 'H':return "AU EY KO";case 'I':return "CW";case 'J':return "ETXV P";case 'K':return "AU EKY";case 'L':return "AUY";case 'M':return "UAMEY";case 'N':return "UAYE";case 'O':case '0':return "BDJOTXVP KFB";case 'P':return "UADJNK";case 'Q':return "BDJTXVPFB MY";case 'R':return "UADJNK MY";case 'S':case '5':return "DBFKLNTXVU";case 'T':return "AE CW";case 'U':return "APVXTE";case 'V':return "AWE";case 'W':return "AUMYE";case 'X':return "AY EU";case 'Y':return "AME MW";case 'Z':return "AEUY";case '1':return "GCW VX";case '2':return "FBDJPUY";case '3':return "ADJNTXU MN";case '4':return "AKO EY";case '6':return "E BFKPVXTOK";case '7':return "AEV";case '8':return "BDJNTXVP KFB KN";case '9':return "YEBFKO";case '-':return "KO";case ':':return "HH RR";case '.':return "WW";default:return "";}
}
void label(string s,V p,V right,V up,float h,V color,int mat=LIT,float weight=.052f,float space=.93f){
 float x=-space*.5f*(s.length()-1);
 for(char ch:s){V q=O;bool pen=false;
 string g=glyph(ch);
 if(ch=='A')g="UCY QS";if(ch=='0'||ch=='O')g="BDJTXVPFB";if(ch=='G')g="EDBFPVXTOM";if(ch=='D')g="UADJTXU";if(ch=='2')g="FBDJLUY";if(ch=='8')g="BDJNTXVPFB KN";if(ch=='6')g="EBFPVXTOK";
 for(char k:g){
  if(k==' '){pen=false;continue;}
  int v=k-'A';V z=p+h*(right*(x+((v%5)-2)*.164f)+up*(.5f-(v/5)*.25f));
  if(pen&&mat==22){
 if(simd_length(z-q)>.00001f)rod(q,z,h*weight*.53f,color,mat,12);
 ball(z,V{1,1,1}*h*weight*.53f,color,mat,10);}
 else if(pen){V f=unit(z-q),n=crossv(unit(crossv(right,up)),f);if(simd_length(z-q)<.000001f)rect(z,right*h*weight,up*h*weight,color,mat);else rect((z+q)*.5f,(z-q)*.5f+f*h*weight*.42f,n*h*weight*.5f,color,mat);}
  q=z;pen=true;
 }x+=space;
 }
}
