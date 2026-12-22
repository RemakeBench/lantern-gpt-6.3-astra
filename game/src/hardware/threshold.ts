import {
  AdditiveBlending, DoubleSide, Group, Mesh, MeshBasicNodeMaterial, PlaneGeometry,
} from 'three/webgpu'
import { smoothstep, uniform, uv } from 'three/tsl'
import { Kit, type Finish, rightAngle, sides, bright, steel, navy, seal, deck } from '../hull/kit'
import type { Stage } from '../stage'

export function guide(ctx:Stage,f:Finish,parent:Group){
  const k=new Kit(f,parent,'Service • illuminated deck seam')
  const a=-21.2,b=-29.94,x=.22,gap=a-b,z=(a+b)*.5
  const line=f.steady.clone(),leak=f.steady.clone()
  line.name='Deck • buried gold guide'
  leak.name='Hatch • threshold light'
  k.box([x,-1.582,z],[.102,.036,gap],navy)
  k.box([x,-1.565,z],[.046,.006,gap],[3.3,1.02,.035],line)
  k.box([x,-1.56,z],[.022,.005,gap],[5.4,2.33,.41],line)
  for(const s of sides){
    k.box([x+s*.039,-1.568,z],[.021,.022,gap],steel,f.metal)
    k.box([x+s*.027,-1.559,z],[.004,.006,gap],seal)
  }
  for(let i=0;i<=16;i++){
    const d=a-.026-(gap-.052)*i/16
    k.box([x,-1.556,d],[.104,.008,.013],deck)
    for(const s of sides)k.rod([x+s*.039,-1.555,d],[x+s*.039,-1.551,d],.005,bright,f.metal,6)
  }

  // The pressure shoe carries a short slit of grow light under the door.
  // Rear tracks sit behind the sealing face. The bright edge stays visible
  // over the front sill from the player's first look down the service way.
  k.box([.12,-1.485,-29.802],[2.39,.146,.089],deck)
  k.box([.12,-1.407,-29.762],[2.1,.026,.064],[5.4,2.01,.18],leak)
  k.box([.12,-1.406,-29.725],[2.063,.013,.012],[9.1,4.53,.97],leak)
  for(const s of sides){
    k.box([.12+s*1.055,-1.412,-29.757],[.109,.062,.097],steel,f.metal)
    k.box([.12+s*.807,-1.408,-29.746],[.027,.046,.081],seal)
  }
  k.finish()

  const energy=uniform(1)
  const edge=uv().x.mul(2).sub(1).abs()
  const t=uv().y
  // Two shallow sheets meet at the slit, one tangent to the pressure deck
  // and one rising through the suspended dust. Actual floor irradiance comes
  // from the baked threshold circuit, so these only contribute the haze.
  function fan(name:string,startY:number,reach:number,height:number,flux:number){
    const mat=new MeshBasicNodeMaterial({transparent:true,blending:AdditiveBlending,
      side:DoubleSide,depthWrite:false,fog:false})
    mat.color.setRGB(1,.473,.111)
    const width=edge.mul(t.mul(.54).add(.91))
    const spread=smoothstep(.6,1,width).oneMinus()
    const falloff=t.mul(t).mul(t).mul(t)
    mat.opacityNode=falloff.mul(spread).mul(energy).mul(flux)
    const beam=new Mesh(new PlaneGeometry(3.56,Math.hypot(reach,height)),mat)
    beam.name='Hatch • '+name
    beam.position.set(.12,startY+height*.5,-29.724+reach*.5)
    beam.rotation.x=-rightAngle-Math.atan2(height,reach)
    beam.renderOrder=18
    parent.add(beam)
    return beam
  }
  const spill=fan('spill through the seal',-1.407,3.86,-.177,.71)
  const scatter=fan('scattered light',-1.403,2.21,.216,.16)

  return ()=>{
    const open=ctx.pilot.door
    line.color.setScalar(1-.78*open)
    const intensity=(1-open)*(1-open)
    energy.value=intensity
    spill.visible=scatter.visible=intensity>.004
    leak.color.setScalar(.014+.986*intensity)
  }
}
