#pragma once
// A parametric patch. Positions are in local space, with optional periodic
// seams. Central differences include cloth and expression displacements.
namespace ashenSurface {
template<class Surface,class Paint>
inline void patch(int rows,int columns,bool wrap,Surface pos,Paint shade){
 const int n=columns+1;
 vector<V> p((rows+1)*n);
 auto pointAt=[&](int i,int j)->V&{
  if(wrap){if(j<0)j+=columns;if(j>columns)j-=columns;}
  return p[clamp(i,0,rows)*n+clamp(j,0,columns)];
 };
 for(int i=0;i<=rows;i++)for(int j=0;j<=columns;j++)
  pointAt(i,j)=pos(float(i)/rows,float(j)/columns);
 vector<Vertex> strip(n*2);
 for(int i=0;i<=rows;i++){
  auto a=strip.data()+n*(i&1),b=strip.data()+n*(1-(i&1));
  for(int j=0;j<=columns;j++){
   V du=pointAt(i+1,j)-pointAt(i-1,j),dv=pointAt(i,j+1)-pointAt(i,j-1);
   V nrm=unit(crossv(dv,du));
   if(simd_length_squared(nrm)<.8f)nrm=Z;
   a[j]=shade(pointAt(i,j),nrm,float(i)/rows,float(j)/columns);
   if(i&&j){tri(b[j-1],b[j],a[j]);tri(b[j-1],a[j],a[j-1]);}
  }
 }
}
}
