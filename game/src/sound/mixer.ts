import { Quaternion, Vector3 } from 'three/webgpu'
import type { Flight } from '../dynamics'
import type { Clip, Library } from './clips'

function amplitude(db:number) {return 10**(db/20)}
type Place = Vector3 | number
type Voice = {
  source:AudioBufferSourceNode, level:GainNode, trim:number,
  pan?:StereoPannerNode, point?:Vector3, space?:PannerNode, last?:Vector3,
  pitch:number, gain:number, touch:number
}

export class Mixer {
  private readonly live=new Set<Voice>()
  private readonly repeating=new Map<Clip,Voice>()
  private readonly room:BiquadFilterNode
  private readonly inside:GainNode
  private readonly output:GainNode
  private readonly wall:ConvolverNode
  private readonly meter?:AnalyserNode
  private readonly monitor?:MediaStreamAudioDestinationNode
  private readonly wave=new Float32Array(512)
  private readonly head=new Quaternion()
  private readonly local=new Vector3()
  private readonly counts:Partial<Record<Clip,number>>={}
  private spatial=0
  private frame=0
  private volume=0
  private level=0
  private t=0

  constructor(readonly ac:AudioContext, private samples:Library,private pilot:Flight,monitor:boolean,diagnostic:boolean) {
    this.inside=ac.createGain()
    this.room=ac.createBiquadFilter()
    this.room.type='lowpass'
    this.room.frequency.value=5750
    this.room.Q.value=-3
    this.room.connect(this.inside)
    this.wall=ac.createConvolver()
    this.wall.normalize=false
    const returns=ac.createGain()
    returns.gain.value=.46
    this.room.connect(this.wall).connect(returns).connect(this.inside)

    // Leave the normal mix linear. A soft ceiling catches coincident latch,
    // pressure and hull transients before the live volume and recorder feed.
    this.inside.gain.value=amplitude(5)
    const cut=ac.createBiquadFilter()
    cut.type='highpass'
    cut.frequency.value=26
    cut.Q.value=-3
    const limit=ac.createWaveShaper(), curve=new Float32Array(4097)
    for(let i=0;i<curve.length;i++) {
      const x=i/2048-1
      curve[i]=Math.abs(x)<=.59?x:Math.sign(x)*(.59+.19*Math.tanh((Math.abs(x)-.59)/.19))
    }
    limit.curve=curve
    limit.oversample='2x'
    this.output=ac.createGain()
    this.output.gain.value=0
    this.inside.connect(cut).connect(limit).connect(this.output).connect(ac.destination)
    if(monitor){
      this.monitor=ac.createMediaStreamDestination()
      this.output.connect(this.monitor)
    }
    if(diagnostic){
      this.meter=ac.createAnalyser()
      this.meter.fftSize=this.wave.length
      this.output.connect(this.meter)
    }
  }

  roomResponse(buffer:AudioBuffer){this.wall.buffer=buffer}
  stream(){return this.monitor?.stream}
  fade(gain:number){
    if(this.volume!==gain) {
      this.volume=gain
      this.output.gain.setTargetAtTime(gain,this.ac.currentTime,.019)
    }
  }
  begin(){
    ++this.frame
    this.t=this.ac.currentTime
    this.head.copy(this.pilot.attitude).invert()
  }

  // Keep the Web Audio listener at its native -Z, +Y orientation. Transform
  // world emitters to that frame using the pilot's full attitude, roll too.
  private place(voice:Voice,init=false) {
    const {space,point,last}=voice
    if(!space||!point||!last)return
    const v=this.local.copy(point).sub(this.pilot.eye).applyQuaternion(this.head)
    if(!init && v.distanceToSquared(last)<.00001)return
    last.copy(v)
    if(init) {
      space.positionX.value=v.x
      space.positionY.value=v.y
      space.positionZ.value=v.z
    } else {
      space.positionX.setTargetAtTime(v.x,this.t,.012)
      space.positionY.setTargetAtTime(v.y,this.t,.012)
      space.positionZ.setTargetAtTime(v.z,this.t,.012)
    }
  }

  private play(name:Clip,db:number,at:Place,speed:number,delay:number,range:number,loop:boolean) {
    const clip=this.samples.get(name)
    if(!clip || this.live.size>=48)return
    const {ac}=this, source=ac.createBufferSource(), level=ac.createGain()
    source.buffer=clip.buffer
    source.loop=loop
    source.playbackRate.value=speed
    const gain=loop?0:amplitude(db)*clip.trim
    level.gain.value=gain
    source.connect(level)
    const v:Voice={source,level,trim:clip.trim,pitch:speed,gain,touch:this.frame}
    if(typeof at!=='number') {
      const p=ac.createPanner()
      p.panningModel='HRTF'
      p.distanceModel='inverse'
      p.refDistance=range
      p.rolloffFactor=.84
      v.space=p
      v.point=at
      v.last=new Vector3()
      this.place(v,true)
      level.connect(p).connect(this.room)
      ++this.spatial
    } else if(at||clip.buffer.numberOfChannels===1) {
      const p=ac.createStereoPanner()
      p.pan.value=at
      level.connect(p).connect(this.inside)
      v.pan=p
    } else level.connect(this.inside)
    this.live.add(v)
    source.onended=()=>{
      this.live.delete(v)
      source.disconnect()
      level.disconnect()
      v.space?.disconnect()
      v.pan?.disconnect()
    }
    source.start(this.t+delay)
    this.counts[name]=(this.counts[name]??0)+1
    return v
  }
  shot(name:Clip,db:number,at:Place=0,speed=1,delay=0,range=1.5) {
    return this.play(name,db,at,speed,delay,range,false)
  }
  loop(name:Clip,db:number,amount:number,at:Place=0,speed=1,range=1.5,ramp=.05) {
    if(amount<.003)return
    let v=this.repeating.get(name)
    if(!v) {
      v=this.play(name,db,at,speed,0,range,true)
      if(!v)return
      this.repeating.set(name,v)
    }
    v.touch=this.frame
    const gain=v.trim*amplitude(db)*amount
    if(!v.gain || Math.abs(gain-v.gain)>.002*gain) {
      v.level.gain.setTargetAtTime(gain,this.t,ramp)
      v.gain=gain
    }
    if(Math.abs(v.pitch-speed)>.002) {
      v.source.playbackRate.setTargetAtTime(speed,this.t,ramp)
      v.pitch=speed
    }
  }
  release(v?:Voice) {
    if(!v||!this.live.has(v))return
    v.level.gain.setTargetAtTime(0,this.ac.currentTime,.02)
    v.source.stop(this.ac.currentTime+.12)
  }
  end(){
    for(const [name,v] of this.repeating) {
      if(v.touch===this.frame)continue
      this.repeating.delete(name)
      this.release(v)
    }
    for(const v of this.live)if(v.space)this.place(v)
  }
  reset(){
    this.fade(0)
    for(const v of this.live)this.release(v)
    this.repeating.clear()
  }
  inspect(){
    if(this.meter) {
      this.meter.getFloatTimeDomainData(this.wave)
      for(const x of this.wave)this.level=Math.max(this.level,Math.abs(x))
    }
    return {voices:this.live.size,loops:[...this.repeating.keys()],spatial:this.spatial,
      played:{...this.counts},gain:this.volume,peak:this.level,rate:this.ac.sampleRate}
  }
}
