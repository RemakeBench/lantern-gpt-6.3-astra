import { Vector3, type Node } from 'three/webgpu'
import {
  abs, dot, float, floor, Fn, mix, normalView, normalWorld, normalize, positionView,
  positionWorld, reflectVector, reflectView, roughness, smoothstep, texture, texture3D,
  uniform, vec2, vec3,
} from 'three/tsl'
import type { Flight } from '../dynamics'
import type { Maps } from './maps'

type RGB=Node<'vec3'>
type Sample=Node<'vec4'>
type Light={diffuse:RGB,reflection:RGB}

// The C++ tracer stores sqrt(L / 4). L is the response of a white Lambert
// surface, before material albedo and AgX. See buildtools/lumen/MAPPING.md.
const decode=(s:Sample)=>s.rgb.mul(s.rgb).mul(4)
const visibility=(s:Sample)=>s.a.mul(.26).add(.74)

// Approximate the directional reflection of an extended source, blurred by
// receiver roughness. Three applies its own integrated Fresnel and metallic
// terms when the radiance is consumed by the standard physical material.
function lobe(ray:RGB,toSource:RGB) {
  const width=roughness.mul(roughness).mul(.22).add(.021)
  const delta=dot(ray,toSource).oneMinus().max(0)
  const h=width.div(width.add(delta))
  return h.mul(h)
}

function lightMap({diffuse,reflection}:Light){
  return Fn(builder=>{
    // Both accumulators are inside the same Three lighting context. This
    // lets one pair of filtered samples supply diffuse and reflected light.
    const lighting=builder.context as {radiance:RGB}
    lighting.radiance.addAssign(reflection)
    return diffuse.mul(Math.PI)
  })()
}

function deck(maps:Maps):Light {
  const p=positionView
  const uvw=vec3(p.x.mul(.5).add(.5),p.y.add(.8).mul(.8),p.z.mul(-1/1.5))
  const stored=texture3D(maps.cockpit,uvw)
  const response=decode(stored).mul(visibility(stored))
  const up=normalView.y.mul(.34).add(1.17)
  const work=lobe(reflectView,normalize(vec3(-.24,.81,-.53)))
  const glass=smoothstep(.35,1,reflectView.z.negate())
  return {
    diffuse:response.mul(up),
    reflection:response.mul(work.mul(3.5).add(.55)).add(vec3(.09,.16,.25).mul(glass)),
  }
}

export function makeFields(maps:Maps){
  const power=uniform(1),door=uniform(0),grow=uniform(1),helm=uniform(0)
  const robot=uniform(new Vector3())
  const p=positionWorld, d=p.z.negate()
  const x=p.x.mul(.25).add(.5)
  const y=p.y.mul(1/3.2).add(.5)
  const z=d.mul(1/51).saturate()
  const uvw=vec3(x,y,z)

  // A single second layer multiplexes the four circuits. The tracer eases
  // each circuit to zero at the boundaries of its service area.
  const bay=smoothstep(12.8,13.4,d)
  const passage=smoothstep(21.4,22.95,d)
  const rack=smoothstep(29.9,30.1,d)
  const garden=rack.mul(smoothstep(45.85,46.6,d).oneMinus())
  const emergency=bay.mul(passage.oneMinus())
  const strip=emergency.add(garden)
  const threshold=door.mul(-.78).add(1)
  const live=mix(mix(mix(1,power,bay),threshold,passage),grow,rack)

  // Local incidence of the practical lights. The nearest grow bar is .735 m
  // above its tray. Crossfade to a broad overhead source in the open aisle.
  const tier=floor(p.y.add(1.212).div(.888)).clamp(0,2)
  const shelf=smoothstep(.93,1.25,abs(p.x)).mul(garden)
  const height=mix(1.29,tier.mul(.888).sub(.477),shelf)
  const lateral=p.x.mul(1.85).clamp(-1.53,1.53).sub(p.x)
  const bar=vec3(lateral,height.sub(p.y).max(.09),.126)
  const guide=vec3(float(.22).sub(p.x),float(-1.47).sub(p.y),-.35)
  const bank=mix(guide,bar,strip)
  const port=vec3(1,.6,.186)
  const key=normalize(mix(port,bank,bay))
  const n=normalWorld
  const incidence=dot(n,key).saturate()
  const glint=lobe(reflectVector,key)
  const side=mix(vec3(.7,.68,.21),vec3(-.41,.84,.32),bay)
  const permanent=dot(n,side).mul(.34).add(1.25)
  const reflected=lobe(reflectVector,side)

  // A closed-door bake cannot account for the first wash of grow light
  // across the threshold. It arrives from the aft side as the hatch opens.
  const spill=smoothstep(26.8,30.1,d).mul(smoothstep(30,30.65,d).oneMinus()).mul(door)
  const amber=vec3(.44,.33,.15).mul(spill).mul(n.z.mul(-.42).add(.58))
  const footprint=p.xz.sub(robot.xz).mul(vec2(1.49,1.68))
  const shadow=smoothstep(.13,1,dot(footprint,footprint))

  function station(base:Sample,aux:Sample,face?:number):Light {
    // Air probes average a sphere and need stronger incidence correction
    // than a baked receiver. Modulate only the direct share of the circuit.
    const sun=face===undefined?3.5:1.33
    const response=incidence.mul(mix(sun,1.27,bay)).add(mix(.1,.48,bay))
    const direct=mix(1,response,aux.a)
    const shade=face===0?shadow.mul(.68).add(.32):float(1)
    const contact=visibility(base).mul(shade)
    const fixed=decode(base).mul(contact).mul(mix(1.25,1,bay))
    // The last red fixture overlaps the guide, which has an independent
    // supply. Use the emitter chroma to reject lingering red on the dark
    // ceiling and keep the threshold's warmer spectral component intact.
    const overlap=smoothstep(21.36,21.44,d).mul(smoothstep(22.96,23.12,d).oneMinus())
    const red=smoothstep(.33,.79,aux.g.div(aux.r.max(.02))).oneMinus().mul(overlap)
    const switched=decode(aux).mul(mix(live,power,red)).mul(contact)
    const diffuse=fixed.mul(permanent).add(switched.mul(direct)).add(amber)
    const reflection=fixed.mul(reflected.mul(3.1).add(.57))
      .add(switched.mul(glint.mul(4.2).add(.5))).add(amber)
    return {diffuse,reflection}
  }

  const movable=station(texture3D(maps.air,uvw),texture3D(maps.auxair,uvw))
  const cabin=lightMap(movable)
  const cockpit=deck(maps)
  const crew=lightMap({
    diffuse:mix(movable.diffuse,cockpit.diffuse,helm),
    reflection:mix(movable.reflection,cockpit.reflection,helm),
  })
  const shell=[0,1,2,3].map(face=>{
    const t=(face<2?x:y).clamp(.004,.996)
    const uv=vec2(t.add(face).mul(.25),z)
    return lightMap(station(texture(maps.shell,uv),texture(maps.aux,uv),face))
  })

  function update(pilot:Flight){
    power.value=pilot.power
    door.value=pilot.door
    robot.value.copy(pilot.robot)
    helm.value=pilot.stage===1||pilot.stage===8?1:0
    grow.value=1+.03*Math.sin(pilot.clock*1.72)+.01*Math.sin(pilot.clock*2.54)
  }
  return {shell,cabin,crew,tug:lightMap(cockpit),update,power,door,grow,helm}
}
