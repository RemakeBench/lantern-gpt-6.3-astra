// LANTERN / Lumen. Diffuse lightmap, ambient visibility and probe baker.
//
// Single translation unit for the authorised RunPod. Compile with nvcc -x cu
// for CUDA or with an ordinary C++20 compiler for the threaded implementation.
// See README.md and MAPPING.md beside this file.
//
// This game-only tracer uses the virtual two-sided emitter convention from
// LANTERN/src/core.h. Conditional area-light / scattering MIS follows the
// film's src/render_integrate.h. Film lighting and material colours below
// have their originating scene named at the point of use. The proxy scene,
// spatial emitter tables, transport, projection and reconstruction are new.
// No film frames, player models, imported assets or image libraries needed.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#ifdef __CUDACC__
#include <cuda_runtime.h>
#define BOTH __host__ __device__
#else
#define BOTH
#endif

namespace lumen {

constexpr float pi = 3.14159265359f;
constexpr float invPi = 1.f / pi;
constexpr float bias = .00018f;
constexpr int depth = 3;                 // receiver and two diffuse bounces
constexpr int dimensions = 7 * depth;    // continuation, area, choice, sun
constexpr int maxSpp = 1024;

struct V { float x, y, z; };
BOTH inline V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
BOTH inline V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
BOTH inline V operator-(V a){return {-a.x,-a.y,-a.z};}
BOTH inline V operator*(V a,float b){return {a.x*b,a.y*b,a.z*b};}
BOTH inline V operator*(V a,V b){return {a.x*b.x,a.y*b.y,a.z*b.z};}
BOTH inline V operator/(V a,float b){return a*(1.f/b);}
BOTH inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
BOTH inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
BOTH inline float length2(V a){return dot(a,a);}
BOTH inline V unit(V a){return a/sqrtf(fmaxf(1e-20f,length2(a)));}
BOTH inline float peak(V a){return fmaxf(a.x,fmaxf(a.y,a.z));}
BOTH inline float luma(V a){return dot(a,{.2126f,.7152f,.0722f});}
BOTH inline V mix(V a,V b,float t){return a+(b-a)*t;}
BOTH inline float sat(float x){return fminf(1.f,fmaxf(x,0.f));}
BOTH inline float sq(float x){return x*x;}
BOTH inline float ramp(float a,float b,float x){
    float f=sat((x-a)/(b-a));
    return f*f*(3.f-2.f*f);
}
BOTH inline V limit(V c,float hi){return c*(hi/fmaxf(hi,peak(c)));}
BOTH inline V xyzMin(V a,V b){return {fminf(a.x,b.x),fminf(a.y,b.y),fminf(a.z,b.z)};}
BOTH inline V xyzMax(V a,V b){return {fmaxf(a.x,b.x),fmaxf(a.y,b.y),fmaxf(a.z,b.z)};}
BOTH inline float coord(V a,int axis){return axis==0?a.x:axis==1?a.y:a.z;}

void require(bool valid,const char* description) {
    if(!valid)throw std::runtime_error(description);
}
struct Size {
    int x,y,z;
    BOTH int count()const{return x*y*z;}
    BOTH int index(int i,int j,int k)const{return (k*y+j)*x+i;}
    BOTH V uvw(int i)const{
        return {((i%x)+.5f)/x,((i/x)%y+.5f)/y,(i/(x*y)+.5f)/z};
    }
};
constexpr Size shellSize{1024,3264,1};
constexpr Size keySize{512,1632,1};
constexpr Size airSize{32,24,408};
constexpr Size deckSize{32,20,24};
enum class Layout:int {Shell,Air,Cockpit};
enum class Circuit:int {Fixed,Sun,Red,Seam,Grow};
enum Projection:unsigned {Blocker=0,Floor=1,Ceiling=2,Left=4,Right=8};
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};

// No random state is shared across workers or tiles. A single Halton sequence
// is precomputed and given independent toroidal shifts per texel and dimension.
BOTH inline uint32_t scramble(uint32_t n){
    n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu;
    return n^(n>>16);
}
BOTH inline float rand01(uint32_t n){return float(scramble(n)>>8)*0x1p-24f;}
BOTH inline float sample(const float* sequence,uint32_t seed,int dim){
    float u=sequence[dim]+rand01(seed+0x9e3779b9u*uint32_t(dim));
    return u-floorf(u);
}
std::vector<float> samplingTable(int n) {
    constexpr int b[]{2,3,5,7,11,13,17,19,23,29,31,37,41,43,47,53,59,61,67,71,73};
    static_assert(sizeof(b)/sizeof(*b)==dimensions);
    std::vector<float> table(n*dimensions);
    for(int i=0;i<n;++i)for(int d=0;d<dimensions;++d){
        double v=0,place=1;
        for(int j=i;j;j/=b[d]){place/=b[d];v+=(j%b[d])*place;}
        table[i*dimensions+d]=float(v);
    }
    return table;
}

struct Material { V rho; unsigned projects; };
struct Box { V lo,hi; int mat; };
struct alignas(16) Node {
    V lo; int skip;                 // first node after this complete subtree
    V hi; int mat;                  // interior nodes have mat < 0
};
struct Emitter {
    V p; float area;                // area=0 means a punctual spot
    V colour; Circuit circuit;
    V u; float uInv2;
    V v; float vInv2;
    V n; float coneOuter;
    float coneInner;
};
struct Alias {
    int a,b;
    float split,invA,invB;
};
struct Grid {
    V lo,step;
    Size size;
    BOTH int cell(V p)const{
        V a=(p-lo)*step;
        int x=int(fminf(float(size.x-1),fmaxf(0,a.x)));
        int y=int(fminf(float(size.y-1),fmaxf(0,a.y)));
        int z=int(fminf(float(size.z-1),fmaxf(0,a.z)));
        return size.index(x,y,z);
    }
    V centre(int i)const{
        V u=size.uvw(i);
        return lo+V{u.x*size.x/step.x,u.y*size.y/step.y,u.z*size.z/step.z};
    }
};
struct Field {
    const Node* nodes;
    const Material* materials;
    const Emitter* lights;
    const Alias* table;
    const float* sequence;
    Grid grid;
    int nNodes,nLights;
};
struct Scene {
    std::vector<Material> materials;
    std::vector<Box> boxes;
    std::vector<Emitter> lights;
    int paint(V rho,unsigned projects=Blocker){
        materials.push_back({rho,projects});
        return int(materials.size())-1;
    }
    // Boxes take full sizes. Rails, trims and plant volumes only cast shadows.
    // Each plated receiver has the appropriate projection bit in its material.
    void box(V p,V size,int m){
        require(size.x>0&&size.y>0&&size.z>0,"empty proxy");
        boxes.push_back({p-size*.5f,p+size*.5f,m});
    }
    // u,v are the half-axes used by the film Scene::light.
    void rect(V p,V colour,V u,V v,Circuit circuit=Circuit::Fixed){
        V n=cross(u,v);
        require(length2(n)>1e-12f&&fabsf(dot(u,v))<1e-6f,"invalid emitter");
        lights.push_back({p,4.f*sqrtf(length2(n)),colour,circuit,u,1.f/length2(u),
                          v,1.f/length2(v),unit(n),-2.f,-2.f});
    }
    void spot(V p,V colour,V dir,float cone,float soft){
        lights.push_back({p,0,colour,Circuit::Fixed,{},0,{},0,unit(dir),
                          cosf(cone*pi/180.f),cosf((cone-soft)*pi/180.f)});
    }
};

