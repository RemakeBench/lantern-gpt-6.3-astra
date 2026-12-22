import {
  BoxGeometry, BufferGeometry, CatmullRomCurve3, CylinderGeometry, Float32BufferAttribute,
  Group, Material, Matrix3, Matrix4, Mesh, MeshBasicNodeMaterial, MeshStandardNodeMaterial,
  PlaneGeometry, Quaternion, Texture, TubeGeometry, Vector3,
} from 'three/webgpu'
import type { Stage, SurfaceID } from '../stage'

// The station's modular metalwork, using the film's linear paint swatches.
export type V = [number, number, number]
export type UV = [number, number, number, number]
export const sides = [-1, 1]
export const rightAngle = Math.PI / 2
export const white: V = [1,1,1]
export const bone: V = [.61,.60,.51]
export const repair: V = [.38,.445,.431]
export const steel: V = [.28,.302,.322]
export const bright: V = [.59,.612,.654]
export const brass: V = [.63,.367,.158]
export const deck: V = [.066,.094,.108]
export const navy: V = [.034,.054,.068]
export const petrol: V = [.036,.138,.151]
export const canopy: V = [.037,.132,.103]
export const seal: V = [.012,.016,.02]
export const rust: V = [.58,.079,.016]
export const gold: V = [.868,.373,.028]
export const enamel: V = [1.1,.9,.59] // multiplier over the chipped enamel map
export const cable: V = [.033,.046,.048]

function coating(map:Texture|null,metalness:number,roughness:number,shell?:number) {
  const mat = new MeshStandardNodeMaterial({map, vertexColors:true, metalness, roughness})
  mat.name = 'Pressure tube • '+(map?.name || 'unpainted')+(shell === undefined ? '' : ' '+shell)
  if(shell!==undefined) mat.userData.shell=shell
  return mat
}
function emit(name:string) {
  const mat = new MeshBasicNodeMaterial({vertexColors:true})
  mat.name = name
  return mat
}

// Material identity also determines the batch. Keep circuit loads separate from
// the paired surface receivers, which use the shell's directional light maps.
export class Finish {
  metal = coating(null,.42,.35)
  paint = coating(null,.17,.49)
  rubber = coating(null,.04,.69)
  steady = emit('Pilot lights')
  day = emit('Transfer skylights')
  emergency = emit('Emergency circuit')
  garden = emit('Horticulture circuit')
  shell: MeshStandardNodeMaterial[] = []
  private maps = new Map<string,MeshStandardNodeMaterial>()
  constructor(private ctx:Stage){
    for(let i=0;i<4;i++) this.shell.push(coating(null,.2,.5,i))
  }
  surface(map:SurfaceID,face?:number) {
    const key = map+(face??'')
    let mat = this.maps.get(key)
    if(!mat) {
      const fabric=map==='flax', rail=map==='gasket'
      mat=coating(this.ctx.maps[map],fabric?.025:rail?.16:.23,fabric?.82:rail?.41:.53,face)
      this.maps.set(key,mat)
    }
    return mat
  }
}

const cube = new BoxGeometry(), plane = new PlaneGeometry()
const cylinders = new Map<number, CylinderGeometry>()
const yAxis = new Vector3(0,1,0)
const full:UV = [0,0,1,1]
type Batch = {pos:number[], nor:number[], tex:number[], tint:number[], ix:number[]}

function newBatch():Batch {return {pos:[],nor:[],tex:[],tint:[],ix:[]}}

// Counter-clockwise loop, with coincident samples suppressed on circular parts.
// Keep all corners on common angular samples to make concentric window seals.
export function contour(width:number,height:number,radius:number,n=4):V[] {
  const pts:V[]=[]
  const r = Math.min(radius,width/2,height/2)
  for(let quadrant=0;quadrant<4;quadrant++){
    const u=(quadrant===0||quadrant===3?1:-1)*(width/2-r)
    const v=(quadrant<2?1:-1)*(height/2-r)
    for(let k=0;k<=n;k++){
      const angle=(quadrant+k/n)*rightAngle
      pts.push([u+r*Math.cos(angle),v+r*Math.sin(angle),0])
    }
  }
  return pts
}

