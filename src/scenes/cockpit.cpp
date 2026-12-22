// LANTERN · Tug 9 / forward station
#include "shots.h"
#include "scenes/station.h"
#include "scenes/suit.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string_view>

namespace lantern {
namespace {

constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr float sides[]={-1.f,1.f};
using Label=std::string_view;

// Error in the tug's optical reference frame, metres. The head can move
// inside the craft without changing the rangefinder. Round only at the CRT.
struct Solution {
    V error;
    float closing;
};
Solution approach(float frame){
    constexpr float span=572-301;
    float u=std::max(0.f,(572-frame)/span);
    float sec=(frame-301)/30;
    float settle=1-smoothstep(301,552,frame);
    return {
        { settle*(1.11f*cosf(sec*.434f)-.17f*sinf(sec*1.11f)),
          settle*(.516f*cosf(sec*.69f)+.101f*sinf(sec*1.43f)),
          -(22.96f*u*u+1.36f*u) },
        frame>=572?0:(2*22.96f*u+1.36f)*(30/span)
    };
}

float impact(float f,float at,float rate){
    float t=std::max(f-at,0.f);
    return sinf(t*rate)*expf(-.198f*t);
}
struct Gaze {V p,aim;float roll;};
Gaze gaze(float frame){
    float t=(frame-301)/30;
    float turn=smoothstep(308,409,frame),lean=smoothstep(408,530,frame);
    float settle=smoothstep(559,598,frame);
    float kick=impact(frame,572,.468f)-.48f*impact(frame,584,.703f)+.38f*impact(frame,593,.733f);
    // The pilot looks across the director, leans toward the lock and
    // settles back against the belts. Small lateral corrections lag yaw.
    V eye{-.019f+.026f*turn-.011f*lean+.0035f*sinf(t*2.59f),
          -.003f-.008f*turn+.012f*lean+.0024f*sinf(1.9f*t)+.0017f*kick,
           .016f-.013f*turn-.013f*lean+.008f*settle-.0065f*kick+.0021f*sinf(3.26f*t)};
    V look{.038f-.046f*turn+.023f*lean+.0047f*sinf(1.79f*t),
           -.165f-.043f*turn+.043f*lean-.018f*settle-.0044f*kick+.0031f*cosf(2.59f*t),-1};
    float roll=rad(.94f-1.34f*turn+.51f*lean+.217f*sinf(t*1.19f)+.113f*kick);
    return {eye,eye+look,roll};
}

struct Deck {
    Kit& k;
    int hull,coal,petrol,umber,bone,rust,tangerine,grip,seal,iron,steel,bronze,ink,type,
        honey,ice,mint,idle,phosphor,trace,dim;
    explicit Deck(Kit& a):k(a){
        hull=k.paint({.135f,.153f,.157f},.47f,.41f,.3f);
        coal=k.paint({.039f,.049f,.064f},.43f,.31f,.24f);
        petrol=k.paint({.034f,.123f,.134f},.39f,.39f,.35f);
        umber=k.paint({.128f,.082f,.058f},.446f,.46f,.37f);
        bone=k.paint({.642f,.595f,.512f},.4f,.37f,.33f);
        rust=k.paint({.537f,.048f,.017f},.36f,.42f,.61f);
        tangerine=k.paint({.884f,.341f,.028f},.353f,.37f,.54f);
        grip=k.rubber({.035f,.041f,.048f},.604f,.83f);
        seal=k.rubber({.009f,.012f,.016f},.72f,.26f);
        iron=k.metal({.16f,.182f,.193f},.391f,.39f);
        steel=k.metal({.497f,.511f,.53f},.32f,.31f);
        bronze=k.metal({.477f,.247f,.109f},.344f,.39f);
        ink=k.plain({.011f,.015f,.019f});
        type=k.plain({.756f,.742f,.654f});
        honey=k.glow({4.7f,2.02f,.36f},{.46f,.225f,.041f});
        ice=k.glow({2.25f,3.68f,4.21f},{.19f,.32f,.39f});
        mint=k.glow({.385f,3.714f,1.94f},{.059f,.225f,.101f});
        idle=k.paint({.064f,.065f,.057f},.24f,.06f);
        phosphor=k.glow({.682f,2.194f,1.008f},{},CRT);
        trace=k.glow({.133f,.828f,.368f},{},CRT);
        dim=k.glow({.021f,.282f,.101f},{},CRT);
    }
};

// Instrument shop dimensions below are in millimetres.
void legend(Deck& d,V p,Label label,float h,float space,int finish=-1,float weight=.134f){
    float w=textWidth(label,h,.19f,weight);
    d.k.text(p+.104f*Z,label,h*std::min(1.f,space/std::max(.001f,w)),finish<0?d.type:finish,.19f,weight);
}

void pilotLamp(Deck& d,V p,int bulb,float r=5){
    Kit& k=d.k;
    k.push(tr(p)*scale(r));
    k.ring(Z*.163f,Z,1.36f,.894f,.336f,d.seal,24);
    k.ring(Z*.388f,Z,1.206f,.843f,.375f,d.steel,20,.071f);
    k.ring(Z*.521f,Z,.932f,.795f,.22f,d.iron,24);
    k.ellipsoid(Z*.515f,{.808f,.808f,.35f},bulb,20);
    k.pop();
}

void litKey(Deck& d,V p,float w,float h,int mat,Label glyph={}){
    Kit& k=d.k;
    k.push(tr(p));
    k.plate(Z*1.9f,{w,h,4},2.75f,d.seal,.84f,3);
    k.frame(Z*3.45f,{w-.8f,h-.8f,4.2f},2.66f,1.3f,d.iron,.39f,3);
    k.plate(Z*5.11f,{w-4.6f,h-4.6f,5.45f},1.91f,mat,.706f,4);
    if(!glyph.empty())legend(d,Z*7.84f,glyph,6,w-7,mat==d.grip||mat==d.coal?d.type:d.ink,.161f);
    k.pop();
}

void knob(Deck& d,V base,float r,float angle,int top,bool scaleMarks=true){
    Kit& k=d.k;
    k.push(tr(base)*scale(r));
    k.ring(Z*.053f,Z,1.067f,.33f,.132f,d.seal,32);
    k.ring(Z*.102f,Z,1.03f,.773f,.136f,d.steel,36,.028f);
    if(scaleMarks){
        for(int i=-7;i<=7;++i){
            k.push(rz(rad(i*17.f)));
            k.box({0,1.275f,.015f},{i%3==0?.092f:.046f,i%3==0?.265f:.16f,.02f},i?d.type:d.tangerine,.006f,1);
            k.pop();
        }
    }
    k.push(rz(angle));
    k.lathe({},Z,{{0,.055f},{.762f,.055f},{.898f,.186f},{.898f,.63f},
        {.846f,.738f},{.675f,.804f},{0,.804f}},d.grip,36,false);
    for(int i=0;i<22;i++){
        k.push(rz(i*tau/22));
        k.box({0,.892f,.443f},{.089f,.116f,.465f},d.iron,.03f,1);
        k.pop();
    }
    k.rod(Z*.778f,Z*.857f,.664f,top,32,.022f);
    k.plate({0,.532f,.875f},{.134f,.487f,.074f},.045f,d.type,.019f,3);
    k.rod(Z*.854f,Z*.882f,.232f,d.iron,24,.011f);
    k.box(Z*.887f,{.28f,.046f,.018f},d.seal,.006f,1);
    k.pop();
    k.pop();
}

void director(Deck& d,float frame){
    Kit& k=d.k;
    Solution s=approach(frame);
    // Hood opening 348 x 178. The trace is real luminous solid lettering.
    // Use a weakly reflecting anti-reflection cover with parallel faces.
    int field=k.glow({.0039f,.024f,.0125f},{},CRT);
    k.plate(-Z*1.75f,{359,191,3.5f},18,field,.631f,8);
    k.plate(Z*3.14f,{358,190,2.45f},18,k.glass({.99f,.999f,.99f},1.035f,.011f),.465f,8);
    auto rule=[&](float x,float y,float w,float h,int mat){
        k.box({x,y,.248f},{w,h,.202f},mat,.05f,1);
    };
    auto line=[&](float x,float y,Label str,float h,int mat,float weight=.14f,int align=0){
        k.text({x,y,.295f},str,h,mat,.213f,weight,1,align,.018f);
    };
    line(0,66,"LANTERN-4 / DECOM",18.45f,d.phosphor,.145f);
    rule(0,48,316,1.47f,d.trace);
    rule(-24,-16,1.25f,112,d.dim);
    for(float side:sides){
        rule(side*155,66,11,1.8f,d.trace);
        rule(side*159,61,1.8f,11,d.trace);
    }
    // Optical director, with a 1.0 m ring and a .5 m ring. Four brackets
    // contract with remaining travel until the docking gate fits inside.
    k.push(tr(-94,-17,0));
    for(float r:{18.f,36.f})k.ring(Z*.287f,Z,r+.571f,r-.571f,.206f,d.dim,72,.063f);
    for(int j=0;j<4;++j){
        k.push(rz(j*.5f*pi));
        k.arc(Z*.292f,Z,47.5f,.646f,rad(10),rad(80),d.trace,22,6);
        rule(31,0,43,1.37f,d.trace);
        for(int i=1;i<=5;i++){
            k.push(rz(i*pi/12));
            rule(45.8f,0,i==3?8.6f:4.5f,1.42f,d.trace);
            k.pop();
        }
        float gap=10.4f-12.6f*s.error.z/24.32f;
        rule(gap,gap-3,1.35f,7.24f,d.trace);
        rule(gap-3,gap,7.24f,1.35f,d.trace);
        k.pop();
    }
    k.ring(Z*.272f,Z,3.01f,1.73f,.21f,d.trace,20);
    V offset=36*V(s.error.x,s.error.y,0);
    V delta=36*(approach(frame+.5f).error-approach(frame-.5f).error)*V(1,1,0);
    k.push(tr(offset+Z*.52f),delta);
    rule(0,0,15,3.65f,d.phosphor);
    rule(0,0,3.65f,15,d.phosphor);
    k.pop();
    k.pop();
    // Fixed tabular positions prevent the units from drifting as digits roll.
    char range[16],closing[16];
    std::snprintf(range,sizeof(range),"%05.2f",-s.error.z);
    std::snprintf(closing,sizeof(closing),"%04.2f",s.closing);
    line(-7,33,"RANGE",9.7f,d.trace,.138f,-1);
    line(99,16,range,21.1f,d.phosphor,.145f,1);
    line(110,12,"M",13.74f,d.trace,.157f,-1);
    rule(71,-3,159,1.17f,d.dim);
    line(-7,-16,"CLOSING",9.7f,d.trace,.138f,-1);
    line(99,-34,closing,21.1f,d.phosphor,.145f,1);
    line(110,-38,"M/S",13.74f,d.trace,.157f,-1);
    rule(72,-54,158,1.17f,d.dim);
    line(-7,-69,frame>=593?"SECURE":frame>=572?"CONTACT":frame>=552?"ALIGNED":"APPROACH",10.4f,d.trace,.143f,-1);
    for(int i=0;i<3;++i){
        bool lit=frame>=(i==0?572:i==1?584:593);
        float x=99+21*i;
        k.frame({x,-69,.266f},{16,9,.293f},1.1f,1.17f,lit?d.trace:d.dim,.046f,3);
        if(lit)rule(x,-69,11,4.6f,d.phosphor);
    }
}

// Front of the phosphor is the datum. Display hood, bezel, mounting tray,
// key apron and the darker shoulders behind it are independently removable.
T binnacle(){return tr(0,-296,-752)*rx(rad(-19));}
void scope(Deck& d,float frame){
    Kit& k=d.k;
    k.push(binnacle());
    k.plate({0,-41,-93},{427,336,152},27,d.coal,11);
    // Below the key apron the equipment beam meets the footwell bulkhead.
    k.plate({0,-306,-91},{699,304,114},24,d.hull,11);
    k.plate({0,-271,-29},{376,158,14},15,d.iron,4.2f);
    k.plate({0,-271,-20},{367,151,8},14,d.coal,3);
    k.screws({0,-271,-16},338,127,5.6f,d.steel);
    k.vent({0,-253,-16},261,78,7,d.iron);
    k.sign({0,-320,-16},131,21,"COOLING  RETURN",d.bone,d.ink);
    k.plate({0,0,-31},{412,246,52},23,d.umber,6.5f);
    k.plate({0,0,-6},{406,240,11},23,d.seal,2.1f);
    k.frame({0,0,5},{404,237,18},24,22,d.umber,3.8f,8);
    k.frame({0,0,5.4f},{368,202,16},24,10,d.grip,2.4f,8);
    k.frame({0,0,11.3f},{358,190,6},22,5,d.iron,1.23f,8);
    k.screws({0,0,14},375,209,5.9f,d.steel);
    for(float side:sides){
        k.bolt({side*191,0,14},Z,5.25f,d.steel);
        // Triangular cast cheeks return from the shade to the bezel.
        k.push(tr(side*192,0,11)*ry(rad(-90)));
        k.extrude({},{{0,-85},{6,-85},{13,-72},{43,94},{35,109},{0,109}},14,d.coal,2.1f);
        k.pop();
        k.plate({side*195,-59,20},{12,28,10},2.6f,d.iron,1.43f);
        k.bolt({side*195,-59,25},Z,3.6f);
    }
    k.plate({0,111,22},{394,18,62},8.6f,d.coal,3.4f);
    k.plate({0,111,53},{371,12.3f,4.8f},5.2f,d.iron,1.63f);
    k.sign({0,111,55.4f},58,11.7f,"TUG 9",d.bone,d.ink,true,true);
    for(int i=0;i<3;i++)
        pilotLamp(d,{127.f+i*12,111,55.46f},frame>=(i==0?572:i==1?584:593)?d.mint:i==0?d.honey:d.idle,3.51f);
    legend(d,{-121,111,55.4f},"OPTICAL   /   04",6.25f,102);
    director(d,frame);
    k.plate({0,-157,-12},{376,82,32},17,d.hull,5.7f);
    k.plate({0,-155,6},{353,68,7},10,d.seal,2.1f);
    k.plate({0,-155,10},{347,62,6},9,d.petrol,1.46f);
    k.screws({0,-155,13},332,46,3.2f);
    for(float side:sides){
        knob(d,{side*132,-150,13},14,side>0?-.49f:.64f,d.coal);
        legend(d,{side*132,-174,13},side<0?"GAIN":"FOCUS",6.3f,46);
    }
    k.frame({0,-153,14.8f},{210,43,5},6,2.3f,d.iron,.7f);
    constexpr Label keys[]={"NAV","RCS","DOCK","BUS","TEST"};
    for(int i=0;i<5;++i)
        litKey(d,{(i-2)*40.f,-153,13},37,29,i==2?d.honey:i==4?d.bone:d.coal,keys[i]);
    k.pop();
}

void toggle(Deck& d,V p,Label name,bool up,bool live,int tip){
    Kit& k=d.k;
    k.push(tr(p));
    legend(d,Y*25,name,6.55f,29);
    pilotLamp(d,-Y*24,live?(up?d.honey:d.mint):d.idle,4.48f);
    k.rod({},Z*2,10,d.seal,24);
    k.ring(Z*2.7f,Z,9.43f,5,3.27f,d.steel,6,.64f);
    k.ring(Z*4.59f,Z,7,4.9f,1.74f,d.bronze,20,.36f);
    k.ellipsoid(Z*5,{6.43f,6.43f,5.32f},d.grip,18);
    k.push(tr(0,0,5)*rx(rad(up?-32:32)));
    k.cone(Z*2,Z*15,3.44f,2.81f,d.steel,16);
    k.cone(Z*14,Z*26,3.34f,4.53f,tip,16,.671f);
    k.rod(Z*25,Z*27,4.411f,d.iron,16,.51f);
    k.pop();
    k.pop();
}

void release(Deck& d,V base){
    Kit& k=d.k;
    k.push(tr(base));
    k.plate(Z*3,{73,89,6},7,d.seal,1.7f);
    k.plate(Z*6,{69,85,5},6,d.rust,1.2f);
    k.screws(Z*8.5f,57,73,3.35f);
    k.plate(Z*9,{22,54,4},6,d.iron,1.2f);
    k.plate(Z*11,{14,50,2},6,d.seal,.7f);
    legend(d,{0,33,8.5f},"RELEASE",7.6f,46);
    k.hazard({0,-34,8.5f},43,8,d.tangerine,d.ink,10);
    // Two bent rails and a transverse hinge protect the split red handle.
    for(float s:sides){
        float x=25*s;
        for(float y:{-24.f,24.f})
            k.ring({x,y,12},Z,5.32f,2.64f,8,d.iron,20);
        k.pipe({{x,-24,9},{x,-24,47},{x,24,47},{x,24,9}},3.16f,d.tangerine,12,8);
        k.plate({s*10,0,16},{6,23,14},2.36f,d.iron,1.8f);
        k.bolt({s*14,0,18},s*X,4,d.steel);
    }
    k.rod({-14,0,18},{14,0,18},4.34f,d.steel);
    k.push(tr(0,0,18)*rx(rad(34)));
    k.box({0,0,13},{10,6,24},d.steel,1.32f);
    k.plate({0,0,25},{36,13,14},5,d.rust,1.94f);
    k.plate({0,0,31},{29,8,3},3,d.bone,1.1f);
    k.pop();k.pop();
}

void airMeter(Deck& d,V p){
    Kit& k=d.k;
    k.push(tr(p));
    k.plate(Z*3,{82,84,7},8,d.iron,2);
    k.plate(Z*7,{78,80,6},7,d.umber,1.7f);
    k.screws(Z*10,65,67,3.47f);
    k.ring(Z*13,Z,34.5f,29.54f,9,d.seal,56);
    k.ring(Z*17.21f,Z,33.8f,30.29f,3.45f,d.steel,56,.75f);
    k.rod(Z*9,Z*12,30,d.bone,52);
    // Ten-degree references would put the needle through the numbers.
    // Put the values beyond the scale and calibrate in 5 kPa steps.
    auto bearing=[](float kPa){return rad((90-kPa)*2.4f);};
    k.arc(Z*12.18f,Z,18.34f,.29f,rad(18),rad(162),d.ink,48);
    k.arc(Z*12.35f,Z,18.54f,.98f,rad(42),rad(90),k.plain({.032f,.32f,.106f}),21);
    k.arc(Z*12.35f,Z,18.54f,.98f,rad(138),rad(162),d.rust,12);
    constexpr Label labels[]={"60","80","100","120"};
    for(int i=0;i<=12;i++){
        T axis=rz(bearing(60+5*i));
        if(i%4==0)legend(d,axis*V(0,23.66f,12),labels[i/4],3.91f,9.68f,d.ink,.148f);
        k.push(axis);
        k.box({0,15.65f,12.34f},{i%4?.66f:1.02f,i%4?2.82f:4.38f,.59f},d.ink,.12f,1);
        k.pop();
    }
    legend(d,{0,-10,12},"kPa",5.84f,31,d.ink);
    legend(d,{0,-19,12},"CABIN",5.31f,31,d.ink);
    k.push(rz(bearing(100)));
    k.extrude({0,0,14.45f},{{-2,-5},{2,-5},{.42f,16},{-.42f,16}},1.32f,d.rust,.21f);
    k.pop();
    k.rod(Z*13,Z*15.37f,4.4f,d.iron,18);
    k.bolt(Z*15.37f,Z,2,d.steel);
    k.rod(Z*16.85f,Z*18.54f,30,d.k.glass({.976f,.99f,.984f},1.18f,.025f),48);
    k.pop();
}

// Both terraces bolt to the same equipment beam. The handed banks put
// attitude trim to starboard and linear translation to port.
void wings(Deck& d){
    Kit& k=d.k;
    for(float side:sides){
        bool right=side>0;
        k.push(tr(side*207,-313,-771)*ry(-side*rad(26))*rx(rad(-19)));
        k.plate({side*184,-37,-79},{383,310,139},22,d.coal,8);
        k.plate({side*180,-28,-11},{357,284,19},15,d.seal,3);
        k.plate({side*180,-27,-5},{352,277,10},13,d.hull,2.3f);
        k.box({side*181,104,7},{354,19,19},d.coal,5);
        k.box({side*181,107,16},{328,3,3},d.iron,.87f);
        for(float x:{14.f,178.f,343.f})
            k.bolt({x*side,103,16},Z,4.7f,d.steel);
        for(float y:{-148.f,83.f}){
            k.bolt({side*12,y,0},Z,4.29f);
            k.bolt({side*348,y,0},Z,4.29f);
        }
        k.plate({side*94,39,3},{144,105,8},9,d.seal,2.1f);
        k.plate({side*94,39,8},{140,99,6},8,right?d.umber:d.petrol,1.94f);
        k.screws({side*94,39,11},125,83,3.64f,d.steel);
        legend(d,{side*94,74,11},right?"ATTITUDE":"TRANSLATE",8.04f,101);
        knob(d,{side*63,27,11},19.4f,side*.422f,d.coal);
        knob(d,{side*125,27,11},19.4f,-side*.77f,d.bone);
        legend(d,{side*63,-1,11},right?"YAW":"LAT",5.42f,35);
        legend(d,{side*125,-1,11},right?"ROLL":"VERT",5.42f,35);
        k.plate({side*253,42,4},{162,99,9},10,d.seal,1.6f);
        k.plate({side*253,42,9},{157,93,7},8,right?d.petrol:d.umber,1.85f);
        k.screws({side*253,42,12.5f},142,79,3.41f,d.steel);
        constexpr Label names[2][4]={{"RCS","TRIM","FINE","AUX"},{"LOCK","AUTO","REAR","BUS"}};
        for(int i=0;i<4;i++){
            float x=side*(200+35*i);
            bool up=right?i!=2:i!=3;
            toggle(d,{x,42,12.5f},names[right][i],up,i!=2||!right,i?d.grip:d.bone);
        }
        // Adjacent equipment slots are deliberately different. One contains
        // the cabin gauge and the other a mechanical disconnect.
        if(right)release(d,{side*220,-57,0});
        else airMeter(d,{side*220,-57,0});
        k.vent({side*299,-65,0},65,102,11,d.iron);
        k.plate({side*91,-59,4},{136,79,9},8,d.coal,1.35f);
        k.screws({side*91,-59,8.5f},122,65,3.2f,d.steel);
        k.sign({side*91,-39,8.5f},99,22,right?"LATCH BUS":"RCS FEED",d.bone,d.ink,true,true);
        for(int i=0;i<3;++i)
            litKey(d,{side*(53+38*i),-73,8.5f},32,29,i==0?d.honey:d.grip,i==0?"A":i==1?"B":"C");
        k.vent({side*92,-129,0},131,44,4,d.iron);
        // Return loom passes through clamped margin and plugs into the
        // lower avionics tray. Each run enters a separate strain relief.
        for(int i=0;i<3;i++){
            float y=-140.f+i*10,off=side*i*10;
            k.cable({{side*326,y,-1},{side*326,y,20},{side*188+off,y,20},
                     {side*165+off,y+24,19},{side*165+off,-93,-3}},
                    3.08f,i==0?d.seal:i==1?d.rust:d.bone,d.steel,59,10.9f);
        }
        k.pop();
    }
}

struct StickPose {float roll,pitch;};
StickPose command(float at,float side){
    float t=(at-301)/30,free=1-smoothstep(520,561,at);
    float strike=impact(at,572,.51f)-.48f*impact(at,584,.64f)+.46f*impact(at,593,.74f);
    if(side>0)return {
        rad(-1.3f+free*(2.26f*cosf(t*1.311f)-1.1f*sinf(t*2.617f))+.146f*strike),
        rad(-1.2f+free*(2.46f*sinf(t*.934f)-.97f*cosf(t*2.1f))-.31f*strike)
    };
    return {
        rad(1.1f+free*(-3.24f*cosf(t*.784f)+1.32f*sinf(t*1.665f))-.095f*strike),
        rad(1.8f+free*(2.93f*sinf(t*1.4f)+.76f*cosf(t*3.14f))-.42f*strike)
    };
}

void stickTop(Deck& d,float side){
    Kit& k=d.k;
    // Index-side trigger. The hinge and spoon sit forward of the closed
    // knuckles. A low plunger is reachable by rolling the thumb upwards.
    k.plate({0,79,1},{53,30,56},10,d.iron,4);
    k.plate({0,83,2},{54,25,55},9,d.coal,4);
    for(float s:sides){
        k.plate({s*13.6f,77,-29},{8,24,22},3,d.grip,2.8f);
        k.bolt({s*17.6f,76,-32},s*X,4,d.steel);
    }
    k.rod({-16,76,-32},{16,76,-32},4.07f,d.steel);
    k.push(tr(0,0,0)*ry(rad(-90)));
    k.extrude({},{{-28,82},{-29,70},{-45,57},{-52,41},{-57,41},{-53,61},{-40,81}},17,d.rust,1.67f);
    k.pop();
    k.push(tr(0,85,17)*rx(rad(-31)));
    k.plate({}, {51,25,19},7,d.iron,3.3f);
    k.plate(Z*8,{44,23,10},5.8f,d.grip,2.38f);
    k.plate(Z*13,{34,16,6},4.4f,side>0?d.ice:d.honey,1.86f);
    legend(d,Z*16,side>0?"RATE":"BIAS",6.14f,25,d.ink,.169f);
    k.pop();
    for(float s:sides){
        k.bolt({s*26.7f,81,1},s*X,4.63f,d.steel);
        k.ring({s*27.8f,81,1},s*X,6.29f,5.41f,2.21f,d.bronze,20);
    }
}

// The pedestal is fixed. The outer fork rolls in the pedestal, the pitch
// axis moves inside that fork. The glove shares the shaft's exact pose.
void controller(Deck& d,float frame,float side){
    constexpr float radius=21,reach=173;
    Kit& k=d.k;
    V pivot{side*211,-379,-577};
    k.push(tr(pivot));
    k.push(rx(rad(-90)));
    k.plate({0,0,-68},{179,334,89},18,d.hull,9);
    k.plate({0,0,-24},{163,218,12},16,d.iron,4.3f);
    k.plate({0,0,-18},{154,211,9},15,d.coal,3);
    k.screws({0,0,-13.5f},134,185,5.9f,d.steel);
    k.sign({0,-86,-13.5f},91,26,side>0?"R  /  ROT":"L  /  LIN",d.bone,d.ink,true,true);
    k.pop();
    k.rod(-Y*14,-Y*5,71,d.seal,48);
    k.ring(-Y*4,Y,69,54,11,d.iron,56,2);
    k.ring(Y*1.56f,Y,62,51,7,d.petrol,52,1.45f);
    for(int j=0;j<8;++j){
        k.push(ry(tau*(j+.5f)/8));
        k.bolt({0,1.6f,64.3f},Y,3.22f,d.steel);
        k.pop();
    }
    k.rod(-Z*60,Z*60,8.78f,d.steel,20);
    k.ring(Z*54,Z,13.7f,7.4f,7,d.bronze,20);
    StickPose a=command(frame,side),b=command(frame-.5f,side),c=command(frame+.5f,side);
    k.push(rz(a.roll),{},Z*(c.roll-b.roll));
    k.ring({},Y,48,34,18,d.iron,40,2);
    k.rod(-X*54,X*54,8.41f,d.iron,20);
    for(float s:sides){
        k.ring(X*(47*s),X,12.35f,7.86f,9,d.bronze,24);
        k.bolt(X*(52*s),X*s,6.3f,d.steel);
    }
    k.push(rx(a.pitch),{},X*(c.pitch-b.pitch));
    k.sphere(Y*8,28,d.iron,32);
    k.rod(Y*10,Y*235,14.8f,d.steel,32);
    std::vector<XY> boot{{15,4},{48,4},{51,6},{51,11},{49,13}};
    for(int i=0;i<5;i++){
        float r=46-4.36f*i,y=14+9*i;
        boot.insert(boot.end(),{{r-4,y},{r,y+2},{r+1,y+4},{r,y+6},{r-5,y+8}});
    }
    boot.insert(boot.end(),{{23,61},{21,69},{15,69}});
    k.lathe({},Y,boot,d.grip,44);
    k.ring(Y*63,Y,25,14,9,d.iron,36);
    k.ring(Y*69,Y,23,14,5,d.bronze,32);
    k.rod(Y*68,Y*106,19,d.grip,32);
    for(int i=0;i<6;i++)
        k.ring(Y*(74+5*i),Y,21.8f,18,3.42f,d.grip,36,1.05f);
    k.ring(Y*106,Y,25.55f,16,6,d.iron,40,1.6f);
    k.push(tr(Y*reach));
    k.rod(-Y*66,Y*66,radius,d.grip,56,1.9f);
    stickTop(d,side);
    // Convert the fixed elbow back into the moving hand space. A derivative
    // of that inverse pose counter-rotates the sleeve over the shutter.
    auto elbow=[&](StickPose pose){
        V root=V{side*267,-246,-153}-pivot;
        return (rx(-pose.pitch)*rz(-pose.roll))*root-Y*reach;
    };
    SuitMotion m;
    m.rootVelocity=.001f*(elbow(c)-elbow(b));
    k.push(scale(1000));
    suitGrip(k,side>0,elbow(a)*.001f,{},Y,.001f*radius,1,Z,m);
    k.pop();
    k.pop();
    k.pop();
    k.pop();
    k.pop();
}

// The sealing face is pitched aft as it rises. A wide foot transfers load
// to the sill, with a narrower compression strip following each glass edge.
void web(Deck& d,float side,bool outer){
    Kit& k=d.k;
    float foot=outer?963:578,crown=outer?799:293;
    float angle=atan2f(foot-crown,486);
    float length=486/cosf(angle);
    float bottom=outer?51:35,top=outer?38:26;
    k.push(tr(side*foot,0,0)*rz(side*angle));
    auto rib=[&](float b,float t,float depth,float z,int mat,float bevel){
        k.extrude({0,0,z},{{-b,-23},{b,-23},{t,length+23},{-t,length+23}},depth,mat,bevel);
    };
    rib(bottom-9,top-8,38,-43,d.seal,4);
    rib(bottom,top,55,-2,d.coal,5);
    rib(bottom-5,top-5,19,26,d.iron,3);
    rib(bottom-8,top-8,12,37,d.hull,2.5f);
    float k1=atan2f(bottom-top,length);
    for(float s:sides){
        k.push(tr(s*(bottom-3),0,34)*rz(s*k1));
        k.box({0,length*.5f,0},{2.56f,length,4},d.steel,.84f);
        k.pop();
    }
    // A recessed centre spine carries the brow supply and return cable.
    k.box({side*8,length*.48f,44},{18,length*.87f,4.6f},d.seal,1.35f);
    for(float offset:{4.f,12.f}){
        float x=side*offset;
        k.cable({{x,68,39},{x,82,52},{x,length-39,52},{x,length-25,40}},3.61f,
                offset<8?d.seal:d.bronze,d.iron,0,8.1f);
    }
    for(int i=0;i<7;i++){
        float y=length*(.237f+.109f*i);
        k.bolt({-side*10,y,43},Z,6.16f,d.steel);
        if(i==1||i==4||i==6){
            k.plate({8*side,y,55.7f},{21,10,3.56f},2.58f,d.steel,1.02f);
            k.box({-2.52f*side,y,49},{4,10,13},d.iron,1.1f);
            k.box({18*side,y,49},{3,10,13},d.iron,.97f);
        }
    }
    k.extrude({0,0,36},{{-bottom-12,-14},{bottom+12,-14},{bottom+12,19},
                         {bottom-9,47},{-bottom+8,47},{-bottom-12,22}},18,d.iron,2.9f);
    k.plate({0,length-18,44},{top*2+7,48,16},6,d.iron,2.12f);
    for(float s:sides)
        k.bolt({s*(top-9),length-30,52},Z,5.7f,d.steel);
    k.pop();

    // Splayed post shoe. Its horizontal toe bears on the coaming. A pair
    // of screws remains accessible either side of the rising wire chase.
    float toe=bottom+28,lean=tanf(angle);
    k.push(tr(side*foot,0,0)*scale(side,1,1));
    k.extrude({0,0,6},{{-toe,2},{toe,2},{toe,33},{toe-8,45},
                 {bottom-lean*74,74},{-bottom-lean*74,74},
                 {-toe-11,51},{-toe-11,17}},61,d.coal,3.6f);
    // The fastening face rises clear of the removable deck lids. Bring
    // the harness out from behind its neck before the first cable saddle.
    float cx=-91*lean,neck=bottom+11;
    k.extrude({0,0,44},{{-toe-4,22},{toe-9,22},{toe-9,44},
                 {cx+neck,76},{cx+neck,97},{cx+neck-9,107},
                 {cx-neck+9,107},{cx-neck,97},{cx-neck,73},{-toe-9,32}},24,d.iron,3.3f);
    k.plate({cx,91,57},{2*neck-8,25,6},5,d.hull,1.6f);
    for(float s:sides)k.bolt({cx+(neck-15)*s,91,60},Z,6.4f,d.steel);
    k.hazard({cx,91,60},2*neck-54,12,d.tangerine,d.ink,10);
    k.pop();
}

// Each light has its own pressure seat. The same four radiused corners
// drive the glass, D seals, outside shoulder and screwed inside clamp.
// Section coordinates are distance INTO the aperture, then distance aft.
struct Aperture {
    struct Node {
        V edge,in;
        V at(float q,float z)const{return edge+q*in+z*Z;}
    };
    static constexpr int intervals=12;
    static constexpr float radius=40;
    std::vector<Node> rim;
    explicit Aperture(std::array<V,4> corner){
        for(int i=0;i<4;i++){
            V p=corner[i];
            V a=norm(cross(Z,p-corner[(i+3)%4]));
            V b=norm(cross(Z,corner[(i+1)%4]-p));
            V ctr=p+(a+b)*(radius/(1+dot(a,b)));
            float sweep=atan2f(cross(a,b).z,dot(a,b));
            for(int j=0;j<=intervals;j++){
                V inward=rz(sweep*j/intervals)*a;
                rim.push_back({ctr-inward*radius,inward});
            }
        }
    }
    // Sweep one facet all the way around the corner including the straight
    // runs. Split the normals across the cross-section, smooth around the arc.
    void skin(Shape& m,XY a,XY b,int mat,float curvature=0,float ao=1)const{
        int first=int(m.vertices.size()),count=int(rim.size());
        for(auto& p:rim){
            V normal=norm(p.in*(b.y-a.y)-Z*(b.x-a.x));
            m.vert(p.at(a.x,a.y),normal,curvature,ao);
            m.vert(p.at(b.x,b.y),normal,curvature,ao);
        }
        for(int i=0;i<count;i++){
            int u=first+2*i,v=first+2*((i+1)%count);
            m.quad(u,u+1,v+1,v,mat);
        }
    }
    void band(Kit& k,int mat,std::initializer_list<XY> path,float ao=1)const{
        Shape m;
        XY prev=*(path.end()-1);
        for(auto p:path){
            bool edge=prev.x!=p.x&&prev.y!=p.y;
            skin(m,prev,p,mat,edge?.86f:.08f,ao);
            prev=p;
        }
        k.mesh(std::move(m));
    }
    void pane(Kit& k,int sheet,int edge)const{
        Shape m;
        // The polished bevel is outside the anti-reflection coating. It is
        // allowed to pick up a thin reflection without veiling the target.
        XY cut[]={{26,-53},{22,-55.5f},{1,-55.5f},{0,-56.5f},
                  {0,-66.5f},{1,-67.5f},{22,-67.5f},{26,-70}};
        for(int i=1;i<8;i++)skin(m,cut[i-1],cut[i],edge,.3f);
        for(float s:sides){
            float z=-61.5f+s*8.5f;
            V mid{};
            int first=int(m.vertices.size()),count=int(rim.size());
            for(auto& p:rim){
                V q=p.at(26,z);mid+=q;
                m.vert(q,Z*s);
            }
            int centre=m.vert(mid/float(count),Z*s);
            for(int i=0;i<count;i++){
                int u=first+i,v=first+(i+1)%count;
                if(s>0)m.tri(centre,u,v,sheet);
                else m.tri(centre,v,u,sheet);
            }
        }
        k.mesh(std::move(m));
    }
    void clampBolts(Deck& d)const{
        Kit& k=d.k;
        auto pair=[&](Node p){
            // Screwed into the seat, outside the cut edge of the glass.
            V inside=p.at(-7,-24),outside=p.at(-7,-86);
            k.ring(inside+.8f*Z,Z,6.9f,3.6f,2.1f,d.iron,20,.42f);
            k.bolt(inside+1.86f*Z,Z,4.61f,d.steel);
            k.bolt(outside,-Z,5.08f,d.iron);
        };
        for(int i=0;i<4;i++){
            int p=i*(intervals+1);
            pair(rim[p+intervals/2]);
            auto a=rim[p+intervals],b=rim[(p+intervals+1)%rim.size()];
            int count=std::max(1,int(std::ceil(len(b.edge-a.edge)/94)));
            for(int j=0;j<count;j++)
                pair({mix(a.edge,b.edge,(j+.5f)/count),a.in});
        }
    }
    void webs(Deck& d)const{
        // The curved flange and a pair of straight frame members leave
        // a spandrel outside each corner. A solid, fitted web reaches the
        // intersection of their offset lines. Its two ends lap behind the
        // post and sill or header, and its arc laps under the pressure seat.
        constexpr float root=36,lap=24;
        for(int i=0;i<4;++i){
            int j=i*(intervals+1);
            Node a=rim[j],b=rim[j+intervals];
            V centre=a.at(radius,0);
            V bisector=norm(a.in+b.in);
            float cosine=dot(a.in,bisector);
            V tip=centre-bisector*((radius+root)/cosine);
            std::vector<XY> outline;
            auto add=[&](V v){outline.push_back({v.x,v.y});};
            add(tip);
            add(a.at(-root,0));
            for(int step=0;step<=intervals;step++)add(rim[j+step].at(-lap,0));
            add(b.at(-root,0));
            d.k.extrude({0,0,-59},outline,42,d.coal,2.2f);
            // A fitted pin runs through the widest part of the lower centre
            // and acute side corners, clear of the pane and clamping bolts.
            float visible=(radius+10)/cosine-(radius+31);
            if(visible>14){
                V p=centre-bisector*(radius+31+visible*.5f);
                d.k.ring(p-37*Z,Z,7,3.6f,2.5f,d.iron,20,.54f);
                d.k.bolt(p-35.75f*Z,Z,5.08f,d.steel);
                d.k.bolt(p-80*Z,-Z,5.05f,d.iron);
            }
        }
    }
};

void glazing(Deck& d){
    Kit& k=d.k;
    int window=k.mat({{.997f,.999f,1},.008f,0,0,{},GLASS,.041f,1,1.0075f});
    int edge=k.mat({{.71f,.927f,.882f},.020f,0,0,{},GLASS,.09f,1,1.46f});
    // Raise the seat above the anti-glare pad. A single profiled sill
    // carries its three independent inserts and bottoms out on the beam.
    k.box({0,19,-41},{1930,55,82},d.coal,6);
    k.box({0,41,-25},{1908,17,42},d.hull,3.6f);
    k.box({0,453,-49},{1691,58,72},d.coal,6);
    auto jamb=[](float y,bool outer,float side){
        float u=y/486;
        float x=outer?mix(963,799,u):mix(578,293,u);
        float half=outer?mix(51,38,u):mix(35,26,u);
        float run=(outer?164.f:285.f)/486;
        return x+side*(half+11)*sqrtf(1+run*run);
    };
    for(int wing:{0,1,-1}){
        auto pair=[&](float y){
            float a=wing?jamb(y,false,1):-jamb(y,false,-1);
            float b=wing?jamb(y,true,-1):jamb(y,false,-1);
            if(wing<0){std::swap(a,b);a=-a;b=-b;}
            return std::array<V,2>{V(a,y,0),V(b,y,0)};
        };
        auto low=pair(54),high=pair(409);
        Aperture a({low[0],low[1],high[1],high[0]});
        a.webs(d);
        // Recessed backing channel and the forward flange take the load.
        a.band(k,d.iron,{{-31,-76},{-4,-76},{-2,-74},{-2,-48},
                         {-4,-45},{-29,-45},{-31,-47}},.86f);
        a.band(k,d.hull,{{-23,-86},{12,-86},{16,-82},{16,-76},
                         {14,-74},{-24,-74},{-26,-76},{-26,-83}});
        a.pane(k,window,edge);
        // The D sections are trapped under both lips with two proud beads.
        a.band(k,d.seal,{{-4,-74},{17,-74},{18,-76},{20,-76},{21,-74},
                         {21,-70},{19,-67.5f},{0,-67.5f},{-4,-70}},.84f);
        a.band(k,d.grip,{{0,-55.5f},{19,-55.5f},{21,-54},{21,-48},
                         {20,-46},{18,-45},{16,-45},{15,-47.5f},
                         {-3,-47.5f},{-4,-52}},.84f);
        a.band(k,d.iron,{{-17,-47.5f},{14,-47.5f},{16,-45.5f},{16,-42},
                         {13,-39},{9,-39},{6,-35},{6,-28},{3,-24},
                         {-16,-24},{-19,-27},{-19,-45}});
        // Replaceable narrow bearing strip on the aft face of the clamp.
        a.band(k,d.bronze,{{7,-39},{12,-39},{12,-37.7f},{11,-36.7f},
                           {8,-36.7f},{7,-37.7f}});
        a.clampBolts(d);
    }
}

// Side repeater meters sit on the top of each instrument lid, above
// the pilot's wrists. The two circuits carry propellant and battery status.
void repeater(Deck& d,float side){
    Kit& k=d.k;
    k.push(tr(side*453,-153,-711)*ry(rad(-26*side)));
    k.plate({0,-17,-27},{195,9,79},4,d.iron,2.5f);
    k.plate({0,0,-25},{184,41,61},7,d.coal,4.1f);
    k.plate({0,0,5},{177,36,6},6,d.iron,1.85f);
    k.plate({0,0,9},{171,32,5},4.5f,d.petrol,1.31f);
    k.screws(Z*11.5f,158,21,3.6f,d.steel);
    k.sign({side*44,0,11.5f},57,20,side>0?"BUS  2":"RCS",d.bone,d.ink,true,true);
    k.plate({-side*32,0,14},{82,21,6},4,d.seal,1.2f);
    for(int i=0;i<7;i++){
        float x=side*(1-11*i);
        int bulb=i<(side>0?5:4)?d.honey:d.idle;
        k.plate({x,0,17},{8.6f,13.4f,4},1.64f,bulb,1.36f,3);
    }
    k.box({0,17,14},{174,5,24},d.coal,1.29f);
    k.cable({{side*88,3,-19},{side*110,3,-19},{side*114,3,-51},
             {side*114,-18,-51}},4.26f,d.seal,d.steel,63,10);
    k.pop();
}

void sill(Deck& d){
    Kit& k=d.k;
    // Deck beam, weather seals, maintenance lids and demister outlets.
    k.box({0,-354,-1042},{1970,284,155},d.coal,17);
    k.box({0,-207,-1038},{1950,17,108},d.iron,4);
    k.box({0,-196,-1053},{1950,12,20},d.seal,4.1f);
    k.box({0,-202,-998},{1940,20,26},d.hull,3.1f);
    k.box({0,-368,-931},{1424,271,104},d.coal,9.5f);
    k.box({0,-404,-832},{1301,205,125},d.hull,11);
    k.plate({0,-641,-1023},{1938,403,90},34,d.coal,10);
    for(float side:sides){
        repeater(d,side);
        // Inboard tapered deck lid flows into the cheek of the CRT.
        k.push(tr(0,-193,0)*rx(rad(-90)));
        k.push(scale(side,1,1));
        k.extrude({},{{182,805},{600,601},{726,610},{809,1005},{182,1005}},29,d.iron,5);
        k.extrude(Z*16,{{188,817},{604,614},{716,626},{796,990},{188,990}},10,d.hull,3);
        k.extrude(Z*22,{{207,826},{551,658},{634,679},{649,968},{207,968}},5,d.grip,1.75f);
        k.vent({371,928,25},264,68,6,d.iron);
        k.vent({702,825,21},72,218,21,d.coal);
        k.screws({371,929,25},305,67,5.04f);
        k.box({450,833,26},{382,5,5},d.seal,1.36f);
        k.pop();
        k.pop();
        k.push(tr(side*711,-331,-751)*ry(-side*rad(61)));
        k.plate({}, {545,244,181},26,d.coal,13);
        // Duct access below the vent bay. Its return closes the rear of
        // the angled wing where it meets the lower footwell bulkhead.
        k.plate({0,-269,-22},{592,350,196},24,d.coal,12);
        k.plate({0,-195,74},{523,143,12},12,d.seal,2.3f);
        k.plate({0,-195,82},{509,134,12},11,d.hull,3.1f);
        k.screws({0,-195,88},482,108,5.7f,d.steel);
        for(float y:{-159.f,-229.f}){
            k.plate({0,y,90},{414,13,9},6,d.coal,2.45f);
            k.plate({0,y+2,95},{392,3,3},1,d.iron,.79f);
        }
        k.plate(Z*91,{493,198,13},23,d.iron,3);
        k.plate(Z*99,{475,180,8},19,d.hull,2);
        k.screws(Z*103,446,154,6.76f);
        k.vent({0,-13,103},242,93,7,d.coal);
        k.sign({0,55,103},133,27,side>0?"02   /   ELEC":"01   /   AIR",d.bone,d.ink,true,true);
        for(float s:sides){
            k.plate({s*175,0,106},{71,101,8},12,d.grip);
            for(int i=-1;i<=1;i++)
                litKey(d,{s*175,i*29.f,110},49,25,i==0?d.honey:d.idle);
        }
        k.pop();
        k.push(tr(side*596,-209,-939));
        k.plate({0,0,0},{109,44,98},8,d.iron,5);
        k.screws({0,0,49},80,27,5.2f,d.steel);
        k.pop();
    }
    k.box({0,-241,-925},{443,79,221},d.coal,11);
    k.push(tr(0,-201,-934)*rx(rad(-90)));
    k.plate({},{364,114,17},15,d.hull,3.1f);
    k.screws(Z*8.5f,332,85,5.75f);
    k.vent(Z*8.5f,258,72,6,d.coal);
    k.pop();
}

void workLight(Deck& d,float side){
    Kit& k=d.k;
    k.push(tr(side*219,158,-817)*rx(rad(25)));
    k.plate({0,0,-18},{168,65,66},13,d.iron,5);
    k.plate(Z*14,{161,56,15},10,d.coal,3);
    k.frame({0,-3,22},{139,37,12},9,5.6f,d.steel,2.23f);
    k.plate({0,-3,22},{130,28,9},6,k.glow({6.2f,3.47f,1.15f},{.62f,.35f,.13f}),2);
    for(int j=-2;j<=2;j++)k.box({j*22.f,-3,30},{3.3f,36,6},d.iron,1.22f);
    k.screws(Z*21.5f,146,30,4.36f,d.steel);
    k.box({0,15,29},{136,8,26},d.coal,2.4f);
    k.pop();
}
void brow(Deck& d,float frame){
    Kit& k=d.k;
    k.box({0,241,-914},{1768,125,136},d.coal,11);
    k.box({0,183,-941},{1534,24,97},d.seal,4.6f);
    k.box({0,185,-897},{1476,19,24},d.iron,3.8f);
    k.plate({0,221,-864},{712,134,111},21,d.hull,8);
    k.plate({0,209,-807},{692,92,13},14,d.coal,3);
    k.screws({0,209,-800.5f},669,68,5.62f);
    k.plate({0,186,-812},{246,85,65},14,d.iron,4.27f);
    k.plate({0,186,-779},{238,76,9},11,d.seal,2.3f);
    k.plate({0,186,-773},{231,71,8},10,d.petrol,2);
    k.screws({0,186,-769},212,50,3.26f,d.steel);
    constexpr Label state[]={"GUIDE","SEAT","JAW A","JAW B"};
    for(int i=0;i<4;i++){
        bool latched=frame>=(i==0?552:i==1?572:i==2?584:593);
        litKey(d,{(i-1.5f)*48,172,-769},46,26,latched?d.mint:i?d.grip:d.honey,state[i]);
    }
    legend(d,{0,200,-769},"CAPTURE",8,109);
    for(float side:sides){
        workLight(d,side);
        k.push(tr(side*504,207,-862));
        k.plate({},{269,80,79},11,d.hull,5);
        k.plate(Z*40,{256,69,11},8,d.iron,2.63f);
        k.screws(Z*45.5f,237,52,4.6f,d.steel);
        k.vent({side*45,0,45.5f},113,39,4,d.coal);
        for(int j=0;j<3;j++)
            litKey(d,{-side*(35+j*29),0,45.5f},25,32,j==1?d.honey:d.grip);
        k.pop();
        k.cable({{side*370,210,-898},{side*350,179,-866},{side*320,165,-863},
                 {side*292,165,-875}},6.35f,d.seal,d.steel,49,16);
    }
}

void canopy(Deck& d,float frame){
    Kit& k=d.k;
    sill(d);
    k.push(tr(0,-225,-1050)*rx(rad(17)));
    for(float s:sides){
        web(d,s,false);
        web(d,s,true);
    }
    glazing(d);
    k.pop();
    brow(d,frame);
    // Overhead console rail. Leave the starboard skylight clear for a
    // grazing sunbeam across the gloves and the anti-glare pad.
    for(float side:sides){
        k.beam({side*641,239,-860},{side*609,425,241},86,122,d.hull,9);
        k.beam({side*637,192,-853},{side*605,375,241},58,49,d.coal,6);
        k.cable({{side*626,223,-831},{side*602,182,-721},
                 {side*566,324,104},{side*561,428,157}},9,d.seal,d.steel,106,42);
    }
}
} // namespace

void cockpit(Scene& s,int frame){
    const float at=float(frame);
    const auto head=gaze(at),a=gaze(at-.5f),b=gaze(at+.5f);
    Camera& cam=s.cam;
    cam.eye=head.p;cam.target=head.aim;cam.roll=head.roll;
    cam.velocity=b.p-a.p;cam.targetVelocity=b.aim-a.aim;
    cam.fov=78;cam.exposure=1.153f;cam.shutter=.505f;
    cam.aperture=.000435f;cam.focus=.94f+.26f*smoothstep(434,538,at);
    cam.visor=.21f;
    Orbit orbit;
    orbit.hfov=cam.fov;orbit.horizon=.534f;orbit.bank=10.4f;
    orbit.stormX=.885f;orbit.stormY=.741f;orbit.stormWidth=.383f;
    s.sunDir=placeEarth(s.planet,EarthShot::Dock,(at-301)/299,orbit);
    s.sun={3.945f,3.804f,3.497f};
    s.ambient={.041f,.054f,.078f};
    // Warm overhead task lighting, cool console bounce, director spill.
    s.light({-.091f,.121f,-.747f},{5.16f,3.59f,2.11f},{.261f,0,0},{0,0,.034f});
    s.light({-.386f,.169f,-.234f},{1.68f,2.26f,3.11f},{.109f,0,0},{0,0,.157f});
    s.light({.013f,-.019f,-.107f},{2.06f,1.71f,1.34f},{.396f,0,0},{0,.095f,-.019f});
    s.light({0,-.291f,-.729f},{.041f,.43f,.177f},{.153f,0,0},{0,.071f,-.026f});
    s.spot({-.876f,.433f,-1.171f},{5.34f,7.12f,8.97f},{.14f,-.086f,-1},38,14);
    Kit k(s);
    V mount{0,-.22f,-dockEyeZ};
    k.push(tr(mount+approach(at).error),approach(at+.5f).error-approach(at-.5f).error);
    stationPlant(k,frame);
    k.pop();

    Deck d(k);
    k.push(scale(.001f));
    canopy(d,at);
    scope(d,at);
    wings(d);
    for(float side:sides)controller(d,at,side);
    k.pop();
}
} // namespace lantern
