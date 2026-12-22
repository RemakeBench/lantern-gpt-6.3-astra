// Readbacks from the display complement the flight assertions. For example
// the LED count comes from the material uniform and the contact point from a
// marker on the animated hand. Neither proves how the final image looks.
const gap=(a,b)=>Math.hypot(...a.map((x,i)=>x-b[i]))
const rounded=n=>Number(n.toFixed(4))

export class Instruments {
  video={}
  gas={minimum:1,spent:0,restored:0,refills:0}
  fuel=1
  lamps=[]
  wheel={angle:0,travel:0,slide:0}
  hands={}
  keeper={travel:0,sweep:0,drops:0,cd:0,cosine:-1}
  sky={day:0,night:0,dawn:0,thrust:0}
  audio={stages:[]}
  pad={}
  observe(s) {
    const {flight:f,hardware:h,actors,deck,video,orbit,lighting,audio}=s
    const {stage}=f
    if (stage===1 && deck?.visible && deck.relay && video?.playing) this.video=video
    if (stage>=2 && stage<=6) {
      const delta=f.fuel-this.fuel
      this.gas.minimum=Math.min(this.gas.minimum,f.fuel)
      if (delta<0) this.gas.spent-=delta
      if (delta>0 && f.held==='rail') {
        this.gas.restored+=delta
        if (this.fuel<.995 && f.fuel>=.995) ++this.gas.refills
      }
      this.fuel=f.fuel
    }
    if (h?.active) {
      if (stage===3 && h.casePresent && this.lamps.at(-1)?.count!==h.lamps)
        this.lamps.push({frame:s.frames,count:h.lamps,clock:rounded(f.clock),grip:h.grip})
      if (stage===4) {
        const wheel=this.wheel
        wheel.angle=Math.max(wheel.angle,h.angle)
        wheel.slide=Math.max(wheel.slide,h.slide)
        if (f.held==='crank') {
          this.initialHandle??=h.crankGrip
          wheel.travel=Math.max(wheel.travel,gap(this.initialHandle,h.crankGrip))
          if (lighting?.lamp>0 && h.angle>0 && h.angle<1) wheel.lit=lighting.lamp
        }
        if (!h.casePresent) this.power=lighting?.red
      }
    }
    if (actors?.suit.active) for (const hand of [actors.suit.left,actors.suit.right]) {
      const {task,curl,contact}=hand
      const goal=task==='turn'?h?.crankGrip:task==='grasp'?h?.grip:hand.goal
      if (!goal) continue
      const distance=gap(contact,goal)
      const best=this.hands[task]
      if (!best || best.distance>distance) this.hands[task]={distance:rounded(distance),curl:rounded(curl),frame:s.frames}
    }
    if (stage===5 && actors?.keeper.active) {
      const {clips,beam,mist}=actors.keeper
      const k=this.keeper
      if (f.mode==='travel') {
        this.left??=clips.left
        k.travel=Math.max(k.travel,Math.abs(clips.left-this.left))
      }
      if (f.mode==='mist') {
        k.drops=Math.max(k.drops,mist.count)
        if (mist.count) k.sweep=Math.max(k.sweep,clips.sweep)
      }
      if (f.mode==='notice' && beam.cd>0) {
        k.cd=Math.max(k.cd,beam.cd)
        const cosine=beam.direction.reduce((v,d,i)=>v+d*(f.eye[i]-beam.origin[i]),0)/gap(f.eye,beam.origin)
        k.cosine=Math.max(k.cosine,cosine)
      }
    }
    if (stage===7 && deck?.tablet.raised) {
      const {seconds,accepted,selection,ack}=deck.tablet
      if (!accepted) {
        this.pad.from??=seconds
        Object.assign(this.pad,{seconds,selection})
      } else Object.assign(this.pad,{accepted,ack})
    }
    if (orbit) {
      const sky=this.sky
      if (stage===5) sky.day=Math.max(sky.day,1-orbit.night)
      if (stage===6) sky.night=Math.max(sky.night,orbit.night)
      if (stage===8) {
        sky.dawn=Math.max(sky.dawn,orbit.sunrise)
        sky.thrust=Math.max(sky.thrust,orbit.tractor)
      }
    }
    if (audio?.state==='running' && audio.voices>0 && audio.gain>0 && audio.peak>.00001) {
      if (!this.audio.stages.includes(stage)) this.audio.stages.push(stage)
      this.audio.live=audio
    }
  }

  check(log) {
    const {video:v,gas,lamps,wheel,hands,keeper:k,pad,sky}=this
    log.assert('starboard-feed',v.frames>30 && v.loops>=1 && v.duration>0 && v.maxTime>.8*v.duration && !v.error,v)
    log.assert('suit-gas',gas.minimum>=0 && gas.minimum<.95 && gas.spent>.1 && gas.restored>.02 && gas.refills>=1,gas)
    log.assert('lens-uniform',lamps.map(l=>l.count).join()==='5,4,3,2,1,0' &&
      gap(lamps[0].grip,lamps[5].grip)>.45 && this.power<.05,{lamps,red:this.power})
    log.assert('wheel-mesh',wheel.angle>6.26 && wheel.travel>.32 && wheel.slide>2 &&
      (!log.explore || wheel.lit>0),wheel)
    log.assert('glove-contact',['pilot','rail','grasp','turn','tablet'].every(task=>hands[task]?.distance<.06),hands)
    log.assert('keeper-rig',k.travel>.01 && k.sweep>.05 && k.drops>0 && k.cd>.2 && k.cosine>.96,k)
    log.assert('tablet-display',pad.from>pad.seconds && pad.accepted===log.report.id && pad.ack,pad)
    log.assert('night-and-sunrise',sky.day>.9 && sky.night>.9 && sky.dawn>.9 && (log.report.id==='burn' || sky.thrust>.5),sky)
    const {live,stages}=this.audio
    const cues=['mooring','rail','isolator','spool','door','irrigate','raise','confirm']
    log.assert('sound-mix',live && live.total>0 && live.files===live.total && !live.errors.length && live.spatial>0 &&
      stages.length===8 && cues.every(c=>live.played[c]>0) && Object.keys(live.played).some(c=>/^in\d+$/.test(c)),
      {stages,peak:live?.peak,spatial:live?.spatial,files:live?.files,total:live?.total,errors:live?.errors,played:live?.played})
  }
}
