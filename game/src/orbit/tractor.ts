import { AdditiveBlending, BufferGeometry, Float32BufferAttribute, Group, Mesh, MeshBasicNodeMaterial } from 'three/webgpu'
import { attribute, cameraPosition, dot, max, normalWorldGeometry, normalize, positionWorld, uniform, vec4 } from 'three/tsl'
import type { Stage } from '../stage'
import { ease } from './sky'
import { Kit, type Tint, copper, gold, green, ink, pearl, radial, red, silver, slate, steel, tar, tau, v, Z } from './rig'

// Five paired impulses from station.cpp. Integrate the actual cubic spool-up
// and shutoff profiles twice, rather than accumulating error frame to frame.
const starts=[5,44,88,137,175]
const cant=48*Math.PI/180
function ramp(t:number,width:number){
  if(t<=0)return 0
  if(t>=width)return .5*t*t-.5*width*t+.15*width*width
  const x=t/width
  return width*width*x*x*x*x*(.25-.1*x)
}

function exhaust(){
  const shell:number[]=[],energy:number[]=[],normals:number[]=[],triangles:number[]=[]
  const rings=14
  function layer(length:number,radius:number,tone:Tint) {
    const profile=[[0,.37,.8],[.076,.69,.95],[.28,1,1],[.54,.72,.64],[.81,.37,.28],[1,.06,0]]
    const base=shell.length/3
    for(let row=0;row<profile.length;row++){
      const [d,r,k]=profile[row]
      for(let i=0;i<rings;i++){
        const n=radial(1,i*tau/rings)
        shell.push(n.x*r*radius,n.y*r*radius,d*length)
        normals.push(n.x,n.y,0)
        energy.push(k*tone[0],k*tone[1],k*tone[2])
        const a=base+row*rings+i,b=base+row*rings+(i+1)%rings
        if(row>0)triangles.push(a-rings,b-rings,b,b,a,a-rings)
      }
    }
  }
  layer(2.25,.16,[9.6,13.5,16])
  layer(3.85,.234,[2.7,4.85,7.4])
  layer(5.98,.353,[.514,1.46,3.45])
  layer(8.23,.47,[.064,.299,.962])
  layer(9.95,.683,[.018,.082,.292])
  layer(10.1,1.24,[.003,.018,.061])
  const g=new BufferGeometry()
  g.setAttribute('position',new Float32BufferAttribute(shell,3))
  g.setAttribute('normal',new Float32BufferAttribute(normals,3))
  g.setAttribute('plasma',new Float32BufferAttribute(energy,3))
  g.setIndex(triangles)
  const power=uniform(0)
  const mat=new MeshBasicNodeMaterial({blending:AdditiveBlending,transparent:true,depthWrite:false,fog:false})
  const thickness=max(0,dot(normalWorldGeometry,normalize(cameraPosition.sub(positionWorld))))
  mat.fragmentNode=vec4(attribute('plasma','vec3').mul(thickness).mul(power),1)
  return {power,injection:new Mesh(g,mat)}
}

export function makeTractor(ctx:Stage,parent:Group){
  const assembly=new Group(),hull=new Kit(),nav=new Kit()
  assembly.name='Tug 9 • tractor pair'
  const scale=6.96
  // Transform the small offset of the front latch from the measured GLB
  // limits. This is the only constraint. Keep the rest of the hull rigid.
  ctx.place('towboat3',assembly,{z:scale*1.040822},[-.0212*scale,.156*scale,.5112*scale-.23],Math.PI)
  hull.bead(-.013,1.465,.156,tar,48)
  hull.bead(.046,1.415,.146,steel,48)
  hull.bead(.128,1.322,.143,gold,48)
  hull.disc(.143,1.427,.627,slate)
  for(let i=0;i<4;i++){
    const a=tau*(i+.5)/4
    hull.tube(radial(1.779,a,-.176),radial(1.78,a,.441),.125,silver,8)
    hull.tube(radial(1.78,a,.441),radial(1.327,a,.787),.136,slate,8)
    hull.block(radial(1.772,a,.026),.269,.51,.387,pearl,a)
    hull.block(radial(1.782,a,.274),.282,.363,.193,gold,a)
  }
  const {power,injection}=exhaust()
  const cones:Mesh[]=[]
  for(const side of [-1,1]){
    const drive=new Group()
    const axis=v(0,side*Math.sin(cant),-Math.cos(cant))
    const pivot=v(0,1.05+side*2.77,2.78)
    drive.position.copy(pivot)
    drive.quaternion.setFromUnitVectors(Z,axis)
    const head=new Kit()
    head.disc(-.52,.443,.37,slate)
    head.disc(-.371,.475,.159,steel)
    head.disc(-.161,.326,.365,ink)
    head.disc(.143,.258,.384,steel,.32)
    head.disc(.61,.316,.621,slate,.691)
    for(let i=0;i<8;i++)head.bead(.361+i*.074,.36+.044*i,.037,i%3===0?copper:steel,24,5)
    head.bead(.941,.701,.046,silver,36)
    for(let i=0;i<8;i++){
      const a=tau*i/8
      head.tube(radial(.331,a,.04),radial(.391,a,.359),.034,slate)
      head.tube(radial(.391,a,.359),radial(.73,a,.921),.034,slate)
    }
    head.build(drive,'Vernier throat and cooling bands')
    for(const s of [-1,1]){
      const foot=pivot.clone().add(v(s*.65,-.88*side,1.24))
      const end=pivot.clone().add(v(s*.265,0,0))
      hull.tube(foot,end,.124,slate,9)
      hull.tube(foot.clone().add(v(0,side*.68,.024)),end,.143,pearl,8)
      hull.tube(end,end.clone().add(v(s*.269,0,0)),.19,steel,12,.189,true)
      hull.tube(end.clone().add(v(s*.269,0,0)),end.clone().add(v(s*.319,0,0)),.109,gold,10,.106,true)
    }
    hull.block(pivot.clone().add(v(0,-.39*side,1.08)),1.4,.71,1.04,slate)
    nav.block(pivot.clone().add(v(.702,-.45*side,1.135)),.025,.103,.479,side>0?green:red)
    const torch=injection.clone()
    torch.position.z=.927
    drive.add(torch)
    cones.push(torch)
    assembly.add(drive)
  }
  hull.build(assembly,'Capture lugs and manifold')
  nav.build(assembly,'Rendezvous lights',true)
  parent.add(assembly)
  function update(){
    const {stage,decision,ending,age}=ctx.pilot
    assembly.visible=stage===8 && decision==='abort'
    power.value=0
    if(!assembly.visible)return 0
    const frame=ending*209
    let delta=0
    for(const start of starts){
      power.value+=ease((frame-start)/6)-ease((frame-start-24)/9)
      delta+=ramp(frame-start,6)-ramp(frame-start-24,9)
    }
    const boost=power.value
    for(let i=0;i<cones.length;i++){
      const jet=cones[i]
      jet.visible=boost>.001
      jet.scale.z=(.244+.756*boost)*(1+.026*Math.sin(age*59+i*.75))
    }
    return delta*2*.000408*.65*Math.cos(cant)
  }
  return {update,power}
}
