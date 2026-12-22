import { MeshBasicNodeMaterial } from 'three/webgpu'
import { abs, cameraPosition, normalize, positionWorld, vec4 } from 'three/tsl'
import { bone, brass, bright, cable, deck, Kit, navy, petrol, repair, rightAngle, seal,
  sides, steel, type V, white } from './kit'
import { grab, grille, overhead } from './trim'

function windowWell(k:Kit) {
  // The film's clear opening is a 2.16 x .91 m rectangle expanded by
  // concentric arcs. The well extends aft and has a separate retainer,
  // compression flange, double gasket and antireflection pane.
  const f=k.f
  k.at([0,.06,-51],0,()=>{
    const band=(r:number,lip:number,z:number,d:number,c:V,material=f.metal)=>
      k.rim([0,0,z],[2.16+2*r,.91+2*r,d],r,lip,c,material,18)
    band(1.63,.935,-.122,.303,deck,f.paint)
    band(1.002,.284,.032,.046,bone,f.paint)
    band(.842,.132,.059,.032,seal,f.rubber)
    band(.831,.116,.073,.039,petrol,f.paint)
    band(.803,.122,.087,.036,bone,f.paint)
    band(.739,.187,-.072,.165,steel)
    band(.679,.091,.055,.093,seal,f.rubber)
    band(.648,.112,-.127,.189,navy,f.paint)
    band(.65,.117,-.017,.093,seal,f.rubber)
    band(.598,.078,.055,.044,seal,f.rubber)
    band(.666,.115,.088,.041,steel)
    band(.554,.011,.112,.013,bright)
    band(.669,.012,.115,.013,bright)
    band(.556,.021,-.193,.009,steel)
    function screw(x:number,y:number){k.bolt(x,y,.108,.0177)}
    for(const s of sides){
      for(let i=-5;i<=5;i++)screw(i*.207,s*1.065)
      for(let i=-2;i<=2;i++)screw(s*1.69,i*.195)
      for(const j of sides){
        for(let i=0;i<5;i++){
          const a=(i+.65)*Math.PI/10.6
          screw(s*(1.08+.61*Math.cos(a)),j*(.455+.61*Math.sin(a)))
        }
        for(let i=0;i<3;i++){
          const a=(.083+i*.167)*Math.PI
          k.bolt(s*(1.08+.743*Math.cos(a)),j*(.455+.743*Math.sin(a)),.106,.011)
        }
        grille(k,[s*1.683,j*1.259,.07],.255,.082,5)
        for(const x of [.215,.99]) k.bolt(s*x,j*1.196,.106,.01)
      }
      grab(k,[1.825*s,0,.104],.757,.169,.0195)
      k.box([s*1.931,0,.035],[.118,3.077,.131],navy)
    }
    k.sign([0,1.264,.127],6,.624,false,.083)
    k.box([0,-1.425,.037],[3.992,.403,.202],navy)
    k.box([0,-1.301,.124],[3.207,.124,.156],steel,k.f.metal)
    for(const s of sides) {
      grille(k,[s*.947,-1.303,.202],.542,.076,4,deck)
      k.box([s*.268,-1.299,.209],[.299,.035,.017],petrol)
      k.box([s*1.397,-1.303,.206],[.093,.077,.053],deck)
    }
    const glass=new MeshBasicNodeMaterial({transparent:true,depthWrite:false,fog:false})
    glass.name='Silica • antireflection'
    const incidence=abs(normalize(cameraPosition.sub(positionWorld)).z)
    const alpha=incidence.oneMinus().pow(3).mul(.18).add(.016)
    glass.fragmentNode=vec4(.153,.247,.306,alpha)
    k.face([0,0,-.121],3.439,2.203,glass)
  })
}

export function cupola(k:Kit){
  windowWell(k)
  for(const s of sides){
    const face=s<0?2:3
    const panel=k.f.shell[face]
    k.at([s*1.953,0,-48.53],-s*rightAngle,()=>{
      for(const j of sides) {
        k.box([j*1.121,0,.019],[2.203,2.851,.084],bone,panel)
        k.box([j*1.121,-1.254,.064],[2.243,.681,.163],navy)
        k.plate([j*1.121,-1.232,.153],[2.133,.53,.094],.067,repair,panel)
        grille(k,[j*1.121,-1.247,.202],1.739,.256,11,deck)
        for(const t of sides){
          grab(k,[j*1.121+t*.737,-.119,.071],.704,.147,.021)
          k.plate([j*1.121+t*.737,.694,.076],[.159,.286,.028],.034,petrol)
          for(const d of sides)k.bolt(j*1.121+t*.737,.694+d*.101,.091)
        }
        k.plate([j*1.121,-.627,.092],[1.856,.117,.048],.023,steel,k.f.metal)
      }
      if(s<0) {
        const u=1.161
        k.plate([u,.519,.093],[1.296,.339,.069],.054,deck)
        k.plate([u,.519,.137],[1.196,.29,.028],.038,steel,k.f.metal)
        k.plate([u,.519,.153],[1.128,.248,.029],.027,[4.873,9.1,12.25],k.f.steady)
        for(let i=-2;i<=2;i++)k.box([u+i*.205,.519,.177],[.012,.293,.018],steel,k.f.metal)
      }
      k.box([0,0,.091],[.101,3.036,.118],petrol)
      k.box([0,0,.158],[.067,3.069,.021],steel,k.f.metal)
      for(let j=-4;j<=4;j++)k.bolt(0,j*.279,.17,.012)
      for(let j=0;j<3;j++){
        const y=1.031+j*.109
        k.rod([-2.361,y,.129],[2.361,y,.129],.034,[cable,petrol,brass][j],k.f.metal,12)
        for(let i=-3;i<=3;i++)k.rod([i*.62,y,.129],[i*.62+.048,y,.129],.043,bright,k.f.metal,10)
      }
      for(let i=-2;i<=2;i++)k.box([i*.947,1.142,.184],[.057,.366,.026],steel,k.f.metal)
      const near=-s*1.11
      k.box([near,.116,.074],[1.194,1.337,.023],deck)
      k.face([near,.116,.089],1.107,1.272,k.f.surface('sill',face),white)
    })
  }
  overhead(k,[-.426,1.16,-48.694],1.156,[9.88,6.92,3.57],.258)
  overhead(k,[0,1.15,-47.244],1.21,[4.93,3.72,2.285],.30)
}

