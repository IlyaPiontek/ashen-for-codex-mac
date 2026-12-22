#pragma once
// Second-order travel in SI units. The vehicle integrator calls this at <=10 ms.
struct Travel {
 float x=0,v=0;
 void advance(float target,float hz,float damping,float dt){
 float w=tau*hz;
 v+=dt*(w*w*(target-x)-2*damping*w*v);
 x+=dt*v;
 }
};
struct Ride{
 Travel bounce,pitch,roll,headX,headY,headZ,lashX,lashY,mast;
 float brakeLine=0,power=0,lat=0,acc=0,rpm=760,impact=0,hyd=0,shift=0;
 int gear=1;
 void solve(float h,bool truck,float cargo,float level,float ax,float ay,float front,float rear,float right,float left,float shock){
 float full=cargo/(truck?24380.f:680.f);
 float hz=truck?1.64f-.43f*full:3.55f-.39f*full;
 float base=truck?6.8f:1.74f;
 float height=truck?1+.38f*full:1+.45f*full*level;
 acc+=(ax-acc)*min(1.f,h*16);lat+=(ay-lat)*min(1.f,h*13);
 float sag=(truck?.085f:.019f)*full;
 bounce.advance((front+rear)*.5f-sag,hz,.43f,h);
 pitch.advance((rear-front)/base-acc*(truck?.0047f:.0069f)*height+full*(truck?-.003f:.009f),hz*1.14f,.46f,h);
 roll.advance((right-left)/(truck?2.1f:1.3f)-lat*(truck?.011f:.008f)*height,hz*.93f,.54f,h);
 float limit=truck?.029f:.054f;
 pitch.x=clamp(pitch.x,-limit,limit);roll.x=clamp(roll.x,-.094f,.094f);
 headX.advance(.012f*lat,2.1f,.68f,h);
 headY.advance(.013f*acc,1.98f,.58f,h);
 headZ.advance(.75f*bounce.x+.002f*acc,2.25f,.53f,h);
 lashX.advance(full*lat*(truck?.004f:.008f),truck?3.5f:2.4f,.42f,h);
 lashY.advance(full*acc*(truck?.0036f:.006f),truck?3.42f:2.53f,.41f,h);
 mast.advance(acc*(.003f+.0022f*full)*level,2.8f,.34f,h);
 impact=max(shock,impact*expf(-h*12));
 }
};
struct BodyFrame {
 Place pivot,bank,dive,back;
 BodyFrame(const Ride& r,float z):pivot(Z*(z+r.bounce.x)),bank(O,Y,r.roll.x),dive(O,X,r.pitch.x),back(-Z*z){}
};
