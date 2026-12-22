// One fresh Chrome context, nine documents, eight checkpoints earned in order.
// Run from game/ with the environment described in checks/README.md.
// node checks/rejoin.mjs --port 5624 --out records/rejoin
// Add --window to exercise the cupola rail and G-03 clearance before Tab.
import {Quaternion,Vector3} from 'three'
import {chromium} from 'playwright'
import {createWriteStream} from 'node:fs'
import {mkdir,writeFile} from 'node:fs/promises'
import {join,relative,resolve} from 'node:path'
import {setTimeout as delay} from 'node:timers/promises'
import {parseArgs} from 'node:util'
import {EventLog} from './session.mjs'
import {advance,aim,brake,corridor,dist,dock,length,recenter,strafe} from './flight.mjs'
import {inspect} from './sweep.mjs'
import {garden} from './garden.mjs'

const {values:args}=parseArgs({options:{
  window:{type:'boolean'},port:{type:'string',default:'5624'},out:{type:'string',default:'records/rejoin'}
}})
const port=Number(args.port)
if (!Number.isInteger(port) || port<5600 || port>5699) throw Error('Use a port from 5600 through 5699')
const dir=resolve(args.out)
for (const path of [dir,process.env.HOME,process.env.TMPDIR,process.env.npm_config_cache]) {
  if (!path || !relative('.',path) || relative('.',path).startsWith('..'))
    throw Error('Set --out, HOME, TMPDIR and npm_config_cache under game/. See checks/README.md.')
}
const stamp=()=>new Date().toISOString()
const report={
  id:'rejoin',started:stamp(),url:'http://127.0.0.1:'+port+'/?instrument=1',
  viewport:{width:1280,height:720},explore:false,checks:[],screens:[],errors:[],rejoins:[]
}
const labels=['','Dock A','Transfer corridor','Avionics','Hatch 05','Greenhouse','Cupola','Tablet','Ending']
// A checkpoint restores the safe starting position for the beat. Arrival may
// be several metres beyond it. The moving ending camera has its own path.
const spawn=[null,[1.85,-1.2,54],[0,0,-1.2],[0,0,-13.15],[0,0,-18],
  [0,0,-30.12],[0,0,-46.25],[0,0,-48]]
const burnEye=t=>[1+34*t,1+27*t,16+59*t]
function atEnding(f) {
  const t=f.ending
  return f.decision==='burn' && t>=0 && t<.5 && dist(f.eye,burnEye(t*(.7+.3*t)))<.02
}
function arrived(f) {
  if (f.stage===8) return atEnding(f)
  if (f.stage<3) return dist(f.eye,spawn[f.stage])<.1
  const [x,y,z]=f.eye
  const bounds=[null,null,null,[-14,-13],[-18,-17],[-31,-30],[-49,-46],[-49,-47]]
  const [low,high]=bounds[f.stage]
  return Math.abs(x)<1.3 && Math.abs(y)<1.1 && low<=z && z<=high
}
function snapshot(s) {
  const {frames,seen,wrong,locked,paused,active,save,backend,flight:f}=s
  const {stage,eye,age,velocity,attitude,docked,lamp,latches,leds,power,lift,turn,stow,crank,door,
    met,robot,mode,tablet,countdown,choice,decision,ending,credits}=f
  return {frames,seen,wrong,locked,paused,active,save,backend,stage,eye,age,velocity,attitude,
    docked,lamp,latches,leds,power,lift,turn,stow,crank,door,met,robot,mode,tablet,countdown,
    choice,decision,ending,credits}
}
function restored(f) {
  const n=f.stage,removed=n>=4,open=n>=5
  return (n===8 ? atEnding(f) : dist(f.eye,spawn[n])<.02 && Math.abs(f.attitude[3])>.9999) &&
    length(f.velocity)<.002 && f.docked===(n>=2) && !f.lamp &&
    f.latches.length===2 && f.latches.every(x=>x===removed) &&
    [f.lift,f.turn,f.stow].every(x=>x===Number(removed)) &&
    f.leds===(removed?0:5) && f.power===Number(!removed) &&
    f.door===Number(open) && f.crank===(open?Math.PI*2:0) &&
    f.met===(n>=6) && f.tablet===Number(n===7) && !f.credits &&
    f.decision===(n===8?'burn':null)
}

