import * as T from 'three'
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js'
import {OrbitControls} from 'three/addons/controls/OrbitControls.js'
import {RoomEnvironment} from 'three/addons/environments/RoomEnvironment.js'

const el = s => document.querySelector(s)
const meta = await (await fetch('/meta')).json()
const frame = el('#frame'), revision = el('#revision'), movie = el('#movie')
el('#id').textContent = meta.shot + ' / ' + meta.revision
frame.max = meta.frames
for (const name of meta.versions) revision.add(new Option(name,name))
for (const name of meta.movies) {
  const button = document.createElement('button')
  button.textContent = 'Play ' + name
  button.onclick = () => {
    const close = !movie.hidden && movie.getAttribute('src') === '/'+name
    movie.pause()
    movie.hidden = close
    el('#stage').hidden = el('#bar').hidden = !close
    if (!close) {
      movie.src = '/'+name
      movie.play()
    }
    for (const other of document.querySelectorAll('button[data-video]')) other.textContent='Play '+other.dataset.video
    if (!close) button.textContent = 'Back to comparison'
  }
  button.dataset.video=name
  el('nav').append(button)
}
const ref = el('#ref')
function reference() {
  ref.src = '/' + revision.value + '/' + String(frame.value).padStart(4,'0')+'.png'
  el('output').textContent = frame.value.padStart(3,'0') + ' / ' + meta.frames + '  ·  ' + meta.fps + ' fps'
}
reference()
revision.onchange=reference
try {
  const gltf = await new GLTFLoader().loadAsync('/scene.glb')
  const scene=new T.Scene(), camera=gltf.cameras[0], free=camera.clone()
  scene.add(gltf.scene)
  const renderer = new T.WebGLRenderer({canvas:el('canvas'),antialias:true,preserveDrawingBuffer:true})
  renderer.setSize(1280,720,false)
  renderer.toneMapping=T.AgXToneMapping
  const pmrem=new T.PMREMGenerator(renderer)
  scene.environment=pmrem.fromScene(new RoomEnvironment(),.025).texture
  scene.background=new T.Color(0x2d3946)
  const mixer=new T.AnimationMixer(scene)
  for(const clip of gltf.animations) {
    const action=mixer.clipAction(clip)
    action.setLoop(T.LoopOnce,1)
    action.clampWhenFinished=true
    action.play()
  }
  const controls = new OrbitControls(free,el('canvas'))
  controls.maxPolarAngle=Math.PI/2 - .01
  let orbit=false, playing=false
  function draw(){
    el('#mode').textContent = orbit ? 'FREE' : 'SHOT'
    renderer.render(scene,orbit ? free : camera)
  }
  controls.addEventListener('start',()=>{orbit=true;draw()})
  controls.addEventListener('change',draw)
  function show(){
    for(const clip of gltf.animations) mixer.clipAction(clip).paused=false
    mixer.setTime(Number(frame.value)/meta.fps)
    if(!orbit){
      free.copy(camera,false)
      controls.target.copy(free.position).addScaledVector(free.getWorldDirection(new T.Vector3()),free.position.length())
      controls.update()
    }
    draw()
    reference()
  }
  el('#reset').onclick=()=>{orbit=false;show()}
  frame.oninput=show
  function step(n){frame.value=1+(Number(frame.value)-1+n+meta.frames)%meta.frames;show()}
  el('#prev').onclick=()=>step(-1)
  el('#next').onclick=()=>step(1)
  el('#toggle').onclick=()=>{
    playing=!playing
    el('#toggle').textContent=playing?'Pause':'Play motion'
    if(!playing)return
    const t=performance.now(), start=Number(frame.value)
    function tick(now){
      if(!playing)return
      const next=1+(start-1+Math.floor((now-t)*meta.fps/1000))%meta.frames
      if(next!==Number(frame.value)){frame.value=next;show()}
      requestAnimationFrame(tick)
    }
    requestAnimationFrame(tick)
  }
  el('#notes').textContent='Drag to orbit. Scroll to zoom. Approximate in GLB · '+meta.limits.approximate.join(', ')+'. '+meta.limits.baked+' Unsupported · '+meta.limits.unsupported.join(', ')+'.'
  show()
} catch(error) {
  el('#notes').textContent='Viewport unavailable · '+error.message
}
