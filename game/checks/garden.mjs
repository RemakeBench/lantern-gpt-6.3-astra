import {advance,brake,dist,strafe} from './flight.mjs'
import {glance,inspect,straighten} from './sweep.mjs'

const wrap=r=>Math.atan2(Math.sin(r),Math.cos(r))
const tube=(min,max)=>([x,y,z])=>Math.abs(x)<=2 && Math.abs(y)<=1.6 && min<=z && z<=max

const robot=f=>({
  mode:f.mode,xyz:f.robot,yaw:f.yaw,head:f.head,nod:f.nod,beams:f.beams,mist:f.mist,at:f.clock,
  player:f.eye,error:Math.abs(wrap(Math.atan2(f.eye[0]-f.robot[0],f.eye[2]-f.robot[2])-f.head)),
})
// Stay on thrust while looking down towards the approaching lamps. Start
// braking by elapsed time as well as distance to keep the greeting in view
// if we happen to catch the crawler moving in the other direction.
async function closeIn(log,arrival) {
  const [x,,z]=arrival.robot
  await inspect(log,[x+.52,-.78,z+.88],1.76)
  await log.wait('drift into beam',f=>f.eye[2]-f.robot[2]<1.52 || f.clock-arrival.clock>2.7,4,null,18)
}

async function inspectRacks(log) {
  await log.dwell(1.46)
  await inspect(log,[-1.425,.024,-31.31],3.06)
  await log.dwell(.97)
  await log.shot('05-vines')
  await inspect(log,[-1.385,-.617,-31.48],1.66)
  await log.dwell(1.51)
  // Retrace the turn before looking up the length of the aisle.
  await inspect(log,[-1.39,-.05,-31.45],1.3)
  await straighten(log,2.85)
  await log.dwell(1.23)
}

async function readTrays(log) {
  // Approach the labels from inside the aisle. Keep our original starting
  // line for the greeting, away from the moving arm on the opposite side.
  const [x]=log.last.flight.eye
  const close=await strafe(log,0,.545)
  await inspect(log,[1.16,-.314,-31.15],2.44)
  await log.shot('05-tray')
  await inspect(log,[1.42,.08,-31.27],1.45)
  await inspect(log,[1.44,.81,-31.17],2.17)
  await log.shot('05-canopy')
  await inspect(log,[1.38,.13,-31.48],1.94)
  await straighten(log,2.13)
  const back=await strafe(log,0,x)
  log.assert('read-trays',close.eye[0]>.45 && back.eye[0]<.4 && !back.met,
    {eye:close.eye,returned:back.eye,gas:back.fuel})
}

async function faceFollower(log) {
  // The crawler does not give chase until we have passed its working
  // position by 2.2 m. Turn in the aisle before reaching the last bay.
  const pass=await advance(log,-42.55,'pass-gardener')
  await glance(log,[-1,0,-.13],2.87)
  const aft=await glance(log,[0,0,1],3.05)
  // With the helmet facing +Z, reverse thrust now takes us to the cupola.
  // Keep an independent check on the suit's forward vector before thrust.
  const [x,y]=aft.attitude
  const directionZ=2*(x*x+y*y)-1
  log.assert('reverse-view',directionZ>.99,{eye:aft.eye,directionZ})
  const trail=await advance(log,-44.19,'follow-aisle',null,'s')
  const watching=await glance(log,[-.23,-.31,1],1.52)
  await log.shot('05-following')
  log.assert('watch-follow',watching.mode==='follow' && watching.robot[2]<pass.robot[2]-.2 &&
    watching.robot[2]>trail.eye[2],{from:pass.robot,to:watching.robot,eye:watching.eye})
  await glance(log,[0,0,1],1.35)
  await glance(log,[-1,0,.16],2.62)
  await straighten(log,2.95)
  return trail
}

async function watchMist(log,observe) {
  const check=await log.wait('outlet turns',f=>{ observe(f);return f.mode==='check' },7)
  const [x,,z]=check.robot
  // Follow the nozzle across to the irrigated bed. The maintenance
  // arm can change its working side independently of the drive direction.
  const bed=log.last.actors.keeper.mist.target
  await inspect(log,bed?[x*.56+bed[0]*.44,-.128,z+.11]:[x-.29,-.29,z],1.67)
  const spraying=await log.wait('airborne droplets',(f,s)=>{
    observe(f)
    return f.mode==='mist' && f.mist>.8 && s.actors?.keeper.mist.count>16
  },6)
  if (bed) await log.wait('droplets reach the bed',(f,s)=>f.mode==='mist' && s.actors.keeper.mist.strength>.05,4)
  await log.dwell(.32)
  const {mist,clips}=log.last.actors.keeper
  log.assert('spray',!spraying.lamp && mist.count>16,
    {mist,clips,robot:spraying.robot,eye:spraying.eye})
  await log.shot('05-mist')
}

