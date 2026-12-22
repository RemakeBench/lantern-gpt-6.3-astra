import {Quaternion} from 'three'
import {openActor,topology,vec,axial,smooth} from './motion-lib.mjs'

const X=[1,0,0],Y=[0,1,0],Z=[0,0,1]
const pi=Math.PI, tau=2*pi
const scale=1.53
const basis=axial(Y,-pi/2-.189)
const orient=xyz=>vec(xyz).sub(vec([0,-.499755859375,.108])).applyQuaternion(basis).toArray()
const metric=xyz=>vec(xyz).multiplyScalar(scale).toArray()
const wrap=(n,m)=>n-m*Math.floor(n/m)
const mix=(from,to,f)=>({[from]:1-f,[to]:f})
const rigid=joint=>({[joint]:1})
const profile = {
  Left:{x:.203,y:.084,centre:.004,half:.197,r:.077},
  Right:{x:-.211,y:.084,centre:-.005,half:.196,r:.077},
}
const count=36
function perimeter({half:h,r}) { return 4*h+tau*r }

// Track coordinates follow a straight, a driven sprocket, a return, and a
// second sprocket. The lower run moves backward as the chassis moves forward.
function belt(side,s) {
  const {half:h,r}=profile[side]
  const l=perimeter(profile[side])
  const loops=Math.floor(s/l)
  s=wrap(s,l)
  if(s<2*h)return [r,s-h,loops*tau]
  if(s<2*h+pi*r) {
    const theta=(s-2*h)/r
    return [r*Math.cos(theta),h+r*Math.sin(theta),theta+loops*tau]
  }
  if(s<4*h+pi*r)return [-r,h-(s-2*h-pi*r),pi+loops*tau]
  const theta=pi+(s-4*h-pi*r)/r
  return [r*Math.cos(theta),-h+r*Math.sin(theta),theta+loops*tau]
}
function distance(side,[,y,z]) {
  const {half:h,r,y:height,centre}=profile[side]
  const dz=z-centre,dy=y-height
  if(dz>h)return 2*h+r*Math.atan2(dz-h,dy)
  if(dz< -h)return 4*h+pi*r+r*Math.atan2(-(dz+h),-dy)
  return dy>0 ? dz+h : 3*h+pi*r-dz
}
function makeTracks(a,add) {
  for (const [side,p] of Object.entries(profile)) {
    const base=side+'Bogie'
    const l=perimeter(p), d=l*scale
    add(base,'Underframe',[p.x,p.y,p.centre],side+'Leg')
    const roll=a.doc.createAnimation('Drive'+side).setExtras({metresPerLoop:d})
    const travel=Array.from({length:73},(_,i)=>i/72)
    const times=travel.map(n=>n*d/.65)
    for(let j=0;j<count;j++){
      const name=side+'Link'+j
      const from=l*j/count
      const [dy,dz,angle]=belt(side,from)
      add(name,base,[p.x,p.y+dy,p.centre+dz])
      const route=travel.map(t=>belt(side,from+l*t))
      a.track(roll,name,times,route.map(([y,z])=>metric([0,y,z])),'translation')
      a.track(roll,name,times,route.map(([,,theta])=>axial(X,theta-angle)))
    }
    for (const [i,z] of [p.centre+p.half,p.centre-p.half,-.113,-.056,0,.056,.113].entries()) {
      const name=side+'Hub'+i
      add(name,base,[p.x,i<2?p.y:.037,z],i===0?side+'Foot':i===1?side+'ToeBase':null)
      a.track(roll,name,times,travel.map(t=>axial(X,tau*(i<2?3:9)*t)))
    }
  }
}

