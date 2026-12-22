in vec3 N,P,B;flat in int m;out vec4 color;
void main(){
 vec3 hdr=B*B*vec3(.19,.21,.23);
 if(m==4)hdr=3.7*B*B;
 if(m==5)hdr=vec3(.047);
 if(m==28)hdr=vec3(.43,.64,.85)*smoothstep(2.,2.8,P.z);
 color=vec4(hdr,1);
}
