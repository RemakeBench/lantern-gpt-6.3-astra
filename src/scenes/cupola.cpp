#include "cupola.h"
#include "plants.h"
#include "robot.h"
#include "station.h"
#include <algorithm>
#include <cmath>

namespace lantern {
namespace {
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr float sides[]={-1,1};
struct Paint {
    int bone,deck,deep,steel,bright,seal,grip,amber,gold,ink,boneInk,wire,brass;
    explicit Paint(Kit& k):
        bone(k.paint({.61f,.60f,.51f},.394f,.41f,.19f)),
        deck(k.paint({.066f,.094f,.108f},.35f,.49f,.38f)),
        deep(k.paint({.034f,.11f,.123f},.409f,.38f,.17f)),
        steel(k.metal({.28f,.302f,.322f},.39f,.34f)),
        bright(k.metal({.59f,.612f,.654f},.273f,.27f)),
        seal(k.rubber({.01f,.016f,.022f},.72f,.13f)),
        grip(k.rubber({.033f,.046f,.048f},.61f,.63f)),
        amber(k.paint({.867f,.334f,.025f},.35f,.49f,.73f)),
        gold(k.paint({.718f,.239f,.027f},.387f,.37f,.18f)),
        ink(k.plain({.01f,.014f,.018f})),
        boneInk(k.plain({.79f,.758f,.638f})),
        wire(k.rubber({.091f,.115f,.114f},.68f,.18f)),
        brass(k.metal({.63f,.367f,.158f},.274f,.34f)) {}
};
// Bracket carries the return bend clear of a gloved hand. The enamel stops
// at the collar, exposing the stainless foot in its sleeve.
void handrail(Kit& k,const Paint& p,V centre,float span){
    k.push(tr(centre));
    for(float j:sides){
        k.push(tr(0,j*span*.5f,0));
        k.plate({0,0,.006f},{.093f,.138f,.015f},.034f,p.seal,.003f);
        k.plate({0,0,.021f},{.09f,.133f,.018f},.031f,p.steel,.004f);
        for(float b:sides)k.bolt({0,b*.047f,.03f},Z,.0098f,p.bright);
        k.cone({0,0,.03f},{0,0,.051f},.033f,.026f,p.bright);
        k.ring({0,0,.064f},Z,.026f,.019f,.031f,p.steel,32);
        k.ring({0,0,.079f},Z,.024f,.018f,.008f,p.bright,32);
        k.rod({0,0,.048f},{0,0,.092f},.019f,p.bright,28);
        k.pop();
    }
    float h=span*.5f;
    k.pipe({{0,-h,.09f},{0,-h,.163f},{0,h,.163f},{0,h,.09f}},.0195f,p.amber,24,.052f);
    for(float j:sides){
        k.ring({0,j*(h-.086f),.163f},Y,.0205f,.017f,.011f,p.bright,32);
        k.ring({0,j*(h-.104f),.163f},Y,.0203f,.017f,.012f,p.seal,32);
    }
    k.pop();
}

// Rounded corners are concentric on every section of the pressure jamb.
// All the seals, the light itself and the removable lid have their own depth.
void lightFrame(Kit& k,const Paint& p) {
    k.push(tr(0,1.4f,0));
    k.frame({0,0,-.147f},{4.26f,2.88f,.19f},.025f,.298f,p.deck,.011f);
    k.frame({0,0,-.027f},{4.16f,2.8f,.05f},.022f,.271f,p.bone,.007f);
    // Cast transition blocks close the square cut-out at the four shoulders.
    std::vector<XY> cheek{{.915f,0},{.915f,.915f},{0,.915f}};
    for(int j=0;j<=20;j++){
        float a=(20-j)*pi/40;
        cheek.push_back({.711f*cosf(a),.711f*sinf(a)});
    }
    for(int i=0;i<4;i++){
        k.push(tr(i==1||i==2?-1.08f:1.08f,i>1?-.455f:.455f,-.064f)*rz(i*pi*.5f));
        k.extrude({},cheek,.119f,p.deck,.004f);
        k.pop();
    }
    auto band=[&](float radius,float border,float z,float d,int mat,float bevel){
        k.frame(Z*z,{2.16f+radius*2,.91f+radius*2,d},radius,border,mat,bevel,30);
    };
    // The dark well continues behind the skin and is trapped between two shoulders.
    band(.739f,.188f,-.181f,.132f,p.steel,.008f);
    band(.616f,.076f,-.068f,.094f,p.seal,.004f);
    band(.736f,.119f,-.063f,.105f,p.deep,.007f);
    band(.839f,.129f,.009f,.025f,p.seal,.005f);
    band(.826f,.173f,.038f,.038f,p.deck,.008f);
    band(.792f,.102f,.068f,.032f,p.bone,.006f);
    band(.679f,.075f,.029f,.077f,p.seal,.005f);
    // Effective antireflection coating, like the pilot's viewport.
    int optic=k.mat({{.993f,.998f,1},.009f,0,0,{},GLASS,.086f,1,1.018f});
    k.plate({0,0,0},{3.36f,2.11f,.042f},.600f,optic,.004f,30);
    band(.603f,.075f,.035f,.028f,p.seal,.003f);
    band(.667f,.116f,.063f,.029f,p.steel,.003f);
    band(.557f,.012f,.078f,.009f,p.bright,.002f);
    band(.664f,.012f,.078f,.009f,p.bright,.002f);
    // Compression screws and index marks sit on the removable flange.
    auto retainer=[&](float x,float y){
        V at{x,y,.0775f};
        k.rod(at-Z*.001f,at+Z*.002f,.023f,p.seal,24);
        k.bolt(at+.002f*Z,Z,.017f,p.bright);
    };
    for(float s:sides){
        for(int i=-5;i<=5;i++)retainer(i*.207f,s*1.065f);
        for(int i=-2;i<=2;i++)retainer(s*1.69f,i*.195f);
        for(float j:sides)for(int i=0;i<5;i++){
            float a=(i+.65f)*pi/10.6f;
            retainer(s*(1.08f+.610f*cosf(a)),j*(.455f+.610f*sinf(a)));
        }
        for(float j:sides)for(int i=0;i<3;i++){
            float a=(.083f+i*.167f)*pi;
            k.bolt({s*(1.08f+.741f*cosf(a)),j*(.455f+.741f*sinf(a)),.084f},Z,.011f,p.steel);
        }
        handrail(k,p,{1.82f*s,0,.084f},.757f);
        for(float j:sides)for(float x:{.215f,.99f}){
            k.bolt({s*x,j*1.197f,.084f},Z,.010f,p.steel);
        }
        for(float j:sides){
            k.plate({s*1.69f,j*1.233f,.004f},{.315f,.129f,.024f},.021f,p.deck,.004f);
            k.screws({s*1.69f,j*1.233f,.016f},.28f,.092f,.0051f);
            k.vent({s*1.69f,j*1.233f,.016f},.237f,.093f,5,p.steel);
        }
    }
    k.sign({0,1.194f,.084f},.361f,.076f,"PORT  4",p.deep,p.boneInk,true,true);
    k.sign({-.597f,-1.196f,.084f},.475f,.064f,"SILICA   /   NO SOLVENT",p.deck,p.boneInk);
    k.sign({.597f,-1.196f,.084f},.456f,.064f,"SEAL TEST   21 KPA",p.deep,p.boneInk);
    k.pop();
}
} // namespace

void cupolaWindow(Kit& k,int /*frame*/){
    Paint p(k);
    lightFrame(k,p);
}
namespace {
// One gesture toward the pane, one look down when the tracks draw alongside,
// and a return to the sky slightly after the tender's own head turns.
Camera attitude(float f){
    Camera c;
    float t=(f-1561)/30;
    float drift=smoothstep(1513,1680,f);
    drift=(drift-smoothstep(1513,1680,1561))/(1-smoothstep(1513,1680,1561));
    float shift=smoothstep(1664,1735,f),back=smoothstep(1778,1859,f);
    float follow=smoothstep(1720,1786,f);
    float turn=smoothstep(1678,1737,f),recover=smoothstep(1793,1850,f);
    float fall=smoothstep(1674,1731,f);
    c.eye={-.07f-.106f*drift-.69f*shift+.659f*back,
           1.812f-.468f*drift-.312f*shift+.115f*back,
           4.855f-2.628f*drift-.332f*shift+.131f*back};
    c.eye+=V{.018f*sinf(1.64f*t),.013f*sinf(2.16f*t+.84f),.017f*sinf(1.93f*t)};
    // Positive pan goes to starboard. Begin leading the robot at the opening.
    float pan=mix(.028f,-.086f,smoothstep(1561,1637,f))+.123f*smoothstep(1642,1698,f);
    pan=mix(mix(pan,1.272f,turn)-.384f*follow,.079f,recover);
    float tilt=mix(.018f,-.025f,smoothstep(1561,1654,f));
    tilt=mix(mix(tilt,-.447f,fall)+.134f*follow,-.127f,recover);
    pan+=.0058f*sinf(2.73f*t)+.0033f*cosf(4.2f*t);
    tilt+=.004f*sinf(2.74f*t+1.61f)+.002f*cosf(4.4f*t);
    c.target=c.eye+3.f*V{sinf(pan)*cosf(tilt),sinf(tilt),-cosf(pan)*cosf(tilt)};
    c.roll=rad(-1.82f+1.97f*drift-3.85f*turn+2.63f*follow+1.17f*recover
               +.51f*sinf(1.5f*t+.39f));
    c.fov=74.f;
    float near=smoothstep(1689,1730,f)*(1-smoothstep(1804,1848,f));
    c.focus=1.f/mix(mix(.33f,.078f,smoothstep(1565,1618,f)),.682f,near);
    c.aperture=mix(.00093f,.00178f,near);
    c.shutter=.49f;
    c.visor=.08f;
    c.exposure=1.07f+.38f*smoothstep(1589,1711,f);
    return c;
}

void orbitAndRig(Scene& s,int frame){
    float f=frame;
    Orbit o;
    o.hfov=74;
    o.horizon=.388f;
    o.bank=8.6f;
    o.stormX=.87f;
    o.stormY=.768f;
    o.driftKm=50;
    float dusk=(f-1561.f)/166.f;
    s.sunDir=placeEarth(s.planet,EarthShot::Dusk,dusk,o);
    // Atmospheric structure and drift continue after the solar disk has set.
    s.planet.time=(f-1561.f)/299.f;
    s.planet.drift=(s.planet.time-.5f)*76.5f;
    s.planet.gain=1.29f+.53f*s.planet.night;
    s.sun=mix(V(3.93f,3.48f,2.73f),V(4.21f,1.657f,.466f),s.planet.night)*s.planet.sunVisibility;
    s.ambient={.018f,.030f,.047f};
    s.fog=.0066f;
    s.fogDistance=3.35f;
    s.fogColor={.036f,.055f,.079f};
    // Blue light through the viewport. The warm key comes from the guarded
    // service strip above and behind the viewer.
    V sky=mix({.24f,.385f,.619f},{.082f,.217f,.347f},s.planet.night);
    s.light({0,1.49f,-.062f},sky,{1.43f,0,0},{0,.844f,0});
    s.light({-.426f,2.56f,2.306f},{9.88f,6.92f,3.57f},{.578f,0,0},{0,0,.129f});
    s.light({0,2.476f,3.756f},{4.93f,3.72f,2.285f},{.605f,0,0},{0,0,.15f});
    s.light({-1.838f,1.919f,1.309f},{4.873f,9.10f,12.25f},{0,0,.564f},{0,.124f,0});
    // Spill from the next bay in the growing aisle.
    s.light({.41f,1.874f,5.022f},{3.64f,2.927f,1.469f},{.343f,0,0},{0,.286f,0});
}

void portal(Kit& k,const Paint& p){
    k.push(tr(0,0,2.69f));
    // Floor-clear front and back rings. Curved upper shoulders continue into
    // the jambs. Lower ends key into the deck support beneath the running face.
    auto throat=[&](float radius,float outer,float crown,float d,int mat,float z,float bevel){
        std::vector<XY> poly{{outer,0},{outer,crown},{-outer,crown},{-outer,0},{-.69f-radius,0}};
        for(float side:sides)for(int i=0;i<=20;i++){
            float a=pi*(side<0?1.f-i*.025f:.5f-i*.025f);
            poly.push_back({.69f*side+radius*cosf(a),2.03f+radius*sinf(a)});
        }
        poly.push_back({.69f+radius,0});
        k.extrude(Z*z,poly,d,mat,bevel);
    };
    throat(.32f,2.092f,2.81f,.16f,p.deck,0,.006f);
    throat(.22f,1.021f,2.369f,.211f,p.steel,0,.009f);
    for(float j:sides){
        k.push(ry(j>0?0:pi));
        for(float q:sides){
            k.plate({1.628f*q,1.36f,.088f},{.836f,2.609f,.025f},.085f,p.deep,.005f);
            k.plate({1.628f*q,1.36f,.105f},{.809f,2.578f,.025f},.071f,p.bone,.004f);
            k.screws({1.628f*q,1.36f,.1175f},.71f,2.467f,.01f);
            for(int n=0;n<10;n++) k.bolt({.969f*q,.12f+.213f*n,.106f},Z,.013f,p.deck);
            k.vent({q*1.632f,.401f,.118f},.625f,.336f,12,p.steel);
            k.vent({q*1.632f,2.3f,.118f},.625f,.296f,10,p.steel);
            if(j<0)handrail(k,p,{q*1.114f,1.286f,.08f},.721f);
        }
        for(int i=-3;i<=3;i++)k.bolt({.199f*i,2.304f,.106f},Z,.012f,p.deck);
        int trace=k.glow({.18f,.185f,.129f},{.65f,.646f,.491f});
        k.sign({0,2.487f,.081f},.785f,.164f,j>0?"CUPOLA":"GROW BAY",p.deep,trace,true,true);
        for(float q:sides)k.hazard({q*.728f,2.486f,.08f},.348f,.069f,p.gold,p.ink);
        k.pop();
    }
    k.pop();
}

void floor(Kit& k,const Paint& p){
    // Magnetic contact faces are flush, with all fastening heads outside
    // the belt paths. All structural seams sit below the Y=0 contact plane.
    k.push(face({},Y,-Z));
    k.box({0,-2.62f,-.11f},{4.24f,5.26f,.084f},p.deck,.008f);
    int tread=k.metal({.23f,.246f,.239f},.431f,.51f);
    for(float side:sides){
        for(float x:{.163f,.84f,1.98f})k.box({x*side,-2.62f,-.049f},{.058f,5.24f,.064f},p.steel);
    }
    for(int i=0;i<6;i++){
        float z=-(i+.5f)*.884f;
        k.box({0,z+.442f,-.048f},{4.16f,.039f,.064f},p.deep);
        k.plate({0,z,-.014f},{.339f,.876f,.028f},.013f,p.deck,.003f);
        for(float side:sides){
            k.plate({.501f*side,z,-.014f},{.649f,.879f,.028f},.018f,tread,.002f);
            k.plate({1.459f*side,z,-.014f},{1.251f,.876f,.028f},.029f,p.deck,.004f);
            for(float y:sides)k.bolt({.139f*side,z+y*.392f,0},Z,.007f,p.steel);
            k.screws({1.457f*side,z,0},1.157f,.788f,.009f,p.steel);
            if(i<3){
                k.plate({1.505f*side,z,-.001f},{.581f,.568f,.008f},.026f,p.seal,.001f);
                k.plate({1.505f*side,z,.004f},{.551f,.536f,.011f},.024f,p.deep,.001f);
                k.screws({1.505f*side,z,.01f},.502f,.485f,.008f,p.steel);
                if(i==1)k.hazard({1.486f*side,z-.175f,.01f},.378f,.047f,p.amber,p.seal);
                // Folding bail, lying down in its guards. The heel of the
                // loop is captured by the pin through the two hinge blocks.
                k.push(tr(1.505f*side,z+.021f,.0095f));
                k.plate({0,0,.003f},{.277f,.132f,.006f},.018f,p.seal,.001f);
                k.frame({0,0,.011f},{.279f,.134f,.016f},.019f,.014f,p.steel,.002f);
                for(float j:sides){
                    k.plate({j*.101f,.009f,.012f},{.032f,.071f,.017f},.006f,p.steel,.002f);
                    k.bolt({j*.101f,-.014f,.021f},Z,.006f,p.bright);
                }
                k.rod({-.12f,.026f,.014f},{.12f,.026f,.014f},.006f,p.bright);
                k.pipe({{-.079f,.026f,.014f},{-.079f,-.031f,.014f},{.079f,-.031f,.014f},
                        {.079f,.026f,.014f}},.007f,p.bright,14,.018f);
                k.pop();
            }
        }
    }
    k.pop();
}

void returns(Kit& k,const Paint& p) {
    // Front of a washable filter. On the left, a hinge with a pin down
    // the knuckles. On the right, two captive dogs and a lift loop.
    k.plate({0,0,.046f},{1.217f,.773f,.097f},.083f,p.deck,.013f);
    k.frame({0,0,.107f},{1.189f,.74f,.044f},.066f,.052f,p.steel,.005f);
    k.plate({0,0,.124f},{1.119f,.671f,.026f},.039f,p.seal,.005f);
    k.plate({0,0,.143f},{1.103f,.661f,.024f},.037f,p.bone,.005f);
    k.vent({-.047f,-.057f,.155f},.814f,.409f,12,p.deep);
    k.sign({-.19f,.242f,.155f},.51f,.081f,"AIR RETURN",p.deep,p.boneInk,true,true);
    for(float b:sides) {
        float y=.213f*b;
        for(float j:sides){
            k.plate({-.584f,y+.047f*j,.11f},{.082f,.059f,.089f},.007f,p.deck);
            k.plate({-.592f,y+.047f*j,.155f},{.097f,.057f,.022f},.007f,p.steel);
            k.bolt({-.615f,y+.047f*j,.166f},Z,.008f,p.bright);
            k.rod({-.555f,y+j*.029f,.174f},{-.555f,y+j*.073f,.174f},.016f,p.steel,18);
            k.rod({-.555f,y+j*.073f,.174f},{-.555f,y+j*.078f,.174f},.011f,p.bright,18);
        }
        k.plate({-.511f,y,.164f},{.096f,.049f,.019f},.008f,p.deck);
        k.bolt({-.481f,y,.174f},Z,.0083f,p.steel);
        k.rod({-.555f,y-.027f,.174f},{-.555f,y+.027f,.174f},.018f,p.bright,22);
        k.rod({-.555f,y-.073f,.174f},{-.555f,y+.073f,.174f},.007f,p.steel);
        k.plate({.51f,y,.161f},{.061f,.096f,.013f},.011f,p.steel);
        k.plate({.576f,y,.146f},{.046f,.073f,.038f},.008f,p.deck);
        k.plate({.54f,y,.177f},{.113f,.041f,.021f},.008f,p.gold);
        k.bolt({.512f,y,.188f},Z,.011f,p.bright);
        k.bolt({.576f,y,.188f},Z,.006f,p.steel);
        k.rod({.456f,b*.112f,.154f},{.456f,b*.112f,.181f},.024f,p.steel);
    }
    k.pipe({{.456f,-.112f,.178f},{.456f,-.112f,.237f},
            {.456f,.112f,.237f},{.456f,.112f,.178f}},.0135f,p.grip,18,.033f);
    k.screws({0,0,.128f},1.119f,.67f,.0082f,p.bright);
}

// Drip-resistant strip with a removable cage. Local Z is downward.
void workbar(Kit& k,const Paint& p,T where,float reach,V power){
    k.push(where);
    for(float i:sides){
        k.plate({i*.497f,0,.016f},{.136f,.369f,.032f},.025f,p.steel,.004f);
        for(float j:sides)k.bolt({i*.497f,j*.159f,.031f},Z,.009f,p.bright);
        k.plate({i*.497f,0,.5f*(reach-.114f)},{.084f,.116f,reach-.114f},.017f,p.deck,.004f);
    }
    k.push(tr(0,0,reach-.114f));
    k.plate({0,0,.021f},{1.358f,.301f,.042f},.032f,p.deep,.005f);
    k.frame({0,0,.058f},{1.291f,.281f,.046f},.024f,.025f,p.bone,.005f);
    k.plate({0,0,.062f},{1.249f,.235f,.037f},.016f,k.glow(power),.005f);
    for(float i:sides){
        k.plate({.659f*i,0,.063f},{.051f,.28f,.067f},.017f,p.steel,.004f);
        k.rod({.661f*i,0,.025f},{.714f*i,0,.025f},.022f,p.steel,8);
        k.cable({{.707f*i,0,.025f},{.805f*i,0,.025f},{.805f*i,0,-reach+.106f}},
                .012f,p.wire,p.bright,0,.045f);
        k.rod({.805f*i,0,-reach+.111f},{.805f*i,0,-reach+.137f},.024f,p.steel,8);
        for(float j:sides)k.bolt({.659f*i,.115f*j,.096f},Z,.008f,p.bright);
        k.rod({-.659f,i*.081f,.095f},{.659f,i*.081f,.095f},.005f,p.steel);
    }
    for(float x:{-.489f,-.163f,.163f,.489f}){
        k.pipe({{x,-.129f,.08f},{x,-.129f,.108f},{x,.129f,.108f},{x,.129f,.08f}},
               .005f,p.bright,14,.016f);
        for(float b:sides){
            k.box({x,b*.129f,.081f},{.038f,.026f,.009f},p.steel,.002f);
            k.bolt({x+.011f,b*.129f,.086f},Z,.004f,p.bright);
        }
    }
    k.pop();
    k.pop();
}

void shell(Kit& k,const Paint& p){
    // Structural skin and removable headliners. Stringers have two flanges
    // with a darker web, joined by gussets to the forward and aft castings.
    k.box({0,2.87f,2.65f},{4.32f,.14f,5.43f},p.deck,.011f);
    for(float side:sides){
        k.box({side*2.145f,1.4f,2.66f},{.13f,2.864f,5.44f},p.deck,.008f);
        k.push(face({2.08f*side,1.4f,1.309f},-side*X));
        for(float s:sides){
            k.plate({s*.631f,0,.008f},{1.238f,2.606f,.034f},.031f,p.deep,.006f);
            k.plate({s*.631f,0,.028f},{1.216f,2.584f,.025f},.036f,p.bone,.006f);
            k.screws({s*.631f,0,.041f},1.134f,2.492f,.012f,p.steel);
            k.box({0,s*1.344f,.072f},{2.599f,.111f,.153f},p.steel,.012f);
            k.box({0,s*1.314f,.152f},{2.593f,.066f,.019f},p.deck,.006f);
            k.box({s*1.243f,0,.081f},{.091f,2.562f,.177f},p.steel,.006f);
            k.box({s*1.243f,0,.17f},{.118f,2.562f,.032f},p.deck,.004f);
            for(int n=-4;n<=4;n++)k.bolt({s*1.243f,n*.289f,.186f},Z,.01f,p.bright);
            k.vent({s*.588f,-1.024f,.041f},.932f,.274f,9,p.steel);
            for(float b:sides){
                k.push(tr(s*1.241f,b*1.311f,.19f)*rz((s<0?pi:0)+(s*b<0?-.5f*pi:0)));
                k.extrude({},{{0,0},{-.304f,0},{0,-.304f}},.025f,p.deep,.004f);
                for(V d:{-.108f*X,-.108f*Y})k.bolt(d+.0125f*Z,Z,.011f,p.steel);
                k.pop();
            }
            handrail(k,p,{s*.909f,-.117f,.041f},.716f);
            for(float y:{.782f,.86f,.943f}){
                k.rod({s*1.199f,y,.092f},{s*1.126f,y,.092f},.038f,p.steel,8);
                k.ring({s*1.128f,y,.092f},X,.031f,.021f,.025f,p.bright,24);
            }
        }
        k.push(tr(0,-.212f,.041f));
        returns(k,p);
        k.pop();
        for(float x:{-.84f,-.26f,.26f,.84f}){
            k.plate({x,.863f,.052f},{.097f,.359f,.029f},.023f,p.deck,.003f);
            k.plate({x,.863f,.13f},{.052f,.341f,.023f},.013f,p.steel,.005f);
            for(float b:sides){
                k.rod({x,.863f+.141f*b,.057f},{x,.863f+.141f*b,.131f},.019f,p.bright);
                k.bolt({x,.863f+.141f*b,.1415f},Z,.009f,p.bright);
            }
        }
        for(float y:{.782f,.86f,.943f}){
            k.rod({-1.127f,y,.092f},{1.127f,y,.092f},.027f,y>.9f?p.brass:y>.8f?p.wire:p.seal,24);
            for(float x:{-.84f,-.26f,.26f,.84f})k.ring({x,y,.092f},X,.03f,.025f,.056f,p.grip,24);
        }
        k.pop();
    }
    k.push(face({0,2.8f,0},-Y,Z));
    for(float side:sides)for(int i=0;i<4;i++){
        k.plate({side*.941f,.65f+i*1.309f,.015f},{1.851f,1.254f,.039f},.056f,p.bone,.008f);
        k.screws({side*.941f,.65f+i*1.309f,.0345f},1.736f,1.14f,.009f,p.steel);
    }
    k.pop();
    workbar(k,p,face({-.426f,2.766f,2.306f},-Y,Z),.191f,{9.88f,6.92f,3.57f});
    workbar(k,p,face({0,2.766f,3.756f},-Y,Z),.272f,{4.93f,3.72f,2.285f});
    workbar(k,p,face({-2.039f,1.919f,1.309f},X,Y),.182f,{4.873f,9.10f,12.25f});
}
} // namespace

Camera cupolaCamera(int frame){
    float f=std::clamp(frame,1561,1860);
    Camera c=attitude(f),a=attitude(f-.5f),b=attitude(f+.5f);
    c.velocity=b.eye-a.eye;
    c.targetVelocity=b.target-a.target;
    return c;
}

void cupolaBackdrop(Kit& k,int frame){
    Paint p(k);
    orbitAndRig(k.s,frame);
    k.push(tr(-37,5,-83)*ry(rad(81))*rx(rad(4)));
    stationMirror(k,frame);
    k.pop();
    cupolaWindow(k,frame);
    shell(k,p);
    floor(k,p);
    portal(k,p);
    Hydroponics garden(k);
    for(float j:sides)garden.rack(tr(1.30f*j,0,3.86f)*ry(-j*pi*.5f),j>0?10:11);
    cupolaRobot(k,frame,tr(.48f,0,.82f)*ry(pi),{-.66f,1.68f,-2.8f},2.13f,.46f);
}

void cupola(Scene& s,int frame){
    Kit k(s);
    s.cam=cupolaCamera(frame);
    cupolaBackdrop(k,frame);
}
} // namespace lantern
