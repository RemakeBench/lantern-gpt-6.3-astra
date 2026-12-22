/** CPU-only readback. No renderer or DOM. Run from game/ after packing. */
import { readFile,readdir,writeFile } from 'node:fs/promises'
import { strict as check } from 'node:assert'
import { NodeIO } from '@gltf-transform/core'
import { ALL_EXTENSIONS } from '@gltf-transform/extensions'
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js'
import { MeshoptDecoder } from 'three/addons/libs/meshopt_decoder.module.js'
import { SRGBColorSpace, NoColorSpace } from 'three'
import sharp from 'sharp'

sharp.cache(false)
sharp.concurrency(1)
// Three's browser-oriented bitmap loader needs a decoder. Decode every embedded
// image with Sharp, exposing dimensions without allocating a graphics device.
globalThis.self=globalThis
globalThis.createImageBitmap=async blob=>{
  const image=await sharp(Buffer.from(await blob.arrayBuffer())).raw().toBuffer({resolveWithObject:true})
  return {width:image.info.width,height:image.info.height,close(){}}
}
const io=new NodeIO().registerExtensions(ALL_EXTENSIONS)
await MeshoptDecoder.ready
const loader=new GLTFLoader().setMeshoptDecoder(MeshoptDecoder)
const assets={}
const sum={triangles:0,vertices:0,sourceBytes:0,packedBytes:0}
for(const file of (await readdir('studio/static')).filter(f=>f.endsWith('.json')).sort()){
  const data=JSON.parse(await readFile('studio/static/'+file,'utf8'))
  const src=await io.read(data.source), buf=await readFile(data.dest)
  check.equal(buf.length,data.packedBytes)
  const result=await loader.parseAsync(buf.buffer.slice(buf.byteOffset,buf.byteOffset+buf.length),'')
  const meshes=[]
  result.scene.traverse(m=>{if(m.isMesh)meshes.push(m)})
  check.equal(meshes.length,1)
  const mesh=meshes[0],geo=mesh.geometry,mat=mesh.material
  const p=src.getRoot().listMeshes()[0].listPrimitives()[0]
  check.equal(data.triangles*3,geo.index.count)
  check.equal(data.vertices,geo.attributes.position.count)
  check.equal(mat.map.colorSpace,SRGBColorSpace)
  check.equal(mat.normalMap.colorSpace,NoColorSpace)
  check.equal(mat.metalnessMap.colorSpace,NoColorSpace)
  check.equal(mat.roughnessMap.image,mat.metalnessMap.image)
  for(const [role,image] of [['color',mat.map.image],['normal',mat.normalMap.image],['mr',mat.roughnessMap.image]]) {
    check.deepEqual([image.width,image.height],data.textures[role].size)
  }
  // Match exact Float32 positions and UVs. Each triangle may be reordered or
  // cyclically shifted by the encoder. A reflected triangle is not equivalent.
  const names=new Map()
  const original=new Uint32Array(data.vertices),packed=new Uint32Array(data.vertices)
  const srcPos=p.getAttribute('POSITION'),srcUV=p.getAttribute('TEXCOORD_0')
  const {position,normal,uv,tangent}=geo.attributes
  let zeroArea=0
  for(let i=0;i<data.vertices;i++){
    const key=[...srcPos.getElement(i,[]),...srcUV.getElement(i,[])].join(',')
    if(!names.has(key))names.set(key,names.size+1)
    original[i]=names.get(key)
  }
  for(let i=0;i<data.vertices;i++){
    const key=[position.getX(i),position.getY(i),position.getZ(i),uv.getX(i),uv.getY(i)].join(',')
    check(names.has(key),'Unexpected position or UV')
    packed[i]=names.get(key)
    const x=normal.getX(i),y=normal.getY(i),z=normal.getZ(i)
    const a=tangent.getX(i),b=tangent.getY(i),c=tangent.getZ(i)
    check(Math.abs(Math.hypot(x,y,z)-1)<.001)
    check(Math.abs(Math.hypot(a,b,c)-1)<.009)
    check(Math.abs(x*a+y*b+z*c)<.009)
    check.equal(Math.abs(tangent.getW(i)),1)
  }
  const faces=new Map()
  function triangle(a,b,c){
    if(b<a && b<=c)return [b,c,a].join(',')
    if(c<a && c<b)return [c,a,b].join(',')
    if(c===a && b>a)return [c,a,b].join(',')
    return [a,b,c].join(',')
  }
  const ix=p.getIndices().getArray()
  for(let i=0;i<ix.length;i+=3){
    const key=triangle(original[ix[i]],original[ix[i+1]],original[ix[i+2]])
    faces.set(key,(faces.get(key)||0)+1)
    const [x,y,z]=srcPos.getElement(ix[i],[])
    let [a,b,c]=srcPos.getElement(ix[i+1],[]),[d,e,f]=srcPos.getElement(ix[i+2],[])
    a-=x;b-=y;c-=z;d-=x;e-=y;f-=z
    if(Math.hypot(b*f-c*e,c*d-a*f,a*e-b*d)<1e-12)zeroArea++
  }
  for(let i=0;i<geo.index.count;i+=3){
    const key=triangle(packed[geo.index.getX(i)],packed[geo.index.getX(i+1)],packed[geo.index.getX(i+2)])
    check(faces.get(key)>0,'Unexpected or reversed triangle')
    if(faces.get(key)===1) faces.delete(key)
    else faces.set(key,faces.get(key)-1)
  }
  check.equal(faces.size,0)
  console.log(data.name, data.triangles, 'triangles matched, zero-area source triangles',zeroArea)
  data.sourceDegenerates=zeroArea
  data.colorQuality??=92
  data.repaired??=[]
  data.roll??=0
  data.rollDegrees??=0
  data.textures.color.bits??=8
  data.textures.mr.bits??=7
  data.textures.normal.bits??=8
  await writeFile('studio/static/'+file,JSON.stringify(data,null,2)+'\n')
  assets[data.name]=data
  for(const k of Object.keys(sum))sum[k]+=data[k]
}
console.log(sum)
await writeFile('studio/static.json',JSON.stringify(assets,null,2)+'\n')
