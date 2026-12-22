import {Quaternion} from 'three'
import {openActor,smooth,axial,vec,topology} from './motion-lib.mjs'
import {atlas} from './motion-atlas.mjs'

// Coordinates are landmarks on the actual Tripo glove in its authored A pose.
// These four fingertips are disconnected below the knuckles on each glove.
// The thumb has a separate web emerging on the inner side of the palm.
const fingers = [
  ['Index',  .139,.297, .009,-.007,-.019,-.029],
  ['Middle', .120,.306, .005,-.015,-.029,-.041],
  ['Ring',   .096,.309, .004,-.015,-.029,-.042],
  ['Pinky',  .075,.309, .003,-.013,-.024,-.034],
]
const thumb = [[.109,.028,.273],[.123,.016,.267],[.134,.007,.259],[.137,0,.257]]
const lerp = (a,b,v)=>({[a]:1-v,[b]:v})
const cyclic = new Quaternion(.5,.5,.5,.5)

export async function suit() {
  const a = await openActor('suit')
  const ax = [0,0,0]
  a.add('Hips',null,ax,'Hips')
  a.add('Spine02','Hips',ax,'Spine02')
  a.add('Spine01','Spine02',ax,'Spine01')
  a.add('Spine','Spine01',ax,'Spine')
  const breathe=a.doc.createAnimation('Idle')
  const arms={}
  for(const sign of [-1,1]) {
    const side=sign<0?'Left':'Right'
    const wrist=[.078,.05,sign*.274]
    const tip=[sign*.23,0,0]
    const elbow=[.018,.146,.202]
    const foreAxis=vec(wrist).sub(vec([elbow[0],elbow[1],elbow[2]*sign])).normalize().applyQuaternion(cyclic)
    const basis=new Quaternion().setFromUnitVectors(foreAxis,vec([0,0,-1])).multiply(cyclic)
    const place=([x,y,z])=>vec([x,y,Math.abs(z)*sign]).sub(vec(wrist)).applyQuaternion(basis)
      .multiplyScalar(1.83).add(vec(tip)).toArray()
    const local=axis=>vec(axis).applyQuaternion(basis).toArray()
    arms[sign]={side,basis,place}
    const hand=side+'Hand'
    a.add(side+'Mount','Spine',tip)
    const chain=[
      ['Shoulder',[.001,.227,.145]],
      ['Arm',[.006,.189,.174]],
      ['ForeArm',elbow],
      ['Hand',wrist],
    ]
    let parent=side+'Mount'
    for (const [i,[suffix,anchor]] of chain.entries()) {
      const name=side+suffix
      a.add(name,parent,place(anchor),name)
      a.idle(breathe,name,name,[.018,.029,.08,.13][i])
      parent=name
    }
    // Tool grip markers follow the hand. The two tip markers follow the
    // terminal phalanges so a point action can meet small buttons precisely.
    a.locator(side+'Grip',hand,place([.108,0,.285]))
    a.locator(side+'Cuff',side+'ForeArm',place([.073,.06,.271]))
    for(const [digit,x,z,root,middle,end,top] of fingers) {
      const name=hand+digit
      a.add(name+'1',hand,place([x-.004,root,z-.003]))
      a.add(name+'2',name+'1',place([x,middle,z]))
      a.add(name+'3',name+'2',place([x,end,z-.001]))
      if(digit==='Index') a.locator(side+'IndexPad',name+'3',place([x,top,z-.002]))
    }
    a.add(hand+'Thumb1',hand,place(thumb[0]))
    a.add(hand+'Thumb2',hand+'Thumb1',place(thumb[1]))
    a.add(hand+'Thumb3',hand+'Thumb2',place(thumb[2]))
    a.locator(side+'ThumbPad',hand+'Thumb3',place(thumb[3]))

    for(const point of [false,true]) {
      const clip=a.doc.createAnimation((point?'Point':'Grip')+side)
      const times=[0,.11,.25,.39,.49]
      for(const [j,[digit]] of fingers.entries()) {
        for(let i=0;i<3;i++) {
          const turns = point && j===0 ? [-.44,-.08,-.03] : [.67+j*.035,1.07,.59]
          const rotation = turns[i]*sign
          const keys=times.map(t=>axial(local([1,0,0]),rotation*smooth(.006*(3-j)+.026*i,.44+.012*i,t)))
          a.track(clip,hand+digit+(i+1),times,keys)
        }
      }
      for(let i=0;i<3;i++) {
        const keys=times.map(t=>{
          const s=smooth(.04+.022*i,.49,t)
          return axial(local([0,0,1]),-[.41,.26,.16][i]*s)
            .multiply(axial(local([0,1,0]),sign*[.19,.17,.07][i]*s))
        })
        a.track(clip,hand+'Thumb'+(i+1),times,keys)
      }
    }
  }

  // Distal fingers can pass closer to a neighbouring knuckle than their own.
  // Identify them by connectivity, then smooth across the webbing only.
  const fingersOnly=topology(a,([,y,z])=>y<-.006&&y>-.07&&Math.abs(z)>.2)
  const tags=new Map()
  for(const group of fingersOnly.groups) {
    const centre=group.reduce((n,i)=>n+a.world[i][0]/group.length,0)
    const closest=fingers.reduce((u,v)=>Math.abs(centre-u[1])<Math.abs(centre-v[1])?u:v)
    for(const i of group) tags.set(i,closest)
  }
  function skin(point,index) {
    const [x,y,raw]=point, z=Math.abs(raw)
    const {place,basis,side}=arms[Math.sign(raw)]
    const hand=side+'Hand', elbow=side+'ForeArm'
    const thumb=hand+'Thumb'
    let weights
    if (y<.034 && x>.10 && z<.279) {
      if(y>.021)weights=lerp(hand,thumb+'1',smooth(.034,.021,y))
      else if(y>.010)weights=lerp(thumb+'1',thumb+'2',smooth(.021,.011,y))
      else weights=lerp(thumb+'2',thumb+'3',smooth(.010,.004,y))
    } else if (y<.021 && z>.278) {
      const distance=([,xc,zc])=>(x-xc)**2+(z-zc)**2
      const digit=tags.get(fingersOnly.ids[index])??fingers.reduce((best,current)=>distance(best)<distance(current)?best:current)
      const [name,,,start,middle,end]=digit
      const knuckle=hand+name
      if (y>middle+.006) weights=lerp(hand,knuckle+'1',smooth(start+.011,start-.004,y))
      else if(y>(end+middle)/2) weights=lerp(knuckle+'1',knuckle+'2',smooth(middle+.006,(end+middle)/2,y))
      else weights=lerp(knuckle+'2',knuckle+'3',smooth((end+middle)/2,end-.006,y))
    } else {
      const projection=(x-.078)*.45+(.05-y)*.72+(z-.274)*.53
      if(projection<-.14) weights=lerp(side+'Shoulder',side+'Arm',smooth(-.201,-.14,projection))
      else if(projection<-.05) weights=lerp(side+'Arm',elbow,smooth(-.14,-.084,projection))
      else weights=lerp(elbow,hand,smooth(-.002,.027,projection))
    }
    return {point:place(point),basis,weights}
  }

  // Trim on the upper sleeve, behind the elbow. Keep the full cuff and both
  // orange bands, including the detached ring and button islands.
  const keep=([,y,z])=>y>-.07&&Math.abs(z)>.12&&y<.26&&y-.7*(Math.abs(z)-.18)<.187
  const {ids,adjacency}=topology(a,keep)
  let data=new Map([...adjacency.keys()].map(i=>[i,skin(a.world[i],i)]))
  for(let pass=0;pass<4;pass++){
    const updated=new Map(data)
    for(const [v,neighbors] of adjacency){
      const y=a.world[v][1]
      if(y>.060||!neighbors.size)continue
      const strength=y < -.01 ? .32 : .58
      const weights={}
      const add=(i,f)=>{for(const [b,value] of Object.entries(data.get(i).weights))weights[b]=(weights[b]??0)+f*value}
      add(v,1-strength)
      for(const i of neighbors)add(i,strength/neighbors.size)
      updated.set(v,{...data.get(v),weights})
    }
    data=updated
  }
  a.bind((_,i)=>data.get(ids[i]),keep)
  const {side,pack}=atlas(a.prim,a.images.color.getSize()[0])
  await a.write({color:[side,96],orm:[side,92],normal:[side,96]},pack)
}
