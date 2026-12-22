// Coordinates in metres. Cross sections at the axle, waist and drip rail
// are shared between the bonnet, cabin, seals and swinging door.
const V ox={92,13,16},jet={13,15,17},zinc={111,115,117},tobacco={151,96,59};
enum {PATINA=35,WAX=36,WOVEN=37,STRAP=38,OPAL=39,HOT=40,LETTER=41};
const float axle=1.2f,track=.7375f,wr=.384f;
float seatWeight(){return sm(22.91,23.36);}
float swing(){
 float t=max(T-27.156f,0.f);
 return 1.055f*sm(16.34,19.83)*(1-.16f*sm(25.71,26.35))*(1-powf(sm(26.19,27.17),1.81f))+.012f*fabsf(sinf(46*t))*expf(-21*t);
}
float liftPull(){return .012*sm(16.078,16.306)*(1-sm(16.83,17.55));}
V hinge={.667,.867,1.087};
V atDoor(V p){return hinge+rot(p-hinge,Z,-swing());}
V gripPoint(){return V{-.387,.916f+liftPull(),1.017};}
V insidePoint(){return V{-.092,.596,1.005};}
float lean(){float t=max(0.f,T-23.19f),u=max(0.f,T-27.157f);return -.009*seatWeight()-.019*sinf(t*14.3)*expf(-5.4*t)+.010*sinf(u*21.4)*expf(-5.76*u);}
float slump(){float t=max(T-23.192f,0.f),u=max(0.f,T-27.16f);return -.016*seatWeight()-.021*sinf(t*14)*expf(-4.3*t)-.006*sinf(u*22)*expf(-6*u);}
void plate(V p,int side){
 V a=X*side;
 box(p,V{.035,.546,.134},jet,TYRE,.011);
 box(p+a*.017,V{.012,.531,.128},zinc,SATIN,.006);
 faceUV(p+a*.024,Y*(.264f*side),Z*.0624,1,1291,1597,377,PRINT);
 for(float k:{-1.f,1.f})fastener(p+a*.024+Y*.23*k,a,.0047,ash);
}
void lockup(V p,V right,V up,float radius){
 V n=unit(crossv(right,up));
 disc(p,n,radius,.124f*radius,ink,BLACKSTEEL,72);
 ring(p+n*.061f*radius,n,.986*radius,.019*radius,gun,SATIN,86,8);
 faceUV(p+n*.069f*radius,right*.978*radius,up*.978*radius,1601,1,1251,1251,INLAY);
}
void wheel(float side,float front){
 V out=Y*side,p={axle*front,track*side,wr};
 Place carriage(p);
 // Section through bead, flexing sidewall, shoulder and tread.
 spun(O,out,{{-.099,.216},{-.131,.263},{-.135,.318},{-.123,.36},{-.099,.378},{.099,.378},{.122,.361},{.13,.328},{.136,.281},{.127,.245},{.105,.223}},V{23,24,24},TYRE,104);
 for(int j=0;j<68;j++){
  Place tread(O,Y,tau*j/68);
  for(int i=-2;i<3;i++){
    Place groove(V{.004f*(i%2),.044f*i,.379},Z,.31f*sin(.7*i)+.092f*sinf(j*1.6f));
    box(O,V{.028,.041,.016},soot,TYRE,.0025);
  }
  for(float k:{-1.f,1.f})tube(out*.128+Z*.348+X*.004*k,out*.111+Z*.375+X*(.004f*k+.011f),.0025,soot,TYRE);
 }
 for(float r:{.246f,.259f,.314f,.325f,.331f})ring(out*(r<.26?.13f:.132f),out,r,.0012,ash,TYRE,84,5);
 for(int j=0;j<24;j++){
  Place letter(O,Y,j*tau/24);
  if(j%6<3)for(int k=0;k<4;k++)box(out*.136+Z*.289+X*(.009f*k-.014f),V{.004,.002,.014},ash,TYRE,.001);
 }
 disc(out*.011,out,.216,.139,jet,BLACKSTEEL,60);
 disc(out*.093,out,.165,.016,gun,SATIN,66);
 for(float r:{.108f,.117f,.152f,.164f})ring(out*.101,out,r,.0011,zinc,SATIN,60,5);
 for(int j=0;j<32;j++)disc(out*.102+rot(Z,Y,j*tau/32)*.145,out,.003,.003,ink,TYRE,8);
 box(out*.111-X*.132,V{.057,.029,.147},V{68,37,29},CAST,.012);
 spun(O,out,{{-.081,.205},{.098,.213},{.113,.216},{.126,.223},{.13,.235},{.126,.239},{.118,.238},{.108,.231}},zinc,SATIN,92);
 ring(out*.13,out,.23,.0047,nickel,SHINY,90,9);
 ring(out*.118,out,.211,.005,gun,BLACKSTEEL,78);
 for(int j=0;j<5;j++){
  Place segment(O,Y,tau*j/5+.196);
  for(float s:{-1.f,1.f}){
   V a=out*.135+Z*.067+X*s*.022,b=out*.117+Z*.216+X*s*.051;
   V mid=out*.145+Z*.125+X*s*.027;
   V up=unit(b-a),perp=unit(crossv(up,out));
   for(int k=0;k<12;k++){
    auto at=[&](int i,int e){
      float t=i/12.f;
      V c=a*(1-t)*(1-t)+mid*2*t*(1-t)+b*t*t;
      float w=.017+.007*powf(2*t-1,2);
      return c+perp*(e*w)-out*(e?.004f:0.f);
    };
    V l=at(k,-1),r=at(k,1),v=at(k+1,-1),w=at(k+1,1);
    quad(l,r,w,v,zinc,SATIN);
    quad(l,v,v-out*.018,l-out*.018,gun,CAST);
    quad(r,w,w-out*.018,r-out*.018,gun,CAST);
    tube(l,v,.0022,nickel,SATIN);tube(r,w,.0022,nickel,SATIN);
   }
  }
  disc(out*.136+Z*.058,out,.013,.012,ink,TYRE,16);
  fastener(out*.143+Z*.058,out,.0086,zinc);
 }
 spun(O,out,{{.103,.081},{.12,.091},{.137,.077},{.14,.051},{.146,.045},{.146,.002}},zinc,SATIN,56);
 lockup(out*.148,-X*side,Z,.036);
}
void fender(float side,float front){
 V axis=X*(axle*front)+Z*wr, out=Y*side;
 // Sheet metal drops to meet the arc. Liner turns in behind the outer return.
 for(int i=0;i<64;i++){
  auto pt=[&](int k,float r,float y){
    float a=filmPi*k/64.f;return axis+out*y+V{cosf(a),0,sinf(a)}*r;
  };
  auto strip=[&](float r0,float y0,float r1,float y1,V c,int mat){
   quad(pt(i,r0,y0),pt(i+1,r0,y0),pt(i+1,r1,y1),pt(i,r1,y1),c,mat);
  };
  strip(.439,.52,.439,.892,jet,TYRE);
  strip(.439,.892,.447,.905,jet,TYRE);
  strip(.447,.905,.469,.906,ox,COAT);
  strip(.469,.906,.481,.899,ox,COAT);
  strip(.481,.899,.496,.859,ox,COAT);
  strip(.496,.859,.5,.844,ox,COAT);
  float h0=front>0?.657f:.556f;
  auto edge=[&](int k){V p=pt(k,.498,.841);p.z=max(p.z,h0);return p;};
  V a=edge(i),b=edge(i+1),c=b,d=a;c.z=d.z=1.196;
  quad(a,b,c,d,ox,COAT);
  tube(pt(i,.498,.843),pt(i+1,.498,.843),.003,jet,TYRE);
  if(i%11==4)fastener(pt(i,.457,.906),out,.0046,gun);
 }
 for(float end:{-1.f,1.f}){
  float x=axle*front+end*.496f;
  float limit=(end==front?(front>0?1.933f:-1.913f):(front>0?.662f:-.593f));
  float h=front>0?.656f:.553f;
  box(V{(x+limit)/2,.787f*side,(h+1.195f)*.5f},V{abs(x-limit),.108,1.195f-h},ox,COAT,.006);
 }
 float end=front;
 if(front>0){
   box(V{.695,side*.762f,.571},V{.088,.149,.209},ox,COAT,.009);
   box(V{.71f,side*.68f,.41},V{.191,.175,.094},jet,TYRE,.013);
   box(V{1.737f,.78f*side,.628},V{.188,.117,.209},jet,TYRE,.03);
   box(V{1.879f,.692f*side,.534},V{.209,.196,.091},gun,BLACKSTEEL,.013);
 }else{
   box(V{-.641,side*.778f,.514},V{.112,.119,.172},ox,COAT,.011);
   box(V{-1.828,.784f*side,.566},V{.289,.16,.164},jet,TYRE,.021);
 }
 for(float x:{-.45f,.45f}){
   V a=axis+out*.748+X*x;
   box(a+Z*.089,V{.083,.23,.186},jet,TYRE,.007);
 }
 box(axis-X*.437+Z*.012+out*.741,V{.025,.294,.293},jet,TYRE,.01);
 box(axis+Z*.698+out*.845,V{1.226,.022,.059},jet,TYRE,.009);
 tube(axis+Z*.709+out*.857-X*.607,axis+Z*.709+out*.857+X*.607,.0024,zinc,SATIN);
}
void nose(){
 box(V{1.305,0,.976},V{1.245,1.066,.432},jet,CAST,.014);
 box(V{1.912,0,1.001},V{.09,1.684,.408},ox,COAT,.026);
 box(V{1.959,0,.994},V{.039,.943,.414},jet,TYRE,.017);
 for(int j=-33;j<=33;j++)box(V{1.984,.0135f*j,.995},V{.018,.004,.364},gun,BLACKSTEEL,.001);
 for(int i=-3;i<=3;i++){
  V p={1.997,0,.997f+.0535f*i};
  box(p,V{.044,.927,.021},V{41,41,40},BLACKSTEEL,.006);
  if(i%2==0)box(p+V{.022,0,.004},V{.005,.914,.005},zinc,SATIN,.002);
 }
 lockup(V{2.037,0,.995},Y,Z,.126);
 // A shallow crown blends into rolled gutters along the bonnet.
 for(int i=-30;i<30;i++){
  auto hood=[](int j,int k){
   float a=j/30.f;float b=k/18.f;
   V n=unit(V{.031f+.164f*powf(b,12),.061f*a+.42f*powf(a,13),1});
   return point(V{.674f+1.29f*b,a*(.624f-.072f*b),1.314f-.043f*b-.019f*a*a-.017f*powf(a,14)-.019f*powf(b,13)},n,ox,COAT);
  };
  for(int j=0;j<18;j++){
   Vertex a=hood(i,j),b=hood(i,j+1),c=hood(i+1,j+1),d=hood(i+1,j);
   tri(a,b,c);tri(a,c,d);
  }
  Vertex a=hood(i,18),b=hood(i+1,18);
  V p=a.p.xyz,q=b.p.xyz;
  tube(p,q,.006,ox,COAT);
  quad(p,q,V{q.x,q.y,1.208},V{p.x,p.y,1.208},ox,COAT);
 }
 box(V{1.325,0,1.208},V{1.317,1.247,.049},ox,COAT,.024);
 box(V{1.36,0,1.195},V{1.247,1.374,.012},ink,TYRE,.003);
 box(V{1.958,0,.677},V{.23,1.778,.187},ash,BLACKSTEEL,.028);
 for(float k:{-1.f,1.f}){
  box(V{1.903f,k*.851f,.642},V{.311,.092,.183},jet,TYRE,.021);
  box(V{1.915f,k*.901f,.699},V{.227,.01,.028},ash,BLACKSTEEL,.004);
 }
 box(V{1.954,0,.757},V{.221,1.796,.052},soot,TYRE,.016);
 box(V{1.892,0,.494},V{.211,1.472,.187},V{27,30,31},BLACKSTEEL,.02);
 for(int j=-15;j<=15;j++)box(V{2.,.039f*j,.481},V{.017,.026,.067},jet,TYRE,.006);
 for(float s:{-1.f,1.f}){
  V out=Y*s;
  box(V{1.304,s*.74f,1.188},V{1.277,.214,.043},ox,COAT,.016);
  box(V{1.325,s*.592f,1.231},V{1.261,.113,.024},ox,COAT,.012);
  tube(V{.68,.632f*s,1.215},V{1.942,.647f*s,1.201},.004,jet,TYRE);
  for(int j=0;j<9;j++)box(V{.744f+j*.018f,.541f*s,1.285},V{.009,.12,.02},soot,TYRE,.004);
  V p={1.961,.654f*s,.998};
  box(p-X*.007,V{.045,.356,.368},ox,COAT,.018);
  disc(p+X*.017,X,.144,.024,ink,TYRE,64);
  ring(p+X*.027,X,.135,.007,gun,BLACKSTEEL,68,8);
  ring(p+X*.033,X,.126,.0034,nickel,SHINY,72,8);
  for(int k=0;k<4;k++)fastener(p+X*.017+arcPoint(tau*k/4+.7854f)*.206,X,.005,gun);
  {Place reflector(p+X*.029);
   for(int k=0;k<9;k++){
    auto globe=[&](int j,int n){
     float r=.0136f*n;V dir=arcPoint(j*tau/80);
     return point(dir*r+X*(.023f-1.42f*r*r),unit(X+dir*2.84f*r+Y*.099f*cosf(dir.y*r*770)),nickel,OPAL);
    };
    for(int j=0;j<80;j++){
     Vertex a=globe(j,k),b=globe(j+1,k),c=globe(j+1,k+1),d=globe(j,k+1);
     tri(a,b,c);tri(a,c,d);
    }
   }
   for(float h:{-.054f,.056f})tube(V{.011,-.107,h},V{.011,.107,h},.0011,zinc,SATIN);
  }
  V corner={1.811,.739f*s,1.223};
  box(corner,V{.194,.127,.037},jet,TYRE,.015);
  box(corner+Z*.046,V{.179,.116,.069},V{172,70,6},CRYSTAL,.019);
  for(int i=-5;i<=5;i++)tube(corner+V{.089,.008f*i,.026},corner+V{.089,.008f*i,.066},.0014,bronze,SATIN);
  box(V{1.92,.826f*s,.682},V{.362,.167,.216},jet,TYRE,.021);
  box(V{2.075,.596f*s,.677},V{.033,.206,.109},ink,TYRE,.01);
  box(V{2.088,.596f*s,.681},V{.019,.172,.074},V{77,76,71},CRYSTAL,.011);
  ring(V{2.008,.492f*s,.512},X,.041,.009,gun,SATIN);
  script(V{1.135,.851f*s,.987},-X*s,Z,.209);
 }
 plate(V{2.092,0,.681},1);
}
void rail(V a,V b,float width,float depth,V tone,int material,float bevel=.003){
 V d=b-a;
 Place run(.5f*(a+b),Y,-atan2f(d.z,d.x));
 box(O,V{length3(d)+.002f,depth,width},tone,material,bevel);
}
void framed(float f0,float f1,float back,float bot,float top,float y,float s,float w){
 V a={f0,y*s,bot},b={f1,y*s,top},c={back,y*s,top},d={back,y*s,bot};
 quad(a,b,c,d,jet,PANE);
 for(auto points:{pair<V,V>{a,b},{b,c},{c,d},{d,a}}){
  V p=points.first,q=points.second,side=unit(crossv(q-p,Y));
  // Counterclockwise in local XZ. Exterior flange lies to the right.
  rail(p-side*w*.48,q-side*w*.48,w+.014,.066,ox,COAT,.006);
  rail(p,q,.026,.072,ink,TYRE,.004);
  tube(p+Y*s*.037,q+Y*s*.037,.0026,ash,BLACKSTEEL);
  for(float k:{-1.f,1.f})tube(p+Y*s*.028+side*.012*k,p+Y*s*.028+side*.013*k+Z*.0035,.004,jet,TYRE);
 }
}
void sideDoor(float s){
 V o=Y*s;
 Place pivot(V{hinge.x,s*hinge.y,hinge.z},Z,s>0?-swing():0);
 Place local(-V{hinge.x,s*hinge.y,hinge.z});
 box(V{.041,.792f*s,.853},V{1.224,.1,.679},ox,COAT,.017);
 box(V{.04,.726f*s,.85},V{1.18,.053,.633},V{38,31,27},WAX,.022);
 box(V{.04,.697f*s,.95},V{1.11,.018,.27},tobacco,PATINA,.008);
 for(int i=0;i<14;i++)box(V{-.39f+i*.062f,.685f*s,.963},V{.061,.012,.213},V{114,67,39},PATINA,.005);
 box(V{.042,.705f*s,1.133},V{1.168,.059,.089},soot,NAPPA,.015);
 box(V{.084,.665f*s,.861},V{.78,.127,.065},soot,WAX,.028);
 for(float x:{-.223f,.13f})tube(V{x,.684f*s,1.005},V{x,.596f*s,1.005},.016,gun,SATIN);
 rail(V{-.224,.596f*s,1.005},V{.142,.596f*s,1.005},.042,.039,jet,WAX,.017);
 box(V{.005,.674f*s,.664},V{.86,.112,.138},jet,NAPPA,.017);
 disc(V{.486,.694f*s,.662},Y,.084,.013,jet,GRILL,52);
 for(int i=0;i<2;i++){
  V p={-.562f+1.207f*i,.841f*s,.884};
  tube(p-Z*.316,p+Z*.287,.003,jet,TYRE);
 }
 box(V{.041,.85f*s,1.082},V{1.209,.024,.059},jet,TYRE,.008);
 tube(V{-.559,.862f*s,1.093},V{.643,.862f*s,1.093},.0024,zinc,SATIN);
 framed(.586,.437,-.508,1.212,1.792,.8,s,.054);
 rail(V{-.566,.813f*s,1.193},V{.641,.813f*s,1.193},.021,.067,jet,TYRE,.003);
 for(float x:{-.559f,.647f})rail(V{x,.812f*s,.545},V{x,.812f*s,1.184},.014,.045,ox,COAT,.004);
 for(float h:{.625f,1.075f}){
  V p={.659,.862f*s,h};
  box(p-X*.035,V{.094,.019,.058},ox,COAT,.005);
  disc(p,Z,.017,.089,ox,COAT,24);
  for(float q:{-.025f,.025f})ring(p+Z*q,Z,.016,.0018,jet,TYRE,20,5);
 }
 V mirror={.485,1.026f*s,1.345};
 tube(mirror-o*.039-Z*.04,mirror-o*.196-Z*.136,.019,soot,BLACKSTEEL);
 box(V{.481,.843f*s,1.218},V{.139,.04,.063},jet,TYRE,.016);
 box(mirror,V{.086,.199,.158},jet,BLACKSTEEL,.041);
 box(mirror-X*.042,V{.014,.171,.132},ash,TYRE,.006);
 box(mirror-X*.048,V{.008,.156,.121},zinc,SHINY,.003);
 V p=gripPoint();p.y*=s;
 box(V{p.x,.845f*s,p.z},V{.229,.015,.079},jet,TYRE,.007);
 for(float end:{-1.f,1.f}){
  V q=p+X*(end*.086);
  box(.5f*(q+V{q.x,.841f*s,q.z}),V{.032,.084f+liftPull(),.038},jet,BLACKSTEEL,.012);
  box(q,V{.035,.035,.038},jet,TYRE,.01);
 }
 rail(p-X*.089,p+X*.089,.033,.031,V{33,32,31},WAX,.012);
 tube(p+X*.074+Z*.014+o*.007,p-X*.074+Z*.014+o*.007,.0019,zinc,SATIN);
 disc(p-X*.107-o*.059,Y,.012,.012,nickel,SATIN,32);
}
void chair(float s){
 float load=s>0?seatWeight():0;
 Place seat(V{-.197,s*.421,.654});
 box(O,V{.512,.467,.186},jet,TYRE,.032);
 for(float k:{-1.f,1.f}){
  box(Y*.177*k-Z*.101,V{.491,.031,.048},gun,BLACKSTEEL,.007);
  box(Y*.236*k,V{.361,.038,.101},soot,TYRE,.017);
  disc(Y*.257*k-X*.136,Y,.044,.024,soot,BLACKSTEEL);
  for(int j=0;j<20;j++)disc(Y*.258*k-X*.136+rot(Z,Y,tau*j/20)*.042,Y,.003,.021,ash,TYRE,9);
  box(Y*.266*k+X*.063,V{.104,.017,.024},gun,SATIN,.008);
  tube(V{-.196,.089f*k,.661},V{-.196,.089f*k,.815},.008,zinc,SHINY);
 }
 V a=Z*(.136f-.028f*load);
 box(a,V{.517,.512,.125},tobacco,PATINA,.054);
 for(int j=-3;j<=3;j++)box(a+X*.058*j+Z*.057,V{.058,.362,.032},tobacco,PATINA,.015);
 for(float k:{-1.f,1.f}){
  ball(a+Y*.212*k+Z*.041,V{.233,.048,.066},tobacco,PATINA,40,.86);
  tube(a+Y*.178*k+Z*.073-X*.193,a+Y*.178*k+Z*.073+X*.197,.002,V{79,44,31},PATINA);
 }
 Place tilt(V{-.202,0,.444},Y,-.147);
 box(O,V{.154,.516,.567},tobacco,PATINA,.053);
 for(int i=-3;i<=3;i++)box(X*.072+Z*.066*i,V{.052,.353,.066},tobacco,PATINA,.025);
 for(float k:{-1.f,1.f}){
  ball(X*.074+Y*.209*k,V{.081,.059,.272},tobacco,PATINA,36,.81);
  stitch(V{.138,.173f*k,-.188},V{.138,.173f*k,.19},48,.0007,khaki);
 }
 box(Z*.417,V{.156,.335,.169},tobacco,PATINA,.059);
}
#include "cockpit.h"
void structure(){
 nose();
 box(Z*.387,V{3.59,1.124,.127},jet,TYRE,.035);
 box(V{.034,0,.48},V{1.408,1.63,.068},ox,COAT,.019);
 box(V{.016,0,.514},V{1.29,1.582,.016},soot,WOVEN,.004);
 box(V{-1.263,0,.92},V{1.296,1.059,.521},ox,COAT,.044);
 box(V{-1.206,0,1.196},V{1.301,1.668,.056},ox,COAT,.013);
 box(V{-1.929,0,.919},V{.064,1.658,.592},ox,COAT,.025);
 box(V{-1.965,0,.589},V{.153,1.774,.193},jet,TYRE,.033);
 plate(V{-2.041,0,.592},-1);
 disc(V{-2.077,0,1.107},X,.383,.248,jet,TYRE,64);
 ring(V{-2.19,0,1.107},X,.367,.014,nickel,SHINY,60,8);
 rect(V{-1.913,0,1.518},Y*.77,Z*.303,jet,PANE);
 for(float s:{-1.f,1.f}){
  V out=s*Y;
  fender(s,1);fender(s,-1);
  chair(s);
  box(V{-.602,.773f*s,1.17},V{.05,.113,1.372},ox,COAT,.014);
  box(V{-.578,.792f*s,1.169},V{.014,.078,1.333},ink,TYRE,.005);
  box(V{-.648,.78f*s,1.509},V{.127,.074,.653},ox,COAT,.014);
  box(V{-1.842,.79f*s,1.493},V{.164,.097,.668},ox,COAT,.021);
  box(V{-1.947,.79f*s,1.147},V{.083,.113,1.403},ox,COAT,.026);
  framed(-.708,-.708,-1.757,1.249,1.775,.795,s,.056);
  box(V{.0,.608f*s,.354},V{1.741,.179,.231},jet,CAST,.03);
  tube(V{-.578,.73f*s,.321},V{.647,.73f*s,.321},.034,gun,SATIN);
  box(V{.023,.805f*s,.48},V{1.358,.031,.054},ox,COAT,.009);
  box(V{.026,.87f*s,.409},V{1.413,.232,.065},jet,TYRE,.015);
  tube(V{-.678,.98f*s,.421},V{.734,.98f*s,.421},.012,gun,SATIN);
  for(int j=0;j<8;j++)tube(V{-.661,(.827f+.02f*j)*s,.441},V{.722,(.827f+.02f*j)*s,.441},.005,ash,TYRE);
  tube(V{-.616,.804f*s,.515},V{.63,.804f*s,.515},.006,jet,TYRE);
  box(V{.048,.774f*s,.516},V{1.146,.04,.011},zinc,SATIN,.004);
  for(int j=0;j<3;j++)box(V{-1.973,.698f*s,.843f+.069f*j},V{.045,.154,.064},j==2?bronze:redWine,CRYSTAL,.005);
  rail(V{.697,.783f*s,1.19},V{.523,.783f*s,1.852},.079,.088,ox,COAT,.017);
  rail(V{.653,.794f*s,1.194},V{.478,.794f*s,1.826},.014,.072,ink,TYRE,.005);
  tube(V{.707,.734f*s,1.215},V{.552,.734f*s,1.842},.012,jet,TYRE);
  box(V{-.704,.81f*s,1.849},V{2.563,.065,.044},ox,COAT,.009);
  tube(V{.56,.844f*s,1.86},V{-1.957,.844f*s,1.86},.006,zinc,SATIN);
  sideDoor(s);
 }
 quad(V{.706,-.741,1.218},V{.706,.741,1.218},V{.551,.741,1.837},V{.551,-.741,1.837},ink,PANE);
 for(float k:{-1.f,1.f}){
  tube(V{.734,.327f*k,1.263},V{.725,.327f*k+.198f,1.281},.009,ash,BLACKSTEEL);
  tube(V{.725,.327f*k-.105f,1.278},V{.719,.327f*k+.382f,1.302},.008,jet,TYRE);
 }
 tube(V{.703,-.765,1.237},V{.703,.765,1.237},.012,jet,TYRE);
 box(V{.544,0,1.841},V{.046,1.584,.049},ox,COAT,.009);
 box(V{-.694,0,1.897},V{2.564,1.683,.114},ox,COAT,.043);
 box(V{-.694,0,1.85},V{2.44,1.544,.029},V{38,35,29},WOVEN,.011);
 for(int j=-3;j<=3;j++)tube(V{.387,.193f*j,1.953},V{-1.817,.193f*j,1.953},.006,ox,COAT);
 box(V{.611,.0,.783},V{.147,1.47,.626},jet,WOVEN,.014);
 for(float s:{-1.f,1.f}){
  // The footwell follows the firewall all the way to the toe board.
  box(V{-.591,.417f*s,.729},V{.08,.731,.437},jet,WOVEN,.034);
 }
 cabin();
}
