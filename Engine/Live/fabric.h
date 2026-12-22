#pragma once
#include "objects.h"
namespace ashen {
// Position-based dynamics in metres. Integer grids keep topology and rest UVs stable.
struct Patch {
 struct Node {V rest,x,prev;bool fixed=false;};
 struct Link {int a,b;float length,stiff;};
 int w=0,h=0;
 vector<Node> nodes;
 vector<Link> links;
 int index(int i,int j)const{return i+j*w;}
 V at(int i,int j)const{return nodes[index(i,j)].x;}
 void make(int width,int height,float bend,function<V(int,int)> fn){
 w=width;h=height;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
 V p=fn(x,y);nodes.push_back({p,p,p});
 auto add=[&](int i,int j,float strength){
 if(i<0||j<0||i>=w||j>=h)return;
 int a=index(x,y),b=index(i,j);
 links.push_back({a,b,simd_length(p-nodes[b].x),strength});};
 add(x-1,y,.94);add(x,y-1,.94);add(x-1,y-1,.72);add(x+1,y-1,.72);
 add(x-2,y,bend);add(x,y-2,bend);}
 }
 void pin(int i,int j,V p){
 auto& n=nodes[index(i,j)];n.fixed=true;n.x=p;
 }
 void predict(float dt,float drag){
 for(auto& n:nodes){
 V old=n.x;n.x+=(n.x-n.prev)*drag-Z*(9.81*dt*dt);n.prev=old;n.fixed=false;}
 }
 void constrain(){
 for(auto& e:links){
 auto &a=nodes[e.a],&b=nodes[e.b];
 if(a.fixed&&b.fixed)continue;
 V d=b.x-a.x;float l=simd_length(d);
 if(l<1e-8)continue;
 V force=d*((l-e.length)/l*e.stiff*((a.fixed||b.fixed)?1:.5));
 if(!a.fixed)a.x+=force;
 if(!b.fixed)b.x-=force;}
 }
 void boxContact(V center,V half){
 for(auto& n:nodes)if(!n.fixed){
 V d=n.x-center,pen=half-simd_abs(d);
 if(simd_reduce_min(pen)<=0)continue;
 int k=pen.x<pen.y?0:1;if(pen.z<pen[k])k=2;
 n.x[k]=center[k]+copysignf(half[k],d[k]);n.prev[k]=n.x[k];}
 }
 void floorContact(float offset){
 for(auto& n:nodes)if(!n.fixed){
 float z=offset+(n.x.x<-.314&&n.x.y<-.222?.010f:0.f);
 if(n.x.z<z){n.x.z=z;n.prev=mixv(n.prev,n.x,.48);n.prev.z=z;}}
 }
 void emit(int m,V color,float pitch){
 vector<Vertex> v;v.reserve(nodes.size());
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
 V x=at(min(i+1,w-1),j)-at(max(i-1,0),j);
 V y=at(i,min(j+1,h-1))-at(i,max(j-1,0));
 Vertex p=point(at(i,j),unit(crossv(x,y)),color,m);
 p.local=V4{pitch*i,pitch*j,0,1};v.push_back(p);
 int k=index(i,j);if(i&&j){tri(v[k-w-1],v[k-w],v[k]);tri(v[k-w-1],v[k],v[k-1]);}}
 }
};
}
