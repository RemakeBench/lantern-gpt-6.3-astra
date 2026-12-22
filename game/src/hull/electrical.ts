import { Fixtures } from './fixtures'
import { bone, brass, bright, cable, deck, Kit, navy, petrol, repair, rightAngle, rust,
  seal, sides, steel, type V, white } from './kit'
import { grab, grille, hazard, marker } from './trim'

const red:V=[6.4,.047,.012]
const wine:V=[.174,.026,.013]

// The avionics circuit feeds both the overhead fluorescent housings and the
// shorter, caged vertical repeaters. Mounts remain visible on the dead circuit.
function emergency(k:Kit,x:number,y:number) {
  const f=k.f
  k.at([x,y,0],0,()=>{
    k.plate([0,0,.022],[.096,.432,.038],.016,deck)
    k.plate([0,0,.044],[.068,.37,.018],.012,wine)
    k.rim([0,0,.057],[.066,.362,.026],.014,.009,steel,f.metal,3)
    k.plate([0,0,.065],[.046,.337,.021],.011,red,f.emergency)
    for(const s of sides){
      k.box([0,s*.194,.055],[.089,.034,.053],steel,f.metal)
      for(const j of sides)k.bolt(j*.029,s*.194,.082,.0076)
      k.rod([s*.034,-.189,.078],[s*.034,.189,.078],.0053,steel,f.metal,7)
    }
    for(let i=-2;i<=2;i++)k.box([0,i*.074,.082],[.074,.009,.012],steel,f.metal)
    k.hose([[0,.209,.042],[0,.256,.046],[.009,.284,.044],[.02,.292,0]],.008,cable,f.rubber,6,7)
    k.rod([.02,.292,0],[.02,.292,.029],.018,brass,f.metal,8)
  })
}

function warningRail(k:Kit,side:number,z:number) {
  const x=side*1.542
  k.box([side*1.607,1.365,z],[.267,.106,1.775],deck)
  k.box([x,1.319,z],[.139,.061,1.714],steel,k.f.metal)
  k.box([x,1.295,z],[.111,.059,1.682],wine)
  k.rod([x,1.29,z-.815],[x,1.29,z+.815],.042,red,k.f.emergency,12)
  for(const s of sides){
    k.rod([x+s*.055,1.261,z-.826],[x+s*.055,1.261,z+.826],.008,steel,k.f.metal,7)
    k.box([x,1.283,z+s*.836],[.158,.13,.071],steel,k.f.metal)
    k.box([x,1.293,z+s*.862],[.172,.152,.032],navy)
  }
  for(let i=-3;i<=3;i++) {
    k.box([x,1.241,z+i*.225],[.129,.009,.015],steel,k.f.metal)
    for(const s of sides)k.box([x+s*.063,1.277,z+i*.225],[.009,.076,.015],steel,k.f.metal)
  }
}

function bridgePatch(k:Kit,x:number,y:number) {
  k.at([x,y,0],0,()=>{
    k.box([0,0,-.128],[1.132,.464,.241],deck)
    k.plate([0,0,-.001],[1.038,.433,.046],.028,repair)
    k.box([-.22,0,.021],[.494,.367,.022],petrol)
    for(const s of sides)for(const t of sides)k.bolt(s*.489,t*.183,.023)
    for(let i=0;i<4;i++) {
      const u=-.388+.108*i
      for(const s of sides){
        k.rod([u,s*.109,.032],[u,s*.109,.057],.046,steel,k.f.metal,8)
        k.rod([u,s*.109,.054],[u,s*.109,.078],.035,i%2?deck:brass,k.f.metal,12)
        k.rod([u,s*.109,.078],[u,s*.109,.097],.023,cable,k.f.rubber)
      }
      const v=.141+i*.009
      const coats=[cable,seal,rust,bone]
      k.hose([[u,.109,.095],[u,.109,v],[u,.083,v+.024],[u+.012,-.069,v+.035],
        [u,-.105,v+.021],[u,-.109,.092]],.014,coats[i],k.f.rubber,9,11)
    }
    grille(k,[.239,.064,.035],.346,.134,7)
    hazard(k,[.223,-.138,.033],.336,.031,6)
    for(let i=0;i<5;i++){
      const x=.086+i*.075
      k.rod([x,-.067,.021],[x,-.067,.049],.025,deck,k.f.metal)
      k.rod([x,-.067,.048],[x,-.067,.061],.018,i%3?steel:brass,k.f.metal,7)
    }
  })
}

