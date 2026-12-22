import { Group, Mesh, MeshBasicNodeMaterial, MeshStandardNodeMaterial, PlaneGeometry } from 'three/webgpu'
import { mix, smoothstep, texture, uniform, uv, vec2, vec3, vec4 } from 'three/tsl'
import type { Stage } from '../stage'
import { pressureDoor } from './pressure'
import { Kit, between, copper, fire, frost, gold, ink, pearl, radial, silver, slate, steel, tar, tau, v } from './rig'

function habitat(ctx:Stage,frame:Group) {
  const rim=new Group(), k=new Kit(), windows=new Kit()
  rim.name='Spin habitat'
  rim.position.z=-22.4
  frame.add(rim)
  ctx.place('halo3',rim,{x:37,y:37,z:6.34})
  // Dry service spokes surround two opposing pressurised transfer tubes.
  for (let i=0;i<6;i++) {
    const a=i*tau/6
    const point=(r:number,s:number,z:number)=>radial(r,a,z,s)
    k.block(point(2.34,0,0),1.42,2.4,3.96,slate,a)
    k.block(point(14.53,0,0),.83,2.61,4.34,ink,a)
    k.block(point(14.11,0,0),.21,2.26,3.59,steel,a)
    if (i%3===0) {
      k.tube(point(2.6,0,0),point(14.41,0,0),.708,pearl,16)
      for(let j=0;j<8;j++){
        const r=3.19+j*1.51
        k.tube(point(r,0,0),point(r+.107,0,0),.752,j%4===0?gold:steel,16)
      }
    }
    for(const side of [-1,1])for(const front of [-1,1]){
      const at=(j:number,tangent=side,axis=front)=>point(2.83+11.43*j/7,tangent*.79,axis*1.44)
      k.tube(at(0),at(7),.082,silver,7)
      k.tube(point(2.71,.43*side,front*1.14),point(14.15,.43*side,front*1.14),.045,side<0?slate:copper,5)
      k.block(at(.05),.59,.37,.44,pearl,a)
      k.block(at(6.98),.54,.31,.41,pearl,a)
      for(let j=0;j<7;j++) {
        k.tube(at(j),at(j+1,-side),.034,j%2?slate:steel,4)
        if (side===1)k.tube(at(j),at(j,-1),.061,slate,5)
        if (front===1) {
          k.tube(at(j),at(j,side,-1),.047,steel,5)
          k.tube(at(j),at(j+1,side,-1),.041,slate,4)
          k.tube(at(j,side,-1),at(j+1),.037,steel,4)
        }
      }
    }
  }
  for(let j=0;j<36;j++){
    if(j%6===0)continue
    const a=j*tau/36
    for(const side of [-1,1]){
      const p=radial(14.61,a,1.21*side,.78)
      k.block(p,.21,.24,.87,ink,a)
      windows.block(radial(14.486,a,1.21*side,.78),.03,.046,.412,j%7===3?fire:j%2===0?frost:pearl,a)
      if(j%5===1) {
        k.block(radial(14.55,a,1.17*side,-.93),.23,.57,.92,slate,a)
        k.block(radial(14.41,a,1.17*side,-.93),.13,.44,.79,tar,a)
      }
    }
  }
  k.build(rim,'Crew transfer tubes and truss spokes')
  windows.build(rim,'Inner gallery running lamps',true)
  return rim
}

