// Lofts follow the actual joint chain. Section V4 stores centre and radius.
// Cross section coordinates are transported along the joint chain without roll.
const V kid={47,34,26},welt={69,53,43},thread={112,86,61},wool={37,41,43},selvedge={33,39,47};
V curve(V a,V b,V c,V d,float f){
 float g=1-f;return a*g*g*g+3*b*g*g*f+3*c*g*f*f+d*f*f*f;
}
struct Rail {V p;float a,b;};
float cat(float a,float b,float c,float d,float t){
 return b+.5f*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*b-3*c+d-a)));
}
V cat(V a,V b,V c,V d,float t){
 return b+.5f*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*b-3*c+d-a)));
}
void fit(initializer_list<Rail> path,V side,V tint,int mat,int style=0,int seam=0,float seed=0,V cuffAxis=O){
 int count=path.size(),sub=style==1?7:4,steps=(count-1)*sub,n=style==1?28:32;
 auto center=[&](float t){
  int i=clamp(int(floorf(t)),0,count-2);
  auto at=[&](int k){return path.begin()[clamp(k+i,0,count-1)];};
  Rail a=at(-1),b=at(0),c=at(1),d=at(2);float v=t-i;
  return Rail{cat(a.p,b.p,c.p,d.p,v),max(.00008f,cat(a.a,b.a,c.a,d.a,v)),max(.00008f,cat(a.b,b.b,c.b,d.b,v))};
 };
 V track[100][36];V outward[100][36];
 for(int i=0;i<=steps;i++){
  float t=float(i)/sub,f=float(i)/steps;
  Rail r=center(t);
  V a=unit(center(t+.02).p-center(t-.02).p);
  if(simd_length(cuffAxis)>.5f)a=unit(mixv(a,cuffAxis,ramp(count-7.f,count-5.f,t)));
  side=unit(side-a*simd_dot(side,a));V across=unit(crossv(a,side));
  for(int j=0;j<n;j++){
   float h=tau*j/n,co=cosf(h),si=sinf(h);
   float round=style>=5?.947f:style==1?.924f:style==4?.774f:.866f;
   float x=copysignf(powf(abs(co),round),co),y=copysignf(powf(abs(si),round),si);
   V radial=side*x*r.a+across*y*r.b;
   float delta=.0f;
   if(style==1){
    float bump=pulse(f,.414+.031*co,.079)+.91*pulse(f,.712+.036*si,.067);
    float h1=141*f+1.65*co+seed;
    delta=.037*bump*(sinf(h1)+.319f*cosf(h1*2))+.008f*sinf(h*4+f*10);
   }
   if(style==2||style==3){
    float k=28*f+2.8*cosf(h*2+seed+f)+.671*sinf(h*5+5*f);
    float field=.31+.76*pulse(f,.76,.25);
    delta=field*(.041*sinf(k)+.022*cosf(1.9*k))+.034*cosf(6*h+8*f+seed)+.015*cosf(11*h-4*f);
   }
   if(style>=5){
    // Longer folds in the upper sleeve, smaller folds at flexion.
    float joint=style==5?.575f:.351f;
    float fold=pulse(f,joint,.108f),hem=pulse(f,.803f,.17f);
    float phi=h*2+seed+f;
    float crease=95*f+2.6f*cosf(phi)+.61f*sinf(h*3+f*10);
    delta=.018f*cosf(5*h+6*f+seed)+.008f*sinf(9*h-3*f)
          +(.009f+.025f*fold+.016f*hem)*sinf(crease)+.013f*hem*sinf(h*4+33*f);
   }
   if(style==4){
    delta=.014*sinf(36*f+2*co)+.017*sinf(5*h+3*f)+.018*cosf(67*f+si*3)*pulse(f,.24,.21);
   }
   track[i][j]=r.p+radial*(1+delta);outward[i][j]=unit(side*x/r.a+across*y/r.b);
  }
 }
 Vertex a[36],b[36];
 for(int i=0;i<=steps;i++){
  for(int j=0;j<n;j++){
   V d=track[i][(j+1)%n]-track[i][(j+n-1)%n];
   V tangent=track[min(i+1,steps)][j]-track[max(0,i-1)][j];
   V norm=unit(crossv(d,tangent));
   if(simd_dot(norm,outward[i][j])<0)norm=-norm;
   V colour=tint*(1+.024f*sinf(j*3.1f+i*.21f+seed));
   b[j]=point(track[i][j],norm,colour,mat);
   b[j].local=V4{.015f*j/n,.097f*i/steps,seed,1};
   if(seam&&i>0&&i<steps-2&&(j==seam||j==seam+n/2)){
    float r=style==1?.00037f:style==4?.00062f:.0013f;
    tube(track[i-1][j],track[i][j],r,tint*.55f,mat);
    if(i%2==0){
     int q=(j+1)%n;
     rod(track[i-1][q],track[i][q],r*.49,style==1||style==4?thread:tint*1.36f,STRAP,5);
    }
   }
  }
  if(i)for(int j=0;j<n;j++){
   int k=(j+1)%n; Vertex c=a[k],d=b[k];
   if(!k&&mat==WOVEN){c.local.x=.015f;d.local.x=.015f;}
   tri(a[j],c,b[j]);tri(b[j],c,d);
  }
  copy(b,b+n,a);
 }
}
void tailoredSleeve(V wrist,V elbow,float w=.052){
 V forward=unit(wrist-elbow),t=unit(crossv(forward,Z));
 if(length3(t)<.11)t=Y;
 V start=wrist-forward*.027;
 fit({{elbow,.079,.077},{mixv(elbow,start,.21),.074,.072},{mixv(elbow,start,.54),.07,.065},{start-forward*.049,.055,.061},{start,.053,.055}},t,wool,WOVEN,2,6);
 disc(start,forward,w,.052,selvedge,WOVEN,42);
 for(int j=-7;j<8;j++)ring(start+forward*(.0032f*j),forward,w,.0019f,j%2?wool:selvedge,WOVEN,36,5);
 disc(wrist-forward*.008,forward,.039,.028,kid,STRAP);
 ring(wrist,forward,.039,.0011,welt,WAX,40,6);
}
void phalanx(V p,V q,V r,V last,V side,float radius,float seed){
 V v=unit(last-r);
 fit({{p-side*.0001,radius*1.1f,radius*1.08f},{mixv(p,q,.43),radius,radius},
 {q,radius*1.03f,radius*.949f},{mixv(q,r,.48),radius*.931f,radius*.912f},{r,radius*.915f,radius*.864f},
 {mixv(r,last,.7),radius*.894f,radius*.813f},{last-v*radius*.39,radius*.69f,radius*.614f},{last,.0005,.00045}},side,kid,STRAP,1,1,seed);
}
void palm(V w,float stretch=0){
 fit({{w-X*.013,.031,.023},{w,.032,.024},{w+X*.028,.043,.023},{w+X*.058,.045,.02},{w+X*.079,.043,.016},{w+X*.089,.036,.012},{w+X*.093,.027,.001}},Y,kid,STRAP,4,2);
 for(int i=0;i<4;i++){
   float y=(1.5f-i)*.0196f;
   V kn=w+V{.067f-.003f*i,y,.017f-.008f*abs(y)/.031f};
   ball(kn,V{.013,.009,.005},V{57,35,23},STRAP,16,.91);
   ring(kn+Z*.0035,Z,.0048,.0006,welt,STRAP,19,6);
   for(int k=0;k<4;k++){
    V dot=kn+V{-.018f-.003f*k,.0004f,.0047f+.0002f*k};
    disc(dot,Z,.00086,.00061,ink,TYRE,9);
   }
 }
 for(int j=-1;j<2;j++){
  float y=j*.014f;
  V a=w+V{.013f,y*.619f,.0235f-abs(y)*.125f};
  V b=w+V{.036f,y,.023f-abs(y)*.085f},c=w+V{.054f,y*1.2f,.0215f-abs(y)*.11f};
  V d=w+V{.069f,y*1.28f,.0189f-abs(y)*.122f};
  cable(a,b,c,d,.00072,welt,STRAP,9);
 }
}
void switchHand(V p,float curl){
 Place turn(p,Z,filmPi);
 Place upright(O,X,filmPi*.5);
 V w={-.171f,-.008f,-.009f};
 w.z+=.009f*curl;
 tailoredSleeve(w,w+V{-.29,-.13,-.121});
 palm(w);
 V a=w+V{.064,.030,.002};
 phalanx(a,V{-.061,.036f+.006f*curl,.004f+curl*.003f},V{-.026,.037,.001},V{.0,.034,-.003},Y,.0104,2.1);
 for(int i=0;i<3;i++){
  float y=-.004f-i*.0198f,x=-.082f-.0095f*i;
  float bend=curl*.009f+(.84f-i*.22f)*.006f;
  V start=w+V{.053f-.003f*i,y+.012f,.007};
  phalanx(start,V{x+.019f,y-.002f,-.003f-bend},V{x+.024f-bend,y-.012f+.006f*i,-.029f-bend},V{x+.002f-bend,y-.013f+.006f*i,-.039f+.002f*i},Y,.0108-.0005*i,.8f*i);
 }
 ball(w+V{.037,.017,-.014},V{.039,.026,.022},kid,STRAP,34);
 phalanx(w+V{.018,.013,-.009},w+V{.044,.034,-.025},w+V{.071,.019,-.041},w+V{.086,.004,-.046},Z,.0138,1.58);
}
void panel(){
 V p={-5.017,3.396,1.333};
 float flick=sm(5.858,5.931),reach=sm(5.04,5.853)*(1-sm(6.125,6.879));
 box(p-X*.171,V{.217,.334,3.327},gun,CAST,.009);
 tube(p-X*.044+Z*.107,p-X*.044+Z*1.38,.014,gun,SATIN);
 box(p-X*.024,V{.081,.16,.218},forest,TOOL,.014);
 box(p+X*.019,V{.008,.148,.207},gun,CAST,.005);
 for(float s:{-1.f,1.f})for(float y:{-1.f,1.f})fastener(p+V{.023f,.059f*y,.087f*s},X,.0043);
 box(p+X*.026,V{.017,.084,.144},jet,TYRE,.009);
 box(p+X*.033,V{.012,.077,.136},zinc,SATIN,.008);
 box(p+X*.038,V{.009,.072,.13},jet,TYRE,.006);
 {Place rock(p+X*.043,Y,.205f-.41f*flick);
  box(O,V{.028,.065,.114},soot,BLACKSTEEL,.006);
  box(V{.014,0,.041},V{.003,.022,.003},amberLight*(.17f+flick),BULB,.001);
  box(V{.014,0,-.038},V{.001,.011,.002},nickel,SATIN,.0005);
 }
 V q=p+V{.063f+.213f*(1-reach)-.0102f*flick,.005f+.105f*(1-reach),-.011f-.092f*(1-reach)};
 switchHand(q,.183f*flick+.479f*(1-reach));
 camera(p+V{.342f-.082f*u,-.564,.167f-.094f*u},p+X*.087-Z*.005,52,5.3,.624f-.042f*u);
}
void wrap(V grip,float approach,float tight,V elbow,bool sleeve=true){
 V w=grip+V{-.044f+.032f*approach,.116f+.173f*(1-approach),.051f-.063f*(1-approach)+.022f*pulse(T,15.77,.163)};
 if(sleeve)tailoredSleeve(w,elbow);
 Place offset(w,Z,-filmPi*.5f);
 palm(O);
 for(int i=0;i<4;i++){
  float y=.033f-.021f*i;
  float c=clamp(tight+.09f*(1-i)+.3f*(1-approach),0.f,1.f);
  V a={.064f-.003f*i,y,.002};
  V b=mixv(V{.118f,y,.003},V{.116f-.003f*i,y,-.022},c);
  V d=mixv(V{.143f,y,-.006},V{.143f-.001f*i,y,-.044},c);
  V e=mixv(V{.167f-.004f*i,y,-.018},V{.116f+.002f*i,y,-.073f+.004f*i},c);
  phalanx(a,b,d,e,Y,.0113f-.00063f*i,.7f*i);
 }
 V thenar={.023,.02,-.005};
 ball(V{.039,.028,-.013},V{.031,.02,.018},kid,STRAP,32);
 phalanx(thenar,V{.057,.042,-.018},V{.079,.057,-.034},V{.087f-.019f*(1-tight),.044,-.058f+.012f*(1-tight)},Y,.016,2.05);
}
void grasp(){
 float a=sm(15.17,15.954),c=sm(15.82,16.199);
 V g=gripPoint();
 Place swing1(hinge,Z,-swing());Place swing2(-hinge);
 wrap(g,a,c,g+V{-.09,.392,-.096});
}
void handShot(){
 grasp();
 V g=atDoor(gripPoint());
 camera(g+V{.272f-.134f*u,.381,.269f-.043f*u},g+V{-.017,.03,.018},50,5.8);
}
