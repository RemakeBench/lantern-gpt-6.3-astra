import {
  BufferGeometry, Color, Euler, Float32BufferAttribute, Matrix4, Mesh, MeshBasicNodeMaterial,
  MeshStandardNodeMaterial, Quaternion, Vector3, type Object3D, type Texture,
} from 'three/webgpu'
import { attribute, smoothstep, texture } from 'three/tsl'
import type { Stage } from '../stage'

export type Pair = [number,number]
export type Point = [number,number,number]
type Tone = number|Point
type Profile = Pair[]
type Finish = 'metal'|'lamp'|'cameraShell'|'badge'|'gasket'|'control'|'letter'
type Vertex = {x:number,y:number,nx:number,ny:number}
const white=0xffffff
export const rubber=0x181c21, coal=0x2c333d, iron=0x50575f, steel=0x9ba0a5
export const petrol=0x2a6565, brass=0x955e36, ivory=0xd3c9af, oxide=0x5d4136
export const honey:Point=[2.86,1.3,.29], cool:Point=[1.7,3.1,3.97]
const corner=(x:number,y:number):Pair=>[x,y]
export function rect(x:number,y:number,w:number,h:number) {
  const u=w*.5,v=h*.5
  return [corner(x-u,y-v),corner(x+u,y-v),corner(x+u,y+v),corner(x-u,y+v)]
}

// Rounded pressure seats follow the same construction as the original
// cockpit. Offset the two edges, find the arc centre, then sweep the normals.
function contour(points:Pair[],radius:number,steps:number):Vertex[] {
  const rim:Vertex[]=[]
  for(let i=0;i<points.length;i++) {
    const [x,y]=points[i], [a,b]=points[(i+points.length-1)%points.length]
    const [c,d]=points[(i+1)%points.length]
    const t=Math.atan2(y-b,x-a)+Math.PI*.5
    const turn=Math.atan2(d-y,c-x)+Math.PI*.5-t
    const angle=Math.atan2(Math.sin(turn),Math.cos(turn))
    const advance=radius/Math.cos(angle*.5)
    const mx=x+Math.cos(t+angle*.5)*advance,my=y+Math.sin(t+angle*.5)*advance
    for(let k=0;k<=steps;k++) {
      const nx=Math.cos(t+angle*k/steps),ny=Math.sin(t+angle*k/steps)
      rim.push({x:mx-radius*nx,y:my-radius*ny,nx,ny})
    }
  }
  return rim
}

class Parts {
  private readonly p:number[]=[]
  private readonly n:number[]=[]
  private readonly uv:number[]=[]
  private readonly rgb:number[]=[]
  private readonly faces:number[]=[]
  get length(){return this.p.length/3}
  vertex(pos:Vector3,normal:Vector3,tint:Color,u=0,v=0) {
    this.p.push(pos.x,pos.y,pos.z)
    this.n.push(normal.x,normal.y,normal.z)
    this.uv.push(u,v)
    this.rgb.push(tint.r,tint.g,tint.b)
  }
  tri(a:number,b:number,c:number){this.faces.push(a,b,c)}
  quad(a:number,b:number,c:number,d:number){this.faces.push(a,b,c,c,d,a)}
  geometry() {
    const g=new BufferGeometry()
    g.setAttribute('position',new Float32BufferAttribute(this.p,3))
    g.setAttribute('normal',new Float32BufferAttribute(this.n,3))
    g.setAttribute('uv',new Float32BufferAttribute(this.uv,2))
    g.setAttribute('color',new Float32BufferAttribute(this.rgb,3))
    g.setIndex(this.faces)
    return g
  }
}

/** Millimetres. Fixed parts are joined by surface, including the chamfers,
 * clamp screws and lenses, so detail doesn't cost an extra draw per fitting. */
export class Machine {
  private readonly stocks = new Map<Finish,Parts>()
  private readonly pos=new Vector3()
  private readonly normal=new Vector3()
  private readonly tint=new Color()
  private pose=new Matrix4()

  at(x:number,y:number,z:number,rx:number,ry:number,rz:number,action:()=>void) {
    const prior=this.pose
    const m=new Matrix4().makeRotationFromEuler(new Euler(rx,ry,rz,'YXZ'))
    this.pose=m.setPosition(x,y,z).premultiply(prior)
    action()
    this.pose=prior
  }

  private set(stock:Finish,color:Tone) {
    if(typeof color==='number')this.tint.setHex(color)
    else this.tint.setRGB(...color)
    let batch=this.stocks.get(stock)
    if(!batch) {
      batch=new Parts()
      this.stocks.set(stock,batch)
    }
    return batch
  }
  private point(parts:Parts,x:number,y:number,z:number,nx:number,ny:number,nz:number,u=0,v=0) {
    this.pos.set(x,y,z).applyMatrix4(this.pose)
    this.normal.set(nx,ny,nz).transformDirection(this.pose)
    parts.vertex(this.pos,this.normal,this.tint,u,v)
  }

