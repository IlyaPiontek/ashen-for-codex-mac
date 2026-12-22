#pragma once
// Closed circumferential grid, open at both hems. Metres, equal particle
// masses. Solve in the moving last frame, keeping elastic velocity relative
// to the support so rigid translation does not excite wrinkles.
namespace hide_shell {
struct Shell {
 struct Edge {int a,b;float rest,alpha,lambda;};
 struct Hinge {int a,b,c;V rest;float k;};
 int cols,rows,count;
 vector<Edge> edges;
 vector<Hinge> hinges;
 vector<V> x,base,norm,offset,velocity;
 vector<float> mobility;
 Shell(int w,int h):cols(w),rows(h),count(w*(h+1)),x(count),base(count),norm(count),offset(count,O),velocity(count,O),mobility(count){}
 int id(int i,int j)const{return clamp(i,0,rows)*cols+(j+cols)%cols;}
 void bind(const vector<V>& rest){
  auto edge=[&](int a,int b,float compliance){
   float d=simd_length(rest[a]-rest[b]);
   if(d>1e-6f)edges.push_back({a,b,d,compliance,0});
  };
  auto hinge=[&](int a,int b,int c,float k){
   hinges.push_back({a,b,c,rest[a]+rest[c]-2.f*rest[b],k});
  };
  for(int i=0;i<=rows;i++)for(int j=0;j<cols;j++){
   int a=id(i,j);
   edge(a,id(i,j+1),.027f);
   hinge(id(i,j-1),a,id(i,j+1),.041f);
   if(i>0&&i<rows)hinge(id(i-1,j),a,id(i+1,j),.056f);
   if(i==rows)continue;
   edge(a,id(i+1,j),.046f);
   for(int s:{-1,1})edge(a,id(i+1,j+s),.48f);
  }
 }
 void advance(float dt,float pitch){
  float damping=expf(-105.f*dt);
  for(int i=0;i<count;i++){
   x[i]=base[i]+(offset[i]+velocity[i]*(dt*damping)-Z*(9.81f*dt*dt))*mobility[i];
  }
  for(auto &e:edges)e.lambda=0;
  for(int pass=0;pass<6;pass++){
   // XPBD membrane constraints. Compliance is mass / (stiffness * dt^2)
   // at the fixed integration rate. Reverse sweeps avoid a directional bias.
   for(int k=0;k<int(edges.size());k++){
    Edge &e=edges[pass%2?edges.size()-1-k:k];
    V d=x[e.a]-x[e.b];float len=max(1e-8f,simd_length(d));
    float l=(e.rest-len-e.alpha*e.lambda)/(mobility[e.a]+mobility[e.b]+e.alpha);
    e.lambda+=l;d*=l/len;
    x[e.a]+=mobility[e.a]*d;x[e.b]-=mobility[e.b]*d;
   }
   for(auto &h:hinges){
    V delta=(x[h.a]+x[h.c]-2.f*x[h.b]-rot(h.rest,X,pitch))*h.k;
    x[h.a]-=mobility[h.a]*delta;x[h.c]-=mobility[h.c]*delta;
    x[h.b]+=2.f*mobility[h.b]*delta;
   }
   for(int i=0;i<count;i++){
    V d=x[i]-base[i],n=norm[i];
    float height=simd_dot(d,n);
    // Lining contact, tangential drag, elastic return to the formed last.
    V slip=d-n*height;
    x[i]=base[i]+slip*(height<-.00075f?.89f:.978f)+n*max(-.00095f,height*.965f);
   }
  }
  for(int i=0;i<count;i++){
   V d=x[i]-base[i];
   velocity[i]=(d-offset[i])/dt;offset[i]=d;
  }
 }
};
}
