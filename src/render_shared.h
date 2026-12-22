#pragma once
#include "core.h"

namespace lantern::rt {

#ifdef __CUDACC__
#define LAN_DEV __device__ __forceinline__
#else
#define LAN_DEV inline
#endif

struct MeshOffset { unsigned vertex=0,tri=0; };
struct Emitter {
    V p,Le,u,v;           // centre, radiance or power, and half-axes
    V n,dir;              // emitter plane normal, spot direction
    float area,weight;
    float cone0,cone1;     // cosine penumbra limits
};
struct Params {
    unsigned long long world=0;
    const Vertex* vertices=nullptr;
    const Tri* triangles=nullptr;
    const MeshOffset* meshes=nullptr;
    const Instance* instances=nullptr;
    const Material* materials=nullptr;
    const Emitter* lights=nullptr;
    const Beam* beams=nullptr;
    const V* env=nullptr;       // six square HDR reflection faces
    int envSize=0;
    int nLights=0,nBeams=0,nMat=0;
    Camera cam;
    Planet planet;
    V sunDir,sun,ambient,background,fogColor;
    float fog=0,fogDistance=7,sunRadius=.00465f,pixelAngle=0;
    int frame=1,w=0,h=0,spp=1,bounces=3,clay=0,skySpp=1;
    int volumeSteps=6;
    // Linear buffers before tone mapping, denoiser guide channels and directly seen radiance.
    V *beauty=nullptr,*albedo=nullptr,*normal=nullptr;
    V *coverage=nullptr,*sharp=nullptr;
    int sampleBegin=0,sampleEnd=0;
};
struct Ray {V o,d;float time=.5f;};
struct Hit {float t,u,v;int inst,tri;};
struct Pixel {V beauty,albedo,normal,sky,sharp;};

// The OptiX motion matrix linearly interpolates these same two endpoints.
HD T atTime(const Instance& i,float offset) {
    T t=i.transform;
    if(len2(i.angular)>1e-18f){
        T rot=axisAngle(i.angular,offset*len(i.angular));
        t.x=rot.vec(t.x);t.y=rot.vec(t.y);t.z=rot.vec(t.z);
    }
    t.p+=i.velocity*offset;return t;
}
HD T cameraBasis(const Camera& c,float dt=0){
    V eye=c.eye+c.velocity*dt;
    T t=alignZ(eye-c.target-c.targetVelocity*dt,c.up)*rz(c.roll);
    t.p=eye;return t;
}
HD V cameraDirection(const Params& p,const T& t,float x,float y) {
    return norm(t.x*((x-p.w*.5f)*p.pixelAngle)+t.y*((p.h*.5f-y)*p.pixelAngle)-t.z);
}
HD V cubeRay(int face,float x,float y){
    V d;
    switch(face) {
    case 0:d={1,y,x};break;
    case 1:d={-1,y,x};break;
    case 2:d={x,1,y};break;
    case 3:d={x,-1,y};break;
    case 4:d={x,y,1};break;
    default:d={x,y,-1};break;
    }
    return norm(d);
}
HD V sampleEnv(const Params& p,V d) {
    if(!p.envSize)return p.background;
    V a=vabs(d);
    float s,t;int face;
    if(a.x>=a.y&&a.x>=a.z){s=d.z/a.x;t=d.y/a.x;face=d.x>0?0:1;}
    else if(a.y>=a.z){s=d.x/a.y;t=d.z/a.y;face=d.y>0?2:3;}
    else{s=d.x/a.z;t=d.y/a.z;face=d.z>0?4:5;}
    int n=p.envSize; const V* tex=p.env+face*n*n;
    float sx=(s+1)*.5f*(n-1),sy=(t+1)*.5f*(n-1);
    int x=int(fminf(n-2,fmaxf(0,sx))),y=int(fminf(n-2,fmaxf(0,sy)));
    tex+=y*n+x;
    return mix(mix(tex[0],tex[1],sx-x),mix(tex[n],tex[n+1],sx-x),sy-y);
}

} // namespace lantern::rt
