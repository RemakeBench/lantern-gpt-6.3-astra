import {Vector3, Quaternion} from 'three'
import {glance,inspect,straighten} from './sweep.mjs'

export const length = v=>Math.hypot(...v)
export const dist = (a,b)=>length(a.map((x,i)=>x-b[i]))
const q = f=>new Quaternion(...f.attitude)
const identity = new Quaternion()
const angle = f=>q(f).angleTo(identity)
const forward = f=>new Vector3(0,0,-1).applyQuaternion(q(f))
const near = (a,b,eps)=>Math.abs(a-b)<eps

export async function brake(log) {
  await log.keys('ShiftLeft')
  const stopped = await log.wait('brakes',f=>length(f.velocity)<.002,4,null,30)
  await log.keys()
  return stopped
}

async function level(log) {
  await log.tap('x')
  return log.wait('auto-level',f=>angle(f)<.008,6)
}

// Horizontal and vertical axes have their own stabilisers on the tug.
// Anticipate their stopping distance while continuing forward.
export async function dock(log,overspeed) {
  const initial = await log.sample()
  await log.keys('w')
  const moving = await log.dwell(1.1)
  await log.keys()
  const from=initial.flight.eye
  if (log.last.frames<=initial.frames+1 || moving.stage!==1 || moving.age-initial.flight.age<1)
    throw Error('No sustained tug simulation during W')
  log.assert('input',from[2]-moving.eye[2]>.10 && moving.closing>.15,
    {from,to:moving.eye,closing:moving.closing,seconds:moving.age-initial.flight.age})
  const stopped=await brake(log)
  log.assert('brake',length(stopped.velocity)<.002,{before:moving.velocity,after:stopped.velocity})
  if (log.explore) await survey(log)
  else if (overspeed) await look(log)
  const start = stopped.eye
  await log.keys('w','a','Space')
  const centered=await log.wait('align with docking port',f=>f.offset<.24 && Math.hypot(...f.velocity.slice(0,2))<.05,
    15,async f=>{
      const keys=['w']
      for (const [i,pos,neg] of [[0,'d','a'],[1,'Space','c']]) {
        const speed=f.velocity[i]
        const coast=f.eye[i]+speed*(Math.abs(speed)/3.2+.035)
        if (Math.abs(coast)>.065) keys.push(coast>0 ? neg : pos)
      }
      await log.keys(...keys)
    })
  await log.keys('w')
  log.assert('lateral-thrust',centered.eye[0]<start[0]-1 && centered.eye[1]>start[1]+.85,
    {from:start,to:centered.eye,offset:centered.offset,tilt:centered.tilt})
  if (log.explore) {
    // Once at cruise speed, let go of W. Momentum carries us towards A
    // without using a sideways component of thrust when admiring the ring.
    await log.wait('cruise',f=>f.closing>1.1,20)
    await log.keys()
    await log.wait('port wing',f=>f.range<44,40)
    await glance(log,[-.235,.057,-1],2.35)
    await log.dwell(1.07)
    await glance(log,[-.31,-.07,-1],2.55)
    await straighten(log,2.28)
    await log.wait('solar mirror',f=>f.range<28,40)
    await glance(log,[.163,-.044,-1],1.74)
    await log.dwell(.84)
    await straighten(log,1.86)
    if (log.excursion) await inspectBerth(log)
  }
  await log.wait('port approach',f=>f.range<(log.explore?9.55:14),100,null,65)
  await log.shot('01-approach')
  if (overspeed) {
    if (log.explore) {
      // A late brake still exceeds the published capture speed. Leave the
      // first attempt and the resulting correction in the uninterrupted take.
      await log.wait('late braking',f=>f.range<1.49,20)
      await log.keys('ShiftLeft')
      await log.wait('partial brake',f=>f.closing<.56,4,null,14)
      await log.keys()
    }
    const rejected=await log.wait('hard contact',f=>f.contacts.length>0,40)
    await log.keys()
    const first=rejected.contacts[0]
    log.assert('hard-contact',!first.soft && first.speed>.3 && near(first.eye[2],1.6,.10)
      && rejected.closing<0 && !!rejected.warning,
      {contact:first,rebound:rejected.closing,warning:rejected.warning})
    await log.shot('01-warning')
    const bounce=await log.dwell(log.explore?2.4:.92)
    log.assert('bounce',bounce.range>.15,{range:bounce.range,eye:bounce.eye})
  } else {
    await log.wait('braking point',f=>f.range<3.7,40)
  }
  const brakePoint=await brake(log)
  if (log.explore) await log.dwell(1.25)
  log.assert('final-approach',brakePoint.range>0 && brakePoint.range<4,
    {eye:brakePoint.eye,range:brakePoint.range,closing:brakePoint.closing})
  await log.keys('w')
  const touch=await log.wait('soft contact',f=>f.contacts.length>(overspeed?1:0),45)
  await log.keys()
  const last=touch.contacts.at(-1)
  log.assert('soft-contact',last.soft && last.speed>0 && last.speed<=.30 && near(last.eye[2],1.6,.10)
    && Math.hypot(last.eye[0],last.eye[1])<.75 && last.tilt<.22,{contact:last})
  if (log.explore) {
    // Reposition the mouse while the latch holds the craft. Leave extra
    // room on the left for the long look back at the sunlit corridor.
    await log.move(log.excursion?820:614,412,12)
    await log.wait('latch lamps',f=>f.docked && f.stage===1,3)
    await log.dwell(.58)
    if (log.last.flight.stage===1) await log.shot('01-secure')
  }
  await log.wait('airlock transfer',f=>f.stage===2,10)
}

