import { Fixtures } from './fixtures'
import { bone, brass, bright, cable, deck, gold, Kit, navy, petrol, repair, rightAngle, rust, seal,
  sides, steel, type V, white } from './kit'
import { grab, grille, hazard, marker, overhead } from './trim'

const lamp:V=[1.7,1.55,1.09]
const pilotRed:V=[8.4,.063,.016]

function innerLock(k:Kit) {
  // Blind faces of the two sliding pressure leaves that lead back to the tug.
  k.at([0,0,0],Math.PI,()=>{
    k.box([0,0,-.077],[4.15,3.32,.15],repair,k.f.surface('liner'))
    k.plate([0,0,.014],[3.591,2.969,.041],.436,navy)
    k.rim([0,0,.049],[3.31,2.816,.076],.392,.117,bone)
    k.rim([0,0,.094],[3.104,2.619,.072],.297,.074,steel)
    k.rim([0,0,.088],[2.97,2.485,.056],.24,.063,seal,k.f.rubber)
    for(const s of sides) {
      k.at([s*.691,0,0],0,()=>{
        k.plate([0,0,.048],[1.375,2.331,.073],.153,repair)
        k.plate([0,0,.096],[1.29,2.209,.056],.119,bone)
        k.rim([0,0,.129],[1.211,2.139,.015],.088,.019,steel)
        k.box([-s*.585,0,.145],[.046,1.945,.021],gold)
        k.plate([-s*.392,-.106,.139],[.217,.877,.034],.039,petrol)
        grab(k,[-s*.392,-.106,.154],.68)
        grille(k,[0,-.796,.137],.84,.17,7,deck)
        hazard(k,[0,-.938,.14],.816,.041,10)
        k.sign([0,.826,.15],s===1?0:7,.915)
        if(s===1) {
          k.rod([.106,0,.126],[.106,0,.169],.225,navy,k.f.metal,32)
          k.rod([.106,0,.169],[.106,0,.184],.194,bright,k.f.metal,32)
          k.rod([.106,0,.184],[.106,0,.199],.177,petrol,k.f.paint,32)
          k.rim([.106,0,.244],[.305,.305,.035],.152,.029,gold,k.f.paint,10)
          for(let i=0;i<3;i++)k.at([.106,0,.244],0,()=>{
            k.box([.073,0,0],[.142,.023,.023],gold)
          },0,.1+i*2*Math.PI/3)
          k.rod([.106,0,.191],[.106,0,.265],.045,steel,k.f.metal,16)
        }else{
          k.plate([-.116,.015,.161],[.482,.425,.058],.047,deck)
          k.face([-.116,.015,.192],.442,.386,k.f.surface('control'),[.61,.8,.68])
          marker(k,[-.116,.291,.143],[.149,1.29,.72])
        }
      })
      for(let i=-4;i<=4;i++)k.bolt(s*1.538,i*.235,.13,.014)
    }
  })
}

// Guarded lenses, a captive clamp and an asymmetric upper roller leave two
// separate solar slits on each of the three wide ports.
function slot(k:Kit){
  k.rim([0,0,-.135],[1.375,.732,.186],.164,.152,repair,k.f.paint)
  k.rim([0,0,-.057],[1.258,.619,.066],.119,.086,bone)
  k.rim([0,0,-.021],[1.144,.533,.061],.077,.052,steel)
  k.rim([0,0,-.015],[1.063,.448,.051],.05,.024,seal,k.f.rubber)
  k.plate([0,0,-.084],[1.073,.462,.026],.054,[2.55,3.20,4.07],k.f.day)
  for(const s of sides){
    for(let j=-4;j<=4;j++) k.bolt(j*.126,s*.242,.01,.0083)
    k.plate([s*.548,0,.005],[.065,.147,.027],.012,deck)
    k.rod([s*.495,0,.024],[s*.559,0,.024],.027,bright,k.f.metal)
    k.rod([s*.489,.168,.012],[s*.524,.168,.012],.039,navy,k.f.metal)
    for(const j of sides)k.bolt(s*.548,j*.051,.019,.009)
  }
  k.rod([-.501,0,.024],[.501,0,.024],.0145,steel,k.f.metal,12)
  k.rod([-.501,.168,.012],[.501,.168,.012],.0185,deck,k.f.metal,12)
  k.box([0,.188,.003],[.963,.027,.018],seal)
}

