import {
  AdditiveBlending, CylinderGeometry, DoubleSide, DynamicDrawUsage, IcosahedronGeometry,
  InstancedMesh, Matrix4, Mesh, MeshBasicNodeMaterial, Quaternion, Vector3,
  type Object3D,
} from 'three/webgpu'
import { uniform, uv } from 'three/tsl'
import type { Stage } from '../stage'

// Leaves respond one frame after droplets land. Keep the previous hit alive
// while the hull updates, independently of the sound emitter at the outlet.
export const sprayHit=new WeakMap<Stage,{point:Vector3,strength:number}>()

/** Emit in world space from the moving outlet. Existing droplets coast after
 * the nozzle sweeps away and slow under air resistance in microgravity. */
export function spray(ctx:Stage,outlet:Object3D) {
  const hit={point:new Vector3(),strength:0}
  sprayHit.set(ctx,hit)
  const centre=new Vector3(), direction=new Vector3()
  const mist=uniform(0)
  const shell=new CylinderGeometry(.008,.126,1,18,1,true)
  shell.rotateX(-Math.PI/2)
  shell.translate(0,0,.5)
  const vapor=new MeshBasicNodeMaterial({
    transparent:true,depthWrite:false,side:DoubleSide,blending:AdditiveBlending,
  })
  vapor.opacityNode=uv().y.pow(1.5).mul(mist).mul(.123)
  vapor.color.setRGB(.68,.9,1.32)
  vapor.forceSinglePass=true
  const cone=new Mesh(shell,vapor)
  outlet.add(cone)

  const count=214
  const mat=new MeshBasicNodeMaterial({transparent:true,depthWrite:false,opacity:.64,blending:AdditiveBlending})
  mat.color.setRGB(1.39,1.82,1.98)
  const drops=new InstancedMesh(new IcosahedronGeometry(1,0),mat,count)
  drops.name='G-03 airborne droplets'
  drops.instanceMatrix.setUsage(DynamicDrawUsage)
  drops.frustumCulled=false
  drops.visible=false
  ctx.space.add(drops)
  const cache=Array.from({length:count},()=>({
    pos:new Vector3(),velocity:new Vector3(),radius:0,age:0,life:0,
  }))
  const location=new Vector3(), rotation=new Quaternion(), matrix=new Matrix4()
  let rate=0, seed=153, index=0
  function random() {
    seed=(Math.imul(1664525,seed)+1013904223)>>>0
    return seed/4294967296
  }
  function update(enabled:boolean,dt:number) {
    if(!enabled) {
      if(drops.visible) for(const drop of cache)drop.life=0
      drops.visible=cone.visible=false
      drops.count=0
      hit.strength=rate=0
      ctx.goals.emitter=undefined
      return
    }
    ctx.goals.emitter=outlet.getWorldPosition(location)
    outlet.getWorldQuaternion(rotation)
    direction.set(0,0,1).applyQuaternion(rotation)
    cone.scale.z=location.distanceTo(ctx.pilot.crop)*.78
    mist.value=ctx.pilot.mist
    cone.visible=mist.value>.015
    const limit=ctx.options.quality==='low' ? .45 : ctx.options.quality==='medium' ? .72 : 1
    const flow=178*limit
    rate+=mist.value*flow*dt
    while(rate>=1){
      rate--
      const drop=cache[index]
      index=(index+1)%count
      const angle=random()*Math.PI*2
      const spread=.123*Math.sqrt(random())
      drop.pos.copy(location)
      drop.velocity.set(Math.sin(angle)*spread,Math.cos(angle)*spread,1)
        .applyQuaternion(rotation).multiplyScalar(2.38+.82*random())
      drop.age=random()*dt
      drop.life=1.3
      drop.radius=.0026+random()*.0038
    }
    let active=0, impacts=0
    const drag=Math.exp(-.85*dt)
    centre.set(0,0,0)
    for(const drop of cache) {
      if(drop.age>=drop.life)continue
      drop.age+=dt
      if(drop.age>=drop.life)continue
      drop.pos.addScaledVector(drop.velocity,(1-drag)/.85)
      // The outer row of the right-hand bed intercepts each drop once.
      if(drop.pos.x>=ctx.pilot.crop.x){
        if(drop.pos.y>-.23 && drop.pos.y<.3){
          centre.add(drop.pos)
          impacts++
        }
        drop.life=0
        continue
      }
      drop.velocity.multiplyScalar(drag)
      const size=drop.radius*Math.min(1,drop.age*20,(drop.life-drop.age)*4)
      matrix.makeScale(size,size,size).setPosition(drop.pos)
      drops.setMatrixAt(active++,matrix)
    }
    if(impacts){
      centre.divideScalar(impacts)
      hit.point.lerp(centre,hit.strength<.03 ? 1 : 1-Math.exp(-impacts*14/flow))
    }
    hit.strength=Math.min(1,hit.strength*Math.exp(-7*dt)+impacts*8/flow)
    drops.visible=active>0
    drops.count=active
    if(active)drops.instanceMatrix.needsUpdate=true
  }
  return { update,inspect:()=>({
    origin:location.toArray(),direction:direction.toArray(),count:drops.count,
    target:ctx.pilot.crop.toArray(),impact:hit.point.toArray(),strength:hit.strength,
  }) }
}
