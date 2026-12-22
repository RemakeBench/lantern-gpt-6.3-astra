// Host code owns one OptiX device, a reusable cache of triangle acceleration
// structures, and film-resolution buffers. There is no fallback to CPU rendering.
#include "render.h"
#include "render_post_api.h"
#include <cuda.h>
#include <cuda_runtime_api.h>
#include <optix.h>
#include <optix_function_table_definition.h>
#include <optix_stubs.h>
#include <optix_stack_size.h>
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>
#include <utility>

namespace lantern::rt {
namespace {
static_assert(sizeof(V)==12&&sizeof(Tri)==16&&sizeof(Vertex)==32);
static_assert(sizeof(OptixMatrixMotionTransform)%OPTIX_TRANSFORM_BYTE_ALIGNMENT==0);
static_assert(std::is_trivially_copyable_v<Params>&&sizeof(Params)<4096);
static_assert(std::is_standard_layout_v<Vertex>&&std::is_standard_layout_v<Tri>);

inline void cudaCheck(cudaError_t status,const char* src,int line){
    if(status!=cudaSuccess)
        throw std::runtime_error(std::string(src)+" at render_gpu.cpp:"+std::to_string(line)+": "+cudaGetErrorString(status));
}
inline void optixCheck(OptixResult status,const char* src,int line,const char* log=""){
    if(status!=OPTIX_SUCCESS){
        std::string desc=std::to_string(int(status));
        if(g_optixFunctionTable.optixGetErrorName)desc+=" "+std::string(optixGetErrorName(status));
        if(g_optixFunctionTable.optixGetErrorString)desc+=" "+std::string(optixGetErrorString(status));
        if(status==OPTIX_ERROR_LIBRARY_NOT_FOUND)
            desc+=". libnvoptix.so.1 unavailable. Expose the NVIDIA graphics driver capability.";
        throw std::runtime_error(std::string(src)+" at render_gpu.cpp:"+std::to_string(line)+": "+desc+" "+log);
    }
}
#define CUDA_CHECK(call) cudaCheck((call),#call,__LINE__)
#define OPTIX_CHECK(call) optixCheck((call),#call,__LINE__)
#define OPTIX_LOG(call) do {log[0]=0;logLength=sizeof(log);auto rc=(call);log[sizeof(log)-1]=0;optixCheck(rc,#call,__LINE__,log);} while(0)

using Handle=OptixTraversableHandle;
constexpr size_t MiB=1024ull*1024;
struct Buffer {
    void* ptr=nullptr;
    size_t bytes=0;
    Buffer()=default;
    Buffer(const Buffer&)=delete;
    Buffer& operator=(const Buffer&)=delete;
    ~Buffer(){if(ptr)cudaFree(ptr);}
    template<class A=void> A* as()const{return static_cast<A*>(ptr);}
    CUdeviceptr address()const{return reinterpret_cast<CUdeviceptr>(ptr);}
    void reserve(size_t n){
        if(n<=bytes)return;
        if(ptr){CUDA_CHECK(cudaFree(ptr));ptr=nullptr;bytes=0;}
        size_t alloc=(n+255)&~size_t(255);
        CUDA_CHECK(cudaMalloc(&ptr,alloc));bytes=alloc;
    }
    template<class A> A* array(size_t n){reserve(n*sizeof(A));return as<A>();}
    template<class A> A* upload(const std::vector<A>& v,cudaStream_t stream){
        if(v.empty())return nullptr;
        size_t n=v.size()*sizeof(A);
        if(n>bytes)reserve(n+n/8);
        CUDA_CHECK(cudaMemcpyAsync(ptr,v.data(),n,cudaMemcpyHostToDevice,stream));
        return as<A>();
    }
};

// Distinguish geometry by topology and vertex positions. Surface masks and
// materials may vary while traversal data remains identical between frames.
struct GeoKey{
    uint64_t a,b;
    bool operator==(const GeoKey&)const=default;
};
struct GeoHash {size_t operator()(GeoKey k)const noexcept{return size_t(k.a^std::rotl(k.b,23));}};
GeoKey identity(const Mesh& m){
    uint64_t a=0xc1470d93fd859f75ull^m.vertices.size(),b=0x34eaff2657590b59ull^m.triangles.size();
    auto absorb=[&](uint32_t x,uint32_t y,uint32_t z){
        uint64_t d=(uint64_t(x)<<32)|y;
        a=std::rotl(a^d,29)*0x9126a29af568d233ull+z;
        b=std::rotl(b+a,35)*0x805e92e59a19e33bull+(d^uint64_t(z));
    };
    for(const auto& v:m.vertices)absorb(std::bit_cast<uint32_t>(v.p.x),std::bit_cast<uint32_t>(v.p.y),std::bit_cast<uint32_t>(v.p.z));
    for(const auto& t:m.triangles)absorb(t.a,t.b,t.c);
    return {a,b};
}
struct GasPool {
    std::unordered_map<GeoKey,Handle,GeoHash> cache;
    std::vector<std::unique_ptr<Buffer>> blocks;
    size_t total=0,offset=0;
    CUdeviceptr allocate(size_t bytes){
        constexpr size_t alignment=OPTIX_ACCEL_BUFFER_BYTE_ALIGNMENT;
        bytes=(bytes+alignment-1)&~(alignment-1);
        if(blocks.empty()||offset+bytes>blocks.back()->bytes) {
            blocks.push_back(std::make_unique<Buffer>());
            blocks.back()->reserve(std::max(bytes,64*MiB));
            offset=0;total+=blocks.back()->bytes;
        }
        CUdeviceptr r=blocks.back()->address()+offset;
        offset+=bytes;
        return r;
    }
    void bound(){
        if(total<=2048*MiB&&cache.size()<150000)return;
        // Only called at frame boundaries after the previous stream completed.
        cache.clear();blocks.clear();total=offset=0;
    }
};
void matrix(float* dst,const T& t){
    for(int i=0;i<3;++i){
        dst[4*i]=t.x[i];dst[4*i+1]=t.y[i];dst[4*i+2]=t.z[i];dst[4*i+3]=t.p[i];
    }
}
struct alignas(OPTIX_SBT_RECORD_ALIGNMENT) Record{char bytes[OPTIX_SBT_RECORD_HEADER_SIZE];};

class GpuRenderer final: public Renderer {
    Options opts;
    cudaStream_t stream=nullptr;
    OptixDeviceContext context=nullptr;
    OptixModule module=nullptr;
    OptixPipeline pipeline=nullptr;
    OptixProgramGroup programs[3]{};
    OptixShaderBindingTable sbt{};
    OptixDenoiser denoiser=nullptr;
    Buffer records,launch;
    Buffer vertices,triangles,offsets,instances,emitters,beams;
    Buffer gasScratch,ias,iasScratch,iasDesc,motion;
    GasPool pool;
    Buffer beauty,albedo,normal,coverage,sharp,filtered,reflections;
    Buffer denoiseState,denoiseScratch,intensity;
    Buffer haloBuffers[haloLevels],temporary,output;
    Halo halos{};
    std::vector<OptixInstance> desc;
    std::vector<OptixMatrixMotionTransform> motionKeys;
    std::vector<Handle> handles;
    std::vector<Params> batches;

