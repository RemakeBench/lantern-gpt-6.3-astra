import { Quaternion, Vector3 } from 'three/webgpu'
import { rails, targets } from '../dynamics'
import type { Stage } from '../stage'
import { type Actor, clamp, damping } from './rig'

const Z=new Vector3(0,0,1)
type Task = 'float'|'pilot'|'tablet'|'grasp'|'reach'|'turn'|'point'|'push'|'rail'

export interface HandSignals {
  tap:Vector3
  tapped:number
  pushed:boolean
  decisionAt:number
}

export function arm(ctx:Stage,rig:Actor,side:-1|1) {
  const f=ctx.pilot, camera=ctx.camera
  const prefix=side<0?'Left':'Right'
  const mount=rig.node(prefix+'Mount'), hand=rig.node(prefix+'Hand')
  const grip=rig.node(prefix+'Grip'), tip=rig.node(prefix+'IndexPad')
  const thumb=rig.node(prefix+'HandThumb1')
  const gripClip=rig.clip('Grip'+prefix), pointClip=rig.clip('Point'+prefix)
  const goal=new Vector3(), source=new Vector3(), contact=new Vector3()
  const wrist=new Vector3(), elbow=new Vector3(), pointNow=new Vector3()
  const bump=new Quaternion(), pose=new Quaternion()
  const thumbRest=new Quaternion()
  let task:Task='float', curl=0, aim=0, roll=0, scale=1, armDepth=1
  let pressure=0
  const turn=Math.PI/2

  function fromWorld(p:Vector3, inverse:Quaternion) {
    return goal.copy(p).sub(f.eye).applyQuaternion(inverse)
  }

  function findRail(inverse:Quaternion,slope:number) {
    source.copy(f.rail)
    fromWorld(source,inverse)
    // When drifting parallel to the rail, catch it a little ahead of the
    // suit rather than pulling the hand backwards alongside the helmet.
    const horizontal=slope*camera.aspect
    if(-goal.z*horizontal<Math.abs(goal.x)*1.18) {
      const rail=rails.find(r=>r.x===source.x&&source.z<=r.start&&source.z>=r.end)
      if(rail) {
        const ahead=elbow.set(0,0,-1).applyQuaternion(f.attitude)
        const reach=clamp(Math.abs(goal.x)*1.26/horizontal,.32,1.28)
        source.z=clamp(source.z+Math.sign(ahead.z)*reach,rail.end,rail.start)
        fromWorld(source,inverse)
      }
    }
  }

  function target(inverse:Quaternion,slope:number,signals:HandSignals):Task {
    const external=side<0?ctx.goals.left:ctx.goals.right
    if(f.stage===1 || f.stage===8) {
      if(external) fromWorld(external,inverse)
      else goal.set(side*.205,-.185,-.57)
      return 'pilot'
    }
    if(f.stage===7) {
      if(external) fromWorld(external,inverse)
      else goal.set(side*.204,-.064-.47*(1-f.tablet),-.46)
      return 'tablet'
    }
    if(f.held==='rail' && side*f.rail.x>0) {
      findRail(inverse,slope)
      if(goal.z<-.09)return 'rail'
    }
    if(side===1) {
      if(f.clock-signals.tapped<.32) {
        fromWorld(signals.tap,inverse)
        if(goal.z<-.12)return signals.pushed?'push':'point'
      }
      if(f.held==='handle'||(f.stage===3 && f.turn>=1 && f.stow<.88)) {
        if(external)fromWorld(external,inverse)
        else {
          source.set(1.39-.57*f.lift,-.09*Math.sin(turn*f.turn)-f.stow*1.68,
            -18+.09*Math.cos(turn*f.turn)+.36*f.stow)
          fromWorld(source,inverse)
        }
        if(goal.z<-.075)return 'grasp'
      }
      if(f.held==='crank') {
        if(external)fromWorld(external,inverse)
        else {
          source.set(.333*Math.cos(f.crank),-.333*Math.sin(f.crank),.122).add(targets.crank)
          fromWorld(source,inverse)
        }
        if(goal.z<-.075)return 'turn'
      }
      if(f.target==='top'||f.target==='bottom'||f.target==='handle'||f.target==='crank') {
        fromWorld(targets[f.target],inverse)
        if(goal.z<-.17) {
          const k=clamp(.40/-goal.z,.14,.74)
          goal.multiplyScalar(k)
          goal.x+=.18
          goal.y-=.17
          return 'reach'
        }
      }
    }
    const sway=.006*Math.sin(f.clock*1.55+side*.57)
    const depth=.46-.014*f.velocity.z
    goal.set(side*Math.min(.34,slope*camera.aspect*depth*.69)+sway,
      -depth*slope*1.05+sway, -depth)
    return 'float'
  }

  function prepare(dt:number,inverse:Quaternion,signals:HandSignals,snap:boolean) {
    const slope=Math.tan(camera.fov*Math.PI/360)
    const previous=task
    task=target(inverse,slope,signals)
    const selected=f.decision && (f.decision==='abort')===(side<0)
    const dip=clamp((f.clock-signals.decisionAt)/.39,0,1)
    pressure=task==='tablet' && selected?Math.sin(Math.PI*dip):0
    let desiredCurl=.26, desiredRoll=side*.22
    switch(task) {
      case 'tablet': desiredCurl=.79; desiredRoll=side*.09; break
      case 'pilot': desiredCurl=.88; desiredRoll=side*.14; break
      case 'rail': desiredCurl=.77; desiredRoll=side*.92; break
      case 'grasp': desiredCurl=.91; desiredRoll=.07+f.turn*.68; break
      case 'turn': desiredCurl=.88; desiredRoll=.25+.31*Math.sin(f.crank); break
      case 'point': desiredCurl=1; desiredRoll=.03; break
      case 'push': desiredCurl=.10; desiredRoll=.39; break
      case 'reach': desiredCurl=.22; desiredRoll=.28; break
    }
    // Map the hand's centre of pressure to the actual 3D control. Ease the
    // approach to the surface, then follow the moving handle without lag.
    const tracked=task==='pilot'||task==='tablet'||task==='turn'||task==='grasp'||task==='rail'
    const rate=task==='point'||task==='push'?40:tracked?24:11
    const pin=snap || (tracked && previous===task && contact.distanceToSquared(goal)<.0016)
    const k=snap?1:damping(rate,dt)
    contact.lerp(goal,pin?1:k)
    roll+=(desiredRoll-roll)*k
    curl+=(desiredCurl-curl)*k
    aim+=((task==='point'?1:0)-aim)*k
    const adjustment=clamp(slope/.57735,.78,1.3)
    const width=adjustment*clamp(camera.aspect/1.5,.8,1)
    const desiredScale=task==='tablet' || task==='pilot' ? .80*width :
      clamp(-contact.z/.32,.62,1)*adjustment
    scale+=(desiredScale-scale)*k
    gripClip.time=curl*gripClip.getClip().duration
    gripClip.setEffectiveWeight(1-aim)
    pointClip.time=.49
    pointClip.setEffectiveWeight(aim)
  }

  function solve(inverse:Quaternion) {
    // The elbow is behind and below the grip in helmet space. The upper
    // sleeve may extend past the near plane, but the glove stays in metres.
    const braced=task==='pilot'||task==='tablet'
    elbow.set(side*.315,braced ? -.285 : -.47,.055).sub(contact)
    const reach=elbow.length()
    pose.setFromUnitVectors(Z,elbow.normalize())
    pose.multiply(bump.setFromAxisAngle(Z,roll))
    mount.quaternion.copy(pose)
    armDepth=braced ? 1 : clamp((reach-.09*scale)/(.41*scale),1,5)
    mount.scale.set(scale,scale,scale*armDepth)
    hand.scale.set(1,1,1/armDepth)
    if(pressure>0) {
      thumbRest.copy(thumb.quaternion)
      thumb.quaternion.multiply(bump.setFromAxisAngle(Z,-side*pressure*.35))
    }
    // Query the animated marker after all finger tracks have been sampled.
    grip.getWorldPosition(wrist)
    if(aim>.001)wrist.lerp(tip.getWorldPosition(pointNow),aim)
    wrist.sub(f.eye).applyQuaternion(inverse)
    mount.position.add(wrist.subVectors(contact,wrist))
  }

  function restore() {
    // Avoid compounding a tablet press if an animation sampler is paused.
    if(pressure>0)thumb.quaternion.copy(thumbRest)
  }
  function inspect() {
    const marker=aim>.5?tip:grip
    const actual=marker.getWorldPosition(new Vector3())
    const desired=contact.clone().applyQuaternion(f.attitude).add(f.eye)
    return {task,curl,aim,armDepth,pressure,contact:actual.toArray(),goal:goal.clone()
      .applyQuaternion(f.attitude).add(f.eye).toArray(),error:actual.distanceTo(desired)}
  }
  return {prepare,solve,restore,inspect}
}
