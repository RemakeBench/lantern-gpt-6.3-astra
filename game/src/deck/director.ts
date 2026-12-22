import { Group, type Object3D } from 'three/webgpu'
import type { Flight } from '../dynamics'
import type { Stage } from '../stage'
import { canvas,face } from './glass'
import { type,type Ink } from './letter'

const light='#9bffc0', bright='#c3ffce', dim='#367b50', trace='#64d48a', amber='#ff9342'
const tau=2*Math.PI

// Plane coordinates in the 358 x 190 workshop grid of the film's phosphor.
function dial(pen:Ink,f:Flight) {
  pen.save()
  pen.translate(80,111)
  pen.lineWidth=1.5
  pen.strokeStyle=dim
  pen.beginPath()
  for(const r of [16,29]) {
    pen.moveTo(r,0)
    pen.arc(0,0,r,0,tau)
  }
  pen.stroke()
  pen.strokeStyle=trace
  pen.beginPath()
  for(let quadrant=0;quadrant<4;quadrant++) {
    pen.moveTo(9,0)
    pen.lineTo(54,0)
    pen.moveTo(46.28,8.16)
    pen.arc(0,0,47,tau/36,tau*2/9)
    for(let i=1;i<=5;i++) {
      const angle=i*tau/24,c=Math.cos(angle),s=Math.sin(angle)
      const t=i===3?38:42
      pen.moveTo(c*47,s*47)
      pen.lineTo(c*t,s*t)
    }
    const gap=10+Math.min(1,f.range/26)*12
    pen.moveTo(gap,gap-7)
    pen.lineTo(gap,gap)
    pen.lineTo(gap-7,gap)
    pen.rotate(tau/4)
  }
  pen.stroke()
  // Target motion is tied to the berth axes. The inner circle is the
  // 75 cm capture limit. Larger misses are compressed against the rim.
  const k=Math.min(29/.75,46/Math.max(.001,f.offset))
  const tx=-f.eye.x*k,ty=f.eye.y*k
  pen.lineWidth=1.7
  pen.strokeStyle=light
  pen.beginPath()
  pen.arc(0,0,3,0,tau)
  pen.stroke()
  pen.fillStyle=f.offset<=.75?bright:light
  pen.fillRect(tx-8,ty-2.1,16,4.2)
  pen.fillRect(tx-2.1,ty-8,4.2,16)
  pen.restore()
}

function scope(pen:Ink,f:Flight,capture:number) {
  const burn=f.stage===8
  const cue=f.dockingCue
  const braking=cue==='BRAKE'
  const rebound=f.warning && f.closing<0
  const status=burn?'RELEASED':f.docked?capture===3?'SECURE':'CONTACT':
    rebound?f.warning.toUpperCase():braking?'BRAKE NOW':cue==='LEVEL'?'X  LEVEL':cue
  const alert=!burn&&!f.docked&&(rebound||cue==='LEVEL'||braking)
  pen.fillStyle='#061d13'
  pen.fillRect(0,0,358,190)
  type(pen,'LANTERN-4 / DECOM',179,27,18,light,274)
  pen.fillStyle=trace
  pen.fillRect(20,44,318,1.5)
  for(const x of [20,336]) {
    pen.fillRect(x,26,2,10)
    pen.fillRect(x===20?x:x-8,26,10,2)
  }
  pen.fillStyle=dim
  pen.fillRect(146,53,1.45,119)
  pen.fillRect(162,93,173,1.45)
  pen.fillRect(162,145,173,1.45)
  dial(pen,f)
  type(pen,'RANGE',161,59,11.2,trace,120,'left')
  type(pen,'CLOSING',161,107,11.2,trace,120,'left')
  // In the alternate ending Flight has left the docking solver. The optical
  // display reports separation from A, and blanks the inactive closing field.
  const range=burn?Math.max(0,f.eye.length()-1.6):f.range
  const closing=burn?'--.--':(Math.abs(f.closing)<.005?0:f.closing).toFixed(2)
  type(pen,range.toFixed(2).padStart(5,'0'),289,76,23.6,bright,116,'right')
  type(pen,'M',300,79,14,trace,32,'left')
  type(pen,closing,289,126,24,braking?amber:bright,117,'right')
  type(pen,'M/S',297,130,13.6,trace,39,'left')
  if(alert) {
    pen.fillStyle='#391907'
    pen.fillRect(157,151,181,23)
    type(pen,status,247,162.5,13.3,amber,170)
  } else {
    type(pen,status,161,163,11.4,trace,99,'left')
    for(let i=0;i<3;i++) {
      const x=272+22*i
      pen.strokeStyle=dim
      pen.lineWidth=1.5
      pen.strokeRect(x,158,16,10)
      if(capture>i) {
        pen.fillStyle=light
        pen.fillRect(x+2,160,12,6)
      }
    }
  }
}

export function director(ctx:Stage,parent:Object3D) {
  const f=ctx.pilot
  const cradle=new Group()
  cradle.name='Optical 04 • two-axis docking director'
  parent.add(cradle)
  // The centre of the glass is the datum. Compress the equipment tail to
  // fit under the coaming without changing the shape of the front plate.
  const box=ctx.place('console3',cradle,{x:543,y:463,z:276})
  const {screen:[x,y,z],screenSize:[w,h]}=ctx.details.console3!.anchors
  box.position.set(-x*box.scale.x,-y*box.scale.y,-z*box.scale.z)
  cradle.position.set(0,-197,-746)
  cradle.rotation.x=-.264
  const {pen,map}=canvas(358,190,2.5)
  map.name='Director • live phosphor'
  face(box,'Live alignment, range and closing rate',map,x,y,z+.001,w,h,.035,2.32,ctx,.028)
  let last=-1,latched=-1,previousStage=-1, lamps=0, printed=''
  function update() {
    if(!f.docked||f.stage!==1||f.clock<last)latched=-1
    else if(latched<0)latched=f.clock
    const since=latched<0?-1:f.clock-latched
    const capture=since<0?0:since<.4?1:since<.7?2:3
    if(f.stage===previousStage&&last<=f.clock&&f.clock-last<.05&&capture===lamps&&printed===f.warning)return
    last=f.clock
    previousStage=f.stage
    lamps=capture
    printed=f.warning
    scope(pen,f,capture)
    map.needsUpdate=true
  }
  return {cradle,update}
}
