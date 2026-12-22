import { Group, Vector3 } from 'three/webgpu'
import { targets } from '../dynamics'
import {
  Kit, type Finish, seal, navy, deck, repair, petrol, steel, bright,
  sides, cable, rust, brass, white,
} from '../hull/kit'
import { grille, hazard } from '../hull/trim'
import type { Stage } from '../stage'
import { guide } from './threshold'

// Build a solid bulkhead all the way to the hull. A pair of collars, one
// on each side of the door track, conceals the pocket on the port side.
function wall(f:Finish,parent:Group){
  const k=new Kit(f,parent,'Hatch 05 • pressure collar')
  function skin(x:number,y:number,z:number,w:number,h:number,d:number){
    const left=x-w/2, right=x+w/2, top=y+h/2, base=y-h/2
    k.box([(left-2)/2,0,z],[2+left,3.2,d],petrol)
    k.box([(right+2)/2,0,z],[2-right,3.2,d],petrol)
    k.box([x,(top+1.6)/2,z],[w,1.6-top,d],deck)
    k.box([x,(base-1.6)/2,z],[w,1.6+base,d],deck)
  }
  skin(.16,-.071,-29.44,2.51,2.736,.122)
  k.rim([.16,-.071,-29.406],[2.8,3.03,.189],.446,.162,deck,f.paint,9)
  k.rim([.16,-.071,-29.307],[2.769,2.999,.024],.429,.051,steel,f.metal,9)
  k.rim([.16,-.071,-29.304],[2.655,2.885,.029],.372,.057,seal,f.rubber,9)
  k.rim([.16,-.071,-29.322],[2.546,2.776,.048],.317,.026,repair,f.metal,9)
  for(const s of sides){
    for(let i=-3;i<=3;i++){
      k.bolt(.16+s*1.359,.315*i-.071,-29.295,.013)
      k.bolt(.16+.32*i,-.071+s*1.474,-29.295,.013)
    }
    for(const b of sides)k.bolt(.16+s*1.245,-.071+b*1.356,-29.295,.013)
  }
  k.sign([.16,1.412,-29.268],4,1.191)
  for(const s of sides)hazard(k,[.16+s*.608,-1.513,-29.281],.708,.052,9)

  // Fasten the frame into the surrounding service panels. Two runs of
  // braided line wrap forward to the small manifold beside the aperture.
  for(const side of sides){
    const x=side<0?-1.569:1.761,w=side<0?.658:.374
    k.plate([x,0,-29.358],[w,2.937,.065],.07,repair)
    k.box([x,0,-29.327],[.924*w,2.76,.012],white,f.surface('cameraShell'),
      [side<0?.038:.526,0,w*.337,1])
    for(let n=-2;n<=2;n++)k.box([x,n*.576,-29.313],[w,.034,.028],steel,f.metal)
    for(const s of sides){
      for(let i=-2;i<=2;i++)k.bolt(x+s*(w/2-.032),i*.576,-29.298,.011)
      k.box([x,s*1.413,-29.312],[w-.085,.041,.042],deck)
    }
    grille(k,[x,-.871,-29.313],w*.78,.213,8)
  }
  k.plate([-1.545,.007,-29.306],[.481,.792,.039],.038,navy)
  k.plate([-1.545,.007,-29.287],[.443,.731,.023],.021,steel,f.metal)
  for(let i=0;i<4;i++){
    const x=-1.692+.098*i
    const hose=[rust,cable,petrol,cable][i]
    k.rod([x,-.274,-29.281],[x,.288,-29.281],.023,hose,f.rubber)
    for(const s of sides){
      const y=.007+s*.265
      k.rod([x,y-.025,-29.281],[x,y+.025,-29.281],.029,brass,f.metal,8)
    }
  }
  for(const s of sides)k.box([-1.545,.007+s*.126,-29.256],[.413,.026,.012],bright,f.metal)

  skin(.192,-.02,-30.266,2.406,2.675,.024)
  k.rim([.192,-.02,-30.26],[2.72,2.98,.038],.435,.17,navy,f.paint,9)
  k.rim([.192,-.02,-30.29],[2.705,2.965,.037],.422,.059,steel,f.metal,9)
  k.rim([.192,-.02,-30.292],[2.58,2.84,.035],.355,.073,seal,f.rubber,9)
  k.box([0,1.509,-29.872],[4,.178,.737],deck)
  k.box([0,-1.529,-29.872],[4,.127,.737],deck)
  k.box([1.817,0,-29.872],[.356,3.15,.742],deck)
  for(const s of sides){
    for(let i=-3;i<=3;i++)k.rod([.192+s*1.314,.332*i,-30.308],[.192+s*1.314,.332*i,-30.316],.013,bright,f.metal,6)
    k.box([.126,1.409,-29.9+s*.231],[3.725,.021,.048],steel,f.metal)
  }
  k.finish()
}

export function bulkhead(ctx:Stage,f:Finish,parent:Group) {
  const group=new Group()
  group.name='Hatch 05'
  parent.add(group)
  wall(f,group)
  const glow=guide(ctx,f,group)
  const door=new Group(),hub=new Group()
  door.name='Hatch 05 • carriage'
  hub.name='Hatch 05 • spindle'
  door.position.copy(targets.crank)
  group.add(door)
  door.add(hub)
  const spindle=ctx.details.wheel3!.anchors
  const pivot=new Vector3().fromArray(spindle.pivot)
  const rear=new Vector3().fromArray(spindle.back)
  const grip=new Vector3().fromArray(spindle.grip)
  const wheel=ctx.place('wheel3',hub,{x:.628,y:.755,z:.337})
  // All the parts turn about the actual spindle. The black handle follows
  // a smaller orbit than the outer edge of its offset bracket.
  wheel.position.copy(pivot).multiply(wheel.scale).negate()
  const socket=new Vector3().fromArray(ctx.details.gate3!.anchors.socket)
  const gate=ctx.place('gate3',door,{x:2.72,y:2.803,z:.382})
  gate.position.copy(rear).sub(pivot).multiply(wheel.scale).sub(socket.multiply(gate.scale))
  // The external skins have a few small gaps at the fasteners. A recessed
  // pressure core prevents a view through either side of the closed hatch.
  const core=new Kit(f,door,'Hatch 05 • pressure core')
  core.plate([0,0,gate.position.z],[2.592,2.69,.025],.396,navy)
  core.finish()
  const goal=new Vector3()

  function update(){
    const {pilot}=ctx
    // The gold guide is visible from the transfer tube. Never cull the
    // door itself while it still occludes the garden down the axis.
    glow()
    door.position.x=targets.crank.x-2.804*pilot.door
    hub.rotation.z=-pilot.crank
    if(pilot.held==='crank')ctx.goals.right=wheel.localToWorld(goal.copy(grip))
  }
  return {update,inspect:()=>({
    spindle:wheel.localToWorld(pivot.clone()).toArray(),
    crankGrip:wheel.localToWorld(grip.clone()).toArray(),
    angle:-hub.rotation.z,
    slide:targets.crank.x-door.position.x,
  })}
}