  private sweep(rim:Vertex[],profile:Profile,parts:Parts) {
    for(let j=1;j<profile.length;j++) {
      const [t0,z0]=profile[j-1], [t1,z1]=profile[j]
      // Front faces advance inward. Split all hard edges around the profile,
      // keep the normal continuous through the rounded corners of the seat.
      const base=parts.length, n=z0-z1, nz=t1-t0
      for(let i=0;i<rim.length;i++) {
        const {x,y,nx,ny}=rim[i]
        this.point(parts,x+t0*nx,y+t0*ny,z0,n*nx,n*ny,nz)
        this.point(parts,x+t1*nx,y+t1*ny,z1,n*nx,n*ny,nz)
        const a=base+2*i,b=base+2*((i+1)%rim.length)
        parts.quad(a,b,b+1,a+1)
      }
    }
  }

  rim(points:Pair[],radius:number,path:Profile,color:Tone,steps=5) {
    this.sweep(contour(points,radius,steps),path,this.set('metal',color))
  }

  // z is the front face. Rear faces are hidden by the backing stock.
  plate(x:number,y:number,z:number,w:number,h:number,d:number,r:number,bevel:number,color:Tone,stock:Finish='metal') {
    const target=this.set(stock,color)
    const outline=contour(rect(x,y,w,h),r,r>=5?4:2)
    const path:Profile=[[0,z-d],[0,z-bevel]]
    if(bevel>0)path.push([bevel,z])
    this.sweep(outline,path,target)
    const start=target.length
    for(const p of outline) {
      this.point(target,p.x+bevel*p.nx,p.y+bevel*p.ny,z,0,0,1)
    }
    for(let j=2;j<outline.length;j++)target.tri(start,start+j-1,start+j)
  }

  // Crop bounds are in top-to-bottom image coordinates.
  decal(x:number,y:number,z:number,w:number,h:number,map:Finish,u=0,v=0,right=1,bottom=1,color:Tone=white) {
    const target=this.set(map,color),start=target.length
    this.point(target,x-w*.5,y-h*.5,z,0,0,1,u,1-bottom)
    this.point(target,x+w*.5,y-h*.5,z,0,0,1,right,1-bottom)
    this.point(target,x+w*.5,y+h*.5,z,0,0,1,right,1-v)
    this.point(target,x-w*.5,y+h*.5,z,0,0,1,u,1-v)
    target.quad(start,start+1,start+2,start+3)
  }

  tube(a:Point,b:Point,r:number,end:number,color:Tone,count=10,cap=true,stock:Finish='metal') {
    const target=this.set(stock,color)
    const axis=new Vector3(b[0]-a[0],b[1]-a[1],b[2]-a[2])
    const length=axis.length()
    if(!length)return
    axis.multiplyScalar(1/length)
    const rot=new Quaternion().setFromUnitVectors(new Vector3(0,0,1),axis)
    const prior=this.pose
    this.pose=new Matrix4().makeRotationFromQuaternion(rot).setPosition(...a).premultiply(prior)
    const base=target.length, dz=(r-end)/length
    for(let i=0;i<count;i++) {
      const theta=i*2*Math.PI/count, x=Math.cos(theta),y=Math.sin(theta)
      this.point(target,r*x,r*y,0,x,y,dz)
      this.point(target,end*x,end*y,length,x,y,dz)
      const u=base+i*2,v=base+((i+1)%count)*2
      target.quad(u,v,v+1,u+1)
    }
    if(cap) {
      const top=target.length
      for(let i=0;i<count;i++) {
        const theta=i*2*Math.PI/count
        this.point(target,Math.cos(theta)*end,Math.sin(theta)*end,length,0,0,1)
        if(i>=2)target.tri(top,top+i-1,top+i)
      }
    }
    this.pose=prior
  }

  bolt(x:number,y:number,z:number,r:number) {
    this.tube([x,y,z-.14*r],[x,y,z+.09*r],r*1.35,r*1.16,rubber,10)
    this.tube([x,y,z+.08*r],[x,y,z+.46*r],r,r*.83,steel,6)
    this.tube([x,y,z+.465*r],[x,y,z+.48*r],r*.4,r*.41,rubber,6)
  }

  fasten(x:number,y:number,z:number,w:number,h:number,r:number) {
    for(const [a,b] of rect(x,y,w,h))this.bolt(a,b,z,r)
  }

  install(ctx:Stage,parent:Object3D,name:string,labels?:Texture) {
    for(const [kind,batch] of this.stocks) {
      const geo=batch.geometry()
      const map=kind==='letter'?labels:kind==='lamp'||kind==='metal'?null:ctx.maps[kind]
      const basic=kind==='lamp'||kind==='letter'
      const paint=basic?new MeshBasicNodeMaterial({map,vertexColors:true}):
        new MeshStandardNodeMaterial({
          vertexColors:true,map,roughness:kind==='badge'?.83:.424,
          metalness:kind==='metal'?.395:kind==='badge'?.02:.22,
          alphaTest:kind==='badge'?.4:0,
        })
      if(paint instanceof MeshStandardNodeMaterial) {
        if(map) {
          const color=texture(map).rgb
          paint.emissiveNode=kind==='control'?
            color.mul(smoothstep(.6,.91,color.r).mul(1.55).add(.16)):color.mul(.13)
        } else paint.emissiveNode=attribute('color','vec3').mul(.085)
      }
      const mesh=new Mesh(geo,paint)
      mesh.name=name+' • '+kind
      parent.add(mesh)
    }
  }
}
