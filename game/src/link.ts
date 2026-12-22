import { Group, SRGBColorSpace, TextureLoader, VideoTexture } from 'three/webgpu'
import type { DisplayPort } from './channel'
import { externals, interior, viewpoint, surfaces, type Stage, type ModelID } from './stage'
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js'
import { MeshoptDecoder } from 'three/addons/libs/meshopt_decoder.module.js'
import { clone } from 'three/addons/utils/SkeletonUtils.js'
const media = import.meta.env.BASE_URL + 'cargo/'
export async function link(ctx:DisplayPort){
  const { progress, pilot }=ctx
  const loader=new GLTFLoader().setMeshoptDecoder(MeshoptDecoder)
  const textureLoader=new TextureLoader()
  const raw:Partial<Record<ModelID,Group>>={}
  const clips={} as Stage['clips']
  const maps={} as Stage['maps']
  const models=[...externals,...interior,...viewpoint]
  const details:Stage['details']=await fetch(media+'assembly.json').then(r=>r.json())
  const video=document.createElement('video')
  video.muted=true
  video.loop=true
  video.playsInline=true
  video.preload='auto'
  video.src=media+'glasswake.mp4'
  const feed=new VideoTexture(video)
  feed.colorSpace=SRGBColorSpace
  feed.name='Remote camera • starboard'
  let finished=0, total=models.length+surfaces.length+1
  const tick=(stage:string)=>progress(.05+.79*(++finished/total),stage)
  const ready=new Promise<void>((ok,no)=>{
    video.addEventListener('error',()=>no(new Error('Monitor media unavailable')), {once:true})
    video.addEventListener('loadeddata',()=>{tick('RECEIVING VIDEO');ok()}, {once:true})
    video.load()
  })
  async function loadModel(id:ModelID) {
    const model=await loader.loadAsync(media+id+'.glb')
    raw[id]=model.scene
    clips[id]=model.animations
    model.scene.name=id
    model.scene.traverse(o=>{
      if('isMesh' in o && 'material' in o){
        const material=o.material as any
        for (const t of [material.map,material.normalMap,material.roughnessMap,material.metalnessMap]) {
          if(t)t.anisotropy=4
        }
      }
    })
    tick('LOADING HARDWARE')
  }
  const tasks=[
    ...models.map(id=>()=>loadModel(id)),
    ...surfaces.map(id=>async()=>{
      const t=await textureLoader.loadAsync(media+id+'.webp')
      t.colorSpace=SRGBColorSpace
      t.anisotropy=4
      t.name=id
      maps[id]=t
      tick('PREPARING MATERIALS')
    })
  ]
  let index=0
  async function stream() {
    while (index<tasks.length) await tasks[index++]()
  }
  await Promise.all([ready,...Array.from({length:5},()=>stream())])
  const world:Stage={...ctx,details,clips,maps,feed,goals:{},
    source(id){return id.endsWith('Rig')?clone(raw[id]!) as Group:raw[id]!.clone(true)},
    place(id,parent,size,xyz=[0,0,0],yaw=0){
      const info=details[id]
      if (!info) throw Error('No static orientation data available for '+id)
      const shape=world.source(id)
      const {size:[w,h,d],center:[x,y,z]}=info.facingBounds
      const assembly=new Group()
      assembly.name=id
      const a=size.x?size.x/w:0, b=size.y?size.y/h:0,c=size.z?size.z/d:0,k=a||b||c||1
      assembly.position.set(...xyz)
      assembly.rotation.y=yaw
      assembly.scale.set(a||k,b||k,c||k)
      shape.position.set(-x,-y,-z)
      shape.rotation.set(0,info.yaw,info.roll||0,'YXZ')
      assembly.add(shape)
      parent.add(assembly)
      return assembly
    }
  }
  let problem='', playing=false, loops=0, maxTime=0,last=0
  function playback(wanted:boolean) {
    if (playing===wanted)return
    playing=wanted
    if (wanted) video.play().catch(e=>{problem=e.name; playing=false})
    else video.pause()
  }
  function inspect(){
    return {video:{time:video.currentTime,duration:video.duration,frames:video.getVideoPlaybackQuality().totalVideoFrames,
      loops,maxTime,playing:!video.paused,error:problem}}
  }
  function advance(paused:boolean){
    playback(!paused && pilot.stage===1)
    const t=video.currentTime
    maxTime=Math.max(t,maxTime)
    if(t<last-.5)++loops
    last=t
  }
  return {world,inspect,advance,engage(){playback(pilot.stage===1)}}
}
