import { Vector3 } from 'three/webgpu'
import { targets, type Flight } from '../dynamics'
import type { Stage } from '../stage'
import type { Mixer } from './mixer'

const tau=Math.PI*2
function unit(v:number){return Math.max(0,Math.min(1,v))}
function fade(a:number,b:number,x:number) {
  const t=unit((x-a)/(b-a))
  return t*t*(3-2*t)
}
function vary(span=.05){return 1+span*(Math.random()*2-1)}
const vents={
  duct:new Vector3(-1.72,1,-4),grille:new Vector3(1.64,-.8,-10),
  power:new Vector3(1.68,.52,-17.45),relay:new Vector3(-1.74,1.05,-19.3),
  grow:new Vector3(1.33,.8,-33),drain:new Vector3(-1.31,-1,-38.7),
  pump:new Vector3(.82,.91,-43),glass:new Vector3(-1.65,1.16,-48.2)
}

// The cycle runs independently of the current room. After exertion the
// pilot takes shallower, faster breaths, then settles back into long ones.
type Cycle=0|1|2|4|6|7|9|12
const short:readonly Cycle[]=[4,6,7,9]
const long:readonly Cycle[]=[0,1,2]
class Respiration {
  private due=.3
  private pressure=0
  private take:Cycle=0
  private inhale=true
  private active:ReturnType<Mixer['shot']>
  update(p:Flight,m:Mixer,dt:number) {
    const effort=p.held||p.events.includes('brake')||p.events.includes('push')||p.events.includes('extract')
    this.pressure=effort?1:Math.max(0,this.pressure-dt*.12)
    if(p.events.includes('burn')||p.events.includes('abort')) {
      m.release(this.active)
      this.take=12
      this.inhale=false
      this.due=p.clock+1.12
    }
    if(p.events.includes('notice')||p.events.includes('dock')||p.events.includes('blackout')) {
      this.due=Math.max(this.due,p.clock+1.35)
    }
    if(p.clock<this.due)return
    const hard=this.pressure>.32
    if(this.inhale) {
      const group=hard?short:long
      const shift=1+Math.floor(Math.random()*(group.length-1))
      this.take=group[(group.indexOf(this.take)+shift)%group.length]
    }
    const speed=this.take===12?1:vary(.032)+this.pressure*.035
    const db=this.take===12?-24.1:(p.stage===8?-31:p.stage===1?-30:-29)+this.pressure*3-(this.inhale?0:1.2)
    const v=m.shot(this.inhale?`in${this.take}`:`out${this.take}`,db,0,speed)
    if(!v)return
    this.active=v
    const rest=this.inhale?(p.stage===7?1.1:.38):(hard?.54:1)
    this.due=p.clock+v.source.buffer!.duration/speed+rest*vary(.4)
    this.inhale=!this.inhale
  }
}

export class Score {
  private readonly breath=new Respiration()
  private readonly cargoMotion:Vector3[]
  private readonly previous=new Vector3()
  private readonly dV=new Vector3()
  private readonly bot=new Vector3()
  private readonly head=new Vector3()
  private readonly nozzle=new Vector3()
  private readonly wheel=new Vector3()
  private readonly door=new Vector3()
  private readonly grip=new Vector3()
  private readonly p:Flight
  private stage=0
  private crank=0
  private lift=0
  private turn=0
  private fuel=1
  private yaw=0
  private speed=0
  private top=false
  private beams=false
  private mode:Flight['mode']='travel'
  private range=100
  private nextDrop=0
  private nextTooth=0
  private nextCargo=0
  private nextKey=0
  private lastMove=-1
  private lastWheel=-1
  private lastJet=-1
  private nextPulse=0
  private effort=0
  private force=0

  constructor(private ctx:Stage, private m:Mixer){
    this.p=ctx.pilot
    this.cargoMotion=this.p.cargo.map(c=>c.vel.clone())
    this.remember()
  }

  private remember(){
    const p=this.p
    this.previous.copy(p.velocity)
    this.bot.copy(p.robot)
    this.mode=p.mode
    this.yaw=p.yaw
    this.beams=p.beams
    this.stage=p.stage
    this.fuel=p.fuel
    this.crank=p.crank
    this.top=p.latches[0]
    this.lift=p.lift
    this.turn=p.turn
    this.range=p.range
  }

