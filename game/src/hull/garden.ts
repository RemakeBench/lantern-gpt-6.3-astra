import { Fixtures } from './fixtures'
import { bone, bright, cable, canopy, deck, enamel, gold, Kit, navy, rightAngle, rust, seal,
  sides, steel, type V, white } from './kit'
import { overhead } from './trim'
import { portal } from './transfer'

// Same independent ballast settings as the film lighting adaptation. Alternate
// left/right banks grow progressively dimmer in the middle of the compartment.
const power=[1.05,.85,.76,.87,.62,.28,.25,.42,.31,.24,.55,.47,.69,.78,1,1]
const lights:V[]=[[9.3,7.17,3.61],[6.1,4.93,3.26],[.39,.254,.104],[3.24,3.83,4.96]]
const variety=[
  [1,5,1,1,5,1,5,1],
  [0,6,3,1,7,4,0,5],
  [2,2,7,6,0,2,3,7],
]
const marker:V[]=[[.22,.56,.06],rust,[.49,.71,.19],[.341,.123,.197],
  [.805,.467,.035],[.651,.161,.013],[.168,.497,.238],[.803,.693,.192]]

function growLights(k:Kit,y:number,w:number,intensity:number){
  // The light's ballast is recessed into the sloped underside of the tray.
  // Drop the diffuser far enough to clear the generated metal apron.
  const v=y+.664
  const value=intensity*7.2
  const colour:V=[value,.778*value,.436*value]
  const bar=Math.min(1.65,w-.176)
  k.box([0,v+.046,0],[w-.111,.049,.467],deck)
  k.box([0,v+.023,0],[bar+.047,.029,.356],steel,k.f.metal)
  for(const s of sides){
    for(let j=0;j<4;j++) {
      const x=(j-1.5)*bar*.25
      k.box([x,v,s*.119],[bar*.25-.016,.019,.086],colour,k.f.garden)
    }
    k.box([s*(bar/2+.041),v+.017,0],[.052,.082,.361],canopy)
  }
  k.box([0,v+.045,.26],[bar+.092,.032,.043],canopy)
  k.box([0,v+.018,.262],[bar+.027,.011,.017],bright,k.f.metal)
  for(let j=0;j<4;j++) k.box([(j-1.5)*bar*.25,v+.007,.235],[bar*.25-.026,.019,.028],colour,k.f.garden)
}

function label(k:Kit,y:number,w:number,row:number){
  const x=w*.331
  k.box([0,y,.287],[w-.089,.112,.044],canopy)
  k.box([0,y+.009,.314],[w-.12,.122,.031],bone)
  k.box([0,y-.063,.295],[w-.053,.029,.043],deck)
  const plate=Math.min(.728,w*.389)
  k.sign([0,y+.008,.355],row,plate,true,.104)
  k.box([-.5*plate-.027,y+.009,.347],[.032,.095,.022],marker[row])
  for(const s of sides){
    const u=s*x
    k.box([u,y,.338],[.215,.088,.017],steel,k.f.metal)
    k.box([u,y,.348],[.199,.062,.014],navy)
    k.rod([u-.072,y,.389],[u+.072,y,.389],.01,enamel,k.f.surface('gasket'),8)
    for(const t of sides)k.box([u+t*.068,y,.37],[.021,.02,.046],gold)
    k.box([s*w*.429,y+.004,.326],[.042,.102,.037],deck)
    k.rod([s*w*.429,y+.025,.341],[s*w*.429,y+.025,.351],.009,bright,k.f.metal,6)
  }
}

function irrigation(k:Kit,width:number,j:number) {
  for(const s of sides) {
    // Narrow secondary risers carry the irrigation line along the aisle face.
    const x=s*(width/2-.038)
    k.box([x,-.063,.245],[.047,2.991,.058],canopy)
    k.box([x,-1.538,.245],[.098,.124,.134],deck)
    k.box([x,-1.489,.245],[.073,.028,.119],steel,k.f.metal)
    k.box([x,1.348,.245],[.074,.103,.091],deck)
    k.box([x,1.322,.245],[.078,.043,.094],gold)
    k.rod([x,-1.487,.169],[x,1.305,.169],.014,steel,k.f.metal,8)
    for(let i=0;i<3;i++){
      const y=-1.212+.888*i
      k.box([x,y-.072,.25],[.107,.091,.085],deck)
      k.box([x,y-.076,.298],[.079,.05,.015],steel,k.f.metal)
      k.rod([x,y-.076,.303],[x,y-.076,.314],.011,bright,k.f.metal,6)
      k.rod([x,y+.189,.172],[x,y+.23,.172],.024,deck,k.f.metal,8)
      k.hose([[x,y+.031,.19],[x,y+.122,.158],[x-.08*s,y+.159,.132],[x-.175*s,y+.067,.106]],
        .012,j%2?cable:canopy,k.f.rubber,7,7)
    }
  }
  // Stainless trellises run behind the leaves. Their fine grid is interrupted
  // at the white trays to avoid the appearance of a single full-height cage.
  for(let i=0;i<3;i++) {
    const y=-1.212+.888*i
    for(let d=-5;d<=5;d++)
      k.box([d*width*.077,y+.411,-.247],[.005,.639,.005],steel,k.f.metal)
    for(let d=0;d<4;d++)
      k.box([0,y+.193+d*.148,-.247],[width-.183,.005,.005],steel,k.f.metal)
  }
}

