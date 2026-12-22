// GREENHOUSE ACCESS   |   all dimensions in metres, down the aisle is -Z
#include "shots.h"
#include "kit.h"
#include "plants.h"
#include "robot.h"
#include "suit.h"
#include "cupola.h"
#include <algorithm>
#include <array>

namespace lantern {
namespace {
constexpr V X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr V centre{-.064f,1.205f,0};
constexpr float reach=.177f, handZ=.341f;
constexpr float robotZ=-3.72f;
constexpr V tender{.122f,0,robotZ};
T grow(float side,int i) {return tr(1.30f*side,0,-1.6f-2.12f*i)*ry(-side*pi*.5f);}

struct Enamel {
    int wall,teal,slate,dark,seal,alloy,bolt,amber,grip,ink,white,wire,brass,red;
    Enamel(Kit& k) :
        wall(k.paint({.617f,.614f,.531f},.46f,.42f)),
        teal(k.paint({.041f,.144f,.15f},.41f,.46f)),
        slate(k.paint({.066f,.094f,.108f},.366f,.48f,.31f)),
        dark(k.paint({.034f,.046f,.055f},.42f,.35f)),
        seal(k.rubber({.012f,.016f,.022f})),
        alloy(k.metal({.316f,.347f,.38f},.33f,.31f)),
        bolt(k.metal({.495f,.515f,.531f},.24f,.24f)),
        amber(k.paint({.855f,.371f,.021f},.4f,.35f,.2f)),
        grip(k.paint({.89f,.373f,.020f},.32f,.65f,.78f)),
        ink(k.plain({.022f,.029f,.031f})),
        white(k.plain({.815f,.776f,.659f})),
        wire(k.rubber({.035f,.127f,.143f},.49f,.19f)),
        brass(k.metal({.545f,.301f,.122f},.36f,.31f)),
        red(k.paint({.648f,.075f,.027f},.42f,.49f)) {}
};

float shift(float f) {return -1.983f*smoothstep(1312,1364,f);}
float stroke(float f) {
    float u=clamp01((f-1250)/58);
    return rad(84)-rad(169)*(.86f*smoothstep(0,1,u)+.14f*u-.021f*sinf(tau*u));
}
V shaft(float f) {return centre+X*shift(f)+Z*handZ+rz(stroke(f))*V{reach,0,0};}

// Non-uniform Hermite interpolation. Continue each adjacent slope with the
// harmonic mean, stopping only on axes which actually reverse direction.
struct Beat { float f; V p; };
V path(float f,const std::initializer_list<Beat>& points) {
    const Beat *a=points.begin(), *e=points.end()-1;
    if(f<=a->f)return a->p;
    if(f>=e->f)return e->p;
    while(f>a[1].f)++a;
    auto sec=[](const Beat& p,const Beat& q){return (q.p-p.p)/(q.f-p.f);};
    auto rate=[](V u,V v){
        V w{};
        for(int j=0;j<3;++j)if(u[j]*v[j]>0)w[j]=2*u[j]*v[j]/(u[j]+v[j]);
        return w;
    };
    const float dt=a[1].f-a->f;
    V d=sec(*a,a[1]);
    V p=a==points.begin()?d:rate(d,sec(a[-1],*a));
    V q=a+1==e?d:rate(d,sec(a[1],a[2]));
    return bezier(a->p,a->p+p*(dt/3),a[1].p-q*(dt/3),a[1].p,(f-a->f)/dt);
}
struct View { V eye,at; float focus,fov,roll; };
View view(float f) {
    V eye=path(f,{
        {1198,{-.31f,1.192f,4.19f}}, {1225,{-.198f,1.24f,1.82f}},
        {1244,{-.17f,1.33f,.926f}}, {1266,{-.141f,1.39f,.855f}},
        {1297,{-.102f,1.32f,.861f}}, {1317,{-.117f,1.295f,.926f}},
        {1334,{-.153f,1.329f,.777f}}, {1366,{-.124f,1.367f,-.17f}},
        {1404,{-.018f,1.27f,-1.407f}}, {1426,{.103f,1.163f,-1.983f}},
        {1454,{.172f,1.032f,-2.399f}}, {1482,{.252f,1.012f,-2.524f}},
        {1513,{.389f,1.069f,-2.713f}}, {1539,{.456f,1.098f,-2.861f}},
        {1564,{.515f,1.135f,-2.957f}}});
    V at=path(f,{
        {1198,{.083f,.654f,0}}, {1215,{.025f,.842f,.021f}},
        {1232,{-.011f,1.182f,.117f}}, {1252,{-.017f,1.261f,.169f}},
        {1276,{.013f,1.211f,.179f}}, {1306,{-.034f,1.129f,.174f}},
        {1324,{.11f,1.147f,-.03f}}, {1341,{.241f,1.168f,-1.72f}},
        {1367,{-.121f,1.222f,-3.36f}}, {1394,{-.144f,1.186f,-3.927f}},
        {1426,{.309f,.752f,robotZ}}, {1451,{.346f,.643f,robotZ}},
        {1482,{.327f,.697f,robotZ}}, {1503,{.452f,.882f,robotZ}},
        {1531,{.493f,.942f,robotZ}}, {1564,{.542f,.974f,robotZ}}});
    float t=(f-1201)*.03333333f;
    eye+=V{.0032f*sinf(5*t),.004f*sinf(4*t+.37f),.003f*cosf(3*t)};
    at+=V{.004f*cosf(3.7f*t),.003f*sinf(4.98f*t),.003f*cosf(4.12f*t)};
    float roll=path(f,{{1198,{.081f}},{1236,{.019f}},{1262,{-.041f}},
            {1306,{.064f}},{1349,{.024f}},{1386,{-.057f}},{1456,{.012f}},{1564,{-.038f}}}).x;
    float fov=74+5*smoothstep(1316,1364,f)-13*smoothstep(1397,1451,f)
             +9*smoothstep(1481,1529,f);
    float focus=mix(len(at-eye),len(shaft(f)-eye)+.047f,smoothstep(1221,1244,f)*(1-smoothstep(1315,1332,f)));
    return {eye,at,focus,fov,roll+.0045f*sinf(4.68f*t)};
}
void camera(Scene& s,int frame) {
    View a=view(frame),b=view(frame+1);
    Camera& c=s.cam;
    c.eye=a.eye;c.target=a.at;c.fov=a.fov;c.roll=a.roll;c.focus=a.focus;
    c.velocity=b.eye-a.eye;c.targetVelocity=b.at-a.at;
    c.aperture=.00155f+.00175f*smoothstep(1407,1450,frame);
    c.visor=.58f;c.shutter=.49f;
    c.exposure=1.14f+.37f*smoothstep(1320,1339,frame)-.43f*smoothstep(1340,1380,frame);
}
struct Take { V grip,elbow; float curl; };
Take take(float f) {
    float away=1-smoothstep(1224,1245,f)+smoothstep(1311,1334,f);
    float far=1-smoothstep(1226,1242,f)+smoothstep(1316,1337,f);
    float curl=smoothstep(1243,1250,f)*(1-smoothstep(1308,1316,f));
    V grip=shaft(std::min(f,1315.f))+V{.194f*away+.13f*far,-.433f*far,.315f*away+.138f*far};
    // A freely coasting technician carries the wrist past the lower right
    // helmet rim before reaching forward. Keep it off camera at both ends.
    grip=mix(grip,view(f).eye+V{.413f,-.532f,-.183f},far);
    V elbow={.266f+.47f*grip.x,grip.y*.48f+.405f,grip.z+.389f};
    return {grip,elbow,curl};
}
void hand(Kit& k,int f) {
    if(f<1224||f>1339)return;
    Take a=take(f),b=take(f+1);
    SuitMotion m;
    m.velocity=b.grip-a.grip;m.rootVelocity=b.elbow-a.elbow;m.curlDelta=b.curl-a.curl;
    suitGrip(k,true,a.elbow,a.grip,Y,.021f,a.curl,{.148f,0,1},m);
}

void circle(Kit& k,V pos,float radius,int count,float head,int material) {
    for(int i=0;i<count;i++)k.bolt(pos+rz(tau*(i+.5f)/count)*V{radius,0,0},Z,head,material);
}

// A lock wheel with a free-spinning handle. The hand, yoke and rim pivot are
// driven by one shaft datum. The hub turns on an otherwise fixed escutcheon.
void crank(Kit& k,const Enamel& m,int f) {
    k.push(tr(centre));
    k.rod(Z*.093f,Z*.114f,.148f,m.dark,80,.005f);
    k.ring(Z*.118f,Z,.142f,.119f,.01f,m.alloy,80);
    k.ring(Z*.113f,Z,.116f,.076f,.014f,m.teal,80);
    k.ring(Z*.111f,Z,.074f,.048f,.034f,m.seal,60);
    circle(k,Z*.123f,.131f,10,.0053f,m.bolt);
    k.cone(Z*.119f,Z*.165f,.063f,.051f,m.alloy,60,.003f);
    k.ring(Z*.155f,Z,.058f,.048f,.008f,m.brass);
    k.rod(Z*.154f,Z*.191f,.038f,m.dark,60);
    // Clockwise sweep, with an arrowhead and stop marks on the stationary face.
    k.arc(Z*.099f,Z,.252f,.0042f,rad(-47),rad(67),m.white,62);
    k.push(rz(rad(-46)));
    k.extrude({.252f,0,.099f},{{-.018f,0},{0,-.037f},{.018f,0}},.004f,m.white,.0005f);
    k.pop();
    for(float sign:{-1.f,1.f}){
        k.push(rz(rad(sign*84)));
        k.plate({.251f,0,.099f},{.033f,.012f,.002f},.004f,m.white);
        k.pop();
    }
    k.text({.327f,-.015f,.099f},"OPEN",.022f,m.white,.166f,.15f,1,0,.028f,true);
    k.text({-.317f,.014f,.099f},"05",.084f,m.white,.101f,.16f,1,0,.015f,true);
    k.text({-.316f,-.059f,.099f},"GATE",.021f,m.white,.25f,.138f);
    float a=stroke(f),da=stroke(f+1)-a;
    k.push(rz(a),{},Z*da);
    k.torus(Z*.185f,Z,reach,.0165f,m.grip,112,20);
    for(int i=0;i<3;i++){
        k.push(rz(i*tau/3));
        k.extrude(Z*.184f,{{.034f,-.031f},{.126f,-.015f},{.166f,-.020f},
                     {.175f,-.014f},{.175f,.014f},{.166f,.020f},{.126f,.015f},{.034f,.031f}},
                     .021f,m.amber,.003f);
        k.plate({.094f,0,.1955f},{.077f,.010f,.004f},.0045f,m.brass);
        if(i) {
            k.rod({reach,0,.164f},{reach,0,.205f},.0183f,m.amber,24,.003f);
            k.bolt({reach,0,.205f},Z,.009f,m.alloy);
            k.arc(Z*.185f,Z,reach,.0173f,.263f,.335f,m.dark,10);
        }
        k.pop();
    }
    k.rod(Z*.166f,Z*.202f,.052f,m.amber,48,.004f);
    k.ring(Z*.201f,Z,.045f,.018f,.012f,m.alloy,48);
    circle(k,Z*.207f,.034f,5,.0051f,m.bolt);
    k.bolt(Z*.207f,Z,.017f,m.bolt);
    k.push(tr(reach,0,0)*rz(-a),{},-Z*da);
    k.rod(Z*.156f,Z*.212f,.026f,m.amber,36,.004f);
    k.ring(Z*.214f,Z,.023f,.012f,.01f,m.brass,36);
    k.rod(Z*.206f,Z*.23f,.012f,m.bolt,24);
    k.plate({0,0,.231f},{.038f,.205f,.018f},.015f,m.alloy,.004f);
    k.rod(Z*.221f,Z*.242f,.023f,m.dark,32);
    k.bolt(Z*.242f,Z,.012f,m.bolt);
    for(float s:{-1.f,1.f}){
        k.push(tr(0,.096f*s,.286f)*rx(-pi*.5f*s));
        k.plate({},{.038f,.148f,.018f},.018f,m.amber,.003f);
        k.bolt({},Z,.008f,m.bolt);
        k.pop();
        V tip{0,.096f*s,handZ};
        k.rod(tip-s*Y*.021f,tip+s*Y*.011f,.023f,m.amber,36,.003f);
        k.bolt(tip+s*Y*.011f,Y*s,.011f,m.bolt);
        k.ring(tip-s*Y*.022f,Y,.024f,.013f,.006f,m.alloy,36);
    }
    k.rod({0,-.073f,handZ},{0,.073f,handZ},.021f,k.rubber({.036f,.047f,.041f},.59f,.75f),40,.001f);
    k.pop();
    k.pop();
    k.pop();
}

// Service pull with integral mounting pads, collars and contrasting grip bands.
void pull(Kit& k,const Enamel& m,V p,float span) {
    k.push(tr(p));
    float h=span*.5f;
    for(float s:{-1.f,1.f}){
        k.plate({0,h*s,.008f},{.103f,.059f,.016f},.017f,m.dark,.003f);
        for(float x:{-.036f,.036f})k.bolt({x,h*s,.016f},Z,.006f,m.alloy);
        k.rod({0,h*s,.016f},{0,h*s,.033f},.027f,m.alloy,24,.002f);
    }
    k.pipe({{0,-h,.025f},{0,-h,.088f},{0,h,.088f},{0,h,.025f}},.019f,m.grip,18,.04f);
    for(float s:{-1.f,1.f})for(float r:{.082f,.098f}){
        k.ring({0,s*(h-r),.088f},Y,.0198f,.017f,.01f,m.dark,24);
    }
    k.pop();
}

void sliders(Kit& k,const Enamel& m,int f) {
    // Actuator and fixed rolled rail. A centre tube runs through the nut
    // above the left-hand trolley. The smaller shafts carry the two rollers.
    for(int i=-5;i<=1;i++){
        float x=.57f*i+.123f;
        k.plate({x,2.513f,.011f},{.123f,.396f,.062f},.024f,m.alloy,.005f);
        for(float s:{-1.f,1.f})k.bolt({x,2.513f+s*.154f,.042f},Z,.013f,m.bolt);
    }
    k.box({-.98f,2.422f,.065f},{4.12f,.053f,.095f},m.dark,.007f);
    k.box({-.98f,2.454f,.089f},{4.12f,.014f,.047f},m.bolt,.003f);
    k.rod({-2.93f,2.633f,.095f},{.861f,2.633f,.095f},.024f,m.alloy,32);
    for(float x:{-2.949f,.903f}){
        k.plate({x,2.524f,.104f},{.111f,.294f,.133f},.022f,m.teal,.007f);
        k.screws({x,2.524f,.171f},.072f,.237f,.010f);
        k.rod({x-.07f,2.633f,.095f},{x+.07f,2.633f,.095f},.046f,m.alloy,24);
    }
    k.rod({.954f,2.633f,.095f},{1.372f,2.633f,.095f},.081f,m.teal,48,.008f);
    for(float x:{1.012f,1.314f}){
        k.box({x,2.633f,.016f},{.048f,.195f,.115f},m.dark,.006f);
        k.ring({x,2.633f,.095f},X,.089f,.074f,.024f,m.alloy);
    }
    k.cable({{1.365f,2.633f,.095f},{1.54f,2.633f,.095f},{1.54f,2.798f,.095f}},.017f,m.seal,m.bolt);
    for(float s:{-1.f,1.f}){
        float x=.662f*s;
        k.push(tr(x+shift(f),2.513f,0),X*(shift(f+1)-shift(f)));
        k.plate({0,-.221f,.14f},{.279f,.188f,.038f},.031f,m.teal,.005f);
        k.plate({0,-.243f,.105f},{.215f,.109f,.042f},.016f,m.alloy);
        k.screws({0,-.243f,.159f},.18f,.071f,.011f);
        k.plate({0,-.159f,.160f},{.224f,.033f,.007f},.006f,m.amber);
        k.text({0,-.158f,.164f},s<0?"DRIVE":"GUIDE",.016f,m.ink,.181f,.14f);
        for(float i:{-1.f,1.f}){
            k.beam({i*.077f,0,.141f},{i*.038f,-.15f,.141f},.039f,.044f,m.teal,.004f,Z);
            k.rod({i*.077f,0,.121f},{i*.077f,0,.163f},.032f,m.teal,36,.004f);
            k.ring({i*.077f,0,.162f},Z,.027f,.016f,.012f,m.brass,36);
            k.push(tr(i*.077f,0,.09f),{},Z*((shift(f)-shift(f+1))/.052f));
            k.rod(-Z*.025f,Z*.025f,.052f,m.alloy,36);
            k.ring(-Z*.029f,Z,.060f,.037f,.012f,m.dark,36);
            k.ring(Z*.025f,Z,.048f,.033f,.006f,m.dark,36);
            k.rod(-Z*.032f,Z*.079f,.017f,m.bolt,20);
            k.bolt(Z*.079f,Z,.014f,m.alloy);
            k.pop();
        }
        if(s<0) {
            k.box({0,-.049f,.143f},{.038f,.203f,.029f},m.teal,.005f);
            k.box({0,.079f,.143f},{.126f,.136f,.051f},m.dark,.007f);
            k.ring({0,.120f,.095f},X,.054f,.025f,.175f,m.brass,36);
            k.screws({0,.079f,.169f},.073f,.093f,.009f);
        }
        k.pop();
    }
}

void hatch(Kit& k,const Enamel& m,int f) {
    // Bulkhead and seat. The door rolls on the gallery side, in front
    // of the reveal, leaving its pressure-equalising slot below the seal.
    k.frame({0,1.175f,-.135f},{2.04f,2.37f,.16f},.014f,.081f,m.slate);
    k.frame({0,1.175f,-.136f},{2.04f,2.37f,.244f},.355f,.13f,m.slate,.011f,14);
    k.frame({0,1.175f,-.008f},{1.894f,2.224f,.012f},.282f,.046f,m.alloy,.003f,12);
    k.frame({0,1.175f,.002f},{1.876f,2.206f,.010f},.273f,.017f,m.seal,.003f,12);
    k.frame({0,1.175f,-.26f},{2.045f,2.375f,.033f},.3575f,.123f,m.wall,.006f,12);
    k.box({0,2.58f,-.135f},{2.04f,.44f,.246f},m.wall,.006f);
    // The right end closes on a folded corner return. On the opposite side
    // the slot must run unobstructed to the back of the door pocket.
    k.box({2.121f,1.4f,.173f},{.103f,2.8f,.512f},m.teal,.006f);
    k.box({2.043f,1.4f,.364f},{.127f,2.8f,.055f},m.slate,.008f);
    k.box({2.035f,1.4f,.177f},{.077f,2.8f,.393f},m.slate,.008f);
    k.push(tr(1.997f,1.4f,.164f)*ry(-pi/2));
    k.plate({0,0,.005f},{.279f,2.654f,.013f},.042f,m.teal,.003f);
    k.screws({0,0,.012f},.212f,2.56f,.009f);
    k.pop();
    k.box({-2.574f,2.823f,.142f},{1.107f,.05f,.467f},m.dark);
    k.box({-2.574f,-.015f,.142f},{1.107f,.052f,.467f},m.slate);
    k.box({0,2.823f,-.031f},{4.19f,.05f,.11f},m.slate);
    k.box({0,-.015f,-.028f},{4.19f,.052f,.117f},m.slate);
    for(float s:{-1.f,1.f}){
        k.box({s*1.551f,.037f,-.015f},{1.074f,.071f,.077f},m.dark,.006f);
        k.box({s*1.551f,.037f,.023f},{1.074f,.046f,.017f},m.alloy,.004f);
        for(float x:{1.071f,1.55f,1.967f})k.bolt({x*s,.037f,.032f},Z,.008f,m.bolt);
        k.box({s*2.08f,1.4f,-.135f},{2.12f,2.8f,.174f},m.teal,.008f);
        k.plate({s*1.56f,1.403f,-.041f},{1.026f,2.674f,.022f},.093f,m.wall,.005f);
        k.screws({s*1.56f,1.403f,-.03f},.915f,2.546f,.011f);
        k.vent({s*1.572f,.29f,-.03f},.706f,.276f,10,m.slate);
        k.plate({s*1.549f,1.26f,-.026f},{.526f,1.35f,.013f},.037f,m.slate);
        k.screws({s*1.549f,1.26f,-.019f},.473f,1.282f,.006f);
        for(int j=-2;j<=2;j++)k.bolt({s*.958f,1.19f+j*.344f,-.014f},Z,.010f,m.bolt);
        if(s>0) for(float t:{-1.f,1.f}){
            float y=1.175f+t*1.105f;
            for(int j=-3;j<=3;j++)k.bolt({j*.183f,y,-.014f},Z,.010f,m.alloy);
        }
        if(s>0) {
            pull(k,m,{1.546f,1.257f,-.019f},.812f);
            k.sign({1.546f,1.807f,-.019f},.337f,.077f,"RELEASE",m.wall,m.ink,true,true);
        }
    }
    // Sash recess extends beyond the left gallery liner.
    k.box({-2.59f,1.4f,.414f},{1.075f,2.80f,.093f},m.dark);
    k.box({-3.107f,1.4f,.187f},{.087f,2.8f,.421f},m.slate);
    k.plate({0,.065f,.004f},{1.435f,.105f,.037f},.022f,m.alloy,.005f);
    k.hazard({0,.065f,.023f},1.356f,.065f,m.amber,m.ink,.128f);

    // The slotted sill has a diffuser on the far side of the leaf, which
    // stays attached to the sill for the whole reveal.
    k.box({0,.114f,-.066f},{1.286f,.019f,.041f},m.dark,.004f);
    k.plate({0,.127f,-.046f},{1.251f,.017f,.022f},.008f,
             k.glow({17.4f,15.7f,4.3f}),.004f);
    for(float x:{-.61f,.61f})k.box({x,.125f,-.048f},{.017f,.028f,.046f},m.alloy);
    for(float y:{.662f,1.743f}){
        k.plate({1.097f,y,.035f},{.173f,.214f,.130f},.026f,m.dark,.005f);
        k.screws({1.097f,y,.10f},.124f,.159f,.009f);
        k.ring({1.069f,y,.119f},X,.051f,.023f,.135f,m.alloy,36);
        k.ring({1.021f,y,.119f},X,.056f,.023f,.029f,m.brass,36);
    }
    sliders(k,m,f);
    k.push(tr(shift(f),0,0),X*(shift(f+1)-shift(f)));
    k.plate({0,1.243f,.047f},{1.94f,2.183f,.078f},.172f,m.slate,.011f,12);
    k.frame({0,1.243f,.085f},{1.905f,2.148f,.028f},.154f,.058f,m.alloy,.005f,10);
    k.frame({0,1.243f,.083f},{1.79f,2.036f,.026f},.111f,.029f,m.seal,.005f,9);
    k.plate({0,1.243f,.091f},{1.73f,1.975f,.014f},.079f,m.teal,.005f,10);
    for(int j=-2;j<=2;j++)for(float s:{-1.f,1.f}){
        k.bolt({j*.346f,1.243f+s*1.044f,.099f},Z,.008f,m.alloy);
        k.bolt({s*.923f,1.243f+j*.418f,.099f},Z,.008f,m.alloy);
    }
    // Visible sliding tongues retract before the surface-mounted door starts to run.
    for(float y:{.662f,1.743f}){
        k.plate({.759f,y,.11f},{.176f,.184f,.026f},.021f,m.dark);
        k.plate({.759f,y,.137f},{.151f,.162f,.061f},.017f,m.wall,.008f);
        k.screws({.759f,y,.168f},.122f,.13f,.008f);
        k.plate({.759f,y,.171f},{.120f,.061f,.007f},.013f,m.slate);
        k.text({.759f,y,.175f},y<1?"DOG B":"DOG A",.017f,m.white,.155f,.138f);
        k.ring({.83f,y,.119f},X,.039f,.023f,.045f,m.brass,36);
        auto pin=[](float frame){return -.149f*smoothstep(1303,1309,frame);};
        k.push(tr(pin(f),y,.119f),X*(pin(f+1)-pin(f)));
        k.rod({.826f,0,0},{1.084f,0,0},.021f,m.bolt,30);
        k.cone({1.084f,0,0},{1.094f,0,0},.021f,.014f,m.bolt);
        k.pop();
    }
    k.plate({-.686f,1.214f,.107f},{.239f,1.213f,.023f},.039f,m.slate,.004f);
    k.screws({-.686f,1.214f,.1185f},.189f,1.16f,.007f);
    pull(k,m,{-.686f,1.213f,.1185f},.855f);
    k.plate({.72f,1.21f,.105f},{.206f,.661f,.017f},.024f,m.wall);
    k.screws({.72f,1.21f,.1135f},.163f,.613f,.006f);
    k.vent({.72f,1.049f,.114f},.148f,.181f,8,m.dark);
    k.text({.72f,1.426f,.114f},"INTERLOCK",.016f,m.ink,.145f,.14f);
    k.plate({.72f,1.333f,.127f},{.103f,.103f,.026f},.046f,m.slate);
    k.ring({.72f,1.333f,.148f},Z,.035f,.024f,.019f,m.alloy,32);
    k.rod({.72f,1.333f,.141f},{.72f,1.333f,.162f},.023f,
          k.glow(mix({1.96f,.24f,.035f},{.277f,2.23f,.968f},smoothstep(1308,1310,f))),32,.003f);
    k.sign({-.06f,1.862f,.098f},1.126f,.182f,"GREENHOUSE",m.wall,m.ink,true,true);
    k.sign({-.06f,1.659f,.098f},.565f,.066f,"LIFE SUPPORT  /  04",m.slate,m.white);
    k.plate({0,.432f,.108f},{1.473f,.201f,.022f},.018f,m.alloy,.004f);
    k.vent({0,.428f,.119f},.688f,.134f,6,m.dark);
    k.screws({0,.432f,.119f},1.413f,.14f,.009f);
    for(float s:{-1.f,1.f})k.hazard({s*.519f,.428f,.119f},.279f,.082f,m.amber,m.ink,.145f);
    crank(k,m,f);
    k.pop();
}

// A replaceable inspection light. The same casting takes cool guide lamps
// and full-output warm-white grow aisle tubes. Front normal in local +Z.
void luminaire(Kit& k,const Enamel& m,V le) {
    k.plate({0,0,.025f},{.806f,.201f,.052f},.039f,m.slate,.007f);
    k.plate({0,0,.054f},{.742f,.145f,.033f},.032f,m.alloy,.005f);
    k.frame({0,0,.071f},{.708f,.136f,.051f},.035f,.017f,m.seal,.005f);
    k.plate({0,0,.087f},{.663f,.096f,.037f},.026f,k.glow(le,{.57f,.53f,.42f}),.011f);
    for(int i=-2;i<=2;i++) {
        float x=.143f*i;
        k.pipe({{x,-.081f,.049f},{x,-.081f,.125f},{x,.081f,.125f},{x,.081f,.049f}},
               .0043f,m.alloy,10,.03f);
    }
    k.screws({0,0,.051f},.763f,.128f,.008f);
    k.rod({-.415f,0,.026f},{-.393f,0,.026f},.019f,m.brass,16);
    k.hose({-.41f,0,.024f},{-.465f,0,.032f},{-.481f,0,.119f},{-.51f,0,0},.012f,m.seal);
    k.rod({-.51f,0,0},{-.51f,0,.022f},.023f,m.alloy,24);
}

void access(Kit& k,const Enamel& m) {
    // Gallery side of the split seal. Stand-off rails keep hands clear
    // of the bundled nitrogen return and of the pocket for the hatch.
    k.box({0,-.061f,2.341f},{4.16f,.077f,4.71f},m.dark);
    k.box({0,2.865f,2.341f},{4.16f,.13f,4.71f},m.slate);
    k.box({0,1.4f,4.68f},{4.16f,2.8f,.08f},m.slate);
    for(float side:{-1.f,1.f}) {
        k.box({side*2.041f,1.4f,2.527f},{.122f,2.8f,4.31f},m.dark);
        for(int j=0;j<3;j++){
            float x=side*(1.139f+.103f*j);
            int coating=j==1?m.wire:(j==0?m.alloy:m.seal);
            k.cable({{x,2.798f,.471f},{x,2.655f,.471f},{x,2.655f,4.598f}},
                    j==0?.038f:.029f,coating,m.alloy,.684f,.072f);
        }
        for(int j=0;j<3;j++){
            float z=1.11f+j*1.443f;
            k.push(tr(1.98f*side,1.4f,z)*ry(-side*pi*.5f));
            k.plate({0,0,.025f},{1.385f,2.609f,.051f},.071f,m.teal,.009f);
            k.plate({0,.06f,.07f},{1.298f,1.674f,.045f},.057f,m.seal,.006f);
            for(float t:{-1.f,1.f}){
                k.plate({t*.317f,.06f,.098f},{.625f,1.629f,.031f},.032f,(t==side)?m.slate:m.wall,.005f);
                k.screws({t*.317f,.06f,.114f},.541f,1.547f,.009f);
                k.vent({t*.317f,-.521f,.114f},.431f,.263f,9,m.dark);
                k.sign({t*.317f,.613f,.114f},.325f,.063f,t==side?"CONDENSATE":"AIR RETURN",m.slate,m.white);
                pull(k,m,{t*.119f,.033f,.114f},.513f);
                for(float y:{-.283f,.441f}){
                    k.plate({.613f*t,y,.121f},{.096f,.122f,.017f},.012f,m.alloy);
                    k.rod({.648f*t,y-.069f,.143f},{.648f*t,y+.069f,.143f},.016f,m.dark);
                    k.bolt({.584f*t,y,.129f},Z,.008f,m.alloy);
                }
            }
            k.vent({0,-1.01f,.051f},1.176f,.304f,9,m.slate);
            k.push(tr(0,1.088f,.05f));
            luminaire(k,m,{.169f,.382f,.475f});
            k.pop();
            k.pop();
        }
    }
    for(float z:{.644f,2.081f,3.518f}){
        k.frame({0,1.4f,z},{3.65f,2.789f,.111f},.338f,.185f,m.slate,.012f);
        k.frame({0,1.4f,z+.061f},{3.421f,2.56f,.058f},.222f,.061f,m.alloy,.006f);
        for(float s:{-1.f,1.f}){
            pull(k,m,{s*1.72f,1.287f,z+.0555f},1.056f);
            k.box({s*1.727f,2.481f,z},{.226f,.142f,.106f},m.slate);
        }
    }
    for(int i=0;i<7;i++){
        k.push(tr(0,0,.352f+i*.667f)*rx(-pi*.5f));
        k.plate({0,0,-.011f},{2.036f,.661f,.023f},.026f,m.slate,.004f);
        k.screws({0,0,.0005f},1.986f,.608f,.007f);
        for(float side:{-1.f,1.f}){
            k.plate({side*1.499f,0,-.011f},{.941f,.657f,.022f},.019f,m.dark);
            k.plate({side*1.311f,0,.007f},{.451f,.518f,.018f},.033f,m.seal);
            k.box({.556f*side,0,.002f},{.046f,.655f,.004f},m.alloy);
            for(int j=-2;j<=2;j++)k.plate({.803f*side,.047f*j,.004f},
                                             {.239f,.024f,.008f},.008f,m.seal);
        }
        k.pop();
    }
}

// Magnetic track flanked by inspection slots above the paired irrigation
// headers. The tops of the crawler plates and the rack shoes are flush.
void deck(Kit& k,const Enamel& m) {
    k.box({0,-.094f,-8.03f},{4.18f,.11f,16.06f},m.dark);
    int repair=k.paint({.097f,.153f,.165f},.46f,.56f,.42f);
    k.begin();
    k.push(rx(-pi*.5f));
    k.screws({0,0,0},.724f,.995f,.0065f);
    int tread=k.metal({.167f,.19f,.205f},.427f,.57f);
    for(float s:{-1.f,1.f}){
        k.box({s*.499f,0,-.02f},{.196f,1.055f,.040f},tread,.003f);
        k.box({s*.753f,0,-.024f},{.299f,1.056f,.032f},m.slate,.004f);
        for(float v:{-1.f,1.f}){
            k.bolt({s*.566f,v*.49f,0},Z,.006f,m.alloy);
            k.plate({s*.767f,v*.253f,-.006f},{.178f,.344f,.006f},.027f,m.seal,.001f);
            for(int i=-6;i<=6;i++)k.box({s*.767f,v*.253f+i*.023f,-.002f},{.142f,.012f,.006f},m.alloy,.001f,1);
            k.plate({s*.626f,v*.343f,-.007f},{.018f,.305f,.003f},.002f,m.amber);
        }
        k.plate({s*1.494f,0,-.02f},{1.166f,1.054f,.04f},.021f,m.slate,.004f);
        k.screws({s*1.494f,0,0},1.076f,.98f,.008f);
    }
    k.pop();
    auto slab=k.end();
    for(int i=0;i<15;i++){
        k.push(tr(0,0,-.545f-i*1.06f));
        k.stamp(slab);
        k.push(rx(-pi*.5f));
        k.plate({0,0,-.02f},{.785f,1.053f,.04f},.014f,i==5?repair:m.slate,.004f);
        if(i==5) {
            k.text({.132f,-.343f,.00015f},"FEED  03",.047f,m.ink,.17f,.162f,1,0,.012f,true);
            k.plate({-.291f,.083f,.0015f},{.115f,.412f,.0034f},.013f,m.alloy,.0007f);
            k.screws({-.291f,.083f,.0032f},.076f,.367f,.009f);
            k.hazard({-.291f,.083f,.0032f},.072f,.044f,m.amber,m.ink,.057f);
        }
        k.pop();
        k.pop();
    }
    k.box({0,-.019f,-15.982f},{4.16f,.038f,.163f},m.teal);
}
void canopy(Kit& k,const Enamel& m) {
    k.box({0,2.856f,-8.03f},{4.2f,.112f,16.06f},m.teal);
    for(float s:{-1.f,1.f}){
        k.box({s*2.12f,1.4f,-8.03f},{.091f,2.8f,16.06f},m.slate);
        k.box({s*1.88f,2.549f,-6.813f},{.32f,.251f,13.056f},m.dark);
        for(int j=0;j<3;j++){
            float x=s*(.739f+.159f*j);
            float r=j==0?.047f:.059f;
            k.cable({{x,2.674f,-.261f},{x,2.674f,-13.329f}},r,
                     j==1?m.alloy:(j==2?m.teal:m.dark),m.bolt,.91f,.031f);
            for(float z:{-.283f,-13.286f}) k.ring({x,2.674f,z},Z,r*1.69f,r*1.3f,.049f,m.slate);
        }
    }
    k.begin();
    for(float s:{-1.f,1.f}){
        k.push(tr(s*2.074f,1.38f,0)*ry(-s*pi/2));
        k.plate({0,0,.023f},{2.076f,2.701f,.05f},.085f,m.teal,.009f);
        k.screws({0,0,.048f},1.972f,2.579f,.009f,m.bolt);
        k.vent({0,0,.049f},1.413f,.812f,16,m.dark);
        for(float t:{-1.f,1.f}){
            k.rod({t*.879f,-1.374f,.129f},{t*.879f,1.374f,.129f},.045f,m.alloy,16);
            k.push(tr(t*.879f,-1.38f,.129f));
            k.ring({0,.007f,0},Y,.076f,.041f,.014f,m.slate,32);
            k.ring({0,.028f,0},Y,.057f,.043f,.032f,m.brass,12);
            k.ring({0,.047f,0},Y,.052f,.042f,.011f,m.seal,28);
            for(int i=0;i<4;i++)k.bolt(ry(pi*.25f+i*pi*.5f)*V{.064f,.014f,0},Y,.006f,m.bolt);
            k.pop();
            for(float h:{-.856f,.938f}){
                k.box({t*.879f,h,.084f},{.159f,.081f,.081f},m.slate);
                k.ring({t*.879f,h,.129f},Y,.056f,.043f,.064f,m.dark,20);
            }
        }
        k.pop();
        k.box({s*1.957f,1.4f,-1.06f},{.236f,2.8f,.098f},m.wall,.009f);
        k.push(tr(1.942f*s,0,-1.06f)*ry(-s*pi/2));
        k.box({0,.011f,0},{.215f,.022f,.261f},m.alloy,.004f);
        k.box({0,.049f,-.014f},{.118f,.059f,.242f},m.slate,.005f);
        for(float x:{-.083f,.083f})for(float z:{-.09f,.09f})
            k.bolt({x,.022f,z},Y,.011f,m.bolt);
        k.pop();
        k.box({s*1.777f,2.361f,-1.06f},{.325f,.269f,.107f},m.teal,.012f);
        k.bolt({s*1.755f,2.372f,-1.006f},Z,.021f,m.bolt);
        k.box({s*1.358f,2.65f,-1.06f},{.22f,.284f,.086f},m.dark);
    }
    k.box({0,2.471f,-1.06f},{3.458f,.136f,.113f},m.slate,.009f);
    k.box({0,2.414f,-1.06f},{3.472f,.043f,.176f},m.wall,.006f);
    k.box({0,2.527f,-1.06f},{3.485f,.033f,.153f},m.alloy,.005f);
    k.push(tr(0,2.8f,0)*rx(pi*.5f));
    k.screws({0,0,.044f},1.045f,1.862f,.008f);
    k.vent({0,0,.045f},.751f,1.65f,26,m.alloy);
    k.pop();
    auto bay=k.end();
    // The first two working stations still have white tungsten tubes.
    // One ageing driver and a cooler replacement break the repeating light.
    constexpr V tube[]={{9.3f,7.17f,3.61f},{6.1f,4.93f,3.26f},
        {.39f,.254f,.104f},{3.24f,3.83f,4.96f},{1.72f,2.014f,2.29f},{4.15f,3.45f,2.24f}};
    for(int i=0;i<6;i++){
        float z=-1.6f-2.12f*i;
        k.stamp(bay,tr(0,0,z));
        k.push(tr(0,2.8f,z)*rx(pi*.5f));
        k.plate({0,0,.021f},{1.162f,1.952f,.046f},.072f,i==2?m.slate:m.wall,.005f);
        k.pop();
        k.push(tr(0,2.393f,z-1.06f)*rx(pi*.5f));
        luminaire(k,m,tube[i]);
        k.pop();
        if(i<4)k.s.light({0,2.257f,z-1.06f},tube[i]*1.61f,X*.329f,Z*.057f);
    }
    // End wall and flush, curb-free portal into the observation blister.
    k.push(tr(0,0,-13.37f));
    k.frame({0,1.035f,0},{2.14f,2.75f,.145f},.38f,.16f,m.slate,.013f,10);
    k.frame({0,1.035f,.078f},{2.092f,2.702f,.018f},.356f,.045f,m.wall);
    k.box({0,2.598f,0},{2.14f,.417f,.106f},m.teal);
    for(float s:{-1.f,1.f}){
        k.box({s*1.578f,1.4f,0},{1.018f,2.8f,.106f},m.teal);
        pull(k,m,{s*1.196f,1.242f,.053f},.774f);
        k.vent({s*1.668f,1.165f,.054f},.66f,.821f,16,m.dark);
    }
    k.sign({0,2.512f,.053f},1.039f,.182f,"CUPOLA",m.wall,m.ink,true,true);
    k.pop();
}

// Smooth union of two spherical signed distance fields. Surface tension has
// almost erased the neck. The smaller lobe still catches a second highlight.
float meniscus(V p) {
    float a=len(p+Y*.045f)-.977f;
    float b=len(p-V{.096f,.619f,-.072f})-.459f;
    float h=clamp01(.5f+.5f*(b-a)/.32f);
    return mix(b,a,h)-.32f*h*(1-h);
}
V waterNormal(V p) {
    auto d=[p](V u){ return meniscus(p+u*.001f)-meniscus(p-u*.001f); };
    return norm({d(X),d(Y),d(Z)});
}
struct Hermite {
    V p,n;
};

// Minimise the squared distance to the Hermite tangent planes, in cell-local
// coordinates. Anchor unconstrained directions to the mean edge crossing.
V waterVertex(const std::array<Hermite,12>& hits,int count,V low,float step) {
    V mean{};
    for(int i=0;i<count;i++)mean+=hits[i].p;
    mean=mean/float(count);
    T a=scale(.014f*count,.014f*count,.014f*count);
    V b{};
    for(int i=0;i<count;i++) {
        V n=hits[i].n;
        a.x+=n*n.x;a.y+=n*n.y;a.z+=n*n.z;
        b+=n*dot(n,hits[i].p-mean);
    }
    V solved=mean+inverse(a).vec(b);
    return vmax(low+step*.008f,vmin(low+step*.992f,solved));
}
Mesh pearl() {
    // One dual vertex per active cell. Each sign-changing primal edge joins
    // its four incident cells in cyclic order, oriented toward the exterior.
    constexpr int n=44,w=n+1,span=w*w*w,stride[]={1,w,w*w};
    constexpr float h=2.51f/n;
    constexpr V axis[]={X,Y,Z};
    auto pos=[](int i){return V{(i%w)*h,(i/w%w)*h,(i/(w*w))*h}-V{1.248f,1.263f,1.251f};};
    std::vector<float> value(span);
    std::vector<int> id(span,-1);
    for(int i=0;i<span;i++)value[i]=meniscus(pos(i));
    auto crossed=[&](int i,int j){return (value[i]<0)!=(value[j]<0);};
    Shape out;
    for(int z=0;z<n;z++)for(int y=0;y<n;y++)for(int x=0;x<n;x++) {
        int base=x+w*(y+w*z),count=0;
        std::array<Hermite,12> hits;
        for(int d=0;d<3;d++)for(int u=0;u<2;u++)for(int v=0;v<2;v++) {
            int i=base+u*stride[(d+1)%3]+v*stride[(d+2)%3];
            if(!crossed(i,i+stride[d]))continue;
            V lo=pos(i),hi=lo+axis[d]*h;
            for(int j=0;j<14;j++){
                V mid=(lo+hi)*.5f;
                if((meniscus(mid)<0)==(value[i]<0))lo=mid;else hi=mid;
            }
            V p=(lo+hi)*.5f;
            hits[count++]={p,waterNormal(p)};
        }
        if(count) {
            V p=waterVertex(hits,count,pos(base),h);
            id[base]=out.vert(p,waterNormal(p));
        }
    }
    for(int z=1;z<n;z++)for(int y=1;y<n;y++)for(int x=1;x<n;x++){
        int i=x+w*(y+w*z);
        for(int d=0;d<3;d++)if(crossed(i,i+stride[d])){
            int u=stride[(d+1)%3],v=stride[(d+2)%3];
            if(value[i]>=0)std::swap(u,v);
            int a=id[i-u-v],b=id[i-v],c=id[i],e=id[i-u];
            auto chord=[&](int j,int k){return len2(out.vertices[j].p-out.vertices[k].p);};
            if(chord(a,c)<chord(b,e))out.quad(a,b,c,e);
            else out.quad(b,c,e,a);
        }
    }
    // Integrate signed tetrahedra to put the spin on the centre of mass.
    double volume=0;
    V moment{};
    for(auto tri:out.triangles) {
        V a=out.vertices[tri.a].p,b=out.vertices[tri.b].p,c=out.vertices[tri.c].p;
        float v=dot(a,cross(b,c))/6;
        volume+=v;moment+=(a+b+c)*(.25f*v);
    }
    const V centroid=moment/float(volume);
    float size=cbrtf((4*pi/3)*1.052f*.968f/float(volume));
    for(auto& v:out.vertices)v.p=(v.p-centroid)*size;
    return out;
}

void drops(Kit& k,int frame) {
    int water=k.glass({.982f,.996f,1},1.333f,.011f,WATER);
    static const Mesh field=pearl();
    int bead=k.make(field);
    KitRng r(38049);
    for(int i=0;i<77;i++){
        V p{r.range(-.86f,.86f),r.range(.328f,2.12f),r.range(-4.63f,-.745f)};
        V motion{r.range(-.00057f,.00057f),r.range(-.00038f,.0007f),r.range(-.0004f,.00025f)};
        float size=r.range(.0018f,.0065f);
        if(i<4){
            constexpr V large[]={{-.357f,1.412f,-1.204f},{.479f,1.189f,-2.092f},
                                 {-.055f,1.13f,-2.902f},{.722f,.826f,-3.423f}};
            p=large[i];
            size=.0118f-.00135f*i;
        }
        if(p.z< -3.29f&&p.y<1.245f&&p.x>-.296f&&i>=4)continue;
        k.push(tr(p+motion*(frame-1437.f))*ry(.14f*i+.017f*frame),motion,Y*.017f);
        if(i<4)k.put(bead,rz(.67f*i)*scale(size,size,size),water);
        else k.ellipsoid({},{size,size*1.052f,size*.968f},water,24);
        k.pop();
    }
}

void light(Scene& s,int f) {
    float flood=smoothstep(1318,1354,f);
    s.ambient=mix({.019f,.036f,.056f},{.021f,.036f,.047f},flood);
    // A glimpse through the actual pressure light, matching the start of beat 6.
    Orbit o;
    o.hfov=74;o.horizon=.388f;o.bank=8.6f;o.stormX=.87f;o.stormY=.768f;o.driftKm=50;
    s.sunDir=placeEarth(s.planet,EarthShot::Dusk,0,o);
    s.planet.time=(f-1561.f)/299.f;
    s.planet.drift=(s.planet.time-.5f)*76.5f;
    s.planet.gain=.77f;
    s.fog=mix(.022f,.0105f,flood);s.fogDistance=8.f;
    s.fogColor=mix({.043f,.063f,.084f},{.059f,.076f,.09f},flood);
    V flame{1,.933f,.224f};
    if(f<1361) {
        float b=1-smoothstep(1336,1361,f);
        // Spill through the narrow slot across the damp threshold.
        s.light({0,.135f,.107f},flame*(33.f*b),X*.585f,Y*.013f);
        s.beam({-.654f,.139f,.116f},{.735f,.139f,.116f},flame*(1.21f*b),.142f,.125f,.45f);
        s.beam({-.723f,.111f,.417f},{.849f,.111f,.417f},flame*(.151f*b),.244f,.315f,.78f);
        for(float q:{-1.f,1.f})
            s.light({1.811f*q,2.423f,1.125f},V{1.03f,2.29f,3.46f}*b,Y*.154f,Z*.357f);
        V lamp=s.cam.eye+V{-.217f,.121f,-.075f};
        V spot=mix({-.644f,1.507f,.02f},centre+V{.065f,.065f,.17f},smoothstep(1201,1241,f));
        float power=mix(.445f,1.47f,smoothstep(1218,1243,f));
        s.spot(lamp,V{.654f,.819f,1}*power*b,spot-lamp,39,24);
        s.beam(lamp,spot,V{.017f,.025f,.04f}*b,.037f,.405f,.67f);
    }
    if(f>1313&&f<1400) {
        float open=smoothstep(1315,1346,f),lull=1-smoothstep(1352,1400,f);
        for(int j=0;j<3;j++){
            float a=smoothstep(1321+6*j,1338+6*j,f);
            V d{.708f-j*.525f,1.667f-.486f*j,-.197f};
            s.beam(d,d+V{-.681f,-.241f,2.449f},
                   V{.428f,.399f,.167f}*(a*lull),.116f,.841f,.54f);
        }
        s.light({.536f,1.329f,-.518f},V{5.38f,5.26f,2.01f}*(open*lull),Y*.792f,X*.161f);
    }
    // Spill from the inspection lamps and the first service bay.
    s.light({-.672f,1.849f,-1.025f},{4.651f,3.491f,1.946f},Y*.196f,Z*.458f);
    s.light({.702f,1.652f,-2.462f},{6.42f,4.51f,2.32f},Y*.286f,Z*.402f);
    s.light({-.71f,1.53f,-2.69f},{1.46f,2.69f,4.36f},Y*.225f,Z*.251f);
    // A glancing backlight on the pump, spray arm and wet outer leaves.
    s.spot({-.182f,2.251f,-4.755f},{1.95f,1.54f,.862f},{.477f,-1.317f,1.06f},33,17);
    s.spot({1.118f,.672f,-4.301f},{.133f,.157f,.195f},{-.14f,-.293f,.682f},26,13);
    s.light({0,1.516f,-14.67f},{.34f,1.08f,2.11f},X*.62f,Y*.737f);
    s.beam({-.21f,2.21f,-4.76f},{-.685f,.413f,-3.854f},{.058f,.045f,.026f},.105f,.449f,.57f);
}

void crops(Kit& k) {
    Hydroponics bank(k);
    // Paired rows share a ballast circuit but not lamp life. The last pair
    // also appears at the opening of the cupola shot, at nominal power.
    constexpr float power[]={1.05f,.85f,.76f,.87f,.62f,.28f,.25f,.42f,.31f,.24f,1,1};
    for(int i=0;i<6;i++)for(float side:{-1.f,1.f})
        bank.rack(grow(side,i),2*i+(side<0),power[2*i+(side<0)],i<3);
}

} // namespace

void garden(Scene& s,int frame) {
    Kit k(s);Enamel m(k);
    camera(s,frame);
    access(k,m);
    hatch(k,m,frame);
    hand(k,frame);
    deck(k,m);
    canopy(k,m);
    k.push(tr(0,0,-16.06f));
    cupolaWindow(k,frame);
    k.pop();
    light(s,frame);
    crops(k);
    drops(k,frame);
    gardenRobot(k,frame,tr(tender),grow(1,1)*Hydroponics::mistTarget,.84f);
}
} // namespace lantern
