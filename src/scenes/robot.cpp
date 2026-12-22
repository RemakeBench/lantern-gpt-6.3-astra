#include "robot.h"
#include <algorithm>
#include <cmath>

namespace lantern {
namespace {

constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};

struct Finishes {
    int bone,gold,rail,petrol,dark,seal,tread,nickel,steel,copper,brass,red,ink,white,blue,hose;
    explicit Finishes(Kit& k):
        bone(k.paint({.73f,.691f,.59f},.364f,.38f,.14f)),
        gold(k.paint({.956f,.494f,.022f},.39f,.42f,.18f)),
        rail(k.paint({.82f,.353f,.019f},.44f,.67f,.65f)),
        petrol(k.paint({.023f,.122f,.144f},.38f,.35f,.19f)),
        dark(k.paint({.048f,.066f,.073f},.38f,.36f)),
        seal(k.rubber({.009f,.013f,.016f})),
        tread(k.rubber({.033f,.038f,.041f},.63f,.82f)),
        nickel(k.metal({.482f,.494f,.489f},.28f,.34f)),
        steel(k.metal({.14f,.169f,.176f},.39f,.29f)),
        copper(k.metal({.54f,.205f,.072f},.37f,.47f)),
        brass(k.metal({.587f,.383f,.151f},.28f,.23f)),
        red(k.paint({.89f,.089f,.009f},.4f,.25f,.5f)),
        ink(k.plain({.012f,.023f,.028f})),white(k.plain({.79f,.76f,.68f})),
        blue(k.rubber({.025f,.225f,.25f},.45f,.3f)),
        hose(k.rubber({.02f,.027f,.029f},.47f,.4f)) {}
};

// Clustered damage at gloved grips and the corners that hit the rack runners.
// Split the primer around the deeper score rather than repeating a stamp.
void score(Kit& k,V p,float span,float angle,unsigned seed){
    KitRng r(seed);
    int primer=k.plain({.14f,.073f,.039f}), metal=k.metal({.39f,.378f,.35f},.4f,.5f);
    k.push(tr(p)*rz(angle));
    for(int i=0;i<6;++i){
        float l=span*(i?r.range(.05f,.36f):.7f),h=r.range(.0008f,.0025f);
        V a{i?span*r.range(-.45f,.45f):0,i?r.range(-.009f,.009f):0,.00004f};
        k.push(tr(a)*rz(r.range(-.13f,.13f)));
        k.extrude({},{{-.56f*l,0},{-.18f*l,-.55f*h},{.32f*l,-.27f*h},{.55f*l,.12f*h},
                      {.08f*l,.32f*h},{-.1f*l,.57f*h}},.00012f,primer);
        if(!i||r.chance(.55f))k.extrude({0,0,.00011f},{{-.34f*l,0},{-.1f*l,-.3f*h},
                                                    {.3f*l,0},{-.11f*l,.28f*h}},.0001f,metal);
        k.pop();
    }
    k.pop();
}

void circleBolts(Kit& k,float radius,float z,float r,int count,int finish,float phase=0){
    for(int j=0;j<count;++j){
        float a=tau*j/count+phase;
        k.bolt({radius*cosf(a),radius*sinf(a),z},Z,r,finish);
    }
}

// Positive belt distance advances the upper run toward +Z. The tread tangent
// is local +Z, the outward normal is +Y and the hinge axis is +X throughout.
constexpr float bend=.11f,halfRun=.181f,axleY=.123f;
constexpr float perimeter=4*halfRun+tau*bend;
constexpr int shoeCount=34;
T shoePose(float d,float& curvature){
    d-=floorf(d/perimeter)*perimeter;
    curvature=0;
    if(d<2*halfRun)return tr(0,bend,d-halfRun);
    d-=2*halfRun;
    if(d<pi*bend){curvature=1/bend;return tr(0,0,halfRun)*rx(d/bend)*tr(0,bend,0);}
    d-=pi*bend;
    if(d<2*halfRun)return tr(0,-bend,halfRun-d)*rx(pi);
    d-=2*halfRun;
    curvature=1/bend;
    return tr(0,0,-halfRun)*rx(pi+d/bend)*tr(0,bend,0);
}

void wheel(Kit& k,const Finishes& m,float side,V p,float radius,float distance,float speed,bool drive){
    // Form the wheel in the transverse plane. Its outer cap is removable.
    float angle=distance/radius;
    k.push(tr(p)*rx(angle)*ry(side*pi/2),{},X*(speed/radius));
    bool small=radius<.08f;
    float w=small?.031f:.042f;
    k.ring({},Z,radius,.84f*radius,2*w,m.tread,small?28:48,.002f);
    k.ring({},Z,.85f*radius,.739f*radius,2*w+.002f,m.steel,36,.0018f);
    k.ring(Z*(w-.003f),Z,.818f*radius,.747f*radius,.009f,drive?m.rail:m.nickel,36);
    k.rod(-Z*.027f,Z*.022f,.376f*radius,m.steel,32);
    int spokes=small?4:7;
    for(int i=0;i<spokes;++i) {
        k.push(rz(tau*i/spokes));
        k.box({0,radius*.524f,.008f},{radius*.19f,radius*.478f,.026f},m.dark,.003f,1);
        if(!small)k.box({0,radius*.524f,.021f},{.006f,.047f,.005f},m.steel,.001f,1);
        k.pop();
    }
    k.cone(Z*.020f,Z*(w+.003f),.44f*radius,.38f*radius,drive?m.gold:m.bone,32,.002f);
    k.ring(Z*(w+.005f),Z,radius*.253f,radius*.183f,.006f,m.steel,32);
    k.rod(Z*(w+.003f),Z*(w+.010f),radius*.175f,m.nickel,8);
    if(!small)circleBolts(k,.031f,w+.003f,.0042f,6,m.steel);
    k.box({0,radius*.785f,w+.0021f},{radius*.19f,radius*.045f,.001f},drive?m.white:m.red,.0003f,1);
    k.pop();
}

void crawler(Kit& k,const Finishes& m,float side,float distance,float speed){
    k.push(tr(side*.215f,axleY,0));
    // Load path through stationary axle ends, dogbone bogies and inside rail.
    V out=X*side;
    k.push(face(-out*.064f,out));
    k.plate({}, {.446f,.111f,.018f},.054f,m.dark,.004f);
    k.plate({0,0,.011f},{.351f,.059f,.009f},.025f,m.steel);
    k.pop();
    for(float sign:{-1.f,1.f}){
        V axis{0,0,sign*halfRun}, lower{0,-.056f,.0445f*sign};
        k.rod(axis-.12f*out,axis,.043f,m.steel,28);
        k.rod(lower-.056f*out,lower,.014f,m.nickel,16);
        k.beam(V{0,.011f,sign*.067f}-out*.045f,lower-out*.045f,.013f,.023f,m.gold,.002f,out);
        wheel(k,m,side,axis,.099f,distance,speed,sign<0);
        wheel(k,m,side,lower,.043f,distance,speed,false);
    }
    V upper{0,.059f,0};
    k.rod(upper-out*.067f,upper,.017f,m.steel,16);
    wheel(k,m,side,upper,.04f,distance,speed,false);
    k.push(face({},out));
    k.frame({},{4*.5f*halfRun+.214f,.214f,.109f},.107f,.008f,m.seal,.001f,14);
    k.pop();
    k.begin();
    // Backing shoe, retaining pin and split, self-cleaning rubber pads.
    k.box({}, {.117f,.008f,.037f},m.steel,.0016f,1);
    k.rod({-.061f,0,.012f},{.061f,0,.012f},.0048f,m.nickel,10,.0006f);
    k.rod(out*.061f+Z*.012f,out*.062f+Z*.012f,.0028f,m.seal,6);
    for(float j:{-1.f,1.f}){
        k.push(tr(.033f*j,.0081f,0)*ry(.212f*j));
        k.box({}, {.045f,.0098f,.022f},m.tread,.0022f,2);
        k.pop();
    }
    k.box({0,.0074f,.001f},{.018f,.0109f,.026f},m.steel,.0017f,1);
    auto shoe=k.end();
    for(int i=0;i<shoeCount;++i){
        float curvature=0;
        T pose=shoePose(perimeter*i/shoeCount+distance,curvature);
        // Let the backing flex over the stiff cleat as its leading corner
        // hits the deck at the ends of the contact patch.
        float lift=-axleY-pose.p.y-.013f*pose.y.y+.016f*std::abs(pose.z.y);
        pose.p.y+=std::max(0.f,lift);
        k.push(pose,pose.z*speed,X*(curvature*speed));
        k.stamp(shoe);
        if(i==0||i==1||i==19)k.box(out*.0587f, {.001f,.005f,.016f},i==19?m.white:m.gold,.0004f,1);
        k.pop();
    }
    k.pop();
}

void handle(Kit& k,const Finishes& m,V center,float span,float lift,float r){
    k.push(tr(center));
    for(float a:{-1.f,1.f}){
        V p=X*(span*.5f*a);
        k.plate(p+Z*(r*.27f),{r*3.5f,r*5.4f,r*.71f},r*.92f,m.steel);
        k.ring(p+Z*r,Z,1.28f*r,.88f*r,1.1f*r,m.nickel,20);
        for(float b:{-1.f,1.f})k.bolt(p+V{0,b*r*1.86f,r*.625f},Z,.49f*r,m.nickel);
    }
    float u=.5f*span;
    k.pipe({{-u,0,0},{-u,0,lift},{u,0,lift},{u,0,0}},r,m.rail,16,r*2.2f);
    k.rod({-u*.61f,0,lift},{u*.61f,0,lift},r*1.16f,m.tread,20);
    for(float sign:{-1.f,1.f})k.ring({sign*u*.601f,0,lift},X,1.22f*r,.9f*r,.53f*r,m.steel,20);
    k.pop();
}

void reservoir(Kit& k,const Finishes& m){
    k.push(face({-.021f,.424f,-.164f},-Z));
    k.plate({0,-.004f,.012f},{.312f,.218f,.042f},.034f,m.steel,.006f);
    k.plate({0,.004f,.034f},{.263f,.184f,.044f},.028f,m.seal,.01f);
    // Horizontal accumulator, guarded domes and steel saddle straps.
    k.push(tr(0,0,.083f));
    k.lathe({},X,{{0,-.161f},{.04f,-.161f},{.059f,-.156f},{.071f,-.144f},
                {.075f,-.128f},{.075f,.128f},{.071f,.144f},{.059f,.156f},
                {.04f,.161f},{0,.161f}},m.bone,44,false);
    for(float j:{-1.f,1.f}){
        k.ring(X*(j*.126f),X,.076f,.072f,.009f,m.gold,40);
        k.ring(X*(j*.089f),X,.078f,.074f,.022f,m.tread,40);
        k.ring(X*(j*.089f),X,.080f,.077f,.017f,m.nickel,40);
        k.box({.089f*j,-.002f,.081f},{.029f,.032f,.009f},m.dark,.003f);
        k.bolt({.089f*j,-.002f,.0855f},Z,.007f,m.nickel);
        k.rod(X*(.157f*j),X*(.173f*j),.023f,m.steel,24);
        k.rod(X*(.171f*j),X*(.18f*j),.017f,m.brass,6);
    }
    k.sign({-.016f,0,.074f},.103f,.036f,"WATER  4 L",m.petrol,m.white);
    // Filler neck with gasket, stop, grip wings and knurled lid.
    k.push(face({.032f,.068f,0},Y));
    k.rod({},Z*.016f,.034f,m.steel,36);
    k.ring(Z*.015f,Z,.0345f,.026f,.006f,m.seal,36);
    k.rod(Z*.018f,Z*.035f,.036f,m.gold,36,.002f);
    for(int i=0;i<14;i++){
        k.push(rz(i*tau/14));
        k.box({.036f,0,.027f},{.004f,.007f,.013f},m.rail,.001f,1);
        k.pop();
    }
    k.plate(Z*.039f,{.062f,.012f,.013f},.005f,m.rail,.0016f);
    k.pop();
    // Shield the liquid sight tube against impacts with the racks.
    V a{.053f,-.05f,.072f},b{.053f,.05f,.072f};
    k.rod(a,b,.0063f,k.glass({.85f,.95f,.989f}),24);
    k.rod(a,a+.59f*(b-a),.0045f,m.blue,20);
    k.rod({.066f,-.05f,.074f},{.066f,.05f,.074f},.003f,m.steel,16);
    for(V p:{a,b}){
        k.box(p+V{.005f,0,-.008f},{.028f,.017f,.037f},m.dark,.004f);
        k.bolt(p+V{.004f,0,.0105f},Z,.0046f,m.nickel);
    }
    for(int i=0;i<5;++i){
        float y=.017f*(i-2);
        k.box({.066f,y,.077f},{.007f,.0018f,.0012f},m.white);
    }
    k.pop();
    k.pop();
    // Drain towards the pump on the shoulder side. The ferrules bury the ends.
    k.cable({{.155f,.424f,-.247f},{.205f,.424f,-.247f},{.205f,.369f,-.212f},
             {.205f,.369f,-.108f},{.207f,.4f,-.097f}},.009f,m.blue,m.brass,.081f,.018f);
}

void body(Kit& k,const Finishes& m){
    k.box({0,.169f,0},{.308f,.123f,.425f},m.dark,.024f,4);
    k.box({0,.226f,0},{.279f,.114f,.45f},m.steel,.019f);
    // Mufflers and lower hitch at the front of the traction cradle.
    k.vent({0,.205f,.225f},.175f,.043f,4,m.steel);
    for(float sign:{-1.f,1.f}){
        k.box({.047f*sign,.146f,.216f},{.025f,.045f,.067f},m.steel,.006f);
        k.bolt({.06f*sign,.146f,.235f},sign*X,.009f,m.nickel);
    }
    k.pipe({{-.047f,.146f,.237f},{-.047f,.146f,.293f},{.047f,.146f,.293f},
            {.047f,.146f,.237f}},.009f,m.rail,14,.023f);
    // Wide tray, elastomer engine mounts and separate, rolled fender ends.
    k.push(face({0,.272f,0},Y));
    k.plate({},{.421f,.504f,.041f},.039f,m.dark,.006f);
    for(float sign:{-1.f,1.f}){
        k.push(tr(sign*.214f,0,0));
        k.plate({0,0,-.008f},{.146f,.509f,.019f},.03f,m.gold,.004f);
        k.plate({0,0,.002f},{.118f,.473f,.010f},.022f,m.bone,.002f);
        k.screws({0,0,.007f},.093f,.44f,.006f);
        for(float end:{-1.f,1.f}){
            k.push(tr(0,.181f*end,.007f));
            k.hazard({0,0,.0003f},.090f,.029f,m.rail,m.ink,.024f);
            k.pop();
        }
        k.pop();
    }
    k.pop();
    for(float i:{-1.f,1.f})for(float j:{-1.f,1.f}){
        V p{.14f*i,.289f,.139f*j};
        k.rod(p,p+Y*.022f,.032f,m.seal,20);
        k.ring(p+Y*.013f,Y,.0325f,.029f,.004f,m.nickel,20);
    }
    // Split castings. The yellow pump drawer pulls out at the front.
    k.push(face({0,0,0},Y));
    k.plate({0,-.018f,.328f},{.415f,.399f,.052f},.062f,m.bone,.008f,9);
    k.plate({0,-.018f,.398f},{.403f,.385f,.145f},.058f,m.gold,.015f,9);
    k.plate({0,-.018f,.465f},{.41f,.390f,.013f},.061f,m.seal,.003f,9);
    k.plate({0,-.018f,.497f},{.414f,.396f,.054f},.058f,m.bone,.009f,9);
    k.screws({0,-.018f,.524f},.32f,.313f,.007f);
    k.vent({-.049f,.107f,.524f},.177f,.054f,5,m.dark);
    k.pop();
    k.plate({0,.406f,.212f},{.304f,.132f,.035f},.028f,m.seal,.004f);
    k.plate({0,.406f,.231f},{.297f,.128f,.017f},.026f,m.gold,.003f);
    k.screws({0,.406f,.2395f},.265f,.096f,.0065f,m.steel);
    k.text({-.049f,.411f,.2397f},"G-03",.052f,m.ink,.17f,.121f,.956f,0,.009f,true);
    k.text({-.047f,.368f,.2397f},"HORTICULTURE",.0115f,m.ink,.27f,.124f);
    k.vent({.083f,.396f,.2396f},.081f,.063f,5,m.dark);
    k.plate({.083f,.442f,.242f},{.069f,.016f,.009f},.006f,m.dark);
    for(int i=0;i<3;++i){
        k.plate({.063f+.02f*i,.442f,.247f},{.013f,.007f,.0035f},.002f,
                i==2?k.glow({.39f,2.4f,1.06f}):m.seal);
    }
    score(k,{-.099f,.451f,.2395f},.04f,.06f,679);
    // Rubber front corner buffers and a polished hand rail.
    for(float sign:{-1.f,1.f}){
        k.push(tr(sign*.166f,.393f,.188f)*ry(sign*.56f));
        k.plate({},{.044f,.148f,.039f},.018f,m.dark,.006f);
        for(int i=-1;i<=1;++i)k.plate({0,.021f*i,.021f},{.044f,.012f,.012f},.005f,m.tread,.003f);
        for(float j:{-1.f,1.f})k.bolt({0,j*.054f,.0195f},Z,.005f,m.steel);
        k.pop();
    }
    handle(k,m,{0,.312f,.214f},.212f,.052f,.009f);
    k.push(face({-.2015f,.407f,.019f},-X));
    k.plate({0,0,.003f},{.250f,.141f,.019f},.021f,m.dark,.004f);
    k.plate({0,0,.014f},{.241f,.137f,.011f},.018f,m.bone,.002f);
    k.screws({0,0,.0195f},.215f,.113f,.0055f);
    k.vent({-.029f,0,.0195f},.125f,.088f,7,m.steel);
    k.sign({.068f,.027f,.0195f},.072f,.024f,"FILTER",m.petrol,m.white,false);
    k.rod({.067f,-.017f,.019f},{.067f,-.017f,.033f},.022f,m.steel,24);
    k.box({.067f,-.017f,.035f},{.034f,.008f,.01f},m.rail,.002f);
    for(float sign:{-1.f,1.f})k.rod({sign*.056f-.02f,-.066f,.02f},{sign*.056f+.02f,-.066f,.02f},.007f,m.nickel);
    handle(k,m,{0,.089f,.0055f},.196f,.051f,.008f);
    score(k,{.069f,-.047f,.0195f},.046f,-.18f,451);
    k.pop();
    reservoir(k,m);
}

void optic(Kit& k,const Finishes& m,float power) {
    // Setback luminous ceramic in a stepped, spun reflector, under a meniscus.
    k.rod(-Z*.007f,Z*.006f,.068f,m.seal,64);
    k.ring(Z*.011f,Z,.066f,.052f,.019f,m.steel,64,.002f);
    k.ring(Z*.018f,Z,.062f,.054f,.019f,m.dark,64,.0018f);
    k.ring(Z*.027f,Z,.061f,.051f,.004f,m.nickel,64,.0009f);
    k.ring(Z*.0286f,Z,.055f,.051f,.003f,m.seal,64);
    k.lathe({},Z,{{.025f,.005f},{.053f,.005f},{.053f,.022f},
                     {.048f,.022f},{.041f,.017f},{.031f,.013f},{.025f,.012f}},
            k.metal({.78f,.784f,.748f},.204f,.05f),56);
    V warm{1.f,.896f,.667f};
    k.rod(Z*.005f,Z*.011f,.026f,k.glow(warm*(power*9.5f),{.61f,.54f,.413f}),44);
    k.ring(Z*.011f,Z,.027f,.0245f,.005f,m.brass,56);
    k.ring(Z*.0205f,Z,.046f,.0436f,.0025f,k.glow(warm*(power*2.7f)),64);
    k.torus(Z*.016f,Z,.036f,.0013f,m.nickel,48,8);
    // The inner face of the glass has the same sag as the outer one.
    k.lathe({},Z,{{0,.027f},{.018f,.0264f},{.037f,.024f},{.048f,.0222f},
                     {.052f,.0222f},{.052f,.025f},{.048f,.025f},{.037f,.0272f},
                     {.018f,.0294f},{0,.0301f}},k.glass({.951f,.987f,1.f},1.51f,.032f),64,false);
    for(int i=0;i<24;i++){
        k.push(rz(i*tau/24));
        k.box({0,.062f,.022f},{.006f,.0022f,.0065f},m.steel,.0007f,1);
        k.pop();
    }
    circleBolts(k,.058f,.029f,.0023f,4,m.steel,pi*.25f);
    V p=k.world(Z*.035f),d=k.dir(Z);
    k.s.spot(p,warm*(power*.072f),d,24,9);
    k.s.beam(p,p+d*.93f,warm*(power*.028f),.044f,.308f,.19f);
}

void binocular(Kit& k,const Finishes& m,float power){
    // Gasketed camera bar and forward lip. Its overhanging curved canopy is
    // propped from the side plates, with a shadow gap over both lens barrels.
    k.plate({0,0,-.037f},{.383f,.176f,.142f},.055f,m.gold,.012f,10);
    k.plate({0,0,.032f},{.391f,.185f,.012f},.056f,m.seal,.002f,10);
    k.plate({0,0,.069f},{.399f,.191f,.065f},.063f,m.bone,.008f,12);
    k.plate({0,-.004f,.103f},{.356f,.161f,.014f},.072f,m.seal,.003f,12);
    k.plate({0,-.004f,.11f},{.35f,.154f,.012f},.073f,m.petrol,.003f,12);
    for(float j:{-1.f,1.f}){
        k.push(tr(.095f*j,-.004f,.116f));
        optic(k,m,power);
        k.pop();
        for(float y:{-1.f,1.f})k.bolt({.161f*j,.049f*y,.1015f},Z,.0051f,m.steel);
        k.push(face({.1915f*j,-.009f,-.021f},X*j));
        k.plate({0,0,.0015f},{.098f,.101f,.013f},.032f,m.bone,.003f);
        k.ring({0,0,.01f},Z,.035f,.023f,.013f,m.dark,36);
        k.rod({0,0,.008f},Z*.018f,.022f,m.steel,32);
        k.bolt(Z*.018f,Z,.011f,m.nickel);
        circleBolts(k,.042f,.008f,.0045f,4,m.steel,pi*.25f);
        k.pop();
    }
    // The lidar is a single dark optic on a narrow vertical bridge.
    k.plate({0,-.004f,.118f},{.046f,.132f,.011f},.018f,m.dark,.002f);
    for(float j:{-1.f,1.f})k.bolt({0,.052f*j-.004f,.1235f},Z,.0038f,m.nickel);
    k.ring({0,-.004f,.127f},Z,.019f,.013f,.012f,m.steel,36);
    k.rod({0,-.004f,.123f},{0,-.004f,.127f},.013f,m.seal,32);
    k.ellipsoid({0,-.004f,.129f},{.013f,.013f,.004f},k.glass({.437f,.75f,.795f}),32);
    k.plate({0,.033f,.125f},{.017f,.005f,.003f},.002f,k.glow({.12f,1.1f,.71f}));
    // Pressed hood with a turned-up back edge and low side flanges.
    k.extrude({0,0,.046f},
        {{-.201f,.06f},{-.19f,.081f},{-.161f,.098f},{-.14f,.098f},
         {-.134f,.095f},{.134f,.095f},{.14f,.098f},{.161f,.098f},{.19f,.081f},
         {.201f,.06f},{.209f,.064f},{.196f,.09f},{.166f,.11f},{.126f,.11f},
         {.12f,.107f},{-.12f,.107f},{-.126f,.11f},{-.166f,.11f},{-.196f,.09f},
         {-.209f,.064f}},.223f,m.gold,.0014f);
    k.push(face({0,.107f,.037f},Y));
    k.plate({0,0,.003f},{.223f,.159f,.008f},.018f,m.seal,.001f);
    k.plate({0,0,.008f},{.218f,.154f,.008f},.017f,m.bone,.0015f);
    k.screws({0,0,.012f},.193f,.126f,.005f,m.steel);
    k.vent({0,.023f,.012f},.159f,.064f,6,m.steel);
    k.text({0,-.038f,.0122f},"OPTICS  /  03",.016f,m.ink,.23f,.13f,.91f);
    score(k,{.084f,-.05f,.012f},.024f,.22f,2124);
    k.pop();
    for(float j:{-1.f,1.f})for(float z:{-.032f,.089f}){
        k.rod({.144f*j,.084f,z},{.144f*j,.1f,z},.010f,m.steel,16);
        k.bolt({.144f*j,.11f,z},Y,.006f,m.steel);
    }
    score(k,{-.092f,.101f,.1575f},.039f,0,94);
    k.push(face({0,0,-.108f},-Z));
    k.plate({0,0,.002f},{.288f,.121f,.018f},.029f,m.seal,.003f);
    k.plate({0,0,.013f},{.282f,.116f,.012f},.027f,m.bone,.002f);
    k.screws({0,0,.019f},.249f,.087f,.005f,m.steel);
    k.text({.038f,.013f,.0192f},"G-03",.051f,m.ink,.16f,.14f,.94f,0,.012f,true);
    k.vent({-.071f,.002f,.019f},.071f,.074f,6,m.dark);
    k.plate({.043f,-.034f,.021f},{.114f,.014f,.007f},.004f,m.dark);
    k.plate({.043f,-.034f,.025f},{.096f,.005f,.003f},.002f,k.glow({1.82f,.49f,.061f}));
    k.pop();
}

// All transforms at the two ends of a shutter sample are in parent space.
void animated(Kit& k,T now,T next){
    V spin=.5f*(cross(now.x,next.x)+cross(now.y,next.y)+cross(now.z,next.z));
    k.push(now,next.p-now.p,spin);
}

struct Look { float yaw,elevation,cant; };
Look gaze(float f,V viewer,V work,bool garden){
    auto angles=[](V p){
        V v=p-robotHead;
        return Look{std::clamp(atan2f(v.x,v.z),-2.22f,2.22f),
                    std::clamp(atan2f(v.y,sqrtf(v.x*v.x+v.z*v.z)),-.37f,.69f),0};
    };
    Look eyes=angles(viewer),detail=angles(work);
    if(garden){
        // Slew, acquire, level to read the visor, release. Keep the tracks still.
        float face=smoothstep(1424,1448,f)*(1-smoothstep(1482,1503,f));
        float lift=smoothstep(1429,1451,f)*(1-smoothstep(1483,1500,f));
        float cock=smoothstep(1442,1458,f)*(1-smoothstep(1476,1495,f));
        float drift=.034f*sinf((f-1500)*.079f);
        return {mix(detail.yaw+drift,eyes.yaw,face)-.029f*sinf(pi*face),
                mix(detail.elevation-.045f,eyes.elevation,lift)+.026f*sinf(pi*lift),
                -.119f*cock+.008f*sinf(.094f*f)};
    }
    float see=smoothstep(1710,1764,f),sky=smoothstep(1792,1839,f);
    float tip=smoothstep(1756,1781,f)*(1-smoothstep(1797,1824,f));
    return {mix(eyes.yaw*see,detail.yaw,sky)+.025f*sinf(.059f*f),
            mix(mix(.028f,eyes.elevation,see),detail.elevation,sky)+.028f*sinf(.086f*f),
            -.067f*tip+.012f*sinf(f*.063f)};
}

void head(Kit& k,const Finishes& m,Look now,Look next,float power){
    constexpr float h=.127f;
    V pivot=robotHead-h*Y;
    k.push(tr(pivot));
    k.rod(-Y*.15f,-Y*.126f,.099f,m.dark,48);
    k.ring(-Y*.142f,Y,.112f,.088f,.014f,m.steel,48,.002f);
    k.push(face(-Y*.135f,Y));
    circleBolts(k,.104f,0,.0055f,10,m.nickel,.15f);
    k.pop();
    k.ring(-Y*.123f,Y,.091f,.073f,.009f,m.nickel,48);
    animated(k,ry(now.yaw),ry(next.yaw));
    k.rod(-Y*.12f,-Y*.098f,.084f,m.gold,48);
    k.cone(-Y*.1f,-Y*.023f,.069f,.045f,m.steel,36);
    for(int i=0;i<6;i++) {
        float r=.066f-i*.0025f;
        k.torus(Y*(-.097f+.009f*i),Y,r,.006f,m.hose,36,8);
    }
    k.ring(-Y*.04f,Y,.067f,.047f,.012f,m.petrol,36);
    k.sphere({},.054f,m.nickel,36);
    auto gimbal=[](Look l){return rx(-l.elevation)*rz(l.cant);};
    for(float j:{-1.f,1.f}){
        V a{.061f*j,-.111f,-.048f}, b=gimbal(now)*V{.087f*j,.041f,-.043f};
        k.rod(a-Y*.008f,a+Y*.015f,.011f,m.nickel,16);
        k.hose(a+Y*.01f,a+V{.03f*j,.074f,-.059f},b+V{.019f*j,-.052f,-.04f},b,
               .008f,j>0?m.copper:m.hose,20,12);
    }
    animated(k,gimbal(now),gimbal(next));
    k.rod(-Y*.015f,Y*.062f,.043f,m.steel,28);
    k.ring(Y*.018f,Y,.057f,.042f,.024f,m.dark,36);
    k.plate({0,.044f,-.016f},{.211f,.028f,.102f},.012f,m.steel,.004f);
    for(float j:{-1.f,1.f})k.rod({j*.087f,.018f,-.043f},{j*.087f,.04f,-.043f},.013f,m.brass,8);
    k.push(tr(0,h,0));
    binocular(k,m,power);
    k.pop();
    k.pop();
    k.pop();
    k.pop();
}

constexpr float upper=.355f,fore=.323f,jet=.133f;
constexpr V shoulder{.279f,.441f,-.019f};
struct Arm {
    T base,link[2],wrist;
    V target;
    T nozzle() const {return base*wrist*tr(jet,0,0);}
};

Arm solve(float f,V rack,bool garden){
    Arm a{};
    float yaw=pi*.5f,first=rad(54),second=rad(169),spray=rad(-139);
    if(garden) {
        // A measured sweep across the spray rail. Keep the head clear by
        // selecting the outward elbow solution of the two-circle problem.
        float reach=smoothstep(1480,1508,f);
        float across=smoothstep(1497,1558,f);
        V target=rack+V{0,.024f+.026f*sinf(pi*across),mix(.061f,-.064f,across)};
        V d=target-shoulder;
        yaw=-atan2f(d.z,d.x);
        float x=sqrtf(d.x*d.x+d.z*d.z);
        float lift=mix(.478f,.561f,reach)+.012f*sinf(.104f*(f-1510));
        float out=.303f-.056f*reach+.033f*(x-.58f);
        float bend=acosf(std::clamp((out*out+lift*lift-upper*upper-fore*fore)/(2*upper*fore),-.998f,.998f));
        first=atan2f(lift,out)-atan2f(fore*sinf(bend),upper+fore*cosf(bend));
        second=first+bend;
        spray=atan2f(d.y-lift,x-out)+.13f*(1-reach);
        a.target=target;
    }
    a.base=tr(shoulder)*ry(yaw);
    a.link[0]=rz(first);
    a.link[1]=tr(a.link[0]*V{upper,0,0})*rz(second);
    a.wrist=tr(a.link[1]*V{fore,0,0})*rz(spray);
    return a;
}

void pivotDrive(Kit& k,const Finishes& m,float r){
    // The two link eyes sandwich a thrust bearing on a common transverse pin.
    k.rod(-Z*.046f,Z*.046f,r,m.dark,36,.003f);
    for(float j:{-1.f,1.f}){
        k.push(ry(j<0?pi:0));
        k.ring(Z*.04f,Z,r*1.04f,r*.77f,.01f,m.nickel,36);
        k.cone(Z*.045f,Z*.052f,r*.946f,r*.812f,m.gold,36);
        k.ring(Z*.053f,Z,r*.596f,r*.37f,.006f,m.steel,28);
        k.bolt(Z*.052f,Z,.287f*r,m.nickel);
        circleBolts(k,.69f*r,.052f,.088f*r,5,m.steel);
        k.pop();
    }
}

void linkSpar(Kit& k,const Finishes& m,float length,int outer){
    float d=length;
    k.extrude({},{{.013f,-.03f},{.058f,-.04f},{d-.063f,-.029f},{d-.017f,-.028f},
                  {d-.017f,.028f},{d-.062f,.031f},{.062f,.041f},{.013f,.03f}},
              .05f,m.dark,.003f);
    float h=d*.5f;
    for(float j:{-1.f,1.f}){
        k.push(tr(h,0,.023f*j)*ry(j<0?pi:0));
        k.plate({0,0,.003f},{d-.084f,.061f,.015f},.02f,outer,.003f);
        k.frame({0,0,.011f},{d-.113f,.034f,.005f},.015f,.005f,m.steel,.0012f);
        k.plate({0,0,.011f},{d-.12f,.026f,.003f},.011f,m.petrol);
        k.text({0,0,.0127f},outer==m.bone?"WATER":"03",.013f,m.white,.27f,.12f);
        for(float q:{-1.f,1.f}) k.bolt({q*(h-.051f),0,.0105f},Z,.0051f,m.steel);
        k.pop();
    }
    for(float j:{-1.f,1.f}){
        k.rod({.039f,.032f*j,0},{d-.034f,.028f*j,0},.0085f,m.nickel,16);
    }
}

void jetValve(Kit& k,const Finishes& m){
    // Wrist local +X goes right through the bore. The jet face is 133 mm from
    // the trunnion, leaving room for the unions and the pressure reducer.
    k.rod(X*.017f,X*.069f,.024f,m.steel,28);
    k.rod(X*.04f,X*.062f,.028f,m.petrol,8);
    k.rod(X*.062f,X*.078f,.026f,m.nickel,26);
    k.cone(X*.078f,X*.102f,.024f,.032f,m.gold,36);
    k.ring(X*.103f,X,.034f,.019f,.011f,m.dark,36);
    k.rod(X*.100f,X*.111f,.027f,m.brass,30);
    k.cone(X*.11f,X*.124f,.026f,.012f,m.brass,32);
    k.ring(X*.128f,X,.013f,.0041f,.010f,m.nickel,28);
    k.rod(X*.124f,X*.127f,.0041f,m.seal,24);
    k.push(face(X*.104f,X));
    for(int i=0;i<16;i++){
        k.push(rz(tau*i/16));
        k.box({0,.034f,0},{.005f,.003f,.009f},m.steel,.001f,1);
        k.pop();
    }
    k.pop();
    k.box({.052f,.029f,0},{.035f,.028f,.036f},m.dark,.005f);
    k.box({.052f,.043f,0},{.023f,.009f,.021f},m.red,.002f);
    k.bolt({.052f,.029f,.018f},Z,.006f,m.nickel);
}

void flexLines(Kit& k,const Finishes& m,const Arm& a){
    // Hose and solenoid wire clipped in parallel along the outboard edge.
    // The belly of the loop follows the bisector through the flexing elbow.
    T u=a.link[0],v=a.link[1];
    for(int i=0;i<2;++i){
        float y=-.057f,z=i?-.014f:.009f,r=i?.0045f:.008f;
        int jacket=i?m.hose:m.blue;
        V p=u*V{.078f,y,z},q=u*V{upper-.063f,y,z};
        V t=v*V{.067f,y,z},end=v*V{fore-.071f,y,z};
        V b=v.p-norm(u.y+v.y)*.081f+Z*z;
        V mid=norm(u.x+v.x);
        V takeoff=V{0,-.069f,z};
        k.hose(takeoff,takeoff+X*.053f,p-u.x*.036f,p,r,jacket,12);
        k.rod(p,q,r,jacket,14);
        k.hose(q,q+u.x*.06f,b-mid*.056f,b,r,jacket,12);
        k.hose(b,b+mid*.056f,t-v.x*.060f,t,r,jacket,12);
        k.rod(t,end,r,jacket,14);
        // This coupling sits on the stationary wrist journal. The fluid goes
        // through a concentric rotary union to reach the moving nozzle.
        V in=v*V{fore-.012f,-.026f,z};
        k.hose(end,end+v.x*.032f,in-v.y*.024f,in,r,jacket,14);
        k.rod(in-v.y*.016f,in,r*1.36f,m.brass,12);
    }
    for(int i=0;i<2;++i){
        k.push(a.link[i]);
        for(float d:{.091f,(i?fore:upper)-.09f}){
            k.box({d,-.04f,0},{.012f,.021f,.042f},m.steel,.002f);
            for(int j=0;j<2;++j){
                float z=j?-.014f:.009f,r=j?.0045f:.008f;
                k.ring({d,-.057f,z},X,r+.002f,r*.978f,.014f,m.nickel,16);
            }
            k.bolt({d,-.040f,.021f},Z,.0045f,m.nickel);
        }
        k.pop();
    }
}

void wateringArm(Kit& k,const Finishes& m,const Arm& now,const Arm& next){
    // Structural shoulder plate, pump motor, valve feed and turntable.
    k.push(face({.201f,.404f,-.017f},X));
    k.plate({}, {.181f,.135f,.019f},.024f,m.dark,.003f);
    k.screws({0,0,.0095f},.153f,.108f,.006f,m.nickel);
    k.plate({.027f,-.018f,.017f},{.124f,.06f,.029f},.017f,m.petrol);
    k.pop();
    k.box({.251f,.369f,-.019f},{.103f,.061f,.095f},m.gold,.012f);
    k.rod(shoulder-Y*.105f,shoulder-Y*.051f,.056f,m.steel,36);
    k.ring(shoulder-Y*.092f,Y,.06f,.054f,.011f,m.bone,36);
    k.ring(shoulder-Y*.056f,Y,.054f,.046f,.01f,m.nickel,36);
    animated(k,now.base,next.base);
    k.box({0,-.047f,0},{.066f,.039f,.075f},m.dark,.008f);
    k.rod(-Y*.071f,-Y*.054f,.041f,m.brass,20);
    animated(k,now.link[0],next.link[0]);
    linkSpar(k,m,upper,m.gold);
    pivotDrive(k,m,.05f);
    k.pop();
    animated(k,now.link[1],next.link[1]);
    linkSpar(k,m,fore,m.bone);
    pivotDrive(k,m,.044f);
    k.pop();
    animated(k,now.wrist,next.wrist);
    pivotDrive(k,m,.035f);
    jetValve(k,m);
    k.pop();
    flexLines(k,m,now);
    k.pop();
}

// Every packet samples the nozzle at emission time. Rebuilding a later frame
// does not drag the previous drops sideways with the sweeping wrist.
void mist(Kit& k,int frame,V rack,const Arm& now){
    if(frame<1502||frame>1578)return;
    float f=float(frame);
    int water=k.glass({.973f,.993f,1.f},1.333f,.032f,WATER);
    int glint=k.glow({1.36f,1.45f,1.36f},V{.48f});
    for(int tick=std::max(1502,frame-21);tick<=std::min(frame,1556);++tick){
        KitRng r(0x41f24u+unsigned(tick)*97231u);
        for(int i=0;i<14;++i){
            float birth=tick+r.unit();
            float age=f-birth;
            Arm emitted=solve(birth,rack,true);
            T start=emitted.nozzle();
            float life=r.range(8,19),s=age/life;
            float theta=r.unit()*tau;
            float radius=sqrtf(r.unit())*.103f;
            V deviation=radius*(cosf(theta)*start.y+sinf(theta)*start.z);
            V end=emitted.target+deviation+start.x*r.range(-.052f,.013f);
            float size=r.range(.00095f,.0025f);
            if(i==0)size*=1.53f;
            if(s<=0||s>=1)continue;
            float v=1.43f-.86f*s,t=s*(1.43f-.43f*s);
            size*=smoothstep(0,.075f,s)*(1-smoothstep(.87f,1,s));
            if(size<.00005f)continue;
            V delta=end-start.p;
            k.push(face(start.p+delta*t,delta),delta*(v/life));
            k.ellipsoid({},{size,size,1.31f*size},i%5==1?glint:water,i?10:16);
            k.pop();
        }
    }
    // Fine airborne fraction below pixel scale, lit by the shelf strips.
    V start=now.nozzle().p;
    float pump=smoothstep(1502,1506,f)*(1-smoothstep(1554,1559,f));
    if(pump>0)k.s.beam(k.world(start),k.world(now.target),V{2.46f,2.94f,2.65f}*pump,.004f,.105f,.65f);
}

float travel(int frame,float distance){
    // Finite acceleration, cruise, finite braking. The speed integral is
    // normalized once, so the crew member's chosen stop is hit exactly.
    float t=std::clamp(frame-1665.f,0.f,115.f);
    constexpr float ramp=23.f;
    float x=t<ramp?.5f*t*t/ramp:t>115-ramp?115-ramp-.5f*(115-t)*(115-t)/ramp:t-.5f*ramp;
    return distance*x/(115.f-ramp);
}
void assemble(Kit& k,int frame,T pose,V target,bool garden,float power,float distance,float speed){
    V work=inverse(pose)*target;
    V viewer=inverse(k.xf*pose)*k.s.cam.eye;
    V nextViewer=inverse(k.xf*pose)*(k.s.cam.eye+k.s.cam.velocity)-speed*Z;
    k.push(pose,pose.z*speed);
    Finishes m(k);
    for(float side:{-1.f,1.f})crawler(k,m,side,distance,speed);
    body(k,m);
    head(k,m,gaze(frame,viewer,work,garden),
         gaze(frame+1,nextViewer,work-speed*Z,garden),power);
    Arm arm=solve(frame,work,garden);
    wateringArm(k,m,arm,solve(frame+1,work,garden));
    if(garden)mist(k,frame,work,arm);
    k.pop();
}
} // namespace

void gardenRobot(Kit& k,int frame,T base,V mistTarget,float lampScale){
    assemble(k,frame,base,mistTarget,true,lampScale,0,0);
}
T cupolaRobotPose(int frame,T stop,float distance){
    return stop*tr(0,0,travel(frame,distance)-distance);
}
void cupolaRobot(Kit& k,int frame,T stop,V windowTarget,float distance,float lampScale){
    float speed=.5f*(travel(frame+1,distance)-travel(frame-1,distance));
    assemble(k,frame,cupolaRobotPose(frame,stop,distance),windowTarget,false,lampScale,
             travel(frame,distance),speed);
}
} // namespace lantern