async function inspectBerth(log) {
  // A mid-approach stop leaves room to re-establish cruise before the
  // contact tests. Sidestep to inspect the rotating habitat and the collar.
  await log.wait('survey distance',f=>f.range<16,18)
  const start=await brake(log)
  const feed=log.last.video.frames
  const side=await strafe(log,0,1.32)
  await inspect(log,[13.9,6.5,-22.4],2.53)
  await log.shot('01-habitat')
  await inspect(log,[15.7,-2.8,-22.4],1.96)
  await inspect(log,[1.8,-.1,-.54],2.4)
  await inspect(log,[.008,2.31,-.538],1.46)
  await log.shot('01-collar')
  await straighten(log,1.68)
  const aligned=await strafe(log,0,0)
  log.assert('berth-survey',side.eye[0]>1 && aligned.offset<.2 && aligned.range>12 &&
    Math.abs(aligned.range-start.range)<.1 && log.last.video.frames>feed,
    {range:start.range,side:side.eye,aligned:aligned.eye,feed:[feed,log.last.video.frames]})
  await log.keys('w')
  await log.wait('resume cruise',f=>f.closing>1.1,5)
  await log.keys()
}

async function survey(log) {
  const start=(await log.sample()).flight
  const moved=await glance(log,[.128,.089,-1],1.46)
  const ray=forward(moved)
  log.assert('mouse-look',ray.x>.035 && ray.y>.025 && q(start).angleTo(q(moved))>.07,
    {direction:ray.toArray(),angle:q(start).angleTo(q(moved))})
  if (start.stage===1) {
    await log.dwell(.65)
    await glance(log,[.47,-.137,-1],2.26)
    await log.shot('01-earth')
    await log.dwell(1.56)
    await straighten(log,2.31)
  } else {
    await glance(log,[.66,.29,-1],2.08)
    await log.shot('02-shafts')
    await log.dwell(1.12)
    await straighten(log,2.34)
  }
  // Brief opposite rolls, then apply the game's own horizon trim.
  await log.keys('q')
  const left=await log.dwell(.14)
  await log.keys()
  await log.dwell(.73)
  await log.keys('e')
  const right=await log.dwell(.34)
  await log.keys()
  log.assert('roll',left.attitude[2]*right.attitude[2]<-.002,
    {left:left.attitude,right:right.attitude})
  await log.dwell(.53)
  const aligned=await level(log)
  log.assert('auto-level',angle(right)>.075 && angle(aligned)<.008,
    {before:angle(right),after:angle(aligned)})
}

export async function look(log) {
  const start=(await log.sample()).flight
  await log.shift(64,-44,8)
  const moved=await log.frames(4)
  const ray=forward(moved)
  log.assert('mouse-look',ray.x>.035 && ray.y>.025 && q(start).angleTo(q(moved))>.07,
    {pixels:[64,-44],direction:ray.toArray(),angle:q(start).angleTo(q(moved))})
  await log.shift(-64,44,8)
  await log.frames()
  await level(log)
  await log.keys('q')
  const left=await log.dwell(.28)
  await log.keys('e')
  const right=await log.dwell(.64)
  await log.keys()
  log.assert('roll',left.attitude[2]*right.attitude[2]<-.005,
    {left:left.attitude,right:right.attitude})
  const aligned=await level(log)
  log.assert('auto-level',angle(right)>.10 && angle(aligned)<.008,
    {before:angle(right),after:angle(aligned)})
}

