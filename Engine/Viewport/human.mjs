// Local, prevalidated GLB bytes only. No editor or network lifecycle.
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js'
import {clone} from 'three/addons/utils/SkeletonUtils.js'
import {AnimationMixer, LoopOnce, LoadingManager} from 'three'

export class Actors {
  #assets=new Map()
  get size(){return this.#assets.size}
  async instantiate(hash, bytes, palette={}) {
    const actual=Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256',bytes)),
      b=>b.toString(16).padStart(2,'0')).join('')
    if(actual!==hash)throw Error('Unverified GLB')
    if(!this.#assets.has(hash)){
      const io=new LoadingManager()
      io.setURLModifier(url=>{if(!url.startsWith('blob:'))throw Error('External asset denied');return url})
      const gltf=await new GLTFLoader(io).parseAsync(bytes,'')
      if(gltf.animations.length!==1)throw Error('Select one clip')
      if(!this.#assets.has(hash))this.#assets.set(hash,{gltf,count:0})
    }
    const asset=this.#assets.get(hash)
    const scene=clone(asset.gltf.scene),mixer=new AnimationMixer(scene)
    const materials=new Set(),morphs=new Map(),rest=new Map()
    scene.traverse(o=>{
      if(!o.isMesh)return
      const copy=src=>{
        const m=src.clone()
        materials.add(m)
        if(Object.hasOwn(palette,m.name))m.color.set(palette[m.name])
        return m
      }
      o.material=Array.isArray(o.material)?o.material.map(copy):copy(o.material)
      for(const [name,index] of Object.entries(o.morphTargetDictionary||{})){
        if(!morphs.has(name))morphs.set(name,[])
        morphs.get(name).push([o,index])
      }
      if(o.morphTargetInfluences)rest.set(o,[...o.morphTargetInfluences])
    })
    const clip=asset.gltf.animations[0],owned=new Set()
    for(const track of clip.tracks)if(track.name.endsWith('.morphTargetInfluences')){
      const mesh=scene.getObjectByName(track.name.split('.')[0])
      if(!mesh)throw Error('Unresolved morph mesh')
      const width=track.getValueSize()
      for(const [name,i] of Object.entries(mesh.morphTargetDictionary)){
        for(let j=i+width;j<track.values.length;j+=width)
          if(Math.abs(track.values[j]-track.values[i])>1e-6)owned.add(name)
      }
    }
    const action=mixer.clipAction(clip)
    action.setLoop(LoopOnce,1);action.clampWhenFinished=true;action.play()
    asset.count++
    let disposed=false
    return {scene,perform(seconds,controls={}){
      if(disposed||!Number.isFinite(seconds)||seconds<0||seconds>clip.duration)throw Error('Invalid time or released instance')
      for(const [name,w] of Object.entries(controls))
        if(!morphs.has(name)||owned.has(name)||/jaw/i.test(name)||!Number.isFinite(w)||w<0||w>1)
          throw Error('Missing, conflicting or invalid facial control '+name)
      // Reset all external controls even if a seek lands on the same mixer cache line.
      for(const [o,w] of rest)for(const [name,i] of Object.entries(o.morphTargetDictionary))
        if(!owned.has(name))o.morphTargetInfluences[i]=w[i]
      action.reset().play()
      mixer.setTime(seconds)
      for(const [name,w] of Object.entries(controls))
        for(const [m,i] of morphs.get(name))m.morphTargetInfluences[i]=w
      scene.updateMatrixWorld(true)
      scene.traverse(o=>{if(o.isSkinnedMesh)o.skeleton.update()})
      return scene
    },unload:()=>{
      if(disposed)return
      disposed=true
      mixer.stopAllAction();mixer.uncacheRoot(scene);scene.removeFromParent()
      scene.traverse(o=>o.skeleton?.dispose())
      materials.forEach(m=>m.dispose())
      if(--asset.count===0){
        const resources=new Set()
        asset.gltf.scene.traverse(o=>{
          if(o.geometry)resources.add(o.geometry)
          if(o.skeleton)resources.add(o.skeleton)
          for(const m of [o.material].flat().filter(Boolean)){
            resources.add(m)
            for(const t of Object.values(m))if(t?.isTexture)resources.add(t)
          }
        })
        resources.forEach(v=>{v.dispose();v.image?.close?.()})
        this.#assets.delete(hash)
      }
    }}
  }
}
