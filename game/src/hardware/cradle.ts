import type { Group } from 'three/webgpu'
import { Kit, type Finish, type V, sides, seal, deck, repair, steel, petrol, cable,
  bright, brass, rust, bone, navy, white, rightAngle } from '../hull/kit'
import { grille, hazard, marker } from '../hull/trim'

// Coordinates are in the plane of the recorder face. Depth is positive
// out of the socket, toward the aisle. The first rail contact is at -0.226.
export function cradle(f:Finish,parent:Group) {
  const k=new Kit(f,parent,'Avionics • crash memory cradle')
  const cx=-.2
  k.box([0,0,-.33],[2.26,1.594,.03],seal)
  k.plate([cx,0,-.303],[.783,.42,.021],.035,navy)
  k.face([cx,0,-.291],.716,.338,f.surface('bus'),[.39,.45,.51],[.16,.38,.51,.25])
  // The three rows of gold contact pins and two side runners are revealed
  // when the recorder leaves the shelf. Keep them below the drawer body.
  for(let i=-1;i<=1;i++){
    const x=cx+i*.206
    k.plate([x,0,-.266],[.116,.217,.049],.017,deck)
    k.plate([x,0,-.238],[.086,.189,.015],.012,steel,f.metal)
    k.plate([x,0,-.23],[.061,.166,.01],.011,seal)
    for(const side of sides)for(let row=-4;row<=4;row++){
      k.rod([x+side*.013,row*.016,-.226],[x+side*.013,row*.016,-.222],.0049,brass,f.metal,7)
    }
  }
  for(const s of sides){
    k.box([cx+s*.372,0,-.126],[.04,.409,.356],deck)
    k.box([cx,s*.207,-.126],[.73,.04,.356],seal)
    k.box([cx+s*.226,-.18,-.11],[.046,.027,.294],steel,f.metal)
    k.box([cx+s*.226,-.164,-.11],[.019,.006,.298],brass,f.metal)
    k.box([cx+s*.334,0,-.11],[.013,.09,.302],steel,f.metal)
    k.box([cx+s*.343,0,-.11],[.028,.062,.312],deck)
    k.box([cx,s*.506,-.161],[.857,.546,.252],deck)
    k.plate([cx,s*.503,-.043],[.823,.512,.069],.028,repair)
    k.box([cx,s*.478,-.007],[.784,.398,.023],white,f.surface('tread'))
    for(const b of sides){
      k.bolt(cx+b*.391,s*.738,-.008,.012)
      k.bolt(cx+b*.391,s*.267,.005,.011)
    }
  }
  k.rim([cx,0,.004],[.869,.492,.128],.046,.055,steel)
  k.rim([cx,0,.056],[.768,.395,.036],.023,.012,seal,f.rubber)
  for(const s of sides){
    for(let i=0;i<=6;i++){
      if(i===3||i===4)continue
      k.bolt(cx+(i-3)*.133,s*.222,.068,.012)
    }
    for(let i=-1;i<=1;i++)k.bolt(cx+s*.407,i*.128,.068,.012)
  }
  // Frame for the two independently animated over-centre clamps.
  for(const s of sides){
    k.plate([-.12,s*.287,.035],[.189,.123,.074],.018,navy)
    for(const b of sides){
      const x=-.12+b*.079
      k.plate([x,s*.284,.104],[.024,.076,.127],.009,steel,f.metal)
      k.rod([x-.015,s*.278,.15],[x+.015,s*.278,.15],.026,steel,f.metal)
      k.bolt(x,s*.31,.168,.006)
    }
    k.rod([-.22,s*.278,.15],[-.02,s*.278,.15],.012,brass,f.metal,14)
    k.rod([-.222,s*.278,.15],[-.018,s*.278,.15],.009,bright,f.metal,12)
    hazard(k,[-.421,s*.31,.012],.227,.029,5)
  }
  grille(k,[cx,-.491,.011],.687,.159,7)
  k.box([cx,-.641,.009],[.71,.066,.014],steel,f.metal)
  for(let i=0;i<=7;i++)k.bolt(cx+(i-3.5)*.091,-.641,.016)
  for(let i=0;i<7;i++) {
    const x=cx+(i-3)*.101
    k.plate([x,.549,.017],[.093,.29,.029],.009,steel,f.metal)
    k.plate([x,.551,.032],[.07,.251,.02],.008,navy)
    k.rod([x-.035,.467,.053],[x+.035,.467,.053],.018,bright,f.metal,10)
    k.box([x,.442,.062],[.024,.089,.014],brass,f.metal)
    k.box([x,.518,.068],[.029,.111,.022],repair)
    k.plate([x,.576,.085],[.068,.052,.023],.009,deck)
    for(let j=-1;j<=1;j++)k.box([x,.576+j*.011,.099],[.049,.005,.005],brass,f.metal)
    k.bolt(x,.652,.043,.006)
  }
  // The adjoining distribution panel shares the film's emergency circuit.
  const red:V=[6.4,.047,.012]
  k.box([-.889,0,-.17],[.477,1.564,.286],steel,f.metal)
  k.box([-.891,0,-.028],[.44,1.511,.032],white,f.surface('bus'),[.06,0,.296,1])
  for(const x of [-1.08,-.707]){
    k.box([x,0,-.017],[.069,1.557,.071],deck)
    for(let i=-3;i<=3;i++)k.bolt(x,i*.235,.019,.012)
  }
  k.at([-.889,0,.032],0,()=>k.sign([0,0,0],3,.851),0,rightAngle)
  marker(k,[-.813,.606,.035],red,f.emergency,.179,.052)
  k.box([.691,0,-.169],[.894,1.571,.271],navy)
  for(const s of sides){
    k.plate([.731,s*.43,-.04],[.745,.63,.079],.028,repair)
    k.box([.731,s*.431,-.011],[.694,.577,.04],white,f.surface(s<0?'control':'tread'))
    for(const t of sides){
      k.bolt(.73+t*.352,s*.166,0,.012)
      k.bolt(.73+t*.352,s*.71,0,.012)
    }
    k.box([.296,s*.393,-.01],[.098,.738,.081],deck)
    for(const v of sides)k.rod([.296+v*.039,s*.115,.079],[.296+v*.039,s*.694,.079],.007,steel,f.metal,8)
    k.plate([.296,s*.392,.044],[.06,.601,.035],.019,red,f.emergency)
    for(let i=0;i<=7;i++)k.box([.296,s*(i*.084+.096),.076],[.09,.009,.014],steel,f.metal)
  }
  for(let i=0;i<5;i++){
    const x=.493+i*.116
    const z=.12+.012*i
    for(const y of [.282,.517]){
      k.rod([x,y,.005],[x,y,.036],.041,steel,f.metal,8)
      k.rod([x,y,.035],[x,y,.059],.03,seal,f.rubber,12)
    }
    k.hose([[x,.282,.052],[x,.282,z-.016],[x,.329,z],
      [x,.494,z+.008],[x,.517,z-.019],[x,.517,.055]],.019,
      [petrol,rust,cable,bone,cable][i],f.rubber,9,10)
  }
  hazard(k,[.732,.163,.015],.507,.029,9)
  grille(k,[.742,.635,.015],.625,.065,3)
  k.finish()
}