function arrays(ctx:Stage,frame:Group,k:Kit) {
  const screen=new MeshStandardNodeMaterial({map:ctx.maps.array,metalness:.42,roughness:.39})
  const panel=new PlaneGeometry(5.94,8.82)
  // A 4 x 6 cut from the generated photovoltaic panel.
  const uv=panel.getAttribute('uv')
  for(let i=0;i<uv.count;i++)uv.setXY(i,uv.getX(i)*.5,uv.getY(i)*.75)
  for(const s of [-1,1]) {
    const hinge=new Group()
    hinge.position.set(0,7.27*s,-43.26)
    hinge.rotation.y=-tau*.25+.235
    hinge.name='Silicon array'
    frame.add(hinge)
    for (const face of [-1,1]) {
      const sheet=new Mesh(panel,screen)
      sheet.position.z=.059*face
      sheet.rotation.y=face>0?0:Math.PI
      hinge.add(sheet)
    }
    const rim=new Kit()
    rim.block(v(),5.954,8.835,.108,ink)
    for(const q of [-1,1]){
      rim.block(v(q*2.98,0,0),.107,8.99,.167,steel)
      rim.block(v(0,q*4.417,0),6.05,.103,.167,steel)
      rim.block(v(0,q*1.472,0),6.05,.073,.131,slate)
      rim.block(v(0,0,q*.061),.074,8.91,.04,silver)
    }
    rim.build(hinge,'Array stiffeners')
    for(const z of [-45.67,-43.26,-40.85]){
      k.tube(v(0,1.32*s,z),v(0,2.92*s,z),.115,slate)
      k.tube(v(0,1.87*s,z),v(0,2.28*s,z),.198,steel,12)
      k.tube(v(.27,1.35*s,z-.59),v(.06,2.9*s,z),.061,steel)
    }
  }
}

function spine(ctx:Stage,frame:Group,k:Kit) {
  const hab=ctx.place('fuselage3',frame,{x:7.41,y:28.92,z:7.6},[0,-.156,-17.15])
  hab.rotation.x=Math.PI*.5
  arrays(ctx,frame,k)
  // Rear truss, with staggered pin joints and exposed coolant lines.
  const point=(i:number,j:number)=>radial(2.228,tau*(i+.5)/4,-30.45-j*3.42)
  for(let i=0;i<4;i++){
    const a=tau*i/4
    k.tube(point(i,0),point(i,11),.107,silver,8)
    const e=radial(1.11,a,-29.8),f=radial(1.11,a,-68.19)
    k.tube(e,f,.158,i%2===0?steel:gold,10)
    for(let j=0;j<12;j++){
      k.tube(point(i,j),point(i+1,j),.084,steel,6)
      k.tube(between(e,f,j/11),point(i,j),.059,slate,5)
      k.tube(between(e,f,j/11-.003),between(e,f,j/11+.003),.2,slate,8)
      k.tube(point(i,j-.053),point(i,j+.053),.148,slate,8)
      if(j!==11)k.tube(point(i,j+(j%2)),point(i+1,j+1-(j%2)),.069,slate)
    }
    for (const z of [-36.6,-50.05]){
      for(const side of [-1,1]){
        const {x,y}=radial(1.782,a,z,side*.563)
        const tone=z===-36.6&&i%2?pearl:gold
        k.disc(z,.48,3.89,tone,.48,x,y,12)
        for(const s of [-1,1]){
          k.disc(z+s*2.015,s>0?.476:.237,.197,slate,s>0?.237:.476,x,y,12)
          k.disc(z+s*2.194,.178,.156,silver,.178,x,y,10)
        }
        for(let j=-2;j<=2;j++)k.disc(z+j*.865,.498,.075,j%2===0?slate:copper,.498,x,y,12)
      }
    }
  }
  k.disc(-22.4,2.66,4.54,ink,2.66,0,0,48)
  for (const s of [-1,1]){
    k.bead(-22.4+s*2.27,2.671,.148,silver)
    k.bead(-22.4+s*2.47,2.593,.077,gold)
    k.bead(-22.4+s*2.55,2.38,.181,slate)
  }
  k.disc(-69.24,1.35,4.6,ink)
  k.disc(-67.82,1.763,.47,steel)
  k.disc(-71.4,1.783,2.77,slate)
  for(let j=0;j<8;j++){
    const a=j*tau/8
    k.tube(radial(1.472,a,-67.79),radial(1.31,a,-71.42),.163,j%2?slate:pearl)
  }
}

