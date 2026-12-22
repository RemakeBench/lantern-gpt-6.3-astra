import {
  Box3, BufferAttribute, BufferGeometry, Color, Float32BufferAttribute, Frustum, Group, InstancedMesh,
  Matrix4, Mesh, MeshStandardMaterial, MeshStandardNodeMaterial, Vector3,
} from 'three/webgpu'
import {
  abs, attribute, cos, dot, exp, float, fract, normalize, normalWorld, positionLocal,
  positionWorld, sin, smoothstep, uniform, vec3,
} from 'three/tsl'
import { MeshoptDecoder } from 'three/addons/libs/meshopt_decoder.module.js'
import detail from './detail.bin?url&inline'
import type { Stage } from '../stage'
import { sprayHit } from '../motion/spray'
import type { V } from './kit'

const models = ['passage3','rib3','current3','greens3','harvest3'] as const
type Module = typeof models[number]
type Variant = Module|'basil'
type Piece = {matrix:Matrix4,bounds:Box3,colour:Color,centre:Vector3,level:number}
type Bin = {group:Group,name:Variant,side?:number,parts:Piece[],batches:InstancedMesh[]}

// Detail levels share vertex buffers and original texture maps with the source.
// These are the two additional index streams per model from buildtools/hull/.
function indices(){
  const raw=atob(detail.slice(detail.indexOf(',')+1))
  const bytes=new Uint8Array(raw.length)
  for(let i=0;i<raw.length;i++)bytes[i]=raw.charCodeAt(i)
  const view=new DataView(bytes.buffer)
  const sets=new Map<Module,{vertices:number,indices:BufferAttribute}[]>()
  let at=0
  for(const id of models){
    const frames=[]
    for(let i=0;i<2;i++){
      const vertices=view.getUint32(at,true), count=view.getUint32(at+4,true)
      const length=view.getUint32(at+8,true)
      at+=12
      const target=new Uint16Array(count)
      MeshoptDecoder.decodeIndexBuffer(new Uint8Array(target.buffer),count,2,bytes.subarray(at,at+length))
      frames.push({vertices,indices:new BufferAttribute(target,1)})
      at+=length
    }
    sets.set(id,frames)
  }
  return sets
}

// The model is a single mesh. Mask by the three growth envelopes, measured
// in Tripo's original metre-high rack. Exclude the legs, crosses and tray lips.
function leaves(name:Module,geometry:BufferGeometry){
  const p=geometry.attributes.position
  const weights=new Float32Array(p.count)
  for(let i=0;i<p.count;i++){
    const y=p.getY(i)
    if(name==='harvest3') {
      weights[i]=Math.pow(Math.min(1,Math.max(0,(y+.24)/.72)),1.24)
    }else if(Math.abs(p.getX(i))<.138&&Math.abs(p.getZ(i))<.334) {
      if(y>-.376&&y<-.30) weights[i]=Math.min(.42,(y+.376)*12)
      if(y>-.054&&y<.109) weights[i]=Math.min(1,(y+.054)*8.4)
      if(y>.266&&y<.372) weights[i]=Math.min(.62,(y-.266)*8.2)
    }
  }
  geometry.setAttribute('flex',new Float32BufferAttribute(weights,1))
}

// The GLB includes full-height wrapping polygons over the upper and lower
// beds. Cut just these broad vertical spans from each index stream. Preserve
// the posts, feet, root baskets and the original textured crop geometry.
function splitRack(source:BufferGeometry,herb:boolean) {
  const g=new BufferGeometry()
  const p=source.attributes.position, index=source.index!
  const selected:number[]=[]
  const span=(a:number,b:number,c:number)=>Math.max(a,b,c)-Math.min(a,b,c)
  const crop=(i:number)=>p.getY(i)>-.058&&p.getY(i)<.075&&p.getX(i)<0&&
    p.getX(i)>-.138&&p.getZ(i)<-.238
  for(let i=0;i<index.count;i+=3){
    const a=index.getX(i),b=index.getX(i+1),c=index.getX(i+2)
    if(herb){
      if(!crop(a)||!crop(b)||!crop(c))continue
    }else{
      const h=span(p.getY(a),p.getY(b),p.getY(c))
      const d=span(p.getX(a),p.getX(b),p.getX(c))
      const w=span(p.getZ(a),p.getZ(b),p.getZ(c))
      if(h>.203&&Math.max(d,w)>.112)continue
    }
    selected.push(a,b,c)
  }
  for(const [name,buffer] of Object.entries(source.attributes))g.setAttribute(name,buffer)
  g.setIndex(selected)
  return g
}

