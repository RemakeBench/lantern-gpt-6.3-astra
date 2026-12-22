// Offline glTF preparation. Run from game/ with nice -n 20 node buildtools/motion-build.mjs.
import { NodeIO } from '@gltf-transform/core'
import { ALL_EXTENSIONS, EXTTextureWebP, EXTMeshoptCompression } from '@gltf-transform/extensions'
import { prune, reorder } from '@gltf-transform/functions'
import { MeshoptEncoder, MeshoptDecoder } from 'meshoptimizer'
import sharp from 'sharp'
import { Matrix4, Quaternion, Vector3 } from 'three'
import assert from 'node:assert/strict'
import { writeFile } from 'node:fs/promises'

sharp.concurrency(1)
sharp.cache(false)
await Promise.all([MeshoptEncoder.ready,MeshoptDecoder.ready])
export const io = new NodeIO().registerExtensions(ALL_EXTENSIONS).registerDependencies({
  'meshopt.encoder':MeshoptEncoder, 'meshopt.decoder':MeshoptDecoder,
})

export const vec = xyz=>new Vector3(...xyz)
export const axial = (axis,angle)=>new Quaternion().setFromAxisAngle(vec(axis).normalize(),angle)
export const smooth = (lo,hi,n)=>{
  const t=Math.max(0,Math.min(1,(n-lo)/(hi-lo)))
  return t*t*(3-2*t)
}

