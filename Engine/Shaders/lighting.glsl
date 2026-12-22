// Replace this file in a film's Look folder for a custom light rig.
#define exterior false
#define shadowSkip false
#define PROBE_MIN vec3(-8.,-8.,0.)
#define PROBE_MAX vec3(8.,8.,8.)
#define glassOpacity .31
const vec3 probe=vec3(0,0,1.25);
vec3 keydir(int ix){
 return normalize(ix==0?vec3(-.84,-.61,.62):vec3(.61,-.43,.44));
}
