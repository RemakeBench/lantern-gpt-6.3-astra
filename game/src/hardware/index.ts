import { Group } from 'three/webgpu'
import type { Section, Stage } from '../stage'
import { Finish } from '../hull/kit'
import { looseItems } from './cargo'
import { salvage } from './recorder'
import { bulkhead } from './hatch'

export function makeHardware(ctx:Stage):Section {
  const root=new Group()
  root.name='Station • working equipment'
  ctx.space.add(root)
  const f=new Finish(ctx)
  const cargo=looseItems(ctx,f,root)
  const recorder=salvage(ctx,f,root)
  const hatch=bulkhead(ctx,f,root)

  return {
    update(dt){
      root.visible=ctx.pilot.stage>=2&&ctx.pilot.stage<=7
      if(!root.visible)return
      cargo()
      recorder.update(dt)
      hatch.update()
    },
    inspect:()=>({hardware:{active:root.visible,...recorder.inspect(),...hatch.inspect()}}),
  }
}