// Spatial splits using the area-weighted cost of the two child sets. Leaves
// are single boxes. Depth-first ordering and skip links avoid per-thread stacks.
struct Bounds {
    V lo{1e8f,1e8f,1e8f},hi{-1e8f,-1e8f,-1e8f};
    void extend(const Box& b){lo=xyzMin(lo,b.lo);hi=xyzMax(hi,b.hi);}
    float area()const{V d=hi-lo;return d.x*d.y+d.x*d.z+d.y*d.z;}
};
std::vector<Node> buildBVH(const std::vector<Box>& boxes){
    std::vector<int> ids(boxes.size());
    std::iota(ids.begin(),ids.end(),0);
    std::vector<Node> nodes;
    nodes.reserve(2*boxes.size());
    std::vector<float> prefix(boxes.size());
    auto build=[&](auto&& self,int start,int end)->void{
        if(end-start==1){
            Box b=boxes[ids[start]];
            nodes.push_back({b.lo,int(nodes.size())+1,b.hi,b.mat});
            return;
        }
        int bestAxis=0,cut=start+1;
        float best=1e30f;
        Bounds total;
        auto sortRange=[&](int axis){
            std::sort(ids.begin()+start,ids.begin()+end,[&](int a,int b){
                float x=coord(boxes[a].lo+boxes[a].hi,axis);
                float y=coord(boxes[b].lo+boxes[b].hi,axis);
                return x==y?a<b:x<y;
            });
        };
        for(int axis=0;axis<3;++axis){
            sortRange(axis);
            Bounds left,right;
            for(int j=start;j<end;++j){
                left.extend(boxes[ids[j]]);
                prefix[j]=left.area()*(j-start+1);
            }
            total=left;
            for(int j=end-1;j>start;--j){
                right.extend(boxes[ids[j]]);
                float cost=prefix[j-1]+right.area()*(end-j);
                if(cost<best){best=cost;bestAxis=axis;cut=j;}
            }
        }
        sortRange(bestAxis);
        int at=int(nodes.size());
        nodes.push_back({total.lo,-1,total.hi,-1});
        self(self,start,cut);
        self(self,cut,end);
        nodes[at].skip=int(nodes.size());
    };
    require(!ids.empty(),"empty scene");
    build(build,0,int(ids.size()));
    return nodes;
}

// Approximate projected solid angle from each cell is used only to propose a
// light. Every emitter retains support and its actual PMF divides the estimate.
std::vector<Alias> makeTable(const Grid& grid,const std::vector<Emitter>& lights){
    int n=int(lights.size());
    std::vector<Alias> table(size_t(grid.size.count())*n);
    std::vector<double> weights(n);
    std::vector<int> small,large;
    small.reserve(n);large.reserve(n);
    for(int cell=0;cell<grid.size.count();++cell){
        V p=grid.centre(cell);
        double sum=0;
        for(int i=0;i<n;++i){
            const Emitter& l=lights[i];
            V delta=p-l.p;
            float d2=fmaxf(1e-6f,length2(delta)),c=dot(l.n,delta)/sqrtf(d2);
            float shape=l.area>0?(.11f+.89f*fabsf(c))*l.area:
                                (.04f+.96f*ramp(l.coneOuter-.05f,l.coneInner,c));
            float power=.55f*luma(l.colour)+.45f*peak(l.colour);
            // The closed 05 bulkhead partitions the two lighting volumes.
            float screen=(p.z+30.f)*(l.p.z+30.f)<0?.0001f:1.f;
            weights[i]=screen*power*shape/(d2+.18f*l.area+.007f);
            sum+=weights[i];
        }
        Alias* a=table.data()+size_t(cell)*n;
        small.clear();large.clear();
        for(int i=0;i<n;++i){
            a[i]={i,i,1.f,float(sum/weights[i]),float(sum/weights[i])};
            weights[i]*=n/sum;
            (weights[i]<1?small:large).push_back(i);
        }
        while(!small.empty()&&!large.empty()){
            int from=small.back();small.pop_back();
            int to=large.back();large.pop_back();
            a[from].b=to;a[from].split=float(weights[from]);a[from].invB=a[to].invA;
            weights[to]-=1-weights[from];
            (weights[to]<1?small:large).push_back(to);
        }
    }
    return table;
}
struct Packed {
    Scene scene;
    Grid grid;
    std::vector<Node> nodes;
    std::vector<Alias> table;
    std::vector<float> sequence;
    Packed(Scene data,Grid g,int spp):scene(std::move(data)),grid(g),
        nodes(buildBVH(scene.boxes)),table(makeTable(grid,scene.lights)),sequence(samplingTable(spp)){}
    Field view()const{
        return {nodes.data(),scene.materials.data(),scene.lights.data(),table.data(),
            sequence.data(),grid,int(nodes.size()),int(scene.lights.size())};
    }
};


// ----- Station geometry and lighting ---------------------------------------
// This is a visibility and colour-bleed proxy. These solids never enter the
// browser as meshes. Dimensions follow the game's pressure hull and collision.

void pressureTube(Scene& s){
    // src/scenes/passage.cpp Finish. Different projection materials maintain a
    // continuous outward lookup at recesses and raised cabinet faces.
    int floor=s.paint({.28f,.313f,.314f},Floor);
    int ceiling=s.paint({.63f,.60f,.53f},Ceiling);
    int deckSeal=s.paint({.025f,.032f,.038f},Floor|Ceiling);
    int sideSeal=s.paint({.031f,.040f,.044f},Left|Right);
    int panel=s.paint({.38f,.445f,.431f},Left|Right);
    int panelBlue=s.paint({.125f,.208f,.226f},Left|Right);
    int trim=s.paint({.11f,.159f,.167f});
    int dark=s.paint({.021f,.029f,.038f});
    int handle=s.paint({.824f,.316f,.019f});
    int frame=s.paint({.235f,.30f,.306f});
    int feet=s.paint({.102f,.125f,.141f});
    // Break threshold covers on either side of the luminous floor guide.
    auto crossbar=[&](float y,float z,V size,int material){
        if(y<0&&z<=-21.f&&z>=-30.f){
            float lo=-size.x*.5f,hi=size.x*.5f;
            s.box({(lo+.165f)*.5f,y,z},{.165f-lo,size.y,size.z},material);
            s.box({(hi+.275f)*.5f,y,z},{hi-.275f,size.y,size.z},material);
        }else s.box({0,y,z},size,material);
    };
    for(int j=0;j<26;++j){
        float len=j==25?1.f:2.f,z=-2.f*j-len*.5f;
        for(float sign:{-1.f,1.f}){
            // Recessed seams are real shadowed joints, centred on 2 m marks.
            s.box({0,1.664f*sign,z},{4.13f,.035f,len+.002f},deckSeal);
            s.box({2.062f*sign,0,z},{.035f,3.30f,len+.002f},sideSeal);
            s.box({sign,-1.622f,z},{1.973f,.044f,len-.027f},floor);
            s.box({sign,1.620f,z},{1.966f,.040f,len-.035f},ceiling);
            s.box({2.022f*sign,0,z},{.044f,3.154f,len-.035f},j<6||j>=15?panel:panelBlue);
            if(j<15){
                // Long duct runs in the upper corners. Break at the collars.
                s.box({1.913f*sign,1.401f,z},{.172f,.37f,1.939f},trim);
                s.box({1.785f*sign,1.444f,z},{.106f,.215f,1.924f},dark);
                s.box({1.637f*sign,1.496f,z},{.095f,.145f,1.945f},frame);
                s.box({1.91f*sign,-1.484f,z},{.15f,.203f,1.948f},feet);
            }
            if(j<6){
                // Overhead ballast covers and short foot restraints.
                s.box({.935f*sign,1.55f,z},{.155f,.110f,1.58f},trim);
                s.box({.935f*sign,1.476f,z},{.068f,.041f,1.49f},frame);
                s.box({1.036f*sign,-1.581f,z},{.051f,.045f,1.18f},frame);
                for(float dz:{-.634f,.634f})
                    s.box({1.036f*sign,-1.566f,z+dz},{.175f,.065f,.069f},feet);
            }
        }
        if(j<14&&j!=5){
            for(float sign:{-1.f,1.f}){
                float end=z-.997f;
                s.box({1.907f*sign,0,end},{.193f,3.14f,.102f},frame);
                crossbar(1.53f*sign,end,{3.686f,.148f,.109f},trim);
            }
        }
    }
    for(float z:{-13.f,-23.f,-30.f,-46.f})for(float sign:{-1.f,1.f}){
        s.box({sign*1.862f,0,z},{.31f,3.26f,.324f},frame);
        crossbar(sign*1.493f,z,{3.58f,.231f,.321f},trim);
        s.box({sign*1.725f,0,z+.159f},{.106f,2.739f,.059f},dark);
        crossbar(sign*1.388f,z+.16f,{3.478f,.086f,.059f},dark);
    }
    // A closed hatch prevents phantom grow light in the service way. Moving
    // hardware samples probes from either side and supplies live doorway spill.
    s.box({0,0,-30},{4.18f,3.34f,.048f},frame);
    s.box({0,0,.046f},{4.18f,3.34f,.087f},frame);
    s.box({0,0,-51.049f},{4.18f,3.34f,.092f},dark);
    // Grabbable rails match src/dynamics.ts. They occlude the wall maps but
    // receive their own light via air probes, so do not mark them for projection.
    for(float sign:{-1.f,1.f})for(int j=0;j<14;++j){
        if(sign>0&&j>=7&&j<10)continue;
        float z=-2.f-2.f*j;
        s.box({sign*1.62f,-.32f,z},{.079f,.079f,2.f},handle);
        s.box({sign*1.62f,-.32f,z+1},{.095f,.094f,.104f},trim);
        s.box({sign*1.81f,-.32f,z+1},{.38f,.052f,.062f},frame);
    }
    for(float sign:{-1.f,1.f})
        s.box({1.81f*sign,-.32f,-29.f},{.38f,.052f,.062f},frame);
}