    void initPipeline(){
        std::ifstream file(LANTERN_PTX,std::ios::binary);
        if(!file)throw std::runtime_error("missing OptiX PTX module " LANTERN_PTX);
        std::string ptx((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>{});
        char log[8192];size_t logLength;
        OptixModuleCompileOptions mco{};
        mco.maxRegisterCount=OPTIX_COMPILE_DEFAULT_MAX_REGISTER_COUNT;
        mco.optLevel=OPTIX_COMPILE_OPTIMIZATION_LEVEL_3;
        mco.debugLevel=OPTIX_COMPILE_DEBUG_LEVEL_NONE;
        OptixPipelineCompileOptions pco{};
        pco.usesMotionBlur=1;
        pco.traversableGraphFlags=OPTIX_TRAVERSABLE_GRAPH_FLAG_ALLOW_ANY;
        pco.numPayloadValues=5;
        pco.numAttributeValues=2;
        pco.exceptionFlags=OPTIX_EXCEPTION_FLAG_NONE;
        pco.pipelineLaunchParamsVariableName="lanternParams";
        pco.usesPrimitiveTypeFlags=OPTIX_PRIMITIVE_TYPE_FLAGS_TRIANGLE;
        OPTIX_LOG(optixModuleCreate(context,&mco,&pco,ptx.c_str(),ptx.size(),log,&logLength,&module));
        OptixProgramGroupOptions pgo{};
        OptixProgramGroupDesc d[3]{};
        d[0].kind=OPTIX_PROGRAM_GROUP_KIND_RAYGEN;
        d[0].raygen.module=module;d[0].raygen.entryFunctionName="__raygen__film";
        d[1].kind=OPTIX_PROGRAM_GROUP_KIND_MISS;
        d[1].miss.module=module;d[1].miss.entryFunctionName="__miss__empty";
        d[2].kind=OPTIX_PROGRAM_GROUP_KIND_HITGROUP;
        d[2].hitgroup.moduleCH=module;d[2].hitgroup.entryFunctionNameCH="__closesthit__surface";
        OPTIX_LOG(optixProgramGroupCreate(context,d,3,&pgo,log,&logLength,programs));
        OptixPipelineLinkOptions plo{};plo.maxTraceDepth=1;
        OPTIX_LOG(optixPipelineCreate(context,&pco,&plo,programs,3,log,&logLength,&pipeline));
        OptixStackSizes sizes{};
        Record rec[3]{};
        for(int i=0;i<3;i++){
            OPTIX_CHECK(optixUtilAccumulateStackSizes(programs[i],&sizes,pipeline));
            OPTIX_CHECK(optixSbtRecordPackHeader(programs[i],rec+i));
        }
        unsigned t=0,s=0,c=0;
        OPTIX_CHECK(optixUtilComputeStackSizes(&sizes,1,0,0,&t,&s,&c));
        OPTIX_CHECK(optixPipelineSetStackSize(pipeline,t,s,c,3));
        records.reserve(sizeof rec);
        CUDA_CHECK(cudaMemcpy(records.ptr,rec,sizeof rec,cudaMemcpyHostToDevice));
        sbt.raygenRecord=records.address();
        sbt.missRecordBase=records.address()+sizeof(Record);
        sbt.missRecordCount=1;sbt.missRecordStrideInBytes=sizeof(Record);
        sbt.hitgroupRecordBase=records.address()+2*sizeof(Record);
        sbt.hitgroupRecordCount=1;sbt.hitgroupRecordStrideInBytes=sizeof(Record);
        launch.reserve(sizeof(Params));
    }

    void initFilm(){
        int w=opts.width,h=opts.height;
        size_t n=size_t(w)*h;
        beauty.array<V>(n);albedo.array<V>(n);normal.array<V>(n);coverage.array<V>(n);
        sharp.array<V>(n);output.array<unsigned char>(n*3);
        for(int i=0;i<haloLevels;++i){
            w=(w+1)/2;h=(h+1)/2;
            halos.levels[i]={haloBuffers[i].array<V>(size_t(w)*h),w,h};
            if(i==0)temporary.array<V>(size_t(w)*h);
        }
        if(!opts.denoise)return;
        filtered.array<V>(n);
        OptixDenoiserOptions setup{};
        setup.guideAlbedo=1;setup.guideNormal=1;
        OPTIX_CHECK(optixDenoiserCreate(context,OPTIX_DENOISER_MODEL_KIND_HDR,&setup,&denoiser));
        OptixDenoiserSizes sizes{};
        OPTIX_CHECK(optixDenoiserComputeMemoryResources(denoiser,opts.width,opts.height,&sizes));
        denoiseState.reserve(sizes.stateSizeInBytes);
        denoiseScratch.reserve(std::max(sizes.withoutOverlapScratchSizeInBytes,sizes.computeIntensitySizeInBytes));
        intensity.reserve(sizeof(float));
        OPTIX_CHECK(optixDenoiserSetup(denoiser,stream,opts.width,opts.height,
            denoiseState.address(),denoiseState.bytes,denoiseScratch.address(),denoiseScratch.bytes));
    }
    void filter(){
        if(!denoiser)return;
        auto image=[&](Buffer& src){
            return OptixImage2D{src.address(),unsigned(opts.width),unsigned(opts.height),
                unsigned(opts.width*sizeof(V)),unsigned(sizeof(V)),OPTIX_PIXEL_FORMAT_FLOAT3};
        };
        OptixDenoiserGuideLayer guide{};
        guide.albedo=image(albedo);guide.normal=image(normal);
        OptixDenoiserLayer layer{};
        layer.input=image(coverage);layer.output=image(filtered);
        OptixDenoiserParams den{};
        den.blendFactor=opts.rawMix;den.hdrIntensity=intensity.address();
        OPTIX_CHECK(optixDenoiserComputeIntensity(denoiser,stream,&layer.input,intensity.address(),
            denoiseScratch.address(),denoiseScratch.bytes));
        OPTIX_CHECK(optixDenoiserInvoke(denoiser,stream,&den,denoiseState.address(),denoiseState.bytes,
            &guide,&layer,1,0,0,denoiseScratch.address(),denoiseScratch.bytes));
    }

    Handle gas(const Mesh& m,MeshOffset offset,Statistics& stats){
        if(m.triangles.empty())return 0;
        GeoKey key=identity(m);
        if(auto it=pool.cache.find(key);it!=pool.cache.end())return it->second;
        CUdeviceptr vertex=vertices.address()+size_t(offset.vertex)*sizeof(Vertex);
        unsigned flags=OPTIX_GEOMETRY_FLAG_DISABLE_ANYHIT;
        OptixBuildInput input{};
        input.type=OPTIX_BUILD_INPUT_TYPE_TRIANGLES;
        auto& trianglesInput=input.triangleArray;
        trianglesInput.vertexBuffers=&vertex;
        trianglesInput.numVertices=unsigned(m.vertices.size());
        trianglesInput.vertexFormat=OPTIX_VERTEX_FORMAT_FLOAT3;
        trianglesInput.vertexStrideInBytes=sizeof(Vertex);
        trianglesInput.indexBuffer=triangles.address()+size_t(offset.tri)*sizeof(Tri);
        trianglesInput.numIndexTriplets=unsigned(m.triangles.size());
        trianglesInput.indexFormat=OPTIX_INDICES_FORMAT_UNSIGNED_INT3;
        trianglesInput.indexStrideInBytes=sizeof(Tri);
        trianglesInput.flags=&flags;trianglesInput.numSbtRecords=1;
        OptixAccelBuildOptions cfg{};
        cfg.buildFlags=OPTIX_BUILD_FLAG_PREFER_FAST_TRACE;
        cfg.operation=OPTIX_BUILD_OPERATION_BUILD;
        OptixAccelBufferSizes sizes{};
        OPTIX_CHECK(optixAccelComputeMemoryUsage(context,&cfg,&input,1,&sizes));
        if(sizes.tempSizeInBytes>gasScratch.bytes)
            gasScratch.reserve(std::max(size_t(4*MiB),sizes.tempSizeInBytes+sizes.tempSizeInBytes/4));
        CUdeviceptr dest=pool.allocate(sizes.outputSizeInBytes);
        Handle h=0;
        OPTIX_CHECK(optixAccelBuild(context,stream,&cfg,&input,1,
                    gasScratch.address(),gasScratch.bytes,dest,sizes.outputSizeInBytes,&h,nullptr,0));
        pool.cache.emplace(key,h);stats.newBuilds++;
        return h;
    }

    Handle build(const Scene& scene,const Packed& pack,Params& p,Statistics& stats){
        if(scene.instances.empty())return 0;
        pool.bound();
        p.vertices=vertices.upload(pack.vertices,stream);
        p.triangles=triangles.upload(pack.triangles,stream);
        p.meshes=offsets.upload(pack.offsets,stream);
        p.instances=instances.upload(scene.instances,stream);
        p.materials=nullptr;
        p.lights=emitters.upload(pack.lights,stream);
        p.beams=beams.upload(scene.beams,stream);
        handles.resize(scene.meshes.size());
        for(size_t i=0;i<handles.size();++i)
            handles[i]=gas(scene.meshes[i],pack.offsets[i],stats);
        desc.assign(scene.instances.size(),OptixInstance{});
        motionKeys.clear();
        auto moves=[&](const Instance& i){return p.cam.shutter>0&&len2(i.velocity)+len2(i.angular)>1.e-18f;};
        size_t count=std::count_if(scene.instances.begin(),scene.instances.end(),moves);
        motion.array<OptixMatrixMotionTransform>(count);motionKeys.reserve(count);
        for(size_t j=0;j<desc.size();++j){
            auto& entry=desc[j];
            auto& inst=scene.instances[j];
            entry.instanceId=unsigned(j);
            int kind=inst.mat<0?PLAIN:scene.materials[inst.mat].kind;
            entry.visibilityMask=kind==GLASS||kind==WATER?2:1;
            Handle child=handles[inst.mesh];
            if(moves(inst)){
                matrix(entry.transform,T{});
                OptixMatrixMotionTransform keys{};
                keys.child=child;
                keys.motionOptions={2,0,0,1};
                matrix(keys.transform[0],atTime(inst,-p.cam.shutter*.5f));
                matrix(keys.transform[1],atTime(inst, p.cam.shutter*.5f));
                CUdeviceptr address=motion.address()+motionKeys.size()*sizeof(keys);
                OPTIX_CHECK(optixConvertPointerToTraversableHandle(context,address,
                    OPTIX_TRAVERSABLE_TYPE_MATRIX_MOTION_TRANSFORM,&entry.traversableHandle));
                motionKeys.push_back(keys);
                ++stats.moving;
            }else{
                matrix(entry.transform,inst.transform);
                entry.traversableHandle=child;
            }
        }
        motion.upload(motionKeys,stream);
        iasDesc.upload(desc,stream);
        OptixBuildInput input{};
        input.type=OPTIX_BUILD_INPUT_TYPE_INSTANCES;
        input.instanceArray.instances=iasDesc.address();
        input.instanceArray.numInstances=unsigned(desc.size());
        OptixAccelBuildOptions cfg{};
        cfg.buildFlags=OPTIX_BUILD_FLAG_PREFER_FAST_TRACE;
        cfg.operation=OPTIX_BUILD_OPERATION_BUILD;
        OptixAccelBufferSizes sizes{};
        OPTIX_CHECK(optixAccelComputeMemoryUsage(context,&cfg,&input,1,&sizes));
        if(iasScratch.bytes<sizes.tempSizeInBytes)iasScratch.reserve(sizes.tempSizeInBytes+sizes.tempSizeInBytes/5);
        if(ias.bytes<sizes.outputSizeInBytes)ias.reserve(sizes.outputSizeInBytes+sizes.outputSizeInBytes/5);
        Handle root=0;
        OPTIX_CHECK(optixAccelBuild(context,stream,&cfg,&input,1,iasScratch.address(),iasScratch.bytes,
            ias.address(),ias.bytes,&root,nullptr,0));
        return root;
    }
    Buffer material;
public:
    explicit GpuRenderer(const Options& o):opts(o){
        Timer t;
        CUDA_CHECK(cudaSetDevice(0));
        CUDA_CHECK(cudaFree(nullptr));
        cudaDeviceProp props{};
        CUDA_CHECK(cudaGetDeviceProperties(&props,0));
        int runtime=0,driver=0;
        CUDA_CHECK(cudaRuntimeGetVersion(&runtime));
        CUDA_CHECK(cudaDriverGetVersion(&driver));
        std::fprintf(stderr,"CUDA device=0 name=\"%s\" compute=%d.%d vram_mib=%zu sm=%d runtime=%d driver_api=%d\n",
            props.name,props.major,props.minor,props.totalGlobalMem/MiB,props.multiProcessorCount,runtime,driver);
        OPTIX_CHECK(optixInit());
        OptixDeviceContextOptions cfg{};
        cfg.logCallbackFunction=[](unsigned level,const char* tag,const char* message,void*){
            std::fprintf(stderr,"OPTIX level=%u tag=%s %s\n",level,tag,message);
        };
        cfg.logCallbackLevel=2;
        OPTIX_CHECK(optixDeviceContextCreate(nullptr,&cfg,&context));
        CUDA_CHECK(cudaStreamCreateWithFlags(&stream,cudaStreamNonBlocking));
        initPipeline();initFilm();
        CUDA_CHECK(cudaStreamSynchronize(stream));
        size_t free=0,total=0;CUDA_CHECK(cudaMemGetInfo(&free,&total));
        std::fprintf(stderr,"DEVICE backend=OptiX sdk=%d device=0 name=\"%s\" sm=%d.%d memory_mib=%zu free_mib=%zu denoiser=%s width=%d height=%d startup=%.4fs\n",
            OPTIX_VERSION,props.name,props.major,props.minor,total/MiB,free/MiB,
            denoiser?"HDR+albedo+normal":"off",opts.width,opts.height,t.elapsed());
    }
    ~GpuRenderer()override{
        if(stream)cudaStreamSynchronize(stream);
        if(denoiser)optixDenoiserDestroy(denoiser);
        if(pipeline)optixPipelineDestroy(pipeline);
        for(auto group:programs)if(group)optixProgramGroupDestroy(group);
        if(module)optixModuleDestroy(module);
        if(context)optixDeviceContextDestroy(context);
        if(stream)cudaStreamDestroy(stream);
    }
    Image render(const Scene& scene,const Packed& pack,Statistics& stats)override{
        Timer t;
        Params p=pack.p;
        p.beauty=beauty.as<V>();p.albedo=albedo.as<V>();p.normal=normal.as<V>();
        p.coverage=coverage.as<V>();p.sharp=sharp.as<V>();
        p.world=build(scene,pack,p,stats);
        p.materials=material.upload(scene.materials,stream);
        // Empty test scenes still launch the identical camera/sky pipeline.
        if(!p.world){p.nBeams=p.nLights=0;p.beams=nullptr;p.lights=nullptr;}
        if(p.planet.enabled&&p.world){
            p.envSize=p.w<=1280?256:512;
            p.env=reflections.array<V>(size_t(p.envSize)*p.envSize*6);
        }
        CUDA_CHECK(cudaStreamSynchronize(stream));stats.accel=t.elapsed();
        if(p.envSize)launchReflections(p,reflections.as<V>(),stream);
        CUDA_CHECK(cudaGetLastError());
        batches.clear();batches.reserve((p.spp+opts.batch-1)/opts.batch);
        for(int start=0;start<p.spp;start+=opts.batch){
            p.sampleBegin=start;p.sampleEnd=std::min(p.spp,start+opts.batch);
            batches.push_back(p);
            CUDA_CHECK(cudaMemcpyAsync(launch.ptr,&batches.back(),sizeof(Params),cudaMemcpyHostToDevice,stream));
            OPTIX_CHECK(optixLaunch(pipeline,stream,launch.address(),sizeof(Params),&sbt,p.w,p.h,1));
        }
        if(p.planet.enabled)launchSky(p,stream);
        CUDA_CHECK(cudaGetLastError());
        CUDA_CHECK(cudaStreamSynchronize(stream));stats.trace=t.elapsed()-stats.accel;
        bool useFilter=denoiser&&p.world;
        if(useFilter){
            launchSuppressOutliers(p,stream);
            CUDA_CHECK(cudaGetLastError());
            filter();
        }
        CUDA_CHECK(cudaStreamSynchronize(stream));
        stats.denoise=t.elapsed()-stats.accel-stats.trace;
        Lens lens{p.w,p.h,p.frame,p.cam.exposure,opts.bloom,opts.grain,p.cam.visor};
        launchFinish(p,useFilter?filtered.as<V>():nullptr,lens,halos,temporary.as<V>(),output.as<unsigned char>(),stream);
        CUDA_CHECK(cudaGetLastError());
        Image rgb(size_t(p.w)*p.h*3);
        CUDA_CHECK(cudaMemcpyAsync(rgb.data(),output.ptr,rgb.size(),cudaMemcpyDeviceToHost,stream));
        CUDA_CHECK(cudaStreamSynchronize(stream));
        stats.post=t.elapsed()-stats.accel-stats.trace-stats.denoise;
        return rgb;
    }
};
} // namespace
std::unique_ptr<Renderer> createRenderer(const Options& o){return std::make_unique<GpuRenderer>(o);}
} // namespace lantern::rt