function port(k:Kit){
  k.rim([0,0,-.121],[.968,.968,.181],.48,.174,bone,k.f.paint,14)
  k.rim([0,0,-.049],[.835,.835,.075],.417,.103,deck,k.f.metal,14)
  k.rim([0,0,-.019],[.793,.793,.067],.396,.095,steel,k.f.metal,14)
  k.rim([0,0,.003],[.641,.641,.039],.32,.024,bright,k.f.metal,14)
  k.rim([0,0,-.003],[.605,.605,.061],.302,.018,seal,k.f.rubber,14)
  k.plate([0,0,-.078],[.645,.645,.031],.322,[2.55,3.20,4.07],k.f.day,14)
  for(let i=0;i<16;i++){
    const a=i*Math.PI/8
    k.bolt(.359*Math.cos(a),.359*Math.sin(a),.0145,.012)
  }
}

function satchel(k:Kit,x:number,old:boolean){
  const cloth:V=old?[.79,.78,.737]:white
  k.plate([x,-.87,-.123],[.811,1.086,.167],.076,deck)
  k.plate([x,-.871,-.029],[.762,1.003,.156],.102,cloth,k.f.surface('flax',3),5)
  for(const s of sides) {
    const v=-.874+s*.294
    k.box([x,v,.06],[.762,.067,.026],s>0?cable:rust,k.f.rubber)
    k.box([x-.099,v,.084],[.12,.085,.034],deck)
    k.box([x-.099,v,.105],[.092,.046,.014],s>0?steel:brass,k.f.metal)
    k.box([x-.107,v,.116],[.06,.027,.007],seal)
    k.box([x+s*.368,-.867,.064],[.02,.956,.022],navy,k.f.rubber)
  }
  k.box([x+.147,-.748,.065],[.252,.12,.029],navy)
  k.box([x+.147,-.748,.081],[.218,.095,.006],old?repair:bone)
  for(let j=0;j<8;j++){
    const w=j%3?.009:.016
    k.box([x+.081+j*.019,-.749,.085],[w,.049,.002],navy)
  }
}

function dayPort(k:Kit,i:number,z:number) {
  const wide=i<3,w=wide?.548:.324,h=wide?.227:.325
  const shell=k.f.shell[3]
  k.at([1.8,0,z],-rightAngle,()=>{
    // A continuous pressure skin except for the machined window opening.
    const above=.72+h,below=.72-h
    k.box([0,(above+1.66)/2,-.227],[2.001,1.66-above,.058],repair,shell)
    k.box([0,(below-1.66)/2,-.227],[2.001,below+1.66,.058],repair,shell)
    for(const s of sides) {
      k.box([s*(1+w)*.5,.72,-.227],[1.001-w,h*2,.058],repair,shell)
      k.plate([s*.792,.487,-.159],[.179,1.285,.091],.034,petrol,shell)
      grab(k,[s*.792,.534,-.111],.652,.092,.0155,deck)
      grille(k,[s*.792,.007,-.107],.123,.135,5,steel)
      k.rod([s*.909,-1.35,-.112],[s*.909,1.326,-.112],.026,steel,k.f.metal)
      satchel(k,s*.441,(i+s)%3===0)
    }
    k.at([0,.72,0],0,()=>wide?slot(k):port(k))
    k.box([0,-.241,-.121],[1.735,.074,.137],deck)
    k.box([0,-.132,-.041],[1.175,.031,.046],steel,k.f.metal)
    if(!wide)grille(k,[0,.069,-.089],.691,.148,7,deck)
  })
}

