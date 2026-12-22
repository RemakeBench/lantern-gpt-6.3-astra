import { BufferGeometry, Float32BufferAttribute, Group, Mesh, MeshBasicNodeMaterial, Vector3 } from 'three/webgpu'
import { attribute, cameraPosition, dot, exp, float, fract, mix, normalWorldGeometry, normalize, positionLocal, positionWorld,
  reflect, smoothstep, texture, uniform, uv, vec2, vec3, vec4 } from 'three/tsl'
import type { Stage } from '../stage'
import { type Sky, ease } from './sky'
import { Kit, between, copper, gold, ink, pearl, radial, silver, slate, steel, tar, tau, v, Z } from './rig'

// Fabrication dimensions in the film's workshop coordinates. Scale the whole
// rig (not the individual parts) to the station in this game.
const cell=1.645, focus=25.7, pitch=cell*Math.sqrt(3)
const depth=(r:number)=>r*r/(4*focus)
function seat(i:number,j:number){
  const x=cell*1.5*i, y=pitch*(j+i*.5)
  return v(x,y,(x*x+y*y)/(4*focus))
}
const inside=(p:Vector3)=>p.z>19/(4*focus) && p.z<=depth(30.7)
const post=(p:Vector3)=>p.clone().addScaledVector(v(p.x,p.y,-2*focus).normalize(),1.11)

// Measured rows from prism.webp. The generated sheet's pitch varies by about
// 3%. Register each hex separately to keep all six fasteners inside its rim.
const rows=[59,181,302,422,543,664,783,902,1020,1135,1252,1372,1491,1609,1727,1846,1965]
function chart(i:number,j:number){
  const col=i<-9?i+16:i>9?i-16:i
  let row=7.5-(j+i*.5)
  if (row<.5) row+=14
  if (row>15.5) row-=14
  const y=(rows[Math.floor(row)]+rows[Math.ceil(row)])*.5
  return [(1024+102.4*col)/2048,1-y/2048]
}

function optics({maps}:Stage,sky:Sky) {
  const {solar,centre,right,horizon,night,dawn}=sky
  const flash=uniform(1), daylight=uniform(0)
  const reflected=reflect(normalize(positionWorld.sub(cameraPosition)),normalWorldGeometry)
  const alignment=reflected.sub(solar)
  const offset=dot(alignment,alignment)
  const mirrorGain=attribute('throughput','float')
  const lobe=exp(offset.mul(-23)).mul(.49).add(exp(offset.mul(-168)).mul(6.9))
    .add(exp(offset.mul(-826)).mul(11))
  const coating=texture(maps.prism,uv()).rgb
  const ground=dot(reflected,centre).sub(.436)
  const arc=smoothstep(-.029,.051,ground)
  const reflectedUV=vec2(dot(reflected,right),dot(reflected,horizon)).mul(.53).add(.5)
  const ocean=texture(maps.pelagic,fract(reflectedUV.mul(.5)).mul(2).sub(1).abs().oneMinus()).level(float(3)).rgb
  const glimmer=vec3(.18,.28,.61).mul(exp(ground.abs().mul(-43)))
  const planet=ocean.mul(1.42).add(vec3(.075,.154,.35)).mul(arc).add(glimmer)
  const fill=vec3(.173,.171,.189).add(planet)
  const bounce=vec3(.081,.097,.152).add(vec3(.205,.174,.133).mul(dawn))
  const indirect=mix(fill,bounce,night).mul(daylight.mul(.61).add(1))
    .mul(mix(vec3(1),vec3(1.17,1.062,.984),daylight))
  const coatingLight=coating.mul(indirect).mul(smoothstep(1.4,5.4,positionLocal.xy.length()).mul(.67).add(.33))
  const warmth=mix(vec3(1,.943,.785),vec3(1,.634,.318),night.max(daylight.mul(.88)))
  const glint=coating.pow(.57).mul(warmth).mul(lobe).mul(flash).mul(mirrorGain)
  const surface=new MeshBasicNodeMaterial({fog:false})
  surface.fragmentNode=vec4(coatingLight.add(glint),1)
  return {surface,flash,daylight}
}