void transfer(Scene& s){
    // src/scenes/passage.cpp entry, hoop, lockers, dayPort and coldAir.
    // Five 2.20 m film bays become six 2 m bays on this longer transfer run.
    int cream=s.paint({.59f,.573f,.488f},Left|Right);
    int cool=s.paint({.38f,.445f,.431f},Left|Right);
    int canvas=s.paint({.48f,.434f,.351f},Left|Right);
    int cowl=s.paint({.036f,.045f,.057f},Left|Right);
    int nickel=s.paint({.224f,.245f,.25f});
    int shutter=s.paint({.063f,.081f,.093f});
    s.rect({-.37f,.66f,-.112f},{1.85f,1.53f,1.14f},X*.44f,Y*.09f);
    for(int j=0;j<6;++j){
        float z=-1.f-2.f*j;
        for(float sign:{-1.f,1.f})for(float dz:{-.428f,.428f}){
            s.box({1.91f*sign,-.877f,z+dz},{.187f,.816f,.813f},j%2?canvas:cool);
            s.box({1.805f*sign,-.752f,z+dz+.219f},{.063f,.15f,.094f},nickel);
        }
        for(int k=0;k<3;++k){
            float d=z+(k-1)*.568f;
            s.box({-1.944f,.507f,d},{.168f,1.287f,.541f},(j+k)%4?cream:cool);
            s.box({-1.852f,.771f,d-.169f},{.023f,.147f,.107f},nickel);
            s.box({-1.811f,.484f,d+.162f},{.032f,.449f,.031f},shutter);
            for(float dy:{-.22f,.22f})
                s.box({-1.833f,.484f+dy,d+.162f},{.072f,.037f,.049f},nickel);
        }
        bool wide=j<3;
        float w=wide?.51f:.285f,h=wide?.2f:.285f;
        s.box({1.952f,.72f,z},{.102f,h*2,w*2},cowl);
        for(float t:{-1.f,1.f}){
            s.box({1.917f,.72f+t*(h+.044f),z},{.13f,.088f,w*2+.176f},cool);
            s.box({1.917f,.72f,z+t*(w+.044f)},{.13f,h*2,.088f},cream);
            s.box({1.947f,.456f,z+t*(w*.5f+.49f)},{.11f,1.34f,.787f-w},cool);
        }
        if(wide)s.box({1.799f,.72f,z},{.012f,.029f,1.017f},shutter);
        const V window{1.8f,.72f,z};
        s.rect(window-X*.011f,{1.18f,1.42f,1.76f},Z*(wide?.395f:.193f),Y*(wide?.106f:.193f));
        // The film's transmitted background also lights the room. Equivalent
        // rectangular solid angle for the round openings uses r*sqrt(pi)/2.
        s.rect(window-X*.009f,{1.37f,1.78f,2.31f},Z*(wide?w:.25258f),Y*(wide?h:.25258f));
        int id=j+1;
        s.rect({0,1.34f,-2.f*id+.247f},V{.818f,.659f,.461f}*(id%2?1.14f:.6f),
               X*.544f,Z*.096f);
    }
    s.rect({-.431f,.57f,-12.66f},{.134f,.016f,.007f},X*.018f,Y*.042f);
}

void avionics(Scene& s){
    // src/scenes/recorder.cpp rack, emergency and lighting. The game runs
    // the longer emergency strips along the top rails plus upright repeaters.
    // No contribution from the moving suit lamp belongs in this layer.
    int rack=s.paint({.065f,.079f,.096f},Left|Right);
    int drawer=s.paint({.139f,.149f,.165f},Left|Right);
    int dark=s.paint({.025f,.035f,.045f},Left|Right);
    int clamp=s.paint({.294f,.321f,.311f});
    int marker=s.paint({.168f,.043f,.031f});
    for(float sign:{-1.f,1.f}){
        for(int i=0;i<8;++i){
            float z=-13.74f-1.227f*i;
            s.box({sign*1.899f,0,z},{.225f,2.77f,1.158f},rack);
            for(int j=0;j<6;++j){
                float y=-1.099f+.437f*j;
                bool slot=sign>0&&fabsf(z+18.f)<.75f&&fabsf(y)<.4f;
                s.box({sign*1.754f,y,z},{.088f,.387f,1.096f},slot?dark:drawer);
                if(slot)continue;
                s.box({sign*1.699f,y,z-.247f},{.024f,.216f,.411f},dark);
                s.box({sign*1.683f,y,z+.378f},{.063f,.151f,.152f},clamp);
            }
        }
        for(float z:{-14.84f,-18.59f,-21.59f}){
            s.box({sign*1.542f,1.34f,z},{.113f,.05f,1.67f},marker);
            // Same two-sided red emission as the recorder's upright lenses.
            s.rect({sign*1.542f,1.29f,z},{13.8f,.24f,.065f},X*.038f,Z*.815f,Circuit::Red);
            s.rect({sign*1.664f,.606f,z},{13.8f,.24f,.065f},Z*.075f,Y*.027f,Circuit::Red);
        }
    }
}

void service(Scene& s){
    // src/scenes/garden.cpp light, before the door opens. Scale the film's
    // 1.17 m slot across the game's threshold while retaining a hot centre.
    int seal=s.paint({.041f,.061f,.074f});
    int panels=s.paint({.29f,.368f,.387f},Left|Right);
    int guide=s.paint({.507f,.375f,.139f});
    for(float sign:{-1.f,1.f}){
        for(int i=0;i<3;++i){
            float z=-24.35f-i*2.13f;
            s.box({sign*1.926f,.122f,z},{.174f,2.04f,1.67f},panels);
            s.box({sign*1.795f,-.89f,z},{.121f,.102f,1.43f},seal);
        }
        s.rect({1.811f*sign,1.09f,-28.875f},{1.03f,2.29f,3.46f},Y*.154f,Z*.357f);
    }
    V flame{1,.933f,.224f};
    s.rect({0,-1.40f,-29.76f},flame*33.f,X*.585f,Y*.013f,Circuit::Seam);
    for(float sign:{-1.f,1.f})
        s.rect({sign*1.114f,-1.40f,-29.76f},flame*10.f,X*.529f,Y*.013f,Circuit::Seam);
    // Subdivide this long, narrow guide. Otherwise near-field samples would
    // almost all miss the relevant few centimetres of the strip.
    constexpr float period=8.74f/12.f;
    for(int j=0;j<12;++j){
        float z=-21.2f-period*(j+.5f);
        s.box({.22f,-1.58f,z},{.062f,.038f,period},guide);
        s.rect({.22f,-1.547f,z},flame*1.97f,X*.024f,Z*(period*.5f),Circuit::Seam);
    }
}

