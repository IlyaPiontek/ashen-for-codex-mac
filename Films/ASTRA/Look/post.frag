uniform sampler2D source,sunDepth;
in vec2 uv;
out vec4 result;
uniform float blend;
float gauss(float x){return exp(-x*x);}
float halftone(vec3 col){return dot(col,vec3(.2126,.7152,.0722));}
void main(){
 vec4 raw=textureLod(source,uv,0.);
 float Z=raw.w;
 vec2 sensor=(uv-.5)*vec2(1.,.5625);
 vec3 ray=C[3].xyz+(sensor.x*C[1].xyz+sensor.y*C[2].xyz)/C[1].w;
 float px=1./float(textureSize(source,0).x);
 float coc=clamp(abs(Z-focus)/max(Z,.001)*C[2].w*C[1].w*1.35,.4*px,.021);
 float lod=clamp(log2(coc/px)-2.36,0.,4.1);
 vec2 p=vec2(1.,.0);
 vec3 radiance=raw.rgb;
 float den=1.,ao=0.;
 for(int i=1;i<=19;i++){
   float w=float(i)/19.;
   p=mat2(-.73737,.67549,-.67549,-.73737)*p;
   vec2 axis=p*vec2(1.,1.77778);
   vec4 tap=textureLod(source,uv+axis*coc*sqrt(w),lod);
   float vis=smoothstep(-.216,-.008,(tap.w-Z)/max(Z,.002));
   radiance+=tap.rgb*vis;den+=vis;
   float gap=1.-textureLod(source,uv+axis*(.00068+w*w*.028),0.).w/max(.001,Z);
   ao+=smoothstep(.0012,.012,gap)*(1.-smoothstep(.044,.145,gap));
 }
 radiance*=exp(-.108*ao)/den;
 vec3 glare=textureLod(source,uv,3.).rgb*.24+textureLod(source,uv,5.).rgb*.42+textureLod(source,uv,7.).rgb*.34;
 radiance+=clamp(glare-.09,0.,3.9)*.117;
 if(hall){
  float dust=0.,jitter=hash(gl_FragCoord.xy+fract(T));
  for(int j=0;j<20;j++){
    vec3 loc=eye+ray*min(14.,Z)*(.05*(float(j)+jitter));
    vec3 st=shadowpos(loc,0)*.5+.5;
    float open=step(st.z,textureLod(sunDepth,st.xy,0.).x);
    float h=loc.z+.51*(loc.y+5.7);
    float rib=smoothstep(.03,.13,abs(fract(.204*(loc.x-.72*loc.y))-.5));
    dust+=open*rib*smoothstep(2.94,3.8,h)*(1.-smoothstep(4.81,5.63,h));
  }
  float dist=min(Z,13.);
  radiance*=exp(-.026*dist);
  radiance+=vec3(.43,.58,.72)*(.00042+.00029*dust)*dist*(.13+.87*power);
  if(S==35){
   for(int i=0;i<2;i++){
    vec3 d=C[6+i*2].xyz-eye; vec2 f=sensor-C[1].w*vec2(dot(d,C[1].xyz),dot(d,C[2].xyz))/max(dot(d,C[3].xyz),.02);
    float fall=.013+min(.19,.084/length(d));
    radiance+=vec3(1.,.675,.378)*C[7].y*(.51*gauss(length(f)/fall)+.067*exp(-abs(f.y)*311.-abs(f.x)*6.)+.039*gauss(length(f)/(4.*fall)));
   }
  }
 }
 float time=C[4].y;
 float vig=sq(length(sensor));
 radiance*=mix(vec3(.79,.858,.991),vec3(1.13,1.067,1.006),smoothstep(.012,.39,halftone(radiance)));
 radiance*=1.29*exp(-2.01*vig);
 float intensity=halftone(radiance);
 radiance=mix(vec3(intensity),radiance,.916);
 radiance*=mix(vec3(.919,.983,1.061),vec3(1.09,1.015,.927),smoothstep(.025,.56,intensity));
 vec3 x=max(vec3(.0),radiance-.0025);
 vec3 film=clamp((x*(2.2*x+.084))/(x*(2.16*x+.674)+.135),0.,1.);
 film=pow(film,vec3(.464));
 film+=.015*(hash(gl_FragCoord.xy+fract(T*7.)*177.)-.5);
 if(S==1)film*=smoothstep(0.,.39,time);
 if(S==20||S==31)film*=1.-smoothstep(.68,.999,C[4].z);
 if(S==21||S==32)film*=smoothstep(0.,.24,time);
 if(S==35)film*=1.-smoothstep(8.43,8.99,time);
 if(S==36)film*=smoothstep(0.,.82,time)*(1.-smoothstep(4.21,5.92,time));
 result=vec4(film,blend);
}