// The upper slit picks up a reflection from the blind's silver roller. Its
// slope and occluding end stops are common to the beam geometry and glint.
function reflectedSun(){
  const p=positionWorld,t=float(1.8).sub(p.x)
  const local=fract(p.z.add(t.mul(.186)).mul(.5)).sub(.5).mul(2)
  const y=abs(p.y.add(t.mul(.398)).sub(.792))
  const height=smoothstep(.045,.114,y).oneMinus()
  const width=smoothstep(.421,.48,abs(local.sub(.028))).oneMinus()
  const stop=smoothstep(.009,.034,abs(local.add(.268)))
  const reach=smoothstep(6.22,6.58,p.z.negate()).oneMinus()
  const incidence=dot(normalWorld,normalize(vec3(1,.398,.186))).saturate()
  return vec3(4.46,4.19,3.842).mul(height).mul(width).mul(stop).mul(reach).mul(incidence)
}

export class Fixtures {
  private groups:Bin[]=[]
  private library=new Map<Variant,{levels:BufferGeometry[],material:MeshStandardMaterial}>()
  private clock=uniform(0)
  private jet=uniform(new Vector3())
  private strength=uniform(0)
  private view=new Matrix4()
  private frustum=new Frustum()
  private unit=new Vector3(1,1,1)
  triangles=0
  constructor(private ctx:Stage){
    const detail=indices()
    for(const name of models) {
      const source=ctx.source(name).getObjectByProperty('isMesh',true) as Mesh<BufferGeometry,MeshStandardMaterial>
      const original=name==='rib3'?source.geometry.clone():source.geometry
      if(name==='rib3'){
        // Slide the round pad at the rear upper-left corner and its mounting
        // pin outboard onto the jamb. As supplied it overhangs the suit path.
        const p=original.attributes.position
        for(let i=0;i<p.count;i++) {
          const x=p.getX(i),y=p.getY(i),z=p.getZ(i)
          if(x>-.136&&x<-.12&&y>.248&&y<.346&&z>.238&&z<.338)p.setZ(i,z+.085)
        }
      }
      if(name==='greens3'||name==='harvest3') leaves(name,original)
      original.computeBoundingBox()
      const levels=[original]
      for(const frame of detail.get(name)!) {
        if(frame.vertices!==original.attributes.position.count)throw Error('Repack the detail levels for '+name)
        const g=new BufferGeometry()
        for(const [key,attribute] of Object.entries(original.attributes))g.setAttribute(key,attribute)
        g.setIndex(frame.indices)
        levels.push(g)
      }
      if(name==='greens3') {
        this.library.set('basil',{levels:levels.map(g=>splitRack(g,true)),material:source.material})
        this.library.set(name,{levels:levels.map(g=>splitRack(g,false)),material:source.material})
      }else this.library.set(name,{levels,material:source.material})
    }
  }
  // ctx.place supplies the exact measured Tripo orientation, centring and scale.
  put(group:Group,name:Module,p:V,size:V,yaw=0,side?:number,tint:V=[1,1,1]){
    let bin=this.groups.find(b=>b.group===group&&b.name===name&&b.side===side)
    if(!bin){
      bin={group,name,side,parts:[],batches:[]}
      this.groups.push(bin)
    }
    const model=this.ctx.place(name,new Group(),{x:size[0],y:size[1],z:size[2]},p,yaw)
    model.updateMatrixWorld(true)
    const shape=model.getObjectByProperty('isMesh',true) as Mesh
    const matrix=shape.matrixWorld.clone()
    if(!shape.geometry.boundingBox)shape.geometry.computeBoundingBox()
    const bounds=shape.geometry.boundingBox!.clone().applyMatrix4(matrix).expandByScalar(.062)
    bin.parts.push({matrix,bounds,colour:new Color(...tint),centre:new Vector3(...p),level:0})
  }
  // Each cutting is taken from one of the living middle tray plants in
  // greens3. Vary azimuth, spacing, colour, height and position in the mist.
  herb(group:Group,p:V,w:number,h:number,yaw:number,tint:V){
    let bin=this.groups.find(b=>b.group===group&&b.name==='basil')
    if(!bin){
      bin={group,name:'basil',parts:[],batches:[]}
      this.groups.push(bin)
    }
    const matrix=new Matrix4().makeTranslation(...p)
      .multiply(new Matrix4().makeRotationY(yaw)).scale(new Vector3(w/.092,h/.12,w/.081))
      .multiply(new Matrix4().makeTranslation(.067,.058,.286))
    const centre=new Vector3(p[0],p[1]+h*.5,p[2])
    const bounds=new Box3().setFromCenterAndSize(centre,new Vector3(w*1.51,h+.095,w*1.51))
    bin.parts.push({matrix,centre,bounds,colour:new Color(...tint),level:0})
  }
  finish(){
    const local=positionLocal
    // All instance transforms are applied before positionNode, so the same
    // wave can move a whole branch without bending its rack or planter.
    const delta=local.sub(this.jet)
    const proximity=exp(dot(delta,delta).mul(-8.6)).mul(this.strength)
    const phase=local.z.mul(8.4).add(local.x.mul(5.1)).add(local.y.mul(2.9))
    const slow=phase.add(this.clock.mul(1.57))
    const fast=phase.mul(1.46).add(this.clock.mul(8.8))
    const wind=vec3(sin(slow),cos(slow.mul(.78)).mul(.37),cos(slow.mul(1.13))).mul(.006)
    const spray=vec3(cos(fast).mul(.51).add(.8),sin(fast).mul(.55),sin(fast.mul(.74)))
      .mul(.044).mul(proximity)
    const sway=local.add(wind.add(spray).mul(attribute('flex','float')))
    for(const bin of this.groups){
      const {name,side,parts}=bin
      const {levels,material:m}=this.library.get(name)!
      const material=new MeshStandardNodeMaterial({
        color:m.color,map:m.map,metalness:m.metalness,metalnessMap:m.metalnessMap,
        normalMap:m.normalMap,normalScale:m.normalScale,roughness:m.roughness,
        roughnessMap:m.roughnessMap,side:m.side,
      })
      material.name='Tripo • '+name
      if(side!==undefined) material.userData.shell=side
      if(name==='passage3')material.lightMapNode=reflectedSun()
      if(name==='greens3'||name==='harvest3'||name==='basil')material.positionNode=sway
      if(name==='basil'||name==='harvest3') {
        // Warm transmissive fill from each diffuser reaches the underside.
        material.lightMapNode=vec3(.72,.81,.49)
        material.metalness=0
      }
      for(const geometry of levels){
        const batch=new InstancedMesh(geometry,material,parts.length)
        batch.name=name+' • '+bin.batches.length
        batch.frustumCulled=false
        batch.visible=false
        for(let i=0;i<parts.length;i++){
          batch.setMatrixAt(i,parts[i].matrix)
          batch.setColorAt(i,parts[i].colour)
        }
        bin.batches.push(batch)
        bin.group.add(batch)
      }
    }
  }
  update(){
    const {camera,pilot,options}=this.ctx
    const hit=sprayHit.get(this.ctx)
    this.clock.value=pilot.clock
    this.strength.value=hit?.strength??0
    if(hit)this.jet.value.copy(hit.point)
    this.view.compose(pilot.eye,pilot.attitude,this.unit).invert().premultiply(camera.projectionMatrix)
    this.frustum.setFromProjectionMatrix(this.view,camera.coordinateSystem,camera.reversedDepth)
    const quality=options.quality==='low'?.66:options.quality==='medium'?.83:1
    this.triangles=0
    for(const {group,parts,batches,name} of this.groups){
      if(!group.visible) continue
      for(const mesh of batches) mesh.count=0
      const range=(name==='harvest3'?.8:name==='basil'?.575:1)*quality
      for(const piece of parts){
        if(!this.frustum.intersectsBox(piece.bounds))continue
        const distance=pilot.eye.distanceTo(piece.centre)/range
        const near=piece.level===0?4:3.62,far=piece.level===2?8.1:8.65
        piece.level=distance<near?0:distance<far?1:2
        const mesh=batches[piece.level]
        mesh.setMatrixAt(mesh.count,piece.matrix)
        mesh.setColorAt(mesh.count++,piece.colour)
      }
      for(const mesh of batches){
        mesh.visible=mesh.count>0
        if(!mesh.visible)continue
        mesh.instanceColor!.needsUpdate=true
        mesh.instanceMatrix.needsUpdate=true
        this.triangles+=mesh.geometry.index!.count*mesh.count/3
      }
    }
  }
}

