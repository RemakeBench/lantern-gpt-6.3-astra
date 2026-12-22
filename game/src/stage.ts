import type { AnimationClip, Group, Object3D, Texture, Vector3, VideoTexture } from 'three/webgpu'
import type { DisplayPort } from './channel'

export const externals = ['fuselage3','halo3','berth3','towboat3'] as const
export const interior = ['passage3','current3','rib3','salvage3','gate3','wheel3','bottle3','harvest3','greens3'] as const
export const viewpoint = ['console3','stick3','pilot3','keeperRig','suitRig'] as const
export type ModelID = typeof externals[number] | typeof interior[number] | typeof viewpoint[number]
export const surfaces = ['pelagic','sodium','prism','crown','array','cameraShell','control','liner','sill','tread','bus','roverDeck','inventory','labels','flax','gasket','visor','plants','flux','badge'] as const
export type SurfaceID = typeof surfaces[number]
export interface Details {
  name:string
  yaw:number
  roll?:number
  facingBounds:{size:number[],center:number[],min:number[],max:number[]}
  anchors:Record<string,any>
}
export interface Signals {
  // Named hand goals provided by the cockpit, tablet and interactive hardware in world coordinates.
  left?: Vector3
  right?: Vector3
  emitter?:Vector3
}
export interface Stage extends DisplayPort {
  maps:Record<SurfaceID,Texture>
  details:Partial<Record<ModelID, Details>>
  clips:Record<ModelID,AnimationClip[]>
  // Raw cloned GLB with transforms and real PBR textures, separate skeleton for actors.
  source(id:ModelID):Group
  // Centered static model, baked yaw facing +Z. Set one dimension to scale uniformly,
  // two or three for anisotropic fitting. Shares materials between instances.
  place(id:ModelID,parent:Object3D,size:{x?:number,y?:number,z?:number},xyz?:[number,number,number],yaw?:number):Group
  feed:VideoTexture
  goals:Signals
}
export interface Section {
  update(delta:number):void
  inspect?():object
}
