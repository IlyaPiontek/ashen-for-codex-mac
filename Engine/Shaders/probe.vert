in vec4 pos,nor,col;
uniform vec3 right,up,forward;
out vec3 N,P,B;flat out int m;
void main(){
 vec3 d=pos.xyz-probe;float z=dot(d,forward);
 gl_Position=vec4(dot(d,right),dot(d,up),z-.01,z);
 P=pos.xyz;B=col.rgb/255.;N=nor.xyz;m=int(pos.w);
}
