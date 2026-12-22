in vec4 pos,nor,col,local;
uniform vec2 jitter;
uniform int floorPass;
out vec3 P,N,B,Q;
flat out int m;
void main(){
 P=pos.xyz;N=nor.xyz;B=col.rgb/255.;m=int(pos.w);Q=local.xyz;
 vec3 d=P-eye;
 if(floorPass>0)d.z=-P.z-eye.z;
 float z=dot(d,C[3].xyz);
 gl_Position=vec4(2.*C[1].w*vec2(dot(d,C[1].xyz),1.777778*dot(d,C[2].xyz)),z-.006,z);gl_Position.xy+=jitter*z;
}
