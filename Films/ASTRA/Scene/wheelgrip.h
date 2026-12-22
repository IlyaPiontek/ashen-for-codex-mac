// Both gloves are seated on the tilted rim. The local z direction is
// the outward radius. Local y runs along the tangent of the wheel.
float handRoll(float s){return (s>0?.645f:filmPi-.569f)-.5f*filmPi;}
V onRim(V p,float s){
 return rot(V{.082,.416,1.134}+rot(rot(Z*.177+p,X,handRoll(s)),Y,.316),X,lean())+Z*slump();
}
V drivingWrist(float s){return onRim(V{-.079,0,.035},s);}
void wheelGrasp(float s,V wrist,float closure){
 Place reaching(wrist-drivingWrist(s));
 Place car(Z*slump(),X,lean());
 Place steering(V{.082,.416,1.134},Y,.316);
 Place tangent(O,X,handRoll(s));
 Place rim(Z*.177);
 palm(V{-.079,0,.035});
 for(int j=0;j<4;j++){
  float y=(j-1.5f)*s*.021f,k=-y*y/.354f;
  V a={-.017f,y,.034f+k},b={.02f,y,.027f+k},c={.031f,y,-.007f+k};
  V e={.001f+(j==3?.009f:0),y,-.03f+k};
  float q=ramp(j*.06f,.78f+j*.07f,closure);
  V openB={.026,y*1.05f,.029f+k},openC={.053,y*1.1f,.02f+k},openD={.07f-.003f*j,y*1.1f,.003f+k};
  phalanx(a,mixv(openB,b,q),mixv(openC,c,q),mixv(openD,e,q),Y,.0111-j*.00046,j);
 }
 V a={-.064f,-.013f*s,.029f};
 ball(V{-.049f,-.024f*s,.018f},V{.029,.026,.019},kid,STRAP,27);
 phalanx(a,V{-.043f,-.046f*s,.012f},V{-.027f,-.065f*s,-.013f},mixv(V{.004f,-.085f*s,-.009f},V{.002f,-.071f*s,-.041f},closure),Y,.014,3);
}