async function seeEarth(log,beside) {
  const side=Math.sign(beside.robot[0]-beside.eye[0])
  // Meet the crawler's glance while it settles beside the window.
  await glance(log,[.69*side,-.346,-1],1.63)
  const glanceBack=await log.dwell(.23)
  const shared=robot(glanceBack)
  await log.shot('06-beside')
  await log.dwell(2.69)
  const horizon=robot(await log.wait('facing Earth together',f=>f.mode==='beside' && Math.cos(f.head)<-.85,3))
  log.assert('shared-glance',shared.error<.35 && Math.cos(horizon.head)<-.85,{shared,horizon})
  await straighten(log,2.26)
  await log.wait('night side',(_,s)=>s.orbit?.night>.995,15)
  await log.dwell(1.96)
  await log.shot('06-window')
  await advance(log,-49.55,'at-glass')
  await log.wait('companion at glass',f=>f.mode==='beside',9)
  await glance(log,[-.045,.048,-1],1.33)
  await log.dwell(1.54)
  await log.shot('06-cupola')
  await glance(log,[.225,.069,-1],3.73)
  await log.dwell(1.27)
  await glance(log,[.088,-.116,-1],2.59)
  await log.dwell(1.96)
  if (log.excursion) {
    const [x,,z]=log.last.flight.robot
    await inspect(log,[x,-.54,z],2.96)
    await log.shot('06-companion')
    await straighten(log,2.69)
    await advance(log,-50.09,'near-pane')
    await glance(log,[-.354,.137,-1],2.36)
    await log.shot('06-aurora')
    await glance(log,[-.24,-.213,-1],2.28)
    await log.shot('06-cities')
    await glance(log,[.194,-.16,-1],2.75)
    await straighten(log,2.16)
  }
}

export async function garden(log) {
  const first=await advance(log,-30.72,'cross-hatch')
  await log.mark(5,'greenhouse',tube(-46,-30))
  await log.shot('05-greenhouse')
  if (log.explore) await inspectRacks(log)
  if (log.excursion) await readTrays(log)
  const patrol=[]
  let displacement=0,mist=0
  await log.wait('observe rack inspection',f=>{
    if (patrol.at(-1)?.mode!==f.mode) patrol.push(robot(f))
    displacement=Math.max(displacement,dist(first.robot,f.robot))
    mist=Math.max(mist,f.mist)
    return ['travel','check','mist'].every(mode=>patrol.some(x=>x.mode===mode)) && displacement>.24 && mist>.1
  },32,null,90)
  log.assert('tend-racks',patrol.some(x=>x.mode==='travel') && patrol.some(x=>x.mode==='mist'),
    {patrol,displacement,mist})
  await log.keys('w')
  let before=robot(log.last.flight)
  const arrival=await log.wait('meeting',f=>f.mode==='notice',35,f=>{before=robot(f)})
  if (log.explore) await closeIn(log,arrival)
  await brake(log)
  const turned=await log.wait('headlamps',(f,s)=>f.mode==='notice' && f.beams && robot(f).error<.12 &&
    (!log.explore || s.actors?.keeper.beam.cd>.5),5)
  const after=robot(turned)
  const yawChange=Math.abs(wrap(after.head-before.head))
  log.assert('greet',!before.beams && after.beams && after.error<.12 && yawChange>.08 &&
      Math.abs(arrival.eye[2]-arrival.robot[2])<3.5,
    {before,after,yawChange})
  if (log.explore) {
    const {beam}=log.last.actors.keeper
    const range=dist(turned.eye,beam.origin)
    log.assert('face-to-face',range<2.38 && beam.cd>.5 && !turned.lamp,
      {eye:turned.eye,beam,range,seconds:turned.clock-arrival.clock})
  }
  await log.shot('05-contact')
  const routine=[]
  const observe=f=>{
    if (routine.at(-1)?.mode!==f.mode) routine.push(robot(f))
    return f.mode==='follow'
  }
  if (log.explore) await watchMist(log,observe)
  const shadow=await log.wait('return to tending',observe,24)
  log.assert('resume-work',shadow.met && routine.some(r=>r.mode==='check') && routine.some(r=>r.mode==='mist'),{routine})
  if (log.explore) {
    await straighten(log,2.26)
    await strafe(log,0,.158)
    await strafe(log,1,.01)
  }
  const trail=log.excursion ? await faceFollower(log) :
    await advance(log,log.explore?-44.19:-44.8,'follow-aisle')
  const near=await log.wait('follow distance',f=>f.mode==='follow' && f.robot[2]>f.eye[2] && f.robot[2]-f.eye[2]<4,12)
  log.assert('follow',dist(near.robot,shadow.robot)>.4,
    {from:shadow.robot,to:near.robot,eye:trail.eye,gap:near.robot[2]-near.eye[2]})
  if (log.explore) {
    await inspect(log,[1.423,-.117,-44.84],2.37)
    await log.dwell(1.18)
    await log.shot('05-harvest')
    await inspect(log,[1.32,.157,-44.99],1.35)
    await log.dwell(.91)
    await straighten(log,2.21)
    await log.dwell(1.33)
  }
  let dusk=false
  await advance(log,-48.3,'enter-cupola',async ()=>{
    if (log.explore && !dusk && log.last.orbit?.night>.43) {
      dusk=true
      await log.shot('06-dusk')
    }
  })
  await log.mark(6,'cupola',tube(-51,-46))
  const beside=await log.wait('join at glass',f=>f.mode==='beside' && Math.abs(f.robot[2]-f.eye[2])<1.35,12)
  log.assert('beside',beside.mode==='beside' && Math.abs(beside.robot[0]-beside.eye[0])>.35,
    {from:near.robot,to:beside.robot,eye:beside.eye})
  if (log.explore) return seeEarth(log,beside)
  await log.dwell(log.args.slow?5:1)
  await log.shot('06-cupola')
  // Glance sideways at G-03 before raising the tablet. The default
  // straight-ahead view only catches the edge of its lamps.
  const side=Math.sign(beside.robot[0]-beside.eye[0])
  const [x,y]=log.cursor
  for (let i=1;i<=18;i++) {
    const at=(1-Math.cos(Math.PI*i/18))*.5
    await log.move(x+215*side*at,y+105*at,2)
    await log.frames(1)
  }
  await log.dwell(log.args.slow ? 2.5 : .55)
  await log.shot('06-beside')
  await log.tap('x')
  await log.wait('look back at Earth',f=>Math.abs(f.attitude[3])>.99999,3)
}