void greenhouse(Scene& s){
    // src/scenes/garden.cpp canopy, light and crops. Lights fixed beside the
    // aisle stay on their original z offsets. The growing stations have been
    // re-pitched to the longer 16 m compartment and taller three-tier trays.
    int back=s.paint({.127f,.22f,.191f},Left|Right);
    int tray=s.paint({.49f,.521f,.398f});
    int pipe=s.paint({.176f,.24f,.226f});
    int root=s.paint({.056f,.052f,.027f});
    int foliage[]{s.paint({.091f,.278f,.037f}),s.paint({.146f,.363f,.057f}),
                  s.paint({.234f,.401f,.061f}),s.paint({.076f,.216f,.054f})};
    // Paired powers from the film with two additional service bays before
    // the last fully powered pair. Left and right operate independently.
    constexpr float power[]{1.05f,.85f,.76f,.87f,.62f,.28f,.25f,.42f,
                            .31f,.24f,.55f,.47f,.69f,.78f,1.f,1.f};
    for(float sign:{-1.f,1.f})for(int i=0;i<8;++i){
        int serial=2*i+(sign<0);
        float z=-31.02f-1.977f*i;
        s.box({sign*1.87f,0,z},{.225f,2.968f,1.914f},back);
        s.box({sign*1.27f,0,z+.93f},{.072f,2.917f,.074f},pipe);
        s.box({sign*.719f,-1.56f,z},{.063f,.076f,1.97f},pipe);
        for(int j=0;j<3;++j){
            float y=-1.212f+.888f*j;
            s.box({sign*1.566f,y,z},{.678f,.137f,1.931f},tray);
            s.box({sign*1.537f,y+.073f,z},{.507f,.041f,1.89f},root);
            s.box({sign*1.51f,y+.777f,z},{.474f,.043f,1.837f},pipe);
            s.box({sign*1.222f,y,z},{.04f,.065f,1.823f},tray);
            // src/scenes/plants.cpp lightBay. Warm tubes and green bounce
            // stay in the same controllable circuit, even after reflection.
            s.rect({sign*1.51f,y+.735f,z},V{1.f,.778f,.436f}*(power[serial]*6.4f),
                   Z*.825f,X*.164f,Circuit::Grow);
            for(int k=0;k<7;++k){
                // Coarse upright occluders leave air gaps between rosettes.
                uint32_t seed=7231u*serial+811u*j+47u*k;
                float h=.24f+.231f*rand01(seed+1);
                float x=1.46f+.064f*rand01(seed+2);
                s.box({sign*x,y+.102f+h*.5f,z-.754f+.251f*k},
                      {.301f+.099f*rand01(seed+3),h,.141f+.081f*rand01(seed+4)},
                      foliage[scramble(seed+5)%4]);
            }
        }
    }
    constexpr V tube[]={{9.3f,7.17f,3.61f},{6.1f,4.93f,3.26f},
                        {.39f,.254f,.104f},{3.24f,3.83f,4.96f}};
    for(int i=0;i<4;++i){
        float z=-32.66f-2.12f*i;
        s.box({0,1.465f,z},{1.05f,.172f,.247f},pipe);
        s.rect({0,1.31f,z},tube[i]*1.61f,X*.329f,Z*.057f);
    }
    s.rect({-.672f,.449f,-31.025f},{4.651f,3.491f,1.946f},Y*.196f,Z*.458f);
    s.rect({ .702f,.252f,-32.462f},{6.42f,4.51f,2.32f},Y*.286f,Z*.402f);
    s.rect({-.710f,.130f,-32.690f},{1.46f,2.69f,4.36f},Y*.225f,Z*.251f);
    s.spot({-.182f,.851f,-34.755f},{1.95f,1.54f,.862f},{.477f,-1.317f,1.06f},33,17);
    s.spot({1.118f,-.728f,-34.301f},{.133f,.157f,.195f},{-.14f,-.293f,.682f},26,13);
    s.rect({0,.116f,-44.67f},{.34f,1.08f,2.11f},X*.62f,Y*.737f);
}

void cupola(Scene& s){
    // src/scenes/cupola.cpp, night-side viewport, two service strips,
    // port-side blue key and warm backing through the pressure frame.
    int sill=s.paint({.11f,.138f,.146f});
    int rib=s.paint({.074f,.118f,.131f});
    for(float sign:{-1.f,1.f}){
        s.box({sign*1.934f,-1.255f,-48.52f},{.174f,.696f,5.08f},sill);
        s.box({sign*1.92f,.108f,-48.84f},{.141f,2.93f,.114f},rib);
        s.box({sign*1.908f,0,-50.942f},{.192f,3.179f,.138f},rib);
        s.box({0,sign*1.513f,-50.945f},{3.89f,.211f,.161f},sill);
    }
    s.box({0,-1.345f,-50.934f},{3.873f,.374f,.203f},sill);
    s.rect({0,.09f,-50.974f},{.082f,.217f,.347f},X*1.43f,Y*.844f);
    s.rect({-.426f,1.16f,-48.694f},{9.88f,6.92f,3.57f},X*.578f,Z*.129f);
    s.rect({0,1.076f,-47.244f},{4.93f,3.72f,2.285f},X*.605f,Z*.15f);
    s.rect({-1.838f,.519f,-49.691f},{4.873f,9.10f,12.25f},Z*.564f,Y*.124f);
    s.rect({.41f,.474f,-45.978f},{3.64f,2.927f,1.469f},X*.343f,Y*.286f);
}

Scene stationScene(){
    Scene s;
    pressureTube(s);transfer(s);avionics(s);service(s);greenhouse(s);cupola(s);
    return s;
}

Scene cockpitScene(){
    // src/scenes/cockpit.cpp Deck and cockpit. Local to the helm, with the
    // camera at its origin. Directional orbital sunlight stays in the engine.
    Scene s;
    int hull=s.paint({.135f,.153f,.157f});
    int coal=s.paint({.039f,.049f,.064f});
    int petrol=s.paint({.034f,.123f,.134f});
    int steel=s.paint({.263f,.274f,.277f});
    s.box({0,-.84f,-.67f},{2.14f,.085f,1.77f},coal);
    s.box({0,-.682f,-.866f},{1.899f,.32f,.286f},petrol);
    s.box({0,-.397f,-.823f},{.456f,.328f,.152f},coal);
    s.box({0,-.208f,-.824f},{.482f,.062f,.202f},hull);
    s.box({0,.279f,-.846f},{1.299f,.095f,.148f},coal);
    for(float sign:{-1.f,1.f}){
        s.box({sign*.939f,-.574f,-.676f},{.194f,.544f,1.54f},hull);
        s.box({sign*.535f,-.549f,-.709f},{.492f,.262f,.312f},hull);
        s.box({sign*.48f,-.392f,-.603f},{.37f,.073f,.154f},petrol);
        s.box({sign*.665f,.039f,-.845f},{.092f,.625f,.117f},coal);
        s.box({sign*.613f,.34f,-.369f},{.092f,.136f,1.101f},steel);
    }
    s.rect({-.091f,.121f,-.747f},{5.16f,3.59f,2.11f},X*.261f,Z*.034f);
    s.rect({-.386f,.169f,-.234f},{1.68f,2.26f,3.11f},X*.109f,Z*.157f);
    s.rect({.013f,-.019f,-.107f},{2.06f,1.71f,1.34f},X*.396f,{0,.095f,-.019f});
    s.rect({0,-.291f,-.729f},{.041f,.43f,.177f},X*.153f,{0,.071f,-.026f});
    s.spot({-.876f,.433f,-1.171f},{5.34f,7.12f,8.97f},{.14f,-.086f,-1},38,14);
    return s;
}


