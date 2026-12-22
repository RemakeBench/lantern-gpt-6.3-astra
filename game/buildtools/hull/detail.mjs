// Run from game after packing the production GLBs. Keep all original vertices,
// UV islands, tangent frames and textures. Only index buffers get alternatives.
import { readFile, writeFile } from 'node:fs/promises'
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js'
import { MeshoptDecoder } from 'three/addons/libs/meshopt_decoder.module.js'
import { MeshoptSimplifier, MeshoptEncoder } from 'meshoptimizer'
import { strict as check } from 'node:assert'

globalThis.self=globalThis
globalThis.createImageBitmap=async()=>({width:1,height:1,close(){}})
await Promise.all([MeshoptDecoder.ready,MeshoptEncoder.ready,MeshoptSimplifier.ready])
const loader=new GLTFLoader().setMeshoptDecoder(MeshoptDecoder)
const frames=[]
for(const id of ['passage3','rib3','current3','greens3','harvest3']){
  const buf=await readFile('public/cargo/'+id+'.glb')
  const {scene}=await loader.parseAsync(buf.buffer.slice(buf.byteOffset,buf.byteOffset+buf.length),'')
  const mesh=scene.children[0].geometry
  const {position:p,normal:n,uv:u}=mesh.attributes
  check.ok(p.count<65536)
  const verts=new Float32Array(p.count*3),attrs=new Float32Array(p.count*5)
  for(let i=0;i<p.count;i++){
    verts.set([p.getX(i),p.getY(i),p.getZ(i)],i*3)
    attrs.set([n.getX(i),n.getY(i),n.getZ(i),u.getX(i),u.getY(i)],i*5)
  }
  const indices=Uint32Array.from(mesh.index.array)
  // The locker and the hydroponic rack contain thousands of tiny charts.
  // Preserve seams while allowing simplification *along* their boundaries.
  const seams=new Uint8Array(p.count).fill(2)
  for(const target of [.0026,.008]){
    const [lod,error]=MeshoptSimplifier.simplifyWithAttributes(
      indices,verts,3,attrs,5,[.006,.006,.006,.12,.12],seams,
      Math.floor(indices.length*.057/3)*3,target,['Permissive','Prune'])
    check.ok(lod.every(i=>i<p.count))
    const bytes=MeshoptEncoder.encodeIndexBuffer(new Uint8Array(lod.buffer,lod.byteOffset,lod.byteLength),lod.length,4)
    const head=Buffer.alloc(12)
    head.writeUInt32LE(p.count,0)
    head.writeUInt32LE(lod.length,4)
    head.writeUInt32LE(bytes.length,8)
    frames.push(head,bytes)
    // Decoder can rotate a triangle for better compression.
    const readback=new Uint16Array(lod.length)
    MeshoptDecoder.decodeIndexBuffer(new Uint8Array(readback.buffer),lod.length,2,bytes)
    for(let i=0;i<lod.length;i+=3){
      const a=lod[i],b=lod[i+1],c=lod[i+2]
      const x=readback[i],y=readback[i+1],z=readback[i+2]
      check.ok((x===a&&y===b&&z===c)||(x===b&&y===c&&z===a)||(x===c&&y===a&&z===b))
    }
    console.log(id,indices.length/3,'→',lod.length/3,'error',error.toFixed(6),bytes.length,'bytes')
  }
}
await writeFile('src/hull/detail.bin',Buffer.concat(frames))
