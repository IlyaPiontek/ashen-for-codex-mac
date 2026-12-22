#pragma once
// Dual quaternion skinning for a rigid bone palette. The fourth quaternion
// component is real. Inputs use the mesh's bind space and any consistent unit.
namespace dualskin {
inline V4 product(V4 a,V4 b){
 return v4(a.w*b.xyz+b.w*a.xyz+crossv(a.xyz,b.xyz),a.w*b.w-simd_dot(a.xyz,b.xyz));
}
inline V rotate(V4 q,V p){return p+2.f*crossv(q.xyz,crossv(q.xyz,p)+q.w*p);}
struct Transform {
 V4 q={0,0,0,1},dual={0,0,0,0};
 void set(V a,V b,V x,V y){
  V u=unit(b-a),v=unit(y-x);
  V4 r=v4(crossv(u,v),1+simd_dot(u,v));
  if(simd_length(r)<.00001f)r=v4(unit(crossv(u,fabs(u.z)<.8?Z:X)),0);
  q=simd_normalize(r);
  dual=.5f*product(v4(x-rotate(q,a),0),q);
 }
 V apply(V p)const{
  return rotate(q,p)+2.f*product(dual,v4(-q.xyz,q.w)).xyz;
 }
};
inline V deform(const Transform *bones,const unsigned char *j,const float *w,V p){
 V4 q={0,0,0,0},d=q;
 V4 ref=bones[j[0]].q;
 for(int k=0;k<4;k++)if(w[k]>0){
  auto &b=bones[j[k]];
  float weight=simd_dot(ref,b.q)<0?-w[k]:w[k];
  q+=b.q*weight;d+=b.dual*weight;
 }
 float len=simd_length(q);
 if(len<.000001f)return p;
 return Transform{q/len,d/len}.apply(p);
}
}
