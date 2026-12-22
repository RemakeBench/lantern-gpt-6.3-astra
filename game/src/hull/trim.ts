import type { Material } from 'three/webgpu'
import { rails } from '../dynamics'
import {
  bone, bright, cable, deck, enamel, gold, Kit, navy, petrol, repair, rightAngle,
  rust, seal, sides, steel, type V, white,
} from './kit'

// Retainer, recessed louvres, a paired lamp and the black and gold sill markings
// recur with the same dimensions in the transfer tube, racks and observation bay.
export function grille(k:Kit,p:V,w:number,h:number,n:number,colour:V=steel){
  const [x,y,z]=p
  k.box([x,y,z-.006],[w+.025,h+.025,.021],navy)
  k.box([x,y,z+.004],[w,h,.013],seal,k.f.rubber)
  for(let i=1;i<=n;i++) k.box([x,y+(i/(n+1)-.5)*h,z+.014],[w*.963,h*.45/(n+1),.014],colour,k.f.metal)
}

export function hazard(k:Kit,p:V,w:number,h:number,count:number) {
  const [x,y,z]=p
  k.box([x,y,z-.011],[w+.066,h+.047,.022],navy)
  k.box([x,y,z],[w,h,.006],seal,k.f.rubber)
  const pitch=w/count,slant=.52
  for(let i=0;i<count;i++)k.at([x-w*.5+pitch*(i+.5),y,z+.004],0,()=>{
    k.face([0,0,0],pitch*.42,h*.99,k.f.surface('gasket'),enamel)
  },0,-slant)
}

export function marker(k:Kit,p:V,colour:V,mat:Material=k.f.steady,w=.16,h=.048) {
  const [x,y,z]=p
  k.plate([x,y,z],[w+.076,h+.058,.038],.019,navy)
  k.plate([x,y,z+.021],[w+.039,h+.026,.025],.016,steel,k.f.metal)
  k.plate([x,y,z+.033],[w+.012,h+.013,.019],.016,seal,k.f.rubber)
  k.plate([x,y,z+.045],[w,h,.023],Math.min(h*.42,.015),colour,mat)
  k.box([x,y+h/2+.024,z+.026],[w+.074,.011,.067],deck)
  for(const s of sides) {
    k.rod([x+s*w*.27,y-h/2-.016,z+.058],[x+s*w*.27,y+h/2+.018,z+.058],.0034,steel,k.f.metal,6)
    k.rod([x+s*(w/2+.026),y,z+.018],[x+s*(w/2+.026),y,z+.022],.006,bright,k.f.metal,6)
  }
}

export function grab(k:Kit,p:V,h:number,out=.135,r=.022,paint:V=enamel) {
  const [x,y,z]=p, rise=h*.5
  for(const s of sides){
    const v=y+s*rise
    k.plate([x,v,z+.006],[r*4.9,r*6.4,.019],r*1.14,navy)
    k.plate([x,v,z+.018],[r*4.1,r*5.9,.013],r*.94,steel,k.f.metal)
    for(const b of sides) k.rod([x,v+b*r*2.23,z+.023],[x,v+b*r*2.23,z+.029],r*.34,bright,k.f.metal,6)
    k.rod([x,v,z+.024],[x,v,z+.046],r*1.57,deck,k.f.metal,12)
    k.rod([x,v,z+.045],[x,v,z+.057],r*1.37,bright,k.f.metal,12)
    const a=v-s*.091
    k.rod([x,a,z+out],[x,a+s*.013,z+out],r*1.074,seal,k.f.rubber,10)
    k.rod([x,a+s*.013,z+out],[x,a+s*.022,z+out],r*1.078,bright,k.f.metal,10)
  }
  const top=y+rise,bottom=y-rise,front=z+out,bend=Math.min(.056,out*.35)
  const mat=paint===enamel?k.f.surface('gasket'):k.f.paint
  // A straight centre prevents the long grip from bowing between return bends.
  k.rod([x,bottom+bend,front],[x,top-bend,front],r,paint,mat,12)
  for(const s of sides) {
    const v=y+s*rise
    k.hose([[x,v,z+.053],[x,v,front-bend],[x,v-s*.305*bend,front-.30*bend],
      [x,v-s*bend,front],[x,v-s*(bend+.019),front]],r,paint,mat,10,7)
  }
}

