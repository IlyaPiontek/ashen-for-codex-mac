#pragma once
// A moving attachment at either end and two guide points define a
// muscle path. Fractions along it are measured by arc length. The
// transported cross section can be flat (sheet) or round (cord).
namespace myology {
struct Route {
 V a,b,c,d;
 V at(float t)const{
  float u=1-t;return u*u*u*a+3*u*u*t*b+3*u*t*t*c+t*t*t*d;
 }
 V tangent(float t)const{
  float u=1-t;return unit(u*u*(b-a)+2*t*u*(c-b)+t*t*(d-c));
 }
 float length()const{
  V prev=a;float value=0;
  for(int i=1;i<=20;i++){V v=at(i/20.f);value+=simd_length(v-prev);prev=v;}
  return value;
 }
};
inline Route through(V a,V d,V bend=O){
 return {a,mixv(a,d,1.f/3)+bend*1.33333f,mixv(a,d,2.f/3)+bend*1.33333f,d};
}
struct Cross {float width,depth,tendon;};
template<class Profile>
inline void loft(const Route &p,V hint,V color,int mat,float drive,Profile profile,int count=24,int sides=18){
 Vertex ring[2][49];
 float param[65]={},arcs[65]={};
 count=clamp(count,3,64);sides=clamp(sides,4,48);
 for(int j=1;j<=count;j++)arcs[j]=arcs[j-1]+simd_length(p.at(float(j)/count)-p.at(float(j-1)/count));
 float L=arcs[count];if(L<.00001f)return;
 for(int j=0;j<=count;j++)param[j]=arcs[j]/L;
 V u=hint;
 for(int j=0;j<=count;j++){
  float t=float(j)/count,f=param[j];
  V axis=p.tangent(t),pos=p.at(t);
  u=unit(u-axis*simd_dot(axis,u));
  if(simd_length_squared(u)<.9f)u=unit(crossv(axis,fabsf(axis.z)>.92f?Y:Z));
  V v=crossv(axis,u);
  auto size=profile(f),prev=profile(max(0.f,f-.008f)),next=profile(min(1.f,f+.008f));
  float scale=1.f/(L*(min(1.f,f+.008f)-max(0.f,f-.008f)));
  float dx=(next.width-prev.width)*scale,dy=(next.depth-prev.depth)*scale;
  auto &row=ring[j%2],&last=ring[1-j%2];
  for(int i=0;i<=sides;i++){
   float h=float(i)/sides,x=cosf(h*tau),y=sinf(h*tau);
   V radial=u*x*size.width+v*y*size.depth;
   V n=unit(u*x/size.width+v*y/size.depth);
   n=unit(n-axis*simd_dot(n,u*x*dx+v*y*dy));
   auto vert=point(pos+radial,n,color,mat);
   vert.local=V4{f,h,size.tendon,drive};row[i]=vert;
   if(j&&i){tri(last[i-1],last[i],row[i]);tri(last[i-1],row[i],row[i-1]);}
  }
 }
}
// The belly widens as its available length shrinks. Keep narrowing
// tendon ends continuous with the fleshy insertion and aponeurosis.
struct Unit {
 Route route;
 float radius,depth,rest,excitation,proximal,distal,taper;
 float fullness()const{
  return sqrtf(clamp(rest/route.length(),.74f,1.34f))*(.94f+.13f*excitation);
 }
 void draw(V axis,V colour,int material,int steps=28,int sides=20)const{
  float volume=fullness();
  loft(route,axis,colour,material,excitation,[&](float f){
   float q=sat((f-proximal)/max(.05f,1-proximal-distal));
   float mid=powf(max(.0f,sinf(filmPi*(q+.10f*sinf(filmPi*q)))),.74f);
   float cord=1-ramp(.01f,.43f,mid);
   float width=taper*(.94f+.12f*cosf(f*tau))+(1-taper)*volume*mid;
   return Cross{radius*width,depth*(width+cord*.038f),cord};
  },steps,sides);
 }
};
}
namespace myology {
// Compact muscle-to-envelope coupling. Two overlapping lobes follow
// the moving belly. Their displacement falls to zero before the joints.
// Bind the field to a limb range so the crossing leg cannot deform it.
struct Relief {
 V hub,direction;
 float radius2,axial,change;
 static Relief sample(const Unit &m,float fraction){
  auto &route=m.route;
  V axis=route.tangent(fraction);
  float span=route.length()*.31f;
  float reach=max(m.radius,m.depth)*2.04f;
  float swell=clamp(m.fullness()-1.f,-.079f,.115f)*1.28f;
  return {route.at(fraction),axis,1/(reach*reach),1/(span*span),swell};
 }
 V delta(V point)const{
  V d=point-hub;
  float t=simd_dot(d,direction);
  V radial=d-direction*t;
  float falloff=max(0.f,1.f-simd_length_squared(radial)*radius2-t*t*axial);
  return radial*(change*falloff*falloff);
 }
};
}