function roundPart(w:number,h:number,d:number,r:number,border:number,n:number) {
  const geometry=new BufferGeometry()
  const pos:number[]=[],nor:number[]=[],tex:number[]=[],ix:number[]=[]
  const outside=contour(w,h,r,n)
  const hole=border>0
  const inside=hole?contour(w-2*border,h-2*border,Math.max(.00001,r-border),n):[]
  const count=outside.length
  function point(p:V,z:number,nx:number,ny:number,nz:number) {
    pos.push(p[0],p[1],z)
    nor.push(nx,ny,nz)
    tex.push(.5+p[0]/w,.5+p[1]/h)
  }
  function skin(z:number) {
    const start=pos.length/3, normal=Math.sign(z)
    for(const p of outside)point(p,z,0,0,normal)
    if(hole)for(const p of inside)point(p,z,0,0,normal)
    else point([0,0,0],z,0,0,normal)
    for(let i=0;i<count;i++){
      const curr=start+i,next=start+(i+1)%count
      const a=z>0?curr:next,b=z>0?next:curr
      if(hole)ix.push(a,b,b+count,b+count,a+count,a)
      else ix.push(a,b,start+count)
    }
  }
  function edge(points:V[],sign:number){
    for(let i=0;i<count;i++){
      const a=points[i],b=points[(i+1)%count]
      const dx=b[0]-a[0],dy=b[1]-a[1],length=Math.hypot(dx,dy)
      if(length<1e-7)continue
      const nx=sign*dy/length,ny=-sign*dx/length
      const base=pos.length/3
      for(const p of [a,b]) {
        point(p,sign*d/2,nx,ny,0)
        point(p,-sign*d/2,nx,ny,0)
      }
      ix.push(base,base+1,base+2,base+2,base+1,base+3)
    }
  }
  skin(d/2)
  skin(-d/2)
  edge(outside,1)
  if(hole)edge(inside,-1)
  geometry.setAttribute('position',new Float32BufferAttribute(pos,3))
  geometry.setAttribute('normal',new Float32BufferAttribute(nor,3))
  geometry.setAttribute('uv',new Float32BufferAttribute(tex,2))
  geometry.setIndex(ix)
  return geometry
}

