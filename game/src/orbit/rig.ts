import { BufferGeometry, Float32BufferAttribute, Group, Mesh, MeshBasicNodeMaterial, MeshStandardNodeMaterial, Vector3 } from 'three/webgpu'

export const tau=2*Math.PI
export type Tint = [number,number,number]
// Linear film palette. Bulk painted and machined surfaces come from the GLBs.
export const pearl:Tint=[.73,.694,.641], slate:Tint=[.17,.208,.235], ink:Tint=[.037,.048,.062]
export const steel:Tint=[.43,.441,.475], silver:Tint=[.72,.73,.724], tar:Tint=[.009,.012,.018]
export const copper:Tint=[.575,.228,.113], gold:Tint=[.83,.468,.079]
export const frost:Tint=[7.3,9.7,11.8], fire:Tint=[12,4.35,.36], green:Tint=[.48,9.4,5.8], red:Tint=[8.3,.29,.074]

export function v(x=0,y=0,z=0) { return new Vector3(x,y,z) }
export function radial(r:number,theta:number,z=0,side=0) {
  return v(r*Math.cos(theta)-side*Math.sin(theta),r*Math.sin(theta)+side*Math.cos(theta),z)
}
export const Z=v(0,0,1)
export function between(a:Vector3,b:Vector3,t:number) { return a.clone().lerp(b,t) }

// The station.cpp convention, with one indexed draw for all metalwork in
// an assembly. Nearly all the parts are thin enough to be sub-pixel in orbit.
export class Kit {
  readonly p:number[]=[]
  readonly n:number[]=[]
  readonly c:number[]=[]
  readonly index:number[]=[]
  vertex(p:Vector3,n:Vector3,tone:Tint){
    this.p.push(p.x,p.y,p.z)
    this.n.push(n.x,n.y,n.z)
    this.c.push(tone[0],tone[1],tone[2])
  }
  quad(a:number,b:number,c:number,d:number) {
    this.index.push(a,b,c,c,d,a)
  }
  face(a:Vector3,b:Vector3,c:Vector3,d:Vector3,tone:Tint){
    const n=v().subVectors(b,a).cross(v().subVectors(c,a)).normalize()
    const i=this.p.length/3
    this.vertex(a,n,tone); this.vertex(b,n,tone); this.vertex(c,n,tone); this.vertex(d,n,tone)
    this.quad(i,i+1,i+2,i+3)
  }
  // Dimensions are radial, tangential and axial before rotation.
  block(p:Vector3,w:number,h:number,d:number,tone:Tint,a=0) {
    const corner=(x:number,y:number,z:number)=>radial(x*w*.5,a,z*d*.5,y*h*.5).add(p)
    const A=corner(-1,-1,-1),B=corner(1,-1,-1),C=corner(1,1,-1),D=corner(-1,1,-1)
    const E=corner(-1,-1,1),F=corner(1,-1,1),G=corner(1,1,1),H=corner(-1,1,1)
    this.face(A,D,C,B,tone);this.face(E,F,G,H,tone)
    this.face(A,B,F,E,tone);this.face(B,C,G,F,tone)
    this.face(C,D,H,G,tone);this.face(D,A,E,H,tone)
  }
  tube(a:Vector3,b:Vector3,r:number,tone:Tint,count=6,end=r,caps=false) {
    const axis=v().subVectors(b,a)
    const length=axis.length()
    if (length<1e-5) return
    axis.divideScalar(length)
    const x=v().crossVectors(Math.abs(axis.z)>.93?v(0,1,0):Z,axis).normalize()
    const y=v().crossVectors(axis,x),start=this.p.length/3
    const p=v(),n=v(),d=v()
    for (let j=0;j<count;j++) {
      const angle=j*tau/count
      d.copy(x).multiplyScalar(Math.cos(angle)).addScaledVector(y,Math.sin(angle))
      n.copy(d).addScaledVector(axis,(r-end)/length).normalize()
      this.vertex(p.copy(a).addScaledVector(d,r),n,tone)
      this.vertex(p.copy(b).addScaledVector(d,end),n,tone)
      const m=start+j*2,q=start+((j+1)%count)*2
      this.quad(m,q,q+1,m+1)
    }
    if (caps) {
      const base=this.p.length/3,back=axis.clone().negate()
      for (let j=0;j<count;j++) {
        this.vertex(p.fromArray(this.p,(start+j*2)*3),back,tone)
        this.vertex(p.fromArray(this.p,(start+j*2+1)*3),axis,tone)
        if (j>=2) {
          const k=base+2*j
          this.index.push(base,k,k-2,base+1,k-1,k+1)
        }
      }
    }
  }
  disc(z:number,r:number,length:number,tone:Tint,end=r,x=0,y=0,count=32) {
    this.tube(v(x,y,z-length*.5),v(x,y,z+length*.5),r,tone,count,end,true)
  }
  bead(z:number,r:number,gauge:number,tone:Tint,sides=96,segments=6) {
    const base=this.p.length/3
    for (let j=0;j<sides;j++){
      const a=tau*j/sides, c=radial(r,a,z)
      for(let k=0;k<segments;k++){
        const angle=tau*k/segments,n=radial(Math.cos(angle),a,Math.sin(angle))
        this.vertex(c.clone().addScaledVector(n,gauge),n,tone)
        const f=base+j*segments, h=base+((j+1)%sides)*segments, q=(k+1)%segments
        this.quad(f+k,h+k,h+q,f+q)
      }
    }
  }
  build(group:Group,name:string,light=false){
    const geo=new BufferGeometry()
    geo.setAttribute('position',new Float32BufferAttribute(this.p,3))
    geo.setAttribute('normal',new Float32BufferAttribute(this.n,3))
    geo.setAttribute('color',new Float32BufferAttribute(this.c,3))
    geo.setIndex(this.index)
    geo.computeBoundingSphere()
    const paint=light?new MeshBasicNodeMaterial({vertexColors:true}):
      new MeshStandardNodeMaterial({vertexColors:true,metalness:.51,roughness:.38})
    const mesh=new Mesh(geo,paint)
    mesh.name=name
    group.add(mesh)
    return mesh
  }
}
