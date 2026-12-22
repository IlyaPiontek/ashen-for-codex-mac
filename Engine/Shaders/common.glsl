#version 330
uniform vec4 C[18];
#define eye C[0].xyz
#define focus C[0].w
#define S int(C[4].x)
#define T C[4].w
#define power C[7].x
#define sat(x) clamp(x,0.,1.)
#include "lighting"
float span(){return clamp(focus*1.04,.17,6.7);}
vec3 shadowpos(vec3 p,int ix){
 vec3 l=keydir(ix),r=normalize(cross(l,vec3(0,0,1))),u=cross(r,l);
 vec3 d=p-eye-C[3].xyz*focus;
 return vec3(vec2(dot(d,r),dot(d,u))/span(),-dot(d,l)*.071);
}
float hash(vec2 p){vec3 a=fract(p.xyx*.1031);a+=dot(a,a.yzx+33.33);return fract((a.x+a.y)*a.z);}
float noise(vec2 p){vec2 a=floor(p),b=fract(p);b=b*b*(3.-2.*b);return mix(mix(hash(a),hash(a+vec2(1,0)),b.x),mix(hash(a+vec2(0,1)),hash(a+1.),b.x),b.y);}
float sq(float a){return a*a;}
