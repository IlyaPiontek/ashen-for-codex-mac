// clang++ -std=c++17 -O2 -I Engine/Native Engine/Tests/ambient.cpp -o /tmp/ashen-ambient && /tmp/ashen-ambient
#include "ashen.h"
#include "ambient.h"
#include <cassert>
int main(){
 ambient::Tree scene;
 scene.faces.emplace_back(V{-1,-1,1},V{1,-1,1},V{0,1,1});
 for(int j=0;j<20;j++)scene.faces.emplace_back(X*(2+j),X*(3+j),X*(2+j)+Y);
 scene.partition(0,int(scene.faces.size()));
 assert(scene.hit(O,Z,2.f));
 assert(!scene.hit(O,-Z,2.f));
 assert(!scene.hit(O,Z,.8f));
 assert(!scene.hit(X*.91f,Z,1.3f));
 Scene local;sc=&local;
 rect(O,X*.01f,Y*.01f,white);
 rect(Z,X*2,Y*2,white);
 auto filter=[](int,V p)->float{return p.z>.5?0:.00005;};
 ambient::bake(local.v,2*Z,.5*X,.5*Y,.15f,64,filter);
 assert(local.v.size()>12);
 for(auto &v:local.v){
  assert(v.c.w==0);
  assert(fabsf(v.n.w-(1-v.p.z))<.001);
 }
 vector<Vertex> empty;
 ambient::bake(empty,2*Z,X,Y,.5f,32,filter);
 assert(empty.empty());
 printf("Ray segments, subdivision, diffuse occlusion and light visibility passed.\n");
}
