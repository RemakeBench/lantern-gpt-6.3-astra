import {setTimeout as delay} from 'node:timers/promises'
import {garden} from './garden.mjs'
import {inspect,straighten,stroke} from './sweep.mjs'
import {recordMix} from './sound.mjs'
import {advance,aim,brake,corridor,dist,dock,recenter,strafe} from './flight.mjs'

const topside=[1.42,.195,-18.12], underside=[1.42,-.195,-18.12]
const handle=[1.39,0,-17.91], wheel=[.22,-.02,-29.78]
const tube=(min,max)=>([x,y,z])=>Math.abs(x)<=2 && Math.abs(y)<=1.6 && min<=z && z<=max
async function menu(log) {
  const f=await log.wait('first live frame',(f,s)=>s.frames>=3 && f.stage===0,10)
  log.report.backend=log.last.backend
  log.report.buffer=log.last.buffer
  log.assert('renderer',log.args.gl ? log.last.backend==='WebGL2' :
    ['WebGPU','WebGL2'].includes(log.last.backend),{backend:log.last.backend,buffer:log.last.buffer})
  await log.mark(0,'flyby',([x,y,z])=>x>=-93.16 && x<=-58.81 && y>=-15.25 && y<=4.75 && z>=40.25 && z<=56.72)
  const later=await log.dwell(log.explore ? 7.7 : log.args.slow ? 5 : 1.1)
  log.assert('flyby-motion',dist(f.eye,later.eye)>.1,{from:f.eye,to:later.eye})
  await log.shot('00-title')
}
// Read both sets of bindings. With a 2x mouse, a half-turn fits within
// either side of the pad. Change this through the actual menu in Chrome.
async function prepare(log) {
  await log.click('Controls')
  await log.shot('00-keyboard')
  await log.dwell(4.2)
  await log.click('Gamepad')
  await log.dwell(2.45)
  await log.shot('00-gamepad')
  await log.click('Keyboard + mouse')
  await log.dwell(.87)
  await log.click('Back')
  await log.click('Settings')
  const initial=log.last.settings.sensitivity
  await log.click('#sensitivity')
  await log.frames()
  for(let i=0;i<20 && log.last.settings.sensitivity<2;i++) await log.tap('ArrowRight')
  log.assert('half-turn-setting',log.last.settings.sensitivity===2,
    {before:initial,after:log.last.settings.sensitivity})
  await log.shot('00-sensitivity')
  await log.dwell(.85)
  await log.click('Back')
  await log.dwell(.72)
}

async function start(log,button='Start') {
  await log.click(button)
  if (log.args.audio && log.report.video) await recordMix(log)
  await log.wait(button, (f,s)=>f.stage===1 && s.active && (s.locked || s.paused),6)
  await log.frames(3)
  if (log.last.paused && !log.last.locked) {
    const alert=await log.page.getByRole('alert').innerText({timeout:1500})
    const focused=await log.page.evaluate(()=>document.hasFocus())
    log.assert('lock-retry',/resume/i.test(alert),{alert,focused})
    await log.shot('lock-retry')
    await log.click('Resume')
    await log.frames(4)
  }
  log.assert('pointer-lock',log.last.locked,{button,locked:log.last.locked})
  await log.mark(1,'tug',([x,y,z])=>dist([x,y,z],[1.85,-1.2,54])<.2)
}

