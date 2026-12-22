import { CircleGeometry, Float32BufferAttribute, Mesh, MeshBasicNodeMaterial, MeshStandardNodeMaterial, PlaneGeometry, type Group } from 'three/webgpu'
import { attribute, cameraPosition, mix, normalize, output, positionLocal, positionWorld, smoothstep, texture, uv, vec2, vec3, vec4 } from 'three/tsl'
import type { Stage } from '../stage'
import { Kit, type Tint, gold, ink, pearl, radial, silver, slate, steel, tar, tau, v } from './rig'

// Project the mouth of the cylinder back along the direct sun ray. Apply
// its penumbra to the lit Tripo surface, including the normal-map glints.
// Local X in the source GLB is the axial direction after the -90° yaw.
function recess(ctx:Stage,berth:Group){
  const p=vec3(positionLocal.z.negate(),positionLocal.y,positionLocal.x).mul(berth.scale.x)
    .add(vec3(0,0,berth.position.z))
  const r=p.xy.length()
  const depth=p.z.add(.42).negate().max(0)
  const atRim=p.xy.add(vec2(.74/.57,.77/.57).mul(depth))
  const cut=smoothstep(1.27,1.52,atRim.length()).mul(smoothstep(.03,.38,depth))
    .mul(smoothstep(1.53,1.81,r).oneMinus())
  const cold=vec3(.058,.077,.117).mul(smoothstep(1.32,1.51,r).mul(.42).oneMinus())
  // Side strips light the two hinge housings. The upper and lower work
  // lights graze the two shoulders where the hatch meets the tunnel.
  const warm=vec3(p.x.abs().sub(1.045),p.y.abs().sub(.34).max(0),p.z.add(2.66))
  const white=vec3(p.x.abs().sub(.27).max(0),p.y.abs().sub(1.185),p.z.add(2.40))
  const spill=vec3(.23,.083,.023).div(warm.dot(warm).mul(15).add(1))
    .add(vec3(.14,.18,.24).div(white.dot(white).mul(14).add(1)))
  berth.traverse(child=>{
    if(!(child instanceof Mesh))return
    const mat=ctx.device.library.fromMaterial(child.material)
    if(!(mat instanceof MeshStandardNodeMaterial))return
    const shade=output.rgb.mul(cold).add(spill.mul(output.rgb.mul(1.5).add(.18)))
    mat.outputNode=vec4(mix(output.rgb,shade,cut),output.a)
    child.material=mat
  })
}

// Consecutive cross-sections from the outside edge to the inside. Zero
// straight lengths produce a circular section. Otherwise the same profile
// sweeps the rounded corners and straight sides of a pressure seal.
function flange(k:Kit,x:number,y:number,dx:number,dy:number,profile:[number,number,Tint][],steps:number){
  const ring=(r:number,z:number)=>{
    const points=[]
    for(let i=0;i<4;i++){
      const c=v(x+(i===1||i===2?-dx:dx),y+(i>=2?-dy:dy))
      for(let j=0;j<steps;j++){
        const u=j/(dx||dy?steps-1:steps)
        points.push(radial(r,(i+u)*tau/4,z).add(c))
      }
    }
    return points
  }
  let outside=ring(profile[0][0],profile[0][1])
  for(const [r,z,tone] of profile.slice(1)){
    const inside=ring(r,z)
    for(let i=0;i<inside.length;i++){
      const j=(i+1)%inside.length
      k.face(inside[i],outside[i],outside[j],inside[j],tone)
    }
    outside=inside
  }
}

