// The fascia, centre console, wheel and footwell live in one body frame.
// The last cut looks between the seats at the same model seen through the door.
const V dune={174,119,76},sand={148,95,58},slate={29,30,31},ventGrey={54,55,53};
void pedalPad(V p,float w,float h,float rake,bool gas){
 Place root(p,Y,rake);
 box(O,V{.017f,w,h},soot,TYRE,.0075);
 box(-X*.01,V{.005f,w-.005f,h-.005f},V{170,173,170},SATIN,.002);
 int cols=gas?3:6,rows=gas?9:4;
 for(int i=0;i<cols;i++)for(int j=0;j<rows;j++){
  float y=(i+.5f-cols*.5f)*(w-.014f)/cols,z=(j+.5f-rows*.5f)*(h-.012f)/rows;
  box(V{-.014f,y,z},V{.005f,(w-.014f)/cols*.73f,(h-.012f)/rows*.66f},jet,TYRE,.0024);
 }
 for(float s:{-1.f,1.f})for(float e:{-1.f,1.f})disc(-X*.013+Y*s*(w*.5f-.006f)+Z*e*(h*.5f-.006f),X,.0025,.001,ash,SATIN,10);
}
void footwell(){
 for(float s:{-1.f,1.f}){
  V mat=V{.282f,s*.427f,.5255f};
  box(mat,V{.445,.543,.007},V{32,31,30},WOVEN,.003);
  for(float y:{-.247f,.247f})tube(mat+V{-.192f,y,.003},mat+V{.181f,y,.003},.0018,gun,WOVEN);
  for(int j=0;j<13;j++)box(mat+V{.046f+.008f*j,0,.0036f},V{.005,.397,.0015},jet,TYRE,.0006);
  // A continuous sloped toe board runs up to the firewall.
  rail(V{.447f,.428f*s,.527f},V{.536f,.428f*s,.79f},.023,.599,ventGrey,WOVEN,.006);
  box(V{.49f,s*.746f,.786f},V{.161,.043,.522},soot,WOVEN,.019);
  box(V{.418f,s*.409f,.924f},V{.14,.42,.019},jet,TYRE,.008);
  box(V{.399f,s*.409f,.912f},V{.023,.088,.004},V{91,64,43},BULB,.0014);
 }
 // Pivoting brake arm and curved floor-mounted throttle.
 V brake={.389,.435,.693},gas={.438,.273,.632};
 tube(V{.479,.428,.924},V{.459,.428,.808},.013,gun,BLACKSTEEL);
 rail(V{.459,.428,.81},brake,.02,.031,gun,BLACKSTEEL,.006);
 disc(V{.46,.425,.805},Y,.018,.052,gun,BLACKSTEEL,28);
 pedalPad(brake,.138,.078,.297,false);
 V hingeGas={.405,.273,.542};
 box(hingeGas,V{.07,.091,.022},soot,TYRE,.007);
 disc(hingeGas+Z*.01,Y,.011,.078,zinc,SATIN,20);
 rail(hingeGas,V{.46,.273,.688},.012,.03,zinc,SATIN);
 pedalPad(gas,.073,.173,.389,true);
 // Padded footrest is set into the slope next to the brake.
 {Place footrest(V{.452,.636,.636},Y,.36);
  box(O,V{.018,.107,.196},ash,TYRE,.008);
  for(int i=-3;i<=3;i++)box(V{-.011,.012f*i,0},V{.006,.006,.178},jet,TYRE,.002);}
}
void vent(V p,float width,float height){
 box(p,V{.03f,width+.011f,height+.012f},soot,WAX,.012);
 box(p-X*.014,V{.01f,width,height},zinc,SATIN,.004);
 box(p-X*.017,V{.01f,width-.004f,height-.004f},ink,TYRE,.004);
 for(int j=-2;j<3;j++){
  V b=p+V{-.021,0,(height-.019f)*j/4};
  box(b,V{.009f,width-.011f,.004f},ventGrey,BLACKSTEEL,.0017);
  box(b+V{-.004,0,.0013},V{.001f,width-.016f,.0009f},zinc,SATIN,.0002);
 }
 box(p+V{-.026,.01,0},V{.008,.023,.011},soot,BLACKSTEEL,.003);
 box(p+V{-.031,.01,0},V{.002,.021,.002},gun,SATIN,.0006);
}
void control(V p,float r,float a){
 disc(p,X,r+.002,.013,ink,TYRE,36);
 ring(p-X*.006,X,r,.00135,zinc,SATIN,44,7);
 disc(p-X*.013,X,r*.89,.019,soot,BLACKSTEEL,40);
 disc(p-X*.023,X,r*.772,.003,ventGrey,WAX,38);
 for(int j=0;j<28;j++)disc(p+arcPoint(tau*j/28)*r*.89-X*.016,X,.0008,.013,soot,WAX,6);
 tube(p+arcPoint(a)*r*.43-X*.025,p+arcPoint(a)*r*.826-X*.025,.0012,bright,SATIN);
}
void centre(){
 // Twin vents, square switch bank, two-knob radio and three rotary controls.
 box(V{.351,0,1.055},V{.207,.276,.402},jet,NAPPA,.021);
 box(V{.244,0,1.057},V{.028,.255,.373},slate,WAX,.011);
 for(float s:{-1.f,1.f})vent(V{.229f,s*.059f,1.18},.109,.079);
 box(V{.227,0,1.102},V{.016,.226,.049},ink,TYRE,.006);
 for(int j=-3;j<=3;j++){
  V p={.215,j*.0305f,1.104f};
  box(p,V{.016,.027,.039},j==0?V{137,17,14}:slate,BLACKSTEEL,.003);
  if(!j){
   V a=p-X*.009+Z*.009,b=p-X*.009-Z*.006-Y*.008,c=b+Y*.016;
   tube(a,b,.0012,bright,BASIC);tube(b,c,.0012,bright,BASIC);tube(c,a,.0012,bright,BASIC);
  }else{
   V a=p-X*.0082;
   if(abs(j)==3){
    for(int m=-1;m<=1;m++)tube(a+Y*.004*m-Z*.004,a+Y*.004*m+Z*.004,.00064,nickel,BASIC);
    tube(a+Y*.008-Z*.005,a-Y*.008-Z*.005,.00076,nickel,BASIC);
   }else if(j==-2){
    ring(a,X,.005,.00083,nickel,BASIC,18,5);tube(a,a+Z*.008,.00072,nickel,BASIC);
   }else{
    for(float s:{-1.f,1.f}){
     tube(a+Z*.005*s-Y*.006,a+Z*.005*s+Y*.006,.00067,nickel,BASIC);
     for(float t:{-1.f,1.f})box(a+Y*.006*t+Z*.005*s,V{.001,.002,.004},nickel,BASIC);
    }
    tube(a+Z*.006,a-Z*.006,.00067,nickel,BASIC);
    disc(a-X*.001+Z*.005*(j==2?1:j==-1?-1:0),X,.0025,.001,bright,BASIC,9);
   }
  }
 }
 box(V{.221,0,1.044},V{.018,.235,.056},ink,BLACKSTEEL,.004);
 box(V{.211,0,1.05},V{.004,.137,.018},V{14,22,22},WAX,.002);
 for(int j=-3;j<=3;j++)box(V{.21,.019f*j,1.028},V{.008,.015,.008},ash,BLACKSTEEL,.002);
 for(float s:{-1.f,1.f})control(V{.21f,s*.096f,1.045f},.013,1.4);
 for(int i=-1;i<=1;i++){
  V p=V{.222f,i*.079f,.966f};
  control(p,.024,1.78f+i*.53f);
  for(int j=0;j<=12;j++){
   V a=arcPoint(-.692+j*.379);
   tube(p-X*.002+a*.029,p-X*.002+a*(j%3?.031f:.034f),.00103,(i||j==6)?bright:(j<6?red:blue),BASIC);
  }
 }
 box(V{.225,0,.89},V{.021,.223,.052},ink,TYRE,.006);
 box(V{.214,0,.891},V{.008,.205,.044},slate,WAX,.003);
 box(V{.209,0,.901},V{.005,.104,.003},zinc,SATIN,.001);
 // Transmission tunnel with pleated shift boot, selector and auxiliary lever.
 box(V{-.073,0,.655},V{.859,.274,.261},slate,WOVEN,.052);
 box(V{-.059,0,.771},V{.723,.245,.046},jet,WAX,.019);
 box(V{.082,0,.794},V{.21,.193,.018},gun,SATIN,.008);
 box(V{.082,0,.803},V{.204,.18,.016},soot,WAX,.008);
 for(int i=0;i<7;i++){
  float r=.074f-.008f*i;
  box(V{.092f-i*.002f,0,.813f+i*.009f},V{1.86f*r,2*r,.017},jet,WAX,.008);
 }
 tube(V{.082,0,.844},V{.063,0,.99},.012,gun,BLACKSTEEL);
 ball(V{.064,0,.99},V{.034,.029,.041},slate,WAX,38,.887);
 ring(V{.064,0,1.004},Z,.03,.0013,zinc,SATIN,38,5);
 tube(V{-.077,.063,.79},V{-.111,.063,.869},.008,gun,BLACKSTEEL);
 ball(V{-.111,.063,.869},V{.021,.02,.024},soot,WAX,22);
 box(V{-.311,0,.843},V{.271,.192,.133},sand,PATINA,.039);
}
void binnacle(){
 box(V{.374,.409,1.204},V{.211,.448,.168},jet,WAX,.046);
 box(V{.266,.409,1.204},V{.044,.429,.153},slate,WAX,.018);
 box(V{.243,.409,1.204},V{.008,.411,.138},ink,TYRE,.0035);
 // Arched instrument visor continued forwards into the crash pad.
 for(int i=0;i<56;i++){
  float h=(i-28)/28.f,k=(i-27)/28.f;
  auto profile=[](float d){return V{.222f,.409f+d*.229f,1.205f+.102f*powf(max(.00001f,1-d*d),.24f)};};
  V a=profile(h),b=profile(k);
  tube(a,b,.007,soot,WAX);
  quad(a,b,b+V{.234,0,-.045},a+V{.234,0,-.045},slate,NAPPA);
  quad(a,b,V{b.x+.024f,b.y,b.z-.011f},V{a.x+.024f,a.y,a.z-.011f},jet,TYRE);
 }
 const float yy[]={.574,.507,.405,.28},r[]={.029,.032,.066,.049},phi[]={2.95,1.05,3.98,3.98};
 int art[]={3,2,1,0};
 for(int j=0;j<4;j++){
  V p={.235f,yy[j],1.212f};
  disc(p,X,r[j]+.0035,.014,ink,BLACKSTEEL,54);
  ring(p-X*.008,X,r[j],.0017,gun,SATIN,54,6);
  faceUV(p-X*.009,-Y*(r[j]-.001f),Z*(r[j]-.001f),4+1024*art[j],2052,1015,1015,DIAL,bright*.41);
  V a=arcPoint(phi[j]);
  tube(p-X*.011-a*.004,p-X*.011+a*r[j]*.85,.00094,V{207,126,69},BASIC);
  disc(p-X*.012,X,.004,.006,gun,BLACKSTEEL,18);
 }
}