export function railRun(k:Kit,near:number,far:number){
  for(const rail of rails){
    const x=rail.x,s=Math.sign(x),start=Math.min(near,rail.start),end=Math.max(far,rail.end)
    if(end>=start)continue
    const paint=k.f.surface('gasket')
    const step=1.98
    for(let z=start;z>end;z-=step){
      k.rod([x,-.32,z],[x,-.32,Math.max(z-step,end)],.0325,enamel,paint,14)
    }
    for(let z=rail.start;z>=rail.end;z-=2){
      if(z>start||z<end||z===near&&near!==rail.start)continue
      const offset=z<=-15&&z>=-21?.124:.183
      k.at([x+s*offset,-.32,z],-s*rightAngle,()=>{
        k.plate([0,0,-.034],[.135,.145,.104],.02,navy)
        k.box([0,0,.021],[.087,.105,.018],steel,k.f.metal)
        k.rod([0,0,.027],[0,0,offset],.027,bright,k.f.metal)
        k.rod([0,0,.025],[0,0,.052],.037,deck,k.f.metal)
        k.rod([-.047,0,offset],[.047,0,offset],.044,seal,k.f.rubber)
        for(const j of sides){
          k.rod([j*.033,0,offset],[j*.049,0,offset],.045,bright,k.f.metal)
          k.rod([j*.061,0,offset],[j*.077,0,offset],.034,navy,k.f.rubber)
          k.rod([j*.095,0,offset],[j*.102,0,offset],.034,bone,k.f.paint)
        }
      })
    }
  }
}

function ceiling(k:Kit,z:number,length:number,garden:boolean,transfer:boolean) {
  k.at([0,1.60,z],0,()=>{
    for(const s of sides) {
      k.box([s,0,-.02],[1.966,length-.035,.04],garden?[.58,.66,.59]:white,k.f.surface('sill',1))
      k.box([s*.927,0,.037],[.132,length-.055,.087],deck)
      k.box([s*.927,0,.087],[.068,length-.056,.024],steel,k.f.metal)
      if(garden)continue
      k.face([s*1.347,0,.004],.692,length-.045,k.f.surface('bus',1),[.69,.74,.75])
      for(let c=0;c<5;c++) {
        const x=s*(1.059+c*.135),r=c%2?.027:.037,v=.079+c*.015
        const palette=[seal,rust,steel,cable,petrol]
        k.rod([x,-length*.5,v],[x,length*.5,v],r,palette[c],c===2?k.f.metal:k.f.paint,9)
        if(length>1.3) {
          for(const j of sides)k.rod([x,j*.637,v],[x,j*.665,v],r*1.17,bright,k.f.metal,8)
        }
      }
      if(length>1.3) {
        for(const d of [-.557,.394]) {
          for(const edge of [1.004,1.723])k.box([s*edge,d,.102],[.021,.046,.22],steel,k.f.metal)
          k.box([s*1.364,d,.21],[.752,.046,.022],steel,k.f.metal)
          for(const edge of [1.004,1.723])k.rod([s*edge,d,.221],[s*edge,d,.227],.013,bright,k.f.metal,6)
        }
      }
      k.box([s*1.88,0,.132],[.231,length-.028,.282],repair)
      k.box([s*1.763,0,.111],[.038,length-.032,.224],navy)
    }
    if(transfer&&length>1.3){
      k.box([0,0,.053],[.737,.162,.081],deck)
      k.box([0,0,.099],[.701,.133,.018],steel,k.f.metal)
      k.box([0,0,.117],[.663,.113,.019],repair)
    }
  },rightAngle)
}

// Securing straps on the gridded boot plates. The buckles protrude just above
// the deck so they stay out of the clear corridor even when approached inverted.
function stirrup(k:Kit,s:number,at:number) {
  k.at([s*.33,at,0],0,()=>{
    k.plate([0,0,.019],[.267,.451,.029],.043,steel,k.f.metal)
    k.plate([0,0,.041],[.194,.407,.022],.025,seal,k.f.rubber)
    for(let j=-4;j<=4;j++) k.box([0,j*.039,.057],[.158,.011,.01],deck)
    for(const j of sides) {
      k.box([j*.106,0,.051],[.032,.189,.025],deck)
      k.rod([j*.106,-.09,.065],[j*.106,.09,.065],.009,steel,k.f.metal,7)
      k.at([j*.076,0,.108],j*.805,()=>{
        k.box([0,0,0],[.151,.068,.011],cable,k.f.rubber)
      })
    }
    k.box([0,0,.162],[.059,.073,.017],bright,k.f.metal)
    k.box([0,0,.172],[.043,.043,.005],navy)
    k.box([0,-.136,.058],[.091,.019,.009],gold)
  },0,s*.088)
}