  update(dt:number){
    const {p,m}=this
    m.begin()
    this.dV.subVectors(p.velocity,this.previous)
    m.fade(this.ctx.options.sound*fade(1,.78,p.ending))
    if(p.ending>=1){m.end();return}
    m.loop('recirculator',-33.5,1)
    this.breath.update(p,m,dt)
    if(p.stage===1)this.tug(dt)
    else if(p.stage===8)this.exterior()
    else {
      this.ventilation()
      if(p.events.includes('cupola')) {
        m.shot('flex',-31,vents.glass,.79,.74,3)
        m.shot('drop',-35,vents.pump,.76,1.42,3)
      }
      if(p.stage<=6)this.suit(dt)
      if(p.stage===3||p.stage===4)this.hardware(dt)
      if(p.stage===4||p.stage===5)this.hatch(dt)
      if(p.door>.015)this.keeper(dt)
      if(p.stage===7)this.choice()
    }
    this.remember()
    m.end()
  }

  private tug(dt:number) {
    const {p,m}=this
    m.loop('port',-29,1,-.49)
    m.loop('starboard',-30.4,1,.54)
    if(this.range>.17 && p.range<=.17 && p.closing<=.30 && p.tilt<=.22 && p.offset<=.75)m.shot('panel',-27,.03)
    if(p.events.includes('thruster')||p.events.includes('brake')) {
      const side=p.events.includes('brake')?-.38:.42
      m.shot('sleeve',-31,side,.92*vary())
      m.shot('clasp',-32,side,.75*vary(),.047)
      m.shot('thrust',-31,0,1.25*vary())
    }
    if(!p.docked && !p.events.includes('bounce')) {
      const force=unit(this.dV.length()/(dt*.65))
      m.loop('coupling',-29,force,0,.88+.24*force)
    }
    if(p.events.includes('bounce')) {
      const speed=p.contacts.at(-1)?.speed??.3
      m.shot('hull',-19+4*unit(speed),0,.77)
      m.shot('steel',-22,.31,.82,.012)
      m.shot('flex',-25,-.28,.81,.071)
      m.shot('panel',-24,.04,.71,.16)
      m.shot('panel',-24,.04,.54,.31)
    }
    if(p.events.includes('dock')) {
      m.shot('mooring',-16)
      m.shot('collar',-25,0,1,.055)
      m.shot('seal',-21,0,1,1.04)
    }
  }

  private ventilation(){
    const {p,m}=this, z=-p.eye.z
    // Power cuts while the box is still in hand. Lose blade pitch as the
    // fan coasts down. Its return is allowed to decay after the blackout.
    const before=fade(24,12,z)*(.22+.78*p.power)
    m.loop('duct',-34,before,vents.duct,1,3.6,.18)
    m.loop('grille',-35,before,vents.grille,1,3.4,.18)
    const bay=fade(10,16,z)*fade(25,20,z)*Math.sqrt(p.power)
    m.loop('power',-29,bay,vents.power,.24+.76*p.power,2.4,.084)
    m.loop('relay',-32,bay,vents.relay,.19+.81*p.power,2.9,.067)
    const air=fade(23,29,z)*p.door
    m.loop('grow',-28,air*fade(44,39,z),vents.grow,1,4,.14)
    m.loop('drain',-29,air*fade(48,43,z),vents.drain,1,4.3,.14)
    m.loop('pump',-33,air,vents.pump,1,3.7,.14)
    m.loop('glass',-32,fade(41,47,z),vents.glass,1,3.4,.18)
  }

