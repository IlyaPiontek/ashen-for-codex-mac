#pragma once
// Optional static mesh bake. Call once after constructing the opaque set.
// Vertex c.w stores diffuse occlusion, n.w the fraction of a rectangular
// skylight blocked along the segment from the vertex to the light.
#include <unordered_map>
#include <array>
namespace ambient {
struct Face {
 V a,b,c,mid;
 Face(V u,V v,V w):a(u),b(v),c(w),mid((u+v+w)/3){}
};
struct Bounds {
 V lo,hi;
 int left=0,right=0,begin=0,end=0;
};
struct Tree{
 vector<Face> faces;
 vector<Bounds> tree;
 int partition(int a,int b){
  int ix=(int)tree.size();
  tree.emplace_back();
  Bounds n;
  n.lo=n.hi=faces[a].a;
  for(int i=a;i<b;i++){
   auto &f=faces[i];
   n.lo=simd_min(n.lo,simd_min(f.a,simd_min(f.b,f.c)));
   n.hi=simd_max(n.hi,simd_max(f.a,simd_max(f.b,f.c)));
  }
  n.lo-=.00001f;n.hi+=.00001f;
  if(b-a<=6){n.begin=a;n.end=b;}
  else{
   V d=n.hi-n.lo;int j=d.y>d.x?1:0;if(d.z>d[j])j=2;
   int m=(a+b)/2;
   nth_element(faces.begin()+a,faces.begin()+m,faces.begin()+b,[j](const Face&u,const Face&v){return u.mid[j]<v.mid[j];});
   n.left=partition(a,m);n.right=partition(m,b);
  }
  tree[ix]=n;return ix;
 }
 bool hit(V start,V dir,float limit)const{
  V inverse=1.f/(dir+1.e-10f);
  int stack[64]={0},sp=1;
  while(sp){
   const Bounds& n=tree[stack[--sp]];
   V l=(n.lo-start)*inverse,h=(n.hi-start)*inverse;
   float t0=simd_reduce_max(simd_min(l,h)),t1=simd_reduce_min(simd_max(l,h));
   if(t0>min(t1,limit)||t1<0)continue;
   if(n.left){stack[sp++]=n.left;stack[sp++]=n.right;continue;}
   for(int i=n.begin;i<n.end;i++){
    const Face &f=faces[i];
    V e=f.b-f.a,g=f.c-f.a,k=crossv(dir,g);
    float det=simd_dot(e,k);if(fabsf(det)<1.e-11)continue;
    V a=start-f.a;
    float u=simd_dot(a,k)/det;if(u<0||u>1)continue;
    V b=crossv(a,e);float v=simd_dot(dir,b)/det;
    if(v<0||u+v>1)continue;
    float d=simd_dot(g,b)/det;
    if(d>.00003&&d<limit)return true;
   }
  }
  return false;
 }
};
struct Sample {V p,n;float occ=0,mask=0;};
struct Bake {
 Tree geo;
 vector<Sample> samples;
 V center,x,y;
 int rays;
 float reach;
 static void group(void* data,size_t k){
  auto& bake=*static_cast<Bake*>(data);
  for(size_t j=32*k;j<min(32*k+32,bake.samples.size());j++){
   auto& s=bake.samples[j];
   V p=s.p+s.n*.0012f;
   V a,b;axes(s.n,a,b);
   float weight=0;
   for(int i=0;i<bake.rays;i++){
    float q=(i+.5f)/bake.rays,phi=i*2.39996323f;
    V d=s.n*sqrtf(1-q)+(a*cosf(phi)+b*sinf(phi))*sqrtf(q);
    float t=.045f+(bake.reach-.045f)*fmodf((i+.5f)*.41421356f,1.f);
    if(bake.geo.hit(p,d,t))s.occ+=1;
    V ray=bake.center+bake.x*(2*q-1)+bake.y*(2*fmodf(.5f+i*.618033989f,1.f)-1)-p;
    float r=simd_length(ray);
    float w=max(0.f,simd_dot(s.n,ray)/r);
    if(w>0){
     if(bake.geo.hit(p,ray/r,r))s.mask+=w;
     weight+=w;
    }
   }
   s.occ/=bake.rays;s.mask/=max(.0001f,weight);
  }
 }
};
using Key=array<int,6>;
struct KeyHash{
 size_t operator()(const Key& k)const{
  size_t h=2166136261u;for(int a:k)h=(h^(unsigned)a)*16777619;return h;
 }
};
inline Vertex midpoint(const Vertex &a,const Vertex &b){
 return {(a.p+b.p)*.5f,(a.n+b.n)*.5f,(a.c+b.c)*.5f,(a.local+b.local)*.5f};
}
// Subdivide wide faces only. No displacement, so new edges lie on the source plane.
inline void refine(vector<Vertex>& out,const Vertex&a,const Vertex&b,const Vertex&c,float maxArea,int depth=0){
 if(depth<7&&maxArea>0){
  V e=b.p.xyz-a.p.xyz,f=c.p.xyz-a.p.xyz,g=c.p.xyz-b.p.xyz;
  if(simd_length_squared(crossv(e,f))>4*maxArea*maxArea){
   float ab=simd_length_squared(e),ac=simd_length_squared(f),bc=simd_length_squared(g);
   const Vertex *p=&a,*q=&b,*r=&c;
   if(bc>=max(ab,ac)){p=&b;q=&c;r=&a;}
   else if(ac>=ab){p=&c;q=&a;r=&b;}
   Vertex m=midpoint(*p,*q);
   refine(out,*p,m,*r,maxArea,depth+1);
   refine(out,m,*q,*r,maxArea,depth+1);return;
  }
 }
 out.push_back(a);out.push_back(b);out.push_back(c);
}
template<typename Filter>
void bake(vector<Vertex>& mesh,V origin,V dx,V dy,float distance,int rays,Filter settings){
 Bake b;
 b.center=origin;b.x=dx;b.y=dy;b.rays=max(1,rays);b.reach=distance;
 vector<Vertex> result;
 result.reserve(mesh.size()*2);
 vector<int> indices;
 unordered_map<Key,int,KeyHash> keys;
 for(size_t i=0;i<mesh.size();i+=3){
  auto& a=mesh[i];auto& u=mesh[i+1];auto& v=mesh[i+2];
  V p=a.p.xyz,q=u.p.xyz,r=v.p.xyz;
  float area=settings(int(a.p.w),(p+q+r)/3);
  if(area>=0)b.geo.faces.emplace_back(p,q,r);
  size_t first=result.size();
  refine(result,a,u,v,area);
  for(size_t j=first;j<result.size();j++){
   auto& vertex=result[j];int index=-1;
   if(area>=0){
    V n=unit(vertex.n.xyz),pos=vertex.p.xyz;
    Key k;
    for(int t=0;t<3;t++){k[t]=lroundf(pos[t]*20000);k[t+3]=lroundf(n[t]*64);}
    auto pair=keys.emplace(k,(int)b.samples.size());
    if(pair.second)b.samples.push_back({pos,n});
    index=pair.first->second;
   }
   indices.push_back(index);
  }
 }
 if(b.geo.faces.empty())return;
 b.geo.partition(0,(int)b.geo.faces.size());
 dispatch_apply_f((b.samples.size()+31)/32,dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),&b,&Bake::group);
 for(size_t i=0;i<result.size();i++)if(indices[i]>=0){
  auto &s=b.samples[indices[i]];result[i].c.w=s.occ;result[i].n.w=s.mask;
 }
 mesh.swap(result);
}
}