export function portal(k:Kit,models:Fixtures,z:number,row:number,alert=false){
  // Rib 3 is unscaled in its own file. Fit the measured inner lip, leaving 6 cm
  // beyond the rail and 18 cm above/below the maximum allowed eye position.
  const flush=row===6 // G-03 must be able to roll through into the cupola.
  const drop=flush?.24:0
  models.put(k.group,'rib3',[.024,-drop,z],[5.24,3.704+2.85*drop,.346])
  const f=k.f
  k.at([0,0,z],0,()=>{
    k.rim([0,-drop,.122],[3.68,2.857+drop*2,.058],.396,.107,repair)
    k.rim([0,-drop,.142],[3.585,2.744+drop*2,.042],.338,.046,bone)
    k.rim([0,-drop,.118],[3.491,2.67+drop*2,.127],.293,.061,navy)
    k.rim([0,-drop,-.072],[3.422,2.604+drop*2,.089],.254,.036,seal,f.rubber)
    k.rim([0,-drop,-.137],[3.532,2.736+drop*2,.083],.318,.053,steel)
    for(const s of sides){
      k.box([s*1.871,0,.12],[.274,2.61,.126],petrol)
      k.plate([s*1.867,0,.182],[.212,2.43,.044],.047,navy)
      k.plate([s*1.867,0,.213],[.194,2.397,.023],.032,petrol)
      for(let j=-4;j<=4;j++) {
        k.rod([s*1.764,j*.247,.161],[s*1.764,j*.247,.172],.0125,steel,f.metal,7)
      }
      for(const j of sides)k.box([s*1.45,j*1.523,.105],[1.095,.166,.113],repair)
      k.plate([s*1.852,.657,.237],[.139,.07,.018],.013,bone)
      marker(k,[s*1.854,.834,.229],s<0?pilotRed:lamp,f.steady,.124,.047)
      grille(k,[s*1.856,-.832,.23],.149,.195,7,deck)
      if(!alert)grab(k,[s*1.814,.102,.244],.723,.137)
      else grab(k,[s*1.814,.102,.244],.723,.137,.022,steel)
      const tint=alert?[8.86,.156,.04] as V:lamp
      k.plate([s*.953,1.432,.157],[.385,.173,.122],.035,deck)
      marker(k,[s*.953,1.438,.223],tint,alert?f.emergency:f.steady,.209,.058)
    }
    k.box([0,1.46,.248],[1.385,.221,.236],repair)
    if(row>=0)k.sign([0,1.461,.384],row,1.224,false,.169)
    else grille(k,[0,1.469,.37],1.144,.092,3,steel)
    k.at([0,1.443,-.193],Math.PI,()=>{
      if(row!==-1)k.sign([0,0,0],7,.975)
    })
    if(flush)return
    k.box([0,-1.447,.149],[2.083,.203,.083],deck)
    hazard(k,[0,-1.435,.207],1.885,.106,12)
  })
}

export function transfer(k:Kit,models:Fixtures){
  innerLock(k)
  const signs=[0,1,2,-1,-1]
  for(let i=0;i<6;i++){
    const z=-1-2*i
    const tint:V=i%3===2?[.72,.847,.807]:i===0?[.821,.825,.817]:white
    models.put(k.group,'passage3',[-2.015,-.013,z],[1.671,2.748,.557],rightAngle,2,tint)
    dayPort(k,i,z)
    k.at([-1.844,0,z],rightAngle,()=>{
      for(const s of sides) {
        k.box([s*.843,0,-.046],[.059,2.722,.158],deck)
        k.rod([s*.852,-1.29,.042],[s*.852,1.29,.042],.019,s>0?rust:seal,k.f.paint)
        for(let j=-3;j<=3;j++)k.box([s*.848,j*.376,.051],[.075,.039,.042],steel,k.f.metal)
      }
    })
    if(i<5)portal(k,models,z-1,signs[i])
    const gain=i%2?.6:1.14
    const amber:V=[.818*gain,.659*gain,.461*gain]
    if(i<5)k.box([0,1.343,z-.753],[1.088,.018,.17],amber,k.f.steady)
    else overhead(k,[0,1.34,z-.753],1.088,amber,.17)
  }
  // Short vestibule separating the last sunlit lockers from the avionics bus.
  for(const s of sides){
    k.at([s*1.95,0,-12.501],-s*rightAngle,()=>{
      k.box([0,0,-.011],[.785,2.62,.099],white,k.f.surface('bus',s<0?2:3))
      for(let i=-1;i<=1;i++)k.box([0,i*.831,.068],[.799,.075,.085],steel,k.f.metal)
    })
  }
  portal(k,models,-13,3,true)
}

