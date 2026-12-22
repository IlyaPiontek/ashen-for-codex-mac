in vec3 P,N,B,Q;
flat in int m;
uniform sampler2D decal,atlas,depthMap,fillMap,wet;
uniform samplerCube room;
uniform int floorPass;
uniform vec2 viewport;
out vec4 outColor;
const vec3 sky=vec3(.56,.76,1.),gold=vec3(1.,.526,.226);
float lum(vec3 c){return dot(c,vec3(.25,.62,.13));}
float veil(int i,sampler2D map,vec3 normal){
 vec3 proj=.5+.5*shadowpos(P,i);
 float trim=max(abs(proj.x-.5),abs(proj.y-.5));
 if(trim>=.499)return .65;
 float texel=1./float(textureSize(map,0).x);
 float bias=span()*texel*(.12+.32*(1.-abs(dot(keydir(i),normal))));
 float z=proj.z-bias;
 float occlusion=0.;
 vec2 v=vec2(texel,0.);
 float radius=1.5+min(4.5,max(0.,z-textureLod(map,proj.xy,0.).x)*148.);
 for(int j=0;j<12;j++){
  v=mat2(-.73737,.67549,-.67549,-.73737)*v;
  float dz=textureLod(map,proj.xy+v*radius*sqrt((float(j)+.4)/12.),0.).x-z;
  occlusion+=smoothstep(-.7*bias,.67*bias,dz);
 }
 return mix(occlusion/12.,.65,smoothstep(.462,.499,trim));
}
vec3 tiled(int tile,vec2 coord){
 vec2 a=abs(fract(coord*.5)*2.-1.);
 vec2 pos=(vec2(tile%3,tile/3)+.032+.936*a)/3.;
 return textureGrad(atlas,pos,dFdx(coord)*.312,dFdy(coord)*.312).rgb;
}
float soft(float x,float w){return exp(-sq(x/w));}
vec3 bounce(vec3 ray,float r){
 if(hall){
  vec3 hit=(sign(ray)*vec3(7.5,5.7,2.9)+vec3(0,0,2.9)-P)/(ray+.0001);
  vec3 p=P+ray*max(.01,min(hit.x,min(hit.y,hit.z)));
  vec3 reflection=textureLod(room,p-probe,clamp(7.5*r-.6,0.,6.)).rgb;
  vec2 panel=abs(p.y)>5.64?vec2(p.x/15.+.5,1.-p.z/5.9):vec2(p.y/11.4+.5,1.-p.z/5.9);
  vec3 wall=textureLod(decal,clamp(panel,.01,.99)*vec2(.375,.25),r*7.+.7).rgb;
  if(p.z>.05&&p.z<5.68)reflection+=pow(wall,vec3(2.4))*2.4;
  reflection+=sky*soft(ray.z+.005,.022+.18*r)*.75;
  reflection+=gold*soft(ray.z-.16,.045)*smoothstep(.2,.8,ray.x)*1.17;
  return reflection*(.16+.84*power);
 }
 vec3 l=vec3(.042,.049,.057)*(.6+ray.z*.5);
 float w=.021+.25*r;
 l+=sky*(soft(ray.x+.48+.12*ray.z,w)*3.1+soft(ray.z-.56,w)*1.7);
 l+=gold*(soft(ray.y-.36,w*1.6)*1.54+soft(ray.z+.29,w)*.62);
 l+=vec3(.6,.65,.76)*pow(sat(ray.x),6.)*1.84;
 return l;
}
vec3 spec(vec3 n,vec3 v,vec3 l,vec3 f,float r){
 vec3 h=normalize(l+v);
 float nh=sat(dot(n,h)),nl=sat(dot(n,l)),nv=sat(dot(n,v)),vh=sat(dot(v,h));
 float a=max(.052,r*r),g=4.*mix(nv,1.,.5*a)*mix(nl,1.,.5*a)+.02;
 float d=sq(a)/(3.14159*sq(1.-nh*nh*(1.-a*a))+.0000001);
 return nl*mix(f,vec3(1.),pow(1.-vh,5.))*d/g;
}
void main(){
 if(floorPass>0&&(m==5||P.z<.002))discard;
 vec3 e=eye;if(floorPass>0)e.z=-eye.z;
 float depth=dot(P-eye,C[3].xyz);
 vec3 v=normalize(e-P),n=normalize(N);
 if(dot(n,v)<0.)n=-n;
 if(m==20&&Q.z< -10.){
   float r=dot(Q.xy,Q.xy);
   if(r>1.)discard;
   // Same window plane and mullion spacing as the shafts in post.
   float h=P.z+.51*(P.y+5.7);
   float rib=smoothstep(.03,.13,abs(fract(.204*(P.x-.72*P.y))-.5));
   float key=rib*smoothstep(2.94,3.8,h)*(1.-smoothstep(4.81,5.63,h));
   float threshold=soft(P.y-2.68+.21*(P.x+7.),1.13)*soft(P.z-1.12,1.31)
                  *smoothstep(.59,1.51,T)*(1.-smoothstep(-4.,3.,P.x));
   float pool=soft(abs(P.y)-3.14,1.47)*soft(mod(P.x+2.34,4.68)-2.34,1.58);
   float lit=veil(0,depthMap,keydir(0));
   float energy=.046+.082*power+.54*threshold+(.068+.16*power)*pool
               +lit*(.096+key*.55)*(.42+.58*power);
   vec3 tint=B*mix(vec3(.69,.85,1.),vec3(1.,.817,.62),.65*pool*power);
   float core=.85*exp(-5.3*r)+.15*exp(-2.1*r);
   float alpha=sat((-Q.z-20.)*energy*core*(1.-smoothstep(.62,1.,r)));
   outColor=vec4(tint,alpha);return;
 }
 if(m==40){
   float outside=smoothstep(.15,1.92,P.z);
   vec3 tint=mix(vec3(.48,.62,.77),vec3(1.,1.61,2.28),outside);
   outColor=vec4(tint*(.27+(S==1?1.83:.51)*outside),depth);return;
 }
 if(m==28){
   vec3 facade=texture(decal,Q.xy).rgb;
   float window=smoothstep(.21,.56,facade.b);
   vec3 colour=pow(facade,vec3(2.23))*(.177+.63*window+.93*max(0.,facade.r-facade.g));
   colour*=mix(vec3(.017,.036,.065),vec3(.55,.652,.753),power);
   outColor=vec4(colour,depth);return;
 }
 if(m==4||m==31||m==25){outColor=vec4(B*B*(m==4?2.45:m==31?4.:1.),depth);return;}
 if(m>=26&&m<=32){
  vec3 art=texture(decal,Q.xy).rgb;
  if(m==29&&art.r<.18)discard;
  vec3 reflectance=art*art*(B*B*1.34);
  if(m==30)reflectance+=vec3(.003,.005,.009);
  if(m==26)reflectance*=.56;
  if(m==29)reflectance*=.61+.82*soft(dot(n,v)-.83,.11);
  if(m==32&&length((Q.xy*4096.-vec2(2227,627))/627.)>1.015)discard;
  if(m==32)reflectance*=.58+.49*soft(Q.x*9.+v.y*.93-5.,.66);
  if(hall)reflectance*=.014+power*.93;
  outColor=vec4(reflectance,depth);return;
 }
 vec3 dir=abs(n);
 vec2 coords=dir.z>max(dir.x,dir.y)?Q.xy:dir.x>dir.y?Q.yz:Q.xz;
 int tile=m==5?0:m==3?1:m==11?2:m==13?4:m==6?5:m==14?6:m==15?7:m==16||m==8?8:3;
 float freq=m==5?.34:m==6?.85:m==14?2.4:m==15?1.24:m==11?9.:m==16?6.:m==8?2.2:m==13?4.:m==3?3.5:2.;
 vec2 uv=coords*freq;
 vec3 grain=tiled(tile,uv);
 float h=lum(grain);
 float grit=noise(uv*173.)-.5;
 float grime=noise(uv*6.+.42*noise(uv*22.))-.5;
 bool metal=m==1||m==9||m==17||m==13||m==34;
 float rough=m==1?.107:m==2?.142:m==9?.27:m==17?.31:m==5?.37:m==13?.43:m==16?.51:m==3?.41:m==8?.64:m==14?.24:m==20||m==21||m==23?.062:m==34?.175:.72;
 rough=clamp(rough+.057*grit+(m==5?.35:.089)*grime,.045,.93);
 vec3 al=pow(B,vec3(2.13));
 al*=.94+.14*h+.09*grit+.18*grime;
 if(m==3||m==11||m==16||m==8||m==9||m==13||m==34)al*=clamp((h+.03)*(m==3?2.44:m==11||m==16||m==8?5.:2.),.44,1.68);
 if(m==5||m==6||m==14||m==15)al=grain*grain*(m==5?vec3(.33,.36,.4):m==14?vec3(.53,.36,.33):vec3(.67));
 if(m==2){
  float glint=pow(noise(Q.xy*1049.+Q.z*1291.),9.);
  al*=.76+.97*glint;
  n=normalize(n+.019*sin(5.4*P.zxy+P.zzx*.61)+.0017*grain.gbr);
 }
 if(m==33)al*=.25+.75*smoothstep(.27,.44,length(fract(coords*85.)-.5));
 if(m==9||m==34)al*=.86+.25*noise(uv*vec2(8,666));
 if(m==5||m==13||m==16||m==3||m==11||m==8||m==6||m==15){
  vec3 dx=dFdx(P),dy=dFdy(P);
  vec3 tilt=cross(dy,n)*dFdx(h)+cross(n,dx)*dFdy(h);
  float strength=m==5?.024:m==6?.125:m==13?.089:.047;
  n=normalize(n-strength*tilt/(length(tilt)+.000007));
 }
 float nv=sat(dot(n,v)),f=pow(1.-nv,5.);
 vec3 r=reflect(-v,n);
 vec3 k=keydir(0),j=keydir(1);
 float a=veil(0,depthMap,n),b=veil(1,fillMap,n);
 float front=sat(dot(n,k)),fill=sat(dot(n,j));
 vec3 ka=sky*1.54,kb=gold*1.21;
 vec3 ambient=vec3(.118,.136,.164)*(.92+.47*n.z);
 if(hall){
  float z=P.z+.51*(P.y+5.7);
  float bars=.44+.56*smoothstep(.009,.17,abs(fract((P.x-.72*P.y)*.376)-.5));
  ka*=.46+bars*1.16*smoothstep(2.51,3.83,z)*(1.-smoothstep(5.05,6.51,z));
  kb*=.85;
  ambient+=.046;
 }else if(dashboard){
  ka*=.67;kb*=.72;
 }else if(section){
  ka*=1.33;kb*=.72;
 }
 vec3 env=bounce(r,rough);
 vec3 f0=metal?al:vec3(m==2?.064:.036);
 vec3 diffuse=al*(metal?.078:1.);
 vec3 c=diffuse*(ambient+front*ka*a+fill*kb*b);
 c+=spec(n,v,k,f0,rough)*ka*a+spec(n,v,j,f0,rough)*kb*b;
 c+=mix(f0,vec3(1.),f*(1.-rough))*env*(1.-.84*rough)*(.44+.35*a+.21*b);
 if(m==2){
  float edge=sat(.5+.5*cos(r.z*12.+P.z));
  c+=al*(.095+.48*edge)+sky*.072*soft(r.z-.225,.025);
  c+=vec3(.059,.055,.049)*env*pow(1.-nv,2.);
 }
 if(m==2&&hall){
  float lower=1.-smoothstep(.57,1.23,P.z);
  c*=vec3(1.04,.924,.887)*(.93-.38*lower);
  c+=vec3(.119,.141,.182)*soft(r.z-.195,.013+.021*rough);
 }
 if(m==2){
    vec3 rr=reflect(-v,normalize(n+.0095*sin(P.zxy*6.13+P.yxz)));
    float a1=rr.y+.38*rr.x;
    float sheen=soft(rr.z-.246+.096*rr.x,.084)*smoothstep(-.7,.45,a1);
    float band=soft(rr.z-.47+.036*rr.y,.037)*(.55+.45*cos(8.*rr.x));
    float bounceLine=soft(rr.z+.127,.065)*smoothstep(.2,.8,abs(rr.y));
    c*=vec3(.91,.855,.826);
    c+=sky*(.091*sheen+.18*band+.035*bounceLine);
    c+=.026*pow(sat(dot(normalize(vec3(.7,.19,.671)),rr)),6.);
    c*=.69+.31*smoothstep(.36,1.17,P.z);
    float low=soft(rr.z-.026-.017*rr.x,.04);
    float strip=soft(rr.z-.097-.041*rr.x,.022);
    c+=sky*(.059*low+.024*strip)*(.41+.59*soft(rr.y-.52,.4));
    c+=env*.091*smoothstep(.07,.99,1.-nv);
    c+=sky*.085*soft(rr.z-.102-.18*rr.x,.04)*(.34+.68*smoothstep(-.7,.3,rr.y));
    c*=.47+.524*smoothstep(.29,1.16,P.z);
    // Reflected strip windows on the upper turn and warm bounce from the bench.
    float pan=rr.z-.047*rr.x+.023*rr.y;
    float window=soft(pan-.056,.075)*(.28+.72*smoothstep(.12,.49,rr.y));
    float mullion=smoothstep(.01,.08,abs(fract(rr.x*3.1+rr.y*1.72)-.5));
    float flange=soft(pan-.249,.019)*smoothstep(-.1,.65,rr.y);
    c+=sky*(.034*window*(.19+.81*mullion)+.191*flange);
    c+=gold*.069*soft(pan+.187,.02)*smoothstep(.2,.72,rr.x);
    c*=.81+.19*smoothstep(.51,1.33,P.z);
    c+=vec3(.022,.0004,.0002)*soft(P.z-.943,.156)*abs(n.y);
 }
 if(m==39){
    float h=length(Q.yz);
    float grooves=sin(Q.y*825.+6.*Q.z);
    float seam=abs(fract(Q.y*33.+.5)-.5);
    float r2=smoothstep(.042,.051,h);
    float shell=1.-smoothstep(.078,.124,h);
    float opt=soft(h-.117,.004)+.27*soft(h-.102,.018);
    c=vec3(.018,.021,.027)+max(env-.074,vec3(0.))*(.027+.111*r2)*(.66+.34*grooves);
    c*=.64+.31*cos(Q.y*152.);
    c+=opt*sky*(.022+.121*abs(sin(53.*Q.z)));
    c+=gold*.102*soft(h-.026,.0015)+sky*.41*soft(Q.z-.035,.003)*soft(Q.y,.015);
    c+=r2*vec3(.079,.088,.086)*pow(.51+.49*grooves,5.);
    c+=sky*.05*soft(abs(Q.z)-.079,.009)*r2;
    c*=.66+.34*smoothstep(.003,.051,seam);
    c=mix(c,env*.125+vec3(.025,.027,.029),1.-smoothstep(.021,.022,h));
    c+=vec3(.08)*soft(h-.022,.0009);
    float line=atan(Q.y,Q.z);
    c+=sky*(.147+.127*sin(59.*line))*soft(h-.106,.004);
    c+=gold*.5*soft(Q.z-.011,.004)*soft(Q.y,.011);
    c+=sky*(soft(Q.z+.052+.13*Q.y,.004)+.37*soft(Q.z+.072,.001))*.104;
    c+=sky*sat(.55+grooves*.42)*.067*smoothstep(-.071,.124,Q.z);
    c+=vec3(.126)*soft(abs(Q.y)-.039,.001);
    c*=.81+.19*smoothstep(.02,.07,h);
 }
 if(m>=35&&m<=38){
    float hide=m==35?1.:0.;
    vec2 l=uv*(m==37?572.:m==36?664.:811.);
    if(m==37 && Q.x>=0. && Q.x<=.0151 && Q.y>=0. && Q.y<=.0971)
       l=Q.xy*vec2(19300.,5320.);
    float leather=noise(l+.7*noise(l*.43))-.5;
    float fibre=noise(l*vec2(.26,.94)+noise(l*.125))-.5;
    float g=m==37?fibre:leather;
    c=al*(.127+.681*a*front*ka+.73*b*fill*kb)*(.95+.22*grime+.34*g+.23*fibre);
    c+=mix(vec3(.005),sky*.109,pow(1.-nv,3.))*(.591+.127*g);
    c+=env*(.0045+.006*g+.013*hide)+spec(n,v,k,vec3(.034),.534+.108*g)*ka*a;
    if(m==37){
      // A low-contrast rippled weave and a broad fibre sheen. A sharp
      // specular lobe reads as hard plastic on the moving joints.
      float threads=.37*noise(l*.24)+.63*noise(l*vec2(.65,1.3));
      float grazing=pow(1.-nv,2.38);
      vec3 diffuseFabric=al*(vec3(.245,.263,.277)+.58*ka*a*front+.57*kb*b*fill);
      vec3 tint=mix(vec3(.58,.73,.96),vec3(.98,.79,.64),.33*b*fill);
      c=(diffuseFabric+.003+(.006+.019*grazing)*tint*(.27+.54*a+.39*b))*(.77+.49*threads+.17*fibre);
      c+=.0014*env+.19*spec(n,v,k,vec3(.023),.747)*ka*a;
    }
 }
 if(m==20){
   c=env*(.132+f*.69)+vec3(.003,.007,.012);
   outColor=vec4(c*(hall?.18+.82*power:.37),dashboard?.18:clamp(.39+.62*f,0.,.93));return;
 }
 if(m==5){
  float water=smoothstep(-.21,.19,grime+.5*h-.19);
  vec2 shift=(vec2(h,grit*.39+.4)-.4)*vec2(.012,.029);
  vec3 mirror=textureLod(wet,gl_FragCoord.xy/viewport+shift*(1.-.82*water),3.7-2.67*water).rgb;
  c=c*(.48-.12*water)+mirror*(.052+.41*f)*(.21+.83*water);
  vec2 nearest=abs(P.xy)-vec2(1.2,.7375);
  c*=1.-.96*exp(-dot(nearest*vec2(3.9,5.1),nearest*vec2(3.9,5.1)));
  c*=.14+.86*smoothstep(.9,1.46,max(abs(P.x)*.51,abs(P.y)));
  vec2 seam=abs(fract((P.xy+.43)*.45)-.5);
  c*=.57+.43*smoothstep(.0007,.0025,min(seam.x,seam.y));
 }
 if(m==21)c+=al*(.32+.21*sin(447.*Q.y)+.11*sin(Q.z*609.));
 if(m==23){
  float flute=sin(705.*Q.y+.34*cos(193.*Q.z));
  float fall=length(Q.yz);
  c=env*.48+vec3(.04,.053,.063)*(.84+.44*flute);
  c+=vec3(1.,.74,.44)*C[7].y*(.95+.37*flute+2.5*soft(fall,.075));
 }
 if(hall){
   c*=.56+.44*smoothstep(.04,.73,P.z);
   float pool=exp(-2.3*sq(P.x+.18)-1.5*sq(P.y)-2.4*sq(P.z-1.6));
   c+=diffuse*gold*pool*(S>=7&&S<=10?1.52:.26);
   c*=mix(vec3(.018,.034,.057),vec3(1.),power);
   if(S==1){
      float scatter=soft(P.y-2.67,.67)*soft(P.x+6.,3.1)*smoothstep(.39,1.42,T);
      c+=sky*al*.002;
      if(m==5)c+=vec3(.031,.071,.11)*scatter;
      if(m>=35)c+=sky*.013*scatter*pow(1.-nv,3.);
   }
   if(m==2&&P.z<.74)c*=.82;
   if(P.z<1.6&&P.z>.2&&abs(P.y)<.69&&abs(P.x)<.72)c*=vec3(.6,.584,.576);
   if(m==5){
    float shadow=soft(max(0.,abs(P.x)-1.44),.437)*soft(max(0.,abs(P.y)-.687),.224);
    c*=.81*(1.-shadow*.75);
   }
   if(S==35&&m==5&&P.x>1.91)c+=C[7].y*gold*.21*soft(abs(P.y)-.657,.37+.12*(P.x-2.))*soft(P.x-2.94,1.16);
 }
 if(S==3&&P.x>4.01&&P.z<1.38){
  c+=vec3(.91,.461,.153)*exp(-1.9*length(P-vec3(4.93,.372,1.306)))*(al+.022)*(.68+.32*n.z);
 }
 if(S==2)c+=vec3(.162,.221,.393)*(.039+al)*(.23+.53*sat(n.x));
 if(m==38){
   vec3 tangent=normalize(vec3(.348,-.329,.79));
   float gash=noise(Q.xy*vec2(3641.,1231.)+.62*noise(Q.yx*421.));
   float cloth=noise(Q.xy*vec2(934.,614.)+Q.z);
   float thread=smoothstep(.72,.93,gash);
   float ray=pow(max(0.,dot(n,normalize(tangent+v))),18.);
   c*=vec3(.79,.696,.671)*(.868+.316*gash+.142*cloth);
   c+=vec3(.048,.028,.018)*(.29+.29*cloth+.38*gash)*ray;
   c+=vec3(.011,.009,.006)*thread;
   c+=sky*.015*max(0.,n.z)*(.43+.4*gash);
 }
 if(m==38||m==37){
   c+=vec3(.024,.031,.042)*pow(1.-nv,3.)*smoothstep(.01,.3,rough);
 }
 if (S>=7&&S<=12&&abs(P.y)<.756&&P.x>-.61&&P.x<.641&&P.z>.454&&P.z<1.6) {
    vec3 bounced=al*vec3(1.,.817,.661);
    float cabinlight=soft(P.x-.159,.458)*soft(P.z-1.11,.38);
    float entry=soft(P.x-.394,.252)*soft(P.z-.715,.194);
    float facing=.31+.62*sat(dot(n,normalize(vec3(-.84,.22,.52))));
    c+=bounced*facing*(.302*cabinlight+.51*entry);
    c+=vec3(.009,.011,.014)*facing*cabinlight+.0016*vec3(1.,.87,.79);
    if(m==9&&P.x>.337&&P.z<.82) c+=vec3(.056,.05,.043)*facing;
 }
 if (S==12&&m==16&&P.z>1.17)c=mix(c,vec3(.014,.014,.017)+.008*grit,.72);
 if (S==10 && m==38) {
    c+=vec3(.039,.025,.014)*(.27+.67*sat(dot(n,normalize(vec3(.26,.65,.79)))))+sky*.006*pow(1.-nv,2.);
 }
 if((S==5||S==8||S==9)&&m==35&&B.r<.36){
    c+=vec3(.031,.017,.007)*(.24+.67*sat(dot(n,normalize(vec3(.39,.55,1.)))))+sky*.004*pow(1.-nv,2.);
 }
 if(section){
   c+=C[5].x*vec3(.117,.44,1.25)*soft(length(P-vec3(.0,0.,1.02)),.29);
   c+=C[5].y*vec3(.938,.19,.012)*soft(length(P-vec3(.0,.0,.93)),.67)*(.21+lum(al)*1.22);
 }
 outColor=vec4(c,depth);
}
