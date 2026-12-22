#include <metal_stdlib>
using namespace metal;
struct Vert {float4 p,n,c,l;};
struct Pose {float3 x,y,z,o;};
struct View {float4 eye,r,u,f,info,fx,plane;};
struct Out {float4 pos [[position]];float3 p,n,c,l,localN;int m [[flat]];};
float4 shadowCoord(float3 p){
 float3 light=normalize(float3(-.72,-.52,1)),a=normalize(cross(light,float3(0,0,1)));
 return float4(dot(p,a)*1.41,dot(p,cross(a,light))*1.41,.56-dot(p,light)*.36,1);}
vertex float4 caster(uint i [[vertex_id]],device const Vert *verts [[buffer(0)]],constant Pose& t [[buffer(2)]]){
 float3 p=verts[i].p.xyz;
 return shadowCoord(t.o+t.x*p.x+t.y*p.y+t.z*p.z);}
vertex Out project(uint i [[vertex_id]],device const Vert *verts [[buffer(0)]],constant View& cam [[buffer(1)]],constant Pose& t [[buffer(2)]]){
 Vert v=verts[i];float3x3 R=float3x3(t.x,t.y,t.z);
 float3 p=R*v.p.xyz+t.o;int m=int(v.p.w);
 if(m==15&&v.l.w>1.)p.z+=sin(cam.info.w*(1.9+v.l.w)+v.l.w*53.)*.011;
 float3 proj=p;
 if(cam.info.z==1.)proj.z=-p.z;
 if(cam.info.z==2.)proj-=2.*cam.plane.xyz*(dot(cam.plane.xyz,p)-cam.plane.w);
 float3 d=proj-cam.eye.xyz;
 float z=dot(d,cam.f.xyz);
 return {float4(dot(d,cam.r.xyz)*cam.info.x,dot(d,cam.u.xyz)*cam.info.y,z*1.00013-.0015,z),p,R*v.n.xyz,v.c.rgb/255.,v.l.xyz,v.n.xyz,m};}
float hash(float2 v){float3 p=fract(v.xyx*.1031);p+=dot(p,p.yzx+33.33);return fract((p.x+p.y)*p.z);}
float3 environment(float3 r,float3 p){
 float3 e=mix(float3(.04,.022,.012),float3(.37,.24,.13),smoothstep(-.4,.51,r.z));
 float2 t=r.xz/max(abs(r.y),.1);
 if(r.y>.1&&abs(t.x)<1.9&&abs(t.y-.56)<.48)e+=float3(.44,.8,1.98)*smoothstep(.012,.036,min(abs(fract(t.x*6.)-.5),abs(fract(t.y*5.)-.5)));
 for(int i=0;i<8;i++){
 float a=float(i)*2.399;
 float3 l=normalize(float3(.18+.71*cos(a),.73+.71*sin(a),.48+.034*float(i))-p);
 e+=float3(6.,3.1,1.12)*pow(saturate(dot(l,r)),560.);}
 return e;}
float3 beam(float3 n,float3 v,float3 l,float3 color,float3 albedo,float rough,float metal){
 float3 h=normalize(v+l);float nh=saturate(dot(n,h)),nl=saturate(dot(n,l)),nv=saturate(dot(n,v));
 float a=rough*rough,b=a*a,k=(rough+1.)*(rough+1.)*.125;
 float D=b/(3.14159*pow(nh*nh*(b-1.)+1.,2.));
 float G=.25/((nv*(1.-k)+k)*(nl*(1.-k)+k));
 float3 F=mix(mix(float3(.04),albedo,metal),float3(1),pow(1.-saturate(dot(h,v)),5.));
 return color*nl*(albedo*(1.-metal*.9)+D*G*F);}
