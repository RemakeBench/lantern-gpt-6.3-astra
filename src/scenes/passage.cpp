// LANTERN · the abandoned transfer trunk, DOCK A to avionics.
#include "shots.h"
#include "kit.h"
#include "suit.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace lantern {
namespace {

constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr int bays=5;
constexpr float pitch=2.20f;
constexpr V pullPoint{.715f,-.091f,-pitch+.215f};
constexpr V sunSlope{1,.398f,.186f};
constexpr float railRadius=.0195f;

struct Finish {
    Kit& k;
    int shell=k.paint({.63f,.60f,.53f},.54f,.49f);
    int repair=k.paint({.38f,.445f,.431f},.45f,.36f);
    int steel=k.metal({.48f,.496f,.511f},.36f,.35f);
    int nickel=k.metal({.257f,.276f,.28f},.44f,.37f);
    int deck=k.paint({.28f,.313f,.314f},.53f,.64f,.48f);
    int petrol=k.paint({.036f,.138f,.151f},.41f,.54f);
    int enamel=k.paint({.052f,.079f,.099f},.35f,.5f);
    int seal=k.rubber({.012f,.016f,.02f},.68f,.47f);
    int ink=k.plain({.01f,.018f,.022f});
    int chalk=k.plain({.78f,.755f,.65f});
    int rust=k.paint({.58f,.079f,.016f},.42f,.49f);
    int caution=k.paint({.868f,.373f,.028f},.38f,.59f,.42f);
    int handle=k.paint({.824f,.316f,.019f},.403f,.59f,.73f);
    int cowl=k.paint({.036f,.045f,.057f},.57f,.37f);
    int canvas=k.fabric({.48f,.434f,.351f},.82f,.49f);
    int web=k.fabric({.085f,.084f,.071f},.76f,.65f);
    int black=k.rubber({.031f,.04f,.044f},.62f,.71f);
    int red=k.glow({3.9f,.085f,.017f},{.22f,.011f,.003f});
    int glow=k.glow({1.7f,1.55f,1.09f},{.24f,.21f,.17f});
};

void arrow(Finish& a,V p,float scale,int mat,float angle=0){
    auto& k=a.k;
    k.push(tr(p)*rz(angle)*lantern::scale(scale));
    k.extrude({},{{-.21f,-.5f},{.21f,-.5f},{.21f,.04f},{.5f,.04f},
                  {0,.54f},{-.5f,.04f},{-.21f,.04f}},.009f,mat,.001f);
    k.pop();
}

// A bar's tangent bends enter keyed sockets. The mounting face is local XY.
void grab(Finish& a,V p,float height,float out,float r,int mat){
    auto& k=a.k;
    k.push(tr(p));
    for(int i:{-1,1}){
        V q=Y*(height*.5f*i);
        k.plate(q+Z*.005f,{r*4.2f,r*5.2f,.012f},r*.97f,a.enamel);
        for(float side:{-1.f,1.f})k.bolt(q+Y*(side*r*1.94f)+Z*.011f,Z,.34f*r,a.steel);
        k.cone(q+Z*.01f,q+Z*.031f,r*1.64f,r*1.26f,a.nickel,20);
        k.ring(q+Z*.031f,Z,r*1.30f,r*.979f,.006f,a.steel,24);
    }
    float y=height*.5f;
    k.pipe({{0,-y,.014f},{0,-y,out},{0,y,out},{0,y,.014f}},r,mat,18,std::min(r*2.32f,out*.47f));
    k.pop();
}

// Sliding pressure leaves behind the near retaining frame, individual seals
// and padded handles. A valve on the port leaf allows manual equalisation.
void lockLeaf(Finish& a,int side,float shift,float dx) {
    auto& k=a.k;
    float h=side;
    k.push(tr((.452f+shift)*h,0,0),{h*dx,0,0});
    k.plate({0,0,-.078f},{.903f,1.998f,.106f},.049f,a.enamel,.009f);
    k.plate({0,0,-.011f},{.874f,1.933f,.032f},.047f,a.repair,.005f);
    k.plate({h*.018f,0,.009f},{.767f,1.852f,.024f},.032f,a.shell,.006f);
    k.frame({h*.018f,0,.023f},{.739f,1.812f,.014f},.031f,.021f,a.steel,.002f);
    for(int i:{-1,1})for(int j=-3;j<=3;++j)
        k.bolt({h*.018f+i*.359f,j*.269f,.03f},Z,.006f,a.nickel);
    k.box({-h*.443f,0,-.046f},{.018f,1.924f,.108f},a.seal,.004f);
    k.box({-h*.402f,0,.017f},{.044f,1.831f,.024f},a.caution,.004f);
    for(int i:{-1,1}){
        k.plate({-h*.413f,i*.532f,.031f},{.062f,.17f,.019f},.009f,a.nickel);
        for(int j:{-1,1})k.bolt({-h*.413f,i*.532f+j*.056f,.041f},Z,.009f);
    }
    k.plate({-h*.256f,0,.025f},{.123f,.641f,.012f},.025f,a.petrol);
    grab(a,{-h*.256f,0,.031f},.514f,.095f,.015f,a.handle);
    arrow(a,{-h*.254f,.42f,.0219f},.086f,a.rust,-h*pi*.5f);
    k.vent({0,-.555f,.021f},.553f,.152f,7,a.nickel);
    k.hazard({0,-.68f,.021f},.55f,.036f,a.caution);
    k.text({0,.452f,.0213f},side>0?"DOCK A":"L4",.069f,a.petrol,.2f,.122f,1,0,.01f,true);
    k.sign({0,.692f,.021f},.568f,.101f,h<0?"INNER LOCK":"TRANSFER",a.enamel,a.chalk,true,true);
    if(side<0) {
        V c={-.067f,.003f,.021f};
        k.push(tr(c));
        k.ring(Z*.009f,Z,.157f,.126f,.021f,a.enamel,64);
        k.ring(Z*.025f,Z,.138f,.117f,.021f,a.nickel,64);
        for(int i=0;i<8;i++) k.bolt(rz(i*tau/8)*V{.146f,0,.019f},Z,.006f);
        k.rod({},Z*.085f,.045f,a.steel,32);
        k.torus(Z*.067f,Z,.095f,.0125f,a.handle,56);
        for(int i=0;i<3;++i)k.beam(Z*.07f,rz(i*tau/3+.15f)*V{.093f,0,.067f},.021f,.014f,a.caution);
        k.bolt(Z*.085f,Z,.021f,a.nickel);
        k.sign({0,-.214f,0},.242f,.048f,"EQUALISE",a.caution,a.ink,false);
        k.pop();
    }else{
        k.plate({.061f,0,.03f},{.316f,.337f,.02f},.028f,a.enamel);
        k.screws({.061f,0,.04f},.285f,.303f,.006f);
        k.sign({.061f,.088f,.04f},.245f,.046f,"PRESSURE",a.repair,a.ink,false);
        k.plate({.061f,.006f,.049f},{.198f,.042f,.021f},.017f,a.black);
        k.plate({.061f,.006f,.061f},{.157f,.023f,.009f},.011f,k.glow({.17f,1.54f,.81f}));
        k.text({.061f,-.081f,.0402f},"BALANCED",.024f,a.chalk);
    }
    k.pop();
}

void entry(Finish& a,float f) {
    auto& k=a.k;
    auto open=[](float t){return .859f*smoothstep(597,645,t);};
    for(int i:{-1,1}){
        lockLeaf(a,i,open(f),open(f+1)-open(f));
        for(float z:{-.12f,.12f}) {
            k.box({0,i*1.022f,z},{3.6f,.102f,.049f},a.nickel);
            k.rod({-1.72f,i*.999f,z*.5f},{1.72f,i*.999f,z*.5f},.019f,a.steel);
        }
        k.box({i*1.289f,0,.954f},{.11f,2.58f,1.62f},a.repair);
    }
    for(float z:{-.193f,.205f}){
        k.frame({0,0,z},{2.56f,2.62f,.111f},.598f,.461f,a.enamel,.009f,13);
        k.frame({0,0,z+.061f},{1.84f,1.9f,.027f},.233f,.105f,a.steel,.005f,13);
        k.frame({0,0,z+.082f},{1.691f,1.751f,.033f},.155f,.034f,a.seal,.004f,13);
        for(int i:{-1,1})for(int j=-4;j<=4;++j)
            k.bolt({i*.883f,j*.162f,z+.075f},Z,.009f,a.nickel);
    }
    for(int side:{-1,1}){
        k.plate({side*1.068f,0,.283f},{.251f,1.872f,.055f},.025f,a.repair);
        k.screws({side*1.068f,0,.311f},.205f,1.774f,.01f);
        k.vent({side*1.068f,-.48f,.311f},.168f,.276f,13,a.nickel);
        k.sign({side*1.068f,.301f,.311f},.204f,.049f,"DOCK A",a.shell,a.ink);
        grab(a,{side*1.068f,-.043f,.311f},.48f,.102f,.019f,a.handle);
        k.box({0,1.284f*side,.925f},{2.57f,.112f,1.5f},a.enamel);
    }
    // Spill from the tug lock behind the operator.
    k.s.light({-.37f,.66f,1.21f},{1.85f,1.53f,1.14f},{.44f,0,0},{0,.09f,0});
}

// Frame-mounted handhold, with a dogleg reaching around the jamb. Its
// vertical centreline and the suit's grip refer to the same datum.
void stanchion(Finish& a,int side) {
    auto& k=a.k;
    V q{side*pullPoint.x,pullPoint.y,pullPoint.z+pitch};
    V start{side*1.016f,q.y,.102f};
    for(int i:{-1,1}){
        V socket=start+Y*(i*.379f);
        k.plate(socket+Z*.008f,{.13f,.103f,.023f},.014f,a.enamel);
        k.screws(socket+Z*.0195f,.099f,.069f,.007f);
        k.cone(socket+Z*.018f,socket+Z*.064f,.045f,.029f,a.nickel,24);
        k.ring(socket+Z*.059f,Z,.032f,.019f,.019f,a.steel,24);
        k.ring(q+Y*(i*.264f),Y,.021f,.019f,.018f,a.steel,32);
        k.ring(q+Y*(i*.243f),Y,.0203f,.019f,.016f,a.ink,32);
    }
    V u=Y*.379f,r=start+Z*(q.z-start.z);
    k.pipe({start-u+Z*.035f,r-u,q-u,q+u,r+u,start+u+Z*.035f},
           railRadius,a.handle,24,.054f);
}

// The upper half of a shrouded red egress marker is protected by a hood.
void marker(Finish& a,V p,bool red){
    auto& k=a.k;
    k.push(tr(p));
    k.plate({}, {.216f,.092f,.024f},.018f,a.cowl);
    k.plate(Z*.014f,{.178f,.062f,.014f},.023f,a.nickel);
    k.frame(Z*.021f,{.168f,.056f,.021f},.023f,.008f,a.seal);
    k.plate(Z*.031f,{.151f,.037f,.024f},.016f,red?a.red:a.glow);
    for(float x:{-.096f,.096f})k.bolt({x,0,.012f},Z,.005f);
    k.box({0,.039f,.031f},{.21f,.011f,.059f},a.enamel,.003f);
    for(float x:{-.046f,.046f})
        k.pipe({{x,-.034f,.012f},{x,-.034f,.049f},{x,.038f,.049f}},.003f,a.nickel,8,.009f);
    k.pop();
}

void hoop(Finish& a,int id) {
    auto& k=a.k;
    k.push(tr(0,0,-id*pitch));
    k.frame({},{2.668f,2.56f,.178f},.639f,.426f,a.repair,.009f,14);
    k.frame({0,0,.014f},{1.962f,1.854f,.174f},.276f,.089f,a.nickel,.006f,14);
    k.frame({0,0,.085f},{1.94f,1.832f,.046f},.261f,.036f,a.shell,.005f,14);
    k.frame({0,0,.061f},{1.854f,1.746f,.107f},.218f,.054f,a.enamel,.005f,14);
    k.frame({0,0,.009f},{1.818f,1.71f,.074f},.20f,.043f,a.seal,.006f,14);
    k.frame({0,0,-.059f},{1.891f,1.783f,.061f},.24f,.061f,a.steel,.004f,14);
    for(int i:{-1,1}) {
        k.plate({i*1.108f,0,.095f},{.245f,1.902f,.015f},.027f,
            id%2==0?a.enamel:a.petrol);
        for(int j=-4;j<=4;++j)k.bolt({i*.951f,j*.16f,.108f},Z,.009f,a.nickel);
        for(int j=-3;j<=3;++j)k.bolt({j*.188f,i*.898f,.108f},Z,.009f,a.nickel);
        // Each station has one long dogleg and an opposing flush grab.
        if((id%2?1:-1)==i)stanchion(a,i);
        else grab(a,{i*1.066f,-.047f,.102f},.784f,.107f,.019f,a.handle);
        k.vent({i*1.108f,-.65f,.102f},.174f,.177f,9,a.nickel);
        k.sign({i*1.108f,.477f,.102f},.189f,.077f,
               "P"+std::to_string(id),a.shell,a.ink,true,true);
        marker(a,{i*1.108f,.632f,.114f},i<0);
        arrow(a,{i*1.108f,.803f,.104f},.102f,a.chalk);
    }
    k.plate({0,-.983f,.101f},{1.301f,.141f,.027f},.018f,a.enamel);
    k.hazard({0,-.974f,.115f},1.189f,.074f,a.caution,a.ink,.126f);
    constexpr std::string_view heading[]={"LANTERN-4","STORES","PUMP BAY","DC BUS","BAY FIVE"};
    k.sign({0,.997f,.089f},.733f,.127f,heading[id-1],a.enamel,a.chalk,true,true);
    for(int i:{-1,1})marker(a,{i*.572f,1.003f,.101f},false);
    // Pool of faded work light below the surviving egress fixtures.
    k.s.light(k.world({0,.816f,.247f}),V{.818f,.659f,.461f}*(id%2?1.14f:.6f),X*.544f,Z*.096f);
    k.pop();
}

// Bound webbing. The centreline follows the rolled hems at each guide and
// the turning surfaces in the adjuster. The two selvedges follow every bend.
void instepWeb(Finish& a,const std::vector<V>& control,int material) {
    auto& k=a.k;
    auto path=elbow(control,.009f,8);
    std::vector<Section> tape;
    for(auto q:path)tape.push_back({q,.0021f,.0305f,.48f});
    k.loft(tape,material,20,Y);
    for(float edge:{-.026f,.026f}){
        auto seam=path;
        for(auto& v:seam)v.y+=edge;
        k.pipe(seam,.00136f,a.canvas,7);
    }
}

// Removable web over the instep. Keep the underside open to admit the boot.
void restraint(Finish& a,V p,int side) {
    auto& k=a.k;
    k.push(tr(p)*rz(.101f*side));
    k.plate(Z*.005f,{.244f,.385f,.012f},.058f,a.nickel);
    k.plate(Z*.012f,{.167f,.353f,.015f},.053f,a.black);
    for(int i=-4;i<=5;i++){
        float y=i*.029f;
        float d=.073f-.005f*std::max(0,std::abs(i)-3);
        for(int j:{-1,1})k.beam({j*.004f,y,.02f},{j*d,y-.018f,.02f},.009f,.006f,
                                    a.deck,.001f,Z);
    }
    for(int i:{-1,1}){
        float x=i*.101f;
        k.plate({x,.028f,.016f},{.04f,.182f,.014f},.011f,a.enamel);
        for(float d:{-.046f,.101f})k.bolt({x,d,.023f},Z,.009f,a.steel);
        k.pipe({{x,-.008f,.022f},{x,-.008f,.053f},{x,.09f,.053f},{x,.09f,.022f}},
                .0051f,a.steel,12,.012f);
    }
    k.push(tr(0,.041f,0));
    k.frame(Z*.158f,{.074f,.089f,.01f},.01f,.009f,a.steel,.002f);
    k.rod({0,-.044f,.158f},{0,.044f,.158f},.006f,a.nickel,20);
    for(int i:{-1,1})k.bolt({0,.044f*i,.158f},Y*i,.0046f);
    instepWeb(a,{{-.089f,0,.107f},{-.099f,0,.083f},{-.092f,0,.042f},
                 {-.112f,0,.042f},{-.106f,0,.083f},{-.085f,0,.128f},
                 {-.051f,0,.159f},{-.023f,0,.172f},{-.023f,0,.146f},
                 {-.046f,0,.15f},{-.073f,0,.13f}},a.web);
    // Enter from above the right rim, dive below the centre bar, rise back
    // through the left slot and return over the buckle to the keeper.
    instepWeb(a,{{.089f,0,.107f},{.099f,0,.083f},{.092f,0,.042f},
                 {.112f,0,.042f},{.106f,0,.083f},{.085f,0,.128f},
                 {.047f,0,.161f},{.016f,0,.172f},{.012f,0,.1498f},
                 {-.013f,0,.1498f},{-.013f,0,.181f},{.034f,0,.178f},
                 {.054f,0,.168f},{.094f,0,.134f},{.123f,0,.119f}},a.web);
    // Lock stitching crosses both thicknesses of the fixed ends.
    for(int i:{-1,1})for(int row=0;row<3;++row)for(int j=0;j<9;++j){
        V p{(.105f-.002f*row)*i,-.025f+.0058f*j,.085f+row*.004f};
        k.hose(p-X*(i*.0079f),p+X*(i*.0064f),p+X*(i*.0064f)+Y*.0036f,
               p-X*(i*.0079f)+Y*.0036f,.00064f,a.canvas,6,6);
    }
    k.push(tr(.069f,0,.147f)*ry(2.274f));
    k.frame({},{.026f,.078f,.012f},.006f,.0034f,a.nickel,.0007f);
    k.pop();
    k.push(tr(.119f,0,.121f)*ry(.47f));
    k.plate({},{.021f,.065f,.007f},.005f,a.caution);
    for(int i:{-1,1})k.bolt({0,i*.022f,.0035f},Z,.003f);
    k.pop();
    k.pop();
    k.plate({0,-.169f,.033f},{.121f,.033f,.039f},.014f,a.enamel);
    k.hazard({0,-.169f,.053f},.084f,.019f,a.caution);
    k.pop();
}

void floorPlate(Finish& a,int id) {
    auto& k=a.k;
    // X across, local +Y travels into the passage. Service channels at sides.
    k.push(face({0,-1.136f,0},Y,-Z));
    k.box({0,0,-.066f},{2.57f,pitch,.071f},a.enamel);
    for(float i:{-1.f,1.f}){
        k.box({i*.591f,0,-.006f},{.036f,2.06f,.054f},a.nickel);
        k.plate({0,i*.509f,-.015f},{1.132f,1.005f,.034f},.032f,a.deck,.005f);
        k.screws({0,i*.509f,.002f},1.066f,.935f,.009f);
        k.plate({i*.907f,0,-.016f},{.577f,2.012f,.04f},.027f,a.enamel);
        k.screws({i*.907f,0,.004f},.522f,1.955f,.011f);
        for(int j:{-1,1}){
            k.vent({i*.904f,j*.475f,.004f},.336f,.617f,15,a.black);
            for(int h=0;h<3;++h)
                k.plate({i*.418f,j*(.278f+.065f*h),.003f},{.166f,.023f,.004f},.007f,a.black);
        }
        restraint(a,{i*.236f,(id%2?.397f:-.51f)+i*.057f,.001f},int(i));
    }
    arrow(a,{0,id%2?-.39f:.46f,.003f},.13f,a.chalk);
    k.pop();
}

void overhead(Finish& a,int id){
    auto& k=a.k;
    k.push(face({0,1.18f,0},-Y,Z));
    k.box({0,0,-.041f},{2.62f,pitch,.089f},a.enamel);
    for(float i:{-1.f,1.f}){
        k.box({i*.526f,0,.046f},{.043f,2.051f,.163f},a.nickel);
        k.plate({i*.253f,0,.05f},{.493f,2.035f,.093f},.032f,id==3?a.repair:a.shell);
        k.screws({i*.253f,0,.097f},.432f,1.977f,.009f);
        k.vent({i*.253f,.672f,.097f},.366f,.218f,9,a.enamel);
        k.frame({i*.253f,-.382f,.101f},{.417f,.841f,.016f},.031f,.023f,a.repair);
        k.plate({i*.253f,-.62f,.098f},{.172f,.052f,.007f},.019f,a.ink);
        k.plate({i*.253f,-.621f,.104f},{.124f,.019f,.008f},.005f,a.nickel);
        // Looms run between bulkhead feedthroughs, in a suspended tray.
        for(int c=0;c<5;c++){
            float x=i*(.625f+c*.100f);
            float r=c%2?.025f:.036f;
            float d=.078f+c*.015f;
            int coat[]={a.seal,a.rust,a.nickel,a.ink,a.petrol};
            k.cable({{x,-1.026f,d},{x,-.542f,d},{x+i*.014f,.274f,d+.021f},
                     {x,.636f,d},{x,1.026f,d}},r,coat[c],a.steel,.47f,.072f);
            for(int side:{-1,1})k.ring({x,side*.981f,d},Y,r*1.48f,r,.029f,a.enamel,18);
        }
        for(float d:{-.578f,.471f}){
            for(float x:{.569f,1.09f})
                k.box({i*x,d,.112f},{.018f,.042f,.223f},a.nickel);
            k.box({i*.829f,d,.225f},{.55f,.047f,.015f},a.steel);
            for(float x:{.569f,1.09f})k.bolt({i*x,d,.232f},Z,.009f,a.nickel);
        }
    }
    // Bolted cowl and cold, dead diffuser. Only the side markers still run.
    k.plate(Z*.111f,{.625f,.139f,.032f},.018f,a.enamel);
    k.frame(Z*.143f,{.622f,.133f,.041f},.017f,.026f,a.nickel);
    k.plate(Z*.145f,{.593f,.107f,.018f},.018f,a.repair);
    k.screws(Z*.163f,.588f,.094f,.006f);
    k.pop();
}

void hinge(Finish& a,V p){
    auto& k=a.k;
    for(int i:{-1,1}){
        k.plate(p+X*(i*.021f),{.044f,.114f,.009f},.007f,a.nickel);
        for(int j:{-1,1})k.bolt(p+V{i*.028f,j*.036f,.004f},Z,.005f);
        k.ring(p+V{0,i*.037f,.008f},Y,.013f,.006f,.032f,a.steel,16);
    }
    k.rod(p+V{0,-.061f,.008f},p+V{0,.061f,.008f},.007f,a.nickel,16);
    k.ring(p+Z*.008f,Y,.013f,.006f,.039f,a.enamel,16);
}

void cabinet(Finish& a,V p,bool tall,int hingeSide,int colour,std::string_view name){
    auto& k=a.k;
    k.push(tr(p));
    float h=tall?.935f:.45f,b=hingeSide;
    k.plate(Z*.043f,{.581f,h,.092f},.025f,a.enamel);
    k.frame(Z*.09f,{.581f,h,.029f},.022f,.024f,a.nickel);
    k.plate(Z*.106f,{.535f,h-.045f,.036f},.013f,colour);
    for(int i:{-1,1})hinge(a,{b*.271f,i*(h*.5f-.117f),.121f});
    k.plate({-b*.21f,0,.128f},{.077f,.162f,.018f},.022f,a.enamel);
    k.cone({-b*.21f,0,.136f},{-b*.21f,0,.153f},.031f,.024f,a.steel,16);
    k.plate({-b*.21f,.027f,.154f},{.029f,.096f,.021f},.011f,a.handle);
    k.bolt({-b*.21f,0,.165f},Z,.007f,a.nickel);
    k.vent({b*.021f,-h*.5f+.146f,.124f},.303f,.135f,6,a.enamel);
    k.sign({b*.017f,h*.5f-.114f,.124f},.268f,.063f,name,a.enamel,a.chalk);
    if(tall){
        grab(a,{-b*.125f,.035f,.124f},.255f,.079f,.014f,a.enamel);
        // Inserted inventory slip, retained by turned-up channel lips.
        k.plate({b*.073f,.031f,.126f},{.129f,.215f,.01f},.011f,a.nickel);
        k.plate({b*.073f,.031f,.132f},{.112f,.193f,.003f},.004f,a.chalk);
        for(float i:{-1.f,1.f})k.box({b*.073f+i*.056f,.031f,.134f},{.009f,.2f,.007f},a.steel);
        k.text({b*.073f,.082f,.134f},"COUNT",.014f,a.ink);
        for(int i=0;i<4;++i)k.box({b*.073f,.049f-i*.025f,.134f},{.082f,.0018f,.0006f},a.ink);
    }
    k.pop();
}

void lockers(Finish& a,int id){
    auto& k=a.k;
    k.push(face({-1.237f,0,0},X));
    k.box({0,0,-.033f},{pitch,2.46f,.067f},a.cowl);
    for(float x:{-.931f,-.316f,.316f,.931f}){
        k.box({x,0,.052f},{.035f,2.17f,.125f},a.nickel);
        for(int y=-2;y<=2;++y)k.bolt({x,y*.426f,.1145f},Z,.008f);
    }
    constexpr const char* contents[5][3]={
        {"AIR KIT","TETHERS","SUIT O2"},{"DRY FOOD","WATER","SPARES"},{"PATCHES","HARNESSES","CABLES"},
        {"PUMP 1","PUMP 2","RETURN"},{"FILTERS","RELAYS","24 V DC"}};
    for(int c=0;c<3;++c){
        float x=(c-1)*.621f;
        for(int j:{-1,1}){
            float y=j*.484f;
            int door=(c+id)%2?a.shell:a.repair;
            if((c+id+(j>0))%3==0){
                for(int row:{-1,1})cabinet(a,{x,y+row*.242f,0},false,row,
                    row>0?door:a.petrol,row>0?contents[id][c]:"RESERVE");
            }else cabinet(a,{x,y,0},true,c==1?-1:1,door,contents[id][c]);
        }
    }
    for(float y:{-.967f,0.f,.967f})
        k.box({0,y,.054f},{1.881f,.024f,.127f},a.nickel);
    k.pop();
}

// Two shaped faces sharing a pressed seam. The map returns a point in
// physical units for coordinates in [-1,1] and side +/-1. Both the small
// foil pouch and the large cargo covers have their own deformation.
template<class Map>
void stitchedSheet(Kit& k,int nx,int ny,int surface,int edge,Map map) {
    Shape sheet;
    for(int side:{1,-1}){
        std::vector<V> vertices;
        for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i)
            vertices.push_back(map(2.f*i/nx-1,2.f*j/ny-1,float(side)));
        sheet.grid(vertices,nx+1,ny+1,surface,false,false,side<0);
    }
    int n=nx+1,m=(ny+1)*n;
    auto seal=[&](int i,int j){
        auto p=[&](int t){return sheet.vertices[t].p;};
        sheet.quad(p(j),p(i),p(i+m),p(j+m),edge,.89f,.78f);
        for(int v:{i,i+m}){
            sheet.vertices[v].edge=.85f;sheet.vertices[v].ao=.75f;
        }
    };
    for(int i=0;i<nx;++i){
        seal(i,i+1);
        seal(n*ny+i+1,n*ny+i);
    }
    for(int j=0;j<ny;j++){
        seal((j+1)*n,j*n);
        seal(j*n+nx,(j+1)*n+nx);
    }
    k.mesh(std::move(sheet));
}

