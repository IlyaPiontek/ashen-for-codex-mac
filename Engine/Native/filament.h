#pragma once
// Tapered hair ribbon around a sampled 3D centreline. The eye determines
// width direction only. The centreline remains fixed under camera motion.
namespace ashenFibre {
template<int N, class Path, class Radius>
inline void strand(V eye,V normal,V tone,int material,Path curve,Radius radius,bool unitTangent=false){
 V path[N+1];
 for(int j=0;j<=N;j++)path[j]=curve(j/float(N));
 Vertex prevL,prevR;
 V lastSide=O;
 for(int j=0;j<=N;j++){
  float u=j/float(N);
  V tangent=unit(path[min(N,j+1)]-path[max(0,j-1)]);
  V side=unit(crossv(eye-path[j],tangent));
  if(simd_dot(lastSide,side)<0)side=-side;
  if(simd_length_squared(side)<.95)side=j?lastSide:unit(crossv(normal,tangent));
  lastSide=side;
  V delta=side*radius(u);
  V n=unit(normal-.61f*tangent*simd_dot(normal,tangent));
  Vertex left=point(path[j]-delta,n,tone,material),right=point(path[j]+delta,n,tone,material);
  // A local millimetre basis scales the tangent too. A unit direction
  // gives the same highlight response at any asset scale.
  V world=sc->pose.dir(tangent);
  float slope=simd_dot(unitTangent?unit(world):world,unit(V{.74,.53,1.}));
  left.local=V4{u,slope,-1,1};right.local=V4{u,slope,1,1};
  if(j){tri(prevL,prevR,left);tri(left,prevR,right);}
  prevL=left;prevR=right;
 }
}
inline V localEye(V eye){
 V d=eye-sc->pose.o;
 return V{simd_dot(d,sc->pose.x),simd_dot(d,sc->pose.y),simd_dot(d,sc->pose.z)};
}
}
