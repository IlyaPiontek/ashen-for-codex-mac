#pragma once
#include "locomotion.h"
#include "human_form.h"
// Native ASHEN Human performance layer. A target is in torso space in metres.
// The clavicle shares the final part of a reach, before the elbow straightens.
namespace ashen_human {
inline skeleton::Pair reach(V neutral,V sternum,int side,V wrist,V pole,V palm,float upper,float lower){
 float effort=ramp(.37f,upper+lower+.025f,simd_length(wrist-neutral));
 V root=skeleton::form::clavicle(sternum,neutral,side,.225f*effort,.048f*effort);
 V residual=wrist-root;
 root+=unit(residual)*clamp(simd_length(residual)-upper-lower+.012f,0.f,.041f);
 return skeleton::form::reach(root,wrist,pole,palm,upper,lower,.17f);
}
inline float blink(float seconds){
 return ramp(-.085f,0,seconds)*(1-ramp(.02f,.174f,seconds));
}
inline V pivotHead(V neck,float yaw,float nod,float roll){
 V joint={0,.021,.029};
 return neck+joint+rot(rot(rot(V{0,.012,.104},X,nod),Y,roll),Z,yaw);
}
}

namespace ashen_human {
// Transfer neutral rig proportions without changing an actor's reach.
struct Ratios{
 float thigh,shin,humerus,forearm;
 skeleton::Human fit(float leg,float arm)const{
  float a=leg/(thigh+shin),b=arm/(humerus+forearm);
  return {a*thigh,a*shin,b*humerus,b*forearm};
 }
};
// Integrate on a fixed clock, independent of shot order and sample count.
// Response at the hem is less damped than at the shoulder attachment.
struct Attachment {
 static constexpr int hz=144;
 vector<V> states;
 template<class F>Attachment(float duration,float frequency,float damping,F sample){
  V p=sample(0),v=O;
  for(int i=0;i<duration*hz+2;i++){
   V drive=sample(float(i)/hz);
   v+=((drive-p)*frequency*frequency-2*damping*frequency*v)/hz;
   p+=v/hz;states.push_back(p);
  }
 }
 V at(float time)const{
  float f=clamp(time*hz,0.f,float(states.size()-2));int k=int(f);
  return mixv(states[k],states[k+1],f-k);
 }
};
}
