import {
  AnimationAction, AnimationMixer, MeshStandardNodeMaterial,
  type MeshStandardMaterial, type Object3D, type SkinnedMesh,
} from 'three/webgpu'
import type { Stage } from '../stage'

export const damping = (speed:number, dt:number)=>1-Math.exp(-speed*dt)
export const clamp = (x:number,lo:number,hi:number)=>Math.max(lo,Math.min(hi,x))

// The packed EVA skin carries loose offcuts between the sleeves, including
// two mirrored strips that float over a grasped object. Keep the full skin
// and all weights, but skip these disconnected islands in the draw index.
function cleanSleeves(body:SkinnedMesh) {
  const source=body.geometry, index=source.index, p=source.attributes.position
  if(!index||p.count!==4764||index.count!==22962)return
  const offcut=(i:number)=>Math.abs(p.getX(i))<.115&&p.getZ(i)>.02&&p.getZ(i)<.24
  const drawn:number[]=[]
  for(let i=0;i<index.count;i+=3) {
    const a=index.getX(i), b=index.getX(i+1), c=index.getX(i+2)
    if(offcut(a)!==offcut(b)||offcut(a)!==offcut(c))return
    if(!offcut(a))drawn.push(a,b,c)
  }
  if(index.count-drawn.length===292*3)body.geometry=source.clone().setIndex(drawn)
}

/** Sample the embedded glTF channels directly from the flight clock. A paused
 * frame, a checkpoint restore and an ordinary frame then use the same pose. */
export function actor(ctx:Stage, id:'suitRig'|'keeperRig') {
  const root=ctx.source(id)
  const mixer=new AnimationMixer(root)
  function node(name:string):Object3D {
    const item=root.getObjectByName(name)
    if(!item) throw new Error('Missing '+id+' joint '+name)
    return item
  }
  function clip(name:string):AnimationAction {
    const data=ctx.clips[id].find(c=>c.name===name)
    if(!data) throw new Error('Missing '+id+' clip '+name)
    const action=mixer.clipAction(data)
    action.paused=true
    action.play()
    return action
  }
  const body=node(id==='suitRig'?'suitBody':'keeperBody') as SkinnedMesh
  if(id==='suitRig')cleanSleeves(body)
  const source=body.material as MeshStandardMaterial
  const finish=new MeshStandardNodeMaterial()
  finish.name=source.name
  finish.map=finish.emissiveMap=source.map
  finish.normalMap=source.normalMap
  finish.normalScale.copy(source.normalScale)
  finish.roughnessMap=source.roughnessMap
  finish.roughness=source.roughness
  finish.metalnessMap=source.metalnessMap
  finish.metalness=source.metalness
  finish.aoMap=source.aoMap
  finish.aoMapIntensity=source.aoMapIntensity
  finish.emissive.setRGB(.04,.047,.054)
  body.material=finish
  // Both rigs have limbs that leave their bind bounds.
  body.frustumCulled=false
  const idle=clip('Idle')
  function sample(t:number,weight:number) {
    idle.time=t%idle.getClip().duration
    idle.setEffectiveWeight(weight)
    mixer.update(0)
  }
  return {root,node,clip,finish,sample}
}
export type Actor = ReturnType<typeof actor>