void wheelCabin(){
 tube(V{.326,.416,1.04},V{.094,.416,1.132},.055,soot,TYRE);
 tube(V{.167,.446,1.117},V{.151,.606,1.15},.008,jet,BLACKSTEEL);
 box(V{.148,.602,1.15},V{.024,.066,.023},slate,WAX,.01);
 Place wheelSeat(V{.082,.416,1.134},Y,.316);
 ring(O,X,.177,.018,jet,WAX,104,14);
 ring(O-X*.005,X,.161,.0015,V{100,69,55},STRAP,91,5);
 for(int j=0;j<90;j++){
  float f=tau*j/90;
  tube(arcPoint(f)*.163-X*.011,arcPoint(f+.04)*.163-X*.011,.00077,zinc,TWEED);
 }
 for(float phi:{.12f,3.023f,4.24f,5.18f}){
  Place spoke(O,X,phi);box(Y*.107,V{.031,.137,.037},slate,WAX,.014);
  box(Y*.128-X*.016,V{.003,.062,.007},gun,SATIN,.0014);
 }
 box(O,V{.067,.181,.126},jet,WAX,.031);
 box(-X*.023,V{.032,.164,.107},slate,WAX,.015);
 lockup(-X*.044,-Y,Z,.0315);
}
void cabin(){
 footwell();
 box(V{.492,0,1.133},V{.308,1.508,.234},slate,NAPPA,.044);
 box(V{.496,0,1.232},V{.335,1.535,.06},jet,NAPPA,.026);
 for(float s:{-1.f,1.f}){
  box(V{.4f,.447f*s,1.138},V{.176,.621,.192},slate,WAX,.019);
  box(V{.395f,.45f*s,.987},V{.144,.581,.112},dune,PATINA,.016);
  box(V{.316f,.447f*s,1.053},V{.013,.61,.016},jet,TYRE,.005);
  box(V{.309f,.447f*s,1.054},V{.003,.605,.005},nickel,SATIN,.001);
  box(V{.331f,.747f*s,1.122},V{.097,.031,.208},jet,NAPPA,.012);
  vent(V{.303f,s*.685f,1.149},.091,.103);
 }
 box(V{.319,-.451,.989},V{.016,.438,.098},sand,PATINA,.007);
 box(V{.308,-.451,1.016},V{.009,.095,.017},jet,BLACKSTEEL,.004);
 tube(V{.244,-.595,1.135},V{.244,-.26,1.135},.014,ash,WAX);
 for(float y:{-.595f,-.26f}){
  box(V{.282,y,1.135},V{.077,.026,.032},ash,BLACKSTEEL,.009);
  box(V{.306,y,1.135},V{.022,.032,.047},zinc,SATIN,.004);
 }
 // Ignition socket, fascia details and lamp selector below the instrument hood.
 disc(V{.307,.188,1.085},X,.022,.031,gun,SATIN,40);
 disc(V{.288,.188,1.085},X,.016,.009,slate,WAX,28);
 box(V{.281,.188,1.085},V{.006,.019,.004},ink,TYRE,.001);
 control(V{.307,.674,1.078},.021,1.41);
 centre();binnacle();wheelCabin();
}
