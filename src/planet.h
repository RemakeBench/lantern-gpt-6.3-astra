#pragma once
#include "math3.h"

namespace lantern {
enum class EarthShot : int { Day, Dock, Dusk, Sunrise };

// Frame the planet in the camera at a fixed reference pose (not the moving camera).
// Angles in degrees, screen fractions from upper left, distances in kilometres.
struct Orbit {
    V forward={0,0,-1}, up={0,1,0};
    float hfov=48, horizon=.31f, bank=8;
    float stormX=.67f, stormY=.78f, stormWidth=.41f;
    float sunX=.77f, altitude=580.f;
    float driftKm=54.f;
};

// Compact constants shared between host construction, CPU smoke and OptiX.
struct Planet {
    int enabled=0;
    EarthShot mode=EarthShot::Day;
    V center={},east={},north={},right={},up={},horizon={};
    float halfWidth=620, radius=270, drift=0, time=.5f, sunVisibility=1;
    float gain=1, storm=1, night=0;
};
constexpr float earthRadiusKm=6371.f;

// Returns the world direction to the sun. The returned vector is the same one to
// use for the direct solar source on the station. No per-frame accumulated state.
inline V placeEarth(Planet& p,EarthShot mode,float t,const Orbit& o=Orbit{}) {
    p={};
    p.enabled=1;
    p.mode=mode;
    p.time=t=clamp01(t);
    p.drift=(t-.5f)*o.driftKm;
    V f=norm(o.forward),x=norm(cross(f,o.up)),y=cross(x,f);
    float tx=tanf(.5f*rad(o.hfov)),ty=tx*.5625f;
    float ca=cosf(rad(o.bank)),sa=sinf(rad(o.bank));
    V h=p.horizon=norm(f+y*((1-2*o.horizon)*ty));
    V u=ca*y+sa*x;
    u=p.up=norm(u-dot(u,h)*h);
    V r=p.right=norm(cross(h,u));
    const float R=earthRadiusKm,D=R+fmaxf(270.f,o.altitude);
    const float z=sqrtf(D*D-R*R);
    p.center=h*z-u*R;
    V a=norm(f+x*((2*o.stormX-1)*tx)+y*((1-2*o.stormY)*ty));
    float b=dot(p.center,a);
    float distance=fmaxf(.08f*D,b-sqrtf(fmaxf(0.f,b*b-z*z)));
    V surfaceNormal=norm(a*distance-p.center);
    p.east=norm(r-surfaceNormal*dot(r,surfaceNormal));
    p.north=cross(surfaceNormal,p.east);
    p.halfWidth=distance*tx;
    p.radius=fmaxf(10.f,o.stormWidth*p.halfWidth);

    if(mode==EarthShot::Dusk) {
        p.storm=0;
        p.night=smoothstep(.03f,.86f,t);
        p.sunVisibility=1-p.night;
        return norm(.74f*r+(.12f-.51f*p.night)*u+.65f*h);
    }
    if(mode==EarthShot::Sunrise) {
        p.storm=0;
        p.night=.65f-.48f*smoothstep(.15f,.76f,t);
        // Walk around the limb to the requested lateral position and then
        // move the disc perpendicularly through its tangent (angular radius 0.266°).
        float lon=atanf((2*o.sunX-1)*tx)*D/R;
        V n=p.center/D, along=norm(h-n*dot(h,n));
        V meridian=along*cosf(lon)+r*sinf(lon);
        float elevation=-.018f+.055f*smoothstep(.015f,.96f,t);
        float a0=asinf(R/D)+elevation;
        p.sunVisibility=smoothstep(-.00465f,.011f,elevation);
        return norm(n*cosf(a0)+meridian*sinf(a0));
    }
    return norm(.62f*r+.74f*u-.31f*h);
}

inline V testPlanet(Planet& p) {
    return placeEarth(p,EarthShot::Day,.5f);
}
} // namespace lantern
