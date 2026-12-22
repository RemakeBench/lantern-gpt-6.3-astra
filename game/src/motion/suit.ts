import { Quaternion, Vector3 } from 'three/webgpu'
import { targets } from '../dynamics'
import type { Stage } from '../stage'
import { arm, type HandSignals } from './arm'
import { actor } from './rig'

export function suit(ctx:Stage) {
  const {pilot:f,camera}=ctx
  const rig=actor(ctx,'suitRig')
  camera.add(rig.root)
  const left=arm(ctx,rig,-1), right=arm(ctx,rig,1)
  const inverse=new Quaternion()
  const signals:HandSignals={tap:new Vector3(),tapped:-1,pushed:false,decisionAt:-1}
  let previous=-1, time=Infinity, upper=false, lower=false

  function update(dt:number) {
    rig.root.visible=f.stage>=1 && (f.stage<8||f.decision==='burn')
    if(!rig.root.visible) {
      previous=-1
      return
    }
    const snap=previous<0 || time>f.clock || previous!==f.stage && (previous===1 || f.stage===8)
    previous=f.stage
    time=f.clock
    if(snap) {
      signals.tapped=-1
      signals.decisionAt=-1
      upper=lower=false
    }
    if(f.decision && signals.decisionAt===-1)signals.decisionAt=f.clock
    if(!f.decision)signals.decisionAt=-1
    if(!snap && ((!upper && f.latches[0]) || (!lower && f.latches[1]))) {
      signals.tapped=f.clock
      signals.tap.copy(!upper&&f.latches[0]?targets.top:targets.bottom)
      signals.pushed=false
    } else if(f.events.includes('cargo') && f.clock-signals.tapped>.55) {
      let nearest=1.92*1.92
      for(const item of f.cargo) {
        const d=item.pos.distanceToSquared(f.eye)
        if(item.pushed && d<nearest) {
          signals.tap.copy(item.pos)
          signals.tapped=f.clock
          signals.pushed=true
          nearest=d
        }
      }
    }
    upper=f.latches[0]
    lower=f.latches[1]
    inverse.copy(f.attitude).invert()
    left.restore()
    right.restore()
    left.prepare(dt,inverse,signals,snap)
    right.prepare(dt,inverse,signals,snap)
    const bridge=f.stage===1||f.stage===7||f.stage===8
    const dark=(f.stage===3||f.stage===4)&&!f.lamp
    rig.finish.emissiveIntensity=dark ? .18 : bridge ? 1.7 : .82
    rig.sample(f.clock,bridge || f.held ? .29 : 1)
    left.solve(inverse)
    right.solve(inverse)
  }
  function inspect() {
    return {active:rig.root.visible,left:left.inspect(),right:right.inspect()}
  }
  return {update,inspect}
}