// A 58 mm restraint web swept around the captured end pins. The narrow
// rolled hems are separate from the load-bearing cloth.
void cargoWeb(Finish& a,const std::vector<V>& control,int fabric) {
    auto& k=a.k;
    auto centres=elbow(control,.0098f,10);
    std::vector<Section> sections;
    for(auto v:centres)sections.push_back({v,.00245f,.029f,.56f});
    k.loft(sections,fabric,24,Y);
    for(float offset:{-.026f,.026f}){
        auto edge=centres;
        for(auto& v:edge)v.y+=offset;
        k.pipe(edge,.00132f,a.canvas,8);
    }
}

void cargoBand(Finish& a,int fabric,float y) {
    auto& k=a.k;
    k.push(tr(0,y,0));
    // The bearing in each side bracket has room for the folded web.
    for(int i:{-1,1}){
        V q={i*.427f,0,.099f};
        k.plate(q-Z*.042f,{.043f,.157f,.027f},.009f,a.nickel);
        for(int j:{-1,1}){
            k.plate(q+V{0,.043f*j,-.012f},{.033f,.015f,.054f},.005f,a.enamel);
            k.bolt(q+V{0,.063f*j,-.0285f},Z,.007f,a.steel);
            k.bolt(q+V{0,.051f*j,0},Y*j,.007f,a.steel);
        }
        k.rod(q-Y*.05f,q+Y*.05f,.0048f,a.steel,18);
    }
    // Three rollers follow the dogleg of two keeper cheeks. The centre
    // roller stands proud of its neighbours to pinch the returning tail.
    for(int i:{-1,1}){
        k.box({0,.039f*i,.167f},{.123f,.009f,.007f},a.steel,.0017f);
        for(int j=-1;j<=1;++j){
            V tip{.055f*j,.039f*i,j?.18f:.192f};
            k.box({tip.x,tip.y,(tip.z+.167f)*.5f},{.013f,.009f,tip.z-.165f},a.steel,.002f);
            k.rod(tip-Y*.0047f,tip+Y*.0047f,.0085f,a.steel,20);
        }
    }
    for(int i=-1;i<=1;++i){
        V q={.055f*i,0,i?.18f:.192f};
        k.rod(q-Y*.044f,q+Y*.044f,i?.0069f:.0094f,a.nickel,22);
        for(int j:{-1,1})k.bolt(q+Y*(.044f*j),Y*j,.0058f,a.nickel);
    }
    // From the stitched return at the wall, around the anchor pin and
    // back to the buckle. The left web takes a full turn around its pin.
    std::vector<V> left={{-.321f,0,.155f},{-.373f,0,.139f},{-.415f,0,.109f},
                         {-.425f,0,.084f},{-.442f,0,.097f},{-.412f,0,.12f},
                         {-.376f,0,.145f},{-.309f,0,.163f},{-.178f,0,.17f},
                         {-.096f,0,.17f}};
    std::vector<V> right=left;
    for(auto& point:right)point.x=-point.x;
    left.insert(left.end(),{{-.044f,0,.1704f},{-.044f,0,.191f},
                            {-.07f,0,.191f},{-.102f,0,.175f},{-.158f,0,.175f}});
    right.insert(right.end(),{{.065f,0,.18955f},{.034f,0,.18955f},{.014f,0,.18f},
                              {-.0135f,0,.18f},{-.0135f,0,.2045f},{.018f,0,.2045f},
                              {.065f,0,.1965f},{.103f,0,.177f},{.155f,0,.177f},
                              {.179f,0,.182f},{.224f,0,.223f},{.258f,0,.221f},
                              {.241f,0,.176f},{.113f,0,.182f}});
    cargoWeb(a,left,fabric);
    cargoWeb(a,right,fabric);
    // Double pass keeper. The last fold forms a loop that admits a gloved
    // fingertip and lets the crew member lift and pay out the band.
    k.push(tr(.104f,0,.174f)*ry(pi*.5f));
    k.frame({},{.024f,.074f,.012f},.006f,.004f,a.nickel,.0012f);
    k.pop();
    auto tack=[&](V where,float angle){
        k.push(tr(where)*ry(angle));
        for(int row:{-1,1})for(int j=0;j<9;++j){
            V p{row*.005f,-.025f+j*.0057f,.001f};
            k.hose(p,p+.0033f*Z,p+.0033f*Z+Y*.0038f,p+Y*.0038f,.00071f,a.canvas,6,6);
        }
        k.pop();
    };
    tack({-.13f,0,.175f},0);
    tack({.136f,0,.181f},.043f);
    for(int i:{-1,1})tack({.349f*i,0,.1523f},.26f*i);
    k.plate({.24f,0,.2225f},{.033f,.059f,.009f},.006f,a.black);
    for(int i=-2;i<=2;++i)
        k.rod({.24f+i*.005f,-.025f,.227f},{.24f+i*.005f,.025f,.227f},.0013f,a.nickel,10);
    k.pop();
}

