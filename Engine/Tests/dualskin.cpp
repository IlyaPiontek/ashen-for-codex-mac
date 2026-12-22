#include "ashen.h"
#include "dualskin.h"
#include <cassert>
int main(){
 using namespace dualskin;
 Transform palette[4];
 unsigned char ids[]={0,1,2,3};
 float weights[]={.35f,.2f,.15f,.30f};
 auto check=[](V a,V b){assert(simd_length(a-b)<.0001f);};
 V p=V{6,-3,20}, origin=V{.6,1,3};
 check(deform(palette,ids,weights,p),p);
 for(auto &bone:palette)bone.set(origin,origin+2*X,p,p+2*Y);
 check(palette[0].apply(origin),p);
 check(palette[0].apply(origin+2*X),p+2*Y);
 palette[2].q=-palette[2].q;palette[2].dual=-palette[2].dual;
 check(deform(palette,ids,weights,origin+Y),p-X);
 palette[0].set(O,X,O,-X);
 check(palette[0].apply(X),-X);
 for(int i=0;i<4;i++)palette[i].set(O,X,O,i<2?Y:X);
 // The composite transform preserves length at intermediate weights.
 assert(fabsf(simd_length(deform(palette,ids,weights,p))-simd_length(p))<.0001f);
 puts("Identity, pivot, rotation, quaternion sign, half-turn and blend passed.");
}
