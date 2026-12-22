import {
  Color, Group, Mesh, MeshBasicNodeMaterial, SphereGeometry, Vector3
} from 'three/webgpu'
import type {Stage} from '../stage'
import type {Decision} from '../dynamics'
import {canvas,face} from './glass'
import {type,type Ink} from './letter'

const ink='#081620', white='#d4f6ff', blue='#82bdcc', gold='#ffad4b', mint='#72ffb0'
const two=(n:number)=>String(n).padStart(2,'0')
function clock(t:number) {
  return 'T-'+two(Math.floor(t/3600))+':'+two(Math.floor(t/60)%60)+':'+two(t%60)
}

function sprout(pen:Ink,x:number,y:number) {
  pen.save()
  pen.translate(x,y)
  pen.strokeStyle=mint
  pen.lineWidth=5.1
  pen.lineJoin='miter'
  pen.beginPath()
  pen.moveTo(-17,30)
  pen.lineTo(17,30)
  pen.moveTo(0,30)
  pen.lineTo(0,-9)
  pen.lineTo(11,-21)
  pen.lineTo(32,-25)
  pen.lineTo(29,-10)
  pen.lineTo(21,-2)
  pen.lineTo(0,0)
  pen.lineTo(15,-12)
  pen.moveTo(0,8)
  pen.lineTo(-10,-4)
  pen.lineTo(-27,-7)
  pen.lineTo(-25,6)
  pen.lineTo(-17,14)
  pen.lineTo(0,15)
  pen.lineTo(-13,3)
  pen.stroke()
  pen.restore()
}

function choice(pen:Ink,x:number,w:number,legend:string,color:string,selected:boolean) {
  pen.fillStyle=selected?color:'#0b222d'
  pen.strokeStyle=selected?color:'#537177'
  pen.lineWidth=selected?3.4:2
  pen.beginPath()
  pen.roundRect(x,310,w,63,4)
  pen.fill()
  pen.stroke()
  const left=x+18
  if(selected) {
    pen.fillStyle=ink
    pen.beginPath()
    pen.moveTo(left,329)
    pen.lineTo(left+13,341)
    pen.lineTo(left,353)
    pen.fill()
  }
  type(pen,legend,x+w*.5+(selected?11:0),341,25,selected?ink:color,w-(selected?52:32))
}

function prompt(pen:Ink,seconds:number,selection:Decision) {
  pen.fillStyle=ink
  pen.fillRect(0,0,600,400)
  type(pen,'DEORBIT BURN',28,45,31,gold,274,'left')
  type(pen,clock(seconds),572,44,37,gold,248,'right')
  pen.fillStyle='#954821'
  pen.fillRect(28,77,544,2.6)
  type(pen,'CREW ABOARD',28,113,31,white,455,'left')
  type(pen,'0',572,113,43,white,44,'right')
  pen.fillStyle='#337b80'
  pen.fillRect(28,148,544,2.6)
  type(pen,'LIFE SUPPORT LOAD',28,184,29,blue,380,'left')
  sprout(pen,59,245)
  type(pen,'1,204 PLANTS',572,246,51,mint,454,'right')
  choice(pen,28,188,'ABORT',mint,selection==='abort')
  choice(pen,232,340,'CONFIRM DEORBIT',gold,selection==='burn')
}

function receipt(pen:Ink,decision:Decision,ack:boolean) {
  const safe=decision==='abort',accent=safe?mint:gold
  pen.fillStyle=ink
  pen.fillRect(0,0,600,400)
  pen.fillStyle='#306e76'
  pen.fillRect(28,97,208,2.6)
  pen.fillRect(364,97,208,2.6)
  pen.strokeStyle=accent
  pen.lineWidth=6
  pen.beginPath()
  pen.arc(300,99,39,0,Math.PI*2)
  pen.stroke()
  pen.beginPath()
  if(safe) {
    pen.moveTo(278,96)
    pen.lineTo(294,112)
    pen.lineTo(322,84)
  } else {
    pen.moveTo(282,100)
    pen.lineTo(300,118)
    pen.lineTo(318,100)
    pen.moveTo(300,78)
    pen.lineTo(300,118)
  }
  pen.stroke()
  type(pen,safe?'DEORBIT CANCELLED':'DEORBIT CONFIRMED',300,204,42,accent,542)
  pen.fillRect(28,248,544,2.6)
  type(pen,safe?'TOW REQUEST SENT · TUG 9':'TUG 9 · RELEASE SENT',28,304,25,white,427,'left')
  if(ack)type(pen,'· ACK',572,304,25,accent,100,'right')
}