void cargo(Finish& a,V p,bool old) {
    auto& k=a.k;
    k.push(tr(p));
    auto fold=[old](float u,float v,float sign) {
        float phase=old?0.f:1.18f;
        float x=u*(.417f-.021f*v*v),y=v*(.48f-.025f*u*u);
        float s=std::abs(std::sin(3.56f*pi*(u+v)+.1f*std::sin(5*u+phase)));
        float t=std::abs(std::sin(3.56f*pi*(u-v)+.09f*std::sin(3*v-phase)));
        float ridge=std::pow(.025f+.975f*s*t,.695f);
        float gather=.0032f*std::sin(17*u+19*v+phase)
                    +.0026f*std::sin(32*u-17*v+phase)*std::abs(v);
        float depth=.088f+.026f*ridge+gather;
        float cover=std::pow(std::max(0.f,(1-u*u)*(1-v*v)),.23f);
        // Sewn label pocket flattens the middle of the soft cover.
        float pocket=1-smoothstep(1.f,1.37f,std::max(std::abs(u)*3.74f,std::abs(v)*8.6f));
        float height=mix(.006f+depth*cover,.102f,pocket);
        float d=std::abs(std::abs(y)-.248f);
        float seat=1-smoothstep(.029f,.052f,d);
        float r=std::abs(x);
        float limit=.1678f-.014f*(1-smoothstep(.05f,.101f,r))
                    -.008f*clamp01((r-.178f)/.131f)-.016f*clamp01((r-.309f)/.067f)
                    -.033f*clamp01((r-.376f)/.04f)-.006f*smoothstep(.298f,.323f,r);
        float z=sign>0?.079f+height:.079f-.031f*cover;
        if(sign>0)z=mix(z,limit,seat);
        return V{x,y,z};
    };
    k.plate({0,0,.021f},{.904f,1.021f,.048f},.052f,a.petrol);
    k.screws({0,0,.046f},.835f,.965f,.009f);
    stitchedSheet(k,104,112,old?a.canvas:k.fabric({.353f,.396f,.412f}),a.web,fold);
    for(int i:{-1,1}){
        std::vector<V> seam;
        for(int n=0;n<=32;++n)seam.push_back(fold(i,n/16.f-1,.9f));
        k.pipe(seam,.008f,a.web,8);
        seam.clear();
        for(int n=0;n<=32;++n)seam.push_back(fold(n/16.f-1,i,.9f));
        k.pipe(seam,.008f,a.web,8);
        cargoBand(a,i>0?a.web:k.fabric({.421f,.089f,.032f}),i*.248f);
    }
    k.plate({0,0,.183f},{.196f,.092f,.011f},.01f,a.web);
    k.sign({0,0,.1885f},.169f,.057f,old?"SOFT KIT":"LINERS",a.chalk,a.ink,false);
    k.pop();
}