function viewport(ctx:Stage,frame:Group,k:Kit){
  const y=.299
  flange(k,0,y,0,0,[
    [.338,-2.955,tar],[.338,-2.90,tar],[.324,-2.884,ink],[.32,-2.842,slate],
    [.304,-2.828,silver],[.240,-2.828,[.53,.602,.697]],[.23,-2.835,steel],
    [.224,-2.849,ink],[.224,-2.873,tar],[.212,-2.874,slate],[.212,-2.924,tar],
  ],16)
  for(let i=0;i<12;i++){
    const p=radial(.272,i*tau/12)
    k.disc(-2.827,.019,.009,ink,.016,p.x,p.y+y,10)
    k.disc(-2.82,.012,.009,tar,.012,p.x,p.y+y,6)
  }
  // The pane reflects a faint moving patch of Earth through the aperture
  // and three streaks from the caged lamps. A shallow convex outer layer
  // makes those reflections slide as the tug crosses the collar axis.
  const pane=new MeshBasicNodeMaterial()
  const q=positionLocal.xy.div(.212)
  const look=normalize(cameraPosition.sub(positionWorld))
  const ray=q.mul(.56).sub(look.xy)
  const earth=texture(ctx.maps.pelagic,ray.mul(.30).add(vec2(.45,.62))).rgb
  const fresnel=smoothstep(.44,1,q.length())
  const side=vec2(ray.x.abs().sub(.48).mul(7),ray.y.add(.06)).length()
  const top=vec2(ray.x,ray.y.sub(.46).mul(6)).length()
  const lit=vec3(.317,.135,.036).mul(smoothstep(.085,.19,side).oneMinus())
    .add(vec3(.31,.47,.72).mul(smoothstep(.078,.19,top).oneMinus()))
  const glass=vec3(.003,.009,.023).add(earth.mul(.038))
    .add(vec3(.024,.053,.091).mul(fresnel)).add(lit)
  pane.fragmentNode=vec4(glass.mul(smoothstep(.90,1,q.length()).mul(.84).oneMinus()),1)
  const window=new Mesh(new CircleGeometry(.218,64),pane)
  window.position.set(0,y,-2.904)
  window.name='Dock A • inspection glass'
  frame.add(window)
}

function plate(ctx:Stage,frame:Group,k:Kit){
  // The closed back of berth3 is at -3.04 m. Seat the replacement liner
  // inside two raised gaskets, leaving the Tripo jamb and latches exposed.
  flange(k,0,0,.505,.593,[
    [.296,-3.07,tar],[.29,-3.009,ink],[.276,-2.985,slate],[.226,-2.985,slate],
    [.211,-2.996,ink],[.186,-2.996,tar],[.176,-2.949,slate],[.151,-2.923,steel],
    [.128,-2.923,[.35,.348,.328]],[.117,-2.937,ink],[.117,-2.97,tar],
  ],8)
  const surface=new MeshStandardNodeMaterial({roughness:.61,metalness:.19})
  const p=positionLocal.xy
  const panel=texture(ctx.maps.liner,uv().mul(.412).add(.044)).rgb
  const edge=vec2(p.x.abs().sub(.505),p.y.abs().sub(.593)).max(0).length()
  const ring=p.add(vec2(.021,-.271)).length()
  const socket=p.add(vec2(.018,.336)).length()
  const handle=vec2(p.x.abs().sub(.484),p.y.sub(.24).abs().sub(.146).max(0)).length()
  const vent=vec2(p.x.abs().sub(.414).abs().sub(.086).max(0),p.y.add(.391).abs().sub(.18).max(0)).length()
  const occlusion=smoothstep(.297,.428,ring).mul(smoothstep(.035,.104,handle))
    .mul(smoothstep(.004,.073,vent)).mul(smoothstep(.01,.13,edge).oneMinus())
    .mul(smoothstep(.116,.258,socket).mul(.65).add(.35)).mul(.81).add(.19)
  const amber=vec3(.25,.086,.022).mul(p.x.abs().mul(1.54).pow(3).add(p.y.negate().max(0).mul(.78)))
  const blue=vec3(.058,.107,.172).mul(p.y.add(.29).max(0))
  surface.colorNode=panel.mul(occlusion).mul(vec3(.336,.311,.301).add(amber).add(blue))
  const liner=new Mesh(new PlaneGeometry(1.25,1.426),surface)
  liner.name='Dock A • thermal liner'
  liner.position.z=-2.947
  frame.add(liner)

  for(const s of [-1,1]){
    const x=.485*s
    for(const t of [-1,1]){
      const y=.256+t*.154
      k.disc(-2.926,.049,.055,ink,.045,x,y,12)
      k.disc(-2.89,.036,.033,steel,.03,x,y,12)
      k.disc(-2.853,.022,.048,gold,.022,x,y,10)
      k.tube(v(x,y,-2.837),v(x,y-t*.038,-2.804),.027,gold,10)
    }
    k.tube(v(x,.135,-2.804),v(x,.377,-2.804),.027,gold,12)
    k.block(v(s*.414,-.372,-2.938),.208,.397,.038,slate)
    k.block(v(s*.414,-.372,-2.913),.184,.364,.025,tar)
    for(let i=0;i<8;i++)k.block(v(s*.414,-.212-i*.045,-2.894),.177,.018,.031,slate)
    for(const t of [-1,1]){
      const y=t*.518
      k.block(v(s*.765,y,-2.95),.229,.146,.194,ink)
      k.block(v(s*.764,y,-2.844),.211,.111,.042,s<0?slate:[.51,.079,.021])
      k.disc(-2.816,.052,.048,steel,.046,s*.809,y,10)
      k.disc(-2.786,.025,.021,tar,.022,s*.809,y,6)
    }
  }
  k.disc(-2.942,.128,.06,ink,.12,0,-.288)
  // The same generated crank used inside. Isolate its material before the
  // lighting pass assigns orbit and cabin lights to their respective meshes.
  const wheel=ctx.place('wheel3',frame,{x:.421,y:.506,z:.215})
  wheel.rotation.z=-1.15
  const rear=v().fromArray(ctx.details.wheel3!.anchors.back).multiply(wheel.scale).applyQuaternion(wheel.quaternion)
  wheel.position.set(0,-.288,-2.931).sub(rear)
  wheel.traverse(o=>{if(o instanceof Mesh)o.material=o.material.clone()})
}