async function menu(log,n) {
  const button=name=>log.page.getByRole('button',{name,exact:true})
  await button('Start').waitFor({timeout:120000})
  await log.wait('title frame',(_,s)=>s.frames>=3)
  const title=snapshot(log.last)
  const visible=await button('Continue').isVisible()
  const caption=visible?(await button('Continue').locator('small').innerText()).trim():''
  log.assert('title-'+n,title.stage===0 && !title.active && !title.locked && !title.paused &&
    title.save===n && visible===(n>0) && caption===labels[n],
    {save:title.save,eye:title.eye,locked:title.locked,caption})
  return {...title,caption}
}

async function engage(log,button,n) {
  await log.click(button)
  for (let retries=0;;retries++) {
    await log.wait('pointer capture',(_,s)=>s.active && (s.locked || s.paused),6)
    await log.frames(3)
    const {locked,paused,flight:f}=log.last
    if (!paused || retries>=2) {
      log.assert('capture-'+button+'-'+n,locked && !paused && f.stage===n,
        {locked,paused,stage:f.stage,retries})
      return
    }
    // Chrome can briefly deny capture after a navigation. Use the visible
    // pause menu just as the player would, and require a real lock afterward.
    log.write({retryLock:n,attempt:retries+1})
    await delay(1500)
    await log.click('Resume')
  }
}

async function rejoin(log,n) {
  const row={stage:n,label:labels[n]}
  report.rejoins.push(row)
  row.before=snapshot(await log.sample())
  const b=row.before
  log.assert('earned-'+n,b.stage===n && b.save===n && b.active && !b.paused && b.locked &&
    arrived(b) && !log.held.size && !log.down,
    {stage:b.stage,save:b.save,eye:b.eye,decision:b.decision,seen:b.seen,wrong:b.wrong})
  log.write({reload:n})
  const response=await log.page.reload({waitUntil:'domcontentloaded',timeout:60000})
  if (!response?.ok() || log.page.url()!==report.url) throw Error('Reload failed for stage '+n)
  log.rateAt=null
  row.menu=await menu(log,n)
  await engage(log,'Continue',n)
  row.after=snapshot(await log.sample())
  const a=row.after
  log.assert('continued-'+n,a.stage===n && a.save===n && a.active && !a.paused && a.locked && restored(a),
    {eye:a.eye,expected:spawn[n] || 'deorbit trajectory',decision:a.decision,seen:a.seen,wrong:a.wrong})
  await log.shot('0'+n+'-continued')
}

