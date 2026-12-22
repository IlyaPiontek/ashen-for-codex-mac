in vec3 P,N,B,Q;
flat in int m;
uniform sampler2D decal,atlas,depthMap,fillMap,wet;
uniform samplerCube room;
uniform int floorPass;
uniform vec2 viewport;
out vec4 outColor;
float visibility(sampler2D shadow,int ix,float nl){
 vec3 st=shadowpos(P,ix)*.5+.5;
 float border=max(abs(st.x-.5),abs(st.y-.5));
 if(border>.499)return .88;
 vec2 stepSize=1./vec2(textureSize(shadow,0));
 float scale=span()*stepSize.x;
 float z=st.z-.000002-scale*(.115+.28*(1.-nl));
 float blocker=0.;
 for(int i=0;i<4;i++){
 vec2 o=vec2(i%2,i/2)-.5;
 float d=textureLod(shadow,st.xy+o*stepSize*4.,0.).r;
 blocker+=max(0.,z-d);
 }
 float spread=clamp(.85+blocker*(ix==0?10.:46.)/scale,.85,ix==0?5.:9.);
 float result=0.;
 vec2 v=vec2(.8,.6);
 for(int i=0;i<12;i++){
 v=mat2(-.73737,.67549,-.67549,-.73737)*v;
 float d=textureLod(shadow,st.xy+v*(spread*sqrt((float(i)+.5)/12.))*stepSize,0.).r;
 result+=smoothstep(-.116*scale,.07*scale,d-z);}
 return mix(result/12.,.88,smoothstep(.455,.499,border));
}
vec3 environment(vec3 r,float rough){
 vec3 p=exterior?P:probe;
 vec3 t=(mix(PROBE_MIN,PROBE_MAX,step(0.,r))-p)/(r+.00001);
 vec3 dir=p+max(0.,min(t.x,min(t.y,t.z)))*r-probe;
 vec3 env=textureLod(room,dir,clamp(rough*7.9-1.05,0.,7.)).rgb;
 if(!exterior){
  float w=mix(.018,.28,rough);
  float soft=1.-smoothstep(w,w*3.,abs(r.z-.39-.11*r.x));
  float back=1.-smoothstep(w,w*4.,abs(r.x+.28));
  env=env*.27+vec3(.086,.119,.16)*sat(r.z)+vec3(1.69,2.1,2.62)*soft*sat(-r.x)*.69+vec3(1.26,.79,.51)*back*sat(r.z);
 }
 return env;
}
vec3 brdf(vec3 n,vec3 v,vec3 l,vec3 albedo,vec3 f0,float rough,float size){
 float nl=sat(dot(n,l)),nv=sat(dot(n,v));vec3 h=normalize(v+l);
 float nh=sat(dot(n,h)),vh=sat(dot(v,h));
 float a=max(size,rough*rough);
 float ggx=a*a/(3.14159*sq(1.+nh*nh*(a*a-1.))+.00001);
 float g=1./(4.*mix(nv,1.,a*.5)*mix(nl,1.,a*.5)+.01);
 vec3 f=mix(f0,vec3(1),pow(1.-vh,5.));
 return nl*(albedo*(1.-f)+ggx*g*f);
}
vec3 surface(int id,vec2 coord){
 vec2 xy=vec2(id%4,id/4)+.036+.928*abs(fract(.5*coord)*2.-1.);
 return textureGrad(atlas,.25*xy,dFdx(coord)*.23,dFdy(coord)*.23).rgb;
}
void main(){
 if(floorPass>0&&(m==5||P.z<.001))discard;
 vec3 n=normalize(N),cam=eye;if(floorPass>0)cam.z*=-1.;
 vec3 v=normalize(cam-P);if(dot(v,n)<0.)n=-n;
 vec3 k=abs(n);vec2 uv=k.z>max(k.x,k.y)?Q.xy:k.x>k.y?Q.yz:Q.xz;
 int id=m==2?0:m==3?2:m==16?3:m==22||m==9?4:m==1?5:m==13?6:m==17?7:m==5?9:m==6?10:m==21?11:m==8?1:14;
 uv*=m==6?.29:m==5?.34:m==16?1.4:m==22?7.:m==13?4.6:m==3||m==17?4.1:1.75;
 vec3 tex=surface(id,uv);float l=dot(tex,vec3(.3,.55,.15));
 float grain=noise(uv*109.)-.5;
 float stain=noise(uv*4.+noise(uv*21.))-.5;
 bool metal=m==1||m==9||m==22||m==23;
 float rough=m==22?.19:m==1?.27:m==9?.32:m==23?.18:m==2?.123:m==7||m==15||m==20?.063:m==16||m==19?.225:m==5?.355:m==17?.49:m==3?.54:.73;
 rough=clamp(rough+grain*.043+stain*(m==5?.34:.068),.035,.9);
 vec3 albedo=pow(B,vec3(1.96));
 albedo*=clamp(.88+l*.46+grain*.06+stain*(m==5?.55:.15),.47,1.56);
 if(m==16||m==3||m==6||m==5||m==13||m==21||m==17)albedo=mix(albedo,tex*tex*.92,m==16?.92:m==5?.72:m==6?.66:m==13?.18:.36);
 if(m==22||m==9)albedo*=.92+.19*noise(uv*vec2(5,580));
 if(m==14)albedo*=.39+.65*smoothstep(.22,.32,length(fract(uv*31.)-.5));
 if(m==19)albedo*=.93+.26*sin(uv.x*660.);
 if(m==2){
 float flake=pow(noise(uv*383.),8.);
 albedo*=vec3(.58,.68,.78)*(.995+flake*.8);
 rough+=.022*noise(uv*128.);
 }
 if(m==13)albedo*=.78+.38*sin(uv.y*71.)*sin(uv.x*93.)*.31;
 if(m==8)albedo*=.95+.32*noise(uv*21.);
 
 if(m==5||m==6||m==9||m==3||m==13||m==17||m==1){
 vec3 a=dFdx(P),b=dFdy(P);
 vec3 d=normalize(cross(b,n)*dFdx(l)+cross(n,a)*dFdy(l)+n*.0000001);
 n=normalize(n+d*(m==5?.035:m==6?.14:m==3||m==17?.083:m==9?.009:.029)*min(1.,abs(dFdx(l))+abs(dFdy(l))+.34));
 }
 float nv=sat(dot(n,v));vec3 r=reflect(-v,n);
 float fres=pow(1.-nv,5.);
 vec3 f0=metal?albedo*.91:vec3(m==5?.043:m==13?.016:.035);
 vec3 F=mix(f0,vec3(1),fres*(1.-rough));
 vec3 ka=keydir(0),kb=keydir(1);
 float a=visibility(depthMap,0,sat(dot(ka,n))),b=visibility(fillMap,1,sat(dot(kb,n)));
 vec3 sun=vec3(1.56,1.91,2.36),practical=vec3(1.94,1.24,.72);
#include "lights"
 vec3 diffuse=albedo*(metal?.085:1.);
 vec3 ambient=vec3(.234,.298,.37)*(.82+.55*n.z);
 vec3 c=ambient*diffuse;
 c+=sun*a*brdf(n,v,ka,diffuse,f0,rough,.105)+practical*b*brdf(n,v,kb,diffuse,f0,rough,.14);
 vec3 env=environment(r,rough);
 c+=F*env*(.39+.39*a+.22*b)*(1.-rough*.79);
#include "accents"
 if(m==15)c=env*.76;
 if(m==22){
 float phase=P.x*24.+P.z*4.+v.x*3.;
 c=c*.49+vec3(.87,.83,.80)*(.14+.58*pow(.5+.5*cos(phase),5.)+.067*cos(phase*1.84)+.062*grain);}
#include "decals"
 if(m==20){
 c=mix(vec3(.006,.011,.014),env,.152+fres*.42);
#include "glass"

 }
 if(m==5){
 float oil=smoothstep(.32,.68,noise(P.xy*.83+noise(P.xy*3.1)*.52)+l*.35);
 vec2 delta=(vec2(noise(P.xy*11.),noise(P.yx*28.))-.5)*vec2(.004,.012);
 vec3 puddle=textureLod(wet,gl_FragCoord.xy/viewport+delta*(1.2-oil),mix(3.8,1.15,oil)).rgb;
 c=c*.73+puddle*(.027+.27*fres)*(.21+.99*oil);
#include "contact"

 }
#include "grade"
 if(m==4||m==10||m==12){
 c=B*B*(m==12?1.:2.2);
#include "emitters"

 }
#include "spill"
 outColor=vec4(c,m==20?glassOpacity+fres*.55:dot(P-eye,C[3].xyz));
}