function flooring(k:Kit,z:number,length:number,garden:boolean,transfer:boolean) {
  k.at([0,-1.60,z],0,()=>{
    for(const s of sides){
      if(garden){
        k.box([s*1.554,0,-.018],[.882,length-.025,.036],white,k.f.surface('tread',0))
        k.box([s*.554,0,-.02],[1.096,length-.027,.04],[.33,.399,.397],k.f.surface('roverDeck',0),
          [s<0?0:.5,0,.5,1])
        k.box([s*.719,0,.027],[.063,length-.024,.065],deck)
        k.box([s*.719,0,.059],[.042,length-.027,.008],steel,k.f.metal)
        for(let d=-.75;d<length/2;d+=.5) {
          k.box([s*.627,d,.008],[.021,.38,.009],enamel,k.f.surface('gasket'))
        }
      } else {
        k.box([s*.49,0,-.022],[.955,length-.027,.044],transfer?[.53,.60,.685]:[.247,.317,.359],
          k.f.surface('liner',0),[s<0?0:.5,0,.5,1])
        k.box([s*1.49,0,-.022],[.994,length-.027,.044],white,k.f.surface('tread',0))
        k.box([s*.977,0,.006],[.048,length-.024,.028],steel,k.f.metal)
        for(const d of sides){
          const v=d*length*.23
          k.plate([s*1.347,v,.011],[.394,length*.321,.025],.039,navy)
          k.box([s*1.347,v,.028],[.331,length*.292,.014],seal,k.f.rubber)
          const slots=length>1.35?11:6
          for(let i=1;i<=slots;i++){
            k.box([s*1.347,v+(i/(slots+1)-.5)*length*.28,.036],[.31,.015,.006],deck)
          }
        }
        if(transfer&&length>1.5) {
          stirrup(k,s,Math.sin(z*8.5)*.39+s*.057)
          for(let i=0;i<3;i++) k.box([s*.691,.226+.065*i,.005],[.209,.027,.008],navy)
        }
      }
      k.box([s*1.907,0,.084],[.162,length-.023,.192],navy)
    }
  },-rightAngle)
}

// Panel cadence shares the baker's datum even when a 2 m pair straddles a room.
export function pressureTube(k:Kit,start:number,end:number,zone:'transfer'|'bay'|'service'|'garden'|'cupola'){
  const transfer=zone==='transfer',garden=zone==='garden'
  const z=(start+end)/2
  for(const s of sides) {
    k.box([0,s*1.659,z],[4.145,.035,start-end+.001],seal,k.f.rubber)
    if(s>0&&transfer)continue // the starboard wall has real cuts for the six ports
    k.box([s*2.063,0,z],[.035,3.346,start-end+.001],seal,k.f.rubber)
  }
  for(let j=Math.floor(-start/2);-j*2>end;j++){
    const near=Math.min(start,-j*2),far=Math.max(end,-2*j-2)
    const centre=(near+far)/2,len=near-far
    ceiling(k,centre,len,garden,transfer)
    flooring(k,centre,len,garden,transfer)
    for(const s of sides) {
      if(transfer&&s>0&&j<6)continue
      k.at([s*2,0,centre],-s*rightAngle,()=>{
        const tint:V=zone==='service'?[.34,.48,.52]:zone==='bay'?[.47,.533,.58]:garden?[.245,.403,.387]:white
        k.box([0,0,-.022],[len-.029,3.165,.044],tint,k.f.surface(zone==='bay'?'bus':'liner',s<0?2:3))
        if(s>0&&transfer)k.box([0,0,-.056],[len+.01,3.37,.036],seal)
      })
    }
  }
}

// A glazed service light with an enamel hood, end clamps and a frosted tube.
export function overhead(k:Kit,p:V,width:number,colour:V,depth=.12,mat:Material=k.f.steady){
  const [x,y,z]=p
  k.box([x,(y+1.6)/2+.033,z],[width+.179,1.6-y-.03,depth+.128],deck)
  k.box([x,y+.046,z],[width+.129,.052,depth+.079],steel,k.f.metal)
  k.box([x,y+.025,z],[width+.049,.042,depth+.039],seal,k.f.rubber)
  k.box([x,y+.007,z],[width,.025,depth],colour,mat)
  for(const s of sides){
    k.box([x+s*width*.35,y-.009,z],[.009,.009,depth+.054],steel,k.f.metal)
    k.box([x+s*(width/2+.03),y+.025,z],[.049,.079,depth+.111],repair)
  }
}

