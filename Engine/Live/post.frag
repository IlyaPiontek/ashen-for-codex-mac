#version 410
uniform sampler2D frame,depthTex,ui,inset;
uniform int rearOn;
uniform vec2 size;
uniform int underwaterLighting;
uniform float tm,wet,immersion,waterFilm;
out vec4 frag;
float z(vec2 p){return .030002/(1.00003-texture(depthTex,p).r);}
float hash(vec2 p){return fract(52.982*fract(dot(p,vec2(.06711056,.00583715))));}
void main(){
 vec2 uv=gl_FragCoord.xy/size;
 vec3 c=texture(frame,uv).rgb;
 float d=z(uv),occ=0.,seed=hash(gl_FragCoord.xy);
 vec3 bloom=vec3(0);
 for(int i=0;i<16;i++){
 float a=2.4*float(i)+seed*6.28;
 vec2 dir=vec2(cos(a),sin(a));
 float radius=(float(i)+1.)*min(2.,11./d);
 float delta=d-z(uv+dir*radius/size);
 occ+=smoothstep(.012,.13,delta)*(1.-smoothstep(.16,1.25,delta));
 bloom+=max(texture(frame,uv+dir*float(i)*1.6/size).rgb-.96,0.);
 }
 c=c*(1.-occ*.046)+bloom*.033;
 if(rearOn==1){
 vec2 span=.224*min(size.x/16.,size.y/9.)*vec2(16.,9.)/size;
 vec2 p=(uv-vec2(.969,.948))/span+1.;
 if(all(greaterThan(p,vec2(-.011)))&&all(lessThan(p,vec2(1.011)))){
 c=texture(inset,clamp(p,0.,1.)).rgb;
 if(any(greaterThan(abs(p-.5),vec2(.499))))c=vec3(.043,.047,.05);
 if(abs(abs(p.x-.5)-(.28-.29*p.y))<.004&&p.y<.46)c=vec3(1.,.52,.04);
 }}
 
 if(immersion>.0&&underwaterLighting==0){
 vec2 wave=vec2(sin(uv.y*34.+tm*8.),cos(uv.x*27.-tm*6.))*.009;
 vec3 refractCol=texture(frame,uv+wave).rgb;
 float shafts=pow(abs(sin(uv.x*19.+sin(uv.y*6.+tm)+tm*1.4)),4.);
 vec3 fog=vec3(.009,.083,.094)*(.64+uv.y*.7+shafts*.38);
 vec3 sea=mix(fog,refractCol*vec3(.14,.46,.54),.55*exp(-d*.8));
 c=mix(c,sea,immersion);}
 else if(immersion>.0){
 vec2 wave=vec2(sin(uv.y*34.+tm*3.),cos(uv.x*27.-tm*2.))*.0016;
 vec3 sea=texture(frame,uv+wave).rgb;
 c=mix(c,sea,immersion);}
 if(waterFilm>0.){
 vec2 grid=uv*vec2(23.,13.)+vec2(.01,tm*.42);
 float k=hash(floor(grid));
 vec2 off=fract(grid)-.5;
 float rad=length(off*vec2(1.,.72));
 float drop=(1.-smoothstep(.086,.126,rad))*step(.69,k);
 c=mix(c,texture(frame,uv+off*.084).rgb+.26*smoothstep(.065,.121,rad),drop*waterFilm);}
 c=(c*(1.15*c+.12))/(c*(1.04*c+.44)+.108);
 c*=1.1-.72*dot(uv-.5,uv-.5);
 c+=vec3(-.018,.002,.018)*(1.-c);
 c+=(hash(gl_FragCoord.xy+fract(tm)*111.)-.5)*.021;
 vec4 h=texture(ui,vec2(uv.x,1.-uv.y));frag=vec4(c*(1.-h.a)+h.rgb,1);
}