  private suit(dt:number) {
    const {p,m}=this, rail=p.rail
    const grabbed=p.events.includes('grab'), push=p.events.includes('push')
    if(p.events.includes('lamp')) {
      m.shot('button',-24,.31,p.lamp?1.16:.88)
      m.shot('rubber',-29,.25,1.42,.007)
    }
    if((p.events.includes('thruster')&&p.fuel>0)||p.events.includes('brake')) {
      const brake=p.events.includes('brake')
      m.shot('pin',-32,brake?-.32:.2,.85*vary())
      m.shot('feed',brake?-27:-29,brake?-.22:.22,brake?.88:1.23,.012)
    }
    if(p.fuel<this.fuel) {
      this.lastJet=p.clock
      this.force=unit(Math.sqrt((this.fuel-p.fuel)/(.0585*dt)))
    }
    if(p.clock-this.lastJet<.075)m.loop('jet',-30,this.force,.15,.82+.18*this.force,1,.026)

    if(grabbed && (p.held==='rail'||push||p.target==='rail')) {
      const pos=rail.clone()
      m.shot('mitt',-27,pos,.92*vary())
      m.shot('rubber',-20,pos,1.16*vary())
      m.shot('rail',-24,pos,.89*vary(),.004)
      m.shot('pull',-27,pos,vary(),.085)
      if(p.fuel<.97)m.shot('feed',-32,pos,.67,.043)
    }
    if(p.held==='rail'){
      if(p.fuel<1)m.loop('joint',-34,1,rail,.59)
      if(p.fuel>=1 && this.fuel<1)m.shot('pin',-28,rail.clone(),.9)
    }
    if(push) {
      m.shot('cuff',-26,rail.clone(),vary())
      m.shot('rail',-31,rail.clone(),1.05,.031)
    }
    // A free-flight impact is an abrupt velocity loss, not a sustained
    // thruster or a deliberate arrest by a handhold.
    if(this.dV.lengthSq()>.021 && this.stage===p.stage && !p.held && !p.events.length) {
      const contact=p.eye.clone().addScaledVector(this.dV,-.42)
      m.shot('rubber',-30+unit(this.dV.length())*7,contact,.7*vary())
      m.shot('sleeve',-31,.23,.81,.034)
    }
    for(let i=0;i<p.cargo.length;i++) {
      const c=p.cargo[i], last=this.cargoMotion[i]
      const impact=last.distanceTo(c.vel)
      if(impact>.11 && p.clock>=this.nextCargo) {
        this.nextCargo=p.clock+.093
        m.shot('rubber',-32+unit(impact)*8,c.pos.clone(),1.3*vary())
        m.shot(i===1?'cast':'pin',-34+unit(impact)*5,c.pos.clone(),vary(.22),.018)
      }
      last.copy(c.vel)
    }
  }

  private hardware(dt:number){
    const {p,m}=this, point=this.grip
    point.copy(targets.handle)
    point.x-=.57*p.lift
    for(const event of p.events)switch(event){
      case 'latch': {
        const upper=p.latches[0]&&!this.top
        const at=upper?targets.top:targets.bottom
        m.shot('isolator',-24,at,upper?1.17:.98)
        m.shot('spring',-20,at,upper?1.18:.89)
        m.shot('cuff',-29,at,.97)
        break
      }
      case 'grab':
        if(p.held==='handle'||p.target==='handle') {
          m.shot('rubber',-23,point)
          m.shot('cast',-27,point,1.27,.048)
        }
        break
      case 'lift':
        m.shot('cast',-24,point,.82)
        m.shot('sleeve',-26,point,.72)
        break
      case 'extract':
        m.shot('spring',-20,point,.78)
        m.shot('pull',-26,point,1.34,.028)
        break
      case 'led':
        m.shot('pin',-27+.55*p.leds,point,.98+.033*p.leds)
        m.shot('button',-28+.23*p.leds,point,.77,.008)
        if(!p.leds)m.shot('cast',-23,point,.92,.012)
        break
      case 'blackout':
        m.shot('clasp',-26,vents.relay,.67)
        m.shot('rubber',-25,-.27,.83,.027)
        break
    }
    const travel=Math.abs(p.lift-this.lift)+Math.abs(p.turn-this.turn)
    if(travel>0) {
      this.lastMove=p.clock
      this.effort=unit(travel*.52/dt)
    }
    if(p.clock-this.lastMove<.087)m.loop('joint',-26,.5+.5*this.effort,point,1.13+.4*this.effort,1.5,.02)
  }

