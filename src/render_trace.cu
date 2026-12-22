#include <optix.h>
#include "render_integrate.h"

using namespace lantern;
using namespace lantern::rt;

// OptiX copies the launch block into constant memory. Raw aligned storage keeps
// CUDA from emitting a static constructor for any of the camera's vector fields.
extern "C" {
__constant__ __align__(16) unsigned char lanternParams[sizeof(Params)];
}
namespace {
__device__ __forceinline__ float3 vec3(V a){return make_float3(a.x,a.y,a.z);}
struct OptixTrace {
    OptixTraversableHandle world;
    __device__ __forceinline__ Hit intersect(const Ray& ray,float limit)const{
        if(!world)return {limit,0,0,-1,0};
        unsigned id=~0u,tri=0,t=0,u=0,v=0;
        optixTrace(world,vec3(ray.o),vec3(ray.d),.0000005f,limit,ray.time,
            OptixVisibilityMask(3),OPTIX_RAY_FLAG_DISABLE_ANYHIT,0,1,0,
            id,tri,t,u,v);
        return {__uint_as_float(t),__uint_as_float(u),__uint_as_float(v),int(id),int(tri)};
    }
    __device__ __forceinline__ bool blocked(const Ray& ray,float limit)const{
        if(!world||limit<=.0000005f)return false;
        unsigned id=0;
        optixTrace(world,vec3(ray.o),vec3(ray.d),.0000005f,limit,ray.time,
            OptixVisibilityMask(1),OPTIX_RAY_FLAG_DISABLE_ANYHIT|OPTIX_RAY_FLAG_TERMINATE_ON_FIRST_HIT|
            OPTIX_RAY_FLAG_DISABLE_CLOSESTHIT,0,1,0,id);
        return id!=~0u;
    }
};
}
extern "C" __global__ void __miss__empty(){
    optixSetPayload_0(~0u);
}
extern "C" __global__ void __closesthit__surface(){
    float2 uv=optixGetTriangleBarycentrics();
    optixSetPayload_0(optixGetInstanceId());
    optixSetPayload_1(optixGetPrimitiveIndex());
    optixSetPayload_2(__float_as_uint(optixGetRayTmax()));
    optixSetPayload_3(__float_as_uint(uv.x));
    optixSetPayload_4(__float_as_uint(uv.y));
}
extern "C" __global__ void __raygen__film(){
    const Params& p=*reinterpret_cast<const Params*>(lanternParams);
    uint3 ij=optixGetLaunchIndex();
    integratePixel(p,OptixTrace{p.world},int(ij.x),int(ij.y));
}