// Accumulate indexed primitives in the station frame. A single mesh per finish
// and compartment replaces the thousands of individual brackets and fasteners.
export class Kit {
  group = new Group()
  private data = new Map<Material,Batch>()
  private local = new Matrix4()
  private model = new Matrix4()
  private normal = new Matrix3()
  private temp = new Vector3()
  private part = new Matrix4()
  private parts = new Map<string,BufferGeometry>()
  private axis = new Vector3()
  private rotate = new Quaternion()
  private absolute = new Vector3()
  private scale = new Vector3()
  constructor(readonly f:Finish, parent:Group, name:string){
    this.group.name=name
    parent.add(this.group)
  }
  // Local XY faces +Z. A +90 degree yaw points an assembly toward starboard.
  at(p:V,yaw:number,build:()=>void,pitch=0,roll=0) {
    const saved=this.local
    const scope=new Matrix4().makeRotationY(yaw)
    if(pitch)scope.multiply(this.part.makeRotationX(pitch))
    if(roll)scope.multiply(this.part.makeRotationZ(roll))
    scope.setPosition(p[0],p[1],p[2])
    this.local=scope.premultiply(saved)
    build()
    this.local=saved
  }
  private write(g:BufferGeometry,mat:Material,tint:V,uv:UV=full) {
    let b=this.data.get(mat)
    if(!b){b=newBatch();this.data.set(mat,b)}
    const matrix=this.model.multiplyMatrices(this.local,this.part)
    const normalMatrix=this.normal.getNormalMatrix(matrix)
    const {position:pos,normal:nor,uv:tex}=g.attributes,points=b.pos.length/3
    const v=this.temp
    for(let i=0;i<pos.count;i++){
      v.set(pos.getX(i),pos.getY(i),pos.getZ(i)).applyMatrix4(matrix)
      b.pos.push(v.x,v.y,v.z)
      v.set(nor.getX(i),nor.getY(i),nor.getZ(i)).applyNormalMatrix(normalMatrix)
      b.nor.push(v.x,v.y,v.z)
      b.tex.push(uv[0]+tex.getX(i)*uv[2],uv[1]+tex.getY(i)*uv[3])
      b.tint.push(tint[0],tint[1],tint[2])
    }
    if(g.index) {
      const index=g.index.array
      for(let i=0;i<index.length;i++)b.ix.push(points+index[i])
    } else for(let i=0;i<pos.count;i++)b.ix.push(points+i)
  }
  box(p:V,size:V,tint:V,mat:Material=this.f.paint,uv:UV=full) {
    this.part.makeScale(...size).setPosition(...p)
    this.write(cube,mat,tint,uv)
  }
  face(p:V,w:number,h:number,mat:Material,tint:V=white,uv:UV=full) {
    this.part.makeScale(w,h,1).setPosition(...p)
    this.write(plane,mat,tint,uv)
  }
  private rounded(p:V,size:V,r:number,lip:number,tint:V,mat:Material,n:number,uv:UV) {
    const key=size.join('/')+'/'+r+'/'+lip+'/'+n
    let shape=this.parts.get(key)
    if(!shape) {
      shape=roundPart(size[0],size[1],size[2],r,lip,n)
      this.parts.set(key,shape)
    }
    this.part.makeTranslation(...p)
    this.write(shape,mat,tint,uv)
  }
  plate(p:V,size:V,r:number,tint:V,mat:Material=this.f.paint,n=3,uv:UV=full) {
    this.rounded(p,size,r,0,tint,mat,n,uv)
  }
  rim(p:V,size:V,r:number,lip:number,tint:V,mat:Material=this.f.metal,n=6) {
    this.rounded(p,size,r,lip,tint,mat,n,full)
  }
  rod(a:V,b:V,r:number,tint:V,mat:Material=this.f.metal,n=10,uv:UV=full) {
    let cylinder=cylinders.get(n)
    if(!cylinder) {
      cylinder=new CylinderGeometry(1,1,1,n)
      cylinders.set(n,cylinder)
    }
    const dir=this.axis.set(b[0]-a[0],b[1]-a[1],b[2]-a[2])
    const distance=dir.length()
    if(distance<1e-7)return
    this.absolute.set(a[0]+dir.x/2,a[1]+dir.y/2,a[2]+dir.z/2)
    this.rotate.setFromUnitVectors(yAxis,dir.normalize())
    this.part.compose(this.absolute,this.rotate,this.scale.set(r,distance,r))
    this.write(cylinder,mat,tint,uv)
  }
  hose(path:V[],radius:number,tint:V,mat:Material=this.f.rubber,n=8,steps=14) {
    const line=new CatmullRomCurve3(path.map(([x,y,z])=>new Vector3(x,y,z)))
    const g=new TubeGeometry(line,steps,radius,n,false)
    this.part.identity()
    this.write(g,mat,tint)
  }
  bolt(x:number,y:number,z:number,r=.011) {
    this.rod([x,y,z],[x,y,z+.18*r],r*1.24,seal,this.f.rubber,9)
    this.rod([x,y,z+.18*r],[x,y,z+.48*r],r,bright,this.f.metal,6)
    this.rod([x,y,z+.48*r],[x,y,z+.5*r],r*.42,navy,this.f.metal,6)
  }
  // Labels and plant names use the two padded strip atlases in cargo/.
  sign(p:V,row:number,w:number,plants=false,h=w*.144) {
    const [x,y,z]=p, pad=2/2048
    this.box([x,y,z-.009],[w+.016,h+.016,.018],navy)
    this.face([x,y,z+.0007],w,h,this.f.surface(plants?'plants':'labels'),white,
      [pad,(7-row)/8+pad,1-2*pad,1/8-2*pad])
  }
  finish() {
    for(const [mat,b] of this.data){
      const g=new BufferGeometry()
      g.setAttribute('position',new Float32BufferAttribute(b.pos,3))
      g.setAttribute('normal',new Float32BufferAttribute(b.nor,3))
      g.setAttribute('uv',new Float32BufferAttribute(b.tex,2))
      g.setAttribute('color',new Float32BufferAttribute(b.tint,3))
      g.setIndex(b.ix)
      const mesh=new Mesh(g,mat)
      mesh.name=this.group.name+' / '+mat.name
      mesh.matrixAutoUpdate=false
      this.group.add(mesh)
    }
    this.data.clear()
    this.parts.clear()
    return this.group
  }
}