// Linear brake, inertial coast and finite thruster reserve. Never inject
// coordinates. Close the loop against the observed position after braking.
export async function strafe(log,axis,goal,tolerance=.075) {
  const keys=[['a','d'],['c','Space'],['w','s']][axis]
  let f=(await log.sample()).flight
  for(let attempt=0;attempt<4;attempt++){
    if (Math.abs(f.eye[axis]-goal)<tolerance) return f
    const sign=Math.sign(goal-f.eye[axis])
    await log.keys(keys[sign>0?1:0])
    await log.wait('translate '+axis,t=>{
      const speed=Math.abs(t.velocity[axis])
      return sign*(goal-t.eye[axis])<=speed*(speed/3.7+.035)
    },8,null,28)
    f=await brake(log)
  }
  log.assert('strafe-'+axis,Math.abs(f.eye[axis]-goal)<tolerance,{goal,eye:f.eye})
  return f
}

export async function advance(log,goal,code,onStep,forwardKey='w') {
  const start = (await log.sample()).flight
  let best=start.eye[2]
  let progress=performance.now(),stuck=false
  let intervalStart=start.clock
  let thrust=start.velocity[2]>-.62
  if (thrust) await log.keys(forwardKey)
  await log.wait(code,f=>{
    const speed=Math.max(0,-f.velocity[2])
    const z=f.eye[2]
    if (z<=goal+speed*(speed/3.7+.04)) return true
    if (z<best-.09) {best=z;progress=performance.now();intervalStart=f.clock}
    // A physical obstruction leaves frames advancing and thrust commanded
    // while the player makes no forward progress. A hung tab is a harness error.
    stuck=f.clock-intervalStart>3 && performance.now()-progress>2100
    return stuck
  },70,async f=>{
    if (onStep) await onStep(f)
    if (thrust && f.velocity[2]<-.62) {await log.keys();thrust=false}
    if (!thrust && f.velocity[2]>-.51) {await log.keys(forwardKey);thrust=true}
  },65)
  const at=(await log.sample()).flight
  const end=await brake(log)
  log.assert(code,!stuck && near(end.eye[2],goal,.25),{
    from:start.eye,to:end.eye,targetZ:goal,fuel:end.fuel,stuck,preBrake:at.velocity,
    stallSeconds:stuck?at.clock-intervalStart:0,forwardHeld:thrust,
  })
  return end
}

async function lookAft(log) {
  // Swing wide along the lockers, sight between the bulkheads towards
  // the tug, and pick up the sunlight coming through the long slots.
  await glance(log,[-1,0,-.26],2.85)
  await log.shot('02-sidewall')
  const aft=await glance(log,[-.14,0,1],3.39)
  log.assert('look-aft',forward(aft).z>.97,{eye:aft.eye,direction:forward(aft).toArray()})
  await log.shot('02-airlock')
  await inspect(log,[1.78,.72,-5],2.14)
  await log.dwell(.89)
  await log.shot('02-slots')
  await glance(log,[-.17,0,1],2.09)
  await glance(log,[-1,0,-.26],3.04)
  await straighten(log,2.42)
}

async function sendMarker(log) {
  const close=await advance(log,-10.79,'approach-marker')
  const pen=close.cargo[2]
  await aim(log,'object',pen.pos)
  await log.shot('02-marker')
  await log.dwell(.8)
  await log.button(true)
  const pushed=(await log.button(false)).cargo[2]
  const away=(await log.dwell(1.05)).cargo[2]
  log.assert('loose-marker',pushed.pushed && length(pushed.vel)>.7 && dist(away.pos,pen.pos)>.4,
    {from:pen.pos,velocity:pushed.vel,to:away.pos})
  await inspect(log,away.pos,1.07)
  await straighten(log,1.9)
}

