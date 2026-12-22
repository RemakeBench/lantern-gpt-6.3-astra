import {
  ClampToEdgeWrapping, Data3DTexture, DataTexture, LinearFilter,
  NoColorSpace, RGBAFormat, UnsignedByteType,
} from 'three/webgpu'

// The fourth channel is independent lighting data. Avoid browser image
// decoders, which can premultiply the other three channels by alpha.
const directory=import.meta.env.BASE_URL+'cargo/light/'
async function pixels(name:string,width:number,height:number,depth=1) {
  const response=await fetch(directory+name+'.rgba')
  if(!response.ok)throw Error('Could not load '+name+' lighting ('+response.status+')')
  const bytes=new Uint8Array(await response.arrayBuffer())
  if(bytes.length!==width*height*depth*4)throw Error('Incomplete '+name+' light field')
  return bytes
}

function finish<T extends DataTexture|Data3DTexture>(map:T,name:string):T {
  map.name='Lumen • '+name
  map.format=RGBAFormat
  map.type=UnsignedByteType
  map.colorSpace=NoColorSpace
  map.flipY=map.premultiplyAlpha=map.generateMipmaps=false
  map.wrapS=map.wrapT=ClampToEdgeWrapping
  if(map instanceof Data3DTexture)map.wrapR=ClampToEdgeWrapping
  map.minFilter=map.magFilter=LinearFilter
  map.needsUpdate=true
  return map
}

async function atlas(name:string,width:number,height:number){
  const data=await pixels(name,width,height)
  return finish(new DataTexture(data,width,height),name)
}
async function volume(name:string,width:number,height:number,depth:number){
  const data=await pixels(name,width,height,depth)
  return finish(new Data3DTexture(data,width,height,depth),name)
}

export async function loadMaps(){
  const [shell,aux,air,auxair,cockpit]=await Promise.all([
    atlas('shell',1024,3264),atlas('aux',512,1632),
    volume('air',32,24,408),volume('auxair',32,24,408),volume('cockpit',32,20,24),
  ])
  return {shell,aux,air,auxair,cockpit}
}
export type Maps=Awaited<ReturnType<typeof loadMaps>>