fragment float4 shade(Out s [[stage_in]],constant View& cam [[buffer(1)]],
 texture2d<float> wrap [[texture(0)]],texture2d<float> oak [[texture(1)]],texture2d<float> rug [[texture(2)]],texture2d<float> atlas [[texture(3)]],depth2d<float> shadows [[texture(4)]],texture2d<float> bounce [[texture(5)]]){
 constexpr sampler tex(address::repeat,filter::linear,mip_filter::linear,max_anisotropy(4));
 constexpr sampler cmp(coord::normalized,address::clamp_to_edge,filter::linear,compare_func::less_equal);
 if((cam.info.z==1.&&s.p.z<.001)||(cam.info.z==2.&&dot(cam.plane.xyz,s.p)<cam.plane.w+.0003))discard_fragment();
 constexpr sampler planar(filter::linear,address::clamp_to_edge);
 float2 screenUV=s.pos.xy/float2(bounce.get_width()*2,bounce.get_height()*2);
 int m=s.m;float3 p=s.p,n=normalize(s.n),v=normalize(cam.eye.xyz-p),q=s.l;
 if(dot(n,v)<0)n=-n;
 float3 a=abs(s.localN);
 float2 uv=a.z>max(a.x,a.y)?q.xy:a.x>a.y?q.yz:q.xz;
 float3 base=pow(max(s.c,float3(.001)),float3(2.2));
 float rough=.64,metal=0.,grain=0.;
 if(m==18||m==19){
 float2 skinUV=uv*17.;
 float micro=atlas.sample(tex,float2(.51,.01)+.47*fract(skinUV),gradient2d(dfdx(skinUV)*.47,dfdy(skinUV)*.47)).r;
 grain=micro*.71;rough=m==18?.61:.38;
 if(m==18){
 float freckle=hash(floor(uv*520.));
 float mottled=atlas.sample(tex,float2(.51,.01)+.47*fract(uv*3.)).r;
 base*=float3(.74,.58,.55)+mottled*float3(.26,.39,.45);
 base*=1.-.28*smoothstep(.981,1.,freckle);
 }
 base*=.87+.18*micro;
 }
 if(m==20||m==21)uv=q.xy;
 if(m==20)m=1;
 if(m==21)m=2;
 if(m==1){
 float2 w=uv*3.1;
 float3 b=wrap.sample(tex,w).rgb;
 base=b*.87;metal=smoothstep(.06,.3,b.g)*.79;rough=.54-.28*metal;
 grain=dot(b,float3(.76,.18,.06));}
 if(m==2||m==3||m==8||m==9||m==13||m==17){
 float2 ofs=m==8?float2(0,.5):m==9?float2(.5,.5):m==3?float2(.5,0):float2(0);
 float2 w=uv*(m==3?5.8:m==8||m==9?3.6:10.);
 float3 b=atlas.sample(tex,ofs+.01+.48*fract(w),gradient2d(dfdx(w)*.48,dfdy(w)*.48)).rgb;
 grain=b.g;
 if(m==2){base=b;metal=.59;rough=.32;}
 else if(m==13||m==17){
 float2 loop=uv*float2(380.,250.);
 float rib=cos(6.283*(loop.x+.22*sin(loop.y*6.28)));
 base*=(.55+.97*b.g)*(.9+.12*rib);grain+=.16*rib; }
 else base*=b;
 }
 if(m==4){
 float2 w=uv*float2(.81,1.32)+floor(q.y/.138+.5)*.167;
 float3 b=oak.sample(tex,w).rgb;grain=b.r;
 base*=b*.71;rough=.255+.19*b.r;}
 if(m==5){base=rug.sample(tex,(q.xy+float2(1.45,1.187))/float2(2.27,1.93)+.5).rgb;grain=base.r;rough=.91;}
 if(m==6){metal=.89;rough=.215;}
 float3 dx=dfdx(p),dy=dfdy(p),u=cross(dy,n),w=cross(n,dx);
 float det=dot(dx,u);
 float3 g=(dfdx(grain)*u+dfdy(grain)*w)*sign(det)/max(abs(det),1e-12);
 n=normalize(n-clamp(g*(m==4?.0002:.00049),-.21,.21));
 float3 r=reflect(-v,n);
 float edge=pow(1.-saturate(dot(n,v)),4.);
 if(m==7)return float4(float3(13,5.6,1.3)*(p.z>.32?cam.fx.x:1.)+.035,1);
 if(m==14)return float4(float3(2.45,1.21,.48)*(p.x<0?cam.fx.y:cam.fx.z)*(.95+.05*cos(atan2(q.x,q.y-1.04)*64.))+.046,1);
 if(m==16){
 float sky=smoothstep(.03,2.4,q.z);
 float branches=smoothstep(.1,.24,abs(sin(q.x*12.+.46*sin(q.z*5.+sin(q.x*8.)))));
 return float4(float3(.04,.087,.17)*(.72+.18*sky+.1*hash(floor(q.xz*130.)))*(.51+.49*branches),1);}
 if(m==12&&cam.info.z== -2.)return float4(bounce.sample(planar,screenUV).rgb*.86+.036,1);
 if(m==11||m==12){
 float3 c=environment(r,p);
 return float4(c*.87+.033,m==12?1.:min(.94,.047+edge*.84+dot(c,float3(.032))));}
 float3 sm=shadowCoord(p).xyz;float2 st=sm.xy*float2(.5,-.5)+.5;
 float sh=0;
 for(int k=0;k<8;k++){float t=float(k)*2.4;sh+=shadows.sample_compare(cmp,st+float2(cos(t),sin(t))*(.00048+.00023*float(k)),sm.z-.00059);}
 sh=mix(sh*.125,1.,smoothstep(.46,.51,max(abs(st.x-.5),abs(st.y-.5))));
 float3 key=normalize(float3(-.72,-.52,1));
 float3 col=beam(n,v,key,float3(1.06,.68,.39)*(.09+.91*sh),base,rough,metal);
 col+=base*float3(.083,.088,.116)*(.81+.19*n.z);
 col+=beam(n,v,normalize(float3(.6,.95,.42)),float3(.21,.32,.49),base,rough,metal);
 for(int j=0;j<4;j++){
 float3 l=(j==0?float3(-.34,.056,.39):j==1?float3(.37,.068,.418):j==2?float3(-.245,-.177,.23):float3(-.122,-.55,.37))-p;
 float f=(j==2?cam.fx.w*.019:j==3?.115:.037*cam.fx.x)/(dot(l,l)+(j==2?.003:.028));
 col+=beam(n,v,normalize(l),float3(1,.54,.212)*f,base,rough,metal);}
 if(m==6||m==2||m==4||metal>.1)col+=environment(r,p)*mix(float3(.021),base,metal)*(.31+edge);
 if(m==18||m==19){
 col+=base*float3(.26,.193,.18)*(.6+.4*edge);
 col+=float3(.081,.022,.009)*pow(1.-saturate(dot(n,v)),2.);
 col*=float3(.70,.82,.96);}
 if(m==10)col+=base*float3(.21,.25,.081);
 if(m==2)col*=.73;
 if(m==1&&p.z>.29&&p.z<.30)col*=.87;
 if(m==1&&p.z<.022)col*=.64;
 if(m==1&&p.y<-.148&&p.z<.255)col*=1.-.39*exp(-abs(p.z-.244)*58.);
 if(m==4)col*=float3(.92,.9,.88);
 if(m==15)col+=float3(.24,.27,.34);
 if(m==4&&p.z<.001&&cam.info.z==0.){
 float2 off=n.xy*.052;
 float3 refl=bounce.sample(planar,screenUV+off).rgb;
 col=mix(col,refl,float3(.093+.22*edge));}
 if(m==4&&p.z<.016){
 col*=1.-.7*exp(-length(max(abs(p.xy-float2(-.472,.217))-float2(.113,.113),0.))*23.);
 col*=1.-.7*exp(-length(max(abs(p.xy-float2(.495,.167))-float2(.123,.11),0.))*23.);
 col+=float3(.13,.049,.008)*exp(-length((p.xy-float2(-.211,-.16))*float2(23.,7.)))*cam.fx.w;
 float d=length(max(abs(p.xy)-float2(.204,.15),0.));
 col*=1.-.84*exp(-d*33.);
 col*=1.-.56*exp(-length((p.xy-float2(0,-.191))*float2(20,66)));
 }
 if(m==1&&cam.fx.w>.5&&p.y<-.148&&p.z<.259)col*=1.-.67*exp(-length(max(abs(p.xz-float2(.013,.072))-float2(.032,.05),0.))*64.);
 if(m==1&&p.y<-.148){
 float seam=min(abs(p.x+.211),abs(p.z-.254));
 col+=float3(1.7,.64,.058)*exp(-seam*810.)*cam.fx.w*smoothstep(.04,.22,p.z)*(1.-smoothstep(-.19,-.02,p.x));}
 if(m==1&&p.z>.29)col*=.57+.43*smoothstep(.02,.17,length(p.xy-float2(0,-.09)));
 col*=mix(1.,.26,smoothstep(.4,2.,length(p.xy)));
 return float4(col,1);}
