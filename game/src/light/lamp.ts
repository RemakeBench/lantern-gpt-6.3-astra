import {
  AdditiveBlending, CylinderGeometry, MathUtils, Mesh, MeshBasicNodeMaterial, SpotLight,
} from 'three/webgpu'
import { dot, max, positionView, uniform, vec2 } from 'three/tsl'
import type { Stage } from '../stage'

// Beam centre in a transverse plane s metres ahead of the helmet is A + sB.
// Aim just left of the reticle at hand distance. Looking straight down the
// lamp axis would hide both the scatter and the surface texture of the hatch.
const ax=-.143, ay=.148, bx=.069, by=-.071
const reach=8.2, angle=.535, slope=Math.tan(angle)

export function makeLamp({pilot,camera}:Stage) {
  const lamp=new SpotLight(0xddeeff,0,reach,angle,.83,1.32)
  lamp.name='Suit • inspection lamp'
  lamp.position.set(ax,ay,0)
  lamp.target.position.set(ax+2*bx,ay+2*by,-2)
  camera.add(lamp,lamp.target)

  // Shear a finite cone onto the lamp axis. Only its near side draws, with
  // depth testing against the cabin and hands. Integrate on this one surface
  // instead of overdrawing a stack of overlapping transparent quads.
  const cone=new CylinderGeometry(0,slope*reach,reach,36,1,true)
  cone.rotateX(Math.PI/2)
  cone.translate(0,0,-reach*.5)
  const p=cone.getAttribute('position')
  for(let i=0;i<p.count;i++){
    const s=-p.getZ(i)
    p.setXY(i,p.getX(i)+ax+s*bx,p.getY(i)+ay+s*by)
  }

  // Put u=1/s. The ray enters the light at the visible fragment and exits
  // at the other root of |ray.xy-B-uA|²=slope², or at the far cap. The
  // inverse-square scatter over the intervening distance is just Δu.
  const amount=uniform(0)
  const a=vec2(ax,ay)
  const entry=positionView.z.negate().max(.01).reciprocal()
  const offset=positionView.xy.mul(entry).sub(vec2(bx,by))
  const mid=dot(offset,a).div(ax*ax+ay*ay)
  const exit=max(1/reach,mid.mul(2).sub(entry))
  const miss=offset.sub(a.mul(entry.add(exit).mul(.5)))
  const falloff=dot(miss,miss).div(slope*slope).oneMinus().saturate()
  const fog=new MeshBasicNodeMaterial({transparent:true,blending:AdditiveBlending,
    depthWrite:false,fog:false})
  fog.opacityNode=entry.sub(exit).clamp(0,5).mul(falloff).mul(falloff).mul(amount)
  fog.color.setRGB(.71,.84,1)
  const shaft=new Mesh(cone,fog)
  shaft.name='Suit • suspended light'
  shaft.renderOrder=40
  camera.add(shaft)

  function update() {
    const {stage,lamp:on,eye,tablet}=pilot
    const enabled=on&&stage>=2&&stage<=7
    // The lamp throttles back in ambient daylight and when the technician
    // raises the display into the beam, keeping its phosphor readable.
    const d=-eye.z
    const dark=MathUtils.smoothstep(d,11.8,14.7)*(1-MathUtils.smoothstep(d,29.7,31.4))
    lamp.intensity=enabled?(1.25+2.65*dark)*(1-.96*tablet):0
    amount.value=lamp.intensity*.00122
    shaft.visible=enabled
  }
  return {lamp,update,shaft}
}