void manifold(Finish& a,V p) {
    auto& k=a.k;
    k.push(tr(p));
    k.plate(Z*.02f,{.898f,1.01f,.054f},.044f,a.enamel);
    k.frame(Z*.051f,{.877f,.988f,.031f},.039f,.031f,a.nickel);
    k.screws(Z*.067f,.832f,.943f,.009f);
    k.sign({0,.367f,.048f},.557f,.089f,"AIR ISOLATION",a.shell,a.ink,true,true);
    for(int i:{-1,1}){
        float x=.179f*i;
        int coat=i>0?a.rust:a.petrol;
        V centre={x,.162f,.042f},returnPort={x*1.42f,-.338f,.047f};
        for(V q:{centre,returnPort}){
            k.plate(q+Z*.017f,{.185f,.175f,.034f},.025f,a.repair);
            k.screws(q+Z*.034f,.143f,.131f,.008f);
            k.cone(q+Z*.027f,q+Z*.081f,.072f,.057f,a.nickel,12);
            k.ring(q+Z*.078f,Z,.063f,.032f,.012f,a.steel,24);
        }
        k.rod(centre+Z*.061f,centre+Z*.149f,.056f,a.black,24);
        k.rod(centre+Z*.121f,centre+Z*.173f,.029f,a.steel,24);
        k.push(tr(centre+Z*.169f)*rz(i*.361f));
        k.plate({0,.032f,0},{.047f,.159f,.025f},.019f,a.handle);
        k.bolt(Z*.013f,Z,.013f,a.nickel);
        k.pop();
        k.cable({centre+Z*.11f-Y*.036f,centre+Z*.11f-Y*.177f,
                  returnPort+Z*.182f+Y*.148f,returnPort+Z*.181f,returnPort+Z*.076f},
                  .022f,coat,a.nickel,.209f,.073f);
        k.plate({x,-.003f,.077f},{.139f,.064f,.064f},.017f,a.nickel);
        k.box({x,-.003f,.182f},{.127f,.026f,.015f},a.steel);
        for(int j:{-1,1}) {
            V q={x+j*.051f,-.003f,.082f};
            k.rod(q,q+Z*.103f,.009f,a.nickel);
            k.bolt(q+Z*.108f,Z,.01f);
        }
        k.sign({x*.508f,-.17f,.047f},.139f,.047f,i<0?"LINE A":"LINE B",a.caution,a.ink,false);
    }
    k.pop();
}

