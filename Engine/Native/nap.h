#pragma once
namespace ashenFibre {
// A sparse sample of the guide mass splatted to a light-space field.
// The same trilinear kernel gathers a soft estimate of the overlying hair.
struct Nap {
 static constexpr int A=72,B=96,C=80;
 vector<float> field;
 V center;
 float scale;
 Nap(V origin,float cell):field(A*B*C,0.f),center(origin),scale(1.f/cell){}
 template<bool write>float tap(V p,float amount){
  V q=(p-center)*scale+V{A/2,B/2,C/2};
  if(q.x<0||q.y<0||q.z<0||q.x>=A-1||q.y>=B-1||q.z>=C-1)return 0;
  int i=int(q.x),j=int(q.y),k=int(q.z);
  float x=q.x-i,y=q.y-j,z=q.z-k,result=0;
  for(int a=0;a<2;a++)for(int b=0;b<2;b++)for(int c=0;c<2;c++){
   float w=(a?x:1-x)*(b?y:1-y)*(c?z:1-z);
   auto &v=field[((k+c)*B+j+b)*A+i+a];
   if constexpr(write)v+=amount*w;
   else result+=v*w;
  }
  return result;
 }
 void add(V p,float amount){tap<true>(p,amount);}
 float cover(V p,V key){
  return .50f*tap<false>(p+key*.006f,0)+.32f*tap<false>(p+key*.014f,0)+
         .18f*tap<false>(p+key*.026f,0);
 }
};
}
