#pragma once
#include "kinematics.h"

// Metres or a consistent actor unit. Local axes are right, forward and up.
// Pose evaluation is stateless so shutter samples can arrive in any order.
namespace skeleton::form {
inline V perpendicular(V n,V hint){
 V p=hint-n*simd_dot(hint,n);
 if(simd_length_squared(p)<1.e-10f)p=crossv(n,fabsf(n.z)<.8f?Z:X);
 return unit(p);
}
inline V transport(V v,V from,V to,float phase=1.f){
 V axis=crossv(from,to);
 float sn=simd_length(axis),cs=clamp(simd_dot(from,to),-1.f,1.f);
 if(sn<1.e-6f&&cs>=0)return v;
 return rot(v,sn<1.e-6f?perpendicular(from,Z):axis/sn,atan2f(sn,cs)*phase);
}

// Reach is limited by both legs together. A rigid transverse axis prevents
// changes in pelvis width when one foot moves ahead of the support foot.
struct Pelvis {
 V half;
 Pelvis(float halfWidth,float yaw,float bank):half(rot(rot(X,Y,bank),Z,yaw)*halfWidth){}
 V socket(int side)const{return half*float(side);}
 static float lower(float a,float b,float softness){
  return .5f*(a+b-hypotf(a-b,softness));
 }
 V support(V base,V left,V right,float span,float softness)const{
  auto ceiling=[&](V ankle,int side){
   V d=ankle-socket(side)-base;
   return base.z+d.z+sqrtf(max(0.f,span*span-d.x*d.x-d.y*d.y));
  };
  float limit=lower(ceiling(left,-1),ceiling(right,1),.45f*softness);
  base.z=lower(base.z,limit,softness);
  return base;
 }
};

// The clavicle swings round its medial end. Protraction and elevation are
// angles, independent of body width. Carry the motion into the upper back.
inline V clavicle(V sternum,V relaxed,int side,float forward,float lift){
 return sternum+rot(rot(relaxed-sternum,Y,-side*lift),Z,side*forward);
}
inline V yoke(V delta,float height,float lateral,float front){
 float armhole=ramp(.24f,.94f,fabsf(lateral))*ramp(.39f,.79f,height)*(1-ramp(.89f,.995f,height));
 float blade=ramp(.1f,.75f,fabsf(lateral))*pulse(height,.745f,.155f)*(1-front);
 return delta*(.69f*armhole+.23f*blade);
}

// A wrist target fixes the elbow to a circle. Project both the preferred
// forearm direction and the resting elbow onto its plane before blending.
// The pole owns the bend when the wrist and shoulder become collinear.
inline Pair reach(V root,V wrist,V restPole,V handBack,float upper,float lower,float share){
 V axis=unit(wrist-root);
 if(simd_length_squared(axis)<.99f)return solve(root,wrist,restPole,upper,lower);
 V pole=perpendicular(axis,restPole);
 V guide=unit(handBack);
 guide-=axis*simd_dot(guide,axis);
 float weight=sat(share)*ramp(.04f,.46f,simd_length(guide));
 V normal=unit(guide);
 float agree=simd_dot(pole,normal);
 // Fade the guide before it can flip the elbow through the torso.
 weight*=ramp(-.94f,-.35f,agree);
 return solve(root,wrist,mixv(pole,normal,weight),upper,lower);
}

// Transfer load from a free elbow to a supporting surface. The palm
// remains planted. The shoulder girdle takes up the residual motion.
// The caller supplies the feasible wrist-to-elbow direction and blends
// the returned root displacement into the shoulder blade and garment.
inline Pair supportArm(Pair free,V direction,float load){
 V back=free.hinge-free.tip;
 if(load<=0||simd_length_squared(direction)<1.e-10f)return free;
 V fore=transport(back,unit(back),unit(direction),sat(load));
 V elbow=free.tip+fore;
 V upper=free.root-free.hinge;
 V toward=free.root-elbow;
 if(simd_length_squared(toward)<1.e-10f)toward=upper;
 return {elbow+unit(toward)*simd_length(upper),elbow,free.tip};
}

// Tangent circular fillet in the bend plane. Sweep a section in the same
// frame as the centreline. A radius larger than the garment thickness
// prevents reversal on the inside of a flexed elbow or knee.
struct Section { V centre,axis,lateral; };
struct JointArc {
 V pivot,in,out,side,normal;
 float angle,extent,radius;
 JointArc(V a,V b,V c,V lateral,float r):pivot(b),in(unit(b-a)),out(unit(c-b)){
  side=perpendicular(in,lateral);
  V bend=crossv(in,out);
  float sn=simd_length(bend);
  angle=atan2f(sn,simd_dot(in,out));
  normal=sn>1.e-6f?bend/sn:perpendicular(in,side);
  float halfTan=tanf(.5f*min(angle,3.1414f));
  extent=min(r*halfTan,.86f*min(simd_length(b-a),simd_length(c-b)));
  radius=halfTan>1.e-6f?extent/halfTan:r;
 }
 Section at(float distance)const{
  if(distance<=-extent||extent<1.e-7f)return {pivot+distance*in,in,side};
  if(distance>=extent)return {pivot+distance*out,out,rot(side,normal,angle)};
  float t=.5f+.5f*distance/extent;
  // Match tangent speed at normal flexion. Limit the Hermite slope
  // near full flexion so sections never travel backwards.
  float slope=min(2*extent/radius,2.95f*angle);
  float a=angle*ease(t)+slope*t*(1-t)*(1-2*t);
  V centre=pivot-extent*in+radius*(sinf(a)*in+(1-cosf(a))*crossv(normal,in));
  return {centre,rot(in,normal,a),rot(side,normal,a)};
 }
};
}
