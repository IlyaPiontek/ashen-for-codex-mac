#include "ashen.h"
#include <scene.h>
static_assert(sizeof(Vertex)==64 && sizeof(Camera)==18*16,"GPU layout changed");

extern "C" int build(int shot,int start,int end,int frame,float offset,Camera *cam, Vertex **data,int *opaque,int mode){
 static Scene s;
 static vector<Vertex> glass;
 sc=&s;s.v.clear();s.pose=Pose{};s.cam={};
 // Match the source renderer's single-precision timing, including subframe grain.
 constexpr float fps=ASHEN_FPS;
 S=shot;T=(frame+offset)/fps;dur=(end-start)/fps;
#ifdef ASHEN_LOCAL_CLOCK
 // Subtract the integral shot origin before converting to seconds. Keep T
 // unchanged for film-wide cues, grain and frame-number predicates.
 t=clamp(float((double(frame-start)+offset)/fps),0.f,dur);
#else
 t=clamp(T-start/fps,0.f,dur);
#endif
 u=t/dur;
 cameraDrift=0;fineBevels=false;shake=0;
 s.cam.info={float(S),t,u,T};s.cam.extra={1,0,0,0};
 compose(mode);
 glass.clear();int k=s.v.size();
 for(int i=0;i<k;i+=3)if(s.v[i].p.w==GLAZING){
 glass.insert(glass.end(),s.v.data()+i,s.v.data()+i+3);k-=3;copy_n(s.v.data()+k,3,s.v.data()+i);i-=3;}
 *opaque=k;s.v.resize(k);s.v.insert(s.v.end(),glass.begin(),glass.end());
 *cam=s.cam;*data=s.v.data();return s.v.size();
}
