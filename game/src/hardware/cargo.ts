import { Euler, Group, MathUtils, Quaternion, Vector3 } from 'three/webgpu'
import { Kit, type Finish, type V, bright, steel, seal, navy, gold, enamel, rust, sides, white } from '../hull/kit'
import type { Stage } from '../stage'

// The three colliders are centred on their visible bodies. Preserve the
// physical spin from Flight even after a second push or a bounce off a wall.
export function looseItems(ctx:Stage,finish:Finish,parent:Group) {
  const group=new Group()
  group.name='Transfer • loose equipment'
  parent.add(group)
  const water=ctx.place('bottle3',group,{y:.31})
  const card=checklist(finish,group)
  const pencil=marker(finish,group)
  const items=[water,card,pencil]
  const rates=[
    new Vector3(-.16,-.29,.926).normalize(),
    new Vector3(.52,.168,-.68).normalize(),
    new Vector3(.71,.06,-.86).normalize(),
  ]
  const rest=[
    new Quaternion().setFromEuler(new Euler(.02,.08,.018,'YXZ')),
    new Quaternion().setFromEuler(new Euler(.11,.442,.185,'YXZ')),
    new Quaternion().setFromAxisAngle(new Vector3(0,0,1),.35),
  ]
  const previous=[0,0,0], angle=[0,0,0]
  return ()=>{
    group.visible=ctx.pilot.eye.z>-26
    if(!group.visible)return
    for(let i=0;i<items.length;i++){
      const {pos,spin,vel}=ctx.pilot.cargo[i]
      // Ease the idle rate of the two broad laminates to .012 rad/s. Apply
      // the change to each increment so an impact cannot jump the pose.
      if(spin<previous[i])previous[i]=angle[i]=0
      const gain=i===2?1:.15+.85*MathUtils.smoothstep(vel.length(),0,.24)
      angle[i]+=(spin-previous[i])*gain
      previous[i]=spin
      const item=items[i]
      item.position.copy(pos)
      item.quaternion.setFromAxisAngle(rates[i],angle[i]).multiply(rest[i])
    }
  }
}

function checklist(f:Finish,parent:Group) {
  const k=new Kit(f,parent,'Transfer • lock check')
  // A riveted laminate printed on both sides, with a broken tether eyelet.
  k.plate([0,0,0],[.225,.3,.004],.012,gold)
  for(const s of sides)k.at([0,0,0],s>0?0:Math.PI,()=>{
    k.plate([0,0,.002],[.224,.299,.0005],.012,white,f.surface('inventory'),6)
    k.plate([0,.143,.004],[.045,.036,.004],.006,steel,f.metal)
    k.bolt(0,.132,.006,.0046)
  })
  k.rod([0,.157,0],[0,.164,0],.006,bright,f.metal)
  const ring:V[]=Array.from({length:21},(_,i)=>{
    const angle=(i/10-1)*Math.PI
    return [.013*Math.sin(angle),.174+.013*Math.cos(angle),0]
  })
  k.hose(ring,.0028,bright,f.metal,8,24)
  return k.finish()
}

function marker(f:Finish,parent:Group) {
  const k=new Kit(f,parent,'Transfer • retractable marker')
  const lacquer=f.surface('gasket')
  k.rod([0,-.096,0],[0,.098,0],.0145,enamel,lacquer,18)
  k.rod([0,-.103,0],[0,-.04,0],.0147,seal,f.rubber,18)
  for(let i=0;i<9;i++){
    const y=-.101+.007*i
    k.rod([0,y,0],[0,y+.004,0],.0159,navy,f.rubber,18)
  }
  k.rod([0,-.109,0],[0,-.103,0],.0135,enamel,lacquer,18)
  k.rod([0,-.117,0],[0,-.109,0],.011,steel,f.metal,18)
  k.rod([0,-.127,0],[0,-.117,0],.007,bright,f.metal,16)
  k.rod([0,-.136,0],[0,-.127,0],.003,seal,f.metal)
  k.rod([0,.088,0],[0,.108,0],.0148,steel,f.metal,18)
  k.rod([0,.092,0],[0,.095,0],.0156,bright,f.metal,18)
  k.rod([0,.108,0],[0,.114,0],.011,bright,f.metal,16)
  k.rod([0,.114,0],[0,.131,0],.0105,rust,f.paint,16)
  k.rod([0,.114,0],[0,.117,0],.011,seal,f.rubber,16)
  k.hose([[.013,.094,0],[.021,.094,0],[.023,.087,0],[.021,.038,0],
    [.016,.026,0],[.018,.021,0]],.0022,bright,f.metal,7,12)
  return k.finish()
}