// Long pressure windows at the three monitoring stations. A central guard
// and asymmetric roller blind leave two narrow slits of direct sunlight.
void inspectionWindow(Finish& a) {
    auto& k=a.k;
    k.frame({0,0,-.019f},{1.236f,.615f,.142f},.091f,.103f,a.shell,.007f,11);
    k.frame({0,0,.051f},{1.154f,.551f,.029f},.072f,.073f,a.nickel,.004f,10);
    k.frame({0,0,.058f},{1.064f,.456f,.039f},.052f,.028f,a.steel,.004f,9);
    k.frame({0,0,.062f},{1.015f,.412f,.044f},.039f,.012f,a.seal,.002f,7);
    k.frame({0,0,-.015f},{1.044f,.431f,.026f},.039f,.025f,a.seal);
    k.plate({0,0,.01f},{1.024f,.407f,.022f},.036f,k.glass({.981f,.992f,1.f}),.0012f,8);
    for(int i:{-1,1}){
        for(int j=-4;j<=4;++j)k.bolt({j*.125f,i*.247f,.066f},Z,.009f,a.steel);
        k.plate({.544f*i,0,.081f},{.062f,.126f,.032f},.013f,a.enamel);
        for(int j:{-1,1})k.bolt({i*.544f,j*.044f,.097f},Z,.007f,a.steel);
        // A blind bored socket and clamp ferrule enclose the end of the tube.
        k.rod({i*.537f,0,.098f},{i*.563f,0,.098f},.027f,a.enamel,28);
        k.ring({i*.522f,0,.098f},X,.026f,.0177f,.034f,a.steel,32,.0012f);
        k.ring({i*.503f,0,.098f},X,.021f,.0178f,.006f,a.seal,32);
        k.bolt({i*.524f,0,.124f},Z,.006f,a.nickel);
        k.plate({.483f*i,.165f,.065f},{.042f,.067f,.039f},.009f,a.nickel);
        k.bolt({.484f*i,.166f,.085f},Z,.007f);
    }
    k.rod({-.538f,0,.098f},{.538f,0,.098f},.018f,a.nickel,24);
    k.rod({-.489f,.165f,.064f},{.489f,.165f,.064f},.023f,a.cowl,24);
    k.box({0,.185f,.059f},{.943f,.05f,.018f},a.enamel);
    k.rod({-.46f,.142f,.067f},{.46f,.142f,.067f},.0048f,a.steel,14);
}

// Actual cuts in the shell carry either a round seat or a long inspection
// window. The intersection through both seals controls the lit bands.
void dayPort(Finish& a,int id,float f,const std::array<Kit::Assembly,2>* packs=nullptr) {
    auto& k=a.k;
    bool wide=id<3;
    constexpr float heights[]={.54f,.332f,.69f,.462f,.587f};
    float u=(id==0?.10f:id==1?-.084f:id==2?.062f:.037f),y=heights[id];
    float halfWidth=wide?.546f:.32f,halfHeight=wide?.228f:.32f;
    k.push(face({1.237f,0,0},-X));
    float top=y+halfHeight,bottom=y-halfHeight;
    k.box({0,(top+1.242f)*.5f,-.057f},{pitch,1.247f-top,.113f},a.repair);
    k.box({0,(bottom-1.242f)*.5f,-.057f},{pitch,1.247f+bottom,.113f},a.repair);
    for(int i:{-1,1}){
        float w=pitch*.5f-i*u-halfWidth;
        k.box({u+i*(halfWidth+w*.5f),y,-.057f},{w+.002f,2*halfHeight+.004f,.113f},a.repair);
        float x=i*.851f;
        k.plate({x,.545f,.014f},{.232f,.886f,.038f},.019f,a.petrol);
        k.screws({x,.545f,.033f},.192f,.84f,.008f);
        grab(a,{x,.51f,.034f},.50f,.098f,.017f,a.enamel);
        k.sign({x,.864f,.034f},.178f,.053f,i>0?"BAFFLE":"GLASS",a.chalk,a.ink);
        V mount{i*.473f,-.524f,0};
        if((id==1&&i>0)||(id==3&&i<0))manifold(a,mount);
        else {
            bool old=(2*id+(i==1))%3!=1;
            if(packs)k.stamp((*packs)[old],tr(mount));
            else cargo(a,mount,old);
        }
    }
    // The retaining flange covers the square's diagonal. A removable bezel
    // clamps the inner pane to the cylinder and protects the sealing groove.
    k.push(tr(u,y,0));
    if(wide)inspectionWindow(a);
    else{
    k.ring(Z*.011f,Z,.466f,.298f,.034f,a.shell,80,.005f);
    k.ring(-Z*.034f,Z,.321f,.287f,.165f,a.cowl,80,.003f);
    k.ring(Z*.042f,Z,.398f,.304f,.034f,a.nickel,80,.004f);
    k.ring(Z*.048f,Z,.334f,.286f,.036f,a.steel,80,.004f);
    k.torus(Z*.067f,Z,.299f,.011f,a.seal,80,12);
    for(int i=0;i<16;++i){
        V p=rz(tau*i/16)*V{.366f,0,.059f};
        k.bolt(p,Z,.011f,a.steel);
    }
    k.rod(-Z*.036f,-Z*.014f,.29f,k.glass({.981f,.992f,1.f}),80,.001f);
    k.ring(-Z*.014f,Z,.29f,.275f,.012f,a.seal,80);
    k.ring(-Z*.036f,Z,.29f,.275f,.012f,a.seal,80);
    }
    auto start=k.world(Z*.108f);
    // Daylight and reflected sky pass through the same port. Downstream
    // structure progressively cuts the ambient component towards avionics.
    V source={1.18f,1.42f,1.76f};
    k.s.light(start-X*.011f,source,k.dir(X)*(wide?.395f:.193f),Y*(wide?.106f:.193f));
    const auto shaft=[&](V origin,float r,float flux){
        k.s.beam(origin,origin-sunSlope*2.398f,V{1,.964f,.882f}*flux,r,r+.012f,.51f);
    };
    if(wide){
        shaft(start-Y*.111f-Z*.116f,.079f,.481f);
        shaft(start+Y*.064f+Z*.162f,.052f,.378f);
    }else shaft(start-Y*.048f,.156f,id==3?.149f:.094f);
    k.pop();
    k.pop();

    // Dust in the clear bands scatters in all directions. Keep motes in the
    // same world coordinates as their shaft before entering Kit's bay frame.
    KitRng rand(23488+id*871);
    int glint[]={k.glow({.131f,.124f,.11f},{.54f,.496f,.408f}),
                 k.glow({.54f,.523f,.467f},{.71f,.651f,.544f}),
                 k.glow({1.36f,1.29f,1.18f},{.82f,.74f,.618f})};
    T toBay=inverse(k.xf);
    for(int i=0;i<129;++i){
        float t=rand.unit()*tau;
        V offset{0,wide?(i%3?-.111f:.064f)+rand.range(-.035f,.035f):rand.range(-.171f,.094f),
                 rand.range(wide?-.401f:-.13f,wide?.401f:.13f)};
        V centre=start-sunSlope*rand.range(.103f,2.077f)+offset;
        V velocity=V{-.000207f,.00009f,.000055f}+rand.jitter(.000124f);
        // Keep a helmet-width channel clear in the first band. Shift the
        // initial particle positions along the incoming ray, never per frame.
        if(id==0){
            V offsetFromEye=centre-V{.047f,.027f,-.641f};
            V tangent=norm({.0092f,0,-.0191f});
            V lateral=offsetFromEye-dot(tangent,offsetFromEye)*tangent;
            if(len(lateral)<.153f)centre+=sunSlope*(dot(lateral,sunSlope)>0?.218f:-.218f);
        }
        V pos=centre+(f-720)*velocity;
        int brightness=(i%11==0?2:i%3==0?1:0);
        float size=rand.range(.00074f,.0021f)*(id==0?.83f:1.11f);
        k.push(tr(toBay.point(pos))*rz(t+f*.004f),velocity,Z*.004f);
        k.ellipsoid({},V{1.37f,1,.68f}*size,glint[brightness],8);
        k.pop();
    }
}