function aperture(rig:Group,metal:Kit,mat:MeshBasicNodeMaterial){
  const positions:number[]=[],normals:number[]=[],indices:number[]=[],st:number[]=[],throughput:number[]=[]
  let seed=0x5e4a079, lost=0
  function pick(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
  for(let i=-13;i<=13;i++) for(let j=-19;j<=19;j++) {
    const c=seat(i,j)
    if(!inside(c)) continue
    const mount=post(c)
    const strike=c.x<1.5 && Math.abs(c.y-.383*c.x-21.7)<4.21
    const missing=(strike && pick()<.51) || (i===-6 && j===-4) || (i===5 && j===-10) || pick()<.017
    // A triangulated chassis, continuous even across missing panels.
    for(const [di,dj] of [[0,1],[1,0],[1,-1]]) {
      const nearby=seat(i+di,j+dj)
      if(inside(nearby))metal.tube(mount,post(nearby),.079,slate,4)
    }
    if(missing){
      ++lost
      const cap=between(mount,c,.71),lug=between(mount,c,.48)
      metal.tube(mount,lug,.273,steel,9)
      metal.tube(lug,cap,.238,gold,9,.207,true)
      metal.tube(cap,c,.091,tar,8,.072,true)
      for(let k=0;k<3;k++){
        const foot=radial(1.21,k*tau/3,-.45).add(c)
        metal.tube(mount,foot,.075,steel,5)
        metal.tube(foot,between(foot,cap,.44),.047,copper,4)
      }
      continue
    }
    // Tangent planes meet at the Voronoi edge. Small alignment errors belong
    // to each cassette, so they travel with it during gimbal movement.
    const error=strike?.062:pick()<.047?.028:.016
    const slopeX=c.x/(2*focus)+(pick()-.5)*2*error
    const slopeY=c.y/(2*focus)+(pick()-.5)*2*error
    const axis=v(-slopeX,-slopeY,1).normalize()
    const [s,t]=chart(i,j)
    const base=positions.length/3
    const corners:Vector3[]=[]
    const polish=.65+1.57*Math.pow(Math.sin(i*19.73+j*32.115),6)
    for(let k=0;k<6;k++){
      const a=tau*k/6,r=radial(cell-.054,a)
      r.z=r.x*slopeX+r.y*slopeY
      const p=c.clone().add(r)
      corners.push(p)
      positions.push(p.x,p.y,p.z)
      normals.push(axis.x,axis.y,axis.z)
      throughput.push(polish)
      st.push(s+Math.cos(a)*.03278,t+Math.sin(a)*.03278)
      if(k>1)indices.push(base,base+k-1,base+k)
    }
    // Exposed sandwich edges, made visible in the grazing cupola shot.
    for(let k=0;k<6;k++){
      const a=corners[k],b=corners[(k+1)%6]
      metal.face(a,a.clone().addScaledVector(axis,-.161),b.clone().addScaledVector(axis,-.161),b,k%2?ink:slate)
    }
    // A back panel will be visible in a few steeply raked views.
    const tail=metal.p.length/3
    for(const p of corners)metal.vertex(p.clone().addScaledVector(axis,-.161),axis.clone().negate(),ink)
    for(let k=1;k<5;k++)metal.index.push(tail,tail+k+1,tail+k)
  }
  const geo=new BufferGeometry()
  geo.setAttribute('position',new Float32BufferAttribute(positions,3))
  geo.setAttribute('normal',new Float32BufferAttribute(normals,3))
  geo.setAttribute('uv',new Float32BufferAttribute(st,2))
  geo.setAttribute('throughput',new Float32BufferAttribute(throughput,1))
  geo.setIndex(indices)
  const tiles=new Mesh(geo,mat)
  tiles.name='Concentrator • individual optical cassettes'
  rig.add(tiles)
  return {facets:positions.length/18,lost}
}

function structure(k:Kit){
  const h=(r:number)=>depth(r)-1.3
  const arcs=[4.21,11,18,24.9,30.38,31.91]
  for(const radius of arcs)k.bead(h(radius),radius,.145,steel,96)
  k.bead(9.21,32.24,.166,pearl,128,8)
  k.bead(8.89,32.18,.097,gold,128)
  for(let i=0;i<24;i++){
    const a=i*tau/24
    const point=(r:number)=>radial(r,a,h(r)-.3)
    const heel=(r:number)=>point(r).addScaledVector(Z,-(.6+.10*(32-r)))
    k.tube(point(31.91),radial(32.24,a,9.21),.147,pearl)
    k.tube(point(31.91),radial(32.24,a+tau/24,9.21),.051,slate,4)
    for(let j=1;j<arcs.length;j++){
      const r=arcs[j-1],s=arcs[j]
      k.tube(point(r),point(s),.117,steel,5)
      k.tube(heel(r),heel(s),.14,slate,5)
      k.tube(point(r),heel(r),.108,steel,5)
      k.tube(heel(r),point(s),.082,pearl,5)
      k.tube(heel(s),between(point(r),point(s),.5),.058,ink,4)
    }
  }
  k.disc(-2.1,4.12,6.43,ink,3.44)
  for(const z of [-5.26,-4.74,-3.35,-1.35,-.93])k.bead(z,4.38,.178,steel,48)
  k.disc(.03,3.67,1.38,slate,3.15)
  k.bead(.56,3.28,.127,silver,48)
  k.disc(.87,2.36,1.4,ink,1.64)
  for(let j=0;j<16;j++){
    const a=tau*j/16
    k.tube(radial(4.295,a,-5.1),radial(4.295,a,-1.12),.14,j%2?steel:slate)
    k.tube(radial(4.295,a,-1.12),radial(3.49,a,.549),.165,j%2?slate:pearl)
  }

  // The tripod bears on reinforced through-pins and carries a second copper
  // return line down each arm to the rolled lip.
  for(let i=0;i<3;i++){
    const a=Math.PI/3+i*tau/3
    const rim=radial(29.1,a,depth(29.1)-.14), head=radial(2.126,a,focus-.956)
    k.tube(rim,head,.143,pearl,8)
    k.tube(radial(29.1,a,rim.z,1.899),radial(2.741,a,focus-1.868,.628),.086,i?copper:gold)
    for(const side of [-1,1]){
      const heel=radial(29.1,a,rim.z,side*1.58), hinge=radial(2.126,a,head.z,side*.29)
      k.tube(heel,hinge,.094,silver)
      k.tube(heel.clone().addScaledVector(Z,-.96),heel.clone().addScaledVector(Z,.35),.176,slate)
      for(let j=0;j<9;j++){
        const b=between(heel,hinge,j/9)
        k.tube(b,between(rim,head,(j+1)/9),.045,ink,4)
        k.tube(b,between(rim,head,j/9),.043,steel,4)
      }
      k.block(hinge,.68,.177,.38,slate,a)
      k.tube(hinge,hinge.clone().add(radial(0,a,0,.171*side)),.139,gold,8,.123,true)
    }
  }
  k.disc(focus-.511,2.019,.378,ink)
  k.bead(focus-.75,1.74,.102,copper,48)
  k.disc(focus+.36,1.51,1.46,gold)
  k.disc(focus+1.75,1.32,1.23,pearl,.72)
  k.disc(focus+2.41,.57,.4,slate)
  k.disc(focus+2.65,.31,.11,tar)
  for(let i=0;i<5;i++)k.bead(focus+1+.153*i,1.765-.079*i,.054,steel,48)
  for(let i=0;i<12;i++) {
    const a=tau*i/12
    k.tube(radial(1.96,a,focus-.46),radial(1.465,a,focus+.34),.094,pearl)
    k.tube(radial(1.49,a,focus+.29),radial(1.49,a,focus+.97),.061,steel)
  }
}

export function makeMirror(ctx:Stage,sky:Sky){
  const rig=new Group()
  rig.name='LANTERN-4 • steerable solar concentrator'
  rig.scale.setScalar(.65)
  const frame=new Kit()
  const {surface,flash,daylight}=optics(ctx,sky)
  const inventory=aperture(rig,frame,surface)
  structure(frame)
  frame.build(rig,'Actuators, tripod and flux receiver')
  const {pilot}=ctx
  function update() {
    const {stage,ending:t,decision}=pilot
    const dome=stage>=2 && stage<=7
    const burn=stage===8 && decision==='burn'
    let yaw=-.384, pitch=.0785
    rig.position.set(0,0,-71.4)
    daylight.value=stage===0?1:0
    flash.value=stage===0?2.42:1
    if (dome) {
      rig.position.set(-21,2,-92)
      yaw=1.3614
      flash.value=.79
    } else if (burn) {
      // The final attitude change sweeps the reflected disk across the
      // surviving optics before the unpowered frame pitches away.
      const track=ease((t-.104)/.74)
      yaw-=.83*track
      pitch-=.84*track
      flash.value=5*ease((t-.29)/.16)
    } else if (stage===8) {
      yaw=.384
      pitch=-.0785
      flash.value=sky.rise.value
    }
    rig.rotation.set(pitch,yaw,0,'YXZ')
  }
  return {rig,inventory,update}
}
