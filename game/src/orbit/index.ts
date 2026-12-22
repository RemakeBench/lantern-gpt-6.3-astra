import { Group, type Vector3 } from 'three/webgpu'
import type { Stage, Section } from '../stage'
import { makeMirror } from './mirror'
import { makeStation } from './station'
import { makeTractor } from './tractor'
import { makeSky } from './sky'

export interface Orbit extends Section {
  readonly sunDirection:Vector3
  readonly sunrise:number
}

export function makeOrbit(ctx:Stage):Orbit {
  const {pilot,space}=ctx
  const sky=makeSky(ctx)
  const station=makeStation(ctx)
  const mirror=makeMirror(ctx,sky)
  const craft=new Group()
  craft.name='LANTERN • orbital assembly'
  craft.add(station.frame,mirror.rig)
  const boat=makeTractor(ctx,craft)
  space.add(craft)

  function update(dt:number){
    const {stage,ending,decision,eye}=pilot
    const exterior=stage<=1 || stage===8
    const cupola=stage>=5 || pilot.door>0
    sky.sky.visible=exterior || cupola || eye.z>=-14
    craft.visible=exterior || cupola
    station.frame.visible=exterior
    sky.update(dt)
    const travel=boat.update()
    if (!craft.visible)return
    const falling=stage===8 && decision==='burn'
    const drop=falling?ending*ending:0
    craft.position.set(0,-12*drop,falling?-3.71*drop:travel)
    craft.rotation.set(-.19*drop,0,.28*drop)
    station.update()
    mirror.update()
  }
  update(0)
  return {
    update,
    sunDirection:sky.solar.value,
    get sunrise(){return sky.rise.value},
    inspect(){
      return {orbit:{...mirror.inventory,night:sky.night.value,sunrise:sky.rise.value,
        tractor:boat.power.value,sun:sky.solar.value.toArray(),mirror:mirror.rig.visible && craft.visible,spin:station.frame.children[0].rotation.z}}
    }
  }
}
