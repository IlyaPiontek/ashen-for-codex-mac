#pragma once
#include <array>
namespace ashenFibre {
// A small Jacobi contact pass. Zero inverse mass at the follicle, soft
// repulsion at a shaft crossing and limited slip along its contact plane.
// "travel" is relative movement over a fixed interval, never render delta.
struct BrushStats{
 long local=0,adjacent=0;
 double compression=0,relief=0;
};
inline V response(V gap,V travel,float distance){
 float d2=simd_length_squared(gap);
 if(d2>=distance*distance||d2<1.e-16f)return O;
 float d=sqrtf(d2);V n=gap/d;
 V slide=travel-n*simd_dot(n,travel);
 float push=distance-d;
 return .43f*(push*n-slide*min(.26f,.32f*push/(.000001f+simd_length(slide))));
}
template<int N>struct Fibre{
 V p[N+1],travel;
};
template<int N>inline void brush(Fibre<N> *hair,int count,float spacing,BrushStats &stats){
 for(int i=0;i<count;i++)for(int j=0;j<i;j++){
  auto &a=hair[i],&b=hair[j];V diff=a.travel-b.travel;
  V offset[N+1]={};bool hit=false;
  for(int k=1;k<=N;k++){
   V start=a.p[k-1]-b.p[k-1],slope=(a.p[k]-b.p[k])-start;
   float t=sat(-simd_dot(start,slope)/(1.e-16f+simd_length_squared(slope)));
   float u=(k-1+t)/N,limit=spacing*(1.f-.55f*u*u)*sat(4.f*u);
   V gap=start+t*slope;
   if(simd_length_squared(gap)>=limit*limit)continue;
   V shift=response(gap,diff*u*u,limit);
   offset[k]+=shift*t;
   if(k>1)offset[k-1]+=shift*(1-t);
   hit=true;stats.local++;
   stats.compression+=limit-simd_length(gap);
   stats.relief+=simd_length(gap+2*shift*(t*t+(k>1?(1-t)*(1-t):0)))-simd_length(gap);
  }
  if(hit)for(int k=1;k<=N;k++){
   V shift=offset[k]*.66f+.17f*(offset[k-1]+offset[min(N,k+1)]);
   a.p[k]+=shift;b.p[k]-=shift;
  }
 }
}
// Proximity between locks. Each point is inserted only after its search,
// so a contact is counted once. Hash collisions still require a metric test.
struct BrushGrid {
 struct Site{int x,y,z,next,owner;V p,travel,offset;};
 vector<int> first;
 vector<Site> sites;
 float reach;
 BrushGrid(int capacity,float distance):first(131072,-1),reach(distance){sites.reserve(capacity);}
 int bucket(int x,int y,int z)const{
  return ((unsigned(x)*73856093u)^(unsigned(y)*19349663u)^(unsigned(z)*83492791u))&(first.size()-1);
 }
 void insert(int owner,V p,V travel,BrushStats &stats){
  int x=int(floorf(p.x/reach)),y=int(floorf(p.y/reach)),z=int(floorf(p.z/reach));
  int slot=bucket(x,y,z);V offset=O;
  for(int i=x-1;i<=x+1;i++)for(int j=y-1;j<=y+1;j++)for(int k=z-1;k<=z+1;k++){
   for(int a=first[bucket(i,j,k)];a!=-1;a=sites[a].next){
    Site &s=sites[a];if(i!=s.x||j!=s.y||k!=s.z||owner==s.owner)continue;
    V gap=p-s.p;if(simd_length_squared(gap)>=reach*reach)continue;
    V delta=response(gap,travel-s.travel,reach);
    offset+=delta;s.offset-=delta;stats.adjacent++;
   }
  }
  sites.push_back({x,y,z,first[slot],owner,p,travel,offset});first[slot]=int(sites.size())-1;
 }
};
}