async function recorder(log) {
  await log.mark(3,'avionics',tube(-23,-13))
  if (log.explore) {
    await log.dwell(1.26)
    await inspect(log,[1.52,.21,-18.26],1.54)
    await log.shot('03-avionics')
    await log.dwell(1.17)
    await straighten(log,1.37)
  }
  const unlit=await advance(log,log.explore?-17.83:-17.55,'approach-recorder')
  await strafe(log,0,log.explore ? .435 : .30)
  await strafe(log,1,log.explore ? .065 : 0)
  if (log.explore) {
    await inspect(log,[1.52,-.061,-18.32],2.65)
    await log.dwell(1.21)
  } else await aim(log,'top',topside)
  await log.shot('03-leds')
  if (log.explore) await log.dwell(.87)
  const lit=await log.tap('f')
  log.assert('suit-light',!unlit.lamp && lit.lamp && lit.leds===5,
    {before:unlit.lamp,after:lit.lamp,leds:lit.leds})
  if (log.explore) {
    await inspect(log,[1.51,.013,-18.21],.93)
    await log.dwell(1.23)
  }
  await log.shot('03-recorder')
  if (log.excursion) {
    // Trace the live distribution strip up to the breakers above the tray.
    await inspect(log,[1.58,.12,-18.83],1.78)
    await inspect(log,[1.57,.60,-18.79],1.25)
    await log.shot('03-bus')
    await inspect(log,[1.54,.56,-18.21],1.62)
    await log.dwell(.91)
    await inspect(log,[1.49,.31,-18.12],1.15)
  }
  for (const [i,name,point] of [[0,'top',topside],[1,'bottom',underside]]) {
    const before=await aim(log,name,point)
    if (log.explore) await log.dwell(.8)
    await log.button(true)
    if (log.explore) await log.dwell(.14)
    const after=await log.button(false)
    if (log.explore) await log.dwell(.86)
    log.assert('latch-'+name,!before.latches[i] && after.latches[i] && after.latches[1-i]===before.latches[1-i],
      {before:before.latches,after:after.latches,eye:after.eye})
  }
  // Grasp the near side of the handle. Back off its centre slightly
  // so both the hand and the diode bank fit as the sled comes out.
  const ready=await aim(log,'handle',log.explore?[1.39,.073,-18.073]:handle)
  if (log.explore) await log.dwell(.9)
  let pulled=await log.button(true)
  log.assert('handle-grip',pulled.held==='handle' && !pulled.lift && !pulled.turn,
    {held:pulled.held,lift:pulled.lift,turn:pulled.turn})
  if (log.explore) {
    await log.dwell(.64)
    pulled=await stroke(log,1.92,t=>[-190*t/log.last.settings.sensitivity,0])
  }
  for (let i=0;i<14 && pulled.lift<1;i++) {
    await log.shift(-23,0,4)
    pulled=await log.frames(2)
  }
  log.assert('extract',pulled.lift===1 && pulled.turn<.2,
    {before:ready.lift,after:pulled.lift,turn:pulled.turn})
  if (log.explore) await log.dwell(.68)
  await log.shot('03-extracted')
  if (log.explore) {
    await log.dwell(1.16)
    pulled=await stroke(log,1.73,t=>[0,-180*t/log.last.settings.sensitivity])
  }
  for (let i=0;i<14 && pulled.turn<1;i++) {
    await log.shift(0,-20,4)
    pulled=await log.frames(2)
  }
  await log.button(false)
  log.assert('turn-recorder',pulled.turn===1,{before:ready.turn,after:pulled.turn})
  const lights=[{leds:ready.leds,power:ready.power,time:ready.clock}]
  const observe=f=>{
    if (lights.at(-1).leds!==f.leds) lights.push({leds:f.leds,power:f.power,time:f.clock})
    return !f.leds && f.stage===4 && f.power<.05
  }
  if (log.explore) {
    // The row rotates to the top of the case. Follow it as the grasp
    // releases. Capture only the middle count to avoid a PNG stall per LED.
    await inspect(log,[.95,.192,-18.017],.61)
    const half=await log.wait('middle diode',f=>observe(f) || f.leds<=3,6)
    if (half.leds===3) await log.shot('03-three')
    await log.wait('last diode',f=>observe(f) || !f.leds,6)
    if (log.last.flight.lamp) await log.tap('f')
  }
  const dead=await log.wait('power down',observe,12)
  log.assert('extinguish',lights.map(x=>x.leds).join(',')==='5,4,3,2,1,0'
    && ready.power>.9 && dead.power<.05,{lights,finalPower:dead.power})
  await log.mark(4,'last-light',tube(-19,-16))
  const off=dead.lamp?await log.tap('f'):dead
  log.assert('lamp-off',!off.lamp,{lamp:off.lamp})
  if (log.explore) {
    await log.dwell(.71)
    if (log.excursion) {
      // After stowing the case, use the lamp to check the empty socket
      // and follow one of the dead light strips. Leave the guide visible.
      await log.tap('f')
      await inspect(log,[1.83,0,-18.2],1.46)
      const socket=await log.dwell(.82)
      log.assert('empty-socket',socket.lamp && socket.power===0 && socket.stow===1 &&
        !log.last.hardware.casePresent,{eye:socket.eye,power:socket.power,stow:socket.stow})
      await log.shot('04-socket')
      await inspect(log,[1.57,.04,-17.71],1.76)
      await inspect(log,[1.57,-.49,-17.71],1.33)
      await inspect(log,[1.56,-.29,-18.24],1.41)
      await log.tap('f')
    }
    await straighten(log,2.33)
    await inspect(log,[.17,-1.52,-27.42],1.18)
    await log.dwell(1.78)
  } else await recenter(log)
  await log.shot('04-seam')
}

