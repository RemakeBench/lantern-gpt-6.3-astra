import type {Flight} from './dynamics'
import type {PerspectiveCamera,Scene,WebGPURenderer} from 'three/webgpu'
export interface Preferences {
  fov:number
  quality:'low'|'medium'|'high'
  sensitivity:number
  invert:boolean
  sound:number
}
export interface PanelPort {
  options: Preferences
  vehicle: Flight
  saved:number
  active:boolean
  paused:boolean
  problem:string
  change(p:Partial<Preferences>):void
  engage(resume:boolean):void
  suspend():void
  resume():void
  leave():void
}
export interface DisplayPort {
  canvas:HTMLCanvasElement
  device:WebGPURenderer
  camera:PerspectiveCamera
  space:Scene
  pilot:Flight
  options:Preferences
  diagnostic:boolean
  monitorAudio:boolean
  progress(ratio:number,message:string):void
}
export interface Display {
  draw(delta:number):void
  present(view:PerspectiveCamera):void
  resize?():void
  engage?():void
  sound?(delta:number,inFlight:boolean,paused:boolean):void
  tap?():MediaStream
  ready?():boolean
  inspect?():object
}
