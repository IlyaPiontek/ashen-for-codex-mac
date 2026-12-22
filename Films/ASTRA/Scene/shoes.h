// The last is a stack of continuous horizontal outlines. Dimensions in metres.
// Both the trouser hem and the leather shaft use these ankle coordinates.
struct ShoePose {
 V base;float yaw,pitch,bank;
 V axis(V p)const{return rot(rot(rot(p,Y,pitch),Z,yaw),X,bank);}
 V pivot()const{return X*(pitch>0?.199f:-.074f);}
 V pt(V p)const{return base+rot(rot(pivot(),Z,yaw),X,bank)+axis(p-pivot());}
};
const V calfskin={79,40,22}, weltEdge={104,62,32};
struct Course{float z,rear,toe,span;};
float powerSign(float a,float e){return copysignf(powf(abs(a),e),a);}
V lastSection(Course s,float angle){
 float x=powerSign(cosf(angle),.811), y=powerSign(sinf(angle),.805);
 float f=.5f+.5f*x;
 float Xp=s.rear+(s.toe-s.rear)*f;
 float waist=1-.174f*pulse(f,.392,.15)+.152f*pulse(f,.761,.187)+.12f*pulse(f,.135,.142);
 float width=s.span*y*(1+(waist-1)*ramp(.098,.198,s.toe));
 return V{Xp,width,s.z};
}
void lastSurface(initializer_list<Course> rows,V tint,int mat,bool bottom=false){
 constexpr int n=64;
 auto at=[&](int i,int j){return lastSection(rows.begin()[clamp(i,0,int(rows.size())-1)],float(j)*tau/n);};
 Vertex a[n],b[n];int count=rows.size();
 for(int i=0;i<count;i++){
  for(int j=0;j<n;j++){
   V p=at(i,j);
   V normal=unit(crossv(at(i,j+1)-at(i,j-1),at(i+1,j)-at(i-1,j)));
   b[j]=point(p,normal,tint,mat);
  }
  for(int j=0;j<n;j++){
   int k=(j+1)%n;
   if(i){tri(a[j],a[k],b[j]);tri(b[j],a[k],b[k]);}
   if(!i&&bottom)tri(b[k],b[j],point(V{.06,0,rows.begin()->z},-Z,tint,mat));
  }
  copy(b,b+n,a);
 }
}
void footwear(const ShoePose& shoe){
 Place rock(shoe.base,X,shoe.bank);Place base(O,Z,shoe.yaw);
 Place roll(shoe.pivot(),Y,shoe.pitch);Place local(-shoe.pivot());
 // One upper runs from the welt into the collar. The trouser surrounds the
 // narrowed shaft above the last eyelet, even during the forward toe roll.
 lastSurface({{.011,-.075,.202,.054},{.014,-.079,.209,.057},{.026,-.079,.211,.058},{.032,-.078,.21,.057}},V{23,18,16},TYRE,true);
 lastSurface({{.029,-.077,.211,.057},{.031,-.079,.212,.059},{.035,-.079,.212,.059},{.038,-.078,.209,.058}},weltEdge,PATINA);
 lastSurface({{.036,-.074,.207,.055},{.042,-.075,.207,.055},{.049,-.075,.206,.055},{.056,-.075,.202,.055},{.064,-.074,.193,.054},{.072,-.073,.176,.053},{.08,-.071,.149,.052},{.087,-.070,.128,.052},{.097,-.069,.113,.052},{.107,-.068,.1,.051},{.12,-.067,.086,.051},{.134,-.064,.075,.05},{.149,-.062,.065,.049},{.161,-.058,.056,.046},{.171,-.055,.052,.045},{.178,-.051,.049,.043}},calfskin,PATINA);
 for(int j=0;j<68;j++){
  float h=tau*j/68;Course edge={.0382,-.077,.21,.0568};
  tube(lastSection(edge,h),lastSection(edge,h+.058),.00068,tanC,STRAP);
 }
 box(V{-.027,0,.008},V{.094,.088,.016},V{25,19,16},TYRE,.006);
 for(int j=0;j<12;j++){
  float x=.056f+j*.0125f;
  box(V{x,0,.007},V{.010f,.1f-.0026f*abs(float(j-5))-.014f*max(0,j-9),.014},jet,TYRE,.0016);
 }
 for(float s:{-1.f,1.f}){
  cable(V{-.073,0,.084},V{-.063,.047f*s,.083},V{-.035,.052f*s,.084},V{-.014,.052f*s,.061},.00094,weltEdge,STRAP);
  cable(V{-.014,.052f*s,.061},V{-.001,.051f*s,.06},V{.031,.049f*s,.086},V{.068,.035f*s,.116},.0011,weltEdge,STRAP);
  for(int j=0;j<5;j++){
   float z=.095f+.012f*j;
   float x[]={.108f,.093f,.08f,.071f,.062f};
   V p={x[j],s*(.026f-.001f*j),z};
   ring(p,unit(V{.81f,.36f*s,.72f}),.0046,.0011,bronze,SATIN,18,6);
   if(j<4){
    V q={x[j+1],-s*(.025f-.001f*j),z+.012f};
    cable(p,p+V{.012,-s*.015f,.005},q+V{.012,s*.017f,.008},q,.00235,jet,WOVEN,13);
   }
  }
 }
}
void trouser(V root,V knee,const ShoePose& shoe,float s){
 V ankle=shoe.pt(V{-.004,0,.157});
 V axis=unit(ankle-knee);
 // The bottom rings are concentric with the boot. Use an extra return
 // inside the turned-up edge so a low camera never sees an open mesh.
 V top=shoe.pt(V{-.003,0,.227});
 V mid=mixv(knee,top,.51);
 V a=shoe.pt(V{-.003,0,.199}),b=shoe.pt(V{-.003,0,.175}),c=shoe.pt(V{-.003,0,.156});
 JointArc arc(root,knee,top,.131f);
 fit({{root+unit(root-knee)*.045,.094,.1},{root,.104,.116},
       {mixv(root,arc.at(-1),.47),.098,.102},
       {mixv(root,arc.at(-1),.82),.085,.087},
       {arc.at(-1),.08,.084},{arc.at(-.5),.078,.081},
       {arc.at(0),.077,.081},{arc.at(.5),.075,.078},{arc.at(1),.074,.074},
       {mixv(arc.at(1),top,.36),.076,.074},
       {mixv(arc.at(1),top,.72),.074,.073},{top,.075,.076},
       {a,.079,.082},{b,.078,.082},{c,.077,.081},{c-shoe.axis(Z)*.005,.077,.081}},
       Y,selvedge,WOVEN,6,2,s*1.41,shoe.axis(-Z));
}

