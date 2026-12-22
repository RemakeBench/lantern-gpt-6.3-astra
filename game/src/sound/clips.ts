import { rate, stems } from './stems'

// Mirelo source windows in seconds. The ratchet and tread have enough stable
// material between the transients to run under continuous player control.
const windows = {
  collar: [.595,2.78,0], isolator: [0,.936,0], spool: [.26,1.59,.14],
  breach: [2.59,3.995,0], irrigate: [0,.63,0], track: [2.24,2.9,.14],
  nod: [1.12,1.997,0], mitt: [0,.91,0]
} as const
type Foley = keyof typeof windows
export type Clip = keyof typeof stems | Foley
export type Library = Map<Clip,{buffer:AudioBuffer,trim:number}>
const path = import.meta.env.BASE_URL+'cargo/audio/'
const files = [
  ...new Set(Object.values(stems).map(([bank])=>bank+'.wav')),
  ...Object.keys(windows).map(name=>name+'.mp3')
]

function foley(ac:AudioContext,source:AudioBuffer,name:Foley) {
  const [begin,end,seam] = windows[name]
  const hz = ac.sampleRate
  const from = Math.round(begin*hz)
  const overlap = Math.round(seam*hz)
  const n = Math.min(Math.round(end*hz),source.length)-from-overlap
  const buffer = ac.createBuffer(1,n,hz)
  const dst = buffer.getChannelData(0), raw = source.getChannelData(0)
  const width = Math.round(.04*hz)
  let power=0, loudest=0
  for(let i=0;i<n;i++) {
    let x=raw[from+i]
    if(i<overlap) {
      const a = .5*Math.PI*i/overlap
      x = x*Math.sin(a) + raw[from+n+i]*Math.cos(a)
    } else if(!seam) {
      x *= Math.min(1,i/(hz*.002),(n-i-1)/(hz*.065))
    }
    dst[i]=x
    power += x*x
    if(i>=width)power -= dst[i-width]**2
    loudest=Math.max(loudest,power)
  }
  if(!(loudest>1e-10))throw Error('no signal')
  return { buffer, trim:Math.sqrt(width/loudest) }
}

export function loadClips() {
  const samples:Library = new Map()
  const errors:string[] = []
  let loaded=0
  // Only fetch bytes at the title. Create and unlock the graph in the Start
  // gesture, then decode at the hardware rate, including on a 44.1 kHz Mac.
  const pending = files.map(file=>{
    const bytes = fetch(path+file).then(r=>{
      if(!r.ok)throw Error(String(r.status))
      return r.arrayBuffer()
    }).catch(error=>{errors.push(file+' '+error)})
    return async (ac:AudioContext,onRoom:(ir:AudioBuffer)=>void)=>{
      try {
        const data = await bytes
        if(!data)return
        const source = await ac.decodeAudioData(data)
        if(file.endsWith('.mp3')) {
          const key=file.slice(0,-4) as Foley
          samples.set(key,foley(ac,source,key))
        } else {
          for(const [key,[bank,start,n,trim]] of Object.entries(stems)) {
            if(bank+'.wav'!==file)continue
            // Split the bank once so a resampled loop never reads the
            // neighbour's attack, even when a rate change crosses the seam.
            const scale=ac.sampleRate/rate
            const a=Math.round(start*scale), b=Math.round((start+n)*scale)
            const buffer=ac.createBuffer(source.numberOfChannels,b-a,ac.sampleRate)
            for(let c=0;c<source.numberOfChannels;c++) {
              const pcm=buffer.getChannelData(c)
              pcm.set(source.getChannelData(c).subarray(a,b))
              if(key==='cabin')for(let i=0;i<pcm.length;i++)pcm[i]/=scale
            }
            if(key==='cabin')onRoom(buffer)
            else samples.set(key as Clip,{buffer,trim})
          }
        }
        ++loaded
      } catch(error) {errors.push(file+' '+error)}
    }
  })
  return {
    samples,errors,
    decode(ac:AudioContext,onRoom:(ir:AudioBuffer)=>void){ for(const unpack of pending)void unpack(ac,onRoom) },
    status(){return {files:loaded,total:files.length,errors:[...errors]}}
  }
}
