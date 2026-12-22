in vec3 N,P,B;flat in int m;out vec4 color;
void main(){
 vec3 r=B*B*vec3(.29,.326,.39);
 r*=.7+.3*abs(N.z);
 if(m==4)r=B*B*3.;
 if(m==5)r*=.42;
 color=vec4(r,1.);
}