// The full-flight test crosses these boundaries without reloading. Here
// each action starts from the position supplied by Continue.
async function recorder(log) {
  await advance(log,-17.55,'approach-recorder')
  await strafe(log,0,.30)
  const lit=await log.tap('f')
  log.assert('relight',lit.lamp && lit.leds===5,{eye:lit.eye,lamp:lit.lamp,leds:lit.leds})
  for (const [i,name,y] of [[0,'top',.195],[1,'bottom',-.195]]) {
    const before=await aim(log,name,[1.42,y,-18.12])
    await log.button(true)
    const after=await log.button(false)
    log.assert('latch-'+name,!before.latches[i] && after.latches[i],
      {before:before.latches,after:after.latches})
  }
  await aim(log,'handle',[1.39,0,-17.91])
  const grip=await log.button(true)
  log.assert('grasp',grip.held==='handle',{held:grip.held})
  await drag(log,'lift',1,-23,0)
  await drag(log,'turn',1,0,-20)
  await log.button(false)
  await log.wait('blackout',f=>f.stage===4 && !f.leds && !f.power,10)
}
async function drag(log,field,goal,x,y) {
  const before=log.last.flight[field]
  for (let i=0;i<30 && log.last.flight[field]<goal;i++) {
    await log.shift(x,y,5)
    await log.frames(2)
  }
  const after=log.last.flight[field]
  log.assert('drag-'+field,before===0 && after===goal,{before,after})
}
async function hatch(log) {
  await advance(log,-28.62,'approach-wheel')
  await aim(log,'crank',[.22,-.02,-29.78])
  const grip=await log.button(true)
  log.assert('crank-grip',grip.held==='crank',{held:grip.held})
  await drag(log,'crank',2*Math.PI,27,0)
  await log.button(false)
  await log.wait('hatch retracts',f=>f.door===1,6)
  await recenter(log,600,340)
  await advance(log,-30.72,'enter-greenhouse')
}
const face=f=>[f.robot[0],f.robot[1]+1.12,f.robot[2]]
function headingError(f) {
  const error=Math.atan2(f.eye[0]-f.robot[0],f.eye[2]-f.robot[2])-f.head
  return Math.abs(Math.atan2(Math.sin(error),Math.cos(error)))
}
async function chargeAtWindow(log) {
  // First upright on the starboard panel. Aim from farther away than
  // the horizontal corridor rails can be grabbed.
  await strafe(log,0,.24)
  const point=[1.735,-.119,-46.672]
  const found=await aim(log,'rail',point)
  const reach=dist(found.eye,found.rail)
  log.assert('cupola-rail-cue',reach>1.1 && reach<1.90 && dist(found.rail,point)<.20 &&
    /rail/i.test(found.hint) && /refill/i.test(found.hint),
    {eye:found.eye,anchor:found.rail,reach,gas:found.fuel,hint:found.hint})
  await log.shot('06-rail-cue')
  await log.button(true)
  await log.wait('grip upright',f=>f.held==='rail' && f.fuel>.995,4)
  const full=await log.dwell(.38)
  const hand=log.last.actors.suit.right
  log.assert('cupola-rail-charge',full.held==='rail' && full.fuel>found.fuel+.02 &&
    length(full.velocity)<.01 && hand.task==='rail' && dist(hand.contact,full.rail)<.05,
    {eye:full.eye,anchor:full.rail,hand,from:found.fuel,to:full.fuel})
  await log.shot('06-rail-grip')
  await log.keys('ShiftLeft')
  const released=await log.button(false)
  await log.keys()
  log.assert('cupola-let-go',!released.held && released.pushes===full.pushes && length(released.velocity)<.01,
    {held:released.held,pushes:released.pushes,velocity:released.velocity})
}
async function approachCompanion(log) {
  // The restored companion is on the port side. Reach the glass, coast
  // laterally towards it and stop before turning to meet its gaze.
  await recenter(log,640,300)
  const pane=await advance(log,-50,'close-to-glass')
  await log.wait('keeper at pane',f=>f.mode==='beside' && f.robot[0]<f.eye[0],10)
  await log.keys('a')
  const thrust=await log.dwell(.62)
  await log.keys()
  const drift=await log.dwell(.59)
  await brake(log)
  const still=await log.dwell(1.1)
  log.assert('port-drift',thrust.velocity[0]<-.22 && drift.eye[0]<thrust.eye[0]-.12 &&
    still.eye[0]<pane.eye[0]-.25 && still.eye[2]<-49.6,
    {from:pane.eye,thrust:thrust.eye,coast:drift.eye,stopped:still.eye,velocity:thrust.velocity,hint:still.hint})
  await inspect(log,face(still),1.38)
  const companion=await log.wait('keeper returns look',f=>f.mode==='beside' && headingError(f)<.10,5)
  const target=face(companion)
  const range=dist(companion.eye,target)
  const look=new Vector3(0,0,-1).applyQuaternion(new Quaternion(...companion.attitude))
  const angle=look.angleTo(new Vector3(...target).sub(new Vector3(...companion.eye)))
  const {beam}=log.last.actors.keeper
  log.assert('window-companion',range>=1.05 && range<1.8 && angle<.20 && companion.robot[0]<companion.eye[0],
    {eye:companion.eye,robot:companion.robot,face:target,range,beamOrigin:beam.origin,
      beamDistance:dist(companion.eye,beam.origin),viewError:angle,headError:headingError(companion)})
  await log.shot('06-window-companion')
  await recenter(log,640,300)
  await strafe(log,0,0)
  await strafe(log,1,0)
  await strafe(log,2,-47.85)
}
async function cupola(log) {
  if (args.window) {
    await chargeAtWindow(log)
    await approachCompanion(log)
  }
  await advance(log,-48.3,'return-to-window')
  const beside=await log.wait('companion',f=>f.mode==='beside' && Math.abs(f.eye[2]-f.robot[2])<1.35,12)
  await log.tap('Tab')
  const up=await log.wait('tablet',f=>f.stage===7 && f.tablet===1,6)
  log.assert('raise-tablet',!beside.tablet && up.tablet===1,{eye:up.eye,robot:beside.robot,tablet:up.tablet})
}
async function choose(log) {
  // The default ending is abort. Saving the other branch detects a missing
  // decision even when the stage number survives.
  const before=log.last.flight
  const right=await log.tap('ArrowRight')
  const active=await log.dwell(1.25)
  log.assert('choose-burn',before.choice==='abort' && right.choice==='burn' &&
    before.countdown-active.countdown>1,{from:before.choice,to:right.choice,countdown:[before.countdown,active.countdown]})
  const confirmed=await log.tap('Enter')
  log.assert('commit-burn',confirmed.decision==='burn',{decision:confirmed.decision})
  await log.wait('undock',f=>f.stage===8,6)
}
async function credits(log) {
  const start=log.last.flight
  const end=await log.wait('closing credits',(f,s)=>f.credits && f.ending===1 && !s.locked,24)
  await log.page.getByRole('button',{name:'Main menu',exact:true}).waitFor()
  log.assert('burn-complete',end.stage===8 && end.decision==='burn' && dist(end.eye,burnEye(1))<.02 &&
    dist(start.eye,end.eye)>1,{from:start.eye,to:end.eye,decision:end.decision,credits:end.credits})
  await log.shot('08-credits')
  report.credits=snapshot(log.last)
}