async function followSeam(log) {
  // Let the floor light lead into a second push. Recharging here leaves
  // room for a slower flight alongside the plants and up to the glass.
  await inspect(log,[.22,-1.55,-21.15],1.75)
  await log.dwell(.97)
  await straighten(log,1.68)
  await advance(log,-24.3,'follow-seam')
  await log.shot('04-gate')
  const near=await strafe(log,0,.872)
  const [x,y,z]=near.rail
  await inspect(log,[x,y,z-.91],1.83)
  await log.dwell(.56)
  await log.button(true)
  const charged=await log.wait('second rail',f=>f.held==='rail' && f.fuel>.995,5)
  log.assert('recharge',charged.fuel>near.fuel+.04,{from:near.fuel,to:charged.fuel,anchor:charged.rail})
  await log.dwell(.61)
  await inspect(log,[.244,-.013,-28.73],2.32)
  await log.dwell(.92)
  const released=await log.button(false)
  log.assert('hatch-push',released.pushes>near.pushes && released.velocity[2]<-.55,
    {from:released.eye,velocity:released.velocity,pushes:released.pushes})
  await advance(log,-28.73,'approach-wheel')
  await log.dwell(.86)
  const lit=await log.tap('f')
  log.assert('wheel-light',lit.lamp,{eye:lit.eye,lamp:lit.lamp})
  await log.dwell(.93)
}

async function turnWheel(log,angles) {
  // The glove follows the actual rotating grip. Trace half a turn on the
  // pad, release to reposition, then finish with the ratchet stroke.
  const radius=650/(2*Math.PI*log.last.settings.sensitivity)
  const watch=f=>{if (angles.at(-1)!==f.crank) angles.push(f.crank)}
  const arc=(a,b,time)=>stroke(log,time,t=>{
    const r=a+(b-a)*t
    return [radius*(Math.sin(r)-Math.sin(a)),radius*(Math.cos(a)-Math.cos(r))]
  },watch)
  await log.dwell(.76)
  const first=await arc(0,.34,.74)
  await log.dwell(.45)
  const hand=log.last.actors?.suit.right
  log.assert('hand-on-wheel',first.lamp && first.held==='crank' && first.crank>.09 && first.crank<.95 &&
    hand?.task==='turn',{radians:first.crank,lamp:first.lamp,hand})
  await log.shot('04-hatch')
  await log.dwell(.69)
  const half=await arc(.34,3.58,2.76)
  await log.button(false)
  await log.dwell(.86)
  const again=await log.button(true)
  log.assert('regrip',again.held==='crank' && Math.abs(again.crank-half.crank)<.001,
    {released:half.crank,gripped:again.crank})
  await log.dwell(.53)
  const pixels=Math.ceil((2*Math.PI-again.crank)*radius)
  return stroke(log,2.22,t=>[pixels*t,0],watch)
}

