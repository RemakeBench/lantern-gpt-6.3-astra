import { AgXToneMapping, PerspectiveCamera, Scene, WebGPURenderer } from 'three/webgpu'
import type { PanelPort, Preferences } from './channel'
import { Flight, type Controls, type Decision } from './dynamics'
import { createCommands } from './commands'
import { createPanels } from './panels'
import { createDisplay } from './display'

const canvas = document.querySelector<HTMLCanvasElement>('#world')!
const splash = document.getElementById('splash')!
const flags = new URLSearchParams(location.search)
const diagnostic = flags.get('instrument') === '1'
const monitorAudio = flags.get('soundtap') === '1'
const fault = diagnostic ? flags.get('fault') : ''
function progress(ratio:number, message:string) {
  if (!splash.isConnected)return
  document.getElementById('task')!.textContent=message
  document.getElementById('chargePercent')!.textContent=Math.round(100*ratio)+'%'
  document.getElementById('transfer')!.style.transform='scaleX('+ratio+')' 
}
function read(key:string) {
  try { return JSON.parse(localStorage.getItem('l4.b.'+key) ?? '{}') ?? {} }
  catch { return {} }
}
function write(key:string, data:unknown) {
  try { localStorage.setItem('l4.b.'+key, JSON.stringify(data)) }
  catch { /* Keep the in-memory session available even when storage is denied. */ }
}
const options:Preferences={ quality:'high', fov:60, sound:.8, sensitivity:1, invert:false }
function apply(p:Partial<Preferences>) {
  if (p.quality && ['low','medium','high'].includes(p.quality)) options.quality=p.quality
  if (typeof p.invert==='boolean') options.invert=p.invert
  for (const [k,min,max] of [['fov',48,84],['sound',0,1],['sensitivity',.25,2.5]] as const) {
    const n=p[k]
    if (typeof n==='number' && Number.isFinite(n)) options[k]=Math.min(max,Math.max(min,n))
  }
}
async function setup(){
  apply(read('settings'))
  const checkpoint=read('checkpoint')
  let branch:Decision=checkpoint.branch==='burn'?'burn':'abort'
  const vehicle=new Flight(fault==='block')
  const camera=new PerspectiveCamera(options.fov,1,.02,5000)
  const space=new Scene()
  space.add(camera)
  progress(.02,'CONNECTING')
  const device=new WebGPURenderer({canvas,forceWebGL:flags.get('gl')==='1',antialias:true,alpha:false})
  device.toneMapping=AgXToneMapping
  await device.init()
  const backend=(device.backend as any).isWebGPUBackend?'WebGPU':'WebGL2'
  const buffer=[0,0]
  // The deck fills the lower part of the visor. Move the lens centre to
  // the windscreen without pitching the tug or changing its actual aim.
  let offAxis = false
  const cockpit=()=>vehicle.stage===1||vehicle.stage===8&&vehicle.decision==='burn'
  function compose(){
    offAxis=cockpit()
    if (offAxis)camera.setViewOffset(camera.aspect,1,0,vehicle.stage===1?.15:.183,camera.aspect,1)
    else camera.clearViewOffset()
  }
  function size(){
    const w=canvas.clientWidth||innerWidth, h=canvas.clientHeight||innerHeight
    const ratio=Math.min(devicePixelRatio,Math.sqrt(1920*1080/(w*h)))*({low:.62,medium:.81,high:1})[options.quality]
    buffer[0]=Math.round(w*ratio)
    buffer[1]=Math.round(h*ratio)
    device.setSize(buffer[0],buffer[1],false)
    camera.aspect=w/h
    camera.fov=options.fov
    compose()
  }
  size()
  const display=await createDisplay({canvas,device,space,camera,pilot:vehicle,options,progress,diagnostic,monitorAudio})
  addEventListener('resize',()=>{size(); display.resize?.()})
  let frames=0, seen=0, wrong=0
  const thief=fault==='camera'?camera.clone():null
  const steady:Controls={held:new Set(), pressed:new Set(), released:new Set(),dx:0,dy:0}
  const commands=createCommands(canvas,options,()=>{
    if(!port.active||vehicle.credits)return
    if(port.paused)port.resume()
    else port.suspend()
  })
  const lock=()=>document.pointerLockElement===canvas
  function drop(){
    commands.clear()
    if(lock())document.exitPointerLock()
  }
  function lockError(){
    if(lock()||!port.active||vehicle.credits)return
    port.paused=true
    port.problem='Click Resume to lock the pointer.'
  }
  function arm(){
    if (lock()) return
    canvas.focus({preventScroll:true})
    try { canvas.requestPointerLock()?.catch(lockError) }
    catch { lockError() }
  }
  function save(){
    port.saved=vehicle.stage
    if (vehicle.decision) branch=vehicle.decision
    write('checkpoint',{stage:port.saved,branch})
  }
  const port:PanelPort={
    options,vehicle,active:false,paused:false,problem:'',
    saved:Number.isInteger(checkpoint.stage)&&checkpoint.stage>0&&checkpoint.stage<=8 ? checkpoint.stage:0,
    change(p){
      const previous=options.quality, angle=options.fov
      apply(p)
      if (previous!==options.quality||angle!==options.fov) {size();display.resize?.()}
      write('settings',options)
    },
    engage(resume){
      commands.clear()
      vehicle.reset(resume&&port.saved?port.saved:1,branch)
      port.active=true
      save()
      port.resume()
    },
    suspend(){
      if (!port.active||vehicle.credits)return
      port.paused=true
      drop()
    },
    resume(){
      if (!port.active||vehicle.credits)return
      port.paused=false
      port.problem=''
      arm()
      display.engage?.()
    },
    leave(){
      drop()
      port.paused=port.active=false
      port.problem=''
      vehicle.reset(0)
    }
  }
  document.addEventListener('pointerlockerror',lockError)
  document.addEventListener('pointerlockchange',()=>{
    commands.clear()
    if(!lock())port.suspend()
    else if(!port.active||port.paused||vehicle.credits) drop()
  })
  document.addEventListener('visibilitychange',()=>{if(document.hidden)port.suspend()})
  window.addEventListener('blur',()=>{if(lock())port.suspend()})
  const panels=createPanels(port)
  if (diagnostic) {
    const original=space.onBeforeRender
    space.onBeforeRender=function(...args){
      const view=args[2]
      ++seen
      if (view!==camera||!view.position.equals(vehicle.eye)||!view.quaternion.equals(vehicle.attitude)||view.parent!==space) ++wrong
      original.apply(this,args)
    }
    Object.assign(window,{orbit:()=>({flight:vehicle.read(),frames,seen,wrong,locked:lock(),paused:port.paused,active:port.active,
      save:port.saved,settings:{...options},backend,buffer:[...buffer],...display.inspect?.()})})
  }
  if(monitorAudio&&display.tap)Object.assign(window,{tap:()=>display.tap!()})
  let prev=performance.now()
  function loop(){
    const now=performance.now(), dt=Math.min(.05,Math.max(.0001,(now-prev)/1000))
    prev=now
    const paused=port.paused||(port.active&&!vehicle.credits&&!lock())
    if(!paused){
      const sample=commands.poll(dt)
      const before=vehicle.credits
      vehicle.update(dt,port.active&&fault!=='input'?sample:steady)
      if(port.active&&vehicle.stage!==port.saved)save()
      if(!before&&vehicle.credits)drop()
    }
    const angle=vehicle.stage===0 ? 32 : vehicle.stage===8&&vehicle.decision==='abort' ? 35 : 0
    const aperture=angle ? Math.atan(Math.tan(angle*Math.PI/360)*Math.max(1,16/9/camera.aspect))*360/Math.PI : options.fov
    if(camera.fov!==aperture||offAxis!==cockpit()) {camera.fov=aperture;compose()}
    camera.position.copy(vehicle.eye)
    camera.quaternion.copy(vehicle.attitude)
    display.draw(paused?0:dt)
    display.sound?.(dt,port.active,paused)
    display.present(thief||camera)
    ++frames
    if (splash.isConnected && (display.ready?.()??true))splash.remove()
    panels()
    requestAnimationFrame(loop)
  }
  requestAnimationFrame(loop)
}
setup().catch(e=>{
  splash.textContent='Unable to start the tug. '+(e.message||String(e))
  console.error(e)
})
