import { BackSide, BoxGeometry, Mesh, MeshBasicNodeMaterial, Vector3 } from 'three/webgpu'
import { abs, atan, cos, dot, exp, float, floor, fract, hash, max, mix, normalize, positionLocal,
  sin, smoothstep, sqrt, texture, uniform, vec2, vec3, vec4 } from 'three/tsl'
import type { Stage } from '../stage'

// The same circular orbit and tangent frame as src/planet.h. Spacecraft
// coordinates are metres. In the sky shader distances use Earth radii.
const R = 6371
const D = (R + 580) / R
const tangent = Math.sqrt(D*D-1)
const rad = Math.PI/180
export function ease(x:number) {
  x=Math.min(1,Math.max(0,x))
  return x*x*(3-2*x)
}

export function makeSky({pilot,space,maps}:Stage) {
  const centre = uniform(new Vector3())
  const right = uniform(new Vector3())
  const up = uniform(new Vector3())
  const horizon = uniform(new Vector3())
  const solar = uniform(new Vector3())
  const night = uniform(0), rise = uniform(0), dawn = uniform(0), curtain = uniform(0)
  const age = uniform(0), drift = uniform(0), menu = uniform(0), dayPower = uniform(1)

  // Intersect the view ray with the near side of the Earth. Signed closest
  // altitude continues smoothly across the horizon for the airglow and arcs.
  const ray = normalize(positionLocal)
  const b = max(0,dot(ray,centre))
  const altitude = sqrt(max(0,float(D*D).sub(b.mul(b)))).sub(1)
  const incidence = sqrt(max(0,b.mul(b).sub(tangent*tangent)))
  const normal = ray.mul(b.sub(incidence)).sub(centre)
  const terrain = vec2(dot(normal,right),dot(normal,horizon))
  const body = smoothstep(-.00045,.00025,altitude).oneMinus()

  // Distinct charts for the hurricane and the night-side Mediterranean.
  // At grazing incidence the anisotropic footprint covers many kilometres.
  const movement = vec2(drift,drift.mul(-.31))
  const oceanUV = terrain.mul(vec2(mix(1.74,2.93,menu),mix(2.48,3.88,menu)))
    .add(vec2(.563,mix(1.056,1.322,menu))).add(movement)
  const coastUV = terrain.mul(vec2(2.36,2.83)).add(vec2(.289,1.428)).add(movement)
  const weather = texture(maps.pelagic,fract(oceanUV.mul(.5)).mul(2).sub(1).abs().oneMinus()).rgb
  const cities = texture(maps.sodium,fract(coastUV.mul(.5)).mul(2).sub(1).abs().oneMinus()).rgb
  const ocean = weather.mul(vec3(.75,.83,.95)).add(vec3(.0005,.017,.054))
  const city = cities.mul(vec3(1.51,.82,.4)).mul(cities.r.mul(1.5).add(.16))
    .add(vec3(.0006,.0015,.009))
  const haze = exp(incidence.mul(-7.8))
  const day = mix(ocean,vec3(.108,.225,.427),haze).mul(dayPower)
  const darkness = city.mul(haze.mul(.69).oneMinus())
  const passage = smoothstep(0,1,night.mul(1.5).sub(.25).sub(terrain.x.mul(1.3)))
  const shade = mix(passage,1,dawn)
  const ground = mix(day,darkness,shade).mul(body)

  // Subpixel point sources. A sparse jittered lattice on the sky hemisphere
  // keeps stars stationary even when rolling or turning away from the port.
  const arcX = dot(ray,right), arcY = dot(ray,up), arcZ = dot(ray,horizon)
  const grid = vec2(arcX,arcY).mul(103).add(128)
  const seed = dot(floor(grid),vec2(1,257))
  const density = hash(seed)
  const centreStar = vec2(hash(seed.add(7841)),hash(seed.add(14218))).mul(.68).add(.16)
  const rr = fract(grid).sub(centreStar)
  const stars = exp(dot(rr,rr).mul(-365)).mul(smoothstep(.908,.995,density).pow(4))
    .mul(body.oneMinus()).mul(night.mul(.082).add(.007))
  const field = mix(vec3(.65,.76,1),vec3(1,.903,.67),centreStar.x).mul(stars)

  // Dynamic auroral curtains. The high-altitude portions move faster than
  // the densely illuminated feet. Sample the full length of the source arc.
  const angle = atan(arcX,arcZ.add(.000001))
  const path = angle.mul(.535).add(.5).add(sin(age.mul(.134)).mul(.013))
  const roll = sin(path.mul(26).add(age.mul(.61))).mul(.013)
    .add(sin(path.mul(9.5).sub(age.mul(.32))).mul(.021))
  const auroraUV = vec2(path.sub(altitude.mul(.11)).add(roll.mul(.28)),altitude.mul(5).add(.36).add(roll))
  const fray = sin(auroraUV.x.mul(167).add(auroraUV.y.mul(3.2)).add(age.mul(.95))).mul(.115).add(1)
  const arc = texture(maps.crown,auroraUV).rgb.mul(curtain).mul(fray)
    .mul(smoothstep(.35,1,night)).mul(smoothstep(.37,.51,abs(path.sub(.5))).oneMinus())

  // The blue limb has a much finer, warmer extinction layer on its underside.
  const delta = ray.sub(solar)
  const distance = delta.length()
  const warmth = exp(distance.mul(-3.4)).mul(dawn).mul(rise.mul(.81).add(.19))
  const blue = mix(vec3(.024,.156,.55),vec3(.001,.012,.076),shade)
  const upper = exp(abs(altitude.sub(.0024)).mul(-180))
  const air = blue.add(vec3(.095,.185,.46).mul(warmth)).mul(upper)
    .add(vec3(.23,.32,.52).mul(exp(abs(altitude.sub(.0006)).mul(-512))).mul(shade.oneMinus()))
    .add(vec3(1.07,.28,.045).mul(exp(abs(altitude.sub(.0009)).mul(-573))).mul(warmth))
    .add(vec3(.52,.054,.017).mul(exp(abs(altitude.add(.0015)).mul(-519))).mul(warmth))

  // Rounded solar disc, diffraction and local lens scatter from the film's
  // planet.cuh, evaluated along the player's own rays, behind the station.
  const theta = atan(dot(delta,right),dot(delta,up).add(.000001)).mul(4).add(.38)
  const bladeA = exp(abs(sin(theta)).mul(-1010).sub(39).mul(distance)).mul(2.36)
  const bladeB = exp(abs(cos(theta)).mul(-825).sub(86).mul(distance)).mul(.94)
  const diffraction = bladeA.add(bladeB).add(exp(distance.mul(-44)).mul(.53))
    .add(exp(distance.mul(-240)).mul(4.1)).mul(rise)
  const scatter = exp(abs(dot(delta,up)).mul(-72))
  const flare = vec3(.62,.18,.07).mul(exp(distance.mul(-26))).mul(scatter.mul(.51).add(.49))
    .add(vec3(.12,.043,.081).mul(exp(distance.mul(-14))).mul(scatter.mul(.78).add(.22)))
  const disc = smoothstep(.0042,.0051,distance).oneMinus().mul(body.oneMinus()).mul(74)
  const light = mix(vec3(1,.34,.074),vec3(1,.79,.48),rise)
    .mul(diffraction.add(disc)).add(flare.mul(rise.mul(.56).add(.11))).mul(dawn)

  const ink = new MeshBasicNodeMaterial({side:BackSide,depthWrite:false,fog:false})
  ink.fragmentNode = vec4(ground.add(field).add(arc).add(air).add(light),1)
  const sky = new Mesh(new BoxGeometry(3800,3800,3800),ink)
  sky.name = 'Orbit • 580 km'
  sky.frustumCulled=false
  sky.renderOrder=900
  space.add(sky)

  const forward = new Vector3(), cross = new Vector3(), vertical = new Vector3()
  const pole = new Vector3(), along = new Vector3(), meridian = new Vector3()
  const h = horizon.value, u = up.value, r = right.value, s = solar.value
  let dusk = 0
  function update(dt:number) {
    const {stage,clock,eye,ending:t,decision,age:elapsed} = pilot
    const tow = stage===8 && decision==='abort'
    const burn = stage===8 && decision==='burn'
    const title = stage===0
    const dome = stage>=2 && stage<8
    if (!dome) dusk=0
    else if (stage===7 && clock===elapsed) dusk=9
    else if (stage>=6 || eye.z<-44.5 || dusk>0) dusk=Math.min(9,dusk+dt)
    sky.position.copy(eye)
    // Inertial frames. The reference directions belong to the shots, not to
    // mouse look, so inspecting the ship or rolling never moves the backdrop.
    const flyby=(1-Math.cos(.061*clock+.25))*.5
    const yaw=title ? .733-.228*flyby:tow?-.90+.08*t:0
    const pitch=title ? .165-.138*flyby:tow?.036:burn?-.043:0
    const elevation=title?.060:tow?.1:burn?.061:dome?.134:.128
    const bank=(tow?8.5:dome?8.6:7.75)*rad
    forward.set(Math.sin(yaw)*Math.cos(pitch),Math.sin(pitch),-Math.cos(yaw)*Math.cos(pitch))
    cross.set(Math.cos(yaw),0,Math.sin(yaw))
    vertical.crossVectors(cross,forward)
    h.copy(forward).addScaledVector(vertical,elevation).normalize()
    u.copy(vertical).multiplyScalar(Math.cos(bank)).addScaledVector(cross,Math.sin(bank))
    u.addScaledVector(h,-u.dot(h)).normalize()
    r.crossVectors(h,u).normalize()
    centre.value.copy(h).multiplyScalar(tangent).sub(u)
    age.value=clock
    dayPower.value=title?1:dome?.58:.96
    night.value=tow||burn?1:ease(dusk/8.5)
    dawn.value=stage===8?1:0
    menu.value=title||tow?1:0
    curtain.value=dome?1.22:0
    drift.value=title?-.083*Math.sin(.033*clock):dome?.029*Math.sin(.071*clock):stage===8?.057*(t-.5):-.052*Math.sin(.024*clock)
    if (stage===8) {
      const longitude=(burn?-.745:.378)*D
      pole.copy(centre.value).divideScalar(D)
      along.copy(h).addScaledVector(pole,-h.dot(pole)).normalize()
      meridian.copy(along).multiplyScalar(Math.cos(longitude)).addScaledVector(r,Math.sin(longitude))
      const height=-.018+.055*ease((t-.015)/.945)
      const theta=Math.asin(1/D)+height
      s.copy(pole).multiplyScalar(Math.cos(theta)).addScaledVector(meridian,Math.sin(theta)).normalize()
      rise.value=ease((height+.00465)/.01565)
    } else {
      rise.value=dome?1-night.value:1
      if (dome) s.set(.81,.12-.36*night.value,-.551).normalize()
      else if (title) s.copy(r).multiplyScalar(.62).addScaledVector(u,.74).addScaledVector(h,-.31).normalize()
      else s.set(.74,.77,.57).normalize()
    }
  }
  return {sky, solar, centre, right, horizon, night, rise, dawn, age, update}
}
export type Sky = ReturnType<typeof makeSky>