function sections(actor,points) {
  const {groups,ids}=topology(actor)
  const assignments=new Map()
  const bindPart=(part,bone)=>{for(const i of part)assignments.set(i,bone)}
  for(const group of groups) {
    const pts=group.map(i=>points[i])
    const box=[0,1,2].map(j=>[Math.min(...pts.map(p=>p[j])),Math.max(...pts.map(p=>p[j]))])
    const [x,y,z]=box.map(([min,max])=>(min+max)*.5)
    const [[x0,x1],[y0,y1],[z0,z1]]=box
    const side=x>0?'Left':'Right'
    const p=profile[side]
    const w=x1-x0, h=y1-y0, depth=z1-z0
    if (y1<.18 && Math.abs(x)>.145 && w>.085 && (h<.055||depth<.058)) {
      bindPart(group,side+'Link')
    } else if (y1<.17 && Math.abs(x)>.146 && Math.abs(z-p.centre)>.16 && w<.085) {
      bindPart(group,side+'Hub'+(z>p.centre?0:1))
    } else if (y1<.068 && Math.abs(x)>.15 && depth<.060 && h>.035) {
      const index=Math.max(0,Math.min(4,Math.round(z/.056)+2))
      bindPart(group,side+'Hub'+(index+2))
    } else if(y1<.175 && Math.abs(x)>.115) {
      bindPart(group,side+'Bogie')
    } else if(x0>.25 && y1>.38 && z1<.02 && y0>.325) {
      bindPart(group,'Hose')
    } else if(y0>.585 && x1<.23) {
      bindPart(group,'Head')
    } else if(y1>.55 && y0>.43 && y0<.5) {
      bindPart(group,'Cable')
    }
  }
  return (i,[x,y,z])=>{
    const id=assignments.get(ids[i])
    if(id?.endsWith('Link')) {
      const side=id.startsWith('Left')?'Left':'Right'
      const frame=wrap(distance(side,[x,y,z])*count/perimeter(profile[side]),count)
      const j=Math.floor(frame)
      return mix(id+j,id+((j+1)%count),frame-j)
    }
    if(id==='Hose') {
      if(y<.52)return rigid('Boom')
      if(y<.68)return mix('Boom','Forearm',smooth(.554,.647,y))
      if(y<.84)return rigid('Forearm')
      return mix('Forearm','Nozzle',smooth(.873,.925,y))
    }
    if(id==='Cable')return mix('Chassis','Head',smooth(.46,.61,y))
    if(id)return rigid(id)
    if(x>.245 && y>.415)return rigid(y>.896?'Nozzle':y>.589?'Forearm':'Boom')
    if(y>.54)return mix('Chassis','Head',smooth(.565,.625,y))
    return rigid(y<.172?'Underframe':'Chassis')
  }
}

export async function keeper() {
  const a=await openActor('keeper')
  const add=(n,p,v,b)=>a.add(n,p,metric(v),b)
  const marker=(n,p,v)=>a.locator(n,p,metric(v))
  const pivot=[-.03,.60,-.023], shoulder=[.272,.383,-.069]
  const elbow=[.496,.596,-.077], wrist=[.418,.898,-.078]
  add('Underframe',null,[0,0,0],'Hips')
  add('Chassis','Underframe',[0,.175,0],'Spine02')
  add('Tower','Chassis',[-.03,.459,-.023],'Spine')
  add('Gaze','Tower',pivot,'neck')
  add('Head','Gaze',pivot,'Head')
  marker('LensLeft','Head',[.061,.726,.143])
  marker('LensRight','Head',[-.119,.744,.141])
  add('BoomPivot','Chassis',shoulder,'LeftShoulder')
  add('Boom','BoomPivot',shoulder,'LeftArm')
  add('ElbowPivot','Boom',elbow)
  add('Forearm','ElbowPivot',elbow,'LeftForeArm')
  add('NozzlePivot','Forearm',wrist)
  add('Nozzle','NozzlePivot',wrist,'LeftHand')
  marker('Spray','Nozzle',[.502,.993,-.081]).setRotation(
    new Quaternion().setFromUnitVectors(vec(Z),vec([.706,.708,0]).normalize()).toArray())
  makeTracks(a,add)
  const idle=a.doc.createAnimation('Idle')
  a.idle(idle,'Head','Head',.17)
  a.idle(idle,'Boom','LeftArm',.16,Z)
  a.idle(idle,'Forearm','LeftForeArm',.25,Z)
  a.idle(idle,'Nozzle','LeftHand',.27,Z)
  const mist=a.doc.createAnimation('Mist')
  const keys=[0,.5,1.35,2.2,3.2]
  a.track(mist,'BoomPivot',keys,[0,-.093,-.06,-.112,0].map(v=>axial(Z,v)))
  a.track(mist,'ElbowPivot',keys,[0,.17,.126,.196,0].map(v=>axial(Z,v)))
  a.track(mist,'NozzlePivot',keys,[0,-.49,-.80,-.42,0].map(v=>axial(Z,v)))
  const points=a.world.map(orient)
  const weights=sections(a,points)
  a.bind((_,i)=>({point:metric(points[i]),basis,weights:weights(i,points[i])}))
  await a.write({color:[2048,91],orm:[1536,88],normal:[2048,92]})
}
