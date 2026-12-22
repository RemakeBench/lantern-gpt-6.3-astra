import {
  AdditiveBlending, CircleGeometry, CylinderGeometry, DoubleSide, Mesh,
  MeshBasicNodeMaterial, Quaternion, SpotLight, Vector3, type Object3D,
} from 'three/webgpu'
import { smoothstep, uniform, uv } from 'three/tsl'
import type { Stage } from '../stage'
import { type Actor, damping } from './rig'

export function lamps(ctx:Stage,rig:Actor) {
  const lenses=[rig.node('LensLeft'),rig.node('LensRight')]
  const shape=new CircleGeometry(.044,24)
  const volume=new CylinderGeometry(.036,.62,1,24,1,true)
  volume.rotateX(-Math.PI/2)
  volume.translate(0,0,.5)
  const scatter=uniform(0)
  const radius=uv().sub(.5).length().mul(2)
  const disc=new MeshBasicNodeMaterial({transparent:true,depthWrite:false})
  disc.opacityNode=smoothstep(.75,1,radius).oneMinus()
  const halo=new MeshBasicNodeMaterial({transparent:true,depthWrite:false,blending:AdditiveBlending})
  halo.opacityNode=smoothstep(0,1,radius).oneMinus().pow(2).mul(scatter).mul(.84)
  halo.color.setRGB(1.5,1.23,.84)
  const ray=new MeshBasicNodeMaterial({transparent:true,depthWrite:false,side:DoubleSide,blending:AdditiveBlending})
  ray.forceSinglePass=true
  ray.color.setRGB(1.2,1.05,.72)
  ray.opacityNode=uv().y.pow(1.7).mul(scatter).mul(.085)
  const shafts: Object3D[]=[]
  for(const lens of lenses) {
    const core=new Mesh(shape,disc)
    core.position.z=.002
    const flare=new Mesh(shape,halo)
    flare.position.z=.009
    flare.scale.setScalar(3.5)
    const beam=new Mesh(volume,ray)
    shafts.push(beam)
    lens.add(core,flare,beam)
  }
  const lamp=new SpotLight(0xffedcf,0,6.2,.36,.83,2)
  lamp.name='G-03 inspection beam'
  ctx.space.add(lamp,lamp.target)
  const far=new Vector3(), aim=new Vector3(),rotation=new Quaternion()
  function update(enabled:boolean,dt:number) {
    if(!enabled){
      scatter.value=lamp.intensity=0
      return
    }
    scatter.value+=(Number(ctx.pilot.beams)-scatter.value)*damping(9,dt)
    const power=scatter.value
    const luminance=.45+power*5.8
    disc.color.setRGB(luminance,.94*luminance,.78*luminance)
    lenses[0].getWorldPosition(lamp.position)
    lenses[1].getWorldPosition(far)
    lamp.position.lerp(far,.5)
    lenses[0].getWorldQuaternion(rotation)
    aim.set(0,0,1).applyQuaternion(rotation)
    lamp.position.addScaledVector(aim,.05)
    lamp.target.position.copy(aim).multiplyScalar(4).add(lamp.position)
    lamp.intensity=2.3*power
    const depth=Math.min(3.6,lamp.position.distanceTo(ctx.pilot.eye)*.95)
    for(const shaft of shafts){
      shaft.visible=power>.01
      shaft.scale.set(1,1,depth)
    }
  }
  return {update,inspect:()=>({origin:lamp.position.toArray(),direction:aim.toArray(),cd:lamp.intensity})}
}