// The fixed cheek and keeper stay on the frame. Only the middle knuckle,
// hand-operated dogs and their bearings travel with the leaf.
void farHatch(Finish& a,float unlatched=0,float opening=0) {
    auto& k=a.k;
    k.push(tr(0,0,-bays*pitch-.205f));
    k.frame({}, {2.55f,2.4f,.114f},.704f,.625f,a.enamel,.007f,14);
    k.frame(Z*.067f,{1.669f,1.53f,.053f},.225f,.122f,a.nickel);
    k.frame(Z*.06f,{1.413f,1.276f,.01f},.123f,.053f,a.seal);
    constexpr V pivot{-.722f,0,.152f};
    for(int i:{-1,1}){
        V h=pivot+Y*(i*.346f);
        k.plate(h+V{-.053f,0,-.043f},{.089f,.225f,.031f},.012f,a.steel);
        k.screws(h+V{-.053f,0,-.027f},.055f,.18f,.008f);
        for(int j:{-1,1}){
            k.plate(h+V{-.03f,.071f*j,-.012f},{.064f,.051f,.033f},.012f,a.nickel);
            k.ring(h+Y*(.073f*j),Y,.027f,.013f,.051f,a.nickel,24);
        }
        k.rod(h-Y*.11f,h+Y*.11f,.0129f,a.steel,20);
        for(int j:{-1,1})k.ring(h+Y*(.103f*j),Y,.017f,.012f,.009f,a.steel,20);
        V keeper{.766f,i*.213f,.094f};
        k.plate(keeper+Z*.013f,{.095f,.173f,.027f},.017f,a.steel);
        k.screws(keeper+Z*.027f,.063f,.139f,.008f);
        k.plate(keeper+V{0,-.039f*i,.063f},{.072f,.027f,.079f},.008f,a.nickel);
        k.plate(keeper+V{0,-.007f*i,.101f},{.073f,.092f,.021f},.011f,a.steel);
        k.bolt(keeper+V{0,-.037f*i,.112f},Z,.009f,a.nickel);
    }
    k.push(tr(pivot)*ry(-opening)*tr(-pivot));
    k.plate(Z*.09f,{1.386f,1.246f,.051f},.115f,a.petrol);
    for(int i:{-1,1}){
        V h=pivot+Y*(i*.346f);
        k.plate(h+V{.061f,0,-.023f},{.131f,.085f,.028f},.012f,a.nickel);
        k.ring(h,Y,.027f,.013f,.09f,a.steel,24);
        k.screws(h+V{.077f,0,-.009f},.059f,.055f,.008f);
        V dog{.613f,.213f*i,.1155f};
        k.plate(dog+Z*.011f,{.112f,.135f,.023f},.017f,a.enamel);
        k.screws(dog+Z*.0225f,.083f,.104f,.007f);
        k.cone(dog+Z*.022f,dog+Z*.041f,.044f,.036f,a.steel,28);
        k.push(tr(dog)*rz(i*unlatched*rad(81)));
        k.plate({.078f,0,.055f},{.211f,.043f,.026f},.017f,a.caution,.004f);
        k.rod(Z*.04f,Z*.076f,.025f,a.nickel,24);
        k.bolt(Z*.076f,Z,.014f,a.steel);
        k.rod({.079f,0,.067f},{.079f,0,.11f},.012f,a.nickel,18);
        k.cone({.079f,0,.092f},{.079f,0,.124f},.019f,.021f,a.handle,22);
        k.pop();
        grab(a,{i*.464f,0,.116f},.686f,.121f,.02f,a.handle);
        k.hazard({i*.46f,-.493f,.116f},.277f,.054f,a.caution);
        marker(a,{i*.513f,.502f,.127f},true);
    }
    k.sign({0,.409f,.116f},.74f,.146f,"AVIONICS",a.shell,a.ink,true,true);
    k.rod(Z*.116f,Z*.15f,.252f,a.enamel,48);
    k.ring(Z*.153f,Z,.24f,.223f,.024f,a.steel);
    k.rod(Z*.144f,Z*.23f,.068f,a.nickel,32);
    k.torus(Z*.212f,Z,.167f,.017f,a.handle,48);
    for(int i=0;i<3;++i)k.beam(Z*.213f,rz(i*tau/3+.8f)*V{.166f,0,.213f},.039f,.023f,a.caution);
    k.bolt(Z*.231f,Z,.034f,a.steel);
    k.pop();
    k.s.light(k.world({-.431f,.57f,.34f}),{.134f,.016f,.007f});
    k.pop();
}

// A constant-length tether pivots on the port cabinet. A little slack remains
// in the two sides of the loop, which turn with the card's attachment point.
constexpr V anchor{-.982f,.238f,-.786f};
constexpr float cardEye=.122f;
V spanAt(float frame) {
    float t=(frame-665.f)/30;
    return norm(V{.69f,-.079f+.037f*std::sin(.71f*t),-.119f+.038f*std::sin(.42f*t)})*.686f;
}
T cardPose(float frame) {
    float t=(frame-665.f)/30;
    T r=ry(.596f+.207f*std::sin(t*.64f))*rz(-.18f+.172f*std::sin(t*.82f))
           *rx(.09f*std::cos(t*.58f));
    r.p=anchor+spanAt(frame)-r.vec(Y*cardEye);
    return r;
}
V spinOf(T from,T to) {
    return .5f*(cross(from.x,to.x)+cross(from.y,to.y)+cross(from.z,to.z));
}

