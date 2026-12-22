import {
  Float32BufferAttribute, Group, MathUtils, Mesh, MeshStandardNodeMaterial,
  SphereGeometry, Vector3,
} from 'three/webgpu'
import { attribute, normalLocal, uniform, vec3 } from 'three/tsl'
import { mergeGeometries } from 'three/addons/utils/BufferGeometryUtils.js'
import { targets } from '../dynamics'
import { Kit, type Finish, type V, seal, deck, steel, bright, enamel, sides, rightAngle } from '../hull/kit'
import type { Stage } from '../stage'
import { cradle } from './cradle'

function releaseLever(ctx:Stage,f:Finish,mount:Group,upper:boolean) {
  const s=upper?1:-1, id=upper?'top':'bottom', i=upper?0:1
  const k=new Kit(f,mount,'Avionics • '+id+' release')
  const yellow=f.surface('gasket')
  k.rod([-.062,0,0],[.062,0,0],.021,steel,f.metal,16)
  for(const side of sides){
    const x=side*.036
    k.rod([x-.011,0,0],[x+.011,0,0],.023,bright,f.metal,16)
    k.rod([x,0,0],[x,-s*.072,.037],.011,steel,f.metal,10)
    k.box([x,-s*.121,-.002],[.022,.023,.11],steel,f.metal)
    k.box([x,-s*.119,-.054],[.027,.032,.013],seal,f.metal)
  }
  k.plate([0,-s*.086,.038],[.138,.084,.025],.014,deck,f.metal)
  k.plate([0,-s*.083,.052],[.127,.067,.013],.01,enamel,yellow)
  for(let j=-1;j<=1;j++)k.box([0,-s*.083+j*.013,.059],[.061,.004,.003],seal,f.metal)
  for(const b of sides)k.rod([b*.052,-s*.083,.058],[b*.052,-s*.083,.061],.006,steel,f.metal,6)
  // A white retroreflective witness stripe visually distinguishes a closed clamp.
  const strip=f.steady.clone()
  k.box([0,-s*.055,.059],[.085,.005,.002],[1,.84,.39],strip)
  const hinge=k.finish()
  const target=targets[id]
  hinge.position.set(target.z+18,target.y+s*.083,1.63-target.x-.06)
  let age=0
  return (dt:number)=>{
    const state=ctx.pilot
    if(!state.latches[i])age=0
    else if(state.stage>=4||state.lift>.01)age=.46
    else age=Math.min(.46,age+dt)
    // Allow the index finger to arrive before the spring trips. Travel past
    // the detent and rebound a few degrees against a mechanical stop.
    const open=MathUtils.smoothstep(age,.086,.311)
    const rebound=MathUtils.smoothstep(age,.311,.454)
    hinge.rotation.x=-s*(2.44*open-.13*rebound)
    const lit=state.target===id?2.5:.51
    strip.color.setScalar(lit*(1-open)+.026)
  }
}

function indicators(ctx:Stage,model:Group) {
  const a=ctx.details.salvage3!.anchors
  const count=uniform(5)
  // The five displays are a single draw, with one circuit index per lens.
  // Their coordinates are in the Tripo mesh frame after yaw, before scaling.
  const caps=(a.lenses as V[]).map(([x,y,z],i)=>{
    const cap=new SphereGeometry(.9*a.lensRadius,18,10)
    cap.scale(1,1,.54)
    cap.translate(x,y,z)
    const channels=new Float32Array(cap.getAttribute('position').count).fill(i)
    cap.setAttribute('circuit',new Float32BufferAttribute(channels,1))
    return cap
  })
  const glass=new MeshStandardNodeMaterial({color:0x09201d,roughness:.21,metalness:.14})
  glass.name='Recorder • emerald glass'
  const lit=count.sub(attribute('circuit','float')).saturate()
  const face=normalLocal.z.saturate()
  glass.emissiveNode=vec3(.062,3.7,1.72).add(vec3(2.07,4.16,3.31).mul(face.mul(face))).mul(lit)
  const lamps=new Mesh(mergeGeometries(caps),glass)
  lamps.name='Recorder • five annunciators'
  model.add(lamps)
  return count
}

export function salvage(ctx:Stage,f:Finish,parent:Group) {
  const mount=new Group(), sled=new Group()
  mount.name='Avionics • starboard recorder mount'
  mount.position.set(1.63,0,-18)
  mount.rotation.y=-rightAngle
  parent.add(mount)
  mount.add(sled)
  sled.name='Avionics • extractor'
  cradle(f,mount)
  const upper=releaseLever(ctx,f,mount,true)
  const lower=releaseLever(ctx,f,mount,false)

  const model=ctx.place('salvage3',sled,{x:.654,y:.327,z:.492})
  const grip=new Vector3().fromArray(ctx.details.salvage3!.anchors.grip)
  const goal=new Vector3()
  const handle=targets.handle
  // Set the origin from the real rubber grip, not the box centre. The face
  // is 13 cm behind the grip. The lamps travel with the actual lens sockets.
  model.position.set(handle.z+18,handle.y,1.63-handle.x)
    .sub(goal.copy(grip).multiply(model.scale))
  const leds=indicators(ctx,model)
  const state=ctx.pilot
  function update(dt:number){
    mount.visible=state.eye.z>-36
    if(!mount.visible)return
    f.emergency.color.setScalar(.001+state.power)
    upper(dt)
    lower(dt)
    leds.value=state.leds
    sled.visible=state.stow<1
    if(!sled.visible)return
    sled.position.set(.36*state.stow,-1.68*state.stow,.57*state.lift)
    // Rotate about world +X, which is -Z in the starboard mounting frame.
    sled.rotation.z=-state.turn*rightAngle
    if(state.held==='handle'||state.turn===1)ctx.goals.right=model.localToWorld(goal.copy(grip))
  }

  return {update,inspect:()=>({
    lamps:leds.value,
    grip:model.localToWorld(grip.clone()).toArray(),
    casePresent:sled.visible,
  })}
}
