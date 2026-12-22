import { Box3, Frustum, Group, Matrix4, Vector3 } from 'three/webgpu'
import type { Section, Stage } from '../stage'
import { air } from './air'
import { cupola } from './cupola'
import { avionics, service } from './electrical'
import { Fixtures } from './fixtures'
import { horticulture } from './garden'
import { Finish, Kit } from './kit'
import { transfer } from './transfer'
import { pressureTube, railRun } from './trim'

export function makeHull(ctx:Stage):Section {
  const {space,pilot,camera}=ctx
  const hull=new Group()
  hull.name='LANTERN-4 • pressure vessel'
  hull.visible=false
  space.add(hull)
  const finish=new Finish(ctx)
  const models=new Fixtures(ctx)
  const rooms:{group:Group, bounds:Box3, sealed:boolean}[]=[]
  function room(name:string,start:number,end:number,kind:Parameters<typeof pressureTube>[3],
    fit:(k:Kit,models:Fixtures)=>void){
    const kit=new Kit(finish,hull,name)
    pressureTube(kit,start,end,kind)
    if(start>-30)railRun(kit,start,end)
    fit(kit,models)
    const group=kit.finish()
    const bounds=new Box3(new Vector3(-2.14,-1.737,end-.64),new Vector3(2.14,1.737,start+.64))
    rooms.push({group,bounds,sealed:start<=-30})
    return group
  }
  const corridor=room('Transfer',0,-13,'transfer',transfer)
  room('Avionics',-13,-23,'bay',avionics)
  room('Service',-23,-30,'service',service)
  room('Horticulture',-30,-46,'garden',horticulture)
  room('Cupola',-46,-51,'cupola',cupola)
  models.finish()
  const scatter=air(ctx,corridor,hull)
  const projection=new Matrix4(),unit=new Vector3(1,1,1),frustum=new Frustum()

  return {
    update(){
      hull.visible=pilot.stage>=2&&pilot.stage<8
      if(!hull.visible)return
      projection.compose(pilot.eye,pilot.attitude,unit).invert().premultiply(camera.projectionMatrix)
      frustum.setFromProjectionMatrix(projection,camera.coordinateSystem,camera.reversedDepth)
      for(const {group,bounds,sealed} of rooms){
        group.visible=(!sealed||pilot.door>0)&&frustum.intersectsBox(bounds)
      }
      const grow=1+.03*Math.sin(pilot.clock*1.72)+.01*Math.sin(pilot.clock*2.54)
      finish.emergency.color.setScalar(pilot.power)
      finish.garden.color.setScalar(grow)
      scatter()
      models.update()
    },
    inspect(){
      return {hull:{rooms:hull.visible?rooms.filter(r=>r.group.visible).map(r=>r.group.name):[],
        modules:hull.visible?models.triangles:0,emergency:finish.emergency.color.r,grow:finish.garden.color.r}}
    },
  }
}

