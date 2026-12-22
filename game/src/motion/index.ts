import type { Section, Stage } from '../stage'
import { keeper } from './keeper'
import { suit } from './suit'

export function makeActors(ctx:Stage):Section {
  const technician=suit(ctx)
  const robot=keeper(ctx)
  return {
    update(dt) {
      technician.update(dt)
      robot.update(dt)
    },
    inspect:()=>({actors:{suit:technician.inspect(),keeper:robot.inspect()}}),
  }
}
