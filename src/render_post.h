#pragma once
#include "render_surface.h"
#include "planet.cuh"

namespace lantern::rt {

// A camera ray that misses geometry gets an independently sampled HDR sky.
// Keeping it out of the OptiX ray-generation program reduces register pressure.
LAN_DEV void cameraSky(const Params& p,int x,int y) {
    int i=y*p.w+x;
    V mask=p.coverage[i];
    if(!p.planet.enabled||maxc(mask)<=0)return;
    unsigned key=scramble(unsigned(i)+0x7305dd94u);
    V sum;
    for(int k=0;k<p.skySpp;k++){
        float jx=p.skySpp==1?.5f:fractf(unitFloat(key)+.754877666f*k);
        float jy=p.skySpp==1?.5f:fractf(unitFloat(scramble(key))+.56984029f*k);
        float shutter=p.skySpp==1?0.f:((k+.5f)/p.skySpp-.5f)*p.cam.shutter;
        T camera=cameraBasis(p.cam,shutter);
        V d=cameraDirection(p,camera,x+jx,y+jy);
        sum+=sky(p.planet,d,p.sunDir,p.pixelAngle,1);
    }
    V lit=sum*(mask/p.skySpp);
    p.sharp[i]+=lit;
    p.albedo[i]=clamp01(p.albedo[i]+.3f*mask);
}

LAN_DEV V reflectionTexel(const Params& p,int x,int y,int face) {
    float inv=2.f/(p.envSize-1);
    V d=cubeRay(face,x*inv-1,y*inv-1);
    V c=sky(p.planet,d,p.sunDir,inv,2);
    // The analytic directional source is sampled in the path integrator.
    return limited(c,1.8f);
}

struct Plane {V* data;int w,h;};
struct Lens {
    int w,h,frame;
    float exposure,bloom,grain,visor;
};
constexpr int haloLevels=5;
struct Halo { Plane levels[haloLevels]; };
HD int restrictIndex(int a,int n){return a<0?0:(a<n?a:n-1);}
HD V pixelAt(Plane p,int x,int y){
    return p.data[restrictIndex(y,p.h)*p.w+restrictIndex(x,p.w)];
}
HD V interpolate(Plane p,float u,float v) {
    float x=u*p.w-.5f,y=v*p.h-.5f;
    int a=int(floorf(x)),b=int(floorf(y));
    return mix(mix(pixelAt(p,a,b),pixelAt(p,a+1,b),x-a),
               mix(pixelAt(p,a,b+1),pixelAt(p,a+1,b+1),x-a),y-b);
}
HD V down(Plane src,int x,int y,float exposure){
    V c=pixelAt(src,2*x,2*y)+pixelAt(src,2*x+1,2*y)+
        pixelAt(src,2*x,2*y+1)+pixelAt(src,2*x+1,2*y+1);
    c*=.25f;
    if(exposure>0){
        c*=exposure;
        float Y=luma(c);
        c*=smoothstep(.28f,1.65f,Y);
        c=limited(c,80);
    }
    return c;
}
HD V blur(Plane src,int x,int y,int dx,int dy){
    V c=pixelAt(src,x,y)*6;
    c+=(pixelAt(src,x+dx,y+dy)+pixelAt(src,x-dx,y-dy))*4;
    c+=pixelAt(src,x+2*dx,y+2*dy)+pixelAt(src,x-2*dx,y-2*dy);
    return c*(1.f/16);
}
HD float sigmoid(float x){
    // Smooth bounded shoulder in log exposure. Mid grey falls close to 46%.
    float t=log2f(fmaxf(1.e-9f,x/.18f));
    float k=.708f+.08f*smoothstep(-2.2f,1.3f,t);
    return 1.f/(1.f+expf(-k*(t-.18f)));
}
HD V display(V c) {
    // Compress into a narrower gamut before the log curve. Undo most of the
    // contraction in the midtones, but let bright highlights converge to white.
    V x=mix(c,V{luma(c)},.093f);
    V m={sigmoid(x.x),sigmoid(x.y),sigmoid(x.z)};
    float Y=luma(m);
    return clamp01(mix(V{Y},m,1.12f-.14f*smoothstep(.68f,.96f,Y)));
}
HD void finish(const Lens& lens,Plane beauty,const Halo& halos,unsigned char* rgb,int x,int y){
    float u=(x+.5f)/lens.w,v=(y+.5f)/lens.h;
    float a=u*2-1,b=v*2-1;
    int i=y*lens.w+x;
    V c=beauty.data[i]*lens.exposure;
    V glow={};
    for(int l=0;l<haloLevels;l++){
        float strength=l==0?.041f:l==1?.032f:l==2?.022f:l==3?.018f:.014f;
        glow+=interpolate(halos.levels[l],u,v)*strength;
    }
    c+=lens.bloom*glow;
    float r2=sq(a)+.52f*sq(b);
    c*=1-.092f*r2-.038f*r2*r2;
    if(lens.visor>0){
        float r=sqrtf(sq(a)+.64f*sq(b));
        float rim=1-smoothstep(.001f,.0075f,fabsf(r-1.103f));
        float inner=1-smoothstep(.0005f,.0028f,fabsf(r-1.091f));
        c*=1-lens.visor*(.14f*smoothstep(.95f,1.098f,r)+.60f*smoothstep(1.108f,1.15f,r));
        c+=lens.visor*V{.054f,.076f,.09f}*(rim+inner*.48f)*(.34f+.66f*fabsf(a));
    }
    V mapped=display(vmax(c,0));
    // Fixed blue-biased high pass dither with a much smaller moving emulsion term.
    unsigned hash=scramble(unsigned(x)+unsigned(y)*73856093u+59u);
    float grain=unitFloat(hash)-unitFloat(scramble(hash+15u));
    grain+=.22f*(unitFloat(scramble(hash+3013u*lens.frame))-.5f);
    float amps=smoothstep(.005f,.13f,luma(mapped))*(1-.6f*smoothstep(.5f,.96f,luma(mapped)));
    mapped+=grain*(lens.grain*(.23f+1.34f*amps)/255);
    mapped=255*clamp01(mapped)+.5f;
    rgb[3*i]=static_cast<unsigned char>(mapped.x);
    rgb[3*i+1]=static_cast<unsigned char>(mapped.y);
    rgb[3*i+2]=static_cast<unsigned char>(mapped.z);
}
} // namespace lantern::rt
