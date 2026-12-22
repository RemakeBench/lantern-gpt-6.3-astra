import {makeDeck} from './deck'
import {makeHull} from './hull'
import {makeActors} from './motion'
import {makeOrbit} from './orbit'
import {makeLights} from './light'
import {createSound} from './sound'
import { RenderPipeline } from 'three/webgpu'
import { pass, screenUV, smoothstep, texture, uniform, vec4 } from 'three/tsl'
import { bloom } from 'three/addons/tsl/display/BloomNode.js'
import { ao } from 'three/addons/tsl/display/GTAONode.js'
import type { Display, DisplayPort } from './channel'
import { link } from './link'
import type { Section } from './stage'
import type { Object3D } from 'three/webgpu'
import {makeHardware} from './hardware'

export async function createDisplay(ctx:DisplayPort):Promise<Display>{
  const {device, space, camera, pilot, options} = ctx
  const assets = await link(ctx)
  const { world } = assets
  const mix=createSound(world)
  device.toneMappingExposure=1.4
  ctx.progress(.86,'ARMING CONTROLS')
  const orbit=makeOrbit(world)
  const acts:Section[]=[orbit,makeHull(world),makeDeck(world),makeHardware(world),makeActors(world)]
  ctx.progress(.89,'CHECKING LIGHTS')
  acts.push(await makeLights(world,orbit))
  ctx.progress(.91,'CHECKING OPTICS')
  const scenePass=pass(space,camera,{samples:0})
  const color=scenePass.getTextureNode('output')
  const glow=bloom(color,.22,.50,1.04).setResolutionScale(.50)
  const underGlass=uniform(0)
  const r2=screenUV.sub(.5).length()
  const iris=smoothstep(.26,.77,r2)
  const vignette=iris.mul(.20).oneMinus()
  const smudge=texture(world.maps.visor,screenUV).r.mul(underGlass).mul(.64)
  // Use this frame's depth to pick up short-range contact with the baked
  // room, including the gloves, latches and tracks that move across it.
  // Passing null tells the shader to reconstruct normals from depth.
  const contact=ao(scenePass.getTextureNode('depth'),null!,camera)
  contact.resolutionScale=.5
  contact.samples.value=12
  contact.radius.value=.29
  contact.thickness.value=.22
  contact.scale.value=1.24
  const occlusion=contact.getTextureNode().r.mul(.74).add(.26)
  const surface=color.rgb.mul(occlusion)
  const high=new RenderPipeline(device,vec4(surface.add(glow.rgb).mul(vignette).add(smudge),1))
  const medium=new RenderPipeline(device,vec4(color.rgb.add(glow.rgb).mul(vignette).add(smudge),1))
  function resize(){
    glow.setResolutionScale(options.quality==='low'?.23:options.quality==='medium'?.34:.5)
  }
  resize()
  ctx.progress(.93,'CALIBRATING VISOR')
  // Compile variants behind closed hatches, so the first crossing does
  // not have to compile the entire pressure vessel on a single frame.
  // No scene is drawn here. The same camera and render target are used.
  const restore:[Object3D,boolean,boolean][]=[]
  space.traverse(obj=>{
    restore.push([obj,obj.visible,obj.frustumCulled])
    obj.visible=true
    obj.frustumCulled=false
  })
  try {
    if(options.quality==='low') await device.compileAsync(space,camera)
    else await scenePass.compileAsync(device)
  } finally {
    for (const [obj,shown,tests] of restore) {
      obj.visible=shown
      obj.frustumCulled=tests
    }
  }
  restore.length=0
  ctx.progress(.96,'ACQUIRING STATION')
  return {
    engage(){assets.engage();mix.engage()},
    resize,
    tap:mix.tap,
    sound(dt,active,paused){
      assets.advance(!active||paused)
      mix.sound(dt,active,paused)
    },
    draw(delta){
      const {goals}=world
      goals.left=goals.right=goals.emitter=undefined
      for(const act of acts)act.update(delta)
      // Keep the markings in the collar and the plant trays legible as
      // those much brighter light banks fill the visor.
      const {stage,range,door,tablet,eye}=pilot
      const across=Math.min(Math.max((-eye.z-11)/2.5,0),1)
      const dome=Math.min(Math.max((-eye.z-44)/3,0),1)
      let strength=.22, radius=.50
      if(stage===1 || (stage===8&&pilot.decision==='burn')){
        strength=stage===1?.065+.066*Math.min(1,range/14):.13
        radius=.24
      } else if(stage>=2&&stage<8) {
        const grow=door*Math.min(Math.max((-eye.z-26)/2.5,0),1)
        strength=.22-.084*across-.077*grow+.072*dome-.056*tablet
        radius=.50-.21*grow
      }
      glow.strength.value=strength
      glow.radius.value=radius
      underGlass.value=pilot.stage>0&&pilot.stage<8?1:0
    },
    present(view){
      scenePass.camera=view
      if(options.quality==='low')device.render(space,view)
      else if(options.quality==='medium')medium.render()
      else high.render()
    },
    inspect(){
      return Object.assign({draws:device.info.render.drawCalls,triangles:device.info.render.triangles},assets.inspect(),mix.inspect(),...acts.map(s=>s.inspect?.()||{}))
    }
  }
}
