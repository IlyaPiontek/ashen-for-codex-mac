#include "anatomy.h"
// Smooth extension limit. The knee maintains a trace of flexion even
// when the boot is a little farther away than the two bone lengths.
V limbJoint(V root,V end,V bend,float a,float b){
 V axis=unit(end-root);
 float l=max(.033f,length3(end-root)),q=clamp(.5f*(l+(a*a-b*b)/l),.06f,l-.011f);
 V lift=bend-axis*simd_dot(axis,bend);
 float g=a*a-q*q;
 float softness=a*.027f;
 float height=sqrtf(.00012f+.5f*(g+sqrtf(g*g+softness*softness)));
 return root+axis*q+height*lift/sqrtf(simd_length_squared(lift)+.018f);
}
// Place cloth sections tangential to a circular arc through a flexed
// joint. The inner crease can compress without pinching the outer seam.
struct JointArc{
 V mid,along,across; float angle,radius;
 JointArc(V a,V k,V b,float limit){
  V in=unit(k-a),out=unit(b-k);
  along=unit(in+out);across=unit(out-in);
  angle=max(.0001f,acosf(clamp(simd_dot(in,out),-1.f,1.f))*.5f);
  float inset=min(limit,min(length3(k-a),length3(b-k))*.535f);
  radius=inset/tanf(angle);
  mid=k+across*(inset*tanf(.5f*angle));
 }
 V at(float t)const{
   float a=t*angle;
   return mid+along*(radius*sinf(a))+across*(2.f*radius*sinf(.5f*a)*sinf(.5f*a));
 }
};
#include "shoes.h"
void overcoat(V hips,float yaw,float leanF,float twist,float turn){
 Place heading(hips,Z,yaw);Place hunch(O,Y,leanF);Place twistBody(O,Z,twist);
 V canvas={34,37,39};
 ball(V{0,0,-.003},V{.141,.186,.101},selvedge,WOVEN,36,.779);
 fit({{{.002,0,-.155f+.104f*sm(21.3,22.58)},.144,.202},{{.001,0,-.162f+.102f*sm(21.3,22.58)},.156,.212},{{.001,0,-.136f+.098f*sm(21.3,22.58)},.159,.214},{{-.004,0,.014},.153,.208},{{0,0,.164},.135,.173},{{.005,0,.251},.147,.188},{{.002,0,.349},.134,.208},{{.002,0,.407},.127,.211},{{-.002,0,.449},.114,.187},{{-.003,0,.476},.096,.152},{{0,0,.494},.092,.106}},X,canvas,WOVEN,3,7);
 cable(V{.143,0,-.081},V{.119,0,.202},V{.188,0,.301},V{.074,0,.482},.003,gun,BLACKSTEEL);
 for(float s:{-1.f,1.f}){
  cable(V{-.059,.204f*s,.371},V{-.167,.13f*s,.363},V{-.122,.084f*s,.352},V{-.126,.0,.362},.002,jet,WOVEN);
  cable(V{-.12,.0,.092},V{-.132,.022f*s,.226},V{-.177,.049f*s,.348},V{-.077,.121f*s,.449},.0016,ash,WOVEN);
  box(V{.119,.09f*s,.296},V{.018,.116,.113},wool,WOVEN,.008);
  rail(V{.127,.034f*s,.339},V{.127,.146f*s,.339},.027,.007,selvedge,WOVEN);
 }
 fit({{Z*.441,.104,.116},{Z*.491,.102,.107},{Z*.531,.097,.099},{Z*.552,.103,.101}},Y,jet,WOVEN,3,7);
 Place head(V{.035,0,.625},Z,turn);Place focusHead(O,Y,.162f-.38f*leanF+.036f*cosf(T*2.35)+.12f*pulse(T,12,.98)+.078f*pulse(T,20.44,.63));
 V tone={89,54,38};
 fit({{V{.052,0,-.119},.036,.042},{V{.035,0,-.099},.067,.065},{{.009,0,-.046},.076,.09},{{.0,0,.004},.079,.096},{{-.005,0,.06},.08,.099},{{-.013,0,.112},.055,.064}},Y,tone,WAX);
 // Looking down along the sill under the brim. No painted face.
 fit({{{.048,0,-.119},.042,.044},{{.046,0,-.091},.072,.062},{{.04,0,-.065},.072,.071},{{.036,0,-.045},.074,.065}},Y,V{31,26,22},WOVEN,2);
 ball(V{.099,0,-.018},V{.019,.016,.029},tone,WAX,18,.886);
 for(float s:{-1.f,1.f}){
  ball(V{-.012,.079f*s,-.021},V{.014,.011,.029},tone,WAX,16);
  ball(V{.086,.034f*s,.003},V{.009,.021,.005},jet,WAX,16);
 }
 fit({{{-.021,0,-.097},.061,.055},{{-.031,0,-.056},.075,.076},{{-.038,0,.022},.078,.076}},Y,V{25,20,19},WOVEN,3);
 fit({{{-.014,0,.009},.087,.102},{{-.014,0,.049},.093,.106},{{-.021,0,.095},.077,.091},{{-.023,0,.123},.046,.056},{{-.026,0,.132},.001,.001}},Y,jet,WOVEN,0,2);
 ball(V{.109,0,.018},V{.072,.084,.006},jet,WOVEN,32,.77);
}
void fist(V c,V dir){
 V side=unit(crossv(dir,X));if(length3(side)<.01)side=Y;
 V toward=unit(crossv(dir,side));
 V thumb=c+side*.029+dir*.012;
 cable(thumb,thumb+side*.024+dir*.037,thumb+side*.012+dir*.061-toward*.022,thumb-side*.001+dir*.069-toward*.036,.013,kid,STRAP,11);
 fit({{c-dir*.047,.03,.027},{c,.037,.026},{c+dir*.043,.042,.024},{c+dir*.056,.037,.019}},side,kid,STRAP,4,1);
 for(int j=0;j<4;j++){
  float f=(j-1.5f)*.018f;
  V a=c+side*f+dir*.04;
  cable(a,a+dir*.046,a+dir*(.083-.008*abs(j-1))-toward*.014,a+dir*(.062-.006*abs(j-1))-toward*.03,.0099,kid,STRAP,9);
 }
}
void reachArm(V a,V elbow,V b,float s,bool hand=true){
 // A single sleeve from its inset cap down to the cuff. Shoulder
 // rounding follows the humerus, never an open tube at a fixed height.
 V down=unit(elbow-a),fore=unit(b-elbow);
 V end=b-fore*.023f;
 JointArc arc(a,elbow,end,.126f);
 V seam=mixv(Y,X,.21f);
 V bias=-down;
 fit({{a+bias*.076,.003,.003},{a+bias*.066,.041,.045},
      {a+bias*.045,.062,.069},{a+bias*.025,.074,.079},{a,.081,.084},
      {mixv(a,arc.at(-1),.37),.078,.077},{mixv(a,arc.at(-1),.74),.071,.072},
      {arc.at(-1),.068,.068},{arc.at(-.5),.065,.066},{arc.at(0),.064,.066},
      {arc.at(.5),.066,.066},{arc.at(1),.069,.066},
      {mixv(arc.at(1),end,.36),.065,.064},
      {mixv(arc.at(1),end,.72),.058,.061},{end,.049,.051}},
      seam,wool,WOVEN,5,4,1.71*s);
 V dir=unit(b-elbow);disc(b-dir*.016,dir,.049,.032,selvedge,WOVEN,42);
 for(int l=0;l<=10;l++)ring(b-dir*(.003f*l),dir,.0495f+.0025f*sinf(.319f*l),.00169,l%2?wool:selvedge,WOVEN,42,6);
 ring(b,dir,.048,.002,ash,WOVEN,28,5);
 if(hand)fist(b+dir*.012,unit(dir+V{.045,0,-.441}));
}
#include "wheelgrip.h"
// Resolve the glove against the actual rounded cross section of the pull.
// Work in the door frame so the contact patch follows the hinge and chassis.
void conformGrip(size_t start){
 for(size_t i=start;i<sc->v.size();i++){
   auto &v=sc->v[i];V p=rot(v.p.xyz-Z*slump(),X,-lean());
   V q=rot(p-hinge,Z,swing())+hinge-insidePoint();
   const V inner={.166,.0025,.004};
   V corner=simd_max(-inner,simd_min(q,inner));
   V normal=q-corner;
   float gap=length3(normal)-.017f;
   if(gap>.0019f)continue;
   normal=rot(rot(unit(normal),Z,-swing()),X,lean());
   float response=.0019f-gap;
   float push=gap<-.001f?.00045f-gap:(response*response)/.0058f;
   v.p.xyz+=normal*push;
   float weight=.85f*ramp(.0019f,-.001f,gap);
   v.n.xyz=unit(mixv(v.n.xyz,normal*(simd_dot(v.n.xyz,normal)<0?-1.f:1.f),weight));
 }
}
// Sample the body separately from the contact constraints. The filtered
// body can trail an effort without dragging the hand off the handle.
struct Performance{
 V hip=O,knees[2]={},elbows[2]={},wrists[2]={},shoulders[2]={};
 ShoePose shoes[2]={};
 float yaw=0,tilt=0,twist=0,roll=0,gaze=0,pull=0;
 void sample(){
 bool walk=S==1||S==4||S==5;
 bool side=S==1;
 float step=side?clamp((T-1.19f)/.551f,0.f,5.f):clamp((T-9.77f)/.882f,0.f,5.f);
 V feet[2];float ankle[2]={},footYaw[2]={},bank[2]={};
 if(walk){
  float length=side?.489f:.704f;
  V origin=side?V{-6.956,2.685,0}:V{-3.218,1.427,0};
  float ending=ramp(4.09,5,step);
  for(int i=0;i<2;i++){
   float offset=0,z=0;
   for(int j=i;j<5;j+=2){
    float f=clamp(step-j,0.f,1.f),q=f*f*f*(10+f*(-15+6*f));
    float swing=sinf(filmPi*f);swing*=swing*(1.412f-.412f*swing);
    offset+=q*length*(j==0||j==4?1:2);
    z+=swing*(.057f+.041f*sinf(f*filmPi+.84f));
    ankle[i]+=.31f*pulse(f,.27,.198)*swing-.171f*pulse(f,.811,.123)*swing;
   }
   float orient=(side?1.f:-1.f)*ending;
   feet[i]=origin+V{offset+.124f*(i?1:-1)*ending,(i?.101f:-.101f)*(1-.421f*ending),z};
   footYaw[i]=orient*1.207f+(i?.079f:-.079f);
   if(i&&!side){
    // Put the leading boot in place before landing. The last few
    // degrees of rotation pivot on a fixed patch under the heel.
    float turn=ramp(3.21,3.985,step);
    footYaw[i]=.079f-.53f*turn-.677f*ending;
    V pivot=-X*.061;
    V plant=rot(pivot,Z,-1.128f)-rot(pivot,Z,footYaw[i]);
    feet[i]=origin+V{offset+.124f*turn,.101f*(1.f-.421f*turn),z}+plant*turn;
   }
  }
  // Integral of an eased velocity: the pelvis starts to advance as
  // the first foot unloads, then brakes over the whole final step.
  auto run=[](float v){float q=sat(v);return q*q*q*(1.f-.5f*q)+max(0.f,v-1.f);};
  float active=ramp(0,.69,step)*ramp(5,4.35,step);
  hip=origin+X*(length*(run(step)-run(step-4.f)))+Y*(.037f*cosf(step*filmPi-.21f)*active);
  roll=.037f*active*cosf(step*filmPi-.56f);
  hip.z=.971f+active*(.006f-.0145f*cosf(tau*step-.39f));
  if(!side)hip+=V{-.014f,.009f,-.011f}*pulse(T,14.265,.218);
  if(side){float toward=sm(3.43,4.9);hip.y+=.383f*toward;feet[0].y+=.426f*sm(3.41,4.11);feet[1].y+=.448f*sm(4.09,4.8);feet[0].z+=.089f*pulse(T,3.825,.184);feet[1].z+=.068f*pulse(T,4.422,.144);}
  yaw=(side?1.f:-1.f)*ending*1.346f+.073f*active*cosf(step*filmPi-.37f);
  twist=-.193f*active*cosf(step*filmPi-.23f);
  gaze=.162*sinf(step*.712)-.29f*(!side)-.48f*twist-.14f*ending;
  tilt=.04f+.018f*active*sinf(step*tau-.43f)+.031f*pulse(step,.72,.48);
 }else{
   float clear=sm(17.063,19.253),board=sm(20.13,21.93),fold=sm(21.964,23.21),sit=sm(22.984,23.409),turn=sm(21.45,23.95);
   hip=mixv(V{-.361,1.442,.982},V{.151,2.368,.963},clear);
   hip=mixv(hip,V{-.135,1.845,.949},sm(19.45,20.659));
   hip=mixv(hip,V{-.404,1.235,1.057},sm(20.64,21.93));
   hip=mixv(hip,V{-.206,.455,1.025},fold);
   hip=mixv(hip,V{-.22,.428,.895},sit);
   yaw=-1.372f+.758f*clear+.614f*turn-.566f*pulse(T,21.81,.268f);
   tilt=.089f+.089f*pulse(T,17.92,.427)+.067f*pulse(T,20.36,.41)+.338f*pulse(T,22.31,.603)-.111f*sit;
   if(T>22.f)tilt+=.127*pulse(T,25.86,.642);
   gaze=.071f-.255f*sm(19.45,21.67)+.219f*turn;
   twist=.155f*pulse(T,19.64,.525)-.144f*pulse(T,17.93,.41);
   // Shift the load over the supporting boot on the two backsteps.
   hip+=rot(Y,Z,yaw)*(.034f*pulse(T,17.92,.31)-.036f*pulse(T,18.79,.32)+.031f*pulse(T,20.18,.34));
   roll=.061f*pulse(T,18.21,.437)-.049f*pulse(T,19.04,.398)+.037f*pulse(T,20.38,.323)-.062f*pulse(T,22.64,.52);
   gaze+=.136f*pulse(T,18.39,.54)-.163f*pulse(T,20.17,.64);
   hip.z-=.051f*pulse(T,18.16,.35)+.035f*pulse(T,20.22,.328);
   for(int i=0;i<2;i++){
    float s=i?1:-1;
    float back=sm(17.107+(1-i)*.837,18.241+(1-i)*.807);
    float head=sm(19.301+i*.589,20.474+i*.663);
    V p={-.379f+s*.114f,1.423f+.051f*s,0};
    p+=V{.444f-.06f*s,.887f+.067f*s,0}*back+V{-.332f+.025f*s,-.682f-.04f*s,0}*head;
    p.y+=.152f*(1.f-back)-.129f*back*(1.f-head);
    p+=Z*.079*(sinf(filmPi*back)+sinf(filmPi*head));
    footYaw[i]=-.94f+.292f*back+.65f*board;
    if(i){
      float a=sm(20.663,21.573),in=sm(23.623,24.644);
      p=mixv(p,V{-.124,.91,.44625},a)+V{.096f,0,.184f}*sinf(filmPi*a);
      p.x+=.276f*sm(23.623,24.32);
      p.z+=.08375f*sm(23.623,24.23)+.061f*sinf(filmPi*in);
      p.y-=.368f*sm(23.865,24.644);
      ankle[i]=.204f*sinf(filmPi*a);
    }else{
      float a=sm(21.585,22.79);
      p.x=mixv(p,V{.146,.279,.53},sm(21.798,22.407)).x;
      p.y=p.y+(.279f-p.y)*sm(21.74,22.79);
      p.z=p.z+(.53f-p.z)*sm(21.58,22.14)+.149f*sinf(filmPi*a);
    }
    bank[i]=lean();p=rot(p,X,bank[i])+Z*slump();
    feet[i]=p;
   }
 }
 pull=sm(24.68,25.86)*(1-sm(26.234,27.78));
 hip+=V{.047,.051,0}*pull;
 if(T>22.91)hip+=Z*slump();
 roll-=.29f*pull;
 tilt+=.0045f*sinf(T*2.39f+.65f);
 twist+=.119f*pull;
 gaze+=.239f*pull;
 for(int i=0;i<2;i++){
  float s=i?1:-1;
  V root=hip+rot(Y*.099*s,Z,yaw);
  ShoePose shoe{feet[i],footYaw[i],ankle[i],bank[i]};
  V anklePos=shoe.pt(V{-.004,0,.157});
  float stand=1-sm(20.633,22.78);
  V bend=rot(V{1,.087f*s,.05},Z,yaw);
  V knee=limbJoint(root,anklePos,mixv(bend,V{.76f,.032f*s,1.16f},walk?0:sm(21.54,22.89)),.433,.413);
  if(!walk){
    // Centre of the knee follows the foot across the sill without rotating into the other leg.
    float f=sm(22.173,23.03);
    V seated=V{.134f+.026f*i,.419f+.119f*s,.91f};
    if(i){float a=sm(23.623,24.644);seated+=V{-.152,.274,-.016}*(1-a)+V{.035,.037,.056}*sinf(filmPi*a);}
    knee=mixv(knee,rot(seated,X,lean())+Z*slump(),f);
    if(i)knee+=V{-.186,-.094,0}*pulse(T,22.223,.23);
    else knee+=V{.08,.245,-.027}*pulse(T,22.042,.171);
  }
  V align=mixv(root,anklePos,.505f);
  if(!walk||side)knee=mixv(knee,align+bend*(.028f+.041f*sinf(filmPi*sm(17.503+i*.716,18.43+i*.713))),stand*(T>17?.543f:.858f));

  shoes[i]=shoe;
  knees[i]=knee;
  // Match the exact hierarchy of the coat, including the clavicle's
  // rotation, then add a small amount of delayed shoulder travel.
  float beat=step*filmPi;
  float amplitude=ramp(0,.5,step)*ramp(5,4.15,step);
  float load=walk?s*amplitude*cosf(beat-.55f):s*(pulse(T,18.115,.46)-pulse(T,19.81,.57));
  V anchor={.003f+.012f*load,.191f*s,.387f+.009f*load};
  V shoulder=hip+rot(rot(rot(rot(anchor,Z,twist),Y,tilt),Z,yaw),X,roll);
  V reach,guide;
  if(walk){
   float carry=s*amplitude*cosf(beat-.42f);
   float trail=amplitude*sinf(beat-.73f);
   reach=shoulder+rot(V{.041f+.162f*carry,.041f*s+.011f*trail,-.557f+.028f*carry*carry+.012f*carry},Z,yaw);
   guide=rot(V{-.83f,.245f*s,-.62f},Z,yaw);
   if(side&&i)reach=mixv(reach,V{-5.044,3.353,1.287},.72*sm(4.11,4.98));
  }else{
   V target=drivingWrist(s);
   float board=sm(20.64,23.009);
   V hang=shoulder+rot(V{.081f+.095f*s*sinf(3.43f*T-.41f),.058f*s,-.541f+.017f*sinf(5.83f*T-.3f)},Z,yaw);
   // A lifted wrist describes a shallow arc as it clears the sill.
   reach=mixv(hang,target,board)+rot(V{.043f,.055f*s,.087f},Z,yaw)*sinf(filmPi*board);
   V freePole=rot(V{-.84f,.31f*s,-.681f},Z,yaw);
   guide=mixv(freePole,V{-.29f,.442f*s,-1.f},sm(20.64,22.81));
   if(!i){
    if(T<20.81){
     float drop=sm(19.756,20.81);
     V w=atDoor(gripPoint())+rot(V{-.012,.116,.051},Z,-swing());
     reach=mixv(w,reach,drop)+V{-.049,.095,.032}*sinf(filmPi*drop);
     guide=mixv(V{-.843,.216,-.813},guide,sm(19.51,20.73));
    }
    if(T>27.78){
    float lower=sm(27.78,29.52);
    V resting=V{-.136,.248,1.023}+V{.009,-.018,.006}*sm(29.48,30.46);
    V w=mixv(target,resting,lower)+V{-.036,-.024,.012}*sinf(filmPi*lower);

     reach=w;
     guide=mixv(guide,V{-.81,-.65,-.35},lower);
    }
   }else if(T>24.61&&T<28.42){
     V inside=rot(atDoor(insidePoint()),X,lean())+Z*slump();
     V toRail=inside+rot(rot(V{.003,-.109,.042},Z,-swing()),X,lean());
     V guide1=inside+rot(rot(V{-.135,-.392,.083},Z,-swing()),X,lean());
     V guide2=inside+rot(rot(V{-.069,-.143,.127},Z,-swing()),X,lean());
     float a=sm(24.61,25.79),release=sm(27.27,28.42);
     reach=curve(target,guide1,guide2,toRail,a);
     reach=mixv(reach,target,release)+V{-.028f,-.044f,.054f}*sinf(filmPi*release);
     guide=mixv(guide,V{-.727f,.11f,-1.34f},sm(24.61,25.27)*(1-release));
   }
  }
  // A reaching hand may lag the wheel while the body comes close
  // enough to grip. Never stretch a straight elbow beyond its limit.
  if(!walk&&T>20.7f&&T<22.98f){
    V delta=reach-shoulder;float x=length3(delta)-.582f;
    float excess=.5f*(x+sqrtf(x*x+.00039f));
    reach-=unit(delta)*excess*sm(20.7,21.13)*(1-sm(22.62,22.98));
  }
  V elbow=limbJoint(shoulder,reach,guide,.307,.292);
  shoulders[i]=shoulder;wrists[i]=reach;elbows[i]=elbow;
 }
 }
 void add(const Performance &p,float w){
  hip+=w*p.hip;
  yaw+=w*p.yaw;tilt+=w*p.tilt;roll+=w*p.roll;twist+=w*p.twist;gaze+=w*p.gaze;
  for(int j=0;j<2;j++){
    knees[j]+=p.knees[j]*w;
    shoulders[j]+=p.shoulders[j]*w;
    elbows[j]+=p.elbows[j]*w;
    wrists[j]+=p.wrists[j]*w;
  }
 }
};
Performance movement(){
 float frame=T;
 Performance exact,result;
 exact.sample();
 // Symmetric sub-frame filter keeps contacts on their original beats.
 // Stay in the same take even at the boundary of the camera cut.
 float width=S==1?.047f:.068f;
 float inv=0;
 for(int k=-8;k<=8;k++)inv+=pulse(k,0,4.f);
 for(int k=-8;k<=8;k++){
  T=frame+k*.5f*width;
  Performance tap;tap.sample();result.add(tap,pulse(k,0,4.f)/inv);
 }
 T=frame;
 for(int j=0;j<2;j++){
   result.shoes[j]=exact.shoes[j];
   float lock=j?sm(25.24,25.66)*(1-sm(27.21,27.56)):1-sm(19.765,20.16);
   if(S<=5)lock=0;
   float wheel=sm(22.53,23.009)*(1-sm(j?24.55f:27.63f,j?24.91f:27.94f));
   if(j)wheel+=sm(28.21,28.42);
   result.wrists[j]=mixv(result.wrists[j],exact.wrists[j],max(lock,wheel));
 }
 return result;
}
void action(){
 if(S==6){handShot();return;}
 if(S==3)return;
 if(S==10){
  V p=insidePoint();
  auto insitu=[](V q){return rot(atDoor(q),X,lean())+Z*slump();};
  camera(insitu(p+V{.387f-.048f*u,-.151f-.052f*u,.285f+.016f*u}),insitu(p+V{.003,-.047,.027}),51,7.8); 
 }

 Performance p=movement();
 V hip=p.hip;
 {Place tuck(hip,X,p.roll);overcoat(O,p.yaw,p.tilt,p.twist,p.gaze);}
 for(int i=0;i<2;i++){
  float s=i?1:-1;
  V root=hip+rot(Y*.099*s,Z,p.yaw),knee=p.knees[i];
  ShoePose shoe=p.shoes[i];V anklePos=shoe.pt(V{-.004,0,.157});
  #ifdef CONTACT_REVIEW
  auto from=sc->v.size();
  #endif
  trouser(root,knee,shoe,s);
  #ifdef CONTACT_REVIEW
  auto bootStart=sc->v.size();
  #endif
  footwear(shoe);
  #ifdef CONTACT_REVIEW
  sampleBoot(i,from,bootStart);
  #endif

  V shoulder=p.shoulders[i],elbow=p.elbows[i],reach=p.wrists[i];
  if(S<=5){reachArm(shoulder,elbow,reach,s);continue;}
  if(!i&&T<19.76){
    reachArm(shoulder,elbow,reach,s,false);
    Place around(hinge,Z,-swing());Place un(-hinge);
    wrap(gripPoint(),1,1-sm(19.493,19.776),O,false);
    continue;
  }
  if((!i&&T>=21.86&&T<27.78)||(i&&((T>=21.87&&T<=24.61)||T>=28.42))){
    reachArm(shoulder,elbow,reach,s,false);
    float curl=sm(22.84f+.04f*s,23.156f+.047f*s);
    wheelGrasp(s,reach,curl);continue;
  }
  if(!i&&T>=27.78){
    float lower=sm(27.78,29.52); V w=reach;
    reachArm(shoulder,elbow,w,s,false);
    Place wrist(w,Z,-.413*lower);
    Place rest(O,Y,.322f*lower);
    palm(O);
    for(int k=0;k<4;k++){
     float y=(1.5f-k)*.02f;
     phalanx(V{.064,y,.002},V{.105f-.003f*k,y,.002},V{.135f-.004f*k,y,-.015},V{.14f-.005f*k,y,-.041},Y,.011f-.0006f*k,k);
    }
    phalanx(V{.025,.016,-.009},V{.048,.053,-.017},V{.078,.066,-.028},V{.102,.058,-.046},Y,.015,2.4);
    continue;
   }

  if(i&&T>24.61&&T<27.7){
      V wrist=reach;
      reachArm(shoulder,elbow,wrist,s,false);
      Place cant(wrist,X,lean());Place grasp(O,Z,filmPi*.5f-swing());
      float curl=sm(25.537,25.969);
      Place left(O,Y,-.132*(1-curl));
      auto palmStart=sc->v.size();
      palm(O);
      // Back of a left hand uppermost. The index leads on local -Y.
      for(int j=0;j<4;j++){
       float y=(j-1.5f)*.021f;
       float c=sm(25.483f+.035f*j,25.907f+.043f*j);
       float l=(j==1?.004f:j==2?-.003f:j==3?-.012f:0);
       V q=mixv(V{.115f+l,y+.09f*y,.001},V{.113f+l*.19f,y,-.006f},c);
       V r=mixv(V{.14f+l,y+.23f*y,-.006},V{.1495f+l*.14f,y,-.047f},c);
       V z=mixv(V{.165f+l,y+.29f*y,-.014},V{.109f-l*.5f,y,-.081f-l*.2f},c);
       phalanx(V{.062f+.64f*l,y,0},q,r,z,Y,.01095f-j*.00045f,j);
      }
      // Thumb abducts clear of the rail, then adducts against its inside face.
      auto thumbStart=sc->v.size();
      float oppose=sm(25.715,26.084);
      ball(V{.034,-.029,-.009},V{.031,.021,.021},kid,STRAP,32);
      V mc={.016,-.016,-.003};
      V mcp={.042,-.047,-.019};
      V ip=mixv(V{.061,-.076,-.026},V{.063,-.064,-.048},oppose);
      V tip=mixv(V{.088,-.088,-.034},V{.092,-.041,-.068},oppose);
      phalanx(mc,mcp,ip,tip,Y,.0154,2.);
      conformGrip(palmStart);
      #ifdef CONTACT_REVIEW
      sampleGrip(palmStart,thumbStart);
      #endif

      continue;
  }
  reachArm(shoulder,elbow,reach,s);
 }
}