// ----- Visibility ----------------------------------------------------------
struct Hit { float t; int mat; V n; };
BOTH inline float reciprocal(float x){
    // Finite reciprocal for axis-aligned projection rays, including a ray
    // originating on a slab. This avoids 0 * infinity.
    return fabsf(x)<1e-20f?copysignf(1e20f,x):1.f/x;
}
BOTH inline bool slabs(V p,V inv,V lo,V hi,float until,V& entry){
    V a=(lo-p)*inv,b=(hi-p)*inv;
    entry=xyzMin(a,b);
    V end=xyzMax(a,b);
    return fmaxf(0.f,peak(entry))<fminf(until,fminf(end.x,fminf(end.y,end.z)));
}
BOTH inline V hitNormal(V entry,V d){
    if(entry.x>=entry.y&&entry.x>=entry.z)return {-copysignf(1.f,d.x),0,0};
    if(entry.y>=entry.z)return {0,-copysignf(1.f,d.y),0};
    return {0,0,-copysignf(1.f,d.z)};
}
template<bool shadow=false,bool project=false>
BOTH inline Hit intersect(const Field& f,V p,V d,float until,unsigned receiver=0){
    V inv{reciprocal(d.x),reciprocal(d.y),reciprocal(d.z)};
    Hit h{until,-1,{}};
    int i=0;
    while(i<f.nNodes){
        const Node& node=f.nodes[i];
        V entry;
        if(!slabs(p,inv,node.lo,node.hi,h.t,entry)){
            i=node.skip;
            continue;
        }
        ++i;
        if(node.mat<0)continue;
        if constexpr(project){
            if(!(f.materials[node.mat].projects&receiver))continue;
        }
        h.mat=node.mat;
        if constexpr(shadow)return h;
        h.t=fmaxf(0,peak(entry));
        h.n=hitNormal(entry,d);
    }
    return h;
}
BOTH inline bool occluded(const Field& f,V p,V d,float limit){
    return intersect<true>(f,p,d,limit).mat>=0;
}
BOTH inline bool occupied(const Field& f,V p){
    for(int i=0;i<f.nNodes;){
        const Node& n=f.nodes[i];
        if(peak(n.lo-p)>-bias||peak(p-n.hi)>-bias){i=n.skip;continue;}
        if(n.mat>=0)return true;
        ++i;
    }
    return false;
}
struct Receiver {
    V p,n;
    int patch;
    float distance;
};
BOTH inline Receiver receiverAt(const Field& f,Layout layout,Size size,int i){
    V uv=size.uvw(i);
    if(layout==Layout::Shell){
        int face=i%size.x/(size.x/4);
        float t=uv.x*4-face-.5f;
        V o{face<2?t*4.f:0.f,face<2?0.f:t*3.2f,-51.f*uv.y};
        V d=face==0?V{0,-1,0}:face==1?V{0,1,0}:face==2?V{-1,0,0}:V{1,0,0};
        Hit h=intersect<false,true>(f,o,d,2.15f,1u<<face);
        return {o+d*(h.t-bias),-d,h.mat,h.t};
    }
    // Move a probe that lies inside an occluder towards free space. This avoids
    // interpolation to black when a posed hand brushes the rack or a rail.
    bool deck=layout==Layout::Cockpit;
    V p=deck?V{(uv.x-.5f)*2,uv.y*1.25f-.8f,-1.5f*uv.z}:
             V{(uv.x-.5f)*4,(uv.y-.5f)*3.2f,-51.f*uv.z};
    V origin=p;
    if(occupied(f,p)){
        V open=deck?V{0,.09f,-.3f}:V{0,0,p.z};
        int steps=deck?48:32;
        for(int k=1;k<=steps;++k){
            p=mix(origin,open,float(k)/steps);
            if(!occupied(f,p))break;
        }
    }
    return {p,{},-1,sqrtf(length2(p-origin))};
}

// ----- Diffuse transport ---------------------------------------------------
struct Control {
    float fixed,sun,red,seam,grow;
    BOTH float factor(Circuit c)const{
        return c==Circuit::Fixed?fixed:c==Circuit::Sun?sun:c==Circuit::Red?red:
               c==Circuit::Seam?seam:grow;
    }
};
BOTH inline Control lightingAt(float d,bool deck){
    if(deck)return {1,0,0,0,0};
    // A single extra RGB plane covers the four spatially separate circuits.
    // Suppress long tails across the receiver boundaries so turning off the
    // avionics bus cannot turn off the threshold or leave red light behind.
    float blackout=ramp(12.35f,15.1f,d)*(1.f-ramp(22.95f,26.65f,d));
    return {
        1.f-.952f*blackout,
        1.f-ramp(12.05f,12.96f,d),
        ramp(12.92f,13.8f,d)*(1.f-ramp(21.35f,22.71f,d)),
        ramp(21.8f,22.95f,d)*(1.f-ramp(29.87f,30.01f,d)),
        ramp(30.f,30.16f,d)*(1.f-ramp(46.6f,49.35f,d))
    };
}
BOTH inline V ambient(float d,bool deck){
    // Scene::ambient from passage, recorder, garden, cupola and cockpit.
    // Recorder and service fill are deliberately attenuated for loss of power.
    if(deck)return {.041f,.054f,.078f};
    V base=mix({.027f,.037f,.054f},V{.051f,.045f,.062f}*.073f,ramp(12.f,14.8f,d));
    base=mix(base,V{.019f,.036f,.056f}*.31f,ramp(22.6f,27.f,d));
    base=mix(base,{.021f,.036f,.047f},ramp(29.92f,30.08f,d));
    return mix(base,{.018f,.030f,.047f},ramp(45.8f,46.4f,d));
}
BOTH inline float extinction(float d,bool deck){
    if(deck)return 0;
    return d<13?.0108f:d<23?.033f:d<30?.022f:d<46?.0105f:.0066f;
}
BOTH inline V sampleDirection(V n,float u,float v,bool sphere){
    float az=2*pi*v;
    float z=sphere?1-2*u:sqrtf(1-u),r=sqrtf(sphere?fmaxf(0.f,1-z*z):u);
    float x=r*cosf(az),y=r*sinf(az);
    // All geometric normals are aligned with the principal axes.
    if(sphere)return {x,y,z};
    if(n.x!=0)return {n.x*z,x,y};
    if(n.y!=0)return {x,n.y*z,y};
    return {x,y,n.z*z};
}
BOTH inline float density(V n,V wi,bool sphere){
    // Surface samples are Lambertian, air probes integrate a spherical mean.
    return sphere?.25f*invPi:fmaxf(0.f,dot(n,wi))*invPi;
}
BOTH inline float powerHeuristic(float a,float b){
    return sq(a)/(sq(a)+sq(b)+1e-30f);
}
BOTH inline bool inPortal(V q){
    int port=int(floorf(-q.z*.5f));
    if(port<0||port>=6)return false;
    float dy=q.y-.72f,dz=q.z+1.f+2.f*port;
    if(port<3)return fabsf(dz)<.51f&&fabsf(dy)<.20f&&fabsf(dy)>.0145f;
    return sq(dy)+sq(dz)<sq(.285f);
}
BOTH inline V sunlight(const Field& f,V p,V n,bool sphere,float a,float b){
    // src/scenes/passage.cpp sunSlope = (1,.398,.186). Increase the Y slope
    // to meet the lower game deck over the wider transfer tube. Keep the solar disk
    // radius and RGB irradiance. The aperture plane trims the disk sample and
    // the BVH then casts real shadows from cabinets, rails, blinds and ribs.
    if(p.x>=1.8f||p.z<-13.5f||p.y>1.07f)return {};
    V axis=unit({1,.60f,.186f}),right=unit(cross(axis,{0,1,0}));
    float angle=2*pi*a;
    V wi=unit(axis+(right*cosf(angle)+cross(axis,right)*sinf(angle))*(sqrtf(b)*.00465f));
    float weight=density(n,wi,sphere);
    if(weight<=0)return {};
    float t=(1.8f-p.x)/wi.x;
    if(!inPortal(p+wi*t)||occluded(f,p,wi,t-bias))return {};
    return V{4.46f,4.19f,3.842f}*weight;
}
struct Selection { int id; float inversePMF; };
BOTH inline Selection choose(const Field& f,V p,float u){
    float j=u*f.nLights;
    int slot=int(fminf(float(f.nLights-1),j));
    const Alias& a=f.table[f.grid.cell(p)*f.nLights+slot];
    return j-slot<a.split?Selection{a.a,a.invA}:Selection{a.b,a.invB};
}

// Integrate one chosen light. Both MIS techniques condition on the same
// emitter ID, so the selection probability divides the combined contribution.
// Virtual rectangles do not interrupt a path or occlude one another.
BOTH inline float irradiance(const Field& f,const Emitter& l,V p,V n,bool sphere,
                             V scatter,float segment,float fog,float u,float v){
    V delta=l.p-p;
    if(l.area>0)delta=delta+l.u*(2*u-1)+l.v*(2*v-1);
    float dist2=fmaxf(1e-12f,length2(delta)),dist=sqrtf(dist2);
    V wi=delta/dist;
    float response=density(n,wi,sphere);
    if(l.area==0){
        float profile=ramp(l.coneOuter,l.coneInner,-dot(l.n,wi));
        if(response<=0||profile<=0||occluded(f,p,wi,dist-bias))return 0;
        return response*profile*expf(-dist*fog)/fmaxf(dist2,.0004f);
    }
    float total=0;
    if(response>0&&!occluded(f,p,wi,dist-bias)){
        float projected=l.area*fabsf(dot(l.n,wi));
        float pdf=dist2/fmaxf(projected,1e-12f);
        total=response*powerHeuristic(pdf,response)*expf(-dist*fog)/pdf;
    }
    // Also sample the rectangle via the outgoing diffuse direction. This
    // controls variance within a few centimetres of the long grow diffusers.
    float cosOut=dot(l.n,scatter);
    if(fabsf(cosOut)>1e-6f){
        float t=dot(l.n,l.p-p)/cosOut;
        if(t>0&&t<segment){
            V r=p+scatter*t-l.p;
            if(fabsf(dot(r,l.u))*l.uInv2<=1.f&&fabsf(dot(r,l.v))*l.vInv2<=1.f){
                float brdf=density(n,scatter,sphere);
                float light=t*t/(l.area*fabsf(cosOut));
                total+=powerHeuristic(brdf,light)*expf(-t*fog);
            }
        }
    }
    return total;
}

