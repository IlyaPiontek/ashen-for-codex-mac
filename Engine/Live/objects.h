#pragma once
#include "../Native/ashen.h"
#include <map>
#include <functional>
#include <stdexcept>
namespace ashen {
struct Part {
 string id,action;
 int first,count;
 V lo,hi;
 Pose transform;
 float value=0,target=0;
 bool glass=false,visible=true,casts=true;
};
struct Assembly {
 Scene mesh;
 vector<Part> parts;
 map<string,int> ids;
 void add(string id,string action,function<void()> build,bool glass=false){
 if(ids.count(id))throw runtime_error("Duplicate part "+id);
 sc=&mesh;
 int i=int(mesh.v.size());build();
 V lo=V{100,100,100},hi=-lo;
 for(size_t j=i;j<mesh.v.size();j++){
 V p=mesh.v[j].p.xyz;lo=simd_min(lo,p);hi=simd_max(hi,p);}
 ids[id]=int(parts.size());
 parts.push_back({id,action,i,int(mesh.v.size())-i,lo,hi,{},0,0,glass});
 }
 Part& operator[](string id){return parts.at(ids.at(id));}
 void advance(float dt){
 for(auto& p:parts){float d=p.target-p.value;p.value+=clamp(d,-dt*1.35f,dt*1.35f);}
 }
 void load(NSString *file){
 NSDictionary *state=[NSDictionary dictionaryWithContentsOfFile:file];
 if(![state isKindOfClass:NSDictionary.class]||![state[@"schema"] isEqual:@1])return;
 for(auto& p:parts){
 id val=state[@(p.id.c_str())];
 if([val isKindOfClass:NSNumber.class])p.value=p.target=[val boolValue]?1:0;}
 }
 bool store(NSString *file){
 NSMutableDictionary *d=[NSMutableDictionary dictionaryWithObject:@1 forKey:@"schema"];
 for(auto& p:parts)if(!p.action.empty())d[@(p.id.c_str())]=@(p.target>.5);
 return [d writeToFile:file atomically:YES];
 }
 // Exact mesh picking on click. Rigid transforms leave the source vertices untouched.
 Part* pick(V eye,V ray){
 float best=100;Part* result=nullptr;
 for(auto& p:parts){
 if(!p.visible)continue;
 auto local=[&](V d){return V{simd_dot(d,p.transform.x),simd_dot(d,p.transform.y),simd_dot(d,p.transform.z)};};
 V o=local(eye-p.transform.o),d=local(ray);
 V inv=1/simd_select(d,V{1e-8,1e-8,1e-8},simd_abs(d)<1e-8f);
 V a=(p.lo-o)*inv,b=(p.hi-o)*inv;
 float near=simd_reduce_max(simd_min(a,b)),far=simd_reduce_min(simd_max(a,b));
 if(far<max(near,0.f)||near>best)continue;
 for(int k=p.first;k<p.first+p.count;k+=3){
 V v=mesh.v[k].p.xyz,e=mesh.v[k+1].p.xyz-v,f=mesh.v[k+2].p.xyz-v,h=crossv(d,f);
 float det=simd_dot(e,h);if(fabs(det)<1e-12)continue;
 float x=simd_dot(o-v,h)/det;if(x<0||x>1)continue;
 V q=crossv(o-v,e);float y=simd_dot(d,q)/det;if(y<0||x+y>1)continue;
 float depth=simd_dot(f,q)/det;if(depth>.001&&depth<best){best=depth;result=&p;}}
 }
 return result;
 }
};
Pose hinge(V p,V axis,float angle,V travel=O){
 return {rot(X,axis,angle),rot(Y,axis,angle),rot(Z,axis,angle),p-rot(p,axis,angle)+travel};
}
}
