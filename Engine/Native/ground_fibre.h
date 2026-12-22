#pragma once
// Support-plane contact for a soft fringe. Sample the relaxation on a
// periodic clock so scrubbing or rendering a shutter out of order is safe.
namespace ashenFibre {
struct Relaxation{
 static constexpr int N=384;
 float x[N]{};
 template<class Force>void bake(Force pressed,float cycles,float damping){
  float w=tau*cycles/N,u=0,v=0;
  for(int k=0;k<4*N;k++){
   v+=w*w*(pressed((k%N)/float(N))-u)-2*w*damping*v;
   u+=v;x[k%N]=u;
  }
 }
 float at(float phase)const {
  float p=N*(phase-floorf(phase));int k=int(p);
  return x[k%N]+(x[(k+1)%N]-x[k%N])*(p-k);
 }
};
struct Plane{
 V radial,drag;
 float pressure,trail;
 // Redirect the length that would go below the plane along the floor.
 // Lift retains part of the bend, strongest at the free end.
 V settle(V p,float u,float bend,float margin)const {
  float d=margin-p.z;
  float t=sat((.019f+d)/.019f);
  float touch=t*t*(3-2*t);
  float ease=u*u*(3.f-2.f*u);
  float fold=.0026f*trail*ease*bend;
  V drift=radial*((.0024f*pressure*touch+fold)*ease)+drag*fold;
  float soft=.0012f;
  float relief=.5f*(d+sqrtf(d*d+soft*soft));
  p+=drift+(.88f*relief*ease)*(radial+.26f*drag);
  p.z+=relief;
  return p;
 }
};
}