async function fly(log) {
  report.initial=await menu(log,0)
  await engage(log,'Start',1)
  const legs=[log=>dock(log,false),corridor,recorder,hatch,garden,cupola,choose,credits]
  for (const [i,leg] of legs.entries()) {
    await rejoin(log,i+1)
    await leg(log)
  }
  log.finish()
  // Each document has its own cumulative counters. Sum only its last
  // observation, never the overlapping menu and Continue measurements.
  const last=[...report.rejoins.map(r=>r.before),report.credits]
  const sum=key=>last.reduce((x,s)=>x+s[key],0)
  report.camera={documents:last.length,frames:sum('frames'),seen:sum('seen'),wrong:sum('wrong')}
  log.assert('all-documents',last.length===9 && last.every(s=>s.frames>0 && s.frames===s.seen && !s.wrong),
    report.camera)
}

await mkdir(dir,{recursive:true})
const stream=createWriteStream(join(dir,'flight.ndjson'))
const problem=e=>report.errors.push(e.stack || e.message)
stream.on('error',problem)
let browser,context,page,log
try {
  browser=await chromium.launch({channel:'chrome',headless:true,
    args:['--window-size=1280,720'],downloadsPath:process.env.TMPDIR})
  report.chrome=browser.version()
  context=await browser.newContext({viewport:report.viewport,deviceScaleFactor:1})
  page=await context.newPage()
  page.setDefaultTimeout(12000)
  page.on('pageerror',problem)
  page.on('crash',()=>report.errors.push('Renderer crashed'))
  page.on('response',res=>{
    if (!res.ok() && res.status()!==304) report.errors.push(res.status()+' '+res.url())
  })
  log=new EventLog(page,dir,stream,report,args)
  await page.goto(report.url,{waitUntil:'domcontentloaded',timeout:60000})
  await fly(log)
} catch (error) {
  report.error=error.stack || String(error)
  console.error(report.error)
  if (page && !page.isClosed()) await page.screenshot({path:join(dir,'failure.png'),timeout:4000}).catch(problem)
} finally {
  await log?.release().catch(problem)
  await context?.close().catch(problem)
  await browser?.close().catch(problem)
  await new Promise(done=>stream.end(done))
  report.finished=stamp()
  report.last=log?.last
  report.verdict=report.error || report.errors.length ? 'FAIL':'PASS'
  await writeFile(join(dir,'result.json'),JSON.stringify(report,null,2)+'\n')
  console.log(report.id,report.verdict,report.checks.length+' checks',report.finished)
  if (report.verdict==='FAIL') process.exitCode=1
}
