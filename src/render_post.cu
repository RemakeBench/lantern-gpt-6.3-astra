#include <cuda_runtime.h>
#include "render_post_api.h"

namespace lantern::rt {
namespace {
constexpr int bx=16,by=16;
dim3 grid(int w,int h,int z=1){return dim3((w+bx-1)/bx,(h+by-1)/by,z);}
__device__ __forceinline__ int tx(){return blockIdx.x*blockDim.x+threadIdx.x;}
__device__ __forceinline__ int ty(){return blockIdx.y*blockDim.y+threadIdx.y;}
__global__ void environment(Params p,V* env){
    int x=tx(),y=ty(),face=blockIdx.z;
    if(x>=p.envSize||y>=p.envSize)return;
    env[(face*p.envSize+y)*p.envSize+x]=reflectionTexel(p,x,y,face);
}
__global__ void skyLayer(Params p){
    int x=tx(),y=ty();
    if(x<p.w&&y<p.h)cameraSky(p,x,y);
}
// Guard the spatial filter from isolated path spikes. Direct luminous ink,
 // fixture filaments and the procedural sky do not enter this buffer. A hot
 // neighbour leaves thin connected highlights and hard sunlit edges alone.
__global__ void suppressOutliers(Params p){
    int x=tx(),y=ty();
    if(x>=p.w||y>=p.h)return;
    int i=y*p.w+x;
    V c=p.beauty[i];
    float floor=.09f/p.cam.exposure;
    float top=maxc(c);
    if(top>floor&&x>0&&y>0&&x+1<p.w&&y+1<p.h){
        float support=0;
        for(int j=-1;j<=1;++j)for(int k=-1;k<=1;++k)
            if(j||k)support=fmaxf(support,maxc(p.beauty[i+j*p.w+k]));
        float limit=3.25f*support+floor;
        if(top>limit){
            float extra=top-limit;
            c*=(limit+extra/(1+extra/(.55f*limit)))/top;
        }
    }
    // The sky pass has consumed the coverage array, so reuse it as scratch.
    p.coverage[i]=c;
}
__global__ void protectLayer(Params p,const V* filtered){
    int x=tx(),y=ty();
    if(x>=p.w||y>=p.h)return;
    int i=y*p.w+x;
    p.beauty[i]=(filtered?filtered[i]:p.beauty[i])+p.sharp[i];
}
__global__ void reduceLayer(Plane src,Plane dst,float exposure){
    int x=tx(),y=ty();
    if(x<dst.w&&y<dst.h)dst.data[y*dst.w+x]=down(src,x,y,exposure);
}
__global__ void diffuseLayer(Plane src,Plane dst,int dx,int dy){
    int x=tx(),y=ty();
    if(x<dst.w&&y<dst.h)dst.data[y*dst.w+x]=blur(src,x,y,dx,dy);
}
__global__ void compose(Lens lens,Plane src,Halo halo,unsigned char* rgb){
    int x=tx(),y=ty();
    if(x<src.w&&y<src.h)finish(lens,src,halo,rgb,x,y);
}
} // namespace
void launchReflections(const Params& p,V* env,cudaStream_t stream){
    environment<<<grid(p.envSize,p.envSize,6),dim3(bx,by),0,stream>>>(p,env);
}
void launchSky(const Params& p,cudaStream_t stream){
    skyLayer<<<grid(p.w,p.h),dim3(bx,by),0,stream>>>(p);
}
void launchSuppressOutliers(const Params& p,cudaStream_t stream){
    suppressOutliers<<<grid(p.w,p.h),dim3(bx,by),0,stream>>>(p);
}
void launchFinish(const Params& p,const V* filtered,const Lens& lens,const Halo& halos,V* temp,
                  unsigned char* rgb,cudaStream_t stream){
    dim3 block(bx,by),full=grid(p.w,p.h);
    protectLayer<<<full,block,0,stream>>>(p,filtered);
    Plane beauty{p.beauty,p.w,p.h},src=beauty;
    for(int i=0;i<haloLevels;i++){
        Plane dst=halos.levels[i],tmp{temp,dst.w,dst.h};
        dim3 shape=grid(dst.w,dst.h);
        reduceLayer<<<shape,block,0,stream>>>(src,dst,i==0?lens.exposure:0);
        diffuseLayer<<<shape,block,0,stream>>>(dst,tmp,1,0);
        diffuseLayer<<<shape,block,0,stream>>>(tmp,dst,0,1);
        src=dst;
    }
    compose<<<full,block,0,stream>>>(lens,beauty,halos,rgb);
}
} // namespace lantern::rt