void checklist(Finish& a,float f) {
    auto& k=a.k;
    T now=cardPose(f),next=cardPose(f+1);
    k.push(face(anchor-X*.119f,X));
    k.plate(Z*.008f,{.079f,.109f,.021f},.019f,a.enamel);
    k.screws(Z*.018f,.055f,.078f,.005f);
    k.cone(Z*.018f,Z*.101f,.028f,.012f,a.nickel,24);
    k.torus(Z*.114f,X,.019f,.0035f,a.steel,36,8);
    k.pop();
    V span=spanAt(f),omega=cross(norm(span),norm(spanAt(f+1)));
    int orange=k.fabric({.737f,.124f,.014f});
    k.push(tr(anchor),{},omega);
    // Both cord returns follow gentle tangencies into the eyes, with a
    // straight bearing land across each throat. Wrap both grid directions.
    V left=.007f*X,right=span-.0038f*now.x;
    std::vector<V> path={left-.006f*Z};
    auto arc=[&](V a1,V a2,V end,int steps=10){
        V start=path.back();
        for(int i=1;i<=steps;++i)path.push_back(bezier(start,a1,a2,end,float(i)/steps));
    };
    auto out=[&](V eye,V along,V up) {
        V end=eye+.016f*up+.01f*along;
        arc(eye+.01152f*up,end-.00552f*along,end);
    };
    auto in=[&](V eye,V along,V up){
        arc(path.back()-.00552f*along,eye+.01152f*up,eye+.006f*up);
    };
    out(left,X,-Z);
    V far=right-.01f*now.x-.016f*now.z;
    V middle=.48f*span+V{0,-.064f,-.041f};
    arc(path.back()+.138f*X,middle-.095f*X,middle,24);
    arc(middle+.095f*X,far-.105f*now.x,far,24);
    in(right,-now.x,-now.z);
    path.push_back(right+.006f*now.z);
    out(right,-now.x,now.z);
    V near=left+.01f*X+.016f*Z;
    middle=.48f*span+V{0,.024f,.038f};
    arc(path.back()-.105f*now.x,middle+.095f*X,middle,24);
    arc(middle-.095f*X,near+.138f*X,near,24);
    in(left,X,Z);
    std::vector<V> cord;
    int n=int(path.size());
    for(int j=0;j<n;++j) {
        V d=norm(path[(j+1)%n]-path[j])+norm(path[j]-path[(j+n-1)%n]);
        T plane=face(path[j],d);
        for(int i=0;i<16;++i)cord.push_back(plane.point(rz(i*tau/16).x*.0031f));
    }
    Shape loop;
    loop.grid(cord,16,n,-1,true,true);
    k.mesh(std::move(loop),orange);
    k.pop();
    k.push(now,next.p-now.p,spinOf(now,next));
    // Dull buff card and dense carbon ink retain the check lines when the
    // window stripe crosses the page. Reserve blue for the heading and ticks.
    int paper=k.plain({.358f,.344f,.284f},.89f);
    int carbon=k.plain({.002f,.003f,.004f},.91f);
    int blue=k.plain({.008f,.042f,.079f},.82f);
    k.plate({},{.153f,.201f,.0024f},.009f,a.caution,.00048f);
    k.plate({0,0,.0012f},{.148f,.197f,.00064f},.008f,paper,.00019f);
    // Swaged ring in a crimped projecting tab leaves a clear opening.
    k.plate({0,.098f,.0019f},{.035f,.032f,.005f},.006f,a.nickel);
    k.bolt({0,.091f,.0045f},Z,.0042f,a.steel);
    k.ring({0,cardEye,0},Z,.013f,.007f,.006f,a.steel,36);
    k.box({0,.059f,.0016f},{.134f,.026f,.00038f},blue);
    k.text({0,.059f,.00191f},"LOCK CHECK",.0134f,a.chalk,.171f,.165f,.98f);
    k.text({-.0445f,.084f,.00165f},"LANTERN-4",.0061f,carbon,.171f,.18f,.96f);
    k.text({.043f,.084f,.00165f},"REV 04",.0076f,carbon,.171f,.18f,.96f);
    const char* tasks[]={"CHECK SUIT","SEAL INNER","STOW KIT","LOG EXIT"};
    for(int i=0;i<4;++i) {
        float y=.026f-.026f*i;
        k.frame({-.051f,y,.00178f},{.0145f,.0145f,.00038f},.0014f,.00154f,carbon,.000087f,3);
        k.text({-.035f,y,.00174f},tasks[i],.0118f,carbon,.171f,.185f,.98f,-1);
        k.box({0,y-.012f,.00164f},{.126f,.00076f,.00026f},blue);
        if(i!=2) {
            k.push(tr(-.051f,y,.00206f)*scale(1,1,.12f));
            k.pipe({{-.005f,.001f,0},{-.0009f,-.0036f,0},
                    {.007f,.0064f+.001f*i,0}},.00118f,blue,8,.001f);
            k.pop();
        }
    }
    k.box({0,-.078f,.00168f},{.131f,.018f,.00034f},a.caution);
    k.text({0,-.078f,.00197f},"DOCK A",.0107f,carbon,.207f,.18f);
    k.pop();
}

// Click pen. The clip tapers away from the thumb cap and bears against the
// barrel via a rounded retaining foot.
void pen(Finish& a,float f) {
    auto& k=a.k;
    float t=f-665;
    V velocity={-.00035f,.00017f,-.00017f},axis=norm(V{.33f,-.29f,1});
    k.push(tr(V{-.053f,-.121f,-.771f}+velocity*t)*axisAngle(axis,t*.012f)
           *rz(-.78f)*ry(-.44f),velocity,axis*.012f);
    k.rod(Y*-.058f,Y*.061f,.0071f,a.caution,24);
    k.rod(Y*.051f,Y*.066f,.00772f,a.nickel,24);
    k.rod(Y*.066f,Y*.074f,.0058f,a.rust,22);
    k.ring(Y*.060f,Y,.0081f,.007f,.002f,a.steel,24);
    k.rod(Y*-.054f,Y*-.016f,.008f,a.ink,24);
    for(int i=0;i<7;++i)k.ring(Y*(-.021f-.0047f*i),Y,.00856f,.0077f,.00184f,a.black,24);
    k.cone(Y*-.074f,Y*-.056f,.0021f,.0079f,a.steel,24);
    k.cone(Y*-.078f,Y*-.074f,.0006f,.0019f,a.nickel,16);
    k.sphere(Y*-.078f,.00057f,a.steel,16);
    k.loft({{{.007f,.058f,0},.0032f,.0012f},{{.012f,.056f,0},.003f,.0011f},
             {{.013f,.05f,0},.0028f,.0011f},{{.012f,.022f,0},.0025f,.0011f},
             {{.009f,.013f,0},.0025f,.0012f}},a.steel,12,X);
    k.ellipsoid({.009f,.013f,0},{.0021f,.003f,.0025f},a.steel);
    k.pop();
}

T pouchPose(float f){
    float t=f-665.f;
    return tr(V{.367f,.121f,-1.127f}+V{.00024f,.00039f,-.00023f}*t)
         *axisAngle(norm({-.27f,.62f,-.81f}),t*.0086f)*rz(.32f)*ry(.082f);
}

void drink(Finish& a,float f) {
    auto& k=a.k;
    T now=pouchPose(f),next=pouchPose(f+1);
    k.push(now,next.p-now.p,spinOf(now,next));
    int silver=k.mat({{.49f,.52f,.547f},.449f,.39f,.16f,{},FOIL,.13f,1.49f});
    int lid=k.plain({.722f,.093f,.017f},.43f);
    auto fold=[](float u,float v,float sign) {
        float x=(.073f-.009f*std::pow(std::abs(v),8.f))*u;
        float y=.100f*v-.008f*std::pow(std::max(v,0.f),8.f)*u*u;
        float ridge=.69f*std::sin(17*u-11*v+2.41f*std::sin(7*v-u))
                   +.51f*std::sin(12*v+25*u+2.03f*std::sin(8*u+v));
        float r=std::abs(u);
        float t=std::abs(v);
        float volume=std::sqrt(std::max(0.f,(1-u*u)*(1-v*v)));
        float bulge=(.031f+.0037f*ridge*(r+t))*volume;
        float pressure=(1-smoothstep(.82f,.94f,r))*(1-smoothstep(.82f,.93f,t));
        float depth=sign*(.00077f+pressure*bulge)+.0032f*std::sin(7*v+u)*r;
        float printArea=std::max(r/.6f,t/.32f);
        if(sign>0)depth=mix(.0291f,depth,smoothstep(1.f,1.4f,printArea));
        return V{x,y,depth};
    };
    stitchedSheet(k,44,48,silver,a.steel,fold);
    for(int i:{-1,1}){
        std::vector<V> seal;
        for(int j=0;j<=32;++j)seal.push_back(fold(i*.974f,j/16.f-1,1));
        k.pipe(seal,.00116f,a.nickel,8);
    }
    // One injection-moulded fitting from the broad welded pad in the seam
    // through the circular seat, narrowed spout, retaining lip and bore.
    // Each station gives the two radii and its height above the pack centre.
    constexpr V stations[]={
        {.022f,.006f,.077f},{.027f,.009f,.081f},{.030f,.0115f,.086f},
        {.030f,.0135f,.088f},{.028f,.0145f,.090f},{.023f,.0155f,.092f},
        {.018f,.016f,.094f},{.016f,.016f,.096f},{.016f,.016f,.098f},
        {.014f,.014f,.100f},{.0117f,.0117f,.103f},{.011f,.011f,.105f},
        {.011f,.011f,.122f},{.0116f,.0116f,.123f},{.0116f,.0116f,.125f},
        {.011f,.011f,.126f},{.0077f,.0077f,.126f},{.0073f,.0073f,.125f},
        {.0073f,.0073f,.089f},{.016f,.0049f,.077f}
    };
    std::vector<V> wall;
    for(V r:stations)for(int i=0;i<48;++i){
        float t=tau*i/48;
        wall.push_back({r.x*std::cos(t),r.z,-r.y*std::sin(t)});
    }
    Shape shoulder;
    shoulder.grid(wall,48,int(std::size(stations)),a.chalk,true,true);
    k.mesh(std::move(shoulder));
    k.ring(Y*.097f,Y,.0173f,.01555f,.0025f,a.shell,48,.00055f);
    k.torus(Y*.105f,Y,.0113f,.00083f,a.nickel,42,8);
    k.ring(Y*.109f,Y,.0155f,.01f,.004f,lid,28);
    k.rod(Y*.113f,Y*.136f,.016f,lid,30,.0011f);
    for(int i=0;i<18;i++){
        V p=ry(i*tau/18)*V{.016f,0,0};
        k.rod(p+Y*.115f,p+Y*.134f,.00117f,lid,8);
    }
    k.ring(Y*.136f,Y,.013f,.012f,.0011f,a.rust,24);
    // Flexible print carrier follows the inflated face. Lettering stays on
    // the relatively uncreased centre panel.
    k.plate({0,0,.02965f},{.084f,.058f,.00132f},.008f,a.petrol,.00039f);
    k.text({0,.009f,.03048f},"WATER",.013f,a.chalk,.155f,.142f);
    k.text({0,-.012f,.03048f},"250 ML",.0071f,a.chalk);
    k.pop();
}

