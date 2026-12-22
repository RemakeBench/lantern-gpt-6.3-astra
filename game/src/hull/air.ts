import {
  AdditiveBlending, BackSide, BufferGeometry, Float32BufferAttribute, Group, Mesh, MeshBasicNodeMaterial,
} from 'three/webgpu'
import {
  attribute, cameraPosition, cameraWorldMatrix, clamp, cos, dot, exp, float, max, min, mix,
  positionLocal, positionWorld, sin, smoothstep, uniform, uv, vec2, vec3, vec4,
} from 'three/tsl'
import type {Stage} from '../stage'

function dustMaterial(){
  return new MeshBasicNodeMaterial({transparent:true,depthWrite:false,blending:AdditiveBlending,fog:false})
}

// Volumes, not crossed planes. Render only the exit faces of nine finite tubes,
// then estimate integrated scattering along the current view ray. In the plane
// transverse to the sunlight the problem reduces to a 2-D closest approach.
function shafts(group:Group) {
  const pos:number[]=[],ray:number[]=[],ix:number[]=[],inclines:number[]=[]
  const sectors=16
  const left=-1.754,right=1.795
  function volume(y:number,z:number,radius:number,flux:number,incline=.6) {
    const v=y-1.8*incline,w=z-1.8*.186
    const base=pos.length/3
    for(const x of [right,left]){
      for(let j=0;j<sectors;j++) {
        const a=j*2*Math.PI/sectors
        pos.push(x,v+incline*x+radius*Math.cos(a),w+.186*x+radius*Math.sin(a))
        ray.push(v,w,radius,flux)
        inclines.push(incline)
      }
    }
    for(let i=0;i<sectors;i++){
      const a=base+i,b=base+(i+1)%sectors
      ix.push(a,a+sectors,b,a+sectors,b+sectors,b)
      if(i>0&&i<sectors-1)ix.push(base,a,b,base+sectors,b+sectors,a+sectors)
    }
  }
  for(let i=0;i<6;i++){
    const z=-1-i*2
    if(i<3){
      volume(.72-.111,z-.116,.188,.096)
      // Upper roller reflection retains the shallower film slope.
      volume(.72+.064,z+.162,.139,.067,.398)
    }else volume(.72-.048,z,.299,i===3?.052:.038)
  }
  const geometry=new BufferGeometry()
  geometry.setAttribute('position',new Float32BufferAttribute(pos,3))
  geometry.setAttribute('shaft',new Float32BufferAttribute(ray,4))
  geometry.setAttribute('incline',new Float32BufferAttribute(inclines,1))
  geometry.setIndex(ix)
  const material=dustMaterial()
  material.side=BackSide
  material.name='Air • sunlight through slits'
  const shaft=attribute('shaft','vec4')
  const slope=vec2(attribute('incline','float'),.186)
  const view=positionWorld.sub(cameraPosition)
  const origin=cameraPosition.yz.sub(slope.mul(cameraPosition.x)).sub(shaft.xy)
  const line=view.yz.sub(slope.mul(view.x))
  const len2=max(.000001,dot(line,line))
  const t=clamp(dot(origin,line).negate().div(len2),0,1)
  const q=origin.add(line.mul(t)).div(shaft.z)
  const density=max(0,exp(dot(q,q).mul(-4.67)).sub(.0095))
  const path=clamp(view.length().div(len2.sqrt()),.82,2.41)
  const fade=smoothstep(.18,.90,view.length().mul(t.add(.06)))
  const scatter=density.mul(shaft.w).mul(path).mul(fade)
  material.fragmentNode=vec4(vec3(1,.964,.882).mul(scatter),1)
  const mesh=new Mesh(geometry,material)
  mesh.name='Transfer • six ports / nine light shafts'
  group.add(mesh)
}

export function air(ctx:Stage,transfer:Group,interior:Group) {
  shafts(transfer)
  const clock=uniform(0),lamp=uniform(0)
  let seed=873645
  function random() {
    seed=(Math.imul(seed,1664525)+1013904223)>>>0
    return seed/4294967296
  }
  const pos:number[]=[],params:number[]=[],coords:number[]=[],ix:number[]=[]
  function mote(x:number,y:number,z:number,size:number,light:number){
    const base=pos.length/3
    const phase=random()*Math.PI*2,rate=.27+.51*random()
    for(let j=0;j<4;j++) {
      pos.push(x,y,z)
      params.push(size,light,phase,rate)
      coords.push(j===1||j===2?1:0,j>=2?1:0)
    }
    ix.push(base,base+1,base+2,base,base+2,base+3)
  }
  for(let i=0;i<6;i++){
    for(let j=0;j<129;j++) {
      const u=.115+3.29*random()
      const dy=i<3?(j%3?-.111:.064)+.07*(random()-.5):-.171+.265*random()
      const dz=(i<3?.802:.26)*(random()-.5)
      const shine=j%11===0?2.36:j%3===0?1.12:.438
      const incline=i<3&&j%3===0?.398:.60
      mote(1.8-u,.72-incline*u+dy,-1-2*i-.186*u+dz,.00245+.0041*random(),shine)
    }
  }
  for(let j=0;j<936;j++){
    const z=-.257-random()*49.87
    const lit=z>-13?.063:z>-30?.003:z>-46?.049:.018
    mote((random()-.5)*3.074,(random()-.5)*2.55,z,.0016+.0023*random(),lit*random())
  }
  const geometry=new BufferGeometry()
  geometry.setAttribute('position',new Float32BufferAttribute(pos,3))
  geometry.setAttribute('mote',new Float32BufferAttribute(params,4))
  geometry.setAttribute('uv',new Float32BufferAttribute(coords,2))
  geometry.setIndex(ix)
  const material=dustMaterial()
  material.name='Air • suspended particulates'
  const data=attribute('mote','vec4')
  const phase=data.w.mul(clock).add(data.z)
  const centre=positionLocal.add(vec3(sin(phase.mul(.47)).mul(.092),sin(phase).mul(.059),
    cos(phase.mul(.83)).mul(.087)))
  const range=centre.sub(cameraPosition).length()
  const corner=uv().sub(.5).mul(2)
  const size=max(data.x,min(.006,range.mul(.00112)))
  const displacement=cameraWorldMatrix.mul(vec4(corner.mul(size),0,0)).xyz
  material.positionNode=centre.add(displacement)
  const diff=positionWorld.sub(cameraPosition)
  const forward=cameraWorldMatrix.mul(vec4(0,0,-1,0)).xyz
  const inLamp=smoothstep(.919,.976,dot(forward,diff.normalize())).mul(lamp)
  const gleam=mix(.56,1,sin(phase.mul(1.39)).mul(.5).add(.5))
  const brightness=data.y.add(inLamp.mul(.47)).mul(gleam)
  const softness=max(0,exp(dot(corner,corner).mul(-3.9)).sub(.02))
  const opacity=smoothstep(.06,.364,diff.length()).mul(float(1).sub(smoothstep(3.89,8,diff.length())))
  material.fragmentNode=vec4(vec3(1,.964,.866).mul(brightness).mul(softness),opacity)
  const specks=new Mesh(geometry,material)
  specks.name='Air • drifting dust'
  interior.add(specks)
  return ()=>{
    clock.value=ctx.pilot.clock
    lamp.value=ctx.pilot.lamp?1:0
  }
}

