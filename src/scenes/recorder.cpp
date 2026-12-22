// LANTERN-4 • 04. The volatile banks step down as the service rack comes out.
#include "shots.h"
#include "kit.h"
#include "suit.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace lantern {
namespace {
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr float pitch=.808f;
constexpr float draw=.418f;
constexpr float gripRadius=.020f;
constexpr V spindle{.182f,0,.109f},throwArm{-.062f,0,.073f};
constexpr float pivotSpacing=.092f;
constexpr int extinction[]{1100,1111,1122,1133,1144};

struct Shop {
    Kit& k;
    int orange=k.mat({{.84f,.111f,.006f},.53f,0,.09f,{},PAINT,.46f,1,1.46f,.14f});
    int bumper=k.paint({.69f,.076f,.006f},.4f,.62f,.61f);
    int stripe=k.paint({.74f,.68f,.53f},.47f,.38f,.23f);
    int hazard=k.paint({.91f,.43f,.037f},.4f,.42f);
    int wine=k.paint({.36f,.028f,.011f},.43f,.38f);
    int ink=k.plain({.007f,.009f,.011f},.68f);
    int bone=k.plain({.76f,.712f,.586f});
    int blue=k.paint({.038f,.113f,.138f},.41f,.39f);
    int cream=k.paint({.54f,.49f,.39f},.49f,.36f);
    int grey=k.paint({.162f,.186f,.176f},.42f,.32f);
    int chassis=k.paint({.061f,.079f,.092f},.48f,.39f);
    int frame=k.paint({.19f,.219f,.232f},.43f,.46f,.21f);
    int grip=k.rubber({.022f,.03f,.033f},.56f,.84f);
    int seal=k.rubber({.008f,.011f,.014f},.74f,.17f);
    int nickel=k.metal({.37f,.411f,.431f},.35f,.31f);
    int brass=k.metal({.53f,.315f,.128f},.39f,.29f);
    int steel=k.metal({.135f,.156f,.172f},.37f,.25f);
    int polished=k.metal({.52f,.542f,.54f},.25f,.28f);
    int pull=k.paint({.05f,.075f,.077f},.38f,.52f,.69f);
    int red=k.glow({6.4f,.047f,.012f},{.24f,.017f,.008f});
    int whiteCable=k.rubber({.46f,.419f,.326f},.6f,.27f);
    int redCable=k.rubber({.337f,.034f,.009f},.53f,.14f);
    int tealCable=k.rubber({.018f,.135f,.123f},.61f,.17f);
};

struct Action {
    float travel,lift,swing;
    V centre() const {
        return spindle+travel*Z+lift*Y+ry(swing).vec(throwArm);
    }
};
Action mechanism(float f) {
    // The spring dog clears before the eccentric moves. The handle settles
    // back onto the open stop, then takes up the first millimetres of slack.
    float lift=.014f*smoothstep(1009,1020,f)-.014f*smoothstep(1039,1044,f);
    float turn=rad(64)*smoothstep(1021,1042,f);
    float slide=.017f*smoothstep(1051,1065,f)+(draw-.017f)*smoothstep(1057,1144,f);
    return {slide,lift,turn};
}

struct Head { V eye,target; float roll; };
Head visor(float f) {
    float t=(f-901)/30;
    float glide=1-smoothstep(878,997,f);
    float find=1-smoothstep(902,981,f);
    float lean=smoothstep(960,1015,f);
    float follow=smoothstep(1046,1152,f);
    float aside=smoothstep(1041,1167,f);
    float turn=smoothstep(1155,1214,f);
    float look=smoothstep(981,1027,f)-smoothstep(1041,1112,f);
    float travel=mechanism(f).travel;
    V eye={-.088f-2.645f*glide+.057f*lean-.296f*follow-.163f*aside+.018f*sinf(1.14f*t),
            .089f+.146f*glide+.022f*sinf(1.43f*t)-.013f*lean+.046f*follow-.116f*turn,
            .741f+.492f*glide-.101f*lean+.31f*follow+.046f*aside+.013f*sinf(1.8f*t)};
    V target={-.024f-1.111f*find+.066f*look-.051f*aside-.047f*turn+.014f*sinf(1.33f*t),
             -.017f+.126f*find+.03f*look+.024f*follow+.016f*sinf(1.11f*t+.5f),
             .012f+.073f*look+travel-.029f*aside};
    float roll=.024f-.159f*glide+.053f*sinf(1.24f*t+.9f)-.104f*aside+.039f*turn;
    return {eye,target,roll};
}

struct HandPose {V p,root; float curl,yaw;};
HandPose reach(float f) {
    Action a=mechanism(f);
    float rest=1-smoothstep(964,990,f),approach=1-smoothstep(984,1000,f);
    float close=smoothstep(999,1009,f),withdraw=smoothstep(1051,1155,f);
    V eye=visor(f).eye;
    // Bring the open thumb through the gap between the two crank arms.
    V centre=a.centre()+V{.112f,-.022f,.186f}*approach
                         +X*(.013f*approach/(.12f+approach));
    V p=mix(centre,eye+V{.37f,-.481f,-.099f},rest);
    V root=a.centre()+V{.215f-.306f*withdraw,-.243f-.064f*withdraw,.409f-.06f*withdraw};
    root=mix(root,eye+V{.391f,-.592f,.208f},rest);
    return {p,root,close,.218f+.21f*a.swing-.868f*withdraw};
}
void hand(Shop& b,float f) {
    auto pose=reach(f),next=reach(f+1);
    SuitMotion m{};
    m.velocity=next.p-pose.p;
    m.rootVelocity=next.root-pose.root;
    m.curlDelta=next.curl-pose.curl;
    m.angular=Y*(next.yaw-pose.yaw);
    suitGrip(b.k,true,pose.root,pose.p,Y,gripRadius,pose.curl,ry(pose.yaw).z,m);
}

void lighting(Scene& s,float f) {
    auto h=visor(f),next=visor(f+1);
    auto& c=s.cam;
    c.eye=h.eye; c.target=h.target; c.roll=h.roll;
    c.velocity=next.eye-h.eye; c.targetVelocity=next.target-h.target;
    c.visor=.29f; c.shutter=.453f; c.aperture=.0011f;
    c.exposure=1.53f; c.fov=71;
    c.focus=len(c.eye-c.target)-.015f;
    s.ambient={.051f,.045f,.062f};
    s.fog=.033f; s.fogDistance=5; s.fogColor={.048f,.037f,.041f};
    V view=norm(c.target-c.eye);
    V right=norm(cross(view,Y));
    V lamp=c.eye-.209f*right+.142f*Y+.061f*view;
    float hunt=1-smoothstep(901,977,f);
    V spot={-.021f-1.595f*hunt+.037f*sinf(.051f*f),
            .022f+.161f*hunt+.028f*sinf(.077f*f),.012f+mechanism(f).travel};
    V axis=norm(spot-lamp);
    float width=16.5f+11.5f*smoothstep(927,995,f);
    // Fixed-output centre with a wide, much dimmer reflector fringe.
    constexpr V colour{.902f,.954f,1.0f};
    s.spot(lamp,colour*1.34f,axis,width,12);
    s.spot(lamp,colour*.336f,axis,width+22,19);
    s.beam(lamp,lamp+1.96f*axis,colour*(.065f+.052f*hunt),.022f,.695f-.172f*hunt,.61f);
    s.light(c.eye+.134f*right-.11f*Y,{.74f,.87f,1.08f},.21f*right,.097f*Y);
}

std::vector<XY> armour(float x,float y,float c) {
    return {{-x+c,-y},{x-c,-y},{x,-y+c},{x,y-c},{x-c,y},{-x+c,y},{-x,y-c},{-x,-y+c}};
}

void status(Shop& b,float f) {
    auto& k=b.k;
    k.push(tr(-.059f,-.071f,0));
    k.plate({0,0,.003f},{.259f,.071f,.006f},.011f,b.seal,.0011f);
    k.plate({0,0,.007f},{.255f,.067f,.005f},.01f,b.chassis,.0014f);
    k.frame({0,0,.0108f},{.225f,.042f,.0041f},.009f,.0021f,b.steel,.0005f);
    k.screws({0,0,.0096f},.236f,.045f,.0041f,b.nickel);
    k.plate({0,0,.0098f},{.222f,.039f,.002f},.008f,b.ink);
    k.plate({0,.025f,.013f},{.219f,.005f,.009f},.0015f,b.pull);
    const char* label[]{"PWR","BUS","TIME","DATA","REC"};
    for(int i=0;i<5;i++) {
        float x=(i-2)*.045f;
        k.push(tr(x,0,.0107f));
        float on=1-smoothstep(float(extinction[4-i]-2),float(extinction[4-i]),f);
        int lens=k.glow(on*V{.29f,6.6f,2.91f},{.006f,.022f,.018f});
        k.ring({0,0,.002f},Z,.016f,.0124f,.005f,b.steel,36,.0008f);
        k.ring({0,0,.0047f},Z,.0142f,.0121f,.0017f,b.polished,36,.00035f);
        k.ring({0,0,.0035f},Z,.0125f,.0101f,.007f,b.seal,36,.0007f);
        k.lathe({},Z,{{0,0},{.0102f,0},{.0102f,.006f},{.0096f,.0078f},
                   {.0077f,.0085f},{0,.009f}},lens,40,false);
        k.text({0,-.0261f,-.001f},label[i],.0062f,b.bone,.213f,.126f);
        k.pop();
    }
    k.pop();
}

void crashCase(Shop& b,float f) {
    auto& k=b.k;
    k.extrude({0,0,-.165f},armour(.217f,.123f,.018f),.294f,b.orange,.006f);
    k.extrude({0,0,-.018f},armour(.221f,.128f,.019f),.006f,b.seal,.0015f);
    k.extrude({0,0,-.0075f},armour(.225f,.132f,.021f),.015f,b.orange,.0038f);
    k.extrude({0,0,-.312f},armour(.219f,.125f,.022f),.006f,b.seal,.0015f);
    k.extrude({0,0,-.322f},armour(.224f,.13f,.024f),.014f,b.bumper,.003f);
    for(float side:{-1.f,1.f}){
        for(float sign:{-1.f,1.f}){
            // Replaceable corner cheeks extend around front, back and side.
            k.push(scale(side,sign,1));
            std::vector<XY> ear={{.165f,.115f},{.195f,.115f},{.207f,.103f},{.207f,.068f},
                {.22f,.058f},{.228f,.058f},{.228f,.111f},{.204f,.135f},{.158f,.135f},{.158f,.124f}};
            k.extrude({0,0,-.014f},ear,.044f,b.bumper,.0022f);
            k.extrude({0,0,-.319f},ear,.028f,b.bumper,.0022f);
            k.bolt({.212f,.111f,.0081f},Z,.0058f,b.nickel);
            k.bolt({.174f,.125f,.0081f},Z,.0045f,b.steel);
            k.bolt({.217f,.077f,.0081f},Z,.0045f,b.steel);
            k.bolt({.211f,.108f,-.3331f},-Z,.006f,b.nickel);
            k.box({.171f,.125f,-.17f},{.031f,.012f,.279f},b.bumper,.0035f);
            k.box({.171f,.1313f,-.17f},{.019f,.0014f,.24f},b.stripe,.00045f);
            k.pop();
        }
        // Two wide retroreflective bands wrap the shock shell and register
        // with white stripes on the underside. The runners pass below them.
        for(float z:{-.055f,-.272f}){
            k.box({0,side*.12355f,z},{.386f,.0013f,.032f},b.stripe,.0005f);
            k.box({.2175f*side,0,z},{.0012f,.198f,.032f},b.stripe,.0005f);
        }
        k.push(face({side*.217f,0,-.166f},side*X));
        k.plate({0,.032f,.002f},{.155f,.124f,.005f},.012f,b.bumper,.002f);
        k.plate({0,.032f,.0055f},{.148f,.117f,.003f},.01f,b.orange,.0012f);
        k.screws({0,.032f,.0071f},.13f,.101f,.004f,b.steel);
        k.text({-.004f,.06f,.0073f},"L4",.041f,b.ink,.13f,.17f);
        k.text({0,.024f,.0073f},"DO NOT OPEN",.0097f,b.ink,.16f,.146f);
        for(int j=0;j<3;j++) k.plate({0,.007f-j*.009f,.009f},{.088f,.0056f,.0045f},.0027f,b.bumper);
        k.pop();
    }
    k.push(face({0,.123f,-.164f},Y,-Z));
    k.plate({0,0,.002f},{.288f,.157f,.004f},.017f,b.bumper,.0011f);
    k.plate({0,0,.005f},{.282f,.151f,.004f},.015f,b.orange,.0012f);
    k.screws({0,0,.007f},.253f,.126f,.005f,b.steel);
    k.text({0,.019f,.00725f},"RECOVERY",.024f,b.ink,.17f,.156f);
    k.text({0,-.015f,.00725f},"RETURN SEALED",.013f,b.ink,.17f,.127f);
    k.hazard({0,-.047f,.0073f},.181f,.018f,b.ink,b.orange,.03f);
    k.pop();
    for(float y:{-.12f,.12f}) {
        for(float x:{-.14f,.025f,.135f}) k.bolt({x,y,.0001f},Z,.0046f,b.steel);
        k.plate({-.056f,y,.00061f},{.11f,.008f,.0014f},.002f,b.stripe);
    }
    // Ink is applied directly to the face. Keep the field broad and clear
    // of the fingers, even as the lever starts to move.
    k.text({-.058f,.076f,.00024f},"FLIGHT",.046f,b.ink,.186f,.167f,.89f,0,.017f);
    k.text({-.058f,.019f,.00024f},"RECORDER",.041f,b.ink,.122f,.168f,.842f,0,.018f);
    for(float y:{-.047f,.048f})k.bolt({-.211f,y,.0001f},Z,.0047f,b.steel);
    k.sign({.138f,-.025f,.0001f},.121f,.025f,"L4 / 1802",b.ink,b.bone);
    k.sign({.138f,.011f,.0001f},.121f,.027f,"LIFT + TURN",b.stripe,b.ink);
    k.push(tr(.083f,.061f,.0002f)*rz(rad(90)));
    k.hazard({},.051f,.013f,b.hazard,b.ink,.018f);
    k.pop();
    status(b,f);
}

// Male tongues are part of the eccentric. Each one sits in a shallow fork on
// the rack until the handle lifts. The shorter rear lip allows rotation above it.
void keepers(Shop& b) {
    auto& k=b.k;
    for(float y:{-pivotSpacing,pivotSpacing}){
        k.push(tr(.267f,y,0));
        k.plate({.014f,0,.017f},{.049f,.074f,.014f},.009f,b.chassis);
        k.screws({.014f,0,.024f},.031f,.058f,.0046f,b.nickel);
        k.box({.021f,0,.077f},{.021f,.038f,.108f},b.steel,.003f);
        k.box({.004f,.005f,.123f},{.051f,.04f,.012f},b.frame,.002f);
        k.box({-.005f,-.009f,.095f},{.033f,.011f,.012f},b.nickel,.0015f);
        k.box({-.004f,-.012f,.108f},{.032f,.006f,.022f},b.steel,.0015f);
        k.bolt({.015f,0,.129f},Z,.006f,b.nickel);
        k.box({-.006f,.006f,.1293f},{.017f,.019f,.001f},b.hazard,.0003f);
        k.pop();
    }
}

void release(Shop& b,Action a,Action next) {
    auto& k=b.k;
    k.push(tr(spindle));
    for(float y:{-.081f,.088f}) {
        k.plate({0,y,-.104f},{.054f,.077f,.011f},.008f,b.pull,.002f);
        k.screws({0,y,-.098f},.04f,.058f,.0041f,b.nickel);
    }
    for(float y:{-.114f,-.053f,.064f,.125f}){
        k.box({0,y,-.052f},{.027f,.013f,.099f},b.steel,.0028f);
        k.ring({0,y,0},Y,.018f,.009f,.014f,b.steel,32,.0016f);
        k.ring({0,y,0},Y,.0124f,.008f,.016f,b.brass,32,.0006f);
    }
    k.rod({0,-.131f,0},{0,.138f,0},.0085f,b.polished,36,.0008f);
    for(float sign:{-1.f,1.f}) {
        V p={0,.133f*sign+.004f,0};
        k.rod(p-Y*.003f,p+Y*.003f,.013f,b.nickel,32,.001f);
        k.bolt(p+sign*.003f*Y,sign*Y,.0058f,b.steel);
    }
    k.push(tr(Y*a.lift)*ry(a.swing),Y*(next.lift-a.lift),Y*(next.swing-a.swing));
    k.ring({0,.001f,0},Y,.014f,.0085f,.078f,b.steel,32,.001f);
    k.ring({0,.007f,0},Y,.0146f,.013f,.028f,b.hazard,32,.0008f);
    for(float y:{-pivotSpacing,pivotSpacing}) {
        k.push(tr(0,y,0));
        k.ring({},Y,.0194f,.009f,.021f,b.nickel,32,.0015f);
        k.box({.047f,0,0},{.076f,.012f,.014f},b.polished,.0024f);
        k.push(rx(pi*.5f));
        k.extrude({},{{.011f,.006f},{.005f,.026f},{-.044f,.082f},{-.065f,.093f},
            {-.084f,.073f},{-.08f,.058f},{-.069f,.054f},{-.015f,-.009f},{0,-.014f}},
            .017f,b.pull,.003f);
        k.pop();
        float dir=y>0?1.f:-1.f;
        V axis=norm(throwArm);
        k.beam(.024f*axis+.0087f*dir*Y,.069f*axis+.0087f*dir*Y,.009f,.001f,b.hazard,.00029f);
        k.rod(throwArm-.01f*Y,throwArm+.01f*Y,.024f,b.pull,40,.0026f);
        k.bolt(throwArm+.01f*dir*Y,dir*Y,.009f,b.nickel);
        k.ring(throwArm-dir*.013f*Y,Y,.022f,.017f,.007f,b.nickel,42,.0012f);
        k.ring(throwArm-dir*.0185f*Y,Y,.0215f,.017f,.004f,b.hazard,42,.001f);
        k.pop();
    }
    k.rod(throwArm-.085f*Y,throwArm+.085f*Y,gripRadius,b.grip,56,.0015f);
    k.pop();
    k.pop();
}

void terminal(Shop& b,V pos,V normal){
    auto& k=b.k;
    k.push(face(pos,normal));
    k.plate({0,0,.002f},{.199f,.067f,.005f},.007f,b.steel);
    k.screws({0,0,.00465f},.183f,.051f,.004f,b.nickel);
    k.plate({0,0,.008f},{.165f,.054f,.009f},.006f,b.ink);
    for(int i=-2;i<=2;++i){
        k.box({.031f*i,0,.0132f},{.024f,.044f,.0021f},b.brass,.0006f);
        k.box({.031f*i,0,.01475f},{.015f,.036f,.0015f},b.polished,.00045f);
    }
    k.pop();
}

// Drawer support. Two parallel slides beside the lower return take the load.
// Three independently moving U-sections maintain overlap even at full stroke.
void carriage(Shop& b,Action a,Action next){
    auto& k=b.k;
    k.plate({-.034f,0,-.38f},{.696f,.388f,.04f},.024f,b.chassis,.004f);
    k.frame({-.034f,0,-.178f},{.702f,.383f,.36f},.037f,.035f,b.steel,.004f);
    k.frame({-.034f,0,-.001f},{.707f,.388f,.021f},.04f,.031f,b.frame,.0037f);
    k.frame({-.034f,0,.009f},{.648f,.329f,.008f},.018f,.008f,b.seal,.0018f);
    for(float y:{-.1755f,.1755f}) {
        for(float x:{-.351f,-.121f,.074f,.281f})
            k.bolt({x,y,.0096f},Z,.0072f,b.nickel);
        k.hazard({.176f,y,.0097f},.151f,.018f,b.hazard,b.seal,.037f);
    }
    k.sign({-.241f,.175f,.00955f},.179f,.028f,"CRASH MEMORY",b.pull,b.stripe);
    k.box({.261f,0,-.168f},{.048f,.311f,.353f},b.chassis,.004f);
    k.box({.276f,0,.009f},{.069f,.292f,.006f},b.frame,.002f);
    terminal(b,{0,0,-.36f},Z);
    keepers(b);
    // Outboard anti-racking slide below J12. The outer channel is fixed
    // to two shoes on the sill. Its intermediate race moves at half speed.
    for(float z:{-.308f,-.071f}){
        k.box({-.248f,-.123f,z},{.012f,.071f,.03f},b.steel,.002f);
        k.bolt({-.254f,-.102f,z},-X,.0054f,b.nickel);
    }
    k.box({-.241f,-.095f,-.182f},{.009f,.041f,.343f},b.frame,.002f);
    for(float y:{-.112f,-.078f}){
        k.box({-.234f,y,-.182f},{.014f,.007f,.343f},b.steel,.0011f);
    }
    k.push(tr(.5f*a.travel*Z),.5f*(next.travel-a.travel)*Z);
    k.box({-.231f,-.095f,-.17f},{.011f,.027f,.31f},b.polished,.0016f);
    k.box({-.23655f,-.095f,-.17f},{.0005f,.006f,.286f},b.steel,.00016f);
    for(float z:{-.297f,-.185f,-.04f})
        k.bolt({-.2368f,-.095f,z},-X,.0036f,b.steel);
    k.pop();
    k.push(tr(a.travel*Z),Z*(next.travel-a.travel));
    k.box({-.221f,-.095f,-.171f},{.009f,.022f,.266f},b.nickel,.0014f);
    k.pop();
    for(float sign:{-1.f,1.f}){
        k.push(tr(.174f*sign,-.149f,-.172f));
        k.box({0,-.006f,0},{.062f,.007f,.316f},b.chassis,.0011f);
        k.box({0,.002f,-.167f},{.063f,.023f,.016f},b.steel,.002f);
        k.box({0,.002f,-.158f},{.058f,.016f,.004f},b.seal,.001f);
        for(int j=0;j<3;j++){
            float u=j*.5f;
            k.push(tr(0,.0054f*j,u*a.travel),Z*(u*(next.travel-a.travel)));
            float width=.062f-.014f*j;
            int finish=j==1?b.polished:b.steel;
            k.box({},{width,.0055f,.316f},finish,.00075f);
            for(float side:{-1.f,1.f}){
                k.box({side*(width-.006f)*.5f,.006f,0},{.006f,.01f,.316f},finish,.0011f);
            }
            if(j==1){
                for(float z:{-.134f,.132f}){
                    k.bolt({-.024f*sign,.005f,z},-sign*X,.003f,b.nickel);
                }
            }
            if(j==2){
                k.box({0,.0095f,0},{.023f,.014f,.303f},b.steel,.002f);
            }
            k.pop();
        }
        k.pop();
    }
}

void movingPlug(Shop& b){
    auto& k=b.k;
    terminal(b,{0,0,-.329f},-Z);
    k.push(face({-.217f,.021f,-.054f},-X));
    k.plate({0,0,.003f},{.065f,.126f,.007f},.008f,b.steel,.0013f);
    k.screws({0,0,.0067f},.047f,.11f,.0044f,b.nickel);
    k.plate({0,0,.015f},{.057f,.095f,.02f},.006f,b.seal,.002f);
    k.plate({0,0,.028f},{.057f,.089f,.015f},.005f,b.nickel,.002f);
    k.box({-.03f,0,.029f},{.023f,.077f,.013f},b.grip,.002f);
    k.box({0,0,.037f},{.033f,.061f,.003f},b.chassis,.0009f);
    for(float y:{-.035f,.035f})k.bolt({.003f,y,.03565f},Z,.004f,b.steel);
    k.push(tr(0,0,.0387f)*rz(pi*.5f));
    k.text({},"J12",.014f,b.bone);
    k.pop();
    k.pop();
}

// J12 uses a constant-length rolling flex. The fixed end is clamped to
// the left flange. The guide shoe translates by half the extraction so the
// lengths it adds to the outer and inner runs cancel exactly.
constexpr float axleX=-.281f,bendRadius=.035f,leadHeight=.021f;
constexpr float leftLead=axleX-bendRadius,rightLead=axleX+bendRadius;
constexpr float fixedSeat=.066f,tailSeat=-.092f;
float axleZ(Action a){return -.228f+.5f*a.travel;}

void payout(Shop& b,Action a,Action next) {
    auto& k=b.k;
    // Screw-mounted fixed connector, keyed gland, crimp jaws and boot.
    k.plate({-.364f,leadHeight,.021f},{.023f,.139f,.023f},.006f,b.steel,.002f);
    for(float side:{-1.f,1.f}){
        float y=leadHeight+side*.053f;
        k.bolt({-.364f,leadHeight+side*.027f,.0326f},Z,.006f,b.nickel);
        k.box({-.364f,y,.052f},{.015f,.015f,.045f},b.steel,.002f);
        k.box({-.339f,y,.077f},{.065f,.015f,.017f},b.steel,.002f);
        k.bolt({-.361f,y,.0856f},Z,.004f,b.nickel);
    }
    k.box({leftLead,leadHeight,.079f},{.019f,.091f,.033f},b.seal,.003f);
    k.plate({leftLead,leadHeight,.094f},{.033f,.12f,.012f},.006f,b.frame,.002f);
    k.plate({leftLead,leadHeight,.102f},{.024f,.08f,.007f},.004f,b.pull,.001f);
    for(float side:{-1.f,1.f}){
        k.bolt({leftLead,leadHeight+side*.051f,.1002f},Z,.005f,b.nickel);
        float x=leftLead+side*.011f;
        k.box({x,leadHeight,.078f},{.007f,.088f,.019f},b.nickel,.002f);
    }
    k.push(tr(leftLead,leadHeight,.1057f)*rz(pi*.5f));
    k.text({},"P12",.013f,b.stripe);
    k.pop();

    // The axle is carried by a slide in a captured channel on the sill.
    k.box({axleX,-.15f,-.148f},{.045f,.018f,.302f},b.chassis,.0022f);
    for(float side:{-1.f,1.f}) {
        float x=axleX+.017f*side;
        k.box({x,-.134f,-.147f},{.009f,.018f,.295f},b.steel,.0013f);
        k.box({x,-.124f,-.147f},{.015f,.005f,.295f},b.nickel,.0009f);
        for(float z:{-.279f,-.116f,-.014f})
            k.bolt({x,-.1215f,z},Y,.0037f,b.nickel);
    }
    k.push(tr(axleX,leadHeight,axleZ(a)),.5f*(next.travel-a.travel)*Z);
    k.box({0,-.155f,0},{.024f,.013f,.04f},b.brass,.002f);
    k.box({0,-.14f,0},{.017f,.018f,.036f},b.steel,.0015f);
    k.box({0,-.087f,0},{.017f,.095f,.023f},b.steel,.003f);
    k.rod(-.063f*Y,.045f*Y,.0085f,b.polished,36,.001f);
    // Inside of a 2.6 mm corrugated ribbon runs on this roller.
    k.push(ry(-a.travel/(2*bendRadius)),{},-Y*((next.travel-a.travel)/(2*bendRadius)));
    k.ring({},Y,bendRadius-.00135f,.009f,.069f,b.grip,96,.0007f);
    for(float side:{-1.f,1.f}) {
        V p=.0365f*side*Y;
        k.ring(p,Y,side>0?.031f:.0378f,.0089f,.004f,b.nickel,80,.0009f);
        k.ring(p+.0021f*side*Y,Y,.029f,.022f,.0011f,b.steel,60,.00035f);
        k.ring(p+.003f*side*Y,Y,.014f,.0085f,.003f,b.brass,40,.00055f);
    }
    k.pop();
    k.bolt(.045f*Y,Y,.008f,b.nickel);
    k.pop();
}

void ribbon(Shop& b,Action a,Action next) {
    auto& k=b.k;
    const float z=axleZ(a);
    int colors[]={b.redCable,b.whiteCable,b.whiteCable,b.whiteCable,b.whiteCable,
        b.whiteCable,b.tealCable,b.tealCable,b.whiteCable,b.whiteCable,b.whiteCable,
        b.whiteCable,b.whiteCable,b.whiteCable,b.whiteCable,b.hazard};
    constexpr int lanes=16,arcSteps=80,steps=arcSteps+2,sub=6,edge=6,side=sub*lanes;
    constexpr int ring=2*(side+edge);
    Shape out;
    for(int i=0;i<=steps;i++){
        float theta=pi*std::clamp(i-1,0,arcSteps)/arcSteps;
        V dir={sinf(theta),0,-cosf(theta)};
        V p={axleX-bendRadius*cosf(theta),leadHeight,z-bendRadius*sinf(theta)};
        if(i==0){p={leftLead,leadHeight,fixedSeat};dir=-Z;}
        if(i==steps){p={rightLead,leadHeight,a.travel+tailSeat};dir=Z;}
        T basis=face(p,dir,Y);
        for(int u=0;u<ring;u++){
            int sign=u<ring/2?1:-1;
            int j=u%(ring/2),lane=std::min(lanes-1,j/sub);
            if(sign<0)lane=lanes-1-lane;
            float x,y;
            V n;
            if(j<side) {
                float theta=(float(j%sub)/sub-.5f)*tau;
                x=.0011f+.000205f*cosf(theta);
                y=.004f*(float(j)/sub-lanes*.5f);
                n=norm(X+.334f*sinf(theta)*Y);
            }else{
                float theta=pi*(j-side)/edge;
                x=.000895f*cosf(theta);
                y=.032f+.000895f*sinf(theta);
                n=cosf(theta)*X+sinf(theta)*Y;
            }
            int v=out.vert(basis.point(sign*V{x,y,0}),basis.vec(n)*float(sign),j>=side?.62f:.12f,
                          (i==0||i==steps)?.79f:1.f);
            if(i){
                int w=v+(u==ring-1?1-ring:1);
                out.quad(v-ring,w-ring,w,v,colors[lane]);
            }
        }
    }
    // Close across each corrugation, then close just the two rounded
    // edges with fans. A centre fan would cross the conductor valleys.
    for(int i:{0,steps}) {
        const int base=int(out.vertices.size());
        for(int u=0;u<ring;u++)
            out.vert(out.vertices[i*ring+u].p,Z,.45f,.78f);
        auto cap=[&](int u,int v,int w){
            if(i)out.tri(base+u,base+v,base+w,b.seal);
            else out.tri(base+u,base+w,base+v,b.seal);
        };
        for(int j=0;j<side;j++){
            int q=ring/2+side-j;
            cap(j,j+1,q-1);
            cap(j,q-1,q);
        }
        for(int end:{side,ring/2+side})
            for(int j=1;j<edge;j++) cap(end,end+j,(end+j+1)%ring);
    }
    // Mid-span displacement for the shutter. Recompute the full bending
    // surface at the actual frame centre to keep both plugs pinned.
    k.push({},.5f*(next.travel-a.travel)*Z);
    k.mesh(std::move(out));
    k.pop();
}

void drawer(Shop& b,float f,bool operatorInView=true){
    auto& k=b.k;
    auto a=mechanism(f),next=mechanism(f+1);
    carriage(b,a,next);
    payout(b,a,next);
    ribbon(b,a,next);
    k.push(tr(a.travel*Z),Z*(next.travel-a.travel));
    crashCase(b,f);
    movingPlug(b);
    release(b,a,next);
    k.pop();
    if(operatorInView)hand(b,f);
}

// Rack equipment. Each cassette shares the same mounting ears and bolts.
// The inter-card gaps, hooded controls and vent openings have side returns.
void bail(Shop& b,V p,float length) {
    auto& k=b.k;
    k.push(tr(p));
    for(float sign:{-1.f,1.f}) {
        V base=Y*(sign*length*.5f);
        k.plate(base+Z*.004f,{.036f,.041f,.009f},.006f,b.steel);
        k.rod(base+Z*.008f,base+Z*.021f,.013f,b.nickel,18);
        k.bolt(base+sign*Y*.015f+Z*.009f,Z,.003f,b.nickel);
    }
    k.pipe({{0,-length*.5f,.015f},{0,-length*.5f,.065f},{0,length*.5f,.065f},
              {0,length*.5f,.015f}},.009f,b.pull,14,.021f);
    k.rod({0,-length*.31f,.065f},{0,length*.31f,.065f},.0115f,b.grip,24,.001f);
    k.pop();
}

void panel(Shop& b,float height,int colour){
    auto& k=b.k;
    k.plate({0,0,-.135f},{.672f,height-.014f,.237f},.016f,b.chassis,.003f,3);
    k.plate({0,0,-.014f},{.7f,height-.003f,.009f},.017f,b.seal,.0017f,3);
    k.plate({0,0,-.006f},{.695f,height-.009f,.012f},.014f,colour,.002f,4);
    for(float sign:{-1.f,1.f}){
        k.plate({.329f*sign,0,.002f},{.027f,height-.021f,.005f},.006f,b.steel);
    }
    k.screws({0,0,.00455f},.658f,height-.054f,.007f,b.nickel);
}

void plug(Shop& b,V p,bool capped){
    auto& k=b.k;
    k.push(tr(p));
    k.plate({0,0,.003f},{.071f,.071f,.006f},.008f,b.chassis,.001f);
    k.screws({0,0,.0061f},.053f,.053f,.004f,b.nickel);
    k.rod({0,0,.005f},{0,0,.017f},.029f,b.nickel,8,.0015f);
    k.ring({0,0,.018f},Z,.027f,.02f,.008f,b.brass,24,.0012f);
    k.rod(Z*.016f,Z*.031f,.022f,b.grip,28,.002f);
    k.ring({0,0,.031f},Z,.025f,.017f,.012f,b.steel,14,.0016f);
    if(capped) {
        k.rod({0,0,.024f},{0,0,.04f},.0188f,b.seal,28,.002f);
        k.plate({0,0,.041f},{.033f,.01f,.005f},.003f,b.grip);
    }else{
        k.cone(Z*.029f,Z*.052f,.019f,.014f,b.nickel,20,.0018f);
        k.ring({0,0,.05f},Z,.016f,.009f,.005f,b.steel,24);
    }
    k.pop();
}

void testBank(Shop& b,int count,int raised=1) {
    auto& k=b.k;
    float w=.036f*count+.018f;
    k.plate({0,0,.004f},{w,.064f,.008f},.007f,b.chassis,.0016f);
    k.screws({0,0,.0081f},w-.012f,.05f,.003f,b.nickel);
    for(int j=0;j<count;j++){
        float x=.036f*(j+.5f-.5f*count);
        k.ring({x,0,.012f},Z,.014f,.009f,.009f,b.nickel,6,.0011f);
        k.rod({x,0,.008f},{x,0,.018f},.009f,b.seal,20);
        k.push(tr(x,0,.016f)*rx(j==raised?-.53f:.53f));
        k.cone({},Z*.021f,.0048f,.0063f,b.polished,16);
        k.rod(Z*.017f,Z*.03f,.0068f,j==raised?b.wine:b.grip,16,.002f);
        k.pop();
    }
    for(float x:{w*.5f-.012f,-w*.5f+.012f}){
        k.pipe({{x,-.026f,.008f},{x,-.026f,.049f},{x,.026f,.049f},{x,.026f,.008f}},
               .0034f,b.nickel,12,.009f);
    }
}

void supply(Shop& b,int type) {
    auto& k=b.k;
    panel(b,.19f,type?b.grey:b.blue);
    bail(b,{-.278f,0,0},.111f);
    k.vent({-.131f,-.021f,0},.197f,.102f,6,b.chassis);
    k.sign({-.131f,.049f,.0002f},.195f,.034f,type?"DC CONVERTER":"BUS ISOLATION",b.stripe,b.ink);
    k.push(tr(.082f,.007f,0));
    testBank(b,4,type?3:1);
    k.pop();
    k.text({.083f,.061f,.00012f},"A     B     C     D",.012f,b.bone);
    k.sign({.083f,-.053f,.0002f},.136f,.026f,"28 V DC",b.chassis,b.bone);
    plug(b,{.245f,.014f,0},true);
    k.hazard({.245f,-.05f,0},.093f,.014f,b.hazard,b.seal,.026f);
}

// The front lever pushes the cassette free by levering a bronze toe
// against the aluminium strike lip. Its profile is drawn in the Y/Z plane.
void ejector(Shop& b,float opening) {
    auto& k=b.k;
    k.push(tr(0,-.121f,.064f));
    const T profile{Y,Z,X,{}};
    for(float side:{-1.f,1.f}){
        k.push(tr(.018f*side,0,0)*profile);
        k.extrude({},{{-.013f,-.057f},{.015f,-.057f},{.01f,.004f},{.005f,.01f},
                    {-.006f,.01f},{-.011f,.004f}},.006f,b.steel,.0014f);
        k.pop();
        k.ring({side*.022f,0,0},X,.008f,.0045f,.003f,b.brass,24,.00055f);
        k.bolt({side*.025f,0,0},side*X,.0058f,b.polished);
        k.bolt({side*.027f,.004f,-.0559f},Z,.0035f,b.steel);
    }
    k.rod({-.025f,0,0},{.025f,0,0},.0048f,b.polished,24,.0006f);
    k.push(rx(opening));
    k.ring({},X,.011f,.0049f,.024f,b.nickel,32,.001f);
    // Handle and cam are separate steel parts keyed into the same hub.
    k.push(profile);
    k.extrude({},{{.007f,-.006f},{.039f,-.004f},{.051f,-.001f},
                  {.051f,.008f},{.037f,.01f},{.009f,.006f}},.017f,b.frame,.0014f);
    k.extrude({},{{-.009f,-.006f},{-.026f,-.006f},{-.042f,-.011f},
                  {-.049f,-.009f},{-.049f,-.001f},{-.027f,.005f},{-.009f,.005f}},
                  .014f,b.brass,.0012f);
    k.pop();
    k.plate({0,.048f,.005f},{.043f,.027f,.015f},.005f,b.pull,.002f);
    k.plate({0,.048f,.013f},{.038f,.023f,.005f},.004f,b.grip,.0011f);
    for(int i=0;i<3;i++)
        k.plate({0,.041f+i*.007f,.016f},{.031f,.003f,.0024f},.0014f,b.hazard,.00072f);
    k.pop();
    k.pop();
}

void blade(Shop& b,int colour,const char* name,float travel,float opening) {
    auto& k=b.k;
    // Guide rails and insulated slide shoes are part of the cage.
    for(float side:{-1.f,1.f}){
        k.box({0,side*.154f,-.111f},{.038f,.014f,.211f},b.frame,.002f);
        for(float x:{-.014f,.014f})
            k.box({x,side*.14f,-.111f},{.007f,.017f,.211f},b.steel,.001f);
    }
    k.box({.022f,.145f,-.012f},{.015f,.031f,.022f},b.frame,.0015f);
    k.ring({.022f,.136f,-.001f},Z,.0065f,.0036f,.002f,b.brass,20,.0005f);
    k.rod({.022f,.136f,-.0015f},{.022f,.136f,-.0002f},.0035f,b.seal,20);
    k.push(tr(0,0,travel));
    k.plate({0,0,-.109f},{.046f,.243f,.218f},.006f,b.steel,.002f);
    k.plate({0,0,-.221f},{.04f,.212f,.008f},.004f,b.brass);
    for(float side:{-1.f,1.f}){
        k.box({0,side*.133f,-.111f},{.018f,.025f,.21f},b.nickel,.0018f);
        k.push(face({side*.023f,0,-.109f},side*X));
        k.plate({0,0,.001f},{.194f,.226f,.003f},.009f,b.blue,.00075f);
        k.screws({0,0,.0026f},.177f,.207f,.0037f,b.nickel);
        k.plate({0,.019f,.003f},{.166f,.133f,.003f},.008f,b.steel);
        for(int i=-4;i<=4;i++)
            k.box({0,.019f+i*.014f,.007f},{.162f,.005f,.006f},b.nickel,.0012f);
        k.sign({0,-.078f,.0027f},.135f,.034f,"COLD PLATE",b.cream,b.ink);
        k.pop();
    }
    k.plate({0,.005f,.0035f},{.067f,.282f,.009f},.006f,colour,.0015f);
    k.ring({.022f,.136f,.009f},Z,.007f,.004f,.003f,b.steel,24);
    // Upper screw is captive. Back it out to release the removable unit.
    if(travel>0 || opening>0)
        k.rod({.022f,.136f,.008f},{.022f,.136f,.021f},.0036f,b.nickel,18);
    k.bolt({.022f,.136f,travel>0||opening>0?.021f:.0106f},Z,.0056f,b.nickel);
    k.sign({0,.105f,.0081f},.059f,.021f,name,b.stripe,b.ink);
    k.plate({0,.024f,.011f},{.036f,.126f,.006f},.004f,b.chassis);
    for(int j=0;j<4;j++){
        float y=.069f-j*.03f;
        k.ring({0,y,.015f},Z,.010f,.006f,.006f,b.nickel,20,.001f);
        k.rod({0,y,.013f},{0,y,.019f},.006f,b.seal,20);
    }
    ejector(b,opening);
    k.pop();
}

void cardCage(Shop& b,int type,float travel=0,float angle=0){
    auto& k=b.k;
    // This shelf has a real opening, a common backplane and seven paths
    // between grooved rails. Inspection can uncover the second path.
    k.plate({0,0,-.236f},{.679f,.381f,.02f},.019f,b.chassis,.003f);
    k.frame({-.042f,0,-.108f},{.561f,.378f,.228f},.019f,.025f,b.chassis,.003f);
    k.plate({.278f,0,-.111f},{.097f,.38f,.222f},.009f,b.chassis,.003f);
    for(float x:{-.329f,.329f})
        k.plate({x,0,-.09f},{.035f,.368f,.192f},.006f,b.steel,.002f);
    k.screws({0,0,.0061f},.658f,.336f,.007f,b.nickel);
    k.frame({-.042f,0,.009f},{.543f,.354f,.013f},.015f,.015f,b.steel,.002f);
    k.screws({-.042f,0,.0156f},.521f,.335f,.004f,b.nickel);
    k.plate({-.042f,-.169f,.027f},{.506f,.023f,.026f},.004f,b.steel,.0014f);
    k.plate({-.042f,-.169f,.045f},{.506f,.023f,.012f},.004f,b.nickel,.0014f);
    constexpr const char* designation[][7]={{"CLK","LINK","RX 1","RX 2","ADC","TX 1","TX 2"},
                                            {"IMU","X AX","Y AX","Z AX","GYRO","TRIM","SYNC"}};
    for(int i=0;i<7;i++) {
        k.push(tr(-.258f+.072f*i,0,0));
        k.bolt({-.027f,-.17f,.0511f},Z,.0046f,b.steel);
        k.box({0,-.168f,.0519f},{.024f,.018f,.002f},b.steel,.0006f);
        blade(b,i==type*3+1?b.cream:(i<4?b.blue:b.grey),designation[type][i],
              i==1?travel:0,i==1?angle:0);
        k.pop();
    }
    k.push(tr(.274f,.064f,0)*rz(pi*.5f));
    k.sign({0,0,.0001f},.201f,.056f,type?"GUIDANCE":"TELEMETRY",b.cream,b.ink);
    k.pop();
    k.vent({.274f,-.104f,0},.064f,.114f,8,b.grey);
}

void impeller(Shop& b,V p){
    auto& k=b.k;
    k.push(tr(p));
    k.plate({0,0,.005f},{.24f,.24f,.011f},.023f,b.steel,.003f);
    k.screws({0,0,.0106f},.207f,.207f,.006f,b.nickel);
    k.rod(Z*.01f,Z*.013f,.11f,b.seal,56);
    k.ring(Z*.019f,Z,.111f,.1f,.021f,b.pull,52,.002f);
    for(int j=0;j<7;j++) {
        k.push(rz(j*tau/7+(p.x>0?.31f:0))*tr(.062f,0,.021f)*rz(.22f)*rx(.31f));
        k.plate({},{.073f,.034f,.003f},.009f,b.chassis,.0009f);
        k.pop();
    }
    k.rod(Z*.011f,Z*.034f,.029f,b.steel,32);
    for(float r:{.034f,.05f,.066f,.082f,.098f}) k.torus(Z*.035f,Z,r,.0022f,b.nickel,48,6);
    for(int j=0;j<4;j++) {
        k.push(rz(pi*(.25f+.5f*j)));
        k.pipe({{.121f,0,.011f},{.121f,0,.039f},{.012f,0,.039f}},.0034f,b.steel,10,.011f);
        k.pop();
    }
    k.rod(Z*.032f,Z*.045f,.023f,b.chassis,24);
    k.bolt(Z*.045f,Z,.007f,b.nickel);
    k.pop();
}

void cooling(Shop& b){
    auto& k=b.k;
    panel(b,.39f,b.grey);
    impeller(b,{-.161f,.032f,0});
    impeller(b,{.12f,.032f,0});
    k.vent({-.169f,-.133f,0},.241f,.064f,4,b.steel);
    k.sign({.12f,-.132f,0},.215f,.05f,"AIR RETURN",b.chassis,b.bone);
    bail(b,{.28f,0,0},.158f);
}

void junction(Shop& b,int type){
    auto& k=b.k;
    panel(b,.39f,type?b.cream:b.blue);
    bail(b,{-.284f,0,0},.165f);
    for(int i=0;i<3;i++){
        float x=-.188f+.093f*i;
        plug(b,{x,.079f,0},false);
        plug(b,{x,-.088f,0},false);
        float offset=.115f+.017f*i;
        int jacket=i==1?b.redCable:(i==type*2?b.whiteCable:b.grip);
        k.cable({{x,.079f,.049f},{x,.079f,offset},{x+.009f,-.046f,offset+.008f},
             {x,-.088f,offset},{x,-.088f,.049f}},.0105f,jacket,b.steel,0,.042f);
    }
    k.sign({-.095f,.148f,.0001f},.259f,.035f,type?"OPTICAL LINK":"SENSOR PATCH",b.chassis,b.bone);
    k.plate({.19f,0,.009f},{.221f,.334f,.019f},.016f,b.chassis,.003f);
    k.screws({.19f,0,.0186f},.196f,.306f,.005f,b.nickel);
    k.vent({.19f,.067f,.0186f},.175f,.124f,7,b.frame);
    k.sign({.19f,-.03f,.0186f},.169f,.029f,"LINE TEST",b.cream,b.ink);
    k.push(tr(.19f,-.093f,.0186f));
    testBank(b,3,type?0:2);
    k.pop();
    k.hazard({-.095f,-.153f,.0001f},.245f,.018f,b.hazard,b.seal,.036f);
}

void upright(Shop& b) {
    auto& k=b.k;
    k.box({0,0,-.224f},{.092f,2.36f,.426f},b.chassis,.006f);
    k.box({0,0,-.014f},{.1f,2.31f,.025f},b.grey,.004f);
    k.box({0,0,.006f},{.065f,2.31f,.016f},b.steel,.002f);
    for(int j=-2;j<=2;j++){
        for(float sign:{-1.f,1.f}) {
            k.bolt({sign*.041f,j*.4f+.154f,-.0014f},Z,.006f,b.nickel);
            k.bolt({sign*.041f,j*.4f-.154f,-.0014f},Z,.006f,b.nickel);
        }
    }
}

void emergency(Shop& b) {
    auto& k=b.k;
    k.plate({0,0,.022f},{.069f,.424f,.018f},.016f,b.chassis,.003f);
    k.plate({0,0,.038f},{.058f,.366f,.018f},.012f,b.wine,.002f);
    k.frame({0,0,.047f},{.058f,.356f,.022f},.012f,.009f,b.steel,.0025f);
    k.plate({0,0,.052f},{.037f,.334f,.014f},.008f,b.red,.003f);
    for(float s:{-1.f,1.f}) {
        k.box({0,s*.19f,.044f},{.064f,.03f,.03f},b.pull,.004f);
        for(float x:{-.022f,.022f}) k.bolt({x,s*.19f,.059f},Z,.006f,b.nickel);
        k.rod({s*.027f,-.187f,.062f},{s*.027f,.187f,.062f},.0045f,b.nickel);
    }
    for(int i=-2;i<=2;i++) {
        float y=i*.074f;
        k.pipe({{-.027f,y,.06f},{-.027f,y,.076f},{.027f,y,.076f},{.027f,y,.06f}},
               .0037f,b.pull,10,.009f);
    }
    k.cable({{0,.202f,.042f},{0,.255f,.042f},{.012f,.284f,.042f},{.012f,.284f,.014f}},
            .0065f,b.grip,b.nickel,0,.018f);
    k.rod({.012f,.284f,.014f},{.012f,.284f,.025f},.014f,b.brass,8);
}

// Mounted on the service cover. The workstation's fluorescent work light
// is dead. The cold opal diffuser and its ribs catch the helmet beam only.
void workLight(Shop& b) {
    auto& k=b.k;
    k.push(tr(0,-.449f,.0066f));
    k.plate({0,0,.011f},{.496f,.166f,.023f},.023f,b.chassis,.004f);
    k.plate({0,0,.024f},{.483f,.155f,.012f},.018f,b.nickel,.002f);
    k.frame({0,0,.032f},{.469f,.144f,.016f},.016f,.018f,b.seal,.002f);
    k.frame({0,0,.041f},{.478f,.155f,.015f},.018f,.016f,b.frame,.0025f);
    k.screws({0,0,.0486f},.448f,.126f,.006f,b.polished);
    int opal=k.plain({.64f,.665f,.643f},.27f);
    k.plate({0,0,.041f},{.434f,.108f,.021f},.013f,opal,.006f);
    for(int i=-3;i<=3;i++)
        k.plate({0,i*.013f,.052f},{.413f,.009f,.004f},.004f,opal,.0018f);
    for(float x:{-.192f,-.066f,.066f,.192f}){
        for(float s:{-1.f,1.f})
            k.rod({x,s*.067f,.044f},{x,s*.067f,.054f},.007f,b.steel,18);
        k.pipe({{x,-.067f,.05f},{x,-.067f,.073f},{x,.067f,.073f},{x,.067f,.05f}},
               .004f,b.nickel,16,.013f);
    }
    // Replaceable ballast box and booted low-voltage power entry.
    k.plate({.268f,-.122f,.017f},{.097f,.066f,.035f},.009f,b.blue,.003f);
    k.screws({.268f,-.122f,.0346f},.077f,.046f,.0044f,b.nickel);
    k.rod({.266f,-.122f,.034f},{.266f,-.122f,.049f},.017f,b.brass,8);
    k.rod({.103f,-.078f,.019f},{.103f,-.094f,.019f},.014f,b.steel,8);
    k.cable({{.103f,-.093f,.019f},{.103f,-.161f,.019f},{.149f,-.184f,.048f},
             {.228f,-.184f,.092f},{.266f,-.122f,.092f},{.266f,-.122f,.048f}},
             .007f,b.grip,b.nickel,0,.031f);
    k.sign({-.087f,-.125f,.0001f},.183f,.041f,"TASK LIGHT  /  28 V",b.cream,b.ink);
    k.pop();
}

void services(Shop& b,float side){
    auto& k=b.k;
    k.push(scale(1,side,1));
    k.box({0,1.174f,.092f},{pitch,.051f,.171f},b.chassis,.008f);
    for(float sign:{-1.f,1.f}){
        // A bolted flange at each end carries three independent glands.
        k.push(tr(sign*.311f,1.085f,.015f));
        k.plate({0,0,.006f},{.081f,.154f,.013f},.011f,b.seal,.002f);
        k.plate({0,0,.015f},{.075f,.149f,.009f},.009f,b.frame,.002f);
        k.screws({0,0,.0196f},.055f,.128f,.005f,b.polished);
        for(float y:{-.044f,0.f,.044f}){
            k.rod({0,y,.019f},{0,y,.028f},.021f,b.steel,8,.001f);
            k.ring({0,y,.031f},Z,.0188f,.012f,.009f,b.brass,24,.0012f);
            k.cone({0,y,.035f},{0,y,.049f},.017f,.014f,b.nickel,28,.001f);
            k.ring({0,y,.048f},Z,.0156f,.012f,.004f,b.steel,24,.0007f);
        }
        k.pop();
        // Common stand-off with two feet and separate split P-clips.
        k.push(tr(sign*.188f,1.085f,.015f));
        k.box({0,0,.007f},{.033f,.132f,.015f},b.steel,.002f);
        k.box({0,0,.048f},{.015f,.099f,.075f},b.frame,.002f);
        k.box({0,0,.085f},{.026f,.124f,.011f},b.steel,.002f);
        for(float y:{-.056f,.056f})k.bolt({0,y,.0146f},Z,.0054f,b.nickel);
        for(float y:{-.044f,0.f,.044f}){
            k.ring({0,y,.107f},X,.0186f,.0134f,.018f,b.nickel,32,.0011f);
            k.ring({0,y,.107f},X,.015f,.0133f,.021f,b.seal,32,.0006f);
        }
        k.pop();
    }
    for(int i=0;i<3;i++){
        float y=1.129f-.044f*i;
        k.pipe({{-.311f,y,.046f},{-.311f,y,.122f},{.311f,y,.122f},{.311f,y,.046f}},
               .0135f,i==0?b.redCable:i==1?b.steel:b.grip,22,.042f);
    }
    k.pop();
}

void surround(Shop& b) {
    auto& k=b.k;
    // Integral webs behind the mounting ears, plus split shelf rails.
    k.box({0,0,-.437f},{pitch,2.354f,.057f},b.chassis,.004f);
    // The recorder is a wide slot. The chassis flange replaces the normal
    // left mounting strip there, leaving the flex a clear run across z=0.
    for(float x:{-.329f,.329f})for(float sign:{-1.f,1.f})
        k.box({x,sign*.618f,-.032f},{.048f,.834f,.018f},b.frame,.002f);
    for(int j=-3;j<=2;j++){
        float y=j*.4f+.2f;
        k.box({0,y,-.215f},{.729f,.012f,.385f},b.steel,.002f);
        k.box({0,y,-.015f},{.715f,.018f,.02f},b.frame,.003f);
        for(float sign:{-1.f,1.f}){
            // Corner cleats tie the shelf lips to both uprights.
            k.box({sign*.329f,y,-.0215f},{.047f,.079f,.009f},b.steel,.0015f);
            k.plate({sign*.329f,y,-.005f},{.057f,.018f,.006f},.004f,b.nickel);
            k.bolt({sign*.329f,y,-.002f},Z,.0054f,b.steel);
            for(float offset:{-.029f,.029f})
                k.bolt({sign*.329f,y+offset,-.017f},Z,.0056f,b.nickel);
        }
    }
    for(float s:{-1.f,1.f}){
        k.box({0,s*1.071f,-.163f},{.732f,.14f,.356f},b.blue,.009f);
        k.screws({0,s*1.071f,.0151f},.506f,.089f,.008f,b.nickel);
        k.vent({.183f,s*1.022f,.0151f},.101f,.025f,3,b.chassis);
        k.push(face({0,s*1.197f,1.016f},-s*Y,Z));
        k.box({0,0,-.075f},{pitch,2.981f,.085f},b.chassis,.004f);
        k.box({0,0,-.027f},{.799f,2.82f,.048f},b.frame,.007f);
        k.frame({0,0,0},{.757f,1.463f,.01f},.033f,.024f,b.steel,.002f);
        k.plate({0,0,.001f},{.688f,1.392f,.011f},.023f,b.grey,.003f);
        k.screws({0,0,.0066f},.648f,1.34f,.009f,b.nickel);
        if(s>0){
            k.vent({0,.074f,.0066f},.516f,.582f,18,b.chassis);
            workLight(b);
        }else{
            for(float x:{-.199f,.199f}) for(int i=0;i<9;i++)
                k.plate({x,.104f*(i-4),.009f},{.152f,.024f,.006f},.01f,b.grip,.002f);
            k.plate({0,-.488f,.009f},{.199f,.092f,.006f},.018f,b.seal);
            k.push(tr(0,-.488f,.012f)*rz(pi*.5f));
            k.rod({0,-.079f,.004f},{0,.079f,.004f},.004f,b.nickel,18);
            for(float sign:{-1.f,1.f}){
                k.plate({0,.076f*sign,.005f},{.023f,.018f,.011f},.005f,b.steel);
                k.bolt({0,.076f*sign,.0106f},Z,.0046f,b.nickel);
            }
            k.pipe({{0,-.066f,.004f},{.032f,-.066f,.004f},{.032f,.066f,.004f},
                    {0,.066f,.004f}},.0046f,b.nickel,16,.012f);
            k.pop();
        }
        k.pop();
        services(b,s);
    }
}

void equipment(Shop& b) {
    auto& k=b.k;
    std::array<Kit::Assembly,6> units;
    for(int type=0;type<2;type++) {
        k.begin();
        cardCage(b,type);
        units[type]=k.end();
        k.begin();
        junction(b,type);
        units[type+2]=k.end();
    }
    k.begin();
    cooling(b);
    units[4]=k.end();
    k.begin();
    for(int i=0;i<2;i++){
        k.push(tr(0,i*.199f-.0995f,0));
        supply(b,i);
        k.pop();
    }
    units[5]=k.end();
    k.begin();surround(b);auto shell=k.end();
    k.begin();upright(b);auto stile=k.end();
    k.begin();emergency(b);auto strip=k.end();
    // A central service aisle, with four independent racks on approach.
    constexpr int contents[][5]={
        {2,5,1,3,4},{4,3,0,5,1},{1,4,5,2,0},{5,1,3,4,2},
        {4,5,-1,0,2},{2,0,4,3,5},{1,4,0,5,3},{5,2,1,0,4}};
    constexpr const char* name[]={"L4   /   RELAY","L4   /   TRACK","L4   /   BUS A",
        "L4   /   SENSOR","L4   /   FLIGHT","L4   /   POWER","L4   /   OPTICS","L4   /   BUS B"};
    for(int i=-4;i<=3;i++){
        float x=i*pitch;
        k.push(tr(x,0,0));
        k.stamp(shell);
        if(i!=0)for(float side:{-1.f,1.f})
            k.box({side*.329f,0,-.032f},{.048f,.399f,.018f},b.frame,.002f);
        k.sign({-.056f,1.021f,.0151f},.197f,.028f,name[i+4],b.cream,b.ink);
        for(int j=-2;j<=2;j++){
            int id=contents[i+4][j+2];
            if(id>=0)k.stamp(units[id],tr(0,j*.4f,0));
        }
        k.push(face({0,0,2.346f},-Z));
        k.box({0,0,-.061f},{pitch,2.418f,.122f},b.frame,.009f);
        k.plate({0,0,.007f},{.766f,2.335f,.018f},.046f,b.chassis,.004f);
        k.screws({0,0,.0161f},.705f,2.238f,.014f,b.nickel);
        k.vent({0,-.825f,.0161f},.576f,.292f,14,b.steel);
        k.pop();
        k.pop();
    }
    for(int i=-4;i<=4;i++) {
        float x=(i-.5f)*pitch;
        float y=i%2?.068f:-.067f;
        k.stamp(stile,tr(x,0,0));
        for(float sign:{-1.f,1.f}){
            float h=y+sign*.43f;
            k.stamp(strip,tr(x,h,0));
            if(i>=-3&&i<=2){
                k.s.light({x,h,.102f},{13.8f,.24f,.065f},X*.038f,Y*.164f);
            }
        }
        constexpr const char* id[]={"RELAY","TRACK","DC BUS","SENSORS","AVIONICS",
                                     "FLIGHT","OPTICS","DC BUS","RETURN"};
        k.push(tr(x,y,0)*rz(pi*.5f));
        k.sign({0,0,.0141f},.23f,.052f,id[i+4],b.cream,b.ink);
        k.pop();
    }
    // End-wall returns, bringing the rack run into the pressure enclosure.
    for(float side:{-1.f,1.f}) {
        float x=(side*4.f-.5f)*pitch;
        k.push(face({x,0,1.166f},-side*X));
        k.box({0,0,-.286f},{2.464f,2.416f,.06f},b.frame,.009f);
        for(float s:{-1.f,1.f}){
            k.box({.802f*s,0,-.149f},{.797f,2.405f,.276f},b.chassis,.014f);
            k.plate({.802f*s,0,-.003f},{.745f,2.312f,.023f},.041f,b.grey,.004f);
            k.screws({.802f*s,0,.0086f},.67f,2.232f,.013f,b.nickel);
            k.vent({.802f*s,.619f,.0086f},.55f,.432f,14,b.chassis);
            k.stamp(stile,tr(s*.404f,0,0));
            k.stamp(strip,tr(s*.404f,.027f,0));
            k.box({0,1.104f*s,-.14f},{.762f,.215f,.296f},b.steel,.012f);
            k.vent({0,1.104f*s,.0081f},.589f,.151f,8,b.frame);
        }
        for(int j=-2;j<=2;j++)k.stamp(units[j+2],tr(0,j*.4f,0));
        k.pop();
    }
}

} // namespace

void recorder(Scene& s,int frame) {
    Kit k(s);
    Shop b{k};
    lighting(s,float(frame));
    equipment(b);
    drawer(b,float(frame));
}

} // namespace lantern