struct Pixel{float4 p [[position]];float2 uv;};
vertex Pixel screen(uint k [[vertex_id]]){
 float2 uv=float2((k<<1)&2,k&2);
 return {float4(uv*float2(2,-2)+float2(-1,1),0,1),uv};}
fragment float4 develop(Pixel px [[stage_in]],texture2d<float> hdr [[texture(0)]],depth2d<float> depth [[texture(1)]],constant View& cam [[buffer(1)]]){
 constexpr sampler s(filter::linear,address::clamp_to_edge);
 constexpr sampler ns(filter::nearest,address::clamp_to_edge);
 float2 uv=px.uv,aspect=float2(cam.info.x/cam.info.y,1);
 float2 coord=uv-.5;
 float d=.0015/(1.00013-depth.sample(ns,uv));
 float focus=cam.eye.w;
 float blur=min(.015,abs((d-focus)/d)*.006);
 float3 c=hdr.sample(s,uv).rgb,b=0;
 float occ=0.,count=1.;
 float seed=hash(px.p.xy);
 int steps=cam.info.z< -3.?6:12;
 for(int j=0;j<steps;j++){
 float t=2.4*float(j)+seed*6.28;float2 dir=float2(cos(t),sin(t))*aspect*(.13+.93*float(j)/float(steps));
 float3 h=hdr.sample(s,uv+dir*.018).rgb;b+=min(max(h-.79,0.),float3(3.2));
 float z=.0015/(1.00013-depth.sample(ns,uv+dir*.009));
 float diff=(d-z)/d;
 occ+=smoothstep(.002,.016,diff)*(1.-smoothstep(.032,.12,diff));
 if(blur>.0007){c+=hdr.sample(s,uv+dir*blur).rgb;count+=1.;}}
 b*=12./float(steps);occ*=12./float(steps);
 c=(c/count*(1.-occ*.046)+b*.024)*(1.08-.91*dot(coord,coord));
 c=pow(saturate((c*(2.51*c+.03))/(c*(2.43*c+.59)+.14)),float3(.48));
 return float4(c+(seed-.5)*.015,1);}

fragment float4 enlarge(Pixel px [[stage_in]],texture2d<float> image [[texture(0)]]){
 constexpr sampler s(filter::linear,address::clamp_to_edge);
 return image.sample(s,px.uv);}
