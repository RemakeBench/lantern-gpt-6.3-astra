import {
  Color, DirectionalLight, HemisphereLight, Mesh, MeshStandardMaterial, MeshStandardNodeMaterial,
  SpotLight, type Material, type Node, type Object3D,
} from 'three/webgpu'
import { lights, materialLightMap } from 'three/tsl'
import type { Stage, Section } from '../stage'
import type { Orbit } from '../orbit'
import { makeFields } from './fields'
import { makeLamp } from './lamp'
import { loadMaps } from './maps'

type Region='orbit'|'cabin'|'crew'|'tug'

export async function makeLights(ctx:Stage,orbit:Orbit):Promise<Section>{
  const {space,camera,pilot,device}=ctx
  const fields=makeFields(await loadMaps())
  const sun=new DirectionalLight(0xffedd1,4.2)
  const earth=new HemisphereLight(0xc1d5fb,0x465273,.89)
  sun.name='Sun • direct'
  earth.name='Earth • reflected sky'
  space.add(sun,earth)
  const day=new Color(0xffedd1),red=new Color(0xff8b47),dawn=new Color(0xffc988)
  const task=new DirectionalLight(0xffedd2,0)
  task.name='Visor • overhead task lights'
  task.position.set(-.48,.86,.35)
  camera.add(task,task.target)
  const lamps:SpotLight[]=[]
  space.traverse(child=>{
    if(child instanceof SpotLight)lamps.push(child)
  })
  const beam=makeLamp(ctx)
  lamps.push(beam.lamp)

  // Selective lighting keeps exterior sunlight out of the pressure tube.
  // The crew moves between the tug and the cabin. The pilot's instruments
  // stay in the tug, so they can use the smaller cockpit-only shader.
  const keys={
    orbit:lights([sun,earth]),cabin:lights(lamps),
    crew:lights([...lamps,task]),tug:lights([task]),
  }
  const rig=space.getObjectByName('LANTERN • orbital assembly')
  const deck=camera.getObjectByName('Tug 9 • forward station')
  const materials=new Map<Material,MeshStandardNodeMaterial>()
  const receivers={orbit:0,cabin:0,crew:0,tug:0,shell:[0,0,0,0]}
  function adapt(source:Material,region:Region):Material{
    const prior=materials.get(source)
    if(prior)return prior
    if(!(source instanceof MeshStandardMaterial||source instanceof MeshStandardNodeMaterial))return source
    const mat=device.library.fromMaterial(source)
    if(!(mat instanceof MeshStandardNodeMaterial)||mat.fragmentNode||!mat.lights)return source
    // NodeLibrary keeps existing node materials by identity. In particular,
    // plant displacement, skinned hands and animated emissive nodes survive.
    materials.set(source,mat)
    receivers[region]++
    mat.lightsNode??=keys[region]
    if(region!=='orbit'){
      const face=mat.userData.shell
      const projected=Number.isInteger(face)&&face>=0&&face<=3
      if(projected)receivers.shell[face]++
      const field=projected?fields.shell[face]:fields[region]
      const old=mat.lightMapNode??(mat.lightMap?materialLightMap:null)
      mat.lightMapNode=old?field.add(old as Node<'vec3'>):field
    }
    mat.needsUpdate=true
    return mat
  }
  function visit(object:Object3D,region:Region){
    if(object===rig)region='orbit'
    if(object===camera)region='crew'
    if(object===deck)region='tug'
    if(object instanceof Mesh) {
      const m=object.material
      object.material=Array.isArray(m)?m.map(mat=>adapt(mat,region)):adapt(m,region)
    }
    for(const child of object.children)visit(child,region)
  }
  visit(space,'cabin')

  function update(){
    fields.update(pilot)
    beam.update()
    const {stage,tablet}=pilot
    const end=stage===8
    const dome=stage>=2&&!end
    const rise=orbit.sunrise
    sun.position.copy(orbit.sunDirection).multiplyScalar(20)
    sun.intensity=end?1+3.2*rise:dome?.34+rise*1.1:4.2
    if(end)sun.color.copy(red).lerp(dawn,rise)
    else sun.color.copy(day)
    earth.intensity=end?.57+rise*.21:dome?.37+rise*.32:.89
    task.intensity=stage===1?2.35:end?1.15+.9*rise:1.99*tablet
  }
  update()
  return {
    update,
    inspect:()=>({lighting:{
      receivers,sun:sun.intensity,earth:earth.intensity,helm:fields.helm.value,
      red:fields.power.value,grow:fields.grow.value,door:fields.door.value,
      lamp:beam.lamp.intensity,scatter:beam.shaft.visible,
    }}),
  }
}