// Keep direct and indirect terms apart until reconstruction. Otherwise the
// denoiser would erase the thin blind shadows and blur the edges of the slot.
struct Texel {
    V fixedDirect,fixedBounce,keyDirect,keyBounce;
    float visibility,distance;
    int patch;
};
BOTH inline Texel integrate(const Field& f,Layout layout,Size size,int index,int spp){
    Receiver r=receiverAt(f,layout,size,index);
    bool deck=layout==Layout::Cockpit;
    Control control=lightingAt(-r.p.z,deck);
    Texel t{};
    t.patch=r.patch;t.distance=r.distance;
    uint32_t seed=scramble(uint32_t(index)+17793823u*(uint32_t(layout)+1));
    for(int i=0;i<spp;++i){
        V p=r.p,n=r.n,throughput{1,1,1};
        for(int bounce=0;bounce<depth;++bounce){
            const float* seq=f.sequence+i*dimensions;
            int k=7*bounce;
            bool sphere=bounce==0&&layout!=Layout::Shell;
            V scatter=sampleDirection(n,sample(seq,seed,k),sample(seq,seed,k+1),sphere);
            Hit hit=intersect(f,p,scatter,64.f);
            if(bounce==0){
                float radius=deck?.23f:sphere?.49f:.69f;
                t.visibility+=1.f-sq(1.f-sat(hit.t/radius));
            }
            if(hit.t<.00001f)break;
            float fog=extinction(-p.z,deck);
            V fixed{},key{};
            if(control.sun>0)key=sunlight(f,p,n,sphere,sample(seq,seed,k+5),
                                          sample(seq,seed,k+6))*control.sun;
            Selection choice=choose(f,p,sample(seq,seed,k+2));
            const Emitter& l=f.lights[choice.id];
            float gain=control.factor(l.circuit);
            if(gain>0){
                float response=irradiance(f,l,p,n,sphere,scatter,hit.t,fog,
                                           sample(seq,seed,k+3),sample(seq,seed,k+4));
                V contribution=l.colour*(gain*response*choice.inversePMF);
                if(l.circuit==Circuit::Fixed)fixed=contribution;
                else key=key+contribution;
            }
            if(bounce==0){
                t.fixedDirect=t.fixedDirect+limit(fixed,54.f);
                t.keyDirect=t.keyDirect+limit(key,54.f);
            }else{
                // Match the film's nonzero shade floor at secondary hits.
                fixed=fixed+ambient(-p.z,deck);
                t.fixedBounce=t.fixedBounce+limit(throughput*fixed,9.f);
                t.keyBounce=t.keyBounce+limit(throughput*key,9.f);
            }
            if(hit.mat<0||bounce==depth-1)break;
            throughput=throughput*f.materials[hit.mat].rho*expf(-hit.t*fog);
            if(peak(throughput)<.0001f)break;
            n=hit.n;
            p=p+scatter*hit.t+n*bias;
        }
    }
    const float w=1.f/spp;
    t.visibility*=w;
    t.fixedDirect=t.fixedDirect*w+ambient(-r.p.z,deck)*(.16f+.84f*t.visibility);
    t.fixedBounce=t.fixedBounce*w;
    t.keyDirect=t.keyDirect*w;
    t.keyBounce=t.keyBounce*w;
    return t;
}


// ----- Execution -----------------------------------------------------------
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point start){
    return std::chrono::duration<double>(Clock::now()-start).count();
}
template<class Job>
void parallel(int workers,int n,Job job){
    constexpr int chunk=256;
    std::atomic<int> cursor{0};
    auto run=[&]{
        for(;;){
            int start=cursor.fetch_add(chunk,std::memory_order_relaxed);
            if(start>=n)break;
            for(int i=start;i<std::min(n,start+chunk);++i)job(i);
        }
    };
    std::vector<std::thread> pool;
    for(int i=1;i<workers;++i)pool.emplace_back(run);
    run();
    for(auto& t:pool)t.join();
}

#ifdef __CUDACC__
void cudaCheck(cudaError_t r,const char* context){
    if(r!=cudaSuccess)throw std::runtime_error(std::string(context)+" "+cudaGetErrorString(r));
}
template<typename T>
struct Device {
    T* data=nullptr;
    explicit Device(size_t count){
        cudaCheck(cudaMalloc(reinterpret_cast<void**>(&data),count*sizeof(T)),"cudaMalloc");
    }
    explicit Device(const std::vector<T>& host):Device(host.size()){
        cudaCheck(cudaMemcpy(data,host.data(),host.size()*sizeof(T),cudaMemcpyHostToDevice),
                  "upload to GPU");
    }
    Device(const Device&)=delete;
    Device& operator=(const Device&)=delete;
    ~Device(){if(data)cudaFree(data);}
};
__global__ void traceBatch(Field f,Layout layout,Size size,int first,int count,int spp,Texel* out){
    int i=int(blockIdx.x*blockDim.x+threadIdx.x);
    if(i<count)out[i]=integrate(f,layout,size,first+i,spp);
}
#endif

std::vector<Texel> trace(const Packed& packed,Layout layout,Size size,int spp,int threads){
    std::vector<Texel> out(size.count());
    Field f=packed.view();
    auto start=Clock::now();
#ifdef __CUDACC__
    (void)threads;
    Device<Node> nodes(packed.nodes);
    Device<Material> materials(packed.scene.materials);
    Device<Emitter> lights(packed.scene.lights);
    Device<Alias> table(packed.table);
    Device<float> sequence(packed.sequence);
    f.nodes=nodes.data;f.materials=materials.data;f.lights=lights.data;
    f.table=table.data;f.sequence=sequence.data;
    // Bound kernel time and device memory even at higher requested SPP.
    constexpr int batchSize=65536;
    Device<Texel> batch(batchSize);
#else
    constexpr int batchSize=32768;
#endif
    int last=-1;
    for(int first=0;first<size.count();first+=batchSize){
        int count=std::min(batchSize,size.count()-first);
#ifdef __CUDACC__
        traceBatch<<<(count+127)/128,128>>>(f,layout,size,first,count,spp,batch.data);
        cudaCheck(cudaGetLastError(),"traceBatch");
        cudaCheck(cudaMemcpy(out.data()+first,batch.data,count*sizeof(Texel),cudaMemcpyDeviceToHost),
                  "download from GPU");
#else
        parallel(threads,count,[&](int i){out[first+i]=integrate(f,layout,size,first+i,spp);});
#endif
        int pc=100*(first+count)/size.count();
        if(pc/5>last){
            last=pc/5;
            std::fprintf(stderr,"  %d/%d texels, %d%%, %.2f s\n",
                         first+count,size.count(),pc,elapsed(start));
        }
    }
    return out;
}