function port(ctx:Stage,frame:Group,k:Kit) {
  const marking = new Kit(), approach = new Kit()
  const berth=ctx.place('berth3',frame,{x:6.6},[0,0,-2.20])
  pressureDoor(ctx,frame,berth,k,approach)
  const label=new MeshBasicNodeMaterial()
  const print=texture(ctx.maps.labels,uv().mul(vec2(.34,.121)).add(vec2(.33,.877))).rgb
  const field=mix(vec3(.648,.283,.022),vec3(.006,.006,.005),smoothstep(.06,.21,print.r))
  label.fragmentNode=vec4(field.mul(print.r.mul(.56).add(.79)),1)
  const dock=new Mesh(new PlaneGeometry(1.945,.554),label)
  dock.position.set(.008,2.307,-.538)
  dock.name='DOCK A • collision plate'
  frame.add(dock)
  k.block(v(.008,2.307,-.599),1.993,.607,.114,ink)
  for(const i of [-1,1])for(const j of [-1,1]){
    k.disc(-.542,.029,.03,steel,.023,.008+.918*i,2.307+j*.234,8)
  }
  // Floodlight bank, on-axis guide lenses and amber inboard strips.
  for (const side of [-1,1]) {
    k.block(v(0,side*1.976,-.352),.544,.132,.205,ink)
    approach.block(v(0,side*1.976,-.246),.419,.069,.032,pearl)
    for(const s of [-1,1]){
      const a=Math.atan2(s*.36,side)
      for(const theta of s===1?[a]:[a,Math.atan2(-1,side*.358)]){
        k.block(radial(2.339,theta,-.424),.681,.248,.25,slate,theta)
        k.block(radial(2.339,theta,-.286),.622,.204,.068,tar,theta)
        marking.block(radial(2.339,theta,-.247),.489,.137,.025,frost,theta)
        for(const edge of [-1,1])k.block(radial(2.34,theta,-.231,edge*.078),.598,.018,.019,steel,theta)
      }
      const b=Math.atan2(s,side)
      k.block(radial(2.805,b,-.126),.291,.228,.102,ink,b)
      marking.block(radial(2.805,b,-.059),.181,.106,.035,fire,b)
      k.block(radial(1.273,b,-1.60),.061,.085,1.91,copper,b)
      for(let i=0;i<5;i++)k.block(radial(1.254,b,-.732-i*.435),.095,.176,.065,slate,b)
    }
    k.block(v(1.782*side,0,-.188),.181,.598,.193,ink)
    marking.block(v(1.782*side,0,-.079),.078,.468,.044,frost)
    k.block(v(1.045*side,0,-2.776),.159,.94,.215,tar)
    marking.block(v(1.045*side,0,-2.66),.108,.783,.035,fire)
    k.block(v(1.045*side,.218,-2.631),.123,.017,.023,copper)
    k.block(v(1.045*side,-.218,-2.631),.123,.017,.023,copper)
    k.block(v(0,side*1.185,-2.51),.78,.145,.209,slate)
    marking.block(v(0,side*1.185,-2.399),.633,.079,.031,frost)
  }
  for(let j=0;j<36;j++){
    const a=tau*j/36
    k.block(radial(1.39,a,-.676),.162,.149,.18,j%3?steel:gold,a)
    const p=radial(1.391,a)
    k.disc(-.576,.029,.053,ink,.029,p.x,p.y,6)
    if (j%3===0)marking.block(radial(1.315,a,-.735),.047,.064,.12,pearl,a)
  }
  k.bead(-.524,1.474,.037,slate)
  marking.build(frame,'Berth worklights',true)
  const guide=approach.build(frame,'Approach and capture',true)
  const warning=uniform(0),captured=uniform(0)
  guide.material.fragmentNode=vec4(mix(vec3(.28,7.7,4.7).mul(captured.add(1)),vec3(13,.243,.04),warning),1)
  return function indicators(){
    warning.value=ctx.pilot.warning?1:0
    captured.value=ctx.pilot.docked?1:0
  }
}

export function makeStation(ctx:Stage) {
  const frame=new Group()
  frame.name='LANTERN-4'
  const k=new Kit()
  const rim=habitat(ctx,frame)
  spine(ctx,frame,k)
  const indicators=port(ctx,frame,k)
  k.build(frame,'Spine, couplings and transverse tanks')
  function update(){
    rim.rotation.z=.14+.014*ctx.pilot.clock
    indicators()
  }
  return {frame,update}
}
