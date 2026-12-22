in vec4 pos;
uniform int cascade;
void main(){
 gl_Position=(pos.w==6.||pos.w==4.||shadowSkip)?vec4(3,3,3,1):vec4(shadowpos(pos.xyz,cascade),1);
}
