import { Group,type Object3D } from 'three/webgpu'
import type {Stage} from '../stage'
import {canvas,face} from './glass'
import {type} from './letter'
import {brass,coal,cool,honey,iron,ivory,Machine,petrol,rubber,steel} from './machine'

function nameplates() {
  const {pen,map}=canvas(400,200,2)
  pen.fillStyle='#1b292c'
  pen.fillRect(0,0,400,200)
  pen.fillStyle='#d7cdb1'
  pen.fillRect(0,0,120,36)
  pen.fillRect(0,36,90,31)
  type(pen,'DOCK A',60,18,18,'#181c20',105)
  type(pen,'RCS',45,51.5,15,'#181c20',68)
  type(pen,'CONTACT MAX',207,18,15.7,'#e5ded0',138)
  type(pen,'0.30 M/S',207,57,22,'#ffba57',136)
  type(pen,'CAM 02  /  STBD',129,106,16,'#e0ddca',230)
  type(pen,'L  /  LIN',66,156,14,'#e8e0ce',109)
  type(pen,'R  /  ROT',218,156,14,'#e8e0ce',109)
  map.name='Tug 9 • unit plates'
  return map
}

function pedestal(b:Machine,s:number) {
  b.at(s*231,-319,-568,-Math.PI/2,0,0,()=>{
    b.plate(0,0,0,183,339,120,19,8,coal)
    b.plate(0,0,5,166,245,13,14,3,iron)
    b.plate(0,0,7,159,239,6,14,2,petrol)
    b.fasten(0,0,7.1,139,215,5.5)
    const u=s<0?0:.38
    b.decal(0,-90,7.6,75,21,'letter',u,.685,u+.33,.875)
  })
}

function controlBank(b:Machine,s:number) {
  b.at(s*465,-271,-757,-.35,-s*.49,0,()=>{
    b.plate(0,0,-5,521,381,116,22,7,coal)
    b.plate(0,0,6,499,342,36,16,5.4,iron)
    b.plate(0,0,12,481,324,13,13,4,rubber)
    b.plate(0,0,15,467,314,11,11,2.7,steel)
    const step=.715,top=s<0?0:218
    const X=(n:number)=>(n-330)*step, Y=(n:number)=>(214+top-n)*step
    b.decal(0,0,15.4,660*step,428*step,'control',0,top/660,1,(top+428)/660)
    // Extrude the switches at their actual centres in the generated atlas.
    const lever=(col:number,row:number,reversed=false)=>{
      const x=X(col),y=Y(row),t=reversed?-1:1
      b.tube([x,y,15.5],[x,y,18.5],9.4,8,steel,6)
      b.tube([x,y,18.6],[x,y,22.2],6.4,6.2,coal,12)
      b.tube([x,y,22],[x,y+7*t,33],2.45,2.2,steel,8)
      b.tube([x,y+7*t,32],[x,y+11*t,40],2.5,3.34,reversed?ivory:iron)
    }
    const dial=(x:number,y:number,angle:number)=>b.at(x,y,15.5,0,0,angle,()=>{
      b.tube([0,0,0],[0,0,3],14,13.7,steel,18)
      b.tube([0,0,3],[0,0,17],13,12.1,coal,24)
      b.tube([0,0,17],[0,0,19],12.1,10.6,iron,24)
      b.plate(0,5,20,1.9,9,1.6,.7,.33,ivory)
      for(let j=0;j<14;j++) {
        const u=j*2*Math.PI/14
        const a=Math.sin(u)*12.5,c=Math.cos(u)*12.5
        b.tube([a,c,4],[a*.96,c*.96,16],1.33,.91,iron,5)
      }
    })
    for(let j=0;j<6;j++) {
      for(const left of [true,false]) {
        const col=(left?71:370)+43.6*j
        if(j!==0||left)lever(col,394,(j%2===1)!==left)
      }
    }
    if(s<0) {
      for(const col of [70,115,254,366,411,547])lever(col,101,col===70||col===547)
      dial(X(206),Y(101),.52)
      dial(X(455),Y(101),-.46)
      for(const col of [155,294,507,587]) {
        b.plate(X(col),Y(102),21,14,32,8,2,.8,rubber)
        b.plate(X(col),Y(97),23,13,18,6,2,.7,iron)
      }
    } else {
      for(const col of [72,112,153,196,375,417,458,501,545,589])lever(col,594,col>500)
    }
    for(const col of [70,112,155,198])lever(col,280,col===112)
    b.plate(0,157,22,478,12,21,3,1.2,coal)
    b.plate(0,158,24,454,2,7,.8,.4,steel)
    for(const x of [-225,0,225])b.bolt(x,157,24,4)
  })
}