// Reuse the P and U from PUMP BAY, L from CUPOLA, and worn diagonal
// paint from the BUS 3 controls. The four letters share one draw with
// the caution strip, both slightly proud of their dark metal backing.
function placards(ctx:Stage,frame:Group,k:Kit){
  const marks=new Kit(), coords:number[]=[]
  function patch(x:number,y:number,z:number,w:number,h:number,u:number,t:number,uw:number,th:number,letter:boolean){
    marks.face(v(x,y,z),v(x+w,y,z),v(x+w,y+h,z),v(x,y+h,z),letter?pearl:tar)
    coords.push(u,2048-t-th,u+uw,2048-t-th,u+uw,2048-t,u,2048-t)
  }
  k.block(v(0,-.613,-2.942),.431,.109,.028,ink)
  for(const [i,u] of [672,763,1126,1126].entries()){
    patch(-.109+i*.055,-.657,-2.923,.055,.088,u,i<2?548:1572,87,184,true)
  }
  k.block(v(0,-.941,-3.006),1.071,.133,.109,ink)
  for(const x of [-.512,0])patch(x,-.989,-2.947,.512,.096,742,777,230,41,false)
  const signs=marks.build(frame,'Dock A • rescue latch markings',true)
  signs.geometry.setAttribute('uv',new Float32BufferAttribute(coords.map(x=>x/2048),2))
  const stencil=texture(ctx.maps.labels,uv()).rgb.mul(.54)
  const stripes=texture(ctx.maps.control,uv()).rgb.mul(vec3(.94,.69,.49))
  signs.material.fragmentNode=vec4(mix(stripes,stencil,attribute('color','vec3').r.step(.4)),1)
}

export function pressureDoor(ctx:Stage,frame:Group,berth:Group,k:Kit,approach:Kit){
  recess(ctx,berth)
  plate(ctx,frame,k)
  viewport(ctx,frame,k)
  placards(ctx,frame,k)
  for(const z of [-1.03,-1.49,-1.94]){
    flange(k,0,0,0,0,[
      [1.463,z-.04,tar],[1.463,z+.04,ink],[1.363,z+.04,slate],
      [1.337,z+.025,steel],[1.337,z+.014,ink],[1.337,z-.014,[.49,.206,.045]],
      [1.337,z-.039,ink],[1.462,z-.041,tar],
    ],24)
  }
  for(const s of [-1,1]){
    k.block(v(.813*s,.704,-2.995),.206,.098,.14,tar)
    approach.block(v(.813*s,.704,-2.916),.116,.032,.024,pearl)
  }
}
