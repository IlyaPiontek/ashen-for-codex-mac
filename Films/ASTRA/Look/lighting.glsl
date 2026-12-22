#define hall (true)
#define dashboard (false)
#define section (false)
#define shadowSkip (hall&&(pos.z>4.4||abs(pos.x)>6.7||abs(pos.y)>5.49))
const vec3 probe=vec3(0,0,1.14);
vec3 keydir(int ix){
 if(hall)return normalize(ix==0?vec3(-.72,-1.,.51):vec3(.62,.95,.77));
 if(dashboard)return normalize(ix==0?vec3(-.37,.72,.84):vec3(-.44,-.95,.34));
 return normalize(ix==0?vec3(1.,-.64,.76):vec3(-.47,.72,.92));
}
