/**
 * Run from game/ as node buildtools/pack-static.mjs NAME.
 * One static GLB per invocation to bound local CPU use and isolate retries.
 */
import { NodeIO } from '@gltf-transform/core'
import { ALL_EXTENSIONS, EXTMeshoptCompression, EXTTextureWebP } from '@gltf-transform/extensions'
import { listTextureSlots, reorder } from '@gltf-transform/functions'
import { MeshoptEncoder, MeshoptDecoder } from 'meshoptimizer'
import { Matrix4, Box3, Vector3 } from 'three'
import { mkdir, readFile, rename, writeFile } from 'node:fs/promises'
import { strict as check } from 'node:assert'
import sharp from 'sharp'

const names = {
  berth3: {
    role:'Dock A collar', yaw:-90, hint:'The gold sign and the deep inner rim face positive X in the source.',
    parts:'Pressure tunnel, stepped collar, lamp housings and outer clamps.',
    anchors:{sign:[.008,.347,.24],innerBack:[0,0,-.129],innerRadius:.206,frontLip:[0,0,.329]},
    caveat:'The tunnel has a closed back. Keep the contact plane in front of the lip.'
  },
  bottle3: {
    role:'Water pouch', yaw:-90, hint:'The blue water label faces positive X in the source.',
    parts:'Crimped pouch, folded foil body, neck and cap.',
    anchors:{cap:[0,.43,0]}, caveat:'The pouch has depth. Center it on the loose-item collider.'
  },
  console3: {
    role:'Docking console', yaw:-90, hint:'The curved dark CRT and yellow switch face positive X in the source.',
    parts:'Recessed tube, bezel, grab loops, vent panels, switches and knobs.',
    anchors:{screen:[-.006,.036,.387],screenSize:[.687,.365],key:[-.012,-.307,.405]},
    caveat:'The forward surface of the convex glass reaches about Z = 0.383. A flat overlay needs clearance over the center.'
  },
  fuselage3: {
    role:'Vertical station spine', yaw:0,roll:39.1,hint:'The high end cap is toward positive X and Y. Rotate about Z to bring the long axis upright.',
    parts:'End collars, central frame, longitudinal rails, module banks and tanks.',
    anchors:{axis:[0,1,0]},caveat:'The source mesh runs diagonally in XY. Apply the roll before aligning to the station axis.'
  },
  halo3: {
    role:'Habitat ring', yaw:0,hint:'The aperture already points along +Z. No triangle intersects the axial centerline.',
    parts:'Outer panel belt, inner service deck, segmented rims and access bays.',
    anchors:{clearRadius:.36714,horizontal:[-.39552,.39553],vertical:[-.39482,.39482]},
    caveat:'Inner fittings reduce the guaranteed centered circular clearance to radius 0.367 in model units.'
  },
  rib3: {
    role:'Transfer portal',yaw:-90,hint:'A rotation from +X to +Z clears the axial centerline through the square opening.',
    parts:'Outer shell, recessed sill, vertical side panels, fittings and lamps.',
    anchors:{clearRadius:.32203,horizontal:[-.33058,.32203],vertical:[-.34399,.34146]},
    caveat:'The opening is slightly off center. Allow clearance for the inner lip.'
  },
  stick3: {
    role:'Pilot control stick',yaw:-90,hint:'The pale upper indicator faces positive X in the source. The trigger sits to its left.',
    parts:'Mounting flange, bellows, molded grip, red trigger and lamp.',
    anchors:{base:[.001,-.48,.024],grip:[.002,.053,.005],trigger:[-.072,.302,-.025],lamp:[.014,.477,.031]},
    caveat:'The mounting flange is wider than the grip. Rotate around the base.'
  },
  current3: {
    role:'Avionics cabinet', yaw:-90, hint:'The recessed sockets and gold tabs cluster on the positive X side.',
    parts:'Upright case, front card banks, connector blocks and vented sides.',
    anchors:{tabs:[-.019,.118,.169]},
    caveat:'Deep case. Allow the back to sit in the wall cavity so the rail remains accessible.'
  },
  gate3: {
    role:'Hatch 05', yaw:-90, hint:'The protruding yellow handle is to the left of the front spindle.',
    parts:'Rounded pressure slab, projecting grab rail, center spindle socket and hinge pockets.',
    anchors:{socket:[0,0,.132],rail:[-.315,0,.17]},
    caveat:'The crank is a separate asset. Mount its hub on the socket.'
  },
  greens3: {
    role:'Hydroponic rack', yaw:-90, hint:'The wide aisle face is parallel to the YZ plane. Both long sides have detail.',
    parts:'Vertical supports, three growing trays, upper frame and canopy clusters.',
    anchors:{}, caveat:'Trays, supports and plants share a mesh. Avoid applying a global sway to the frame.'
  },
  harvest3: {
    role:'Tomato plant', yaw:-66, hint:'The planter has nearly radial symmetry. The azimuth is an estimate from its base normals.',
    parts:'Planter, lower fittings, stalk, branches, leaves and fruit.',
    anchors:{}, caveat:'One rigid mesh. Use the upper vertices for sway and keep the pot stationary.'
  },
  passage3: {
    role:'Transfer lockers', yaw:-90, hint:'The yellow latch marks and dark handle insets face positive X in the source.',
    parts:'Raised cabinet frame, small doors, vent grilles, handles and a stowed pouch.',
    anchors:{}, caveat:'One rigid mesh. Door lettering is in the supplied texture.'
  },
  pilot3: {
    role:'Operations tablet', yaw:-90, hint:'Two wide triangles form the dark recessed LCD. The orange key projects to its right.',
    parts:'Raised bezel, recessed display, corner guards, side controls and orange thumb key.',
    anchors:{screen:[-.0187,-.0186,.047],screenSize:[.604,.401],key:[.392,.052,.111]},
    caveat:'The LCD surface is at Z = 0.04565. Place display content slightly ahead of the screen within the bezel.'
  },
  salvage3: {
    role:'Flight recorder', yaw:-90, hint:'The handle is to the right. Five raised circular lens sockets form a row near the lower edge.',
    parts:'Orange case, end fittings, side hinge, projecting grip and five instrument lenses.',
    anchors:{grip:[.45,0,.423],lenses:[-.321,-.231,-.143,-.056,.033].map(x=>[x,-.129,.172]),lensRadius:.024},
    caveat:'Grip extends well beyond the lens plane. Align the grip and lenses independently. Latch levers are not separate nodes.'
  },
  towboat3: {
    role:'Tug 9', yaw:-50, hint:'The small forward collar sits below the cockpit. The four aft bells form two rows.',
    parts:'Pressure pod, forward collar, canopy, reinforcing hoop and four aft engine bells.',
    anchors:{nose:[-.035,-.158,.61],jets:[[-.219,-.176,-.394],[-.194,.275,-.410],[.208,-.16,-.421],[.209,.241,-.408]]},
    caveat:'The tow axis is slightly inclined. The forward collar is below the box center.'
  },
  wheel3: {
    role:'Hatch crank', yaw:-90, hint:'The black grip projects toward positive X in the source. The spindle is below the box center.',
    parts:'Hub, ring, radial spokes, grip bracket and offset handgrip.',
    anchors:{pivot:[0,-.088,-.097],back:[0,-.088,-.344],grip:[.020,.265,.31],outerRadius:.415},
    caveat:'Use the spindle as the pivot. Centering on the full bounds produces an eccentric rotation.'
  }
}
const name=process.argv[2]
if(!Object.hasOwn(names,name)) throw Error('Expected a static asset ID from '+Object.keys(names).join(', '))
const info=names[name]
const root='studio', source='higgsfield/'+name+'.glb', dest=root+'/payload/'+name+'.glb'
const report=root+'/static/'+name+'.json'
const io=new NodeIO().registerExtensions(ALL_EXTENSIONS).registerDependencies({
  'meshopt.encoder':MeshoptEncoder, 'meshopt.decoder':MeshoptDecoder
})
await Promise.all([MeshoptEncoder.ready,MeshoptDecoder.ready,mkdir(root+'/payload',{recursive:true}),mkdir(root+'/static',{recursive:true})])
sharp.concurrency(1)
sharp.cache(false)
const raw=await readFile(source)
check.equal(raw.readUInt32LE(8),raw.length,'GLB is incomplete')
const doc=await io.readBinary(raw)
const scene=doc.getRoot()
check.equal(scene.listSkins().length+scene.listAnimations().length,0,'Only static assets')
check.equal(scene.listMaterials().length,1,'Review additional material slots')
const material=scene.listMaterials()[0]
check(!material.getOcclusionTexture(),'Review explicit occlusion input')
const roll=(info.roll??0)*Math.PI/180
const oriented=new Matrix4().makeRotationY(info.yaw*Math.PI/180).multiply(new Matrix4().makeRotationZ(roll))
const round=v=>Math.round(v*1e6)/1e6
const vec=v=>v.toArray().map(round)
const describe=box=>({min:vec(box.min),max:vec(box.max),center:vec(box.getCenter(new Vector3())),size:vec(box.getSize(new Vector3()))})
const survey=root=>{
  const a=new Box3(),b=new Box3(),uv=new Box3(),v=new Vector3(),values=[]
  const transforms=[],attributes={}
  let triangles=0,vertices=0,meshCount=0,maxNormalError=0,maxTangentError=0
  for(const node of root.listNodes()){
    const world=new Matrix4().fromArray(node.getWorldMatrix())
    transforms.push({node:node.getName(),world:world.toArray().map(round)})
    if(!node.getMesh())continue
    meshCount++
    for(const p of node.getMesh().listPrimitives()){
      check.equal(p.getMode(),4)
      for(const key of ['POSITION','NORMAL','TANGENT','TEXCOORD_0'])check(p.getAttribute(key),key+' required')
      const count=p.getAttribute('POSITION').getCount(),ids=p.getIndices()
      vertices+=count; triangles+=ids.getCount()/3
      for(const i of ids.getArray())check(i<count && i>=0,'Invalid index')
      for(const key of p.listSemantics()){
        const attr=p.getAttribute(key)
        check.equal(attr.getCount(),count)
        attributes[key]={type:attr.getArray().constructor.name,normalized:attr.getNormalized()}
        for(let j=0;j<count;j++){
          attr.getElement(j,values)
          for(let k=0;k<attr.getElementSize();k++)check(Number.isFinite(values[k]),'Non-finite '+key)
          if(key==='POSITION'){
            v.fromArray(values).applyMatrix4(world); a.expandByPoint(v); b.expandByPoint(v.applyMatrix4(oriented))
          }
          if(key==='TEXCOORD_0')uv.expandByPoint(v.set(values[0],values[1],0))
          if(key==='NORMAL')maxNormalError=Math.max(maxNormalError,Math.abs(v.fromArray(values).length()-1))
          if(key==='TANGENT')maxTangentError=Math.max(maxTangentError,Math.abs(v.fromArray(values).length()-1))
        }
      }
    }
  }
  return {
    triangles,vertices,meshCount,transforms,attributes,bounds:describe(a),facingBounds:describe(b),
    uv:{min:vec(uv.min).slice(0,2),max:vec(uv.max).slice(0,2)},maxNormalError:round(maxNormalError),maxTangentError:round(maxTangentError)
  }
}
// Two tomato vertices are midpoints of zero-area triangles. Preserve
// connectivity and recover the local shading frame from their two neighbors.
const repaired=[]
for(const mesh of scene.listMeshes())for(const p of mesh.listPrimitives()){
  const n=p.getAttribute('NORMAL'), t=p.getAttribute('TANGENT'), idx=p.getIndices().getArray()
  for(let i=0;i<n.getCount();i++) {
    if(new Vector3().fromArray(n.getElement(i,[])).lengthSq()>1e-10)continue
    const others=new Set()
    for(let j=0;j<idx.length;j+=3)if(idx[j]===i || idx[j+1]===i || idx[j+2]===i) {
      for(let k=0;k<3;k++)if(idx[j+k]!==i)others.add(idx[j+k])
    }
    check.equal(others.size,2,'Unrecognized zero normal')
    const normal=new Vector3(),tangent=new Vector3()
    for(const j of others) {
      normal.add(new Vector3().fromArray(n.getElement(j,[])))
      tangent.add(new Vector3().fromArray(t.getElement(j,[])))
    }
    normal.normalize()
    tangent.addScaledVector(normal,-normal.dot(tangent)).normalize()
    check(normal.lengthSq()>.99&&tangent.lengthSq()>.99)
    n.setElement(i,normal.toArray())
    t.setElement(i,[...tangent.toArray(),t.getElement(i,[])[3]])
    repaired.push(i)
  }
}
const before=survey(scene)
check(before.maxNormalError<.001 && before.maxTangentError<.009)
const slots={
  baseColorTexture:['color',2048],
  metallicRoughnessTexture:['mr',1024],
  normalTexture:['normal',1024]
}
const textureInfo={}
const quality=({berth3:89,greens3:91,fuselage3:86,halo3:88,console3:94})[name]??92
for(const texture of scene.listTextures()){
  const used=listTextureSlots(texture)
  check.equal(used.length,1)
  const [role,max]=slots[used[0]]
  const image=texture.getImage(), srcMeta=await sharp(image).metadata()
  check.equal(srcMeta.channels,3)
  const transform=sharp(image,{ignoreIcc:true}).resize(max,max,{fit:'inside',withoutEnlargement:true,kernel:'lanczos3'})
  // Do not let chroma subsampling blend metal and roughness or rotate a tangent-space normal.
  const isColor=role==='color'
  let encode=transform
  const distant=name==='fuselage3'||name==='halo3'
  const bits=role==='mr'?(distant?6:7):(distant&&!isColor?7:8)
  if(bits<8){
    // Occlusion is absent. Discard unreferenced red-channel JPEG noise.
    // Preserve chroma sampling across channels used by the material.
    const {data,info}=await transform.raw().toBuffer({resolveWithObject:true})
    const steps=(1<<bits)-1
    for(let i=0;i<data.length;i+=3){
      if(role==='mr')data[i]=255
      for(let j=i+(role==='mr'?1:0);j<=i+2;j++)data[j]=Math.round(Math.round(data[j]*steps/255)*255/steps)
    }
    encode=sharp(data,{raw:{width:info.width,height:info.height,channels:3}})
  }
  const result=await (isColor
    ? transform.jpeg({quality,chromaSubsampling:'4:4:4'})
    : encode.webp({lossless:true,effort:distant?4:2})).toBuffer({resolveWithObject:true})
  texture.setImage(result.data).setMimeType(isColor?'image/jpeg':'image/webp')
  textureInfo[role]={
    bits,source:[srcMeta.width,srcMeta.height],sourceBytes:image.byteLength,
    format:result.info.format,size:[result.info.width,result.info.height],bytes:result.data.byteLength
  }
}
check.equal(Object.keys(textureInfo).length,3)
doc.createExtension(EXTTextureWebP).setRequired(true)
await doc.transform(reorder({encoder:MeshoptEncoder,target:'size'}))
// No simplification, no lossy position, UV or normal quantization. QUANTIZE
// selects the plain encoder, leaving source component widths and transforms intact.
doc.createExtension(EXTMeshoptCompression).setRequired(true)
  .setEncoderOptions({method:EXTMeshoptCompression.EncoderMethod.QUANTIZE})