async function crank(log) {
  if (log.explore) await followSeam(log)
  else await advance(log,-28.62,'approach-wheel')
  if (log.excursion) {
    await inspect(log,[-1.54,.01,-29.28],2.69)
    await log.shot('04-manifold')
    await inspect(log,[-.71,.27,-29.67],1.73)
    await straighten(log,1.82)
    await inspect(log,[.16,1.39,-29.28],2.45)
    await log.shot('04-number')
    await inspect(log,[.21,.52,-29.89],1.82)
  }
  const start=await aim(log,'crank',log.explore?[.283,.135,-29.78]:wheel)
  if (log.explore) await log.dwell(.94)
  else await log.shot('04-hatch')
  let held=await log.button(true)
  const angles=[start.crank]
  if (log.explore) held=await turnWheel(log,angles)
  for (let i=0;i<30 && held.crank<2*Math.PI;i++) {
    await log.shift(27,0,5)
    held=await log.frames(2)
    angles.push(held.crank)
  }
  await log.button(false)
  log.assert('turn-crank',start.crank===0 && angles.length>3 && held.crank===Math.PI*2 &&
    angles.every((x,i)=>!i || x+(log.explore ? .01 : 0)>=angles[i-1]),{angles})
  if (log.explore) {
    const off=await log.tap('f')
    log.assert('mist-light',!off.lamp,{lamp:off.lamp,door:off.door})
    await straighten(log,1.24)
  }
  const open=await log.wait('retract',f=>f.door>=.999,6)
  log.assert('retract-hatch',start.door===0 && open.door>=.999,
    {before:start.door,after:open.door,seconds:open.clock-held.clock})
  await log.shot('04-open')
  if (log.explore) await log.dwell(2.7)
  else await recenter(log,600,340)
  if (log.excursion) {
    // Look through the pressure collar at the first beds and the little
    // gardener in the distance before committing to the crossing.
    await inspect(log,[1.31,.48,-30.4],2.21)
    await log.shot('04-threshold')
    await inspect(log,[1.34,-.29,-31.16],1.89)
    const [x,,z]=log.last.flight.robot
    await inspect(log,[x,-.51,z],2.13)
    await straighten(log,1.28)
  }
}

async function ending(log,decision) {
  const before=(await log.sample()).flight
  await log.tap('Tab')
  const up=await log.wait('tablet up',f=>f.tablet>.99 && f.stage===7,6)
  await log.mark(7,'tablet',tube(-51,-47))
  log.assert('raise-tablet',before.tablet<.1 && up.tablet>.99,
    {before:before.tablet,after:up.tablet,countdown:up.countdown})
  // Photograph the initial value immediately, then deliberate while it runs.
  if (log.explore) await log.shot('07-tablet')
  const time=performance.now()
  const countdown=await log.dwell(log.explore ? 6.86 : log.args.slow ? 6 : 2.4)
  const tick=up.countdown-countdown.countdown
  log.assert('countdown',tick>1 && Math.abs(tick-(countdown.clock-up.clock))<1.01,
    {from:up.countdown,to:countdown.countdown,elapsed:countdown.clock-up.clock,wall:(performance.now()-time)/1000})
  let other,selected,chosen
  if (decision==='abort') {
    other=await log.tap('ArrowRight')
    if (log.explore) await log.dwell(2.46)
    selected=await log.tap('ArrowLeft')
  } else {
    await log.shift(-70,0,8)
    other=await log.frames(3)
    if (log.explore) await log.dwell(2.46)
    await log.shift(110,0,12)
    selected=await log.frames(3)
  }
  log.assert('select',other.choice!==decision && selected.choice===decision,
    {from:other.choice,to:selected.choice})
  await log.shot(log.explore?'07-choice':'07-tablet')
  if (log.explore) await log.dwell(1.9)
  if (decision==='abort') chosen=await log.tap('Enter')
  else {
    await log.button(true)
    chosen=await log.button(false)
  }
  log.assert('decide',chosen.decision===decision,{decision:chosen.decision})
  await log.dwell(log.explore?1.16:.55)
  await log.shot('07-'+decision)
  const cut=await log.wait('ending',f=>f.stage===8,8)
  await log.mark(8,decision==='abort'?'tow':'undock',([x,y,z])=>decision==='abort' ?
    x>=80.85 && x<=92.59 && y===-13 && z>=26.42 && z<=41.21 :
    x>=1 && x<=35 && y>=1 && y<=28 && z>=16 && z<=75)
  await log.wait('closing shot',f=>f.ending>.56,22)
  await log.shot('08-'+decision)
  const finish=await log.wait('credits',f=>f.credits,30)
  log.assert('ending-motion',dist(cut.eye,finish.eye)>1 && finish.decision===decision,
    {from:cut.eye,to:finish.eye,progress:finish.ending,decision:finish.decision})
  await log.wait('complete ending',f=>f.ending>=.999,8)
  await log.dwell(log.explore?2.7:1.25)
  await log.shot('08-credits')
  const from=log.last.frames
  await log.frames(3)
  log.assert('released',!log.last.locked && log.last.frames>from,
    {locked:log.last.locked,from,to:log.last.frames})
}