export function horticulture(k:Kit,models:Fixtures){
  for(const s of sides)for(let i=0;i<8;i++){
    const serial=2*i+(s<0?1:0)
    const bay=-31.02-1.977*i
    const z=i===0?bay-.132:bay,w=i===0?1.594:i===7?1.739:1.921
    const tint:V=serial%3===1?[.91,.981,.809]:serial%4===0?[.882,.967,.978]:white
    models.put(k.group,'greens3',[s*1.539,-.063,z],[w,2.8,.701],-s*rightAngle,undefined,tint)
    k.at([s*1.51,0,z],-s*rightAngle,()=>{
      irrigation(k,w,serial)
      for(let tier=0;tier<3;tier++){
        const y=-1.212+.888*tier
        const crop=variety[tier][(i+(s<0?3:0))%8]
        label(k,y,w,crop)
        growLights(k,y,w,power[serial])
        const fruit=crop===1||crop===5
        const cuttings=fruit?7:tier===1?9:8
        for(let n=0;n<cuttings;n++) {
          const phase=serial*7.31+n*2.25+tier*3.17
          const dz=(n/(cuttings-1)-.5)*(w-.398)+.022*Math.sin(phase)
          const back=n%2===1
          const x=s*((back?1.636:1.407)+.024*Math.sin(phase))
          const h=(fruit?.324:tier===2?.394:.471)+.069*Math.cos(phase)
          const width=(fruit?.305:tier===2?.418:.363)+.043*Math.sin(phase*.71)
          const light=back?1:1.22
          const tint:V=tier===2?[3.12*light,2.29*light,1.19]:[
            (1.44+.31*Math.sin(phase))*light,(1.67+.38*Math.cos(phase))*light,1.54]
          models.herb(k.group,[x,y+.093,z+dz],width,h,phase,tint)
        }
        if(!fruit)continue
        // Keep the planter bases level while varying the spacing and growth
        // of individual tomato vines. Upper leaves may lean out in the mist.
        const count=tier===0?2:1
        for(let n=0;n<count;n++){
          const phase=serial*17.71+n*21.17+tier*5.31
          const dz=(n-(count-1)*.5)*w*.475+Math.sin(phase)*.074
          const h=.524+.044*Math.sin(1.7+phase)
          const d=h*.666
          const yaw=phase-1.29
          const x=s*(1.445+.026*Math.sin(.44+phase))
          models.put(k.group,'harvest3',[x,y+.09+h/2,z+dz],[d,h,d],yaw,undefined,
            n%2?[1.51,1.32,1.135]:[1.42,1.48,1.23])
        }
      }
    })
  }
  for(let j=0;j<4;j++) {
    const [r,g,b]=lights[j]
    overhead(k,[0,1.31,-32.66-2.12*j],.658,[1.61*r,1.61*g,1.61*b])
  }
  for(const s of sides){
    k.rod([s*.897,1.477,-30.335],[s*.897,1.477,-45.765],.043,canopy,k.f.metal,12)
    k.rod([s*.981,1.482,-30.335],[s*.981,1.482,-45.769],.026,cable,k.f.rubber,10)
    for(let i=0;i<8;i++){
      const z=-31.12-i*1.977
      k.box([s*.947,1.533,z],[.224,.091,.088],deck)
      k.box([s*.947,1.451,z],[.233,.034,.088],steel,k.f.metal)
      k.box([s*1.032,1.473,z],[.028,.123,.091],deck)
    }
  }
  // Identifying plate attached to the first rail, outside the swinging hatch.
  k.at([1.153,.489,-30.361],0,()=>{
    k.at([.194,0,.014],0,()=>{
      k.sign([0,0,0],5,.743,false,.117)
    },0,rightAngle)
  })
  portal(k,models,-46,6)
}

