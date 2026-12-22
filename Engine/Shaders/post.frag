uniform sampler2D source;
uniform sampler2D sunDepth;
in vec2 uv;
out vec4 result;
uniform float blend;
vec4 sampleAt(vec2 coord){return textureLod(source,coord,0.);}
void main(){
 vec2 q=(uv-.5)*vec2(1.,.5625)/C[1].w;
 vec3 ray=C[3].xyz+C[1].xyz*q.x+C[2].xyz*q.y;
 vec4 orig=sampleAt(uv);float d=orig.a;
 vec2 px=1./vec2(textureSize(source,0));
 float blur=clamp(abs(d-focus)/max(d,.001)*C[2].w*C[1].w*1.59,px.x*.46,.014);
 float lensMip=clamp(log2(blur/px.x*.25),0.,3.8);
 vec3 rgb=orig.rgb,glow=vec3(0);float oc=0.,weight=1.;
 vec2 dir=vec2(1,0);
 for(int i=1;i<=16;i++){
 dir=mat2(-.73737,.67549,-.67549,-.73737)*dir;
 vec2 o=dir*vec2(1.,1.77778);float f=float(i)/16.;
 vec4 s=textureLod(source,uv+o*blur*sqrt(f),lensMip);float w=smoothstep(-.17,-.003,(s.w-d)/max(.01,d));
 rgb+=s.rgb*w;weight+=w;
 vec4 b=sampleAt(uv+o*(.002+f*f*.029));float gap=(d-b.a)/max(d,.01);
 oc+=smoothstep(.001,.012,gap)*(1.-smoothstep(.03,.16,gap));
#include "bloom"
 }
 rgb=rgb/weight*exp(-oc*.106)+glow*.005;
 vec3 halo=.42*textureLod(source,uv,3.).rgb+.33*textureLod(source,uv,5.).rgb+.25*textureLod(source,uv,7.).rgb;
 rgb+=min(vec3(2.),halo)*.091;
#include "effects"
 float aspect=dot(uv-.5,uv-.5);
 rgb*=1.19-1.43*aspect;
 rgb*=vec3(1.055,1.,.959);
 rgb=mix(rgb,vec3(dot(rgb,vec3(.2126,.7152,.0722))),.092);
 
 rgb=clamp((rgb*(2.51*rgb+.03))/(rgb*(2.43*rgb+.59)+.14),0.,1.);
 rgb=pow(rgb,vec3(.464));
 rgb+=(hash(gl_FragCoord.xy+fract(T)*239.)-.5)*.017;
#include "transition"
 result=vec4(rgb,blend);
}
