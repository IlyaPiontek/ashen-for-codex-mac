#pragma once
#include "live.h"
// Optional static lighting path. HUD and display remain at drawable size.
// Call invalidate when the static mesh or light direction changes.
struct RetinaLive:Live{
 Mesh glass{};
 void initGlass(){glass.init();glass.count=0;}
 struct Batch {int first,count; V center,halfSize;};
 vector<Batch> batches;
 void uploadStatic(Scene& scene){
 batches.clear();invalidate();
 // Preserve draw order. Consecutive triangles in authored meshes are usually adjacent.
 int total=int(scene.v.size());
 for(int i=0;i<total;i+=3072){
 int count=min(3072,total-i);
 V low=scene.v[i].p.xyz,high=low;
 for(int k=i+1;k<i+count;k++){
 V xyz=scene.v[k].p.xyz;
 low=simd_min(low,xyz);high=simd_max(high,xyz);}
 batches.push_back({i,count,(low+high)*.5f,(high-low)*.5f});}
 base.upload(scene,true);
 }
 void visible(V eye,V fw,V rt,float lens){
 if(batches.empty()){base.draw();return;}
 glBindVertexArray(base.vao);
 V up=crossv(rt,fw)*(float(w)/h)*lens;
 V planes[]={fw,fw+rt*lens,fw-rt*lens,fw+up,fw-up};
 int start=0,count=0;
 for(auto& b:batches){
 bool inside=true;
 for(V normal:planes)if(simd_dot(b.center-eye,normal)+simd_dot(b.halfSize,simd_abs(normal))<-.001f){inside=false;break;}
 if(inside){if(!count)start=b.first;count+=b.count;}
 else if(count){glDrawArrays(GL_TRIANGLES,start,count);count=0;}
 }
 if(count)glDrawArrays(GL_TRIANGLES,start,count);
 }
 bool valid=false;
 V previousSun=O;
 void invalidate(){valid=false;}
 void paint(V e,V r,V fw,float lens,V sun,float scale){
 int x=max(1,int(roundf(scale*w))),y=max(1,int(roundf(scale*h)));
 if(frame.w!=x||frame.h!=y)frame.resize(x,y);
 glEnable(GL_DEPTH_TEST);
 if(!valid||simd_length(previousSun-sun)>.0001){
 shadow.bind();glClear(GL_DEPTH_BUFFER_BIT);use(depthOnly);i("pass",1);vec("sun",sun);base.draw();valid=true;previousSun=sun;}
 frame.bind();glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);use(world);
 glUniform2f(loc("size"),x,y);
 vec("sun",sun);vec("eye",e);vec("fw",fw);vec("rt",r);vec("up",crossv(r,fw));
 f("lens",lens);f("aspect",float(w)/h);i("pass",0);
 bind("depthMap",0,shadow.depth);bind("grain",2,grain);
 visible(e,fw,r,lens);moving.draw();if(arms.count)arms.draw();
 if(glass.count){
 glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 glDepthMask(GL_FALSE);glass.draw();glDepthMask(GL_TRUE);glDisable(GL_BLEND);}
 glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,w,h);glDisable(GL_DEPTH_TEST);
 use(post);bind("frame",0,frame.color);bind("depthTex",1,frame.depth);bind("ui",2,hud);
 glDrawArrays(GL_TRIANGLES,0,3);
 }
};
