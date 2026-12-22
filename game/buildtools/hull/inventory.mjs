// Offline geometry inspection, not gameplay evidence. Run from game on Node 22:
// node --experimental-transform-types buildtools/hull/inventory.mjs
// No device, renderer, actual camera, dynamics or browser is constructed.
import { readFileSync } from 'node:fs'
import { registerHooks } from 'node:module'
import { Box3, Group, Matrix4, Quaternion, Texture, Triangle, Vector3, WebGPUCoordinateSystem } from 'three/webgpu'
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js'
import { MeshoptDecoder } from 'three/addons/libs/meshopt_decoder.module.js'

const detail=readFileSync('src/hull/detail.bin').toString('base64')
const harness=registerHooks({
  resolve(id,ctx,next){
    if(id.startsWith('./detail.bin?'))return {shortCircuit:true,url:'data:text/javascript;charset=utf-8,export default "data:application/octet-stream;base64,'+detail+'";'}
    return next(id.startsWith('.')&&!id.includes('.ts')&&ctx.parentURL?.includes('/src/hull/')?id+'.ts':id)
  },
})
const {makeHull}=await import('../../src/hull/index.ts')
harness.deregister()
globalThis.self=globalThis
globalThis.createImageBitmap=async()=>({width:1,height:1,close(){}})
await MeshoptDecoder.ready
const loader=new GLTFLoader().setMeshoptDecoder(MeshoptDecoder)
const shapes={}
for(const id of ['passage3','rib3','current3','greens3','harvest3']){
  const buf=readFileSync('public/cargo/'+id+'.glb')
  shapes[id]=(await loader.parseAsync(buf.buffer.slice(buf.byteOffset,buf.byteOffset+buf.length),'')).scene
}
const info=JSON.parse(readFileSync('public/cargo/assembly.json','utf8'))
const maps=new Proxy({}, {get:(o,name)=>o[name]??=(Object.assign(new Texture(),{name}))})
const space=new Group(),top=Math.tan(Math.PI/6)*.02,right=top*16/9
const projectionMatrix=new Matrix4().makePerspective(-right,right,top,-top,.02,4500,WebGPUCoordinateSystem)
const options={quality:'high'}
let frustumSample
const sample=new Proxy({}, {get:(_,key)=>frustumSample?.[key]})
const section=makeHull({space,maps,options,
  camera:{projectionMatrix,coordinateSystem:WebGPUCoordinateSystem,reversedDepth:false},
  pilot:sample,
  source(id){return shapes[id].clone(true)},
  place(id,parent,{x,y,z},p,yaw){
    const model=shapes[id].clone(true)
    const d=info[id], {size,center}=d.facingBounds
    const group=new Group()
    group.add(model)
    group.position.set(...p)
    group.scale.set(x/size[0],y/size[1],z/size[2])
    model.position.set(-center[0],-center[1],-center[2])
    model.rotation.set(0,d.yaw,d.roll||0,'YXZ')
    group.rotation.y=yaw
    parent.add(group)
    return group
  }
})
console.log('Opaque geometry in clearance box • 22 mm perimeter, conservatively ignoring recorder choke')
const regions=[[.59,29.8,1.3],[29.8,45.99,.83],[45.99,50.46,1.3]].map(([near,far,w])=>
  new Box3(new Vector3(-w-.022,-1.122,-far),new Vector3(w+.022,1.122,-near)))
const tri=new Triangle(),matrix=new Matrix4(),point=new Vector3()
let intrusions=0
for(const room of space.children[0].children){
  if(!room.isGroup)continue
  let statics=0,tripo=0
  for(const mesh of room.children){
    if(!mesh.isMesh||mesh.material.transparent)continue
    const instanced=mesh.isInstancedMesh
    if(instanced&&!mesh.name.endsWith('• 0'))continue
    const n=instanced?mesh.count:1
    const {index,attributes:{position:p}}=mesh.geometry
    if(instanced)tripo+=index.count*n/3
    else statics+=index.count/3
    let count=0
    for(let row=0;row<n;row++){
      if(instanced)mesh.getMatrixAt(row,matrix)
      else matrix.identity()
      for(let i=0;i<index.count;i+=3){
        tri.a.fromBufferAttribute(p,index.getX(i)).applyMatrix4(matrix)
        tri.b.fromBufferAttribute(p,index.getX(i+1)).applyMatrix4(matrix)
        tri.c.fromBufferAttribute(p,index.getX(i+2)).applyMatrix4(matrix)
        for(const box of regions)if(box.intersectsTriangle(tri)){
          if(++count===1)console.log('first hit',mesh.name,row,tri.getMidpoint(point).toArray())
          intrusions++
          break
        }
      }
    }
    if(count)console.log(room.name,mesh.name,count)
  }
  console.log(room.name,'static',Math.round(statics),'full models',Math.round(tripo))
}
console.log('Intrusions',intrusions)
for(const [z,yaw,open] of [[-1.2,0,0],[-6,0,0],[-13.2,0,0],[-18,-1.57,0],[-27,0,1],[-32,0,1],[-38,0,1],[-38,Math.PI,1],[-48,0,1],[-49,Math.PI,1]]){
  const attitude=new Quaternion().setFromAxisAngle(new Vector3(0,1,0),yaw)
  frustumSample={eye:new Vector3(0,0,z),attitude,robot:new Vector3(),head:0,door:open,stage:3,clock:0,power:1,mist:0}
  const results=[]
  for(const quality of ['high','medium','low']){
    options.quality=quality
    section.update()
    let calls=0,count=0
    space.traverseVisible(mesh=>{
      if(!mesh.isMesh)return
      calls++
      count+=mesh.geometry.index.count*(mesh.isInstancedMesh?mesh.count:1)/3
    })
    results.push(quality+' '+calls+' calls / '+Math.round(count)+' tris')
  }
  console.log(z,yaw.toFixed(2),results.join(', '))
}
