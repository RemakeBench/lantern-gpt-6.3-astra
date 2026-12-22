import { Group, MathUtils, Quaternion, Vector3 } from 'three/webgpu'
import type { Section,Stage } from '../stage'
import { canopy } from './canopy'
import { director } from './director'
import { canvas,face } from './glass'
import { type } from './letter'
import { terminal } from './terminal'
import { wings } from './wings'

function stick(ctx:Stage,parent:Group,s:-1|1) {
  const pivot=new Group()
  pivot.name=s<0?'Linear control • left':'Attitude control • right'
  parent.add(pivot)
  const body=ctx.place('stick3',pivot,{y:241})
  const {base,grip}=ctx.details.stick3!.anchors
  body.scale.x*=s
  body.position.fromArray(base).multiply(body.scale).negate()
  const pressure=new Vector3()
  const {pen,map}=canvas(144,64,1)
  pen.fillStyle=s<0?'#ffcb74':'#cef4ff'
  pen.fillRect(0,0,144,64)
  type(pen,s<0?'BIAS':'RATE',72,32,31,'#171f29',114,'center',.177)
  const cap=face(body,'Controller lamp',map,.014,.474,.0415,.114,.051,.009,1.62)
  cap.rotation.x=-.679
  cap.scale.x=s
  function update(spread:number,lean:number,forward:number,twist:number) {
    pivot.position.set(s*231*spread,-319,-568)
    pivot.rotation.set(forward,-s*.278+twist,lean,'ZXY')
    const goal=body.localToWorld(pressure.fromArray(grip))
    if(s<0)ctx.goals.left=goal
    else ctx.goals.right=goal
  }
  return update
}

const clamp=MathUtils.clamp
export function makeDeck(ctx:Stage):Section {
  const {camera,pilot:f}=ctx
  const deck=new Group()
  deck.name='Tug 9 • forward station'
  const projection=new Group()
  projection.name='Forward station • off-axis compensation'
  projection.matrixAutoUpdate=false
  projection.add(deck)
  camera.add(projection)
  const frame=canopy(ctx,deck)
  const {bank,relay}=wings(ctx,deck)
  const optical=director(ctx,deck)
  const left=stick(ctx,deck,-1),right=stick(ctx,deck,1)
  const pad=terminal(ctx)
  const lastPose=new Quaternion(),motion=new Quaternion()
  const velocity=new Vector3(),local=new Vector3()
  const axis=new Vector3(),thrust=new Vector3(),rate=new Vector3()
  let previous=-1,at=-1,kickAt=-1,blow=0

  function update(dt:number) {
    pad.update()
    deck.visible=f.stage===1||f.stage===8&&f.decision==='burn'
    if(!deck.visible) {
      previous=-1
      return
    }
    const snap=f.stage!==previous||f.clock<at
    previous=f.stage
    at=f.clock
    const slope=Math.tan(camera.fov*Math.PI/360)
    const zoom=slope*Math.sqrt(3)
    // Undo the three-tenths NDC shift used for the raised flight sightline.
    // Applying y += k*z before the grip queries keeps hands and sticks together.
    projection.matrix.elements[9]=camera.view?.enabled?2*camera.view.offsetY/camera.view.fullHeight*slope:0
    projection.matrixWorldNeedsUpdate=true
    const ratio=camera.aspect*9/16
    // Compensate for the lens in the physical view model only. The gameplay
    // camera, world and berth retain the player's selected field of view.
    const reach=Math.min(1,1.25/zoom)
    deck.scale.set(zoom*.001*reach,zoom*.001*reach,.001*reach)
    frame.scale.x=ratio
    bank.scale.x=ratio
    const narrow=Math.min(1,ratio/.83)
    optical.cradle.scale.set(narrow,narrow,1)
    optical.cradle.position.y=-197-(1-narrow)*50
    relay.visible=f.stage===1

    const inv=motion.copy(f.attitude).invert()
    local.copy(f.velocity).applyQuaternion(inv)
    if(snap) {
      kickAt=-1
      rate.set(0,0,0)
      thrust.set(0,0,0)
    } else if(dt>0) {
      // Stick travel comes from the ship's actual body rates and acceleration.
      // Keep a firm grip at rest and absorb the short contact impulse.
      axis.subVectors(local,velocity).multiplyScalar(1/dt).clampLength(0,1.25)
      thrust.lerp(axis,1-Math.exp(-dt*13))
      motion.copy(lastPose).invert().multiply(f.attitude)
      axis.set(motion.x,motion.y,motion.z).multiplyScalar(2/dt).clampLength(0,2.8)
      rate.lerp(axis,1-Math.exp(-dt*16))
    }
    lastPose.copy(f.attitude)
    velocity.copy(local)
    if(dt>0&&(f.events.includes('dock')||f.events.includes('bounce'))) {
      kickAt=at
      blow=f.docked?3.8:10.8
    }
    const elapsed=at-kickAt
    const impact=kickAt<0?0:blow*Math.sin(31*elapsed)*Math.exp(-6*elapsed)
    const t=f.clock
    deck.position.set(-.0013*Math.sin(1.64*t),.00135*Math.sin(2.04*t)+.0006*impact,
      .0017*Math.cos(1.82*t)+.001*impact)
    deck.rotation.z=.0013*Math.sin(t*1.21)+.0013*rate.z
    const spread=Math.min(1.18,Math.max(narrow,ratio))
    left(spread,.018-.093*thrust.x,clamp(.12*thrust.z+.062*thrust.y,-.14,.14),0)
    right(spread,-.018+.039*rate.y,.043*rate.x,-.091*rate.z)
    optical.update()
  }

  return {
    update,
    inspect:()=>({deck:{visible:deck.visible,relay:deck.visible&&relay.visible,tablet:pad.inspect()}}),
  }
}