// Recover the coordinates of the Tripo source after the automatic unit and
// centre changes made by the rigging export. Preserve the exporter's UV seams.
export async function openActor(tag) {
  const source = await io.read('higgsfield/'+tag+'3.glb')
  const original = source.getRoot().listMeshes()[0].listPrimitives()[0]
  const doc = await io.read('higgsfield/'+tag+'Bones.glb')
  const root = doc.getRoot()
  const armature = root.listNodes().find(n=>n.getName()==='Armature')
  const meshNode = root.listNodes().find(n=>n.getMesh())
  const skin = meshNode.getSkin()
  const mesh = meshNode.getMesh()
  const prim = mesh.listPrimitives()[0]
  assert.equal(original.getIndices().getCount(),prim.getIndices().getCount())
  const ref = original.getAttribute('POSITION'), pos=prim.getAttribute('POSITION')
  const lo = ref.getMin([]), base = pos.getMin([])
  const k = (ref.getMax([])[1]-lo[1])/(pos.getMax([])[1]-base[1])
  const world = Array.from({length:pos.getCount()},(_,i)=>
    pos.getElement(i,[]).map((x,j)=>Math.round(((x-base[j])*k+lo[j])*4096)/4096))
  const material = prim.getMaterial().setName(tag+'Finish')
  const color=material.getBaseColorTexture(), normal=material.getNormalTexture()
  const orm=material.getMetallicRoughnessTexture()
  material.setOcclusionTexture(orm).setOcclusionStrength(.7)
  const images = {color,orm,normal}
  for (const [i,tex] of Object.values(images).entries()) {
    const raw = original.getMaterial()
    const originalImage = [raw.getBaseColorTexture(),raw.getMetallicRoughnessTexture(),raw.getNormalTexture()][i]
    assert.deepEqual(tex.getSize(),originalImage.getSize())
    assert(Buffer.from(tex.getImage()).equals(Buffer.from(originalImage.getImage())))
  }

  // Store the real Meshy joint curves in the exporter's local basis. Correcting
  // the bind pose requires relative rotations instead of its absolute angles.
  const motion = root.listAnimations()[0]
  const keys = new Map()
  for (const channel of motion.listChannels()) {
    if(channel.getTargetPath()!=='rotation') continue
    const sampler=channel.getSampler(), output=sampler.getOutput()
    const start=new Quaternion().fromArray(output.getElement(0,[])).normalize().invert()
    const rotations=Array.from({length:output.getCount()},(_,i)=>
      start.clone().multiply(new Quaternion().fromArray(output.getElement(i,[]))).normalize())
    keys.set(channel.getTargetNode().getName(),{
      rotations, times:Array.from(sampler.getInput().getArray()),
    })
  }
  const provenance = {geometry:tag+'3.glb', rig:tag+'Bones.glb', clip:motion.getName()}
  for (const a of root.listAnimations()) a.dispose()
  const bones = new Map(skin.listJoints().map(n=>[n.getName(),n]))
  for (const b of bones.values()) {
    b.getParentNode()?.removeChild(b)
    skin.removeJoint(b)
  }
  const unit = n=>n.setTranslation([0,0,0]).setRotation([0,0,0,1]).setScale([1,1,1])
  unit(armature).setName(tag+'Rig').setExtras(provenance)
  unit(meshNode).setName(tag+'Body')
  mesh.setName(tag+'Geometry')
  skin.setName(tag+'Skeleton')
  const nodes = new Map(), index = new Map(), buffer=root.listBuffers()[0]
  function add(name,parent,position,reuse,weighted=true) {
    const n=unit(bones.get(reuse)??doc.createNode()).setName(name)
    if(reuse) {
      assert(bones.has(reuse),reuse)
      n.setExtras({sourceJoint:reuse})
      bones.delete(reuse)
    }
    const up=nodes.get(parent)??armature
    assert(!parent||nodes.has(parent),parent)
    n.setTranslation(vec(position).sub(vec(up.getWorldTranslation())).toArray())
    up.addChild(n)
    nodes.set(name,n)
    if(weighted) {
      index.set(name,index.size)
      skin.addJoint(n)
    }
    return n
  }
  function locator(name,parent,position) { return add(name,parent,position,null,false) }
  function accessor(type,array) { return doc.createAccessor().setType(type).setArray(array).setBuffer(buffer) }

  function track(clip,name,ts,data,path='rotation') {
    assert(nodes.has(name),name)
    const input=accessor('SCALAR',new Float32Array(ts))
    const values=path==='rotation'?data.map(q=>q.toArray()):data
    const output=accessor(path==='rotation'?'VEC4':'VEC3',new Float32Array(values.flat()))
    const sampler=doc.createAnimationSampler().setInput(input).setOutput(output)
    const channel=doc.createAnimationChannel().setTargetNode(nodes.get(name)).setTargetPath(path).setSampler(sampler)
    clip.addSampler(sampler).addChannel(channel)
  }
  function idle(clip,target,source,amount,axis) {
    const {rotations,times}=keys.get(source)
    const values = rotations.map((q,i)=>{
      // Remove any drift in the mocap loop, keeping the original sample times.
      const end=rotations[rotations.length-1].clone().invert()
      const dq=q.clone().multiply(new Quaternion().slerp(end,i/(rotations.length-1))).normalize()
      if(axis) return axial(axis,2*amount*Math.atan2(vec(axis).normalize().dot(vec(dq.toArray())),dq.w))
      return new Quaternion().slerp(dq,amount)
    })
    track(clip,target,times,values)
  }

  function bind(transform,keep=()=>true) {
    const old=prim.getIndices().getArray(), indices=[]
    const remap = new Map()
    const arrays={POSITION:[],NORMAL:[],TANGENT:[],TEXCOORD_0:[],JOINTS_0:[],WEIGHTS_0:[]}
    for(let i=0;i<old.length;i+=3) {
      if(!keep(world[old[i]])||!keep(world[old[i+1]])||!keep(world[old[i+2]]))continue
      for(let j=i;j<i+3;j++) {
        const v=old[j]
        if(!remap.has(v)) {
          remap.set(v,remap.size)
          const {point,basis,weights}=transform(world[v],v)
          arrays.POSITION.push(...point)
          const normal=prim.getAttribute('NORMAL').getElement(v,[])
          const tangent=prim.getAttribute('TANGENT').getElement(v,[])
          arrays.NORMAL.push(...vec(normal).applyQuaternion(basis).normalize().toArray())
          arrays.TANGENT.push(...vec(tangent).applyQuaternion(basis).normalize().toArray(),tangent[3]<0?-1:1)
          arrays.TEXCOORD_0.push(...prim.getAttribute('TEXCOORD_0').getElement(v,[]))
          const influences=Object.entries(weights).filter(([,w])=>w>0).sort((a,b)=>b[1]-a[1]).slice(0,4)
          const total=influences.reduce((sum,[,w])=>sum+w,0)
          assert(total>0)
          for(let k=0;k<4;k++){
            const bone=influences[k]??[null,0]
            assert(!bone[0]||index.has(bone[0]),bone[0])
            arrays.JOINTS_0.push(index.get(bone[0])??0)
            arrays.WEIGHTS_0.push(bone[1]/total)
          }
        }
        indices.push(remap.get(v))
      }
    }
    for(const [name,data] of Object.entries(arrays)) {
      const type=prim.getAttribute(name).getType()
      const A=name==='JOINTS_0'?Uint8Array:Float32Array
      prim.setAttribute(name,accessor(type,new A(data)))
    }
    assert(remap.size<65536)
    prim.setIndices(accessor('SCALAR',new Uint16Array(indices)))
    const inv=skin.listJoints().flatMap(n=>new Matrix4().fromArray(n.getWorldMatrix()).invert().toArray())
    skin.setInverseBindMatrices(accessor('MAT4',new Float32Array(inv))).setSkeleton(skin.listJoints()[0])
    for (const b of bones.values()) b.dispose()
  }
  async function write(config,pack) {
    for(const [key,t] of Object.entries(images)) {
      const [width,quality] = config[key]
      const pixels = pack?await pack(t):sharp(t.getImage())
      const data = await pixels.resize(width,width,{kernel:'lanczos3'})
        .webp({quality,effort:3,smartSubsample:true}).toBuffer()
      t.setMimeType('image/webp').setName(tag+'_'+key).setImage(data)
      console.log(tag,key,t.getSize(),data.byteLength)
    }
    doc.createExtension(EXTTextureWebP).setRequired(true)
    await doc.transform(reorder({encoder:MeshoptEncoder,cleanup:false}),prune({keepLeaves:true,keepAttributes:true}))
    doc.createExtension(EXTMeshoptCompression).setRequired(true)
      .setEncoderOptions({method:EXTMeshoptCompression.EncoderMethod.FILTER})
    const result=await io.writeBinary(doc)
    console.log(tag,skin.listJoints().length,'joints,',result.byteLength,'bytes')
    await writeFile('studio/payload/'+tag+'Rig.glb',result)
  }
  return {doc,root,prim,images,world,keys,nodes,add,locator,track,idle,bind,write}
}

// Topological groups with UV-seam twins welded for the computation only.
// The returned indices still address the original, unmodified vertex streams.
export function topology(actor,filter=()=>true) {
  const {world,prim}=actor
  const indices=prim.getIndices().getArray()
  const welded=new Map(), adjacency=new Map(), groups=[]
  const ids=world.map((v,i)=>{
    if(!filter(v))return -1
    const key=v.join(',')
    if(!welded.has(key)) {
      welded.set(key,i)
      adjacency.set(i,new Set())
    }
    return welded.get(key)
  })
  for(let i=0;i<indices.length;i+=3)for(let j=0;j<3;j++) {
    const u=ids[indices[i+j]],v=ids[indices[i+(j+1)%3]]
    if(u<0||v<0||u===v)continue
    adjacency.get(u).add(v)
    adjacency.get(v).add(u)
  }
  const unseen=new Set(adjacency.keys())
  while(unseen.size) {
    const stack=[unseen.values().next().value], part=[]
    while(stack.length) {
      const u=stack.pop()
      if(!unseen.delete(u))continue
      part.push(u)
      for(const v of adjacency.get(u))if(unseen.has(v))stack.push(v)
    }
    groups.push(part)
  }
  return {ids,adjacency,groups}
}
