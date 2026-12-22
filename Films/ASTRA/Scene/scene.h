#include "fabrication.h"
#include "coach.h"
#include "foundry.h"
#include "performance.h"
#include "air.h"
void stage(int mode){
 sc->cam.extra.x=mains();
 foundry();
 if(mode==6)return;
 if(S==2){panel();return;}
 for(float e:{-1.f,1.f}){
  for(float s:{-1.f,1.f})wheel(s,e);
  V a={axle*e,0,.382};
  tube(a-Y*.719,a+Y*.719,.071,soot,CAST);
  ball(a-Y*.083,V{.145,.187,.134},jet,CAST,26);
  for(float s:{-1.f,1.f}){
   tube(a+Y*.506*s-Z*.053,a+Y*.42*s-X*.55*e,.043,jet,CAST);
   for(int i=0;i<8;i++)ring(a+Y*.538*s+Z*(.062f+.044f*i),Z,.072,.012,ash,BLACKSTEEL,17,5);
  }
 }
 {
  Place bounce(Z*slump(),X,lean());structure();
 }
 action();
 if(S==1)camera(V{3.38f-.44f*u,.987f+.243f*u,.789},V{.446f-1.773f*u,1.071f+.08f*u,1.039},40,3.8,2.1+8.07*U(.078,.445));
 if(S==3)camera(V{3.441f+.513f*u,-.731f+.956f*u,1.138f-.168f*u},V{2.001f,-.58f+.617f*U(.09,.976),.995f-.055f*u},51-8*u,3.2);
 if(S==4)camera(V{6.54f-.674f*u,2.657f+1.654f*u,.921f+.267f*u},V{.481f-.236f*u,.072,.908},47.7f-.65f*u,8.45,5.09+.535*u);
 if(S==5){float x=-1.372f+.99f*(1.f-powf(1-U(0,.835),1.31f));camera(V{x+.223f,2.788,.112},V{x,1.395,.197},43,4.6);}
 if(S==7)camera(V{-2.27f-.367f*u,3.722f+.724f*u,1.28f-.146f*u},V{-.151f+.25f*u,1.302f+.256f*u,1.228f},50,5.8);
 if(S==8)camera(V{.279f-.035f*u,1.055f-.025f*u,.556},V{-.037,.915,.528},23,9.2);
 if(S==9)camera(V{-.77f-.23f*u,2.877f+.123f*u,1.324f-.1f*u},V{.113,.864,.959f},48,4.7);
 if(S==12)camera(V{-.511f+.075f*u,-.088f+.018f*u,1.344f+.007f*u},V{.322,.174,1.108},22.1,6.8);
 if(S==11)camera(V{.567f+1.49f*U(.27,1),4.379f+.066f*u,.878f+.19f*u},V{.112,.494,1.061},28.1f+1.64f*u,6.1);
}
void compose(int mode){
 stage(mode);
 if(mode!=6)workshopAir();
}