// Separable, edge-aware spatial reconstruction. The geometry guide prevents
// interpolation across a recessed seam. Keep the solar lobe unfiltered and
// apply a wider footprint to the lower-frequency second and third vertices.
float similar(V a,V b){
    float x=luma(a),y=luma(b);
    return 1.f/(1.f+sq((x-y)/(.016f+.35f*(x+y))));
}
void smooth(std::vector<Texel>& image,Layout layout,Size size,int threads){
    std::vector<Texel> next(image.size());
    bool hull=layout==Layout::Shell;
    for(int stride=1;stride<=(hull?4:1);stride*=2){
        for(int axis=0;axis<(hull?2:3);++axis){
            int pitch=axis==0?1:axis==1?size.x:size.x*size.y;
            int extent=axis==0?(hull?size.x/4:size.x):axis==1?size.y:size.z;
            parallel(threads,size.count(),[&](int i){
                const Texel& mid=image[i];
                int pos=(i/pitch)%extent;
                int row=hull?(i/size.x):(i/(size.x*size.y));
                int hatch=hull?1920:240;
                bool sun=hull&&row<832;
                float centre=hull?2.f:5.f;
                float wD=centre,wK=centre,wB=centre,wA=centre;
                V base=mid.fixedDirect*centre,key=mid.keyDirect*centre;
                V baseBounce=mid.fixedBounce*centre,keyBounce=mid.keyBounce*centre;
                float visible=mid.visibility*centre;
                for(int sign:{-1,1}){
                    int delta=sign*stride;
                    if(pos+delta<0||pos+delta>=extent)continue;
                    if(((hull&&axis==1)||(!hull&&axis==2))&&
                       ((row<hatch)!=(row+delta<hatch)))continue;
                    const Texel& q=image[i+delta*pitch];
                    if(hull&&(mid.patch!=q.patch||fabsf(mid.distance-q.distance)>.018f))continue;
                    float visibility=1.f/(1.f+10.f*sq(mid.visibility-q.visibility));
                    float fixedW=visibility*similar(mid.fixedDirect,q.fixedDirect);
                    float keyW=visibility*similar(mid.keyDirect,q.keyDirect);
                    base=base+q.fixedDirect*fixedW;wD+=fixedW;
                    key=key+q.keyDirect*keyW;wK+=keyW;
                    baseBounce=baseBounce+q.fixedBounce*visibility;
                    keyBounce=keyBounce+q.keyBounce*visibility;wB+=visibility;
                    visible+=q.visibility*visibility;wA+=visibility;
                }
                Texel t=mid;
                if(stride<=2){
                    t.fixedDirect=base/wD;
                    if(!sun)t.keyDirect=key/wK;
                }
                if(stride==1)t.visibility=visible/wA;
                t.fixedBounce=baseBounce/wB;t.keyBounce=keyBounce/wB;
                next[i]=t;
            });
            image.swap(next);
        }
    }
}

