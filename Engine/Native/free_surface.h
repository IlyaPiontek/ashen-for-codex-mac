#pragma once
// First antisymmetric mode of an upright circular tank. Distances in m,
// time in seconds. Position samples are at uniform intervals.
namespace hydro {
struct Mode {
 float frequency2,damping,limit;
 V slope=O,rate=O;
 Mode(float radius,float depth,float loss,float maxSlope):damping(loss),limit(maxSlope){
  float k=1.84118f/radius;
  frequency2=9.81f*k*tanhf(k*depth);
 }
 V integrate(V acceleration,float dt){
  float g=max(3.2f,9.81f+acceleration.z);
  V target=-V{acceleration.x,acceleration.y,0}/g;
  rate+=(frequency2*(target-slope)-2*damping*sqrtf(frequency2)*rate)*dt;
  slope+=rate*dt;
  float size=simd_length(slope);
  return size<1.e-6f?slope:slope*(tanhf(size/limit)*limit/size);
 }
};
struct Track {
 vector<V> gradient;
 float start,hz;
 template<class Path>
 Track(Mode mode,float t0,float t1,float frequency,Path position):start(t0),hz(frequency){
  float dt=1/hz;
  int count=int(ceilf((t1-t0)*hz));
  // Use a trailing velocity window so no movement precedes contact.
  float span=2*dt;
  for(int i=0;i<=count;i++){
   float t=t0+i*dt-span;
   V mid=position(t);
   V acc=((position(t+span)-mid)+(position(t-span)-mid))/(span*span);
   gradient.push_back(mode.integrate(acc,dt));
  }
 }
 V at(float time)const{
  float u=clamp((time-start)*hz,0.f,float(gradient.size()-1));
  int k=min(int(u),int(gradient.size())-2);
  return mixv(gradient[k],gradient[k+1],u-k);
 }
};
}
