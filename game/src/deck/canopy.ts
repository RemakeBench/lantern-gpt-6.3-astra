import { Group,type Object3D } from 'three/webgpu'
import type { Stage } from '../stage'
import {
  brass,coal,honey,iron,ivory,Machine,oxide,petrol,rubber,steel,type Pair,
} from './machine'

const sides=[-1,1]

function seat(b:Machine,rim:Pair[]) {
  // Laminated pane edge, rubber D-section, screwed clamp and polished bearing
  // strip. The clear portion uses the visor composite shared with the suit.
  b.rim(rim,40,[[-38,-47],[8,-47],[11,-44],[11,-39],[9,-36],[-33,-36]],coal)
  b.rim(rim,40,[[9,-36],[14,-36],[16,-33],[16,-27],[13,-25],[9,-25]],0x628690)
  b.rim(rim,40,[[-20,-26],[10,-26],[12,-23],[12,-16],[10,-14],[7,-14],[5,-16]],rubber)
  b.rim(rim,40,[[-20,-22],[7,-22],[7,-15],[4,-13],[3,-8],[0,-6],[-9,-6]],0x33271e)
  b.rim(rim,40,[[-32,-34],[-32,-5],[-29,0],[-5,0],[-2,-3],[-2,-12],[-5,-15]],iron)
  b.rim(rim,40,[[-29,-.1],[-27,1.2],[-8,1.2],[-6,-.1]],coal)
  b.rim(rim,40,[[-2,-7],[1,-6],[2,-6.5],[2,-8]],brass)
  for(let i=0;i<rim.length;i++) {
    const [x,y]=rim[i],[u,v]=rim[(i+1)%rim.length]
    const distance=Math.hypot(u-x,v-y)
    const dx=(u-x)/distance,dy=(v-y)/distance
    const n=Math.floor((distance-95)/93)
    for(let j=0;j<=n;j++) {
      const s=53+j*(distance-106)/n
      b.bolt(x+dx*s+dy*16,y+dy*s-dx*16,1.3,4.35)
    }
  }
}

function post(b:Machine,side:number,outer:boolean) {
  const foot=outer?1007:644, top=outer?987:424
  const length=Math.hypot(foot-top,590)
  const angle=side*Math.atan2(foot-top,590)
  const w=outer?98:60
  b.at(side*foot,-104,2,0,0,angle,()=>{
    b.plate(0,length/2,-6,w+60,length+115,67,8,3,coal)
    b.plate(0,length/2,10,w+13,length+8,37,8,3,rubber)
    b.plate(0,length/2,23,w+6,length,23,5,2.5,iron)
    b.plate(0,length/2,29,w,length,17,5,1.7,coal)
    // Use one of the four longitudinal chases from the generated mullion map.
    const u=side<0?.011:.763
    b.decal(0,length/2,29.5,w-4,length-8,'cameraShell',u,0,u+.213,1)
    if(outer)return
    for(const s of sides) {
      const x=s*(w*.5+2)
      b.tube([x,8,25],[x,length,25],1.9,1.9,steel,8,false)
    }
    b.plate(side*9,length/2,31,17,length-45,4,2,.9,rubber)
    for(const offset of [4.5,12.5]) {
      const x=side*offset
      b.tube([x,24,28],[x,52,36],3.4,3.4,coal,8,false)
      b.tube([x,52,36],[x,length-50,36],3.42,3.42,offset<9?rubber:brass,8,false)
      b.tube([x,length-50,36],[x,length-28,27],3.38,3.38,coal,8,false)
    }
    for(let n=0;n<7;n++) {
      const y=78+n*(length-147)/6
      b.bolt(-side*13,y,30,6.05)
      if(n===1||n===3||n===5) {
        b.plate(side*8,y,41,25,12,4.2,2.3,1.15,iron)
        for(const x of [-3,19])b.plate(x*side,y,40,3.9,12,12,1,.42,steel)
      }
    }
    b.plate(0,26,47,91,75,67,9,4,coal)
    b.plate(0,47,54,94,35,12,5,1.8,iron)
    for(const x of [-38,38])b.bolt(x,47,54.1,5)
    b.plate(0,47,55.4,59,17,4,2,.5,rubber)
    b.decal(0,47,55.6,54,13,'control',.365,.378,.475,.4)
  })
}