export function avionics(k:Kit,models:Fixtures) {
  for(const s of sides){
    const shell=s<0?2:3
    for(let i=0;i<8;i++){
      const z=-13.74-1.227*i
      const socket=s>0&&(i===3||i===4)
      if(socket) {
        // Reserve 2.28 x 1.6 m on starboard. The plug, cradle, moving recorder
        // and all of its interaction geometry live in the hardware section.
        k.at([s*1.775,0,z],-s*rightAngle,()=>{
          for(const t of sides)bridgePatch(k,0,t*1.108)
        })
        continue
      }
      const reverse=(i+(s<0?1:0))%3===0
      const tint:V=i%3===0?[.686,.714,.758]:i%3===1?[.88,.873,.901]:white
      models.put(k.group,'current3',[s*2.083,0,z],[1.128,2.69,.812],
        s*(reverse?1:-1)*rightAngle,shell,tint)
      k.at([s*1.715,0,z],-s*rightAngle,()=>{
        for(const j of sides) {
          k.box([j*.581,0,-.132],[.069,2.74,.341],navy)
          k.box([j*.586,0,.037],[.054,2.711,.043],steel,k.f.metal)
          for(let d=0;d<6;d++) {
            const y=-1.099+.437*d
            k.rod([j*.584,y,.059],[j*.584,y,.066],.014,bright,k.f.metal,6)
            k.box([j*.584,y+.096,.061],[.034,.015,.007],seal)
          }
        }
        if(reverse) {
          k.hose([[-.37,-.968,.008],[-.431,-.98,.091],[-.494,-.881,.093],
            [-.467,.26,.084],[-.403,.385,.085],[-.347,.42,.038]],.018,seal,k.f.rubber)
          k.hose([[-.279,-.907,.013],[-.319,-.934,.091],[-.412,-.845,.106],
            [-.417,.298,.076],[-.369,.501,.067],[-.311,.544,-.023]],.014,rust,k.f.rubber)
          for(const y of [-.729,.173])k.box([-.449,y,.109],[.161,.048,.016],steel,k.f.metal)
        }
      })
    }
    for(const z of [-14.84,-18.59,-21.59]) {
      warningRail(k,s,z)
      k.at([s*1.712,0,z],-s*rightAngle,()=>{
        const high=s>0&&z===-18.59
        if(!high) {
          k.box([0,.606,-.028],[.262,.134,.085],navy)
          marker(k,[0,.606,0],red,k.f.emergency,.15,.054)
        }
      })
    }
    for(let j=1;j<=7;j++){
      const z=-13.74-(j-.5)*1.227
      if(s>0&&j===4) continue
      k.at([s*1.672,0,z],-s*rightAngle,()=>{
        k.box([0,0,-.067],[.116,2.652,.142],deck)
        k.box([0,0,.006],[.083,2.579,.013],steel,k.f.metal)
        emergency(k,0,.611)
        emergency(k,0,-.782)
      })
    }
    for(const t of sides)k.box([s*1.83,t*1.367,-18.03],[.319,.108,9.887],deck)
  }
  k.at([1.582,0,-18],-rightAngle,()=>{
    k.box([0,.985,-.137],[1.18,.227,.264],deck)
    k.sign([0,.985,.013],3,1.097)
    marker(k,[-.59,.913,-.037],red,k.f.emergency,.15,.048)
  })
  k.at([0,0,-23],0,()=>{
    // The bottom member runs under the service guide. Its aperture needs the
    // complete golden tracking line, located 4 cm above the pressure deck.
    for(const s of sides){
      k.box([s*1.869,0,0],[.32,3.219,.321],navy)
      k.box([s*1.801,0,.149],[.176,2.863,.061],steel,k.f.metal)
      k.box([s*1.718,0,.131],[.084,2.787,.111],deck)
      k.plate([s*1.845,.176,.207],[.224,2.293,.071],.054,petrol)
      grab(k,[s*1.837,.173,.247],.685)
      grille(k,[s*1.846,-.773,.25],.178,.192,6)
      marker(k,[s*1.841,.867,.25],red,k.f.emergency,.148,.043)
      k.box([s*.899,-1.582,0],[1.787,.032,.303],steel,k.f.metal)
      k.box([s*1.037,-1.511,0],[1.243,.114,.31],deck)
      hazard(k,[s*1.033,-1.507,.157],1.052,.059,10)
    }
    k.box([0,1.479,0],[3.57,.241,.329],repair)
    k.box([0,1.348,0],[3.438,.075,.362],navy)
    k.sign([0,1.457,.19],4,1.184)
  })
}

export function service(k:Kit){
  for(const s of sides){
    const side=s<0?2:3
    for(let i=0;i<3;i++) {
      const z=-24.35-i*2.13,w=i===2?1.193:1.67
      k.at([s*1.84,.122,z],-s*rightAngle,()=>{
        k.box([0,0,-.104],[w+.069,2.211,.192],deck)
        k.box([0,0,-.039],[w,2.041,.113],white,k.f.surface(i%2?'liner':'sill',side))
        for(const j of sides) {
          k.box([j*(w/2+.039),.066,-.021],[.054,2.335,.161],steel,k.f.metal)
          k.box([0,j*1.061,-.015],[w+.079,.048,.211],navy)
          k.box([0,j*1.052,.094],[w+.039,.048,.021],steel,k.f.metal)
        }
        if(i===1) {
          for(const j of sides) {
            k.plate([j*.541,.312,.043],[.147,.756,.061],.023,petrol)
            grab(k,[j*.537,.321,.081],.456,.126,.018)
            grille(k,[j*.406,-.794,.033],.584,.189,8,deck)
          }
          k.sign([0,.857,.042],4,.755)
        }
        k.box([0,-1.012,.071],[w-.139,.102,.119],seal)
        k.rod([-w/2,-1.113,.021],[w/2,-1.113,.021],.04,steel,k.f.metal)
      })
    }
    for(let i=0;i<2;i++) {
      k.at([s*1.882,0,-25.415-i*2.13],-s*rightAngle,()=>{
        k.box([0,0,-.066],[.367,2.768,.093],white,k.f.surface('bus',side),[.12,0,.16,1])
        for(let j=0;j<3;j++){
          const x=-.108+j*.107
          k.rod([x,-1.392,.035],[x,1.395,.035],.037,[petrol,rust,cable][j],k.f.paint)
          for(let n=-2;n<=2;n++)k.rod([x,n*.56,.035],[x,n*.56+.034,.035],.046,steel,k.f.metal)
        }
      })
    }
    k.at([s*1.811,1.09,-28.875],-s*rightAngle,()=>{
      k.box([0,0,-.081],[.743,.389,.17],deck)
      k.box([0,0,-.009],[.725,.327,.044],steel,k.f.metal)
      k.plate([0,0,.022],[.659,.267,.021],.041,[1.03,2.29,3.46],k.f.steady)
      for(let i=-2;i<=2;i++){
        k.box([i*.129,0,.039],[.009,.299,.014],steel,k.f.metal)
      }
    })
  }
}

