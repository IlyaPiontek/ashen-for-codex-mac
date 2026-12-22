// Browser equivalent of motion.h. Distance in metres, native ASHEN Z-up tracks.
export function poseSample(track,cycle,k){
 const t=(cycle-Math.floor(cycle))*track.length,i=Math.floor(t),a=track[i][k],b=track[(i+1)%track.length][k]
 return a.map((v,j)=>v+(b[j]-v)*(t-i))
}
export function pose(tracks,seconds,phase,blend,k){
 const a=poseSample(tracks.restCycle,seconds/9.4,k),b=poseSample(tracks.walkCycle,phase,k)
 return a.map((v,j)=>v+(b[j]-v)*blend)
}
