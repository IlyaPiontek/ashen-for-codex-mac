#pragma once
#include "filament.h"
// Short-range strand contact in the same model units as the guide curves.
// Only compare fibres grown together. Each constraint exchanges a normal
// correction and limited tangential friction. The root is immovable.
namespace ashenFibre {
struct ContactStats {
 unsigned pairs=0,sliding=0;
 float maxPush=0,rootError=0;
};
struct Lock {
 struct Hair {
  V x[13],rest[13],root,n,tone,travel;
  float width;
  float radius(float t)const{
   return width*(.55f+.45f*ramp(.0f,.19f,t))*(1-.96f*t*t*t);
  }
 } h[10];
 int count=0;
 ContactStats *stats=nullptr;
 static float weight(float t){return t*t*(1.72f-.72f*t);}
 template<int N>
 void add(V a,V b,V c,V d,V shift,V prior,V normal,V tone,float width,float lag){
  static_assert(N<=12,"Increase path capacity");
  auto &f=h[count++];
  f.root=a;f.n=normal;f.width=width;f.tone=tone;f.travel=shift-prior;
  for(int j=0;j<=N;++j){
   float t=j/float(N),s=1-t,w=weight(t);
   f.rest[j]=s*s*s*a+3*s*s*t*b+3*s*t*t*c+t*t*t*d;
   f.x[j]=f.rest[j]+w*(shift-f.travel*(lag*t));
  }
 }
 template<int N>
 void brush(Hair &a,Hair &b){
  // Closest point on each neighbouring span. Evaluate in both
  // directions so differently sampled curves can slide past one another.
  for(int j=1;j<=N;++j){
   float u=j/float(N);
   V p=a.x[j];
   float nearest=1.f,t=0;
   int hit=-1;
   for(int k=max(1,j-2);k<=min(N,j+2);++k){
    V q=b.x[k-1],axis=b.x[k]-q;
    float f=sat(simd_dot(p-q,axis)/max(1.e-7f,simd_length_squared(axis)));
    float dist=simd_length_squared(p-q-axis*f);
    if(dist<nearest){hit=k;nearest=dist;t=f;}
   }
   if(hit<1)continue;
   float v=(hit-1+t)/N;
   float gap=(a.radius(u)+b.radius(v))*.94f;
   if(nearest>=gap*gap||nearest<1.e-12f)continue;
   V normal=unit(p-mixv(b.x[hit-1],b.x[hit],t));
   V slip=a.travel*weight(u)-b.travel*weight(v);
   slip-=normal*simd_dot(normal,slip);
   float length=simd_length(slip),depth=gap-sqrtf(nearest);
   V correction=normal*depth-slip*min(.41f,.34f*depth/max(.00001f,length));
   float wa=ramp(0,.37f,u),wb=ramp(0,.37f,v);
   correction*=.74f/max(.17f,wa+wb*((1-t)*(1-t)+t*t));
   a.x[j]+=wa*correction;
   if(hit>1)b.x[hit-1]-=wb*(1-t)*correction;
   b.x[hit]-=wb*t*correction;
   if(stats){++stats->pairs;stats->sliding+=length>.001f;
    stats->maxPush=max(stats->maxPush,simd_length(correction));}
  }
 }
 template<int N>
 void draw(V eye,int material){
  for(int i=0;i<count;i++)for(int k=0;k<i;k++){
   brush<N>(h[i],h[k]);brush<N>(h[k],h[i]);
  }
  for(int i=0;i<count;++i){
   auto &a=h[i];
   // Dissipate stretching without displacing the follicle.
   for(int j=1;j<=N;++j){
    V span=a.x[j]-a.x[j-1];
    float rest=simd_length(a.rest[j]-a.rest[j-1]);
    a.x[j]-=.48f*(simd_length(span)-rest)*unit(span);
   }
   if(stats)stats->rootError=max(stats->rootError,simd_length(a.x[0]-a.root));
   strand<N>(eye,a.n,a.tone,material,[&](float t){return a.x[int(t*N+.5f)];},
    [&](float t){return a.radius(t);},true);
  }
  count=0;
 }
};
}
