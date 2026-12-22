#pragma once
#include "kinematics.h"
namespace skeleton {
// Longitudinal offsets in the actor frame. The support phase cancels
// forward motion. A polynomial swing has matching zero lift velocity.
struct Step {float offset,lift,swing;bool planted;};
inline Step footfall(float travel,float period,float fraction,float phase,float clearance){
 float t=travel/period+phase;
 float u=t-floorf(t),v=sat((u-fraction)/(1-fraction));
 float advance=v*v*v*(10+v*(6*v-15));
 return {period*(fraction*.5f-u+advance),clearance*16*v*v*(1-v)*(1-v),v,u<fraction};
}
struct Human {
 float thigh,shin,humerus,forearm;
 Pair leg(V hip,V ankle,int side,float splay=0)const{
  return solve(hip,ankle,Y+X*side*(.064f+splay),thigh,shin);
 }
 Pair arm(V shoulder,V wrist,int side,float bend=0)const{
  return solve(shoulder,wrist,side*X*(.48f-.31f*bend)-Y-Z*(.22f+.5f*bend),humerus,forearm);
 }
};
struct Paw {
 V origin,root,hinge,distal,pad;
 bool support;
};
struct Quadruped {
 float scapula,upperArm,radius,carpus,femur,tibia,hock;
 // Scapular suspension changes the position of the shoulder relative
 // to the chest. The elbow and stifle have opposing bend directions.
 Paw limb(V origin,V pad,bool fore,int side,float protraction,float flexion,bool stance)const{
  V root=fore?origin+rot(-Z,X,.68f+.39f*protraction)*scapula:origin;
  float angle=fore?.32f+.51f*flexion:.49f+.42f*flexion;
  V offset=rot(Z,X,angle)*(fore?carpus:hock);
  V pole=Y*(fore?-1:1)+X*side*.084f;
  auto p=solve(root,pad+offset,pole,fore?upperArm:femur,fore?radius:tibia);
  return {origin,p.root,p.hinge,p.tip,p.tip-offset,stance};
 }
};
}
