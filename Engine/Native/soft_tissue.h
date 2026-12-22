#pragma once
// Material coordinates follow the same ring and azimuth throughout a bend.
// A uniform cubic spline interpolates both sides of the joint together.
namespace tissue {
struct Section{
 V p;float width,depth,loose=1;
};
struct Sample{
 V p,n;
 float t,x,y,loose;
};
struct Grid{
 int n,sides;
 vector<Sample> sites;
 Sample& at(int k,int a){return sites[clamp(k,0,n)*sides+(a+sides)%sides];}
 Sample root(float t,float v){
  float j=t*n,q=v*sides;int k=int(j),a=int(q);
  auto blend=[](Sample a,Sample b,float f){
   return Sample{mixv(a.p,b.p,f),unit(mixv(a.n,b.n,f)),a.t+(b.t-a.t)*f,
    a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f,a.loose+(b.loose-a.loose)*f};};
  return blend(blend(at(k,a),at(k+1,a),j-k),blend(at(k,a+1),at(k+1,a+1),j-k),q-a);
 }
};
template<class Shape,class Paint>
inline Grid sweep(const vector<Section>& s,V side,Shape shape,Paint paint,int steps=5,int sides=32){
 int last=int(s.size())-1,n=last*steps;
 vector<V> lateral(s.size()),front(s.size());
 for(int i=0;i<=last;i++){
  V dir=unit(unit(s[i].p-s[max(0,i-1)].p)+unit(s[min(i+1,last)].p-s[i].p));
  front[i]=unit(crossv(side,dir));
  lateral[i]=crossv(dir,front[i]);
 }
 Grid grid{n,sides,vector<Sample>((n+1)*sides)};
 for(int k=0;k<=n;k++){
  int i=min(last-1,k/steps);
  float h=(k-i*steps)/float(steps),g=1-h,h2=h*h,h3=h2*h;
  float b[4]={g*g*g/6,(4-6*h2+3*h3)/6,(1+3*h+3*h2-3*h3)/6,h3/6};
  V p=O,w=O,d=O;
  float loose=0;
  for(int m=0;m<4;m++){
   int j=clamp(i+m-1,0,last);
   p+=s[j].p*b[m];loose+=s[j].loose*b[m];
   w+=lateral[j]*(s[j].width*b[m]);d+=front[j]*(s[j].depth*b[m]);
  }
  for(int q=0;q<sides;q++){
   float phi=tau*q/sides,x=cosf(phi),y=sinf(phi);
   Sample &a=grid.at(k,q);a={p+w*x+d*y,unit(w*x+d*y),k/float(n),x,y,loose};
   shape(a,p);
  }
 }
 vector<Vertex> row(2*(sides+1));
 for(int k=0;k<=n;k++){
  auto r=&row[(k%2)*(sides+1)],prev=&row[((k+1)%2)*(sides+1)];
  for(int q=0;q<=sides;q++){
   auto &a=grid.at(k,q);
   V du=grid.at(k+1,q).p-grid.at(k-1,q).p,dv=grid.at(k,q+1).p-grid.at(k,q-1).p;
   V normal=unit(crossv(du,dv));
   if(simd_dot(normal,a.n)<0)normal=-normal;
   a.n=simd_length_squared(normal)>.91?normal:a.n;
   auto v=paint(a);v.local=V4{a.t,float(q)/sides,a.loose,1};r[q]=v;
   if(k&&q){tri(prev[q-1],r[q-1],r[q]);tri(prev[q-1],r[q],prev[q]);}
  }
 }
 return grid;
}
// Periodic, acceleration-driven damped oscillators in the frame of a moving
// attachment. Warm up before caching one cycle so any shutter sample can be
// evaluated out of order. Distances are in metres, time in seconds.
template<int N> struct Motion {
 V delta[N]{};
 template<class At,class Impulse>
 void solve(float period,float hz,float damping,float coupling,At anchor,Impulse impact){
  float dt=period/N,w=tau*hz;
  V x=O,v=O;
  for(int j=0;j<6*N;j++){
   int k=j%N;
   V inertia=(2*anchor(k)-anchor((k+N-1)%N)-anchor((k+1)%N))/(dt*dt);
   v+=(inertia*coupling+impact(k)-x*w*w-v*(2*damping*w))*dt;
   x+=v*dt;delta[k]=x;
  }
 }
 V at(float t)const{
  float f=(t-floorf(t))*N;int j=int(f);
  return mixv(delta[j%N],delta[(j+1)%N],f-j);
 }
};
inline V limit(V d,float bound){
 float len=simd_length(d);
 return len<1.e-8f?d:d*(bound*tanhf(len/bound)/len);
}
}