void tie(Finish& a,float f) {
    auto& k=a.k;
    float t=f-789.f;
    V omega=norm({-.56f,1,.29f})*.010f;
    V velocity={-.00019f,.00031f,.00015f};
    k.push(tr(V{.081f,.114f,-2.687f}+t*velocity)*axisAngle(omega,len(omega)*t)*rz(-.359f),
           velocity,omega);
    int nylon=k.plain({.777f,.345f,.041f});
    // One continuous band runs CCW from the housing back into the channel.
    // Sample by distance from the pawl so the blocking flank stays seated.
    k.push(tr(0,-.064f,0));
    std::vector<V> path={{.004f,.009f,0}};
    auto run=[&](V b,V c,V d,int steps){
        V start=path.back();
        for(int i=1;i<=steps;++i)path.push_back(bezier(start,b,c,d,float(i)/steps));
    };
    run({.039f,.009f,0},{.056f,.025f,0},{.056f,.067f,0},32);
    run({.056f,.144f,0},{-.045f,.156f,0},{-.045f,.067f,0},56);
    run({-.045f,.024f,0},{-.04f,0,0},{-.018f,0,0},28);
    path.push_back({0,0,0});
    int origin=int(path.size())-1;
    path.push_back({.02f,0,0});
    run({.046f,0,0},{.088f,-.021f,0},{.106f,-.023f,0},25);
    std::vector<Section> band;
    std::vector<float> length;
    for(size_t i=0;i<path.size();++i) {
        band.push_back({path[i],.00131f,.005f,.52f});
        length.push_back(i?length.back()+len(path[i]-path[i-1]):0.f);
    }
    band.push_back({{.119f,-.024f,0},.00075f,.0013f,.72f});
    k.loft(band,nylon,16,Z);
    for(int i=-128;i<=32;++i) {
        float d=length[origin]+.00225f+i*.0038f;
        if(d<.011f||d>length.back()-.003f)continue;
        auto index=std::upper_bound(length.begin(),length.end(),d)-length.begin();
        V tangent=norm(path[index]-path[index-1]);
        V p=path[index-1]+tangent*(d-length[index-1]);
        k.push(T{tangent,cross(Z,tangent),Z,p});
        k.extrude({},{{-.001f,.00081f},{.00134f,.00081f},{.00134f,.00138f},
                     {-.00071f,.00269f},{-.001f,.00269f}},.0074f,a.caution,.000071f);
        k.pop();
    }
    // The open cheeks reveal the pawl spring, relief and feeding direction.
    for(int i:{-1,1})k.frame({0,.0018f,.0066f*i},{.023f,.014f,.0027f},
                                .0028f,.0025f,a.caution,.00031f);
    k.plate({0,-.0034f,0},{.023f,.0042f,.0135f},.0011f,nylon,.00032f);
    k.plate({0,.0076f,0},{.023f,.003f,.0135f},.0012f,nylon,.00033f);
    k.extrude({},{{-.0105f,.00673f},{-.0105f,.00391f},{.00021f,.00308f},
                  {.00038f,.00145f},{.00124f,.00145f},{.00124f,.00469f},
                  {-.0082f,.00555f},{-.0082f,.00673f}},.0069f,a.rust,.00009f);
    k.pop();
    k.pop();
}

// Hermite dolly knots specify forward velocity explicitly. The last pull
// ends before finger release and the operator coasts at the acquired speed.
float dolly(float f){
    struct Key {float f,z,dz;};
    constexpr Key stops[]={{600,1.389f,-.018f},{647,.43f,-.0219f},{700,-.641f,-.0194f},
                           {728,-1.171f,-.016f},{747,-1.36f,-.0041f},{760,-1.407f,-.0036f},
                           {795,-1.576f,-.0067f},{816,-1.769f,-.013f},{832,-1.977f,-.013f},
                           {902,-2.887f,-.013f}};
    int i=0;
    while(i<8&&f>stops[i+1].f)++i;
    auto a=stops[i],b=stops[i+1];
    float dt=b.f-a.f,t=(f-a.f)/dt;
    return mix(a.z,b.z,t*t*(3-2*t))+dt*t*(1-t)*((1-t)*a.dz-t*b.dz);
}

struct Head { V eye,target; float roll; };
Head helmet(float f){
    float t=(f-601)/30;
    float check=smoothstep(618,663,f)-smoothstep(676,708,f);
    float reach=smoothstep(693,752,f)-smoothstep(805,873,f);
    float pull=smoothstep(711,767,f)-smoothstep(812,856,f);
    float depart=smoothstep(819,888,f);
    float x=.018f-.036f*check+.418f*reach+.019f*std::sin(.95f*t)-.076f*depart;
    float y=.045f+.022f*std::sin(1.17f*t)-.035f*reach-.087f*depart;
    V eye{x,y,dolly(f)};
    V aim={-.064f*check+.426f*pull+.026f*std::sin(.85f*t)-.011f,
           -.026f-.04f*check-.116f*pull-.066f*depart+.018f*std::sin(1.43f*t),-1};
    float roll=-.052f+.102f*std::sin(.868f*t-.34f)+.054f*pull+.01f*std::sin(2.59f*t);
    return {eye,eye+norm(aim),roll};
}
struct HandPose { V centre,root; float close; };
HandPose graspAt(float f){
    V eye=helmet(f).eye;
    float rest=1-smoothstep(711,730,f);
    float away=smoothstep(832,848,f);
    // Approach through the open thumb saddle. The first phase of release
    // frees the fingertips before the palm travels back along the wrist.
    float lift=1-smoothstep(729,739,f)+smoothstep(824,833,f);
    V approach=eye+V{.316f,-.485f,-.138f};
    V centre=pullPoint+lift*(norm(.64f*X+Z)*.216f+X*.018f-Y*.088f)
                     +X*(.021f*lift/(.16f+lift));
    centre=mix(mix(centre,approach,rest),eye+V{.232f,-.382f,.184f},away);
    float close=smoothstep(739,747,f)-smoothstep(816,824,f);
    float retract=smoothstep(815,837,f);
    V root=eye+V{.489f-.157f*rest-.164f*away,-.352f-.173f*rest-.142f*away,.028f+.19f*rest+.268f*retract};
    return {centre,root,close};
}
void pullRail(Finish& a,float f){
    auto h=graspAt(f),next=graspAt(f+1);
    SuitMotion m;
    m.velocity=next.centre-h.centre;
    m.rootVelocity=next.root-h.root;
    m.curlDelta=next.close-h.close;
    suitGrip(a.k,true,h.root,h.centre,Y,railRadius,h.close,Z+.64f*X,m);
}

void trunk(Finish& a,float f){
    auto& k=a.k;
    // The manufactured parts are instanced by Kit. Each rib has its own
    // approach side, duty code and load-bearing handhold.
    entry(a,f);
    std::array<Kit::Assembly,2> packs;
    for(int variant=0;variant<2;++variant){
        k.begin();cargo(a,{},variant==1);packs[variant]=k.end();
    }
    for(int i=0;i<bays;++i){
        k.push(tr(0,0,-(i+.5f)*pitch));
        lockers(a,i);
        floorPlate(a,i);
        overhead(a,i);
        dayPort(a,i,f,&packs);
        k.pop();
        hoop(a,i+1);
    }
    farHatch(a);
    checklist(a,f);
    pen(a,f);
    drink(a,f);
    tie(a,f);
    pullRail(a,f);
}

void coldAir(Scene& s,float f){
    auto head=helmet(f),next=helmet(f+1);
    Camera& c=s.cam;
    c.eye=head.eye;c.target=head.target;c.roll=head.roll;
    c.velocity=next.eye-head.eye;c.targetVelocity=next.target-head.target;
    c.visor=.29f;c.fov=75;c.aperture=.00104f;
    c.focus=1.56f-.973f*smoothstep(631,681,f)
                  +.495f*smoothstep(690,716,f)-.626f*smoothstep(722,774,f)
                  +1.78f*smoothstep(790,845,f);
    c.shutter=.465f;c.exposure=1.81f;
    s.sunDir=norm(sunSlope);s.sun={4.46f,4.19f,3.842f};
    s.background={1.37f,1.78f,2.31f};
    s.ambient={.027f,.037f,.054f};
    s.fog=.0108f;s.fogDistance=9;s.fogColor={.037f,.045f,.058f};
    // Reflected light from the pressure suit near the operator.
    s.light(c.eye+V{-.121f,.165f,.081f},{1.29f,1.51f,1.71f},X*.193f,Y*.122f);
}

} // namespace

void passage(Scene& s,int frame){
    coldAir(s,float(frame));
    Kit k(s);
    Finish a{k};
    trunk(a,float(frame));
}

} // namespace lantern
