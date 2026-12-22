// LANTERN · The choice
#include "shots.h"
#include "scenes/cupola.h"
#include "scenes/suit.h"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace lantern {
namespace {
constexpr V X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr float sides[]{-1.f,1.f};
constexpr float mm=.001f;
constexpr float halfWidth=195, halfDepth=15, displayX=-10;
constexpr V button{157,18,0};
constexpr float travel=5.2f, keyTop=27.4f, restTop=19.4f;
using Label=std::string_view;

struct Finish {
    int petrol,china,edge,brass,coal,grip,lip,shoe,ink,cream,steel,amber,red;
    explicit Finish(Kit& k){
        petrol=k.paint({.039f,.132f,.145f},.42f,.42f,.26f);
        china=k.paint({.622f,.586f,.5f},.427f,.426f,.36f);
        edge=k.metal({.396f,.43f,.464f},.354f,.338f);
        brass=k.metal({.64f,.384f,.137f},.3f,.34f);
        coal=k.paint({.048f,.063f,.074f},.383f,.327f,.359f);
        grip=k.rubber({.052f,.056f,.057f},.618f,.948f);
        lip=k.rubber({.011f,.014f,.018f},.705f,.142f);
        shoe=k.rubber({.027f,.036f,.045f},.655f,.596f);
        ink=k.plain({.01f,.013f,.016f});
        cream=k.plain({.787f,.749f,.622f});
        steel=k.metal({.17f,.19f,.194f},.413f,.40f);
        amber=k.paint({.84f,.352f,.037f},.381f,.49f,.46f);
        red=k.paint({.485f,.036f,.012f},.416f,.392f,.56f);
    }
};

// All workshop dimensions below in mm. Front plane z=15, rear plane z=-15.
// The four ends take the load in the cradle, leaving the grips flush.
void impactShoes(Kit& k,const Finish& m){
    k.begin();
    const std::vector<XY> boot{
        {143,103},{143,96},{150,89},{178,89},{183,84},{193,84},
        {199,90},{199,98},{187,110},{150,110}};
    k.extrude({},boot,38,m.shoe,2.3f);
    for(float side:sides){
        k.push(scale(1,1,side));
        k.extrude(Z*19.73f,{{151,102},{151,97},{154,94},{179,94},
            {184,89},{190,89},{193,92},{193,96},{184,105},{154,105}},2.1f,m.coal,.85f);
        for(float x:{157.f,182.f})k.bolt({x,99,20.79f},Z,2.72f,m.edge,m.lip);
        for(int n=-1;n<=1;n++)
            k.box({169+n*3.7f,99.4f,20.95f},{1.45f,6.7f,1.4f},m.grip,.56f);
        k.pop();
    }
    auto bootKit=k.end();
    for(float x:sides)for(float y:sides)k.stamp(bootKit,scale(x,y,1));
}

void backplate(Kit& k,const Finish& m){
    k.push(ry(pi));
    // Central battery cassette. Sliding catches at top, two toe hooks below.
    k.plate(Z*15.56f,{208,147,1.26f},10,m.lip,.47f);
    k.plate(Z*17.79f,{204,143,3.78f},9,m.petrol,1.22f);
    k.plate(Z*19.98f,{164,87,1.15f},6,m.shoe,.38f);
    for(float s:sides){
        k.plate({s*63,-71,18.37f},{28,17,7.54f},3.5f,m.steel,1.13f);
        for(float v:sides)k.bolt({s*63+v*8,-71,22.14f},Z,2.21f,m.edge,m.lip);
        k.plate({s*60,70,18.46f},{44,24,7.44f},5,m.coal,1.07f);
        k.plate({s*60,70,22.3f},{37,18,1.19f},3,m.lip,.35f);
        k.plate({s*57,70,23.96f},{25,15,2.69f},2.6f,m.amber,.55f);
        for(int i=-2;i<=2;++i)
            k.box({s*57+3.88f*i,70,25.53f},{1.44f,12,1.2f},m.grip,.4f);
        for(int n=0;n<3;n++)k.box({s*(60+7.f*n),0,20.95f},{3.1f,66,1.51f},m.grip,.66f);
    }
    k.sign({0,7,20.55f},92,23,"BATTERY  24 V",m.china,m.ink);
    k.text({0,-17,20.67f},"SLIDE TO RELEASE",4.8f,m.cream,.23f,.126f);
    // Flush docking contacts in an insulating shoe. Wide pads carry power.
    k.plate({0,-84,16.08f},{82,18,2.2f},3,m.shoe,.63f);
    for(int i=-3;i<=3;i++){
        float w=std::abs(i)==3?9.f:4.1f;
        k.plate({i*10.f,-84,17.39f},{w,12,.78f},1.27f,m.brass,.31f);
    }
    k.screws(Z*15,221,181,2.33f,m.edge,m.lip);
    k.pop();
}

void tetherEye(Kit& k,const Finish& m){
    // A drilled lug bolted through the top flange, on a transverse pin.
    k.push(tr(-108,105,0)*rx(-pi*.5f));
    k.plate({0,0,.47f},{42,18,4.28f},4,m.steel,.88f);
    for(float sign:sides){
        k.bolt({sign*16,0,2.6f},Z,2.42f,m.edge,m.lip);
        k.plate({sign*10,0,5.54f},{4,10,7.76f},1.6f,m.edge,1.37f);
        k.rod({sign*11.5f,0,8},{sign*13.4f,0,8},3.3f,m.steel,24,.53f);
    }
    k.rod({-12,0,8},{12,0,8},1.75f,m.edge,24,.36f);
    k.ring({0,0,8},X,3.65f,1.85f,14,m.brass,28,.49f);
    k.push(tr(0,0,8)*rx(.94f));
    k.ring({0,0,8.4f},Y,7.37f,4.93f,4.9f,m.edge,36,.61f);
    k.pop();
    k.pop();
}

void enclosure(Kit& k,const Finish& m){
    k.plate({0,0,-8.77f},{390,212,12.46f},16,m.coal,2.2f,9);
    k.plate({0,0,-1.36f},{388.78f,210.78f,2.46f},15.39f,m.lip,.48f,9);
    k.plate({0,0,7.41f},{390,212,15.18f},16,m.petrol,2.6f,9);
    impactShoes(k,m);
    backplate(k,m);
    tetherEye(k,m);
    // Bezel and pressure lip, with screws outside the clear opening.
    k.push(tr(displayX,0,0));
    k.frame(Z*16.06f,{268,172,2.4f},10,9.98f,m.lip,.5f,8);
    k.frame(Z*19.08f,{268,172,4.88f},10,9.42f,m.coal,1.18f,8);
    k.frame(Z*18.9f,{249.5f,153.5f,3.72f},4.65f,2.34f,m.lip,.52f,8);
    k.frame(Z*21.22f,{255,159,1.06f},6,1.1f,m.steel,.34f,8);
    for(float sign:sides){
        for(float x:{-127.f,-52.f,52.f,127.f})
            k.bolt({x,sign*81.6f,21.49f},Z,1.94f,m.edge,m.lip);
        k.bolt({129.f*sign,0,21.49f},Z,1.79f,m.edge,m.lip);
    }
    // Mounted identification strip, black stencil over aged enamel.
    k.plate({0,95,15.74f},{131,15.8f,1.54f},3.03f,m.lip,.36f);
    k.plate({0,95,17.04f},{128,14.3f,1.49f},2.66f,m.china,.46f);
    for(float side:sides)k.bolt({58.4f*side,95,17.78f},Z,1.96f,m.steel,m.lip);
    k.text({0,95,17.88f},"LANTERN-4",8.2f,m.ink,.41f,.147f,1,0,.026f,true);
    for(float side:sides){
        k.plate({100*side,-95,15.79f},{61,11,1.97f},2.44f,m.steel,.5f);
        k.plate({100*side,-95,17.08f},{55,7.6f,1.09f},1.74f,m.lip,.32f);
        for(int i=-4;i<=4;i++)
            k.box({100*side+5.64f*i,-95,17.85f},{2.42f,7.1f,1.56f},m.grip,.58f);
    }
    k.text({0,-94.4f,15.12f},"FLIGHT CONTROL",4.65f,m.cream,.34f,.126f);
    k.pop();
}

void thumbRest(Kit& k,const Finish& m,float side){
    k.push(tr(172*side,-20,15));
    k.plate(Z*.92f,{39,31,2.05f},8,m.coal,.76f);
    k.plate(Z*2.51f,{36,28,2.5f},7,m.shoe,.92f);
    for(int j=-2;j<=2;j++){
        float w=30-1.5f*j*j;
        k.plate({0,4.9f*j,3.53f},{w,2.88f,1.74f},1.35f,m.grip,.78f);
    }
    k.pop();
}

void sounder(Kit& k,const Finish& m){
    k.plate(Z*15.86f,{36,24,1.96f},4,m.lip,.53f);
    k.frame(Z*17.6f,{36,24,2.46f},4,3.01f,m.coal,.72f);
    for(int i=-2;i<=2;i++)
        k.plate({0,i*3.45f,17.54f},{31,1.68f,2.72f},.74f,m.steel,.52f);
    k.screws(Z*18.83f,31.73f,19.82f,1.22f,m.edge,m.lip);
}

void brightness(Kit& k,const Finish& m){
    k.push(tr(-169,40,15));
    k.plate(Z*.96f,{38,68,2.08f},7,m.lip,.82f);
    k.plate(Z*2.86f,{36,66,2.51f},6,m.coal,.84f);
    k.screws(Z*4.1f,28,57,1.54f,m.edge,m.lip);
    k.text({0,0,4.23f},"BRT",4.7f,m.cream,.24f,.144f);
    int inlay=k.glow({.38f,.64f,.59f});
    for(float sign:sides){
        V at=Y*(sign*16.81f);
        k.ring(at+5*Z,Z,11.32f,9.83f,2.59f,m.edge,40,.46f);
        k.rod(at+4*Z,at+7*Z,9.81f,m.lip,40,.31f);
        k.rod(at+6*Z,at+9*Z,8.8f,m.grip,40,.77f);
        k.box(at+9.14f*Z,{9,1.71f,.31f},inlay,.12f);
        if(sign>0)k.box(at+9.18f*Z,{1.71f,9,.32f},inlay,.12f);
    }
    k.pop();
}

void indicators(Kit& k,const Finish& m,int f){
    // Both pilots have a shielded bezel, recessed seat and convex lens.
    k.push(tr(157,62,15));
    k.plate(Z*.89f,{58,26,1.94f},4.5f,m.lip,.6f);
    k.plate(Z*2.75f,{57,25,2.41f},4,m.china,.83f);
    k.screws(Z*3.95f,49.5f,18,1.64f,m.steel,m.lip);
    for(int i=0;i<2;i++){
        bool on=i?f>=1994:f<1969;
        V p{i?12.f:-12.f,3,3.92f};
        int lit=k.glow(i?V{.125f,2.3f,1.27f}:V{3.1f,.94f,.104f},
                       i?V{.036f,.29f,.146f}:V{.499f,.179f,.024f});
        k.ring(p+1.31f*Z,Z,6.94f,4.74f,2.74f,m.steel,32,.43f);
        k.ring(p+2.71f*Z,Z,6.38f,4.65f,1.42f,m.edge,36,.38f);
        k.rod(p,p+1.6f*Z,4.7f,m.lip,32,.47f);
        k.ellipsoid(p+1.7f*Z,{4.66f,4.66f,2.73f},on?lit:m.grip);
        k.text({p.x,-6.1f,4.08f},i?"RX":"ARM",3.88f,m.ink,.2f,.141f);
    }
    k.pop();
}

float down(float f){
    return smoothstep(1964,1969,f)*(1-smoothstep(1976,1981,f));
}
float cap(float f){return keyTop-travel*down(f);}

void abortKey(Kit& k,const Finish& m,int frame){
    k.push(tr(button));
    k.plate(Z*15.63f,{61,40,1.5f},6,m.lip,.43f);
    k.frame(Z*17.41f,{61,40,3.42f},6,4.03f,m.red,.79f);
    k.frame(Z*19.02f,{54.43f,33.43f,1.94f},4.8f,1.71f,m.steel,.53f);
    k.frame(Z*17.78f,{51,30,2.32f},3.7f,2.2f,m.lip,.52f);
    k.screws(19.12f*Z,54.7f,33.7f,1.51f,m.edge,m.lip);
    // Overshoot stop opposite the approaching thumb. An open lower edge
    // lets the glove slide up without snagging.
    k.push(tr(0,22.37f,20.8f));
    k.plate({}, {59,4.6f,12.05f},2,m.coal,1.46f);
    k.plate(Z*5.92f,{50,2.47f,1.26f},1,m.amber,.5f);
    k.pop();
    k.push(tr(Z*cap(frame)),Z*(cap(frame+1)-cap(frame)));
    k.plate(-7.12f*Z,{42,22,7.78f},3,m.lip,1.4f);
    k.plate(-3*Z,{48.2f,28,5.95f},3.26f,m.red,1.22f);
    // A dark legend within an illuminated translucent cap.
    V lamp=frame<1969?V{2.52f,.318f,.053f}:V{.247f,.042f,.007f};
    int lens=k.glow(lamp,{.686f,.059f,.012f});
    k.plate(-.51f*Z,{46.6f,26.5f,1.03f},3.01f,lens,.42f,8);
    k.text({0,0,.087f},"ABORT",10.8f,m.ink,.147f,.171f,.86f,0,.013f);
    // Warm contact light falls on the thumb as it passes over the cap.
    k.s.light(k.world(1.f*Z),lamp*.63f,k.dir(X*22.f),k.dir(Y*12.f));
    k.pop();
    k.pop();
}

void controls(Kit& k,const Finish& m,int f){
    for(float side:sides)thumbRest(k,m,side);
    k.push(tr(-169,-61,0));
    sounder(k,m);
    k.pop();
    k.push(tr(159,-61,0));
    k.sign(Z*15,54,13,"FC-07",m.china,m.ink,true,false);
    k.pop();
    brightness(k,m);
    indicators(k,m,f);
    abortKey(k,m,f);
}

// The screen origin is on the character bed, under a separate cover glass.
// Double spaces mark the tab stop between the label and its value.
constexpr Label burnLine="DEORBIT BURN  T-14:22:07";
constexpr Label crewLine="CREW ABOARD  0";
constexpr Label lifeLine="LIFE SUPPORT LOAD  1,204 PLANTS";
constexpr Label cancelled="DEORBIT CANCELLED";
constexpr Label receipt="TOW REQUEST SENT · TUG 9 · ACK";
Label name(Label line){return line.substr(0,line.find("  "));}
Label value(Label line){return line.substr(line.find("  ")+2);}

void type(Kit& k,float x,float y,Label text,float h,int mat,int align=0,
          float weight=.158f,float scaleX=.84f){
    k.text({x,y,.135f},text,h,mat,.165f,weight,scaleX,align,.011f);
}

void rule(Kit& k,float x,float y,float w,float h,int mat){
    k.box({x,y,.165f},{w,h,.28f},mat,.064f,1);
}

void sprout(Kit& k,int mat){
    // Two pointed, cupped leaves, cut as narrow returns, and a stalk.
    k.push(tr(-95,-47,.182f));
    for(float side:sides){
        k.push(tr(0,side>0?3:-3,0)*scale(side,1,1));
        k.extrude({},{{0,0},{0,7},{5,12},{16,14},{15,6},{12,2},
            {8,0},{1.6f,0},{3.78f,2.34f},{8,2.34f},{12.6f,6.9f},
            {13.3f,11.2f},{6.1f,9.8f},{2.4f,6.1f},{2.4f,2.7f}},.33f,mat,.046f);
        k.beam({0,0,0},{8,6,.005f},1.84f,.355f,mat,.12f,Z);
        k.pop();
    }
    k.box({0,-5.35f,0},{2.61f,19,.36f},mat,.13f);
    k.box({0,-14,0},{16,2.01f,.38f},mat,.12f);
    k.pop();
}

void display(Kit& k,int f){
    k.push(tr(displayX,0,15.89f));
    k.plate(-.46f*Z,{249,153,.98f},5,k.glow({.003f,.0102f,.0146f}),.22f);
    int amber=k.glow({1.77f,.675f,.167f});
    int white=k.glow({1.04f,1.43f,1.51f});
    int mint=k.glow({.342f,1.86f,.898f});
    int soft=k.glow({.355f,.7f,.771f});
    int line=k.glow({.047f,.196f,.206f});
    bool safe=f>=1974;
    if(!safe){
        type(k,-112,54,name(burnLine),12.9f,amber,-1);
        type(k,112,54,value(burnLine),14.75f,amber,1);
        rule(k,0,35,224,1.07f,k.glow({.388f,.117f,.026f}));
        type(k,-112,18,name(crewLine),13.22f,white,-1);
        type(k,112,18,value(crewLine),17,white,1,.158f,1);
        rule(k,0,0,224,1.01f,line);
        type(k,-112,-17.5f,name(lifeLine),12.47f,soft,-1);
        sprout(k,mint);
        type(k,112,-47,value(lifeLine),20.6f,mint,1);
    }else{
        // Positive interlock state. The receipt grows by the final field
        // on acquisition of the tug's return signal, without shifting text.
        k.ring({0,43,.174f},Z,16.1f,14.1f,.31f,mint,56,.063f);
        k.extrude({0,43,.192f},{{-10,0},{-7,3},{-2,-2},{7.8f,7.8f},
                               {10.8f,4.8f},{-2,-8}},.32f,mint,.074f);
        for(float sign:sides)rule(k,69*sign,43,86,1.03f,line);
        type(k,0,5,cancelled,17.17f,mint);
        rule(k,0,-16,224,1.f,line);
        constexpr float h=10.61f;
        float width=textWidth(receipt,h,.165f,.158f,.84f);
        auto prefix=receipt.substr(0,receipt.rfind(" ·"));
        type(k,-width*.5f,-40,prefix,h,white,-1);
        if(f>=1994){
            float offset=textWidth(prefix,h,.165f,.158f,.84f)+h*.165f;
            type(k,-width*.5f+offset,-40,receipt.substr(prefix.size()),h,mint,-1);
        }
    }
    // Low-reflection optical coating on the replaceable outer cover.
    Material cover{{.981f,.99f,.988f},.033f,0,0,{},GLASS,.105f,1,1.23f};
    k.plate(Z*1.93f,{246.76f,150.76f,2.04f},3.58f,k.mat(cover),.36f,8);
    V light=safe?V{.075f,.297f,.178f}:V{.21f,.167f,.101f};
    k.s.light(k.world(Z*3.28f),light,k.dir(116*X),k.dir(69*Y));
    k.pop();
}

V thumb(float f){
    float seek=smoothstep(1943,1964,f);
    float retreat=smoothstep(1981,2002,f);
    float reach=seek-retreat;
    float lift=smoothstep(1940,1952,f)-smoothstep(1954,1964,f)
              +smoothstep(1981,1990,f)-smoothstep(1992,2005,f);
    V contact=mix({172,-20,restTop},button+cap(f)*Z,reach);
    contact.z+=13.8f*lift;
    return contact*mm;
}

void terminal(Kit& k,int f){
    Finish m(k);
    k.push(scale(mm));
    enclosure(k,m);
    controls(k,m,f);
    display(k,f);
    k.pop();
}

void operatorHands(Kit& k,int f,V leftElbow,V rightElbow,V dl={},V dr={}){
    V leftEdge{-halfWidth,-35,0},rightEdge{halfWidth,-30,0};
    SuitMotion l,r;
    l.rootVelocity=dl;
    r.rootVelocity=dr;
    r.thumbDelta=thumb(f+1)-thumb(f);
    suitTablet(k,false,leftElbow,leftEdge*mm,Z,Y,2*halfDepth*mm,
               V{-172,-20,restTop}*mm,l);
    suitTablet(k,true,rightElbow,rightEdge*mm,Z,Y,2*halfDepth*mm,thumb(f),r);
}

struct Performance {
    Camera eye;
    T prop;
    V elbow[2];
};

Performance hold(float f,const Camera& anchor){
    Performance a;
    Camera& c=a.eye;
    c=anchor;
    float t=(f-1861)/30;
    float rise=1-smoothstep(1858,1876,f);
    float read=smoothstep(1873,1946,f);
    float follow=smoothstep(1937,1964,f)-smoothstep(1972,1992,f);
    float ease=smoothstep(1983,2058,f);
    float click=down(f);
    // The eye leads the lift, checks the count and follows the gloved thumb.
    // Aim in cupola coordinates, and leave the set fixed in the same light.
    T base=face(anchor.eye,anchor.eye-anchor.target,anchor.up);
    c.eye=base.point({.007f*sinf(t*1.48f)+.009f*follow,
                      -.007f*sinf(t*1.85f),-.012f*read+.017f*ease});
    c.roll+=rad(.44f*sinf(t*1.68f)-1.1f*rise-.41f*follow);
    c.target=base.point({-.004f+.025f*follow+.0019f*sinf(2.55f*t),
                         -.045f-.009f*read+.014f*rise+.007f*follow
                         +.0015f*sinf(3.47f*t),-.35f});
    T position=tr({.003f+.014f*rise+.004f*sinf(t*1.86f+.3f),
                   -.046f-.102f*rise-.011f*ease+.0038f*sinf(2.56f*t),
                   -.350f-.053f*rise-.0041f*sinf(t*1.78f)-.0024f*click-.008f*ease});
    float bank=rad(3.68f+4.3f*rise-4.45f*read+.83f*sinf(t*1.66f)+1.82f*ease);
    float yaw=rad(-4.6f-2.1f*rise+1.32f*read+5.02f*follow+.93f*sinf(2.07f*t)+.6f*click);
    float pitch=rad(-11.4f-12.f*rise-1.48f*sinf(t*1.45f)+1.91f*follow);
    a.prop=base*position*rz(bank)*ry(yaw)*rx(pitch);
    c.focus=dot(a.prop.point({displayX*mm,0,.016f})-c.eye,norm(c.target-c.eye));
    c.aperture=.00123f;
    c.shutter=.436f;
    // Shoulder movement is slow relative to the case. Transform the elbows
    // back into the case frame to let the suit solve the two wrists.
    for(int j=0;j<2;++j){
        V root{(j?.308f:-.313f)+.007f*sinf(t*1.45f),-.29f-.041f*rise,.079f};
        a.elbow[j]=inverse(a.prop).point(base.point(root));
    }
    return a;
}
} // namespace

void choice(Scene& s,int frame){
    Kit k(s);
    Camera end=cupolaCamera(1860);
    Performance now=hold(frame,end),next=hold(frame+1,end);
    s.cam=now.eye;
    s.cam.velocity=next.eye.eye-now.eye.eye;
    s.cam.targetVelocity=next.eye.target-now.eye.target;
    cupolaBackdrop(k,frame);
    // Diffused suit light from the left side of the visor. The overhead
    // strip remains the warm key, the status lights play over the glove.
    T visor=face(s.cam.eye,s.cam.eye-s.cam.target,s.cam.up);
    s.light(visor.point({-.105f,.053f,-.027f}),{.94f,1.16f,1.45f},
            visor.x*.156f,visor.y*.093f);
    const T &a=now.prop,&b=next.prop;
    V turn=.5f*(cross(a.x,b.x)+cross(a.y,b.y)+cross(a.z,b.z));
    k.push(a,b.p-a.p,turn);
    terminal(k,frame);
    operatorHands(k,frame,now.elbow[0],now.elbow[1],
                  next.elbow[0]-now.elbow[0],next.elbow[1]-now.elbow[1]);
    k.pop();
}
} // namespace lantern
