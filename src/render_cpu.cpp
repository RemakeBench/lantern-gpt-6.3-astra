// This single-threaded diagnostic target shares the film's shaders. Its own
// small two-level BVH exists solely for camera/material smoke tests without CUDA.
#include "render.h"
#include "render_integrate.h"
#include "render_post.h"
#include <algorithm>
#include <numeric>
#include <stdexcept>
#ifdef __APPLE__
#include <sys/resource.h>
#endif

namespace lantern::rt {
namespace {
struct Box {
    V lo=1.e25f,hi=-1.e25f;
    V center() const{return .5f*(lo+hi);}
    void add(V p){lo=vmin(lo,p);hi=vmax(hi,p);}
    void merge(const Box& b){add(b.lo);add(b.hi);}
    Box transformed(const T& t) const{
        V h=(hi-lo)*.5f;
        V r=h.x*vabs(t.x)+h.y*vabs(t.y)+h.z*vabs(t.z)+.000002f;
        V p=t.point(center());
        return {p-r,p+r};
    }
    float near(const Ray& r,V inverse,float t)const{
        V a=(lo-r.o)*inverse,b=(hi-r.o)*inverse;
        float loT=fmaxf(0,maxc(vmin(a,b))),hiT=fminf(t,minc(vmax(a,b)));
        return loT<=hiT?loT:1e30f;
    }
};
struct Node {Box box;int first=0,count=0,left=0,right=0;};
struct Tree {
    std::vector<Node> nodes;
    std::vector<int> order;
    void build(const std::vector<Box>& boxes){
        if(boxes.empty())return;
        order.resize(boxes.size());std::iota(order.begin(),order.end(),0);
        nodes.reserve(boxes.size());split(boxes,0,int(boxes.size()));
    }
    int split(const std::vector<Box>& refs,int start,int end){
        Node n;
        Box centers;
        for(int i=start;i<end;i++){
            auto& b=refs[order[i]];
            n.box.merge(b);centers.add(b.center());
        }
        int index=int(nodes.size());nodes.emplace_back();
        if(end-start<=5){n.first=start;n.count=end-start;}
        else{
            V d=centers.hi-centers.lo;
            int axis=d.x>d.y?(d.x>d.z?0:2):(d.y>d.z?1:2);
            int mid=(start+end)/2;
            std::nth_element(order.begin()+start,order.begin()+mid,order.begin()+end,
                [&](int i,int j){return refs[i].center()[axis]<refs[j].center()[axis];});
            n.left=split(refs,start,mid);n.right=split(refs,mid,end);
        }
        nodes[index]=n;
        return index;
    }
    template<class Visit> bool walk(const Ray& r,float& limit,Visit visit)const{
        if(nodes.empty())return false;
        V inv;
        for(int k=0;k<3;++k)inv[k]=r.d[k]!=0?1/r.d[k]:1.e30f;
        if(nodes[0].box.near(r,inv,limit)>limit)return false;
        int todo[64]={0},count=1;
        while(count){
            const Node& n=nodes[todo[--count]];
            if(n.count){
                for(int k=n.first;k<n.first+n.count;++k)if(visit(order[k]))return true;
            }else{
                float l=nodes[n.left].box.near(r,inv,limit),b=nodes[n.right].box.near(r,inv,limit);
                if(l<b){
                    if(b<limit)todo[count++]=n.right;
                    if(l<limit)todo[count++]=n.left;
                }else{
                    if(l<limit)todo[count++]=n.left;
                    if(b<limit)todo[count++]=n.right;
                }
            }
        }
        return false;
    }
};
struct CpuTrace {
    const Scene& s;
    const Params& p;
    std::vector<Tree> bvh;
    Tree top;
    struct Obj {T inv;bool moving,transmits;};
    std::vector<Obj> objects;
    CpuTrace(const Scene& scene,const Params& params,Statistics& stats):s(scene),p(params){
        std::vector<Box> boxes;
        bvh.resize(s.meshes.size());
        for(size_t i=0;i<s.meshes.size();++i){
            auto& mesh=s.meshes[i];
            boxes.resize(mesh.triangles.size());
            for(size_t j=0;j<boxes.size();++j){
                auto t=mesh.triangles[j];Box b;
                b.add(mesh.vertices[t.a].p);b.add(mesh.vertices[t.b].p);b.add(mesh.vertices[t.c].p);
                boxes[j]=b;
            }
            bvh[i].build(boxes);
        }
        boxes.resize(s.instances.size());objects.resize(s.instances.size());
        for(size_t i=0;i<boxes.size();++i){
            const Instance& m=s.instances[i];
            bool moving=p.cam.shutter>0&&(len2(m.velocity)+len2(m.angular)>1e-18f);
            int kind=m.mat<0?PLAIN:s.materials[m.mat].kind;
            objects[i]={inverse(m.transform),moving,kind==GLASS||kind==WATER};
            const Box& b=bvh[m.mesh].nodes[0].box;
            boxes[i]=b.transformed(m.transform);
            if(moving){
                boxes[i].merge(b.transformed(atTime(m,-p.cam.shutter*.5f)));
                boxes[i].merge(b.transformed(atTime(m,p.cam.shutter*.5f)));stats.moving++;
            }
        }
        top.build(boxes);
    }
    template<bool shadow>
    Hit query(const Ray& ray,float limit) const{
        Hit h{limit,0,0,-1,0};
        top.walk(ray,h.t,[&](int id){
            auto& in=s.instances[id];auto& obj=objects[id];
            if(shadow&&obj.transmits)return false;
            T inv=obj.moving?inverse(atTime(in,(ray.time-.5f)*p.cam.shutter)):obj.inv;
            Ray local={inv.point(ray.o),inv.vec(ray.d),ray.time};
            const Mesh& m=s.meshes[in.mesh];
            return bvh[in.mesh].walk(local,h.t,[&](int tri){
                Tri q=m.triangles[tri];
                V a=m.vertices[q.a].p;
                V e1=m.vertices[q.b].p-a,e2=m.vertices[q.c].p-a;
                V v=cross(local.d,e2);
                float det=dot(e1,v);
                if(fabsf(det)<1e-17f)return false;
                V d=local.o-a;
                float u=dot(d,v)/det;
                if(u<0||u>1)return false;
                V w=cross(d,e1);
                float b=dot(local.d,w)/det;
                if(b<0||u+b>1)return false;
                float t=dot(e2,w)/det;
                if(t<.0000005f||t>=h.t)return false;
                h={t,u,b,id,tri};
                return shadow;
            });
        });
        return h;
    }
    Hit intersect(const Ray& r,float maxT)const{return query<false>(r,maxT);}
    bool blocked(const Ray& r,float maxT)const{return query<true>(r,maxT).inst>=0;}
};

struct CpuRenderer final: Renderer {
    Options opts;
    Timer job;
    explicit CpuRenderer(const Options& options):opts(options){
#ifdef __APPLE__
        if(getpriority(PRIO_PROCESS,0)<19)throw std::runtime_error("start diagnostic with nice -n 20");
#endif
        std::fprintf(stderr,"DEVICE single-thread CPU smoke test, 320x180 4 spp maximum, no denoiser\n");
    }
    Image render(const Scene& s,const Packed& pack,Statistics& stats)override{
        Timer timer;
        Params p=pack.p;
        CpuTrace trace(s,p,stats);
        stats.accel=timer.elapsed();
        size_t n=size_t(p.w)*p.h;
        std::vector<V> beauty(n),normal(n),albedo(n),coverage(n),env;
        std::vector<V> sharp(n);
        p.beauty=beauty.data();p.normal=normal.data();p.albedo=albedo.data();p.coverage=coverage.data();p.sharp=sharp.data();
        if(p.planet.enabled&&!s.instances.empty()){
            p.envSize=48;
            env.resize(6*p.envSize*p.envSize);
            for(int f=0;f<6;++f)for(int y=0;y<p.envSize;++y)for(int x=0;x<p.envSize;++x)
                env[(f*p.envSize+y)*p.envSize+x]=reflectionTexel(p,x,y,f);
            p.env=env.data();
        }
        for(int y=0;y<p.h;++y){
            if(job.elapsed()>49)throw std::runtime_error("diagnostic time limit reached");
            for(int x=0;x<p.w;++x){
                integratePixel(p,trace,x,y);cameraSky(p,x,y);
                beauty[y*p.w+x]+=sharp[y*p.w+x];
            }
        }
        stats.trace=timer.elapsed()-stats.accel;
        Lens lens{p.w,p.h,p.frame,p.cam.exposure,opts.bloom,opts.grain,p.cam.visor};
        Image output(n*3);
        std::vector<V> glow[haloLevels],temporary;
        Halo halos;
        Plane src{p.beauty,p.w,p.h};
        for(int k=0;k<haloLevels;++k){
            int w=(src.w+1)/2,h=(src.h+1)/2;
            glow[k].resize(w*h);temporary.resize(w*h);
            Plane dst{glow[k].data(),w,h},tmp{temporary.data(),w,h};
            for(int y=0;y<h;++y)for(int x=0;x<w;++x)dst.data[y*w+x]=down(src,x,y,k==0?p.cam.exposure:0);
            for(int y=0;y<h;++y)for(int x=0;x<w;++x)tmp.data[y*w+x]=blur(dst,x,y,1,0);
            for(int y=0;y<h;++y)for(int x=0;x<w;++x)dst.data[y*w+x]=blur(tmp,x,y,0,1);
            halos.levels[k]=src=dst;
        }
        for(int y=0;y<p.h;++y)for(int x=0;x<p.w;++x)
            finish(lens,{p.beauty,p.w,p.h},halos,output.data(),x,y);
        stats.post=timer.elapsed()-stats.trace-stats.accel;
        return output;
    }
};
} // namespace
std::unique_ptr<Renderer> createRenderer(const Options& o){return std::make_unique<CpuRenderer>(o);}
} // namespace lantern::rt