export function terminal(ctx:Stage) {
  const {pilot:f,camera}=ctx
  const hold=new Group()
  hold.name='FC-07 • hand-held disposal interlock'
  camera.add(hold)
  const body=ctx.place('pilot3',hold,{x:493,y:294,z:65})
  const {screen:[x,y,z],screenSize:[w,h]}=ctx.details.pilot3!.anchors
  const {pen,map}=canvas(600,400)
  map.name='Orbital control • live authorization and receipt'
  face(body,'Crew and life support telemetry',map,x,y,z+.0005,w,h,.009,2.03,ctx)
  // The model's single raised hardware key is the confirmation key.
  // Selection is always shown on the LCD, in the same order as mouse motion.
  const cap=canvas(180,96)
  cap.pen.fillStyle='#ffa444'
  cap.pen.fillRect(0,0,180,96)
  type(cap.pen,'ENTER',90,48,34,'#521d0b',152)
  const key=face(body,'Commit selection',cap.map,.3916,.0298,.0978,.098,.065,.008,1.46)
  const lens=new SphereGeometry(1,16,10)
  function lamp(x:number,color:Color) {
    const bulb=new Mesh(lens,new MeshBasicNodeMaterial({color}))
    bulb.position.set(x,.158,.086)
    bulb.scale.set(.012,.0128,.0071)
    body.add(bulb)
    return bulb
  }
  const arm=lamp(.3602,new Color(4,1.36,.14))
  const rx=lamp(.4217,new Color(.31,3.41,1.46))

  let seconds=-1,selection:Decision|null=null,accepted:Decision|null=null,lastAck=false,pressed=-1
  const left=new Vector3(),right=new Vector3()
  function update() {
    hold.visible=f.stage===7
    if(!hold.visible) {
      pressed=-1
      return
    }
    if(!f.decision)pressed=-1
    else if(pressed<0||f.clock<pressed)pressed=f.clock
    const elapsed=pressed<0?-1:f.clock-pressed
    const ack=elapsed>=.73
    const t=Math.ceil(f.countdown)
    if(seconds!==t || selection!==f.choice || accepted!==f.decision || lastAck!==ack) {
      seconds=t
      selection=f.choice
      accepted=f.decision
      lastAck=ack
      if(accepted)receipt(pen,accepted,ack)
      else prompt(pen,t,selection)
      arm.visible=!accepted
      rx.visible=ack
      key.visible=!accepted
      map.needsUpdate=true
    }

    // Keep the whole physical assembly in reach and inside the cupola's
    // collision clearance at the widest field setting. Both wrists follow.
    const climb=f.tablet*f.tablet*(3-2*f.tablet)
    const rise=1-climb
    const pitch=Math.tan(camera.fov*Math.PI/360)
    const zoom=pitch/.577350269
    const room=Math.min(1,camera.aspect/1.59)
    const reach=Math.min(1,1.21/zoom)
    const size=zoom*room
    const tap=elapsed<0?0:Math.sin(Math.min(1,elapsed/.39)*Math.PI)
    hold.scale.set(.001*size*reach,.001*size*reach,.001*room*reach)
    hold.position.set(
      (9+5*rise+2.8*Math.sin(f.clock*1.7))*size,
      (10+2.4*Math.sin(f.clock*2.3)-432*rise)*zoom,
      -330-43*rise-2.3*Math.sin(f.clock*1.82)-3.5*tap
    ).multiplyScalar(.001*reach)
    body.rotation.set(-.077-.34*rise+.012*Math.sin(f.clock*1.45),
      -.034-.06*rise+.012*Math.sin(f.clock*.88)+.008*tap,
      .023+.074*rise+.013*Math.sin(f.clock*1.64),'ZYX')
    const shift=.017*tap
    ctx.goals.left=body.localToWorld(left.set(-.49,-.091+(accepted==='abort'?shift:0),.014))
    ctx.goals.right=body.localToWorld(right.set(.492,-.083+(accepted==='burn'?shift:0),.014))
  }
  return {
    update,
    inspect:()=>({raised:hold.visible,seconds,selection,accepted,ack:lastAck}),
  }
}
