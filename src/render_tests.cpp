#include "render.h"
#include "kit.h"

namespace lantern::rt {
namespace {
// A serviceable spectrometer with a calibration target behind two glass ports,
// cable ferrules, a cloth shroud, a foil heat sink and a phosphor readout.
void instrument(Scene& s) {
    Kit k(s);
    constexpr V z{0,0,1};
    const int shell=k.paint({.72f,.67f,.53f},.4f,.73f,.47f);
    const int oxide=k.paint({.45f,.122f,.036f},.39f,.62f,.34f);
    const int label=k.paint({.89f,.43f,.028f},.43f,.46f);
    const int graphite=k.paint({.06f,.072f,.08f},.49f,.46f);
    const int blue=k.paint({.033f,.092f,.115f},.39f,.51f);
    const int brass=k.metal({.82f,.51f,.18f},.27f,.18f);
    const int steel=k.metal({.54f,.56f,.58f},.31f,.27f);
    const int rim=k.metal({.22f,.235f,.26f},.19f,.25f);
    const int rubber=k.rubber(),ink=k.plain({.01f,.018f,.019f}),silk=k.plain({.81f,.81f,.73f});
    const int orange=k.glow({7,2.1f,.18f});
    const int green=k.glow({.34f,2.1f,1.3f},{},CRT);
    const int cloth=k.fabric({.24f,.29f,.28f});
    const int lens=k.glass({.95f,.995f,1});
    const int foil=k.mat({{.95f,.62f,.20f},.28f,.93f,0,{},FOIL,.28f});
    // Housing and removable face.
    k.box({0,0,-.105f},{2.6f,1.2f,.10f},graphite,.009f);
    for(float x:{-.55f,.55f}){
        k.plate({x,0,-.035f},{.305f,.67f,.036f},.017f,blue);
        k.vent({x,0,-.017f},.256f,.352f,20,rim,rubber);
    }
    k.plate({0,0,-.024f},{.855f,.468f,.09f},.036f,rubber,.014f);
    k.plate({0,0,.022f},{.834f,.449f,.022f},.027f,shell,.005f);
    k.frame({0,0,.034f},{.805f,.422f,.005f},.018f,.003f,rim);
    k.screws({0,0,.033f},.79f,.41f,.008f);
    for(int n=0;n<4;++n) {
        float y=.245f+n*.025f;
        k.cable({{-.6f,y,-.021f},{-.37f,y,.028f},{.41f,y,.028f},{.56f,y,-.011f}},
            n%2==0?.008f:.005f,n==1?oxide:rubber,steel,.105f,.038f);
    }
    k.sign({-.265f,.16f,.033f},.209f,.048f,"LANTERN  /  04",graphite,silk);
    k.plate({-.263f,.039f,.042f},{.225f,.138f,.018f},.014f,graphite);
    k.screws({-.263f,.039f,.051f},.209f,.12f,.0045f);
    k.plate({-.263f,.039f,.052f},{.19f,.112f,.007f},.01f,rubber);
    k.text({-.263f,.071f,.056f},"CALIBRATE",.016f,green);
    for(int j=0;j<14;j++) {
        float x=-.344f+j*.01245f;
        float h=.018f+.011f*sinf(j*1.24f)+.013f*(j%3==0);
        k.plate({x,.006f+.5f*h,.056f},{.0064f,h,.001f},.0012f,j==10?orange:green);
    }
    k.plate({-.263f,.039f,.059f},{.192f,.114f,.003f},.011f,lens,.0007f);
    k.vent({-.264f,-.071f,.033f},.217f,.059f,4,steel);
    // Instrument objective, retaining threads, pressure seal and index markings.
    k.ring({0,0,.049f},z,.149f,.095f,.033f,graphite,112,.003f);
    k.ring({0,0,.067f},z,.134f,.091f,.018f,steel,112,.002f);
    k.ring({0,0,.08f},z,.112f,.088f,.034f,rubber,112,.003f);
    k.ring({0,0,.1f},z,.109f,.086f,.009f,brass,112,.001f);
    k.ring({0,0,.108f},z,.095f,.081f,.012f,rim,112,.0015f);
    k.torus({0,0,.11f},z,.081f,.0038f,rubber,112,16);
    for(int i=0;i<36;++i){
        float a=tau*i/36;
        k.push(rz(a));
        if(!(i%3))k.bolt({0,.123f,.076f},z,.0064f,rim,rubber);
        k.box({0,.101f,.1049f},{.0018f,i%3==0?.011f:.005f,.0012f},ink);
        k.pop();
    }
    k.rod({0,0,.034f},{0,0,.042f},.096f,rubber,96);
    k.ring({0,0,.05f},z,.072f,.061f,.009f,oxide,96);
    for(int j=0;j<12;++j){
        k.push(rz(tau*j/12));
        k.plate({0,.049f,.048f},{.006f,.01f,.006f},.001f,j%3==0?orange:steel);
        k.pop();
    }
    k.ring({0,0,.05f},z,.037f,.031f,.011f,brass,72);
    k.text({0,0,.052f},"07",.023f,silk,.18f,.17f);
    k.ellipsoid({0,0,.091f},{.083f,.083f,.021f},lens,72);
    k.sign({0,.177f,.034f},.21f,.04f,"OPTICS   M-07",label,ink,true,true);
    k.hazard({0,-.176f,.033f},.218f,.024f,label,graphite);
    // Thermal blanket under an open frame and cloth-wrapped return cable.
    k.plate({.266f,.044f,.047f},{.207f,.254f,.028f},.018f,graphite);
    k.plate({.266f,.044f,.063f},{.178f,.22f,.011f},.008f,foil,.004f);
    k.frame({.266f,.044f,.07f},{.208f,.253f,.024f},.013f,.019f,rim,.003f);
    k.screws({.266f,.044f,.082f},.189f,.233f,.006f,steel);
    for(int j=-1;j<=1;++j){
        float y=.044f+j*.055f;
        k.box({.266f,y,.07f},{.173f,.004f,.004f},brass);
        k.rod({.158f,y,.083f},{.368f,y,.083f},.0031f,steel,18);
    }
    k.sign({.266f,.044f,.087f},.157f,.046f,"THERMAL",blue,silk);
    for(int i:{-1,1}){
        float x=i*.28f;
        k.plate({x,-.149f,.047f},{.122f,.075f,.029f},.01f,oxide);
        k.screws({x,-.149f,.0615f},.103f,.057f,.004f);
        k.ring({x,-.149f,.073f},z,.035f,.015f,.032f,steel,36);
        k.ring({x,-.149f,.1f},z,.026f,.013f,.033f,brass,6,.002f);
        for(int j=0;j<6;++j)k.torus({x,-.149f,.121f+j*.004f},z,.019f,.0024f,rubber,32,10);
        k.hose({x,-.149f,.095f},{x,-.149f,.246f},{x*1.55f,-.279f,.086f},{x*2,-.243f,.09f},.0175f,cloth,30,18);
    }
    s.cam.eye={.151f,.103f,.907f};s.cam.target={0,0,.041f};
    s.cam.fov=60;s.cam.focus=.832f;s.cam.aperture=.0028f;s.cam.exposure=.96f;
    s.ambient={.036f,.05f,.07f};s.background={.032f,.046f,.063f};
    s.light({-.32f,.38f,.485f},{9.8f,7.35f,5.12f},{.25f,0,0},{0,.124f,-.071f});
    s.light({.56f,.033f,.24f},{5.2f,8.4f,11.f},{0,.27f,0},{.038f,0,.074f});
    s.light({-.27f,.019f,.096f},{.00013f,.0012f,.0007f});
}
} // namespace

void testScene(Scene& s,const Options& o){
    if(o.test=="earth"){
        s.sunDir=testPlanet(s.planet);
        s.sun={3.65f,3.51f,3.26f};
        s.cam.fov=48;s.cam.aperture=0;s.cam.focus=5000;
    }else instrument(s);
}
} // namespace lantern::rt
