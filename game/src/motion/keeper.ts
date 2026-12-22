import { Group, Quaternion, Vector3, type Object3D } from 'three/webgpu'
import type { Stage } from '../stage'
import { actor, clamp, damping } from './rig'
import { lamps } from './lamps'
import { spray } from './spray'

/** Keep the arm's stow swivel independent of the Meshy and mist clips. */
function swivel(bone:Object3D) {
  const joint=new Group()
  joint.name=bone.name+'Swivel'
  joint.position.copy(bone.position)
  bone.parent!.add(joint)
  joint.add(bone)
  bone.position.set(0,0,0)
  return joint
}

export function keeper(ctx:Stage) {
  const f=ctx.pilot
  const rig=actor(ctx,'keeperRig')
  ctx.space.add(rig.root)
  rig.finish.emissiveIntensity=.78
  const gaze=rig.node('Gaze')
  const base=swivel(rig.node('BoomPivot'))
  const nozzle=swivel(rig.node('NozzlePivot'))
  const lamp=lamps(ctx,rig)
  const spout=rig.node('Spray')
  const water=spray(ctx,spout)
  const frame=new Quaternion(), correction=new Quaternion()
  const aim=new Vector3(), forward=new Vector3()
  const left=rig.clip('DriveLeft'), right=rig.clip('DriveRight'), sweep=rig.clip('Mist')
  const last=new Vector3(), motion=new Vector3()
  let yaw=0, clock=Infinity, active=false, wet=false, mistAge=0, reach=0, tilt=0

  function update(dt:number) {
    const enabled=f.stage>=4&&f.stage<=7&&f.door>.015
    rig.root.visible=enabled
    if(!enabled) {
      active=wet=false
      lamp.update(false,dt)
      water.update(false,dt)
      return
    }

    // Differential travel includes track counter-rotation during pivot turns.
    if(active && f.clock>=clock) {
      const delta=f.yaw-yaw
      const mid=(f.yaw+yaw)*.5
      motion.subVectors(f.robot,last)
      const advance=motion.x*Math.sin(mid)+motion.z*Math.cos(mid)
      const a=left.getClip().duration,b=right.getClip().duration
      left.time=(left.time+(advance-.31*delta)/.65+a)%a
      right.time=(right.time+(advance+.32*delta)/.65+b)%b
    } else {
      left.time=right.time=mistAge=reach=tilt=0
    }
    active=true
    last.copy(f.robot)
    yaw=f.yaw
    clock=f.clock
    rig.root.position.copy(f.robot)
    rig.root.rotation.y=f.yaw

    // Keep the elbow parallel to the racks when the tracks turn towards
    // the cupola. The forearm stays outside the turning radius of the visor.
    const fold=clamp(Math.acos(Math.cos(yaw))-1.51,0,1.51)
    base.rotation.y=-Math.sign(yaw)*fold
    if(f.mode==='mist'&&!wet)mistAge=0
    wet=f.mode==='mist'
    mistAge+=dt
    sweep.time=Math.min(mistAge,sweep.getClip().duration)
    sweep.setEffectiveWeight(f.mist)
    tilt+=((f.beams ? -.052 : 0)-tilt)*damping(3.3,dt)
    gaze.rotation.set(-f.nod,f.head-yaw,tilt,'YXZ')
    const working=wet||f.mode==='check'
    reach+=(Number(working)-reach)*damping(8,dt)
    rig.sample(f.clock,f.mode==='notice' ? .085 : 1-.86*reach)

    // Correct the sampled wrist in its parent frame. The Meshy pose and
    // elbow sweep move the nozzle, so solve from the actual joint each frame.
    nozzle.quaternion.identity()
    if(reach>.001){
      nozzle.getWorldPosition(aim)
      nozzle.getWorldQuaternion(frame).invert()
      spout.getWorldQuaternion(correction)
      forward.set(0,0,1).applyQuaternion(correction).applyQuaternion(frame)
      aim.subVectors(f.crop,aim).normalize().applyQuaternion(frame)
      correction.setFromUnitVectors(forward,aim)
      nozzle.quaternion.slerp(correction,reach)
    }
    lamp.update(true,dt)
    water.update(true,dt)
  }

  function inspect() {
    const orientation=gaze.getWorldQuaternion(new Quaternion())
    return {
      active,forward:new Vector3(0,0,1).applyQuaternion(orientation).toArray(),
      clips:{left:left.time,right:right.time,sweep:sweep.time},
      beam:lamp.inspect(),mist:water.inspect(),
    }
  }
  return {update,inspect}
}