struct Pixel { uint8_t r,g,b,a; };
static_assert(sizeof(Pixel)==4);
uint8_t quantize(float x){return uint8_t(sat(x)*255.f+.5f);}
Pixel encode(V value,float scalar){
    return {quantize(.5f*sqrtf(fmaxf(0,value.x))),quantize(.5f*sqrtf(fmaxf(0,value.y))),
            quantize(.5f*sqrtf(fmaxf(0,value.z))),quantize(scalar)};
}
Pixel encodeKey(V direct,V bounce){
    V total=direct+bounce;
    return encode(total,luma(direct)/fmaxf(1e-9f,luma(total)));
}
std::vector<Pixel> basePixels(const std::vector<Texel>& image){
    std::vector<Pixel> output(image.size());
    for(size_t i=0;i<image.size();++i){
        const Texel& t=image[i];
        output[i]=encode(t.fixedDirect+t.fixedBounce,t.visibility);
    }
    return output;
}
std::vector<Pixel> keyPixels(const std::vector<Texel>& image,Size size,bool reduce){
    if(!reduce){
        std::vector<Pixel> output(image.size());
        for(size_t i=0;i<image.size();++i)
            output[i]=encodeKey(image[i].keyDirect,image[i].keyBounce);
        return output;
    }
    // Box filter the full-resolution controlled field in linear light.
    Size target{size.x/2,size.y/2,1};
    std::vector<Pixel> output(target.count());
    for(int j=0;j<target.y;++j)for(int i=0;i<target.x;++i){
        V direct{},bounce{};
        for(int y=0;y<2;++y)for(int x=0;x<2;++x){
            const Texel& p=image[size.index(2*i+x,2*j+y,0)];
            direct=direct+p.keyDirect;bounce=bounce+p.keyBounce;
        }
        output[target.index(i,j,0)]=encodeKey(direct*.25f,bounce*.25f);
    }
    return output;
}
struct Output {
    const char* name;
    Size shape;
    const char* meaning;
};
constexpr Output outputs[]={
    {"shell.rgba",shellSize,"fixed hull light, visibility"},
    {"aux.rgba",keySize,"controlled hull light, direct fraction"},
    {"air.rgba",airSize,"fixed station field, visibility"},
    {"auxair.rgba",airSize,"controlled station field, direct fraction"},
    {"cockpit.rgba",deckSize,"fixed cockpit field, visibility"}
};
std::string manifest(){
    std::ostringstream out;
    out<<"{\n"
         "  \"format\": \"RGBA8\",\n"
         "  \"order\": \"x,y,z (x fastest)\",\n"
         "  \"colorSpace\": \"none\",\n"
         "  \"decodeRGB\": \"4 * rgb * rgb\",\n"
         "  \"decodeA\": \"a\",\n"
         "  \"flipY\": false,\n"
         "  \"sampling\": \"linear, clamp to edge, no mipmaps\",\n"
         "  \"shellFaces\": [\"floor\",\"ceiling\",\"left\",\"right\"],\n"
         "  \"shellUV\": \"((face+clamp(0.5+(face<2?x/4:y/3.2),0.004,0.996))/4,-z/51)\",\n"
         "  \"airUVW\": \"(0.5+x/4,0.5+y/3.2,-z/51)\",\n"
         "  \"cockpitUVW\": \"(0.5+viewX/2,(viewY+0.8)/1.25,-viewZ/1.5)\",\n"
         "  \"circuitsInOrder\": [\"sun\",\"red\",\"seam\",\"grow\"],\n"
         "  \"files\": [\n";
    for(int i=0;i<5;++i){
        const Output& f=outputs[i];
        out<<"    {\"file\": \""<<f.name<<"\", \"width\": "<<f.shape.x
           <<", \"height\": "<<f.shape.y<<", \"depth\": "<<f.shape.z
           <<", \"bytes\": "<<4*f.shape.count()<<", \"channels\": \""<<f.meaning<<"\"}"
           <<(i<4?",\n":"\n");
    }
    out<<"  ]\n}\n";
    return out.str();
}
namespace fs=std::filesystem;
void save(const fs::path& file,const void* bytes,size_t count){
    fs::path temp=file;
    temp+=".part";
    std::ofstream out(temp,std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out.write(static_cast<const char*>(bytes),std::streamsize(count));
    out.close();
    fs::rename(temp,file);
}
void writeMap(const fs::path& dir,int id,const std::vector<Pixel>& pixels){
    const Output& f=outputs[id];
    require(int(pixels.size())==f.shape.count(),"map size mismatch");
    size_t count=pixels.size()*sizeof(Pixel);
    save(dir/f.name,pixels.data(),count);
    std::fprintf(stderr,"  saved %s, %zu bytes\n",f.name,count);
}
bool nonnegative(V v){
    return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&
           v.x>=0&&v.y>=0&&v.z>=0;
}
void inspect(const std::vector<Texel>& texels,Layout layout,Size size){
    struct Stats { double base=0,key=0,vis=0;int texels=0,clipped=0; };
    Stats zones[6]{};
    for(int i=0;i<size.count();++i){
        const Texel& t=texels[i];
        V b=t.fixedDirect+t.fixedBounce,k=t.keyDirect+t.keyBounce;
        require(nonnegative(b)&&nonnegative(k)&&t.visibility>=0&&t.visibility<=1.0001f,
                "non-finite or negative light sample");
        require(layout!=Layout::Shell||t.patch>=0,"missing projected receiver");
        V uv=size.uvw(i);
        float d=51*(layout==Layout::Shell?uv.y:uv.z);
        int zone=layout==Layout::Cockpit?5:d<13?0:d<23?1:d<30?2:d<46?3:4;
        Stats& stat=zones[zone];
        stat.base+=luma(b);stat.key+=luma(k);stat.vis+=t.visibility;
        stat.texels++;if(peak(b)>4||peak(k)>4)stat.clipped++;
    }
    const char* names[]={"transfer","avionics","service","garden","cupola","cockpit"};
    for(int i=0;i<6;++i){
        const Stats& q=zones[i];
        if(!q.texels)continue;
        require(q.base>0&&(i>=4||q.key>0),"missing light circuit");
        std::fprintf(stderr,"  %-9s mean fixed %.5f controlled %.5f AO %.3f clipped %d/%d\n",
                     names[i],q.base/q.texels,q.key/q.texels,q.vis/q.texels,q.clipped,q.texels);
    }
}
constexpr Grid stationGrid{{-2,-1.6f,-51},{4,3.75f,4},{16,12,204}};
constexpr Grid deckGrid{{-1,-.8f,-1.5f},{8,8,8},{16,10,12}};

void renderMap(const Packed& packed,Layout layout,const fs::path& dir,int spp,int threads){
    Size size=layout==Layout::Shell?shellSize:layout==Layout::Air?airSize:deckSize;
    std::fprintf(stderr,"Baking %dx%dx%d, %d spp, %d vertices\n",size.x,size.y,size.z,spp,depth);
    auto image=trace(packed,layout,size,spp,threads);
    smooth(image,layout,size,threads);
    inspect(image,layout,size);
    int id=layout==Layout::Shell?0:layout==Layout::Air?2:4;
    writeMap(dir,id,basePixels(image));
    if(layout!=Layout::Cockpit)writeMap(dir,id+1,keyPixels(image,size,layout==Layout::Shell));
}
void bake(const fs::path& dir,int spp,int threads){
#ifdef __APPLE__
    throw std::runtime_error("Mac builds support --check and --manifest only. Use the authorised pod.");
#endif
    auto start=Clock::now();
#ifdef __CUDACC__
    cudaDeviceProp prop{};
    cudaCheck(cudaGetDeviceProperties(&prop,0),"GPU information");
    std::fprintf(stderr,"CUDA %s, %d.%d\n",prop.name,prop.major,prop.minor);
#else
    std::fprintf(stderr,"CPU, %d workers\n",threads);
#endif
    fs::create_directories(dir);
    int probes=std::min(maxSpp,2*spp);
    {
        Packed packed(stationScene(),stationGrid,probes);
        renderMap(packed,Layout::Shell,dir,spp,threads);
        renderMap(packed,Layout::Air,dir,probes,threads);
    }
    {
        Packed packed(cockpitScene(),deckGrid,probes);
        renderMap(packed,Layout::Cockpit,dir,probes,threads);
    }
    std::string json=manifest();
    save(dir/"manifest.json",json.data(),json.size());
    std::fprintf(stderr,"Lumen completed in %.2f s\n",elapsed(start));
}


// ----- Non-rendering validation --------------------------------------------
// The local check performs analytic geometry, addressing and probability
// invariants only. It never integrates light, creates an image or calls CUDA.
void check(const Packed& pack,bool cockpit){
    Field f=pack.view();
    require(f.nNodes==int(pack.scene.boxes.size()*2-1),"invalid binary tree");
    for(int i=0;i<f.nNodes;++i){
        const Node& node=f.nodes[i];
        require(node.skip>i&&node.skip<=f.nNodes,"invalid traversal link");
        if(node.mat<0){
            int other=f.nodes[i+1].skip;
            require(other<node.skip&&f.nodes[other].skip==node.skip,"broken subtree");
        }
    }
    for(int i=0;i<f.nLights;++i){
        const Emitter& l=f.lights[i];
        if(occupied(f,l.p)){
            std::cerr<<"Emitter "<<i<<" enclosed at "<<l.p.x<<" "<<l.p.y<<" "<<l.p.z<<"\n";
            throw std::runtime_error("light centre inside a blocker");
        }
    }
    for(int bin=0;bin<f.grid.size.count();bin+=41){
        require(f.grid.cell(f.grid.centre(bin))==bin,"grid addressing");
        std::vector<double> prob(f.nLights,0);
        const Alias* a=f.table+bin*f.nLights;
        for(int k=0;k<f.nLights;++k){
            require(a[k].a==k&&a[k].b>=0&&a[k].b<f.nLights&&a[k].split>=0&&
                    a[k].split<=1,"invalid alias");
            prob[k]+=double(a[k].split)/f.nLights;
            prob[a[k].b]+=(1.-a[k].split)/f.nLights;
        }
        for(int k=0;k<f.nLights;++k){
            require(std::abs(prob[k]*a[k].invA-1)<.0002,"incorrect alias probability");
            require(a[k].invB==a[a[k].b].invA,"alternate probability");
        }
    }
    // Compare closest and any-hit against exhaustive searches, including
    // directions exactly parallel to two slabs and origins inside an object.
    for(int j=0;j<384;++j){
        auto u=[&](int d){return rand01(uint32_t(j*7+d+31));};
        V p=f.grid.centre(int(u(0)*f.grid.size.count())%f.grid.size.count());
        V d=j%8==0?X:j%8==1?-Y:j%8==2?-Z:unit({u(1)-.5f,u(2)-.5f,u(3)-.5f});
        V inv{reciprocal(d.x),reciprocal(d.y),reciprocal(d.z)};
        float stop=.02f+6.f*u(4),expected=stop;
        for(const Box& box:pack.scene.boxes){
            V entry;
            if(slabs(p,inv,box.lo,box.hi,expected,entry))expected=fmaxf(0.f,peak(entry));
        }
        Hit got=intersect(f,p,d,stop);
        require(fabsf(got.t-expected)<1e-5f,"BVH nearest hit");
        require(occluded(f,p,d,stop)==(expected<stop),"BVH shadow test");
    }
    if(!cockpit){
        for(int face=0;face<4;++face)for(int j=0;j<177;++j){
            int i=shellSize.index(face*256+int(rand01(19*j+13)*256),
                                  int(rand01(31*j+23)*shellSize.y),0);
            Receiver r=receiverAt(f,Layout::Shell,shellSize,i);
            require(r.patch>=0&&r.distance>1.52f&&r.distance<2.1f,"receiver depth");
            V uv=shellSize.uvw(i);
            float t=face<2?r.p.x/4.f:r.p.y/3.2f;
            require(fabsf((t+.5f+face)*.25f-uv.x)<1e-6f&&
                    fabsf(-r.p.z/51.f-uv.y)<1e-6f,"receiver UV round trip");
        }
    }
    std::cerr<<(cockpit?"cockpit":"station")<<" geometry OK, "<<pack.scene.boxes.size()
             <<" boxes, "<<f.nNodes<<" BVH nodes, "<<f.nLights<<" emitters\n";
}
void selfCheck(){
    check(Packed(stationScene(),stationGrid,2),false);
    check(Packed(cockpitScene(),deckGrid,2),true);
    require(inPortal({1.8f,.61f,-1.116f})&&!inPortal({1.8f,.72f,-1.f})&&
            inPortal({1.8f,.72f,-11.f})&&!inPortal({1.8f,1.07f,-11.f}),"apertures");
    require(lightingAt(18,false).red==1&&lightingAt(18,false).fixed<.06f&&
            lightingAt(27,false).seam==1&&lightingAt(37,false).grow==1,"lighting groups");
    require(fabsf(powerHeuristic(.3f,.72f)+powerHeuristic(.72f,.3f)-1)<1e-6f,"MIS");
    require(shellSize.x==2*keySize.x&&shellSize.y==2*keySize.y,"atlas dimensions");
    Pixel encoded=encode({0,1,4},1);
    require(encoded.r==0&&encoded.g==128&&encoded.b==255&&encoded.a==255,"packing");
    std::cerr<<"Lumen checks passed. No bake requested.\n";
}
int number(const char* value,int hi){
    size_t read=0;
    int n=std::stoi(value,&read);
    require(value[read]==0&&n>0&&n<=hi,"numeric option out of range");
    return n;
}

} // namespace lumen
int main(int argc,char** argv){
    using namespace lumen;
    try{
        if(argc==2&&std::string(argv[1])=="--check"){selfCheck();return 0;}
        if(argc==2&&std::string(argv[1])=="--manifest"){std::cout<<manifest();return 0;}
        if(argc>=3&&std::string(argv[1])=="--bake"){
            int threads=4;
#ifdef __CUDACC__
            int spp=128;
#else
            int spp=16;
#endif
            for(int i=3;i<argc;i+=2){
                require(i+1<argc,"missing option argument");
                std::string opt=argv[i];
                if(opt=="--spp")spp=number(argv[i+1],maxSpp);
                else if(opt=="--threads")threads=number(argv[i+1],64);
                else throw std::runtime_error("unknown argument "+opt);
            }
            bake(argv[2],spp,threads);return 0;
        }
        std::cerr<<"Usage: lumen --check | --manifest | --bake DIR [--spp N] [--threads N]\n";
        return 2;
    }catch(const std::exception& e){
        std::cerr<<"Lumen failed: "<<e.what()<<"\n";return 1;
    }
}

