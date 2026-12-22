float mains(){return S==1?0:S==2?.37f+sm(5.86,6.27)*.62f:S==3?.22f+.78f*sm(7.11,8.85):1;}
void hanging(float x,float y,float z,float w){
 V p={x,y,z};
 tube(p,p+Z*(5.78f-z),.014f,soot);
 disc(p,Z,.073,.15,gun,BLACKSTEEL);
 cyl(p-Z*.228,p-Z*.05,.29,forest,TOOL,40,.068);
 ring(p-Z*.228,Z,.292,.012,ink,BLACKSTEEL);
 disc(p-Z*.23,Z,.258,.009,amberLight*(.03f+w),BULB);
 ball(p-Z*.23,V{.065,.065,.074},bright*w,BULB,20);
}
void cart(V start,float az){
 Place tray(start,Z,az);
 box(Z*.472,V{1.25,.592,.741},forest,TOOL,.025);
 box(Z*.874,V{1.32,.62,.066},gun,SATIN,.014);
 for(int j=0;j<6;j++){
   V p=V{.0,.304,.773f-.114f*j};box(p,V{1.187,.035,.109},forest,TOOL,.009);
   box(p+Z*.022f+Y*.027,V{1.023,.022,.021},nickel,SHINY,.006);
   box(p-X*.483-Y*(-.021)-Z*.017,V{.098,.004,.034},saddle,SATIN,.002);
 }
 for(float x:{-.53f,.53f})for(float y:{-.238f,.238f}){
  V f=V{x,y,.087};disc(f,Y,.087,.046,soot,TYRE,18);disc(f,Y,.051,.056,gun,SATIN,18);
 }
 for(int j=0;j<10;j++){
   V p={.522f-j*.056f,.204,.921};float r=.027f-.00127f*j;
   disc(p,Z,r,.039,nickel,SHINY);disc(p+Z*.021,Z,r*.69,.006,ink,TYRE,6);
 }
 for(int j=0;j<5;j++){
   Place wrench(V{.11f+j*.094f,.045f-.041f*j,.919},Z,.4f);
   box(O,V{.027,.227,.012},nickel,SATIN,.005);for(float s:{1.f,-1.f})ring(Y*.121*s,Z,.022,.009,nickel,SHINY,16);
 }
 V a={-.326,.04,.94};
 disc(a,Z,.147,.068,forest,TOOL);
 box(a+Z*.109,V{.221,.275,.172},forest,TOOL,.029);
 for(int k:{-1,1}){
  V p=a+Y*.063*k+Z*.207;box(p,V{.21,.074,.098},forest,TOOL,.014);
  box(p+Z*.037-Y*.037*k,V{.218,.023,.052},gun,SATIN,.005);
 }
 rod(a+Z*.107,a+Z*.107+Y*.22,.043,gun,SATIN,18);
 V m=a+Z*.107+Y*.223;
 tube(m+X*.137+Z*.078,m-X*.129-Z*.08,.009,nickel,SHINY);
 for(float side:{-1.f,1.f})ball(m+side*(X*.137+Z*.078),V{.019,.019,.019},nickel,SHINY);
}
void foundry(){
 rect(O,X*7.65,Y*5.74,ash,SLAB);
 for(float s:{-1.f,1.f}){
  faceUV(V{7.5f*s,0,2.9},-s*Y*5.7,Z*2.9,1,1,1533,1021,MURAL);
  faceUV(V{0,5.7f*s,2.9},X*s*7.5,Z*2.9,1,1,1533,1021,MURAL);
  for(int j=-2;j<=2;j++){
   float x=3.36f*j;
   box(V{x,5.32f*s,2.85},V{.083,.27,5.7},gun,CAST);
   for(float h:{-.13f,.13f})box(V{x,5.32f*s+h,2.85},V{.281,.027,5.7},gun,CAST);
   box(V{x,5.32f*s,.22},V{.41,.4,.44},ash,CAST,.024);
   tube(V{x,s*5.26f,3.46},V{x,s*2.41f,5.51},.075,ash);
   if(s>0)box(V{x,0,5.39},V{.19,11.4,.34},ash,CAST);
  }
  for(int i=0;i<4;i++)tube(V{-7,5.05f*s,2.f+.1f*i},V{7,5.05f*s,2.f+.1f*i},.033,i==0?bronze:gun);
  for(int j=-1;j<2;j++){
   float w=S==3?sm(7.025+j*.19,7.44+j*.19):mains();
   hanging(j*4.68f,s*3.14f,3.57f+.13f*j,w);
   V p={j*4.16f,s*1.64f,4.27};
   box(p,V{2.93,.264,.063},gun,CAST,.016);
   for(float k:{-.087f,.087f}){
    tube(p+V{-1.423f,k,-.043},p+V{1.423f,k,-.043},.026,bright*1.67*w,BULB);
    tube(p+X*k*14,p+X*k*14+Z*1.46,.008);
   }
   V q={j*4.7f,4.89f*s,.837};
   box(q,V{3.69,.75,.112},saddle,VERN,.012);
   for(int i=0;i<6;i++)box(q+V{-1.53f+.603f*i,0,-.413},V{.597,.682,.767},i%3?forest:ash,TOOL,.016);
   for(int i=0;i<26;i++){
    int k=i+31*j;V c=q+V{-1.59f+i*.119f,.18f*rnd(k),.056};
    if(rnd(k+9)<.38)continue;
    float H=.052+.29*rnd(k+8);cyl(c,c+Z*H,.048,i%3?gun:bronze,CAST,12);
    disc(c+Z*H,Z,.029,.035,soot,TYRE,10);
   }
  }
 }
 box(Z*5.96,V{15.1,11.6,.38},ash,CAST);
 for(float h:{.08f,.23f,.38f})tube(V{-7.2,-4.88,h},V{-7.2,4.86,h},.046,gun);
 cart(V{-3.51,-3.78,0},-.267);
 cart(V{4.83,-1.47,0},-filmPi*.5f);
 cart(V{-4.56,3.99,0},3.84);
 // The service entrance is inside the back recess.
 V door={-7.12,2.71,0};
 for(float s:{-1.f,1.f})box(door+Y*s*.65+Z*1.26,V{.21,.125,2.54},soot,CAST);
 box(door+Z*2.48,V{.21,1.42,.16},ink,CAST);
 rect(door+Z*1.19,Y*.62,Z*1.19,V{190,239,293},HOT);
 {Place hinge(door+Y*.606,Z,1.41f*(S==1?sm(.46,1.53):1));
 box(V{.068,-.605,1.208},V{.081,1.24,2.422},forest,TOOL,.017);
 for(int i=0;i<9;i++)box(V{.109,-.614,.26f+i*.087f},V{.03,1.07,.062},gun,CAST,.009);
 tube(V{.166,-1.153,1.02},V{.166,-.947,1.02},.017,nickel,SHINY);}
 for(int j=0;j<5;j++){
  V p={-5.31,-2.99,.136f+.232f*j};ring(p,Z,.293,.102,seal,TYRE,40,12);ring(p+Z*.091,Z,.301,.009,ash,TYRE,40,6);
 }
}
