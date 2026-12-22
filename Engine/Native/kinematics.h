#pragma once
#include "dualskin.h"
// World units are chosen by the rig. All chains preserve link lengths.
namespace skeleton {
struct Pair {V root,hinge,tip;};
inline Pair solve(V root,V target,V pole,float proximal,float distal){
 V ray=unit(target-root);
 if(simd_length_squared(ray)<.999f)ray=X;
 V axis=unit(pole-ray*simd_dot(pole,ray));
 if(simd_length_squared(axis)<.999f)axis=unit(crossv(ray,fabsf(ray.z)<.85f?Z:X));
 float d=clamp(simd_length(target-root),fabsf(proximal-distal)+1.e-6f,proximal+distal-1.e-6f);
 float a=.5f*(d+(proximal*proximal-distal*distal)/d);
 float h=sqrtf(max(0.f,proximal*proximal-a*a));
 return {root,root+a*ray+h*axis,root+ray*d};
}
inline V4 blend(V4 from,V4 to,float t){
 if(simd_dot(from,to)<0)to=-to;
 return simd_normalize(from+(to-from)*t);
}
inline dualskin::Transform bind(V4 q,V rest,V p){
 return {q,.5f*dualskin::product(v4(p-dualskin::rotate(q,rest),0),q)};
}
// Retain axial roll, including near full flexion where an unconstrained
// shortest rotation can flip a nail or a paw through 180 degrees.
inline V4 aim(V old,V normal,V target,V outside){
 V a=unit(old),b=unit(target);
 V4 q=simd_normalize(v4(crossv(a,b),1.f+simd_dot(a,b)));
 if(simd_dot(a,b)<-.99998f)q=v4(unit(crossv(a,normal)),0);
 V x=dualskin::rotate(q,unit(normal-a*simd_dot(normal,a)));
 V y=unit(outside-b*simd_dot(outside,b));
 float t=.5f*atan2f(simd_dot(b,crossv(x,y)),simd_dot(x,y));
 return dualskin::product(v4(b*sinf(t),cosf(t)),q);
}
struct Cylinder {
 float radius;
 // Advance by a prescribed bone length on successive concentric
 // cylinders, with a small axial advance for finger spread.
 V wrap(V p,float length,float dz,float padding)const{
  float a=hypotf(p.x,p.z),b=radius+padding;
  float angle=atan2f(-p.z,p.x);
  float planar=length*length-dz*dz;
  float turn=acosf(clamp((a*a+b*b-planar)/(2*a*b),-.99999f,.99999f));
  return {b*cosf(angle+turn),p.y+dz,-b*sinf(angle+turn)};
 }
};
}