function housing(b:Machine) {
  b.plate(0,-86,-47,241,21,99,7,2.2,iron)
  b.plate(0,0,-16,276,180,103,16,5,coal)
  b.plate(0,0,-6,269,173,21,11,3.4,iron)
  b.plate(0,0,-2,259,163,14,8,1.9,rubber)
  b.fasten(0,0,-4.5,249,153,4.3)
  b.plate(0,86,9,270,10,42,4,1.6,coal)
  b.plate(0,87,10,247,2.4,4,1,.44,iron)
}

function leftPanel(b:Machine) {
  housing(b)
  b.plate(0,0,-.72,241,146,8,6,1.7,petrol)
  b.plate(50,19,2,130,100,6,4,1.2,coal)
  b.decal(50,49,2.4,117,28,'letter',0,0,.30,.18)
  b.decal(50,8,2.4,124,57,'letter',.33,0,.705,.38)
  b.fasten(50,49,2.7,104,17,1.88)
  // Embroidered mission patch fixed to the matching dark backing puck.
  b.at(-67,18,0,0,0,0,()=>{
    b.tube([0,0,0],[0,0,4],49,47,coal,40)
  })
  b.decal(-67,18,4.7,81,101,'badge')
  b.plate(0,-53,4,225,26,8,4,1.5,coal)
  b.decal(-69,-53,4.3,72,19,'letter',0,.18,.225,.335)
  b.plate(38,-53,7,133,22,7,3,.92,rubber)
  for(let j=0;j<8;j++) {
    const x=-18+16*j
    b.plate(x,-53,10,12,15,7,2.4,.85,j<5?honey:iron,j<5?'lamp':'metal')
  }
}

function rightPanel(b:Machine) {
  housing(b)
  b.plate(0,5,-1,245,142,4,7,1.1,iron)
  b.plate(0,5,.2,238,136,3,6,1.2,rubber)
  b.plate(0,-71,2,224,16,5,2,.8,coal)
  b.decal(-27,-71,2.4,137,14,'letter',0,.46,.645,.6)
  for(let j=0;j<3;j++) {
    const x=63+16*j
    b.tube([x,-71,2],[x,-71,4],5,4.8,steel,12)
    b.tube([x,-71,4],[x,-71,5],3.7,3.4,j===0?cool:rubber,12,true,j===0?'lamp':'metal')
  }
}

const yaw=.579, pitch=-.13
export function wings(ctx:Stage,parent:Object3D) {
  const bank=new Group()
  parent.add(bank)
  bank.name='RCS • trim and starboard repeater'
  const m=new Machine()
  for(const s of [-1,1]) {
    pedestal(m,s)
    controlBank(m,s)
    m.at(s*519,-66,-733,pitch,-s*yaw,0,()=>{
      if(s>0)rightPanel(m)
      else leftPanel(m)
    })
  }
  m.install(ctx,bank,'Equipment wings',nameplates())
  const starboard=new Group()
  starboard.position.set(519,-66,-733)
  starboard.rotation.set(pitch,-yaw,0,'YXZ')
  bank.add(starboard)
  const relay=face(starboard,'Camera 02 • Seedance starboard downlink',ctx.feed,
    0,5,.78,232,130.5,6.4,1.64,ctx)
  return {bank,relay}
}
