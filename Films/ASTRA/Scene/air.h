// Air currents in foundry coordinates. Each seed has a persistent position,
// phase, drift speed and cross section. No per-frame random draws.
void workshopAir(){
 const auto &cam=sc->cam;
 V eye=cam.eye.xyz,side=cam.r.xyz,up=cam.u.xyz,forward=cam.f.xyz;
 float focal=cam.r.w,plane=cam.eye.w;
 auto grain=[&](V p,int id,float size,float gain){
  V d=p-eye;
  float z=simd_dot(forward,d);
  if(z<.065f||p.z<.006f||z>12.f||abs(simd_dot(d,side))*focal>z*.522f||abs(simd_dot(d,up))*focal>z*.31f)return;
  float chip=rnd(id+17),phase=tau*rnd(id+126);
  float twirl=.58f+.42f*sinf(phase+T*(1.37f+1.81f*rnd(id+1)));
  float level=(.24f+.76f*twirl*twirl)*(.21f+.79f*chip*chip);
  float r=size*(.55f+chip*.86f);
  // Project one physical particle and spread its energy over a soft
  // lens footprint. Cap the footprint of motes passing the near plane.
  float sharp=clamp(r*focal/z,.00076f,.00238f);
  float blur=abs(1.f-z/plane)*cam.u.w*focal/z;
  float w=sqrtf(sharp*sharp+.029f*blur*blur);
  float strength=level*gain*ramp(.065,.255,z)*ramp(12,6,z)*ramp(0,.037,p.z);
  strength*=powf(sharp/w,1.52f);
  if(strength<.0017f)return;
  float rad=min(.0098f,w)*z/focal;
  float cool=rnd(id+4);
  V colour=mixv(V{255,201,133},V{164,203,255},cool);
  auto make=[&](float x,float y){
    Vertex a=point(p+rad*(side*x+up*y),-forward,colour,PANE);
    a.local={x,y,-20.f-strength,1.f};return a;
  };
  auto a=make(-1,-1),b=make(1,-1),c=make(1,1),e=make(-1,1);
  tri(a,b,c);tri(a,c,e);
 };
 auto flow=[&](V p,int id,float scale){
  float k=tau*rnd(id+2),g=T*(.54f+.41f*rnd(id+20));
  float pull=sm(17.39,19.94)*(1-sm(20.3,22.72));
  float wake=pulse(p.x,-.14,.91)*pulse(p.y,1.53,.842)*pulse(p.z,1.12,.95);
  p+=scale*V{.127f*sinf(.61f*T+1.83f*p.y+k*.25f)+.048f*sinf(1.63f*g+k),
              .103f*cosf(.683f*T-1.42f*p.x)+.043f*cosf(.93f*g+2.32f*k),
              .081f*sinf(g+k+.575f*p.x)+.023f*sinf(2.39f*g+k)};
  p+=scale*wake*V{.166f*pull,.293f*pull,.087f*sinf(3.21f*T+k)*pull};
  return p;
 };
 // The coarser fragments share the same 3D volume in every camera.
 for(int i=1;i<=16700;i++){
  int id=i*137;
  V p={14.9f*rnd(id)-7.45f,11.28f*rnd(id+54)-5.64f,4.78f*rnd(id+49)};
  p.x+=.23f*sinf(.181f*T+1.27f*p.y);
  p.z=fmodf(p.z+4.78f-T*(.004f+.014f*rnd(id+5)),4.78f);
  V d=p-eye;
  float z=simd_dot(d,forward);
  if(z<-.57f||z>12.55f||abs(simd_dot(d,side))>z*.54f/focal+.91f||abs(simd_dot(d,up))>z*.32f/focal+.78f)continue;
  grain(flow(p,id,1),id,.00567f,.837f);
 }
 // Very fine, slow fibres visible in macro focus. Populate only cells
 // near the subject. Seed and position are independent of the lens.
 if(plane<3.7f){
  int ix=floorf(eye.x),iy=floorf(eye.y),iz=floorf(eye.z);
  for(int x=ix-2;x<=ix+2;x++)for(int y=iy-2;y<=iy+2;y++)for(int h=max(0,iz-2);h<=iz+2;h++){
   V cell={float(x),float(y),float(h)};
   if(length3(cell+V{.5,.5,.5}-eye)>2.17f)continue;
   for(int l=0;l<620;l++){
    int id=3000000+(((x+24)*48+y+24)*13+h)*3100+4*l;
    V p=cell+V{rnd(id),rnd(id+1),rnd(id+3)};
    if(length3(p-eye)>1.29f)continue;
    p=flow(p,id,.47);
    grain(p,id,.00116f,.67f*ramp(1.17,.71,length3(p-eye)));
   }
  }
 }
 // Grains spring off the concrete and running board then resettle.
 auto puff=[&](V centre,float hit,float scale,int seed){
  float age=T-hit;if(age<0||age>1.8)return;
  for(int i=0;i<96;i++){
   int id=seed+123*i;
   float a=tau*rnd(id+131),time=age-.1f*rnd(id+10);
   float lift=ramp(0,.133,time)*ramp(1.65,.21,time);
   float track=.025f+.083f*rnd(id+201)+(.225f+.17f*rnd(id+19))*(1-expf(-time*1.6f));
   V p=centre+scale*V{track*cosf(a)+.11f*time,track*sinf(a),(.072f+.281f*rnd(id+3))*(1-expf(-time*2.7f))-.074f*time};
   grain(p,id,.00183f,.466f*lift);
  }
 };
 puff(V{-.45,1.53,.012},13.225,1,87108);
 puff(V{-.27,1.39,.012},14.14,1,705780);
 puff(V{-.054,.934,.45},21.506,.745,945120);
}

