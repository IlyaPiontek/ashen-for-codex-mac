#version 410
layout(location=0)in vec4 position;
layout(location=1)in vec4 normal;
layout(location=2)in vec4 color;
layout(location=3)in vec4 local;
uniform vec3 eye,rt,up,fw,sun;
uniform float lens,aspect;
uniform int pass;
out vec3 P,N,C,L;
flat out int M;
vec3 projectSun(vec3 p){
 vec3 r=normalize(cross(sun,vec3(0,0,1)));
 vec3 d=p-vec3(0,16,5);
 return vec3(dot(d,r)/52.,dot(d,cross(r,sun))/52.,-dot(d,sun)/120.);
}
void main(){
 P=position.xyz;N=normal.xyz;C=color.rgb/255.;M=int(position.w);L=local.xyz;
 vec3 d=P-eye;
 float z=dot(d,fw);
 gl_Position=pass==1?vec4(projectSun(P),1):vec4(dot(d,rt)*lens,dot(d,up)*lens*aspect,z*1.00006-.060002,z);
 if(pass==1&&M==40)gl_Position=vec4(0,0,2,1);
}
