// Optional local diagnostic. Run on stdin from the pinned editor checkout.
// Only average distances between landmarks leave this process.
import fs from 'node:fs'
import path from 'node:path'
import {calculate} from './src/app/models.js'
import {readProject} from './src/app/storage.js'
import {neutralState} from './src/rig/schema.js'
import {loadPoseSkin} from './src/posing/skin.js'
import {loadEpic} from './src/epic/index.js'
import {posedRig} from './src/studio/rig-export.js'

const project = await readProject(new Uint8Array(fs.readFileSync(process.argv[2])))
const read = (section, file) => fs.readFileSync(path.join(
  process.env.HUMANOIT_PACKAGES_ROOT, 'character-5.9', section, 'Runtime', file))
const poseSkin = await loadPoseSkin({bytes: read('rig', 'posing/skin-v1.bin')})
const engine = await loadEpic({bytes: read('body', 'epic/form-v1.bin'), poseSkin})
await engine.enableReference()
const model = calculate(engine, neutralState(project))
const rig = posedRig(engine, model)
rig.root.updateMatrixWorld(true)
const bones = new Map(rig.bones.map(b => [b.name, b]))
const distance = (a,b) => {
  const pos = name => bones.get(name).matrixWorld.elements.slice(12,15)
  const p = pos(a), q = pos(b)
  return Math.hypot(...p.map((x,i) => x-q[i]))
}
const both = (a,b) => (distance(a+'_l',b+'_l') + distance(a+'_r',b+'_r'))/2
const sizes = [distance('thigh_l','thigh_r'), both('thigh','calf'), both('calf','foot'),
               both('clavicle','upperarm'), both('upperarm','lowerarm'), both('lowerarm','hand')]
if (!sizes.every(v => Number.isFinite(v) && v > 0)) throw new Error('Invalid proportions')
// Joint spacing, thigh, shin, clavicle, upper arm and forearm in metres.
console.log(sizes.map(v => v.toFixed(5)).join(' '))
