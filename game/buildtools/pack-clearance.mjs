/** Through-hole and axial profile measurements in a proposed local yaw frame. */
import {NodeIO} from '@gltf-transform/core'
import {ALL_EXTENSIONS} from '@gltf-transform/extensions'
import {Matrix4,Vector3} from 'three'

const [id,yawArg]=process.argv.slice(2)
if(!/^[a-z0-9]+$/.test(id) || !Number.isFinite(Number(yawArg)))throw Error('Expected model ID and yaw degrees')
const doc=await new NodeIO().registerExtensions(ALL_EXTENSIONS).read('higgsfield/'+id+'.glb')
const yaw=Number(yawArg)*Math.PI/180
const a=new Vector3(),b=new Vector3(),c=new Vector3(),tmp=[]
const snap=n=>Number(n.toFixed(5))
const table=Array.from({length:10},()=>({minX:Infinity,maxX:-Infinity,minZ:Infinity,maxZ:-Infinity,n:0}))
let minR=Infinity,left=-Infinity,right=Infinity,bottom=-Infinity,top=Infinity
let hits=0
function edge(p,q){
  const x=q.x-p.x,y=q.y-p.y,d=x*x+y*y
  const t=d>1e-20 ? Math.max(0,Math.min(1,-(x*p.x+y*p.y)/d)) : 0
  minR=Math.min(minR,Math.hypot(p.x+x*t,p.y+y*t))
  if(y!==0&&p.y*q.y<=0){
    const u=p.x-p.y*x/y
    if(u<=0)left=Math.max(left,u)
    if(u>=0)right=Math.min(right,u)
  }
  if(x!==0&&p.x*q.x<=0){
    const v=p.y-p.x*y/x
    if(v<=0)bottom=Math.max(bottom,v)
    if(v>=0)top=Math.min(top,v)
  }
  return p.x*q.y-q.x*p.y
}
for(const node of doc.getRoot().listNodes()) {
  if(!node.getMesh())continue
  const transform=new Matrix4().makeRotationY(yaw).multiply(new Matrix4().fromArray(node.getWorldMatrix()))
  for(const p of node.getMesh().listPrimitives()){
    const pos=p.getAttribute('POSITION'),ids=p.getIndices().getArray()
    for(let j=0;j<pos.getCount();j++){
      a.fromArray(pos.getElement(j,tmp)).applyMatrix4(transform)
      const t=table[Math.min(9,Math.max(0,Math.floor((a.y+.5)*10)))]
      t.minX=Math.min(a.x,t.minX);t.maxX=Math.max(a.x,t.maxX)
      t.minZ=Math.min(a.z,t.minZ);t.maxZ=Math.max(a.z,t.maxZ);t.n++
    }
    for(let i=0;i<ids.length;i+=3) {
      a.fromArray(pos.getElement(ids[i],tmp)).applyMatrix4(transform)
      b.fromArray(pos.getElement(ids[i+1],tmp)).applyMatrix4(transform)
      c.fromArray(pos.getElement(ids[i+2],tmp)).applyMatrix4(transform)
      const u=edge(a,b),v=edge(b,c),w=edge(c,a)
      if(Math.abs(u+v+w)>1e-12&&((u>=0&&v>=0&&w>=0)||(u<=0&&v<=0&&w<=0)))hits++
    }
  }
}
console.log(id,'central blockers',hits,'axis limits',...[left,right,bottom,top].map(snap),'clear radius',hits?0:snap(minR))
console.log('Min y · max y · x range · z range · vertex count')
for(let i=0;i<table.length;i++)console.log(...[i/10-.5,i/10-.4,...Object.values(table[i])].map(snap))