export async function play(log,id) {
  await menu(log)
  if (log.excursion) await prepare(log)
  await start(log)
  if (log.explore) await log.dwell(2.73)
  await log.shot('01-tug')
  await dock(log,id==='abort')
  await log.mark(2,'pressure-tube',([x,y,z])=>dist([x,y,z],[0,0,-1.2])<.25)
  if (log.explore) await log.dwell(1.87)
  await log.shot('02-corridor')
  await corridor(log)
  await recorder(log)
  await crank(log)
  await garden(log)
  await ending(log,id)
  log.assert('route',log.route.size===9,{stages:[...log.route]})
  log.finish()
}

async function focus(log,id) {
  for(let i=0;i<32;i++){
    if(await log.page.locator('#'+id+':focus').count()) return
    await log.page.keyboard.press('Shift+Tab')
  }
  throw Error('Unable to tab to '+id)
}
async function setRange(log,name,key) {
  const before=log.last.settings[name]
  await log.click('#'+name)
  await log.tap(key)
  const after=log.last.settings[name]
  log.assert('setting-'+name,Number.isFinite(after) && after!==before,{before,after})
}
export async function settings(log) {
  await menu(log)
  await log.click('Controls')
  await log.shot('controls')
  await log.click('Back')
  await log.click('Settings')
  const original=log.last.settings
  await setRange(log,'sound','Home')
  await setRange(log,'sensitivity','End')
  await setRange(log,'fov','Home')
  await log.click('#invert')
  await log.frames()
  log.assert('invert',log.last.settings.invert!==original.invert,
    {before:original.invert,after:log.last.settings.invert})
  const buffers={}
  await focus(log,'quality')
  // Typeahead also works in macOS Chrome, where Home leaves a collapsed
  // select unchanged. Separate each search so the letters don't accumulate.
  for (const quality of ['low','medium','high']) {
    if (quality!=='low') await delay(1100)
    await log.tap(quality[0])
    await log.frames(4)
    buffers[quality]=log.last.buffer
    log.assert('quality-'+quality,log.last.settings.quality===quality,{quality:log.last.settings.quality,buffer:log.last.buffer})
  }
  log.assert('resolution-change',buffers.low[0]<buffers.medium[0] && buffers.medium[0]<buffers.high[0],{buffers})
  log.report.buffers=buffers
  await log.shot('settings')
  await log.click('Back')
  await start(log)
  const pair=await log.sample()
  await log.shift(20,30,4)
  const inverted=await log.frames(3)
  log.assert('inverted-motion',inverted.attitude[0]>.01,
    {pixels:[20,30],before:pair.flight.attitude,after:inverted.attitude,sensitivity:pair.settings.sensitivity})
  await log.keys('w')
  const moved=await log.dwell(.95)
  await log.keys()
  await log.tap('p')
  const paused=await log.wait('pause',(_,s)=>s.paused && !s.locked)
  const frozen=await log.frames(10)
  log.assert('freeze',paused.age===frozen.age && dist(paused.eye,frozen.eye)===0,
    {from:paused.eye,to:frozen.eye,time:[paused.age,frozen.age]})
  await log.shot('pause')
  await log.click('Resume')
  await log.wait('resume',(_,s)=>s.locked && !s.paused)
  const resumed=await log.dwell(.7)
  log.assert('resume',dist(resumed.eye,moved.eye)>.1,{from:moved.eye,to:resumed.eye})
  await log.tap('p')
  await log.click('Restart')
  await log.wait('restart',f=>dist(f.eye,[1.85,-1.2,54])<.02)
  log.assert('restore',dist(resumed.eye,log.last.flight.eye)>.1,{from:resumed.eye,to:log.last.flight.eye})
  if (!log.last.paused) await log.tap('p')
  await log.click('Main menu')
  await log.wait('menu',f=>f.stage===0)
  await log.page.reload({waitUntil:'domcontentloaded'})
  await start(log,'Continue')
  log.assert('settings-saved',JSON.stringify(log.last.settings)===JSON.stringify(pair.settings),
    {prior:pair.settings,current:log.last.settings})
  await log.keys('a')
  const alive=await log.dwell(.85)
  await log.keys()
  log.assert('control-restored',alive.eye[0]<1.75,{from:[1.85,-1.2,54],to:alive.eye})
  await log.tap('p')
  await delay(100)
  await log.wait('released',(_,s)=>!s.locked)
  log.finish()
}
