import fs from 'node:fs'
import {pathToFileURL} from 'node:url'
import {createHash} from 'node:crypto'
import assert from 'node:assert/strict'
import * as T from 'three'
import {GLTFExporter} from 'three/addons/exporters/GLTFExporter.js'
import {Actors} from './human.mjs'
const [path,editor]=process.argv.slice(2)
globalThis.FileReader=class { async readAsArrayBuffer(blob){
  this.result=await blob.arrayBuffer();this.onloadend?.()
}}
const g=new T.SphereGeometry(.27,24,16)
g.translate(0,.71,0)
const p=g.attributes.position
const j=[],w=[],blink=[],smile=[],gaze=[]
for(let i=0;i<p.count;i++){
  const y=p.getY(i)-.71,x=p.getX(i)
  j.push(0,1,0,0)
  const t=T.MathUtils.smoothstep(y,-.16,.16)
  w.push(1-t,t,0,0)
  blink.push(0,-.062*T.MathUtils.smoothstep(y,.07,.27),0)
  smile.push(.074*T.MathUtils.smoothstep(x,.015,.27),0,0)
  gaze.push(0,0,.01*T.MathUtils.smoothstep(-x,.05,.22))
}
g.setAttribute('skinIndex',new T.Uint16BufferAttribute(j,4))
g.setAttribute('skinWeight',new T.Float32BufferAttribute(w,4))
g.morphAttributes.position=[blink,smile,gaze].map(v=>new T.Float32BufferAttribute(v,3))
g.morphTargetsRelative=true
const hips=new T.Bone(),head=new T.Bone()
hips.name='Hips';head.name='Head';head.position.y=.71;hips.add(head)
const material=new T.MeshStandardMaterial({color:0xb78042,metalness:.65,roughness:.27})
material.name='metal'
const mesh=new T.SkinnedMesh(g,material)
mesh.name='Gauge';mesh.add(hips);mesh.bind(new T.Skeleton([hips,head]))
mesh.updateMorphTargets()
mesh.morphTargetDictionary={blink:0,smile:1,eyeLook:2}
const scene=new T.Scene();scene.add(mesh)
const clock=[0,6,10]
const clip=new T.AnimationClip('Calibration',10,[
 new T.QuaternionKeyframeTrack('Head.quaternion',clock,[0,0,0,1,0,0,Math.sin(.25),Math.cos(.25),0,0,0,1]),
 new T.NumberKeyframeTrack('Gauge.morphTargetInfluences',clock,[0,0,0,1,0,0,0,0,0])])
let bytes=await new GLTFExporter().parseAsync(scene,{binary:true,animations:[clip]})
if(editor){
  const {compactGlb}=await import(pathToFileURL(editor+'/src/rig/sparse.js'))
  bytes=compactGlb(new Uint8Array(bytes)).buffer
}
fs.writeFileSync(path,Buffer.from(bytes))
const sha=createHash('sha256').update(new Uint8Array(bytes)).digest('hex')
const pool=new Actors(),spawn=palette=>pool.instantiate(sha,bytes,palette)
const a=await spawn(),b=await spawn({metal:0xaaaaaa})
const get=(actor,t,controls)=>{
  const scene=actor.perform(t,controls),mesh=scene.getObjectByName('Gauge')
  return [scene.getObjectByName('Head').quaternion.z,...mesh.morphTargetInfluences]
}
const check=get(a,3)
assert(Math.abs(check[0]-Math.sin(.125))<1e-5&&check[1]===.5)
const left=a.scene.getObjectByName('Gauge'),right=b.scene.getObjectByName('Gauge')
assert(left.geometry===right.geometry&&left.material!==right.material&&left.skeleton!==right.skeleton)
assert.notEqual(left.material.color.getHex(),right.material.color.getHex())
get(b,6,{smile:1,eyeLook:.43})
assert.deepEqual(get(a,0),[0,0,0,0])
assert.deepEqual(right.morphTargetInfluences,[1,1,.43])
assert.throws(()=>get(a,2,{blink:.8}))
assert.throws(()=>get(a,2,{jaw:1}))
let sequential
for(let f=0;f<=144;f++)sequential=get(a,f/24)
get(a,10); const seek=get(a,6)
assert.deepEqual(sequential,seek)
assert(Math.abs(seek[0]-Math.sin(.25))<1e-6&&seek[1]===1)
let releases=0
left.geometry.addEventListener('dispose',()=>releases++)
a.unload();a.unload();assert.equal(releases,0)
b.unload();assert.equal(releases,1)
const cold=await spawn();assert.deepEqual(get(cold,6),seek);cold.unload()
global.gc()
const before=process.memoryUsage().heapUsed
for(let i=0;i<60;i++){
 const instance=await spawn();get(instance,3);instance.unload()
 assert.equal(pool.size,0)
}
global.gc()
const delta=process.memoryUsage().heapUsed-before
assert(delta<12*1024**2)
console.log(JSON.stringify({three:T.REVISION,humanoitCompaction:!!editor,check,frame144:seek,instances:2,cycles:60,heapDelta:delta}))
