#pragma once
// Tangent-aligned rings with normal continuity across each control section.
struct Section { V p;float width,depth;};
template<class Sample>
void loft(int slices,int sides,V lateral,Sample sample,V color,int mat,float wrinkles=0){
 Vertex row[40],prev[40];V last=lateral;
 for(int k=0;k<=slices;k++){
 float t=float(k)/slices;
 Section e=sample(t),a=sample(max(0.f,t-.005f)),b=sample(min(1.f,t+.005f));
 V dv=b.p-a.p,axis=unit(dv);
 V v=unit(crossv(axis,last)),u=unit(crossv(v,axis));last=u;
 for(int j=0;j<=sides;j++){
 float q=tau*j/sides,x=cosf(q),y=sinf(q);
 float h=1+wrinkles*(.6*sinf(36*t+3*x+.7f*sinf(q*3))+.29f*sinf(67*t-4*y)+.18*sinf(12*q+t*7));
 V n=unit(u*x/e.width+v*y/e.depth);
 V dr=(b.width-a.width)*x*u+(b.depth-a.depth)*y*v;
 n=unit(n-axis*(simd_dot(dr,n)/max(.00001f,simd_length(dv))+wrinkles*4*cosf(36*t+3*x)));
 row[j]=point(e.p+h*(u*x*e.width+v*y*e.depth),n,color*(.97f+.58f*(h-1)),mat);
 row[j].local=V4{q*.15915494f,t,h,1};
 if(k&&j){tri(prev[j-1],prev[j],row[j]);tri(prev[j-1],row[j],row[j-1]);}
 }
 for(int j=0;j<=sides;j++)prev[j]=row[j];
 }}
void sectionPath(initializer_list<Section> controls,V side,V col,int m,float folds=0,int detail=14){
 auto p=controls.begin();int last=int(controls.size())-1;
 loft(last*3,detail,side,[&](float t){
 float f=t*last;int k=min(int(f),last-1);f-=k;
 Section a=p[max(0,k-1)],b=p[k],c=p[k+1],d=p[min(last,k+2)];
 V t0=(c.p-a.p)*.5,t1=(d.p-b.p)*.5;
 return Section{mixv(b.p,c.p,ease(f))+f*(1-f)*((1-f)*t0-f*t1),b.width+(c.width-b.width)*f,b.depth+(c.depth-b.depth)*f};
 },col,m,folds);}

