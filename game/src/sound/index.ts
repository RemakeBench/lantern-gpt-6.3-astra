import type { Stage } from '../stage'
import { loadClips } from './clips'
import { Mixer } from './mixer'
import { Score } from './score'

export function createSound(ctx:Stage) {
  const library=loadClips()
  let mixer:Mixer|undefined, score:Score|undefined
  let resting=true, timer=0, failed=false
  function report(error:unknown) {
    const message=String(error)
    if(!library.errors.includes(message))library.errors.push(message)
  }
  function wake() {
    window.clearTimeout(timer)
    resting=false
    if(mixer && mixer.ac.state!=='running')void mixer.ac.resume().catch(report)
  }
  function rest() {
    if(!mixer||resting)return
    mixer.fade(0)
    resting=true
    // Give the output ramp time to close, then freeze any partially played
    // door or contact sequence at the same point as the game clock.
    timer=window.setTimeout(()=>{
      if(resting && mixer?.ac.state==='running')void mixer.ac.suspend().catch(report)
    },95)
  }
  document.addEventListener('visibilitychange',()=>{if(document.hidden)rest()})

  return {
    engage() {
      if(failed)return
      if(!mixer) {
        try {
          const ac=new AudioContext({latencyHint:'interactive'})
          const graph=new Mixer(ac,library.samples,ctx.pilot,ctx.monitorAudio,ctx.diagnostic)
          mixer=graph
          library.decode(ac,ir=>graph.roomResponse(ir))
        } catch(error) {
          failed=true
          report(error)
          return
        }
      }
      if(!score||!ctx.pilot.clock)score=new Score(ctx,mixer)
      wake()
    },
    sound(dt:number,active:boolean,paused:boolean) {
      if(!mixer)return
      if(!active) {
        if(score)mixer.reset()
        score=undefined
      }
      if(!active||paused||document.hidden) {
        rest()
        return
      }
      if(resting)wake()
      score?.update(dt)
    },
    tap():MediaStream {return mixer?.stream()??new MediaStream()},
    inspect() {return {audio:{state:mixer?.ac.state??'waiting',...library.status(),...mixer?.inspect()}}}
  }
}