export async function corridor(log) {
  if (log.explore) await survey(log)
  else await look(log)
  const start=(await log.sample()).flight
  // Test reverse and vertical thrusters before grasping a rail.
  await log.keys('s','c')
  const returning=await log.dwell(.62)
  const rest=await brake(log)
  log.assert('reverse-descend',rest.eye[1]<start.eye[1]-.06 && rest.eye[2]>start.eye[2]+.06,
    {from:start.eye,velocity:returning.velocity,to:rest.eye})
  const placed=await strafe(log,0,.84)
  log.assert('rail-approach',dist(placed.eye,placed.rail)<1.1 && placed.fuel<start.fuel-.01,
    {eye:placed.eye,anchor:placed.rail,gasBefore:start.fuel,gasAfter:placed.fuel})
  if (log.explore) {
    const [x,y,z]=placed.rail
    await inspect(log,[x,y,z-.88],2.04)
    await log.dwell(.78)
  }
  await log.button(true)
  const grabbed=await log.wait('grasp',f=>f.held==='rail',3)
  const charged=await log.wait('refuel',f=>f.fuel>.995,5)
  log.assert('rail-charge',charged.fuel>placed.fuel+.02 && length(charged.velocity)<.01,
    {from:placed.fuel,to:charged.fuel,anchor:grabbed.rail,velocity:charged.velocity})
  if (log.explore) await log.dwell(.87)
  await log.shot('02-rail')
  if (log.explore) {
    await log.dwell(1.08)
    await inspect(log,[.055,-.045,-4.59],2.46)
    await log.dwell(.71)
  }
  await log.keys('w')
  const released=await log.button(false)
  await log.keys()
  const coasting=await log.dwell(.95)
  log.assert('push-and-drift',coasting.pushes>placed.pushes && coasting.eye[2]<released.eye[2]-.36
    && coasting.velocity[2]<-.3 && coasting.held!=='rail',
    {from:released.eye,to:coasting.eye,initial:released.velocity,final:coasting.velocity,pushes:coasting.pushes})
  if (!log.explore) {
    await brake(log)
    await strafe(log,0,.08)
    await strafe(log,1,-.10)
  }
  let nearObject=await advance(log,log.explore?-4.59:-4.26,'approach-object')
  if (log.explore) {
    const [x,y,z]=nearObject.cargo[0].pos
    // Catch the edge of the water pouch to send it clear of the checklist.
    await inspect(log,[x+.11,y-.068,z],1.17)
    await log.dwell(1.54)
    await log.shot('02-water')
    nearObject=await log.dwell(.61)
  }
  const object=nearObject.cargo[0]
  log.assert('target-object',nearObject.target==='object',
    {eye:nearObject.eye,object:object.pos,target:nearObject.target})
  await log.button(true)
  const flicked=(await log.button(false)).cargo[0]
  log.assert('push-impulse',!object.pushed && flicked.pushed && length(flicked.vel)>.7,
    {from:object.vel,to:flicked.vel,eye:nearObject.eye,object:flicked.pos})
  if (log.explore) {
    await log.dwell(1.7)
    await straighten(log,1.35)
    await advance(log,-8.5,'approach-card')
    const near=await strafe(log,0,-.456)
    const [u,v,w]=near.cargo[1].pos
    await inspect(log,[u+.086,v-.025,w],1.64)
    await log.dwell(.46)
    await log.shot('02-lock-check')
    await log.dwell(.8)
    await straighten(log,1.32)
    await inspect(log,[1.78,.69,-9.25],2.96)
    await log.dwell(1.19)
    await log.shot('02-porthole')
    await straighten(log,2.79)
    if (log.excursion) await lookAft(log)
    await strafe(log,0,.066)
    if (log.excursion) await sendMarker(log)
  }
  const arrived=await advance(log,-13.55,'corridor')
  const out=arrived.cargo[0]
  log.assert('push-object',out.pushed && dist(out.pos,object.pos)>.20,
    {from:object.pos,to:out.pos,travel:dist(out.pos,object.pos),velocity:out.vel,spin:out.spin})
}

export async function recenter(log,x=375,y=380) {
  await log.move(x,y,20)
  await log.frames(3)
  await level(log)
}

// Convert the angular error in the camera's own coordinate system to mouse
// travel. Re-measure after each short sweep to catch signs and gain errors.
export async function aim(log,target,point) {
  let f=(await log.sample()).flight
  if (log.explore) {
    const ray=forward(f), aim=new Vector3(...point).sub(new Vector3(...f.eye))
    const angle=ray.angleTo(aim)
    if (angle>.012) f=await inspect(log,point,.56+angle*1.75)
  }
  let error=Infinity
  for (let i=0;i<24;i++) {
    const delta=new Vector3(...point).sub(new Vector3(...f.eye)).applyQuaternion(q(f).invert()).normalize()
    error=Math.acos(Math.min(1,-delta.z))
    if (error<.025 && f.target===target) break
    const gain=.0025*log.last.settings.sensitivity
    const dx=Math.atan2(delta.x,-delta.z)/gain,dy=-Math.asin(delta.y)/gain
    const factor=Math.min(.90,115/Math.max(1,Math.abs(dx),Math.abs(dy)))
    const x=Math.round(dx*factor),y=Math.round(dy*factor)
    if (!(x||y)) break
    await log.shift(x,y,Math.ceil(Math.hypot(x,y)/12))
    f=await log.frames(3)
  }
  log.assert('target-'+target,f.target===target && error<.055,
    {eye:f.eye,point,direction:forward(f).toArray(),angularError:error,observed:f.target,cursor:log.cursor})
  return f
}