const bytes=await io.writeBinary(doc)
const loaded=(await io.readBinary(bytes)).getRoot()
const after=survey(loaded)
check.deepEqual(before,after,'Static geometry survey changed on round trip')
check.equal(loaded.listTextures().length,3)
for(const tex of loaded.listTextures()){
  const role=slots[listTextureSlots(tex)[0]][0]
  const meta=await sharp(tex.getImage()).metadata()
  check.deepEqual([meta.width,meta.height],textureInfo[role].size)
  check.equal(tex.getImage().byteLength,textureInfo[role].bytes)
}
const data={
  name,source,dest,role:info.role,parts:info.parts,sourceBytes:raw.length,packedBytes:bytes.byteLength,
  rollDegrees:info.roll??0,roll,yawDegrees:info.yaw,yaw:info.yaw*Math.PI/180,orientationEvidence:info.hint,anchors:info.anchors,caveat:info.caveat,
  ...after,textures:textureInfo,colorQuality:quality,repaired,
  material:{baseColor:material.getBaseColorFactor(),metallic:material.getMetallicFactor(),roughness:material.getRoughnessFactor(),
   normalScale:material.getNormalScale(),doubleSided:material.getDoubleSided(),alphaMode:material.getAlphaMode(),occlusion:false},
  requiredExtensions:loaded.listExtensionsRequired().map(e=>e.extensionName)
}
await writeFile(dest+'.tmp',bytes)
await rename(dest+'.tmp',dest)
await writeFile(report+'.tmp',JSON.stringify(data,null,2)+'\n')
await rename(report+'.tmp',report)
console.log(name,'faces',data.triangles,'kB',Math.round(bytes.length/1000),'texture kB',Object.values(textureInfo).map(t=>Math.round(t.bytes/1000)))
