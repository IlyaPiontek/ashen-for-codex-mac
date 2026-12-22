#pragma once
#include <unordered_map>
#include <array>
namespace ashenSubd {
// Indexed quad cage with Catmull-Clark refinement. Neighbouring faces
// keep a common vertex and normal even across material boundaries.
struct Knot {
 V p,uvw;
 Knot operator+(Knot b)const{return {p+b.p,uvw+b.uvw};}
 Knot operator*(float s)const{return {p*s,uvw*s};}
};
using Loop=vector<int>;
struct Face {array<int,4> v;int paint;};
struct Edge {int a,b,first,second=-1;};
struct Mesh {
 vector<Knot> vertices;
 vector<Face> faces;
 int add(V pos,V coord=O){
  vertices.push_back({pos,coord});return int(vertices.size()-1);
 }
 void patch(int a,int b,int c,int d,int m){
  faces.push_back({{a,b,c,d},m});
 }
 void bridge(const Loop& a,const Loop& b,int m){
  int n=a.size();
  for(int j=0;j<n;j++){
   int k=(j+1)%n;patch(a[j],b[j],b[k],a[k],m);
  }
 }
 struct Topology {
  vector<array<int,4>> edgesOf;
  vector<Edge> edges;
  int reversed=0,nonmanifold=0;
  Topology(const Mesh &in){
   unordered_map<unsigned long long,int> ids;
   int count=in.faces.size();
   ids.reserve(count*3);
   edgesOf.resize(count);edges.reserve(count*3);
   for(int f=0;f<count;f++){
    auto &v=in.faces[f].v;
    for(int k=0;k<4;k++){
     int a=v[k],b=v[(k+1)%4];
     unsigned long long key=((unsigned long long)min(a,b)<<32)|max(a,b);
     auto p=ids.emplace(key,edges.size());
     int id=p.first->second;
     if(p.second)edges.push_back({a,b,f});
     else {
      auto &e=edges[id];if(e.second!=-1)++nonmanifold;
      if(e.a==a)++reversed;
      e.second=f;
     }
     edgesOf[f][k]=id;
    }
   }
  }
 };
 Mesh divide()const {
  Topology topo(*this);Mesh out;
  int n=vertices.size(),m=faces.size(),e=topo.edges.size();
  out.vertices.resize(n+m+e);out.faces.reserve(4*m);
  auto &dest=out.vertices;
  vector<int> degree(n),boundary(n);
  vector<Knot> border(n);
  for(int f=0;f<m;f++){
   const auto& face=faces[f];auto v=face.v;
   Knot center=(vertices[v[0]]+vertices[v[1]]+vertices[v[2]]+vertices[v[3]])*.25f;
   dest[n+f]=center;
   for(int k=0;k<4;k++){
    dest[v[k]]=dest[v[k]]+center;
    out.patch(v[k],n+m+topo.edgesOf[f][k],n+f,n+m+topo.edgesOf[f][(k+3)%4],face.paint);
   }
  }
  for(int k=0;k<e;k++){
   auto edge=topo.edges[k];int a=edge.a,b=edge.b;
   Knot ab=vertices[a]+vertices[b];
   for(int idx:{a,b}){dest[idx]=dest[idx]+ab;degree[idx]++;}
   if(edge.second<0){
    dest[n+m+k]=ab*.5f;
    border[a]=border[a]+vertices[b];border[b]=border[b]+vertices[a];
    boundary[a]++;boundary[b]++;
   }else dest[n+m+k]=(ab+dest[n+edge.first]+dest[n+edge.second])*.25f;
  }
  for(int i=0;i<n;i++){
   float w=1.f/max(1,degree[i]);
   if(boundary[i])dest[i]=vertices[i]*.75f+border[i]*(.25f/boundary[i]);
   else dest[i]=dest[i]*(w*w)+vertices[i]*(1-3*w);
  }
  return out;
 }
 template<class Paint>void draw(Paint paint)const{
  vector<V> normals(vertices.size(),O);
  for(auto &face:faces){
   auto v=face.v;
   V a=vertices[v[2]].p-vertices[v[0]].p,b=vertices[v[3]].p-vertices[v[1]].p;
   V normal=unit(crossv(a,b));
   for(auto i:v)normals[i]+=normal;
  }
  for(V &n:normals)n=unit(n);
  for(auto &face:faces){
   auto sample=[&](int i){return paint(vertices[i],normals[i],face.paint);};
   auto v=face.v;Vertex a=sample(v[0]),b=sample(v[1]),c=sample(v[2]),d=sample(v[3]);
   tri(a,b,c);tri(a,c,d);
  }
 }
};
}
