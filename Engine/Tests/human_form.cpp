#include "ashen.h"
#include "human_form.h"
#include <cassert>
using namespace skeleton::form;
void nearPoint(V a,V b){assert(simd_length(a-b)<.00001f);}
void nearLength(V a,float length){assert(fabsf(simd_length(a)-length)<.00001f);}
void checkActor(float width,float thigh,float shin,float collar,float upper,float lower){
 float span=thigh+shin;
 for(int k=0;k<128;k++){
  float t=tau*k/128.f,advance=.27f*cosf(t),tilt=.045f*sinf(t);
  Pelvis p(.5f*width,advance,tilt),mirror(.5f*width,-advance,-tilt);
  nearLength(p.socket(1)-p.socket(-1),width);
  V base={.019f*sinf(t),0,span};
  V flip={-1,1,1},l={-.07f,.25f*cosf(t),.012f},r={.07f,-.21f*cosf(t),0};
  V hip=p.support(base,l,r,span,.012f);
  nearPoint(hip,flip*mirror.support(base*flip,r*flip,l*flip,span,.012f));
  for(int s:{-1,1}){
   assert(simd_length(hip+p.socket(s)-(s>0?r:l))<=span+.000001f);
   V root=clavicle(O,X*(s*collar),s,advance,tilt);
   nearLength(root,collar);
   V wrist=root+unit(V{.19f*s,1.f,-.33f})*(.75f*(upper+lower));
   auto a=reach(root,wrist,-Z,-Y,upper,lower,.43f);
   for(float w:{0.f,.3f,1.f}){
    auto b=supportArm(a,-Y,w);
    nearLength(b.tip-b.hinge,lower);nearLength(b.root-b.hinge,upper);
    nearPoint(b.tip,wrist);
    if(w==1)nearPoint(b.hinge,wrist-Y*lower);
    if(w==0)nearPoint(b.root,root);
   }
   for(V target:{root,root+4*Z}){
    auto b=reach(root,target,Z,O,upper,lower,1);
    nearLength(b.hinge-root,upper);nearLength(b.tip-b.hinge,lower);
   }
  }
 }
}
int main(int argc,char **){
 if(argc>1){
  float w,t,s,c,u,f;
  if(scanf("%f%f%f%f%f%f",&w,&t,&s,&c,&u,&f)!=6)return 2;
  for(float v:{w,t,s,c,u,f})assert(isfinite(v)&&v>.02f&&v<1.f);
  checkActor(w,t,s,c,u,f);
  puts("Local reference dimensions passed.");
 }
 checkActor(.182f,.46f,.44f,.16f,.319f,.272f);
 checkActor(.15f,.34f,.31f,.125f,.23f,.22f);
 nearPoint(transport(X,X,-X),-X);
 nearPoint(transport(X,X,Y),Y);
 nearPoint(transport(Z,Y,Y),Z);
 nearPoint(transport(Z,O,Y),Z);
 nearPoint(yoke(X,.1f,.9f,.2f),O);
 for(float a:{0.f,.00001f,.4f,1.4f,2.4f,2.8f,3.13f}){
  V end=rot(X,Z,a);
  JointArc bend(-X*.319f,O,.272f*end,Z,.087f);
  auto prev=bend.at(-.3f);
  for(int i=1;i<=600;i++){
   auto q=bend.at(.001f*i-.3f);
   nearLength(q.axis,1.f);nearLength(q.lateral,1.f);
   assert(fabsf(simd_dot(q.axis,q.lateral))<.00001f);
   assert(simd_dot(q.axis,q.centre-prev.centre)>=-1.e-6f);
   assert(simd_length(q.centre-prev.centre)<.00101f);
   prev=q;
  }
  nearPoint(prev.axis,end);
  nearPoint(prev.centre,.30f*end);
 }
 puts("Rigid links, mirrored stance, clavicle, palm, joint continuity and limits passed.");
}