function taskLight(b:Machine,s:number) {
  b.at(s*303,443,-833,.26,0,0,()=>{
    b.plate(0,25,0,229,112,112,14,6,coal)
    b.plate(0,-2,16,222,67,24,11,3.4,iron)
    b.plate(0,-2,21,212,57,15,8,2.2,rubber)
    b.plate(0,-2,26,179,47,7,6,2,ivory)
    b.plate(0,-2,28,173,41,6,4,1.7,[1.64,1.17,.605],'lamp')
    for(let n=-2;n<=2;n++)b.plate(n*29,-2,32,3.6,48,10,1.4,.7,steel)
    b.plate(0,23,37,191,9,31,3,1.45,coal)
    b.fasten(0,-2,22,198,39,5.35)
  })
}

function brow(b:Machine) {
  b.plate(0,550,-938,2470,136,155,18,5,rubber)
  b.plate(0,533,-909,2009,99,84,11,4.5,iron)
  b.plate(0,524,-904,1962,75,11,5,1.8,coal)
  b.plate(0,497,-885,1874,14,26,4,1.5,iron)
  b.plate(0,504,-843,878,136,111,32,8,iron)
  b.plate(0,475,-819,434,90,51,14,4.2,coal)
  b.plate(0,467,-812,383,61,12,11,2.4,petrol)
  b.fasten(0,456,-812,355,20,4)
  for(let n=-2;n<=2;n++) {
    const x=n*57
    b.plate(x,459,-805,54,31,9,4,1.2,rubber)
    b.plate(x,459,-800,46,23,8,3,1.35,n===-2?honey:coal,n===-2?'lamp':'metal')
  }
  for(const s of sides) {
    taskLight(b,s)
    b.at(s*651,502,-874,0,-s*.055,0,()=>{
      b.plate(0,0,0,387,97,61,14,5,coal)
      b.plate(0,0,7,369,86,13,8,3,iron)
      b.plate(44*s,0,10,178,69,9,9,2,rubber)
      for(let n=-3;n<=3;n++)b.plate(44*s,n*9,14,164,5,7,2,1.1,iron)
      for(let n=0;n<3;n++) {
        const x=s*(-75-n*32)
        b.plate(x,-3,10,29,48,7,3,1.2,rubber)
        b.plate(x,-6,19,24,36,12,3,1.1,n===1?oxide:coal)
      }
      b.fasten(0,0,7,344,64,4.3)
    })
  }
}

function coaming(b:Machine) {
  b.plate(0,-276,-957,2470,376,113,17,8,coal)
  b.plate(0,-134,-926,2390,76,58,8,2.6,iron)
  b.plate(0,-150,-917,2311,87,27,8,3,coal)
  b.plate(0,-118,-907,2207,12,15,4,2,steel)
  for(let n=-11;n<=11;n++)b.bolt(n*83,-118,-906,4.3)
  b.at(0,-130,-942,-Math.PI*.5,0,0,()=>{
    b.plate(0,0,0,2340,193,276,26,9,coal)
    for(let i=-3;i<=3;i++) {
      const x=i*313
      b.plate(x,0,5,301,143,18,14,4,iron)
      b.plate(x,0,9,288,132,11,11,3,coal)
      b.fasten(x,0,9,266,111,5.1)
      b.decal(x,0,9.5,240,112,'cameraShell',.079,.12,.162,.68)
    }
  })
}

export function canopy(ctx:Stage,parent:Object3D) {
  const window=new Group()
  window.name='Tug 9 • forward pressure shell'
  parent.add(window)
  const b=new Machine()
  b.at(0,0,-954,0,0,0,()=>{
    seat(b,[[-599,-104],[599,-104],[379,486],[-379,486]])
    for(const s of sides) {
      const glass:Pair[]=[[693*s,-104],[980*s,-104],[925*s,486],[473*s,486]]
      b.at(0,0,-.64,0,0,0,()=>seat(b,s>0?glass:glass.reverse()))
      post(b,s,false)
      post(b,s,true)
      b.plate(1193*s,125,-3,425,1120,83,15,4,coal)
    }
  })
  brow(b)
  coaming(b)
  b.install(ctx,window,'Pressure seats, work lamps and moulded glare shield')
  return window
}