  private hatch(dt:number){
    const {p,m}=this
    this.wheel.copy(targets.crank)
    this.wheel.x+=.28*Math.sin(p.crank)
    this.wheel.y+=.28*Math.cos(p.crank)
    this.door.copy(targets.crank)
    this.door.x-=1.8*p.door
    if(p.events.includes('crank')) {
      m.shot('rubber',-23,this.wheel,1.19)
      m.shot('cast',-27,this.wheel,1.38,.033)
    }
    const travel=Math.abs(p.crank-this.crank)
    if(travel>0) {
      this.lastWheel=p.clock
      this.effort=unit(travel/(dt*4))
      const tooth=(angle:number)=>Math.floor(13*angle/tau+.5)
      if(tooth(this.crank)!==tooth(p.crank) && p.clock>this.nextTooth) {
        m.shot('clasp',-31+3*this.effort,this.wheel,.81*vary(.09))
        this.nextTooth=p.clock+.034
      }
    }
    if(p.clock-this.lastWheel<.1) {
      const speed=.74+.46*this.effort
      m.loop('spool',-26,1,this.wheel,speed,1.5,.021)
      m.loop('joint',-27,1,this.wheel,.9*speed,1.5,.019)
    }
    if(p.events.includes('unlock')) {
      m.shot('spring',-19,targets.crank,.76)
      m.shot('hull',-21,targets.crank,1.25,.025)
      m.shot('feed',-25,this.door,1,.065)
      m.shot('door',-22,this.door,1,.071)
      m.shot('breach',-21,this.door,.76,.63)
    }
    if(p.events.includes('hatch')) {
      m.shot('rubber',-20,this.door,.79)
      m.shot('cast',-24,this.door,.81,.027)
    }
  }

  private keeper(dt:number) {
    const {p,m}=this, at=this.head
    at.copy(p.robot)
    at.y+=1.14
    this.nozzle.copy(this.ctx.goals.emitter??at)
    // Match the differential drive, including the counter-rotating treads
    // when the bot pivots on the spot.
    const speed=unit((p.robot.distanceTo(this.bot)+.31*Math.abs(p.yaw-this.yaw))/dt)
    const moving=Math.sqrt(speed)*p.door
    m.loop('track',-27,moving,p.robot,.68+.49*speed,2.65,.085)
    m.loop('drive',-26,moving,p.robot,.67+.5*speed,2.65,.089)
    if(speed<.05 && this.speed>=.05) {
      m.shot('rubber',-26,p.robot,.81)
      m.shot('clasp',-29,p.robot,.75,.015)
    }
    this.speed=speed
    if(p.mode!==this.mode && (p.mode==='notice'||p.mode==='check'||p.mode==='beside')) {
      const look=p.mode==='notice'
      m.shot('nod',look?-24:-29,at,look?1:.83,0,2.6)
      m.shot('slew',look?-23:-27,at,look?1:.83,0,2.6)
      m.shot('tilt',-28,at,vary(.12),.48,2.6)
    }
    if(p.beams!==this.beams)m.shot('button',-27,at,p.beams?.85:1.1,0,2.7)
    if(p.events.includes('mist')) {
      m.shot('button',-25,this.nozzle,.84,0,2.5)
      m.shot('irrigate',-24,this.nozzle,.85*vary(),.082,2.7)
      this.nextDrop=p.clock+.25
    }
    m.loop('mist',-26,p.mist*p.door,this.nozzle,1,2.8)
    if(p.mist>.35 && p.clock>=this.nextDrop) {
      const leaf=this.nozzle.clone()
      leaf.x=Math.sin(p.head)>0?1.19:-1.19
      leaf.y-=Math.random()*.31
      leaf.z+=Math.random()*.7-.35
      m.shot('drop',-40+Math.random()*9,leaf,.7+Math.random(),0,2.65)
      this.nextDrop=p.clock+.041+Math.random()*.16
    }
  }

  private choice(){
    const {p,m}=this
    if(p.events.includes('tablet'))m.shot('raise',-23,0,1.19)
    if(p.events.includes('select') && p.clock>this.nextKey){
      m.shot('pin',-32,p.choice==='abort'?-.2:.2,.76)
      this.nextKey=p.clock+.075
    }
    if(p.events.includes('abort')||p.events.includes('burn')){
      m.shot('confirm',-20,0,p.decision==='abort'?1:.79)
    }
  }

  private exterior(){
    // Vacuum carries nothing from the station. Use the film's two filtered
    // seat-coupling pulses, under the same recirculator as the first shot.
    const {p,m}=this
    const burn=p.decision==='burn'
    const times=burn?[.24,1.12,2.36,3.82,5.53]:[.17,1.47,2.94,4.57,5.84,7.84,9.51]
    const i=this.nextPulse
    if(i<times.length && p.age>=times[i]) {
      if(burn&&!i)m.shot('hull',-28,0,.61)
      m.shot(i%2?'return':'thrust',-25-i*.68,0,burn?1.06:.93)
      ++this.nextPulse
    }
  }
}
