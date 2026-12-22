/**
 * Numeric survey of existing static Tripo meshes.
 * Run in game/ with node buildtools/pack-axis.mjs [asset] [yawDegrees].
 * Yaw is a right-handed rotation about +Y. No image projection or rendering.
 */
import {NodeIO} from '@gltf-transform/core'
import {ALL_EXTENSIONS} from '@gltf-transform/extensions'
import sharp from 'sharp'
import {readdirSync} from 'node:fs'
import {Vector3,Matrix4} from 'three'

sharp.concurrency(1)
const io=new NodeIO().registerExtensions(ALL_EXTENSIONS)
const [which,angle]=process.argv.slice(2)
const degree=Math.PI/180
const fmt=x=>x.toFixed(4)
const fixed=p=>p.toArray().map(fmt).join(',')
for (const file of readdirSync('higgsfield')) {
  if(!file.endsWith('.glb') || /^(keeper|suit)/.test(file) || which && file!==which+'.glb') continue
  const doc=await io.read('higgsfield/'+file)
  const nodes=doc.getRoot().listNodes().filter(n=>n.getMesh())
  if(doc.getRoot().listSkins().length || doc.getRoot().listAnimations().length) continue
  const points=[],bins=Array(360).fill(0)
  const a=new Vector3(), b=new Vector3(), c=new Vector3(), center=new Vector3(), normal=new Vector3()
  for (const node of nodes) for(const prim of node.getMesh().listPrimitives()) {
    const map=prim.getMaterial()?.getBaseColorTexture()
    const width=1024
    const rgb=await sharp(map.getImage()).resize(width,width).removeAlpha().raw().toBuffer()
    const m=new Matrix4().fromArray(node.getWorldMatrix())
    const p=prim.getAttribute('POSITION'),uv=prim.getAttribute('TEXCOORD_0'),ids=prim.getIndices().getArray()
    const tmp=[]
    for(let i=0;i<ids.length;i+=3) {
      a.fromArray(p.getElement(ids[i],tmp)).applyMatrix4(m)
      b.fromArray(p.getElement(ids[i+1],tmp)).applyMatrix4(m)
      c.fromArray(p.getElement(ids[i+2],tmp)).applyMatrix4(m)
      center.copy(a).add(b).add(c).multiplyScalar(1/3)
      normal.crossVectors(b.sub(a),c.sub(a))
      const area=normal.length()/2
      if(area<1e-12) continue
      normal.normalize()
      const heading=Math.round(-Math.atan2(normal.x,normal.z)/degree)
      if(Math.abs(normal.y)<.14) bins[(heading+360)%360]+=area
      let u=0,v=0
      for(let j=0;j<3;j++){uv.getElement(ids[i+j],tmp);u+=tmp[0]/3;v+=tmp[1]/3}
      const k=3*(Math.min(width-1,Math.floor(u*width))+width*Math.min(width-1,Math.floor(v*width)))
      points.push({p:center.clone(),normal:normal.clone(),area,r:rgb[k],g:rgb[k+1],b:rgb[k+2]})
    }
  }
  const peaks=[]
  for(let j=0;j<6;j++) {
    const a=bins.indexOf(Math.max(...bins))
    peaks.push([a>180?a-360:a,+fmt(bins[a])])
    for(let i=-8;i<=8;i++) bins[(a+i+360)%360]=0
  }
  const yaw=angle ? +angle : peaks[0][0]
  const rot=new Matrix4().makeRotationY(yaw*degree)
  const lo=new Vector3(Infinity,Infinity,Infinity),hi=new Vector3(-Infinity,-Infinity,-Infinity)
  for(const t of points){ t.p.applyMatrix4(rot); t.normal.applyMatrix4(rot); lo.min(t.p); hi.max(t.p) }
  console.log(file,'peaks',JSON.stringify(peaks),'yaw',yaw,'dims',fixed(hi.clone().sub(lo)),'lo',fixed(lo),'hi',fixed(hi))
  function summary(label,test) {
    let area=0,count=0
    const pos=new Vector3(),color=new Vector3()
    const min=new Vector3(Infinity,Infinity,Infinity),max=new Vector3(-Infinity,-Infinity,-Infinity)
    for(const t of points) if(test(t)) {
      area+=t.area; count++
      pos.addScaledVector(t.p,t.area)
      color.addScaledVector(a.set(t.r,t.g,t.b),t.area)
      min.min(t.p);max.max(t.p)
    }
    if(area)console.log(label.padEnd(12),fmt(area),count,fixed(pos.multiplyScalar(1/area)),color.multiplyScalar(1/area).toArray().map(Math.round).join(','),angle?'range '+fixed(min)+'..'+fixed(max):'')
  }
  for(const sign of [-1,1]) {
    const s=sign>0?'+':'-'
    summary(s+'Z face',t=>sign*t.normal.z>.9)
    summary(s+'Z edge',t=>sign*t.p.z > sign*(sign>0?hi.z:lo.z)-(hi.z-lo.z)*.08)
    summary(s+'X edge',t=>sign*t.p.x > sign*(sign>0?hi.x:lo.x)-(hi.x-lo.x)*.08)
  }
  summary('yellow',t=>t.r>130 && t.g>86 && t.b<t.g*.59 && t.r>t.g*1.16)
  summary('blue',t=>t.b>t.r*1.34 && t.b>60 && t.g>t.r*1.18)
  summary('dark',t=>t.r<42&&t.g<42&&t.b<42)
  summary('green',t=>t.g>1.18*t.r && t.g>1.28*t.b && t.g>59)
  if (angle) {
    for(let i=0;i<10;i++) summary('depth '+i,t=>Math.floor(10*(t.p.z-lo.z)/(hi.z-lo.z))===i)
    for(let i=0;i<10;i++) summary('across '+i,t=>Math.floor(10*(t.p.x-lo.x)/(hi.x-lo.x))===i)
  }
}
