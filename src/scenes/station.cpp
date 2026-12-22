// LANTERN-4, in dock coordinates. The large assemblies share one workshop,
// including when seen through the cupola and the tug's approach windows.
#include "station.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>

namespace lantern {
namespace {
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
V radial(float a){return {cosf(a),sinf(a),0};}
constexpr float signs[]{-1,1};
struct Finish {
    int porcelain,ash,white,steel,bright,iron,rail,bus,seal,paint,navy,orange,
        amber,brass,copper,mli,silver,glass,ink,frost,fire,green,red;
    explicit Finish(Kit& k):
        porcelain(k.paint({.79f,.736f,.638f},.37f,.34f,.15f)),
        ash(k.paint({.49f,.502f,.49f},.45f,.51f,.22f)),
        white(k.paint({.669f,.616f,.538f},.4f,.43f,.15f)),
        steel(k.metal({.425f,.441f,.47f},.35f,.28f)),
        bright(k.metal({.72f,.73f,.724f},.19f,.15f)),
        iron(k.metal({.14f,.172f,.192f},.47f,.46f)),
        rail(k.paint({.17f,.208f,.235f},.45f,.4f,.44f)),
        bus(k.paint({.046f,.062f,.072f},.46f,.38f,.21f)),
        seal(k.rubber({.009f,.012f,.018f},.71f,.51f)),
        paint(k.paint({.046f,.155f,.16f},.38f,.48f,.44f)),
        navy(k.paint({.021f,.05f,.092f},.31f,.23f,.11f)),
        orange(k.paint({.843f,.133f,.019f},.46f,.5f,.61f)),
        amber(k.paint({.92f,.42f,.034f},.43f,.47f,.44f)),
        brass(k.metal({.71f,.452f,.169f},.28f,.21f)),
        copper(k.metal({.575f,.228f,.113f},.31f,.29f)),
        mli(k.mat({{.976f,.52f,.085f},.27f,1,.14f,{},FOIL,.19f})),
        silver(k.mat({{.72f,.729f,.69f},.28f,1,.12f,{},FOIL,.21f})),
        glass(k.glass({.77f,.918f,.969f},1.49f,.035f)),
        ink(k.plain({.009f,.011f,.014f})),
        frost(k.glow({7.3f,9.7f,11.8f})),
        fire(k.glow({12.f,4.35f,.36f})),
        green(k.glow({.48f,9.4f,5.8f})),
        red(k.glow({8.3f,.29f,.074f})) {}
};

// Collapse repeated rigid fittings into a shared, multi-material mesh. Optical
// glass is always a separate instance so the renderer can transmit shadow rays.
template<class Build> int fitting(Kit& k,Build build){
    k.begin();build();auto parts=k.end();
    Shape out;
    size_t nv=0,nt=0;
    for(auto& p:parts){
        const auto& m=k.s.meshes[p.mesh];
        nv+=m.vertices.size();nt+=m.triangles.size();
    }
    out.vertices.reserve(nv);out.triangles.reserve(nt);
    for(auto& p:parts)out.append(k.s.meshes[p.mesh],p.pose,p.mat);
    return k.make(std::move(out));
}
std::vector<XY> hexagon(float r){
    std::vector<XY> poly;
    for(int i=0;i<6;++i){V p=r*radial(i*tau/6);poly.push_back({p.x,p.y});}
    return poly;
}
// Hand clearance and two separate mounting feet. Arguments are coplanar.
void handle(Kit& k,const Finish& f,V a,V b,V outward,float lift,float r,int m){
    k.pipe({a,a+outward*lift,b+outward*lift,b},r,m,10,lift*.31f);
    for(V p:{a,b}){
        k.rod(p-.1f*r*outward,p+1.36f*r*outward,1.74f*r,f.iron,12);
        k.rod(p+1.32f*r*outward,p+1.69f*r*outward,1.28f*r,f.bright,12);
    }
}
// Make a sector from an R,Z section. Using local fillets along the section and
// the ends keeps the ceramic caps rounded at glancing angles. The panel's UV
// axes follow its cross section and the wheel circumference.
int cassette(Kit& k,float r0,float z0,float r1,float z1,float halfAngle,
             float depth,float bevel,int steps=8){
    float d=std::hypot(r1-r0,z1-z0);
    V along=V(r1-r0,0,z1-z0)/d,up=cross(Y,along);
    float b=std::min({depth*.435f,d*.27f,r0*halfAngle*.4f,bevel});
    Shape s;
    struct Row{float offset,cap,normalX,normalZ;};
    const Row rows[]={{b,-depth,0,-1},{0,-depth+b,-1,0},{0,-b,-1,0},
                      {b,0,0,1},{mix(b,d-b,.085f),0,0,1},{mix(b,d-b,.915f),0,0,1},
                      {d-b,0,0,1},{d,-b,1,0},{d,-depth+b,1,0},{d-b,-depth,0,-1}};
    constexpr int N=10;
    float trim=b/(.5f*(r0+r1));
    // Each cross section has two end bevels and a shallower secondary groove.
    for(int i=0;i<=steps+2;i++){
        float u=std::clamp(float(i-1)/steps,0.f,1.f);
        bool end=i==0||i==steps+2;
        float a=end?(i?-1.f:1.f)*-halfAngle:mix(-halfAngle+trim,halfAngle-trim,u);
        for(int j=0;j<N;j++){
            auto v=rows[j];
            V p=V(r0,0,z0)+along*v.offset+up*v.cap;
            if(end)p+=b*((j<5?1.f:-1.f)*along*.54f+((j<=1||j>=8)?1.f:-1.f)*up*.54f);
            bool lip=j==3||j==6||i==1||i==steps+1;
            float rim=lip?.925f:.07f;
            V n=norm(v.normalX*along+v.normalZ*up+Y*(end?(i?1.7f:-1.7f):0.f));
            s.vert(rz(a)*p,rz(a)*n,rim,end?.58f:lip?.78f:.997f);
        }
    }
    for(int i=0;i<steps+2;i++)for(int j=0;j<N;j++){
        int a=i*N+j,c=i*N+(j+1)%N;
        s.quad(a,a+N,c+N,c);
    }
    // Cut ends are physically closed. A shallow occlusion rim lives on the
    // perimeter while the core of the plate stays relatively unweathered.
    for(int side=0;side<2;side++){
        int base=side?(steps+2)*N:0;
        V p=rz(side?halfAngle:-halfAngle)*(V(r0,0,z0)+along*(d*.5f)-up*(depth*.5f));
        for(int j=0;j<N;j++){
            V a=s.vertices[base+j].p,b0=s.vertices[base+(j+1)%N].p;
            if(side)std::swap(a,b0);
            s.addFace(a,b0,p,-1,.3f,.55f);
        }
    }
    return k.make(std::move(s));
}

// Sun concentrator. A physical hex lattice has points on ±X. Its tangential
// planes intersect at their Voronoi boundaries, even on the steep outer lip.
constexpr float cell=1.645f,focus=25.7f;
V tileCentre(int i,int j){
    float x=cell*1.5f*i,y=cell*1.73205081f*(j+.5f*i);
    return {x,y,(x*x+y*y)/(4*focus)};
}
bool inBasket(V q){float d=q.x*q.x+q.y*q.y;return d>19&&d<=30.7f*30.7f;}
int facetBase(Kit& k,const Finish& f){
    return fitting(k,[&]{
        k.extrude({0,0,-.113f},hexagon(cell-.044f),.137f,f.iron,.025f);
        k.extrude({0,0,-.045f},hexagon(cell-.059f),.065f,f.seal,.019f);
        k.ring(-Z*.224f,Z,.369f,.217f,.145f,f.steel,18);
        k.rod(-Z*.315f,-Z*.171f,.232f,f.bus,12);
        for(int i=0;i<3;i++){
            k.push(rz(i*tau/3));
            k.beam({.23f,0,-.222f},{1.32f,0,-.222f},.123f,.105f,f.rail);
            k.rod({1.21f,0,-.285f},{1.21f,0,-.16f},.14f,f.steel,10);
            V bearing{1.18f,0,-.344f},piston{.315f,0,-.912f};
            V guide=norm(bearing-piston);
            k.rod(piston+guide*.064f,bearing,.048f,f.bright,10);
            k.rod(piston,piston+guide*.633f,.086f,f.iron,10);
            k.ring(piston+guide*.61f,guide,.11f,.046f,.081f,f.brass,12);
            k.ring(piston+guide*.19f,guide,.102f,.079f,.05f,f.steel,12);
            for(float side:signs){
                k.box(bearing+Y*.092f*side+Z*.055f,{.152f,.063f,.218f},f.steel,.023f,1);
                k.box(piston+Y*.104f*side-Z*.035f,{.201f,.059f,.169f},f.rail,.019f,1);
            }
            for(V pin:{bearing,piston}){
                k.rod(pin-Y*.153f,pin+Y*.153f,.059f,f.bright,10);
                k.rod(pin-Y*.088f,pin+Y*.088f,.081f,f.rail,10);
            }
            k.beam({.275f,0,-.22f},{.71f,.965f,-.205f},.082f,.092f,f.rail);
            k.box({1.559f,0,-.044f},{.092f,.129f,.196f},f.steel,.018f,1);
            k.box({1.481f,0,.068f},{.221f,.13f,.043f},f.ash,.01f,1);
            k.rod({1.49f,0,.083f},{1.49f,0,.105f},.041f,f.iron,6);
            k.pop();
        }
    });
}
int mount(Kit& k,const Finish& f){
    return fitting(k,[&]{
        k.ring(-Z*1.12f,Z,.457f,.214f,.218f,f.iron,16);
        k.rod(-Z*1.28f,-Z*.835f,.231f,f.steel,16);
        k.ring(-Z*.89f,Z,.344f,.216f,.096f,f.amber,16);
        k.rod(-Z*.851f,-Z*.36f,.125f,f.bright,12);
        k.sphere(-Z*.36f,.165f,f.iron,12);
        k.ring(-Z*.317f,Z,.232f,.127f,.081f,f.brass,16);
        k.rod({0,-.376f,-.97f},{0,.376f,-.97f},.09f,f.bright,10);
        k.ring(-Z*.51f,Z,.16f,.112f,.063f,f.bright,16);
        for(int j=0;j<6;j++){
            V p=.37f*radial(j*tau/6)-1.12f*Z;
            k.rod(p-.143f*Z,p+.143f*Z,.046f,f.steel,6);
        }
    });
}
// Break paths share their boundary vertices. Each piece shrinks toward its
// own centre to reveal the chipped edge and the dark adhesive layer below.
void brokenFacet(Kit& k,int m,int alt,int scar,uint32_t seed){
    KitRng rng(seed);
    constexpr float r=cell-.077f;
    V strike{rng.range(-.69f,.69f),rng.range(-.617f,.617f),0};
    std::vector<std::vector<V>> branch;
    auto vertex=[&](int j){return r*radial(j*(pi/3));};
    for(int i=0;i<6;i++){
        V tip=mix(vertex(i),vertex(i+1),rng.range(.21f,.78f));
        V tangent=cross(Z,tip-strike);
        std::vector<V> path;
        int points=3+rng.index(3);
        for(int j=0;j<points;j++){
            float u=mix(.049f,.86f,(j+rng.range(0,.45f))/points);
            path.push_back(mix(strike,tip,u)+u*tangent*rng.range(-.177f,.177f));
        }
        path.push_back(tip);
        branch.push_back(std::move(path));
    }
    // A subset of radial cracks propagates through each sheet. Unbroken
    // sectors remain a single large piece. Some shards have fallen away.
    int n=3+rng.index(4),start=rng.index(6),missing=rng.index(n);
    for(int j=0;j<n;j++){
        int a=start+6*j/n,b=start+6*(j+1)/n;
        if(j==missing&&scar==2)continue;
        auto path=branch[a%6];
        for(int v=a+1;v<=b;v++)path.push_back(vertex(v));
        const auto& reverse=branch[b%6];
        path.insert(path.end(),reverse.rbegin(),reverse.rend());
        V centroid{};
        for(V p:path)centroid+=p;
        centroid=centroid/float(path.size());
        float inset=rng.range(.012f,.036f),thickness=rng.range(.049f,.089f);
        std::vector<XY> outline;
        for(V p:path){
            V q=mix(p,centroid,inset);
            outline.push_back({q.x,q.y});
        }
        k.extrude(Z*(thickness*.5f-.0325f),outline,thickness,j==0?alt:m,.0047f);
    }
}

// Each tripod arm bears on a through-pin in a pair of reinforced ears. The
// supply tube is attached beside the joint, clear of the pin extraction path.
void receiverShoe(Kit& k,const Finish& f,int tube){
    k.plate({1.796f,0,-.755f},{.667f,1.021f,.179f},.067f,f.rail,.026f);
    k.screws({1.796f,0,-.846f},.476f,.822f,.056f,f.bright);
    V hinge{2.126f,0,-.956f};
    for(float side:signs){
        k.push(tr(0,.211f*side,0)*rx(pi*.5f));
        k.extrude({},{{1.568f,-.817f},{1.641f,-.958f},{2.033f,-1.134f},
                       {2.191f,-1.134f},{2.309f,-1.012f},{2.259f,-.863f},
                       {2.082f,-.763f},{1.658f,-.761f}},.112f,f.ash,.022f);
        k.pop();
        k.rod(hinge+Y*.152f*side,hinge+Y*.294f*side,.148f,f.rail,20);
        k.rod(hinge+Y*.271f*side,hinge+Y*.318f*side,.157f,f.brass,18);
        k.bolt(hinge+Y*.417f*side,Y*side,.078f,f.steel);
        k.beam({1.694f,.389f*side,-.832f},hinge+Y*.31f*side,.084f,.085f,f.steel,.012f);
    }
    k.rod(hinge-Y*.412f,hinge+Y*.412f,.101f,f.bright,16);
    k.rod(hinge-Y*.149f,hinge+Y*.149f,.196f,f.iron,20);
    V shaft=norm(V(26.974f,0,-16.65f));
    k.rod(hinge,hinge+.429f*shaft,.164f,f.ash,16);
    k.ring(hinge+.44f*shaft,shaft,.192f,.127f,.142f,f.steel,20);
    V unionBase{1.706f,.602f,-.736f};
    k.rod(unionBase+Z*.11f,unionBase-Z*.19f,.161f,f.bus,16);
    for(float d:{.111f,.211f})k.ring(unionBase-Z*d,Z,.176f,.07f,.072f,f.brass,8);
    k.pipe({unionBase-Z*.145f,unionBase-Z*.531f,{2.741f,.628f,-1.868f}},
           .085f,tube,14,.195f);
    k.ring({2.335f,.62f,-1.632f},shaft,.124f,.079f,.165f,f.iron,12);
}

void receiver(Kit& k,const Finish& f){
    k.push(tr(0,0,focus));
    // Open aperture, concentric light traps and the recessed spreader plate.
    // Everything receiving concentrated flux is seen from the dish, along +Z.
    k.ring(-Z*.511f,Z,2.019f,.981f,.378f,f.iron,96);
    k.ring(-Z*.756f,Z,1.988f,1.859f,.129f,f.steel,96);
    k.ring(-Z*.802f,Z,1.627f,1.281f,.224f,f.ash,96);
    k.ring(-Z*.957f,Z,1.429f,1.164f,.159f,f.iron,96);
    k.ring(-Z*1.044f,Z,1.417f,1.304f,.066f,f.steel,96);
    k.ring(-Z*1.061f,Z,1.272f,1.119f,.112f,f.brass,96);
    k.ring(-Z*.527f,Z,1.237f,1.102f,1.051f,f.bus,96);
    k.torus(-Z*1.118f,Z,1.184f,.037f,f.bright,96);
    for(int i=0;i<3;i++){
        float r=1.054f-.069f*i;
        float z=-.908f+.181f*i;
        k.ring(Z*z,Z,1.126f,r,.115f,i==1?f.iron:f.rail,80);
        k.torus(Z*(z-.059f),Z,r+.012f,.021f,i==1?f.brass:f.steel,80,8);
    }
    k.rod(-Z*.163f,Z*1.802f,1.313f,f.bus,56);
    k.rod(-Z*.193f,-Z*.142f,1.106f,f.iron,64);
    k.ring(-Z*.351f,Z,1.125f,.821f,.322f,f.iron,72);
    k.ring(-Z*.436f,Z,.856f,.758f,.087f,f.copper,72);
    // Hexagonal ends of the heat transfer channels are exposed to the flux.
    for(int i=-3;i<=3;i++)for(int j=-4;j<=4;j++){
        V p{.195f*i,.2251666f*(j+.5f*i),-.284f};
        if(p.x*p.x+p.y*p.y>.444f)continue;
        k.ring(p,Z,.126f,.102f,.206f,f.copper,6,.006f);
        k.rod(p+Z*.094f,p-Z*.071f,.097f,(i+j)%4?f.bus:f.rail,6,.007f);
    }
    // Split thermal shield with bolted retainers and the annular outlet.
    k.torus(-Z*.778f,Z,1.744f,.078f,f.copper,96,10);
    for(int i=0;i<24;i++){
        k.push(rz(i*tau/24));
        k.bolt({1.505f,0,-.915f},-Z,.055f,f.steel);
        k.bolt({1.362f,0,-1.08f},-Z,.032f,f.iron);
        if(i%2==0){
            k.box({1.185f,0,-1.153f},{.245f,.102f,.067f},f.ash,.015f);
            k.bolt({1.235f,0,-1.189f},-Z,.031f);
        }
        if(i%8!=4&&i%8!=5&&i%8!=3){
            k.bolt({1.924f,0,-.824f},-Z,.047f,f.iron);
            if(i%2==0){
                k.plate({1.731f,0,-.861f},{.293f,.118f,.067f},.028f,f.steel,.013f);
                k.bolt({1.814f,0,-.899f},-Z,.032f,f.iron);
            }
        }
        k.pop();
    }
    k.ring(Z*.397f,Z,1.513f,1.222f,1.15f,f.mli,48);
    k.cone(Z*1.73f,Z*2.35f,1.33f,.72f,f.white,36);
    k.rod(Z*2.31f,Z*2.62f,.57f,f.iron,24);
    k.sphere(Z*2.61f,.26f,f.bright,20);
    for(int i=0;i<5;i++)k.ring(Z*(1.f+.153f*i),Z,1.765f-.079f*i,1.265f,.062f,f.steel,48);
    for(int j=0;j<12;j++){
        k.push(rz(j*tau/12));
        k.beam({1.96f,0,-.46f},{1.465f,0,.34f},.107f,.129f,f.white);
        k.rod({1.49f,0,.29f},{1.49f,0,.97f},.061f,f.steel,10);
        k.pop();
    }
    k.pop();
    for(int j=0;j<3;j++){
        k.push(rz(rad(60)+j*tau/3));
        k.push(tr(0,0,focus));
        receiverShoe(k,f,j?f.copper:f.brass);
        k.pop();
        V a{29.1f,0,29.1f*29.1f/(4*focus)-.14f},b{2.126f,0,focus-.956f};
        k.rod(a,b,.143f,f.ash,12);
        for(float side:signs){
            V heel=a+1.58f*side*Y,head=b+.29f*side*Y;
            k.rod(heel-Z*.96f,heel+Z*.35f,.176f,f.rail,12);
            k.rod(heel,head,.094f,f.steel,12);
            for(int step=0;step<9;step++){
                float t=step/9.f,t1=(step+1)/9.f;
                V c=mix(heel,head,t),d=mix(a,b,t1)-.15f*Z;
                k.rod(c,d,.045f,f.iron,8);
                k.rod(c,mix(a,b,t),.043f,f.steel,8);
            }
        }
        V feed=a+V(0,1.899f,-.14f),supply={2.741f,.628f,focus-1.868f};
        k.rod(feed,supply,.086f,j?f.copper:f.brass,12);
        k.ring(supply,feed-supply,.117f,.071f,.183f,f.steel,16);
        k.pipe({feed,feed-.676f*Z,a+1.59f*Y-.835f*Z},.095f,f.iron,12,.169f);
        for(int i=0;i<9;i++){
            float t=i/9.f;
            V c=mix(feed,supply,t);
            k.ring(c,feed-supply,.119f,.073f,.119f,f.steel,12);
            k.rod(c,mix(a+1.58f*Y,b+.29f*Y,t),.046f,f.iron,8);
        }
        k.pop();
    }
}
void dishRibs(Kit& k,const Finish& f){
    auto h=[](float r){return r*r/(4*focus)-1.24f;};
    // Pinned trusses under the grid terminate in a rolled edge guard.
    for(float r:{4.21f,11.f,18.f,24.9f,30.38f,31.91f}){
        float z=h(r);
        k.ring(Z*(z-.28f),Z,r+.152f,r-.152f,.47f,f.iron,144,.043f);
        k.torus(Z*(z-.509f),Z,r,.112f,f.steel,144,8);
        k.torus(Z*(z-.079f),Z,r,.106f,f.ash,144,8);
    }
    k.torus(Z*9.21f,Z,32.24f,.166f,f.white,144,10);
    k.torus(Z*8.89f,Z,32.18f,.097f,f.brass,144,8);
    for(int j=0;j<24;j++){
        k.push(rz(j*tau/24));
        k.beam({31.86f,0,h(31.91f)-.18f},{32.28f,0,9.19f},.168f,.165f,f.ash);
        k.rod({31.91f,0,h(31.91f)-.21f},radial(tau/24)*32.24f+Z*9.2f,.051f,f.rail,8);
        float prev=4.15f;
        for(float r:{11.f,18.f,24.9f,30.38f,31.91f}){
            auto chord=[&](float radius){return V(radius,0,h(radius)-.3f);};
            auto heel=[&](float radius){return chord(radius)-Z*(.6f+.102f*(32.f-radius));};
            V a=chord(prev),b=chord(r),c=heel(prev),d=heel(r);
            k.rod(a,b,.118f,f.steel,10);
            k.rod(c,d,.14f,f.rail,10);
            k.rod(a,c,.108f,f.ash,10);
            k.rod(c,b,.081f,f.white,10);
            k.rod((a+b)*.5f,d,.068f,f.iron,8);
            k.rod(b-.143f*Z,b+.143f*Z,.231f,f.steel,10);
            if(r>31.f)k.rod(d,b,.133f,f.ash,10);
            if(j%6==0&&r<30.f){
                k.rod(a+Y*.316f,b+Y*.316f,.073f,f.copper,10);
                k.rod(a-Y*.316f,b-Y*.316f,.073f,f.steel,10);
                for(float t:{.04f,.21f,.38f,.55f,.72f,.89f}){
                    V p=mix(a,b,t);
                    k.rod(p-Y*.375f,p+Y*.375f,.04f,f.ash,8);
                }
            }
            prev=r;
        }
        k.pop();
    }
    // Split bearing, spreader sleeve and structural cage around the axle.
    k.ring(-Z*2.95f,Z,4.32f,3.51f,3.67f,f.bus,72);
    for(float z:{-5.26f,-4.74f,-3.35f,-1.35f,-.93f}){
        k.ring(Z*z,Z,4.607f,3.275f,.326f,f.steel,72);
        k.torus(Z*z,Z,4.572f,.084f,f.brass,72);
    }
    for(int i=0;i<18;i++){
        k.push(rz(i*tau/18));
        k.beam({4.29f,0,-1.12f},{4.29f,0,-4.88f},.204f,.23f,f.white);
        k.beam({4.28f,0,-1.02f},{3.68f,0,.131f},.291f,.35f,f.rail);
        k.bolt({4.f,0,-.753f},Z,.095f,f.steel);
        k.pop();
    }
}
} // namespace

T stationMirrorPose(){return tr(0,0,stationDishZ)*ry(rad(-22))*rx(rad(4.5f));}
void stationFacet(Kit& k){
    // The same removable cassette, parked level outside the basket.
    Finish f(k);
    k.put(mount(k,f));
    k.put(facetBase(k,f));
    int coating=k.mat({{.831f,.879f,.976f},.183f,.735f,.28f,{},METAL,.15f,.67f});
    k.extrude(Z*.019f,hexagon(cell-.077f),.065f,coating,.014f);
}
void stationMirror(Kit& k,int frame){
    Finish f(k);
    KitRng rng(0x5e4a079);
    int back=facetBase(k,f),jack=mount(k,f);
    auto optic=[&](V tint,float rough,float gloss,float wear){
        return k.mat({tint,rough,gloss,.28f,{},gloss>.99f?MIRROR:METAL,wear,.67f});
    };
    int gold[]={optic({.985f,.558f,.142f},.18f,.69f,.13f),optic({.96f,.59f,.209f},.21f,.75f,.18f),
                optic({.944f,.458f,.073f},.16f,.618f,.22f),optic({.98f,.647f,.168f},.136f,1,.105f)};
    int ag[]={optic({.831f,.879f,.976f},.183f,.735f,.15f),optic({.921f,.941f,.955f},.21f,.638f,.22f),
              optic({.765f,.84f,.911f},.115f,1,.113f),optic({.953f,.913f,.804f},.165f,.81f,.17f)};
    auto facePoly=hexagon(cell-.077f);
    for(int i=-13;i<=13;i++)for(int j=-19;j<=19;j++){
        V c=tileCentre(i,j);if(!inBasket(c))continue;
        V dx=X+Z*(c.x/(2*focus)),dy=Y+Z*(c.y/(2*focus)),n=norm(cross(dx,dy));
        T seat{dx,dy,n,c};
        uint32_t debris=(61+i*53+j)*0xc276ce41u;
        KitRng fragment(debris);
        float track=std::abs(c.y-.383f*c.x-21.7f);
        bool hit=c.x<1.5f&&track<4.21f;
        bool hole=(hit&&rng.chance(.48f))||(i==-6&&j==-4)||(i==5&&j==-10)||rng.chance(.018f);
        bool split=hit||rng.chance(.049f);
        k.put(jack,seat);
        for(auto step:std::array<std::pair<int,int>,3>{{{0,1},{1,0},{1,-1}}}){
            V q=tileCentre(i+step.first,j+step.second);
            if(!inBasket(q))continue;
            V u=norm(V(-q.x,-q.y,2*focus));
            V a=c-1.111f*n,b=q-1.111f*u;
            if(hit&&hole&&fragment.chance(.27f)){
                V dir=norm(b-a),lift=norm(cross(n,dir));
                V tear=mix(a,b,fragment.range(.34f,.56f))+.318f*lift-.366f*n;
                k.pipe({a,mix(a,b,.178f),tear},.078f,f.rail,10,.149f);
                k.ring(tear,tear-mix(a,b,.178f),.083f,.057f,.069f,f.bright,10);
                k.rod(b,mix(a,b,.711f),.079f,f.iron,10);
                k.rod(mix(a,b,.725f),mix(a,b,.661f)-.061f*lift,.037f,f.bright,8);
            }else k.rod(a,b,.078f,f.rail,10);
        }
        // A grazing debris strike enters through the upper left sector and
        // cuts a second narrower track where it has fragmented.
        if(hole){
            if(hit&&fragment.chance(.768f)){
                k.push(seat*rz(fragment.range(0,tau)));
                float span=fragment.range(.372f,1.277f);
                k.pipe({-.921f*Z,{.314f,0,-.841f},{span,.107f,-.37f},
                        {span+.019f,.178f,-.139f}},.046f,f.bright,10,.09f);
                k.pipe({{0,.12f,-.921f},{.514f,.023f,-.476f},
                        {.511f+span*.3f,-.292f,-.628f}},.064f,f.iron,10,.19f);
                k.hose({.181f,0,-.904f},{.417f,.419f,-.588f},
                       {.466f,.686f,-.883f},{span,.42f,-.147f},.024f,f.copper,8,8);
                k.ring({span,.137f,-.254f},Z,.084f,.044f,.094f,f.amber,12);
                k.pop();
            }
            continue;
        }
        // These cells are parked. Small offsets belong to the physical
        // alignment of each jack and never depend on frame or view.
        float error=split?.061f:.017f;
        T cellPose=seat*rx(rng.range(-error,error))*ry(rng.range(-error,error));
        k.put(back,cellPose);
        float r=hypotf(c.x,c.y);
        bool replaced=r<11.4f||r>28.47f||(i>=2&&j<-2&&i+j<2);
        bool yellow=rng.chance(replaced?.118f:.885f);
        int material=yellow?gold[rng.index(4)]:ag[rng.index(4)];
        k.push(cellPose*tr(0,0,.019f));
        if(split){
            k.push(rz(rng.index(6)*tau/6));
            int changed=ag[rng.index(4)],loss=rng.index(3);
            brokenFacet(k,material,changed,loss,debris^0x34b8ce2u);
            k.pop();
        }else k.extrude({},facePoly,.065f,material,.014f);
        k.pop();
    }
    dishRibs(k,f);
    receiver(k,f);
    (void)frame;
}

namespace {
// The inspection gallery is recessed inside the wheel. Walkable width and
// hand clearance are independent of the depth of the external insulation.
int gallery(Kit& k,const Finish& f,int type){
    return fitting(k,[&]{
        k.plate({0,0,.036f},{6.04f,3.84f,.296f},.21f,f.bus,.039f,3);
        k.frame({0,0,.204f},{5.93f,3.73f,.279f},.172f,.144f,f.rail,.024f,3);
        for(float side:signs){
            k.push(tr(2.12f*side,0,.172f));
            k.plate({0,0,.124f},{1.243f,3.25f,.284f},.13f,type==1?f.ash:f.rail,.032f,3);
            k.frame({0,.886f,.305f},{1.09f,1.289f,.14f},.107f,.092f,f.steel,.022f,3);
            k.plate({0,.886f,.28f},{.975f,1.17f,.062f},.087f,f.navy,.024f,3);
            for(int j=0;j<6;j++)k.box({0,.453f+.169f*j,.335f},{.851f,.076f,.092f},f.iron,.016f,1);
            k.plate({0,-.733f,.312f},{1.067f,1.31f,.139f},.072f,type?f.paint:f.bus,.016f,3);
            k.screws({0,-.733f,.384f},.916f,1.16f,.044f);
            handle(k,f,{-.265f,-.264f,.372f},{.265f,-.264f,.372f},Z,.113f,.032f,f.ash);
            k.pop();
            k.rod({side*1.395f,-1.89f,.39f},{side*1.395f,1.89f,.39f},.091f,f.steel,10);
            for(float y:signs)k.rod({side*1.395f,y*1.59f,.19f},{side*1.395f,y*1.59f,.475f},.135f,f.rail,10);
        }
        if(type<2){
            k.plate({0,.122f,.203f},{2.49f,2.79f,.105f},.321f,f.ink,.023f,5);
            for(float side:signs){
                k.push(tr(0,.635f*side+.11f,.241f));
                k.frame({},{2.379f,1.203f,.236f},.205f,.144f,f.ash,.025f,4);
                k.frame({0,0,.089f},{2.133f,.956f,.105f},.132f,.062f,f.iron,.015f,4);
                k.plate({0,0,.054f},{2.034f,.856f,.116f},.127f,f.navy,.012f,4);
                k.box({0,0,.134f},{.064f,.901f,.075f},f.bus,.012f,1);
                k.screws({0,0,.119f},2.127f,.964f,.035f);
                k.pop();
            }
        }else{
            k.plate({0,.08f,.264f},{2.3f,2.87f,.281f},.12f,f.rail,.025f,3);
            for(float x:signs)k.vent({.55f*x,.076f,.41f},.97f,2.62f,11,f.bus);
        }
        handle(k,f,{-.845f,-1.41f,.184f},{.845f,-1.41f,.184f},Z,.41f,.064f,type?f.steel:f.amber);
    });
}

void spoke(Kit& k,const Finish& f,bool conduit){
    // A pair of bridge trusses with tapered jacks and bolted inner slippers.
    k.plate({23.03f,0,0},{.687f,2.459f,6.81f},.185f,f.rail,.042f);
    k.plate({4.114f,0,0},{.731f,2.824f,6.428f},.206f,f.bus,.066f);
    for(float side:signs){
        k.push(tr(0,0,2.383f*side));
        k.box({4.29f,0,0},{1.12f,2.72f,1.14f},f.ash,.081f);
        k.box({22.71f,0,0},{1.23f,2.353f,1.11f},f.ash,.092f);
        k.box({13.35f,0,.173f*side},{18.25f,.18f,.146f},f.iron,.027f);
        for(float a:signs)k.beam({4.688f,a*1.12f,0},{22.82f,a*.747f,0},.187f,.168f,f.ash,.027f);
        for(int i=0;i<11;i++){
            float a=(i%2==0?1.f:-1.f);
            V p{4.65f+1.632f*i,a*(1.12f-.033f*i),0};
            V q{p.x+1.632f,-p.y+.033f*a,0};
            k.beam(p,q,.12f,.122f,f.steel,.019f);
            k.rod(p-Z*.149f,p+Z*.149f,.162f,f.rail,10);
            k.bolt(p+Z*(.147f*side),Z*side,.085f,f.bright);
        }
        for(float e:{4.444f,22.56f}){
            k.rod({e,0,-.716f},{e,0,.716f},.635f,f.bus,18);
            k.rod({e,0,-.793f},{e,0,.793f},.404f,f.steel,16);
            k.ring({e,0,.8f*side},Z,.356f,.266f,.081f,f.brass,20);
            k.bolt({e,0,.799f*side},Z*side,.186f,f.iron);
        }
        k.pop();
    }
    for(float x:{5.f,9.5f,14.f,18.5f,22.5f}){
        k.rod({x,0,-2.37f},{x,0,2.37f},.147f,f.iron,12);
    }
    if(conduit){
        k.rod({4.19f,0,0},{22.98f,0,0},1.075f,f.ash,24);
        for(int i=0;i<9;i++){
            V v{4.52f+i*2.24f,0,0};
            k.ring(v,X,1.23f,1.063f,.283f,f.rail,24);
            k.torus(v,X,1.227f,.052f,f.steel,24,8);
        }
    }else{
        for(float a:signs){
            k.rod({4.4f,0,.846f*a},{22.69f,0,.846f*a},.086f,a<0?f.copper:f.steel,10);
            for(int i=0;i<4;i++)k.rod({4.84f+4.46f*i,0,2.355f*a},{9.36f+4.46f*i,0,-2.355f*a},.061f,f.rail,8);
        }
    }
}

// Retainers are recessed into the raised, replaceable outer leaf. A captive
// quarter-turn tab bears against the seam strip on each long edge.
int serviceLeaf(Kit& k,const Finish& f,bool panel){
    return fitting(k,[&]{
        k.plate({0,0,.011f},{.925f,1.085f,.073f},.093f,f.iron,.012f);
        k.frame({0,0,.067f},{.896f,1.054f,.06f},.085f,.039f,f.steel,.008f);
        k.plate({0,0,.063f},{.795f,.939f,.071f},.058f,panel?f.ash:f.white,.016f);
        for(float side:signs){
            k.push(tr(side*.354f,0,.083f));
            k.plate({0,0,.015f},{.196f,.418f,.037f},.054f,f.seal,.009f);
            k.frame({0,0,.039f},{.203f,.43f,.062f},.054f,.024f,f.ash,.007f);
            k.rod(Z*.031f,Z*.051f,.069f,f.bright,20);
            k.rod(Z*.043f,Z*.064f,.043f,f.iron,12);
            k.box({0,.048f,.071f},{.053f,.217f,.023f},panel?f.brass:f.steel,.008f);
            k.box({0,.118f,.082f},{.018f,.05f,.011f},f.ink,.004f,1);
            k.bolt({0,-.138f,.037f},Z,.022f,f.steel);
            k.pop();
            // Knuckle and hinge pin are accessible with the cover closed.
            V p{side*.222f,-.475f,.102f};
            k.plate(p,{.225f,.142f,.048f},.018f,f.rail,.009f);
            k.rod(p-X*.134f+Z*.025f,p+X*.134f+Z*.025f,.023f,f.bright,12);
            k.ring(p+.024f*Z,X,.041f,.019f,.113f,f.ash,16);
            k.bolt({side*.347f,.398f,.097f},Z,.026f,f.iron);
            k.bolt({side*.347f,-.398f,.097f},Z,.026f,f.iron);
        }
        if(panel){
            k.plate({0,.013f,.099f},{.367f,.447f,.028f},.044f,f.bus,.007f);
            k.ring({0,.013f,.132f},Z,.129f,.089f,.062f,f.bright,28);
            k.rod({0,.013f,.119f},{0,.013f,.149f},.092f,f.iron,8);
            k.box({0,.012f,.154f},{.112f,.022f,.014f},f.bright,.005f);
            k.sign({0,.329f,.102f},.438f,.116f,"VENT",f.amber,f.ink);
        }else{
            handle(k,f,{-.164f,.242f,.097f},{.164f,.242f,.097f},Z,.102f,.029f,f.steel);
            k.sign({0,-.08f,.102f},.412f,.118f,"LIFT",f.rail,f.white,true,true);
            k.hazard({0,-.273f,.101f},.591f,.074f,f.amber,f.iron,.116f);
        }
    });
}
int seamBridge(Kit& k,const Finish& f){
    return fitting(k,[&]{
        k.plate({0,0,.026f},{.183f,.576f,.066f},.031f,f.rail,.014f);
        k.plate({0,0,.071f},{.141f,.529f,.044f},.022f,f.ash,.008f);
        for(float side:signs)k.bolt({0,.183f*side,.093f},Z,.039f,f.steel);
        k.box({0,0,.101f},{.181f,.084f,.036f},f.iron,.008f);
    });
}
void wheel(Kit& k,const Finish& f){
    k.push(tr(0,0,stationRingZ)*rz(rad(8)));
    k.push(scale(1,1,1.145f));
    // One continuous pressure casing carries the removable insulation tiles.
    k.lathe({},Z,{{23.39f,-3.39f},{24.14f,-4.07f},{26.92f,-4.07f},{27.93f,-3.32f},
                  {28.17f,-2.85f},{28.17f,2.85f},{27.93f,3.32f},{26.92f,4.07f},
                  {24.14f,4.07f},{23.39f,3.39f}},f.bus,288);
    KitRng rng(0xae452);
    constexpr float half=pi/36.f;
    // Section coordinates follow the outer and both end faces in order.
    constexpr XY path[]={{23.41f,-3.65f},{24.16f,-4.345f},{25.43f,-4.345f},
        {26.956f,-4.345f},{27.99f,-3.716f},{28.48f,-2.866f},{28.48f,-1.678f},
        {28.48f,-.215f},{28.48f,.215f},{28.48f,1.678f},{28.48f,2.866f},
        {27.99f,3.716f},{26.956f,4.345f},{25.43f,4.345f},{24.16f,4.345f},
        {23.41f,3.65f}};
    int tiles[15][3]{};
    T basis[15];
    for(int j=0;j<15;j++){
        auto a=path[j],b=path[j+1];
        // Use the actual tangent frame for wear coordinates. With one fixed
        // planar projection, the shoulder at 45 degrees stretches paint chips.
        V mid{.5f*(a.x+b.x),0,.5f*(a.y+b.y)};
        basis[j]=face(mid,{b.y-a.y,0,a.x-b.x},Y);
        auto local=inverse(basis[j]);
        for(int n=1;n<=3;n++){
            float u=.023f/hypotf(b.x-a.x,b.y-a.y);
            tiles[j][n-1]=cassette(k,mix(a.x,b.x,u),mix(a.y,b.y,u),
                mix(b.x,a.x,u),mix(b.y,a.y,u),half/n-.00095f,.291f,.029f,10/n+3);
            for(auto& v:k.s.meshes[tiles[j][n-1]].vertices){
                v.p=local*v.p;v.n=local.vec(v.n);
                if(v.edge>.8f){
                    float stain=.5f+.5f*cosf(6.1f*v.p.x+4.762f*v.p.y+2.2f*j);
                    v.ao*=.93f-.33f*stain;
                }
            }
        }
    }
    int ventLeaf=serviceLeaf(k,f,true),liftLeaf=serviceLeaf(k,f,false),strap=seamBridge(k,f);
    int weathered=k.paint({.578f,.551f,.489f},.49f,.638f,.22f);
    // Encased lip, paired hot and cold coolant runs, guard and return channel.
    for(float side:signs){
        k.ring({0,0,3.38f*side},Z,23.65f,23.037f,.386f,f.iron,216,.057f);
        k.torus({0,0,3.586f*side},Z,23.343f,.133f,f.steel,216);
        k.torus({0,0,3.1f*side},Z,23.119f,.079f,f.copper,216);
        k.torus({0,0,4.289f*side},Z,25.427f,.026f,f.iron,216,8);
        k.torus({0,0,.084f*side},Z,28.238f,.071f,side>0?f.steel:f.copper,240);
        k.ring(Z*(.178f*side),Z,28.411f,28.12f,.056f,f.rail,256,.012f);
    }
    int galleries[]{gallery(k,f,0),gallery(k,f,1),gallery(k,f,2)};
    int slip=fitting(k,[&]{
        for(float side:signs){
            k.box({24.388f,0,4.307f*side},{1.21f,.178f,.165f},f.steel,.027f);
            k.box({23.546f,0,3.623f*side},{.684f,.333f,.148f},f.rail,.025f);
            k.bolt({23.392f,0,side*3.697f},side*Z,.081f,f.steel);
            k.rod({28.325f,0,.18f*side},{28.325f,0,2.91f*side},.082f,f.iron,8);
            k.box({28.435f,0,.213f*side},{.13f,.252f,.258f},f.steel,.026f);
        }
    });
    for(int i=0;i<36;i++){
        k.push(rz(i*2*half));
        int type=(i%6==0)?-1:i%3==1?2:i%7==4?1:0;
        if(type<0)spoke(k,f,i%18==0);
        else{
            k.push(face({23.361f,0,0},-X,Y));
            k.put(galleries[type]);
            if(type!=2)for(float side:signs)k.plate({0,.635f*side+.11f,.362f},{2.034f,.859f,.013f},.077f,f.glass,.005f,3);
            for(float side:signs){
                k.plate({2.419f*side,1.857f,.363f},{.917f,.173f,.102f},.046f,f.iron,.018f,3);
                k.box({2.419f*side,1.857f,.431f},{.627f,.084f,.043f},i%7==3?f.fire:i%3==1?f.frost:f.ash,.012f,1);
            }
            k.pop();
        }
        k.put(slip,rz(half));
        for(int j=0;j<15;j++){
            if(j==7)continue;
            int n=(j==0||j==14)?1:(j==6||j==8)?3:((i+3*j)%5==0?3:2);
            XY a=path[j],b=path[j+1];
            for(int sub=0;sub<n;sub++){
                float angle=-half+(2*sub+1)*half/n;
                T pose=rz(angle);
                int m=rng.chance(.62f)?f.porcelain:(rng.chance(.82f)?f.white:f.ash);
                if((j==0||j==14)&&i%6==0)m=f.amber;
                bool open=(j==6&&i==14)||(j==13&&i==19&&sub==0)||(i%9==4&&j==9&&sub==1);
                V centre{.5f*(a.x+b.x),0,.5f*(a.y+b.y)};
                bool removable=((j==12||j==5)&&sub==n-1&&(i%6==2||i%6==5))||
                              ((j==9||j==2)&&sub==0&&(i%4==2||i%9==1))||
                              ((j==11||j==3)&&sub==0&&i%6==0);
                if((j==5||j==9||j==12||j==3)&&((i*5+sub)%11==3||removable))m=weathered;
                if(!open)k.put(tiles[j][n-1],pose*basis[j],m);
                k.push(pose*basis[j]);
                float width=std::hypot(a.x-b.x,a.y-b.y),h=half/n*centre.x;
                if(open){
                    k.plate({0,0,-.211f},{1.09f,1.386f,.21f},.085f,f.iron,.028f,3);
                    k.vent({0,0,-.104f},.913f,1.235f,7,f.rail);
                }else if(removable){
                    k.put((j==5||j==9)?ventLeaf:liftLeaf);
                    for(float edge:signs){
                        float x=.5f*width*edge;
                        k.box({x,0,-.046f},{.043f,1.278f,.155f},f.iron,.009f,1);
                        for(float y:signs){
                            V p{x,.355f*y,.059f};
                            k.beam(p,{.421f*edge,.355f*y,.091f},.079f,.083f,f.steel,.013f);
                            k.bolt(p+Z*.042f,Z,.029f,f.iron);
                        }
                    }
                }else if((i+j+sub)%11==3){
                    k.plate({0,0,.003f},{.398f,.743f,.066f},.052f,f.rail,.014f,3);
                    k.plate({0,0,.037f},{.342f,.681f,.038f},.04f,f.ash,.012f,3);
                    k.bolt({0,-.202f,.056f},Z,.047f,f.iron);
                    k.box({0,.139f,.062f},{.113f,.059f,.027f},f.seal,.008f,1);
                }
                if(!open&&(j==5||j==9||j==12||j==2)&&(sub==0||removable)){
                    // Strap across two adjacent leaves, anchored to the
                    // radial seam rather than the access cover itself.
                    float sag=h*h/(2*centre.x);
                    k.put(strap,tr(.316f,h,-sag*basis[j].z.x)*rx(-h*basis[j].z.x/centre.x));
                }
                if(!open&&(j==4||j==10||j==1||j==13))for(float y:signs){
                    V p{-.316f,y*(half/n*centre.x-.137f),.009f};
                    float offset=p.y*p.y/(2*centre.x);
                    k.bolt(p-Z*offset,Z,.046f,f.steel);
                }
                // Grip strips sit beside the open coolant run, one removable
                // saddle per bank.  Narrow clipped lines mark the tool slots.
                if(!open&&(j==6||j==8)&&sub==1){
                    float edge=j==6?-.499f:.499f;
                    k.plate({edge,0,.025f},{.301f,.842f,.077f},.038f,f.ash,.014f,3);
                    handle(k,f,{edge,-.294f,.062f},{edge,.294f,.062f},Z,.137f,.035f,
                           i%6==0?f.amber:f.steel);
                    for(float y:signs)k.bolt({edge+.095f,.32f*y,.063f},Z,.026f,f.iron);
                }else if(!open&&!removable&&(j==2||j==12)&&sub==0&&i%3==0){
                    k.plate({0,0,.012f},{.712f,.489f,.052f},.045f,f.iron,.009f,3);
                    k.sign({0,0,.038f},.637f,.403f,std::to_string(10+i),f.amber,f.ink,true,true);
                }
                k.pop();
            }
        }
        k.pop();
    }
    k.pop();
    k.rod(-Z*5.13f,Z*5.13f,3.45f,f.rail,80);
    for(float side:signs){
        for(float z:{1.23f,2.32f,3.827f,4.172f}){
            k.ring(Z*z*side,Z,3.978f,3.38f,z>3?.232f:.47f,z>3?f.steel:f.iron,72);
        }
        k.ring(Z*4.737f*side,Z,3.682f,3.36f,.723f,f.ash,72);
        k.ring(Z*4.894f*side,Z,3.694f,3.58f,.179f,f.amber,72);
        for(int i=0;i<24;i++){
            k.push(rz(tau*i/24));
            k.bolt({3.72f,0,4.286f*side},side*Z,.112f,f.steel);
            k.box({3.492f,0,3.12f*side},{.213f,.539f,.912f},i%3?f.rail:f.white,.039f);
            k.pop();
        }
    }
    k.pop();
}
} // namespace
} // namespace lantern

namespace lantern {
namespace {
// Recessed docking lamps. The curved bright inner block is seated in a
// machined pocket between two bridges, never floating on the outside wall.
void lamp(Kit& k,const Finish& f,V centre,float span,float h,int bulb){
    k.push(tr(centre));
    k.plate(Z*(h*.152f),{span,h,.36f*h},h*.212f,f.bus,h*.062f,3);
    k.frame(Z*(h*.373f),{span*.94f,.827f*h,.256f*h},h*.132f,h*.074f,f.steel,h*.022f,3);
    k.plate(Z*(h*.438f),{span*.927f-.159f*h,.68f*h,.271f*h},h*.125f,bulb,h*.087f,3);
    for(float side:signs)
        k.box({side*span*.289f,0,.532f*h},{.098f*h,.879f*h,.147f*h},f.iron,h*.029f);
    k.pop();
}

void pressureDoor(Kit& k,const Finish& f){
    k.push(tr(0,0,-3.32f));
    k.rod(-Z*.397f,-Z*.154f,1.87f,f.bus,96);
    k.ring(-Z*.088f,Z,1.679f,1.387f,.184f,f.rail,96);
    k.frame({},{2.105f,2.418f,.339f},.471f,.155f,f.steel,.036f,8);
    k.frame({0,0,.048f},{1.818f,2.148f,.244f},.312f,.06f,f.seal,.018f,8);
    k.plate({0,0,.048f},{1.73f,2.051f,.189f},.275f,f.ash,.031f,8);
    k.plate({0,-.057f,.132f},{1.405f,1.748f,.082f},.192f,f.white,.018f,6);
    k.frame({0,-.057f,.178f},{1.371f,1.724f,.036f},.197f,.029f,f.iron,.007f,5);
    for(float side:signs){
        // Hinge knuckles on the left, over-centre locking dogs on the right.
        k.push(tr(-.895f,.612f*side,.163f));
        for(float b:signs){
            k.plate({b*.064f,b*.094f,.052f},{.263f,.17f,.121f},.044f,f.rail,.012f);
            k.bolt({b*.144f,b*.094f,.113f},Z,.031f,f.bright);
        }
        k.rod(-Y*.229f+Z*.123f,Y*.229f+Z*.123f,.073f,f.steel,16);
        k.ring(Z*.123f,Y,.089f,.066f,.064f,f.iron,18);
        k.pop();
        k.push(tr(.884f,.632f*side,.159f));
        k.plate({0,0,.074f},{.337f,.261f,.157f},.048f,f.bus,.019f);
        k.rod(Z*.126f,Z*.23f,.109f,f.brass,18);
        k.beam({.051f,0,.223f},{-.281f,0,.223f},.087f,.089f,f.orange);
        k.bolt(Z*.269f,Z,.059f,f.steel);k.pop();

        k.vent({side*.467f,-.516f,.174f},.28f,.479f,7,f.rail);
        handle(k,f,{side*.567f,.179f,.18f},{side*.567f,.516f,.18f},Z,.132f,.029f,f.amber);
        k.push(tr(1.194f*side,0,-.135f)*rz(pi*.5f));
        k.plate(Z*.071f,{1.165f,.28f,.258f},.063f,f.iron,.027f,4);
        lamp(k,f,Z*.202f,.961f,.174f,f.fire);
        k.pop();
    }
    V p{0,.359f,.179f};
    k.rod(p,p+Z*.028f,.29f,f.navy,48);
    k.ring(p+Z*.053f,Z,.377f,.267f,.109f,f.bus,56);
    k.ring(p+Z*.121f,Z,.343f,.252f,.043f,f.bright,56);
    k.ring(p+Z*.091f,Z,.268f,.23f,.025f,f.seal,48);
    k.rod(p+Z*.078f,p+Z*.101f,.234f,f.glass,56);
    for(int j=0;j<12;j++)k.bolt(p+Z*.143f+radial(j*pi/6)*.301f,Z,.017f,f.iron);
    k.push(tr(0,-.379f,.18f));
    k.rod({},Z*.121f,.211f,f.steel,48);
    k.torus(Z*.146f,Z,.233f,.027f,f.amber,48);
    for(int j=0;j<3;j++)k.rod(Z*.148f,Z*.148f+.232f*radial(j*tau/3+.17f),.029f,f.amber,12);
    k.rod(Z*.12f,Z*.184f,.078f,f.bus,20);
    k.bolt(Z*.184f,Z,.039f,f.ash);k.pop();
    k.sign({0,-.782f,.179f},.543f,.132f,"PULL",f.iron,f.white);
    k.hazard({0,-1.115f,.172f},1.19f,.121f,f.amber,f.bus,.173f);
    lamp(k,f,{0,1.308f,-.119f},.944f,.146f,f.frost);
    k.pop();
}

void tunnel(Kit& k,const Finish& f){
    k.ring(-Z*1.817f,Z,1.922f,1.677f,3.32f,f.bus,112);
    for(float z:{-.358f,-.68f,-1.422f,-2.169f,-2.944f}){
        k.ring(Z*z,Z,1.698f,1.533f,.092f,f.rail,112);
        k.torus(Z*(z+.038f),Z,1.548f,.027f,f.steel,112,8);
        k.torus(Z*(z-.057f),Z,1.613f,.026f,f.copper,96,8);
    }
    for(int i=0;i<16;i++){
        k.push(rz(i*tau/16));
        k.beam({1.62f,0,-3.349f},{1.62f,0,-.247f},.101f,.097f,f.steel,.021f);
        for(float r:{-.686f,-1.429f,-2.188f,-2.931f}){
            k.plate({1.58f,0,r+.062f},{.139f,.157f,.041f},.015f,f.iron);
            k.bolt({1.58f,0,r+.084f},Z,.031f);
        }
        k.push(rz(pi/16)*face({1.656f,0,0},-X,Y));
        for(int j=0;j<3;j++){
            float x=-1.049f-j*.746f;
            k.plate({x,0,.032f},{.625f,.494f,.114f},.064f,((i+1)%4<2)?f.rail:f.bus,.014f,3);
            if(i==3||i==4||i==11||i==12){
                lamp(k,f,{x,0,.089f},.449f,.17f,i>8?f.fire:f.frost);
            }else if((i+1)%4==0||i%4==0){
                handle(k,f,{x-.224f,0,.084f},{x+.224f,0,.084f},Z,.139f,.025f,j?f.amber:f.ash);
            }else{
                k.screws({x,0,.089f},.527f,.38f,.023f,f.iron);
                k.box({x,.176f,.116f},{.522f,.043f,.058f},f.iron,.009f,1);
            }
        }
        if(i==1||i==6||i==10||i==13)
            for(float a:signs)k.cable({{-.448f,.062f*a,.062f},{-.478f,.062f*a,.169f},
                     {-2.774f,.062f*a,.169f},{-3.17f,.062f*a,.054f}},.03f,a<0?f.copper:f.seal,f.steel,.417f);
        k.pop();k.pop();
    }
    pressureDoor(k,f);
    // Compact virtual sources are tucked below the actual work-light strips.
    k.s.light(k.world({0,1.287f,-1.256f}),{2.15f,2.465f,2.671f},k.dir(.419f*X),k.dir(.121f*Z));
    k.s.light(k.world({0,-1.241f,-2.575f}),{2.38f,.974f,.227f},k.dir(.353f*X),k.dir(.095f*Z));
}

void lockJaw(Kit& k,const Finish& f,int frame,int pair){
    // Way, guide bearings, two telescoping pushrods and the travelling hook.
    float finish=pair?593.f:584.f;
    auto position=[&](float at){return smoothstep(finish-9,finish,at);};
    float shut=position(frame),delta=position(frame+.5f)-position(frame-.5f);
    // The two fork tines slide over this exposed transverse pin. The cheeks
    // straddle the forks, so the pin works in double shear under a tow load.
    V towPin{1.695f,0,.24f};
    k.rod(towPin-.573f*Y,towPin+.573f*Y,.081f,f.bright,28);
    for(float side:signs){
        k.push(tr(0,side*.464f,0));
        k.plate({1.691f,0,.033f},{.381f,.201f,.074f},.024f,f.rail,.009f);
        for(float u:signs)k.bolt({1.692f+u*.139f,0,.073f},Z,.028f,f.steel);
        k.push(rx(pi*.5f));
        k.extrude({},{{1.547f,.057f},{1.842f,.057f},{1.833f,.238f},
                  {1.804f,.314f},{1.753f,.355f},{1.638f,.355f},{1.586f,.314f},
                  {1.557f,.236f}},.137f,f.ash,.013f);
        k.pop();
        k.ring(towPin+.073f*side*Y,Y,.119f,.078f,.042f,f.brass,24);
        k.ring(towPin-.079f*side*Y,Y,.104f,.077f,.032f,f.iron,24);
        k.bolt(towPin+.111f*side*Y,side*Y,.062f,f.bright);
        k.pop();
        k.ring(towPin+side*.229f*Y,Y,.086f,.071f,.164f,f.steel,24);
    }
    k.plate({2.541f,0,-.173f},{1.32f,.791f,.398f},.115f,f.iron,.036f);
    k.plate({3.019f,0,.075f},{.38f,.632f,.266f},.043f,f.ash,.018f);
    k.screws({3.019f,0,.211f},.257f,.502f,.033f);
    lamp(k,f,{3.027f,0,.217f},.244f,.126f,k.glow(mix(V(12.f,4.35f,.36f),V(.48f,9.4f,5.8f),smoothstep(.76f,1.f,shut))));
    for(float side:signs){
        k.box({2.516f,.335f*side,.052f},{1.142f,.101f,.094f},f.steel,.016f);
        k.rod({2.526f,.189f*side,.128f},{2.995f,.189f*side,.128f},.103f,f.rail,16);
        k.ring({2.567f,.189f*side,.128f},X,.132f,.067f,.091f,f.brass,16);
        k.rod({2.107f+.305f*(1-shut),.189f*side,.128f},{2.545f,.189f*side,.128f},.062f,f.bright,14);
        k.cable({{3.064f,.28f*side,-.026f},{3.018f,.47f*side,-.089f},
                 {2.417f,.47f*side,-.097f},{2.369f,.401f*side,-.239f}},.037f,
                 side>0?f.copper:f.seal,f.steel,.353f,.087f);
    }
    k.push(tr(2.345f-.305f*shut,0,0),-.305f*delta*X);
    k.plate({0,0,.128f},{.352f,.619f,.225f},.063f,f.rail,.026f);
    k.rod({0,-.381f,.142f},{0,.381f,.142f},.094f,f.iron,16);
    // An independent dog slides radially over the central saddle between the
    // tines. Its stop lands above the pin, leaving the primary shuttles clear.
    k.push(rx(pi*.5f));
    k.extrude({},{{-.071f,.173f},{.131f,.173f},{.131f,.377f},{.057f,.503f},
                    {-.23f,.503f},{-.307f,.459f},{-.307f,.386f},{-.11f,.386f}},.281f,f.white,.017f);
    k.pop();
    k.hazard({-.089f,0,.504f},.244f,.216f,f.amber,f.bus,.105f);
    for(float side:signs)k.bolt({0,side*.383f,.142f},Y*side,.068f,f.steel);
    k.pop();
}

void shroud(Kit& k,const Finish& f){
    // The barrel terminates in a bolted bulkhead at the approach bridge.
    k.ring(-Z*2.201f,Z,2.769f,1.862f,3.437f,f.rail,112);
    k.rod(-Z*8.91f,-Z*3.493f,2.126f,f.ash,72);
    for(float z:{-1.26f,-3.51f,-4.019f,-6.619f,-8.83f}){
        float d=z>-4?2.804f:2.14f;
        k.ring(Z*z,Z,d+.157f,d-.183f,.147f,f.iron,96);
        k.torus(Z*(z+.072f),Z,d+.117f,.033f,f.bright,96,8);
    }
    k.ring(-Z*.621f,Z,3.114f,1.842f,.328f,f.iron,112);
    k.torus(-Z*.59f,Z,3.149f,.062f,f.steel,112);
    int outer=cassette(k,3.26f,-1.24f,3.291f,-.557f,pi/28-.004f,.285f,.028f);
    int shoulder=cassette(k,3.29f,-.539f,3.137f,-.319f,pi/28-.004f,.215f,.021f);
    int petals=cassette(k,3.116f,-.318f,1.882f,-.318f,pi/28-.004f,.179f,.016f);
    int slats=cassette(k,2.878f,-3.365f,2.878f,-1.374f,pi/20-.005f,.154f,.018f);
    for(int i=0;i<28;i++){
        k.push(rz((i+.5f)*tau/28));
        k.put(outer,{},i%7==1?f.amber:f.white);
        k.put(shoulder,{},i%9==7?f.ash:f.porcelain);
        k.put(petals,{},i%5==2?f.porcelain:f.white);
        for(float side:signs)k.bolt({3.033f,.247f*side,-.317f},Z,.028f,f.iron);
        if(i%7==2||i%7==4){
            k.box({2.815f,0,-.308f},{.204f,.286f,.027f},f.ash,.009f);
            k.bolt({2.805f,0,-.29f},Z,.053f);
        }
        k.pop();
    }
    for(int i=0;i<20;i++){
        k.push(rz(i*tau/20));
        k.put(slats,{},i%5==2?f.ash:f.white);
        k.beam({2.124f,0,-4.724f},{2.762f,0,-3.531f},.143f,.128f,f.steel);
        k.push(face({2.097f,0,-5.319f},X));
        k.plate({0,0,.058f},{2.347f,.599f,.124f},.075f,i%5?f.white:f.bus,.019f,3);
        if(i%5==0)k.vent({0,0,.124f},1.883f,.451f,4,f.rail);
        else k.screws({0,0,.122f},2.179f,.423f,.039f);
        k.pop();
        if(i%5==3){
            k.rod({2.139f,0,-6.717f},{2.139f,0,-8.845f},.114f,f.copper,12);
            k.ring({2.139f,0,-7.781f},Z,.149f,.092f,.12f,f.iron,16);
        }
        k.pop();
    }
}
} // namespace

void stationDock(Kit& k,int frame){
    Finish f(k);
    shroud(k,f);
    tunnel(k,f);
    k.ring(-Z*.332f,Z,2.081f,1.543f,.209f,f.bus,144);
    k.ring(-Z*.167f,Z,1.938f,1.536f,.178f,f.steel,144);
    k.ring(-Z*.076f,Z,1.891f,1.547f,.138f,f.iron,144);
    k.ring(-Z*.03f,Z,1.88f,1.791f,.06f,f.bright,144);
    k.ring(-Z*.034f,Z,1.669f,1.543f,.068f,f.ash,144);
    k.torus(-Z*.021f,Z,1.703f,.029f,f.seal,144,10);
    k.torus(-Z*.027f,Z,1.759f,.031f,f.seal,144,10);
    int stripe=cassette(k,2.068f,-.208f,1.967f,-.208f,pi/40-.011f,.046f,.007f,4);
    int guide=cassette(k,1.582f,-.113f,1.521f,-.016f,pi/20-.014f,.084f,.009f,6);
    for(int i=0;i<40;i++){
        T p=rz(i*tau/40);
        k.put(stripe,p,i%2?f.amber:f.rail);
        if(i%2==0)k.put(guide,p,i%10?f.iron:f.amber);
        k.bolt(p*V(1.641f,0,0),Z,.023f,f.steel);
        k.bolt(p*V(1.835f,0,.001f),Z,.024f,f.iron);
    }
    for(int i=0;i<4;i++){
        k.push(rz(i*pi*.5f+pi*.25f));
        lockJaw(k,f,frame,i%2);
        k.pop();
        k.push(rz(i*pi*.5f));
        if(i%2==0)for(float side:signs){
            k.push(rz(rad(20.f)*side));
            k.plate({2.627f,0,-.216f},{.776f,.448f,.227f},.082f,f.rail,.026f);
            lamp(k,f,{2.635f,0,-.098f},.633f,.193f,i%2?f.fire:f.frost);
            k.screws({2.627f,0,-.102f},.667f,.318f,.031f);
            k.pop();
        }
        // Keep all four incidence marks inside the identity plates. The two
        // lateral pairs are the only radial lamps beside the words.
        float index=i%2?2.008f:2.118f;
        k.plate({index,0,-.248f},{.177f,.626f,.25f},.044f,f.bus,.019f);
        k.push(tr(index,0,-.123f)*rz(pi*.5f));
        lamp(k,f,{},.566f,.107f,i%2?f.green:f.frost);
        k.pop();k.pop();
    }
    // Heel bars are in the pilot's sight line even as the top plate passes
    // behind the canopy brow. Stripes follow the bars around the aperture.
    for(float side:signs){
        k.push(tr(0,side*2.394f,-.308f));
        k.plate({0,0,.084f},{2.625f,.668f,.174f},.076f,f.bus,.026f);
        k.sign({0,0,.173f},2.508f,.594f,side>0?"DOCK A":"LANTERN-4",f.amber,f.ink,true,true);
        k.plate({0,.438f*side,.016f},{2.21f,.218f,.134f},.047f,f.rail,.023f);
        k.hazard({0,.438f*side,.086f},2.103f,.166f,f.amber,f.bus,.212f);
        k.pop();
        k.push(tr(side*2.767f,0,-.32f));
        k.plate({0,0,.077f},{1.039f,.957f,.16f},.089f,f.iron,.027f);
        k.sign({0,.062f,.158f},1.016f,.426f,side>0?"DOCK A":"ALIGN",side>0?f.amber:f.white,f.ink,true,true);
        k.hazard({0,-.302f,.163f},.964f,.194f,f.amber,f.bus,.184f);
        k.box({0,.346f,.176f},{.824f,.054f,.053f},f.steel,.011f);
        k.pop();
        for(float y:signs){
            V p{side*3.226f,y*.654f,-.59f};
            k.plate(p,{.582f,.869f,.474f},.084f,f.rail,.039f);
            k.plate(p+.236f*Z,{.493f,.802f,.156f},.064f,f.bus,.028f);
            k.vent(p+.318f*Z,.436f,.57f,7,f.steel);
            handle(k,f,p+V(-.192f,.351f*y,.308f),p+V(.192f,.351f*y,.308f),Z,.141f,.028f,f.amber);
            k.cable({p+V(0,.363f*y,.193f),p+V(0,.686f*y,.179f),p+V(-.632f*side,.729f*y,.137f)},
                    .054f,f.seal,f.iron,.282f,.121f);
        }
        // A swing-out inspection lamp above each keeper bank. They are live
        // only after the tow handshake. The brackets remain parked throughout.
        V head{side*4.047f,.241f,-.483f};
        for(float y:signs)k.beam({side*3.244f,.519f*y,-.673f},head+.227f*Y*y,
                                   .143f,.174f,f.rail,.032f);
        k.rod(head-Y*.463f,head+Y*.461f,.125f,f.steel,16);
        k.cable({{side*3.276f,.377f,-.707f},{side*3.594f,.279f,-.704f},
                 {side*3.852f,.196f,-.732f},head},.041f,f.seal,f.steel,.42f,.086f);
        V aim=norm(V(-.316f*side,-.012f,1));
        k.push(face(head,aim));
        k.plate({0,0,.116f},{.492f,.847f,.318f},.074f,f.ash,.024f);
        k.plate({0,0,.281f},{.421f,.782f,.114f},.039f,f.iron,.019f);
        for(int b=-1;b<=1;b++)lamp(k,f,{0,b*.227f,.343f},.379f,.154f,frame>=2041?f.fire:f.steel);
        k.box({0,.411f,.378f},{.569f,.048f,.44f},f.rail,.009f);
        if(frame>=2041)k.s.spot(k.world(Z*.501f),{56.f,34.9f,15.54f},k.dir(Z),31,12);
        k.pop();
    }
}
} // namespace lantern

namespace lantern {
namespace {
void truss(Kit& k,const Finish& f,float z,float half,int bays,bool pressurised){
    float pitch=5.25f;
    int node=fitting(k,[&]{
        k.box({},{.453f,.463f,.621f},f.rail,.051f);
        k.box({.219f,0,0},{.099f,.543f,.586f},f.ash,.023f);
        k.box({0,.246f,0},{.42f,.067f,.534f},f.ash,.012f);
        for(float side:signs){
            k.bolt({.268f,0,side*.139f},X,.065f,f.steel);
            k.bolt({0,.281f,side*.139f},Y,.065f,f.iron);
            k.ring(Z*(side*.307f),Z,.217f,.117f,.113f,f.iron,10);
        }
    });
    for(int j=0;j<4;j++){
        k.push(rz(j*pi*.5f)*tr(half,half,z));
        k.rod({},-pitch*bays*Z,.158f,f.ash,12);
        k.rod({0,-.239f,0},{0,-.239f,-pitch*bays},.084f,(j%2)?f.copper:f.steel,10);
        for(int i=0;i<=bays;i++){
            V p=-pitch*i*Z;
            k.put(node,tr(p));
            k.beam(p,p-2*half*Y,.222f,.237f,f.rail,.025f);
            if(i==bays)continue;
            V q=p-pitch*Z;
            V a=i%2?p:p-2*half*Y,b=i%2?q-2*half*Y:q;
            k.beam(a,b,.153f,.169f,(i+j)%4?f.ash:f.steel,.024f);
            if(pressurised){
                k.rod(p+.27f*X,q+.27f*X,.133f,f.steel,12);
                k.rod(p-.375f*X,q-.375f*X,.125f,f.seal,12);
                k.rod(p-.707f*X,q-.707f*X,.107f,f.copper,12);
                k.rod(p-.217f*Z-.709f*X,p-.217f*Z+.318f*X,.103f,f.rail,10);
            }else{
                k.beam((a+b)*.5f,p-((i+1)%2?0.f:2*half)*Y,.098f,.095f,f.iron,.011f);
                k.rod((a+b)*.5f-.125f*X,(a+b)*.5f+.125f*X,.174f,f.rail,12);
                k.bolt((a+b)*.5f+.126f*X,X,.069f,f.steel);
            }
        }
        k.pop();
    }
}

// A pressure bottle has dished ends, separate skirts, a feed boss, thermal
// blanket panels, clamps at the saddles and a small shutoff handwheel.
int tankFamily(Kit& k,const Finish& f,bool cryo){
    return fitting(k,[&]{
        k.rod(-Z*2.42f,Z*2.42f,.864f,f.iron,32);
        for(float side:signs){
            k.ellipsoid(Z*(side*2.412f),{.865f,.865f,.57f},cryo?f.silver:f.ash,32);
            k.ring(Z*(side*2.411f),Z,.952f,.81f,.212f,f.steel,36);
            k.torus(Z*(side*2.526f),Z,.848f,.061f,f.iron,36,8);
            k.rod(Z*(side*2.89f),Z*(side*3.167f),.261f,f.rail,18);
            k.ring(Z*(side*3.126f),Z,.32f,.122f,.122f,f.brass,24);
            k.box({0,-.867f,side*1.691f},{1.19f,.48f,.429f},f.rail,.048f);
            for(float a:signs){
                k.beam({a*.725f,-.348f,side*1.691f},{a*.522f,-1.005f,side*1.691f},.184f,.167f,f.ash);
                k.bolt({a*.373f,-1.108f,side*1.691f},-Y,.092f,f.steel);
            }
        }
        // Non-axisymmetric creases are also present in the shell geometry.
        for(int i=0;i<6;i++){
            float lo=-2.324f+i*.77467f;
            std::vector<Section> fabric;
            for(int j=0;j<=9;j++){
                float t=j/9.f,s=sinf(pi*t),r=.878f+s*(.052f+.019f*sinf(31*t+3*i));
                // Offset the blanket radii instead of bending a metre-wide
                // sweep around a crease: adjacent sections must stay ordered.
                fabric.push_back({{0,0,lo+t*.773f},r+.017f*s*sinf(22*t+i),
                                  r+.019f*s*cosf(33*t),j==0||j==9?.5f:.02f,.78f+.22f*s});
            }
            k.loft(fabric,cryo?f.mli:f.white,32);
            k.ring(Z*lo,Z,.966f,.841f,.086f,f.steel,32);
        }
        for(float z:{-1.689f,1.689f}){
            k.ring(Z*z,Z,1.01f,.877f,.176f,f.rail,32);
            k.ring(Z*z,Z,1.016f,.969f,.077f,f.ash,32);
            k.box({0,.979f,z},{.256f,.16f,.312f},f.iron,.024f);
            k.bolt({0,1.067f,z},Y,.072f);
        }
        k.pipe({{0,0,3.15f},{0,0,3.422f},{0,-1.223f,3.422f}},.098f,f.copper,12,.178f);
        k.rod({0,.22f,3.4f},{0,-.19f,3.4f},.149f,f.steel,12);
        k.torus({0,.232f,3.4f},Y,.189f,.036f,f.orange,18,8);
        k.rod({-.198f,.232f,3.4f},{.198f,.232f,3.4f},.041f,f.rail,10);
        k.pipe({{0,0,-3.101f},{0,0,-3.35f},{0,-1.223f,-3.35f}},.119f,f.steel,12,.18f);
        k.rod({.901f,.097f,-1.689f},{.901f,.097f,1.689f},.061f,f.copper,10);
    });
}

void vessel(Kit& k,const Finish& f,float z,bool forward){
    k.push(tr(0,0,z));
    k.rod(-Z*4.97f,Z*4.97f,2.032f,f.bus,56);
    for(float side:signs){
        k.ellipsoid(Z*(4.68f*side),{2.034f,2.034f,.65f},f.iron,40);
        k.ring(Z*(4.895f*side),Z,2.187f,1.973f,.244f,f.steel,64);
        k.ring(Z*(3.486f*side),Z,2.139f,1.979f,.193f,f.rail,64);
    }
    int leaf=cassette(k,2.146f,-1.647f,2.146f,1.647f,pi/16-.009f,.152f,.034f,8);
    for(int i=0;i<16;i++){
        k.push(rz(i*tau/16));
        for(float d:{-1.713f,1.713f}){
            k.put(leaf,tr(Z*d),i%6==3?f.ash:f.white);
            k.box({2.157f,0,d},{.107f,.483f,.869f},i%4?f.ash:f.rail,.027f);
            for(float a:signs)k.bolt({2.211f,0,d+.31f*a},X,.059f,f.steel);
        }
        for(float side:signs){
            k.box({2.041f,0,4.169f*side},{.237f,.532f,1.134f},forward?f.rail:f.iron,.032f);
            k.box({2.17f,0,4.169f*side},{.089f,.273f,.851f},i%2?f.ash:f.steel,.014f);
        }
        k.pop();
    }
    k.pop();
}

void airlockBridge(Kit& k,const Finish& f){
    truss(k,f,-9.f,2.435f,4,true);
    vessel(k,f,-14.25f,true);
    vessel(k,f,-24.75f,true);
    // A structural forward bulkhead, yokes and sliding hoist rails.
    k.ring(-9.f*Z,Z,3.196f,2.055f,.324f,f.bus,64);
    k.ring(-8.827f*Z,Z,3.017f,2.166f,.092f,f.steel,64);
    for(int i=0;i<8;i++){
        k.push(rz(tau*i/8));
        k.box({2.76f,0,-8.77f},{.73f,.53f,.423f},f.ash,.069f);
        k.bolt({2.72f,0,-8.55f},Z,.118f,f.iron);
        k.beam({2.993f,0,-8.749f},{2.16f,0,-6.881f},.157f,.237f,f.rail);
        k.pop();
    }
    for(float a:signs){
        k.beam({a*1.329f,2.68f,-9.f},{a*1.329f,2.68f,-29.921f},.163f,.228f,f.rail);
        k.rod({a*1.213f,3.456f,-9.f},{a*1.213f,3.456f,-30.08f},.051f,f.white,12);
        for(int i=0;i<=12;i++){
            V p{a*1.213f,2.797f,-9.f-1.745f*i};
            k.rod(p,p+.669f*Y,.066f,f.ash,10);
            k.rod(p-.22f*Y,p+.174f*Y,.098f,f.rail,12);
            k.rod(p-.077f*Y,p-.077f*Y+1.244f*a*X,.094f,f.steel,12);
            if(i<12){
                k.rod(p+.317f*Y,p+.317f*Y-Z*1.748f,.022f,f.steel,8);
                for(int j=0;j<3;j++)
                    k.box(p+V(.617f*a,.035f,-.404f-j*.446f),{.122f,.161f,.239f},f.steel,.02f);
            }
        }
        k.cable({{a*1.717f,2.38f,-8.82f},{a*1.717f,2.809f,-9.738f},
                 {a*1.717f,2.809f,-28.919f},{a*1.717f,2.161f,-30.f}},.091f,
                 a>0?f.seal:f.copper,f.rail,1.745f,.26f);
    }
    for(int j=0;j<64;j++){
        float z=-9.153f-.325f*j;
        k.box({0,2.754f,z},{2.68f,.108f,.257f},j%12?f.iron:f.amber,.012f,1);
    }
    for(int i=0;i<4;i++){
        float z=-11.621f-5.25f*i;
        k.push(face({0,-2.44f,z},-Y,Z));
        k.plate({0,0,.257f},{4.644f,4.82f,.689f},.161f,f.rail,.057f);
        k.plate({0,.096f,.619f},{4.356f,4.197f,.281f},.162f,i%2?f.white:f.ash,.032f);
        k.vent({0,-.9f,.764f},3.824f,1.142f,6,f.rail);
        k.sign({0,.87f,.766f},3.949f,1.139f,i<2?"LANTERN-4":"AIRLOCK",f.amber,f.ink,true,true);
        k.pop();
    }
}

int batteryRack(Kit& k,const Finish& f){
    return fitting(k,[&]{
        k.plate({0,0,.228f},{4.863f,4.862f,.539f},.138f,f.bus,.047f);
        k.frame({0,0,.752f},{4.786f,4.795f,.625f},.142f,.141f,f.steel,.036f,3);
        for(float side:signs){
            k.rod({side*2.164f,-2.176f,.652f},{side*2.164f,2.176f,.652f},.12f,f.copper,12);
            k.box({side*2.287f,0,.361f},{.29f,4.888f,.906f},f.rail,.049f);
            k.box({0,side*2.053f,.747f},{4.395f,.351f,.433f},f.rail,.034f);
            for(float a:signs)k.bolt({a*1.746f,side*2.063f,.97f},Z,.084f);
        }
        for(int i=-2;i<=2;i++){
            k.push(tr(.796f*i,0,.452f));
            k.plate({0,0,.406f},{.714f,3.568f,.834f},.082f,i==1?f.ash:f.rail,.027f,3);
            k.plate({0,0,.835f},{.647f,3.398f,.092f},.042f,f.bus,.016f,3);
            for(int j=-3;j<=3;j++){
                k.box({0,j*.351f,.948f},{.568f,.225f,.161f},j==0?f.ash:f.paint,.026f,1);
                k.box({0,j*.351f,1.046f},{.343f,.088f,.067f},f.seal,.013f,1);
            }
            for(float a:signs){
                V p{0,1.417f*a,.934f};
                k.rod(p-.1f*Z,p+.131f*Z,.118f,f.brass,10);
                k.rod(p+.064f*Z,p+.461f*a*Y+.064f*Z,.051f,a>0?f.orange:f.seal,10);
                k.rod(p+.461f*a*Y+.064f*Z,p+.461f*a*Y-.127f*Z,.064f,f.steel,10);
            }
            k.pop();
        }
    });
}

void radiator(Kit& k,const Finish& f){
    // Local +Y extends the fin above the bus, the long pin runs along Z.
    k.rod({0,2.832f,-5.227f},{0,2.832f,5.218f},.358f,f.rail,24);
    for(float side:signs){
        k.rod({0,2.832f,4.717f*side},{0,2.832f,5.208f*side},.547f,f.ash,24);
        k.torus({0,2.832f,4.822f*side},Z,.521f,.072f,f.brass,24);
        for(float a:signs){
            k.beam({0,2.873f,4.997f*side},{a*2.436f,2.435f,5.193f*side},.242f,.235f,f.rail);
            k.rod({0,4.745f,4.978f*side},{a*2.425f,2.42f,5.183f*side},.103f,f.steel,10);
        }
    }
    k.push(tr(0,2.847f,0)*rz(rad(13)));
    int panel=fitting(k,[&]{
        k.box({},{.156f,3.851f,4.651f},f.bus,.036f);
        for(float side:signs){
            k.push(face({.074f*side,0,0},side*X));
            k.frame(Z*.092f,{4.717f,3.994f,.224f},.097f,.123f,f.steel,.026f,3);
            for(int j=0;j<4;j++)for(int i=0;i<3;i++){
                V p{1.12f*(j-1.5f),1.238f*(i-1.f),.073f};
                k.box(p,{1.085f,1.196f,.172f},side>0?f.navy:f.iron,.023f,1);
                k.box(p+Z*.094f,{.049f,1.17f,.029f},f.rail,.01f,1);
            }
            k.screws(Z*.201f,4.576f,3.829f,.043f);
            k.pop();
        }
    });
    for(float side:signs)for(int i=0;i<3;i++){
        k.put(panel,tr(0,2.672f+i*4.131f,2.519f*side));
    }
    for(float z:{-4.98f,0.f,4.98f}){
        k.beam({0,0,z},{0,13.17f,z},.265f,.262f,f.ash,.031f);
        k.rod({-.111f,0,z},{-.111f,13.114f,z},.057f,f.copper,10);
        for(int j=0;j<=3;j++)k.box({0,j*4.133f+.598f,z},{.487f,.317f,.459f},f.rail,.05f);
    }
    for(float side:signs)k.pipe({{.173f,-.146f,side*.344f},{.177f,.356f,side*.322f},
                  {.176f,.375f,side*4.986f},{.177f,12.948f,side*4.986f}},.065f,f.brass,10,.175f);
    k.pop();
}

void boom(Kit& k,const Finish& f){
    k.box({0,2.43f,0},{2.13f,.723f,1.938f},f.ash,.093f);
    k.rod({0,2.645f,0},{0,3.03f,0},.884f,f.iron,24);
    k.rod({0,2.86f,0},{0,9.228f,0},.117f,f.rail,12);
    for(int i=0;i<3;i++){
        k.push(ry(i*tau/3));
        k.rod({.763f,2.972f,0},{.168f,8.335f,0},.087f,f.steel,10);
        k.rod({.759f,3.112f,0},{2.469f,2.427f,0},.091f,f.iron,10);
        for(int j=0;j<5;j++){
            V a{.763f-.12f*j,2.971f+1.072f*j,0},b=a+V(-.119f,1.071f,0);
            k.rod(a,ry(tau/3)*b,.045f,f.ash,8);
            k.rod(a,ry(tau/3)*a,.052f,f.rail,8);
        }
        k.pop();
    }
    k.lathe(Y*9.04f,Y,{{.22f,-.14f},{1.04f,.339f},{1.15f,.542f},{1.142f,.642f},
          {.85f,.421f},{.379f,.211f},{.149f,.189f}},f.white,48);
    k.torus(Y*9.624f,Y,1.148f,.049f,f.steel,48);
    k.rod({0,9.12f,0},{0,10.168f,0},.069f,f.steel,10);
    k.rod({0,10.082f,0},{0,10.262f,0},.122f,f.iron,12);
    k.sphere({0,10.277f,0},.088f,f.red,16);
    k.rod({0,6.585f,0},{0,6.914f,0},.463f,f.iron,18);
    for(float side:signs){
        V q{.282f*side,6.74f,0};
        k.rod(q,q+2.f*X*side,.076f,f.steel,10);
        k.rod(q+1.937f*X*side-Y*.438f,q+1.937f*X*side+Y*.439f,.041f,f.ash,10);
    }
}

void bank(Kit& k,const Finish& f,float elevation,int tank){
    for(float side:signs){
        k.box({0,elevation+.137f,side*1.69f},{4.96f,.369f,.696f},f.rail,.056f);
        k.box({0,elevation+.054f,side*3.411f},{4.706f,.305f,.374f},f.bus,.036f);
        k.rod({-2.39f,elevation+.17f,side*3.411f},{2.39f,elevation+.17f,side*3.411f},.142f,f.steel,10);
    }
    for(float side:signs){
        k.put(tank,tr(side*1.126f,elevation+1.42f,0));
        k.rod({side*2.356f,elevation+.104f,3.429f},{side*2.356f,elevation+.104f,-3.429f},.121f,f.copper,12);
        for(float direction:signs){
            V outlet{side*1.126f,elevation+.17f,direction*3.411f};
            k.rod(outlet-X*.194f,outlet+X*.194f,.199f,f.rail,18);
            k.rod(outlet,outlet+.307f*Y,.17f,f.steel,18);
            k.ring(outlet+.310f*Y,Y,.207f,.104f,.083f,f.brass,10);
            k.ring(outlet+.427f*Y,Y,.149f,.097f,.093f,f.iron,16);
            for(float s:signs)k.ring(outlet+X*(.192f*s),X,.226f,.126f,.084f,f.ash,12);
            V elbow{side*2.353f,elevation+.142f,direction*3.419f};
            k.rod(elbow-side*X*.184f,elbow+side*X*.161f,.183f,f.iron,16);
            k.rod(elbow-direction*Z*.264f,elbow,.169f,f.steel,16);
            k.ring(elbow-direction*Z*.268f,Z,.192f,.103f,.083f,f.brass,10);
            k.bolt(elbow+.16f*side*X,side*X,.104f,f.bright);
        }
    }
}

void plantSpine(Kit& k,const Finish& f){
    airlockBridge(k,f);
    truss(k,f,-40.125f,2.435f,12,false);
    vessel(k,f,-45.375f,false);
    vessel(k,f,-76.875f,false);
    int gold=tankFamily(k,f,true),ivory=tankFamily(k,f,false),battery=batteryRack(k,f);
    for(float side:signs){
        k.put(battery,face({side*2.5f,0,-11.625f},side*X));
        k.put(battery,face({side*2.5f,0,-16.875f},side*X));
        k.push(tr(0,0,-24.75f)*rz(-side*pi*.5f));bank(k,f,2.483f,side>0?gold:ivory);k.pop();
        k.put(battery,face({side*2.5f,0,-42.75f},side*X));
        k.put(battery,face({side*2.5f,0,-48.f},side*X));
        k.push(tr(0,0,-55.875f)*rz(-side*pi*.5f));bank(k,f,2.48f,gold);k.pop();
        k.push(tr(0,0,-55.875f)*rz(side>0?pi:0));bank(k,f,2.48f,ivory);k.pop();
        k.push(tr(0,0,-66.375f)*rz(side>0?pi:0));radiator(k,f);k.pop();
        k.push(tr(0,0,-76.875f)*rz(side>0?pi:0));bank(k,f,2.48f,gold);k.pop();
        k.put(battery,face({side*2.5f,0,-74.25f},side*X));
        k.put(battery,face({side*2.5f,0,-79.5f},side*X));
    }
    k.push(tr(0,0,-45.375f));boom(k,f);k.pop();
    k.push(tr(0,0,-47.377f)*rz(pi)*scale(.728f,.728f,.728f)*tr(0,.953f,0));boom(k,f);k.pop();
    // The hollow rear bays carry exposed bus conductors and coolant returns.
    for(int i=0;i<4;i++){
        k.push(rz(i*pi*.5f));
        k.rod({1.183f,0,-50.427f},{1.183f,0,-71.765f},.23f,i%2?f.silver:f.brass,16);
        k.rod({1.183f,0,-81.634f},{1.183f,0,-103.782f},.217f,i%2?f.steel:f.copper,16);
        for(float z:{-50.625f,-55.875f,-61.125f,-66.375f,-71.625f,-82.125f,-87.375f,-92.625f,-97.875f,-103.125f}){
            k.beam({1.211f,0,z},{2.425f,2.41f,z},.106f,.117f,f.rail,.017f);
            k.ring({1.183f,0,z},Z,.313f,.189f,.291f,f.ash,16);
        }
        k.pop();
    }
    // Rotating drive train bridges the gimbal to the four aft truss chords.
    k.rod(-Z*110.31f,-Z*102.9f,1.968f,f.rail,48);
    k.ring(-Z*103.015f,Z,2.661f,1.741f,.369f,f.steel,48);
    for(int i=0;i<8;i++){
        k.push(rz(i*pi/4));
        k.beam({2.092f,0,-103.113f},{2.23f,0,-108.559f},.417f,.527f,i%2?f.iron:f.ash);
        k.bolt({2.277f,0,-102.828f},Z,.12f,f.iron);
        k.pop();
    }
    k.sphere(-Z*110.f,3.358f,f.iron,56);
    k.push(stationMirrorPose());
    k.rod(-Z*5.374f,Z*.179f,3.411f,f.bus,64);
    k.ring(-Z*.385f,Z,3.753f,3.225f,1.396f,f.ash,72);
    k.torus(Z*.342f,Z,3.683f,.119f,f.steel,72);
    k.pop();
}
} // namespace

void stationPlant(Kit& k,int frame){
    Finish f(k);
    stationDock(k,frame);
    wheel(k,f);
    plantSpine(k,f);
    k.push(stationMirrorPose());
    stationMirror(k,frame);
    k.pop();
}
} // namespace lantern

namespace lantern {
namespace {
// Tug 9. Capture lugs sit under the moving noses with the pilots' sightline
// clear. A non-deployed boarding sleeve lies folded below the windshield.
void grapples(Kit& k,const Finish& f,int frame){
    for(int j=0;j<4;j++){
        k.push(rz(pi*.25f+j*pi*.5f));
        // Each open fork slips down on the cross-pin. Two sliding tapered
        // wedges then seat behind the pin, driven by short diagonal cylinders.
        float first=j%2?584.f:575.f;
        auto shoe=[&](float u){return .261f*smoothstep(first,first+6.f,u);};
        float x=shoe(frame)-.261f,dx=shoe(frame+.5f)-shoe(frame-.5f);
        V axle{1.559f,0,.652f};
        k.rod(axle-Y*.352f,axle+Y*.352f,.094f,f.steel,20);
        k.rod(axle-Y*.143f,axle+Y*.143f,.163f,f.rail,24);
        k.plate({1.742f,0,.356f},{.182f,.471f,.061f},.023f,f.steel,.009f);
        k.plate({1.451f,0,.228f},{.145f,.521f,.139f},.031f,f.iron,.013f);
        for(float a:signs){
            k.push(tr(0,.229f*a,0));
            k.push(rx(pi*.5f));
            k.extrude({},{{1.39f,.158f},{1.584f,.158f},{1.601f,.184f},
                         {1.601f,.257f},{1.625f,.298f},{1.664f,.332f},{1.723f,.332f},
                         {1.77f,.294f},{1.79f,.248f},{1.79f,.184f},{1.81f,.158f},
                         {1.857f,.158f},{1.857f,.417f},{1.697f,.702f},
                         {1.611f,.787f},{1.491f,.787f},{1.399f,.709f}},.147f,f.ash,.012f);
            k.pop();
            k.arc({1.695f,.071f*a,.24f},Y,.1f,.011f,0,pi,f.brass,24,8);
            k.ring(axle+.086f*a*Y,Y,.131f,.074f,.053f,f.iron,24);
            k.bolt(axle+.121f*a*Y,Y*a,.069f,f.bright);
            k.box({1.437f,0,.109f},{.14f,.201f,.128f},f.rail,.024f);
            k.box({1.834f,0,.107f},{.051f,.164f,.116f},f.steel,.016f);
            k.push(tr(x,0,0),X*dx);
            k.push(rx(pi*.5f));
            k.extrude({},{{1.349f,.072f},{1.803f,.072f},{1.83f,.107f},
                           {1.807f,.153f},{1.351f,.153f}},.137f,f.brass,.009f);
            k.pop();
            k.rod({1.377f,-.122f,.106f},{1.377f,.122f,.106f},.046f,f.iron,14);
            k.bolt({1.377f,.121f*a,.106f},a*Y,.033f,f.steel);
            k.pop();
            V shoeTip{1.377f+x,.113f*a,.106f},base{1.477f,.113f*a,.529f};
            V d=norm(shoeTip-base);
            k.rod(base-.149f*Y,base+.149f*Y,.059f,f.iron,14);
            k.rod(base,shoeTip,.023f,f.bright,12);
            k.rod(base,base+.227f*d,.046f,f.rail,14);
            k.ring(base+.212f*d,d,.055f,.039f,.051f,f.amber,14);
            k.bolt({1.734f,.074f*a,.435f},Y*a,.039f,f.iron);
            k.bolt({1.492f,.074f*a,.356f},Y*a,.033f,f.iron);
            k.pop();
        }
        k.rod(axle,{1.775f,0,2.339f},.137f,f.bright,20);
        k.ring({1.603f,0,.95f},{.109f,0,1},.177f,.125f,.136f,f.iron,20);
        k.ring({1.623f,0,1.09f},{.109f,0,1},.156f,.127f,.048f,f.rail,20);
        k.rod({1.716f,0,1.683f},{1.966f,0,4.547f},.215f,f.rail,16);
        k.rod({1.728f,0,1.776f},{1.756f,0,2.031f},.251f,f.amber,16);
        k.ring({1.716f,0,1.694f},{.091f,0,1},.234f,.137f,.105f,f.seal,24);
        k.ring({1.761f,0,2.087f},{.091f,0,1},.238f,.194f,.061f,f.bright,24);
        k.hose({1.427f,.297f,.477f},{1.073f,.347f,.884f},{1.364f,.248f,1.631f},
               {1.719f,.139f,2.316f},.026f,f.seal,12,10);
        k.box({1.965f,0,4.27f},{.599f,.581f,.827f},f.ash,.073f);
        k.rod({1.966f,-.362f,4.27f},{1.966f,.362f,4.27f},.208f,f.iron,18);
        for(float side:signs){
            k.beam({1.973f,side*.273f,4.299f},{1.744f,side*.781f,5.734f},.206f,.155f,f.iron);
            k.bolt({1.966f,.365f*side,4.27f},side*Y,.143f,f.steel);
            k.ring({1.966f,.348f*side,4.27f},Y,.201f,.143f,.075f,f.brass,20);
            k.beam({1.76f,.187f*side,2.048f},{2.103f,.246f*side,3.976f},.071f,.071f,f.rail);
            k.rod({2.087f,.233f*side,3.964f},{2.104f,.233f*side,4.206f},.103f,f.iron,10);
        }
        k.pop();
    }
}

void cabin(Kit& k,const Finish& f){
    // A three-window flight deck sits over a flattened lower pressure casing.
    k.plate({0,-1.069f,4.992f},{3.451f,1.208f,4.397f},.421f,f.ash,.126f);
    k.plate({0,-1.129f,2.787f},{2.924f,.818f,.434f},.157f,f.rail,.061f);
    k.rod({0,-1.069f,2.284f},{0,-1.069f,2.716f},.505f,f.iron,36);
    for(int i=0;i<5;i++)k.ring({0,-1.069f,2.339f+i*.077f},Z,.573f,.451f,.044f,f.steel,36);
    k.rod({0,-1.069f,2.226f},{0,-1.069f,2.339f},.533f,f.bus,36);
    k.push(tr(0,-1.069f,2.226f)*ry(pi));
    k.ring(Z*.021f,Z,.525f,.425f,.052f,f.steel,48);
    k.ring(Z*.046f,Z,.422f,.388f,.041f,f.seal,48);
    k.rod(Z*.026f,Z*.081f,.389f,f.ash,48);
    for(int j=0;j<12;j++)k.bolt(Z*.047f+radial(j*tau/12)*.473f,Z,.023f,f.iron);
    k.ring(Z*.096f,Z,.234f,.168f,.054f,f.iron,32);
    k.rod(Z*.082f,Z*.114f,.169f,f.navy,24);
    k.torus(Z*.133f,Z,.199f,.021f,f.amber,32);
    for(float side:signs){
        k.plate({side*.314f,0,.102f},{.105f,.253f,.071f},.029f,f.steel,.013f);
        k.bolt({side*.314f,0,.137f},Z,.031f);
    }
    handle(k,f,{-.164f,-.265f,.082f},{.164f,-.265f,.082f},Z,.086f,.023f,f.orange);
    k.pop();
    k.plate({0,.288f,4.77f},{3.345f,2.39f,.479f},.415f,f.bus,.097f);
    k.plate({0,1.473f,4.19f},{3.466f,.293f,1.759f},.121f,f.white,.062f);
    k.push(tr(0,.435f,3.095f)*rx(rad(22)));
    k.frame({},{3.346f,2.137f,.247f},.237f,.186f,f.rail,.033f,6);
    k.frame({0,0,-.065f},{3.039f,1.834f,.112f},.13f,.067f,f.seal,.017f,5);
    k.plate({0,0,-.06f},{2.935f,1.727f,.051f},.115f,f.glass,.012f,5);
    k.frame({0,0,-.117f},{3.225f,2.025f,.067f},.186f,.047f,f.ash,.013f,6);
    for(float side:signs){
        k.beam({side*1.076f,-.888f,-.113f},{side*.692f,.889f,-.113f},.124f,.094f,f.iron);
        for(int j=0;j<5;j++){
            k.bolt({1.558f*side,.39f*(j-2),-.124f},-Z,.033f,f.bright);
            k.bolt({.645f*(j-2),side*.957f,-.124f},-Z,.033f,f.steel);
            V p=mix({1.076f*side,-.888f,-.113f},{.692f*side,.889f,-.113f},.105f+.20f*j);
            k.bolt(p-.062f*Z,-Z,.024f,f.steel);
        }
        k.plate({1.273f*side,-.963f,-.155f},{.498f,.134f,.083f},.03f,f.rail,.012f);
        k.rod({1.059f*side,-.964f,-.205f},{1.489f*side,-.964f,-.205f},.043f,f.amber,14);
        k.push(tr(side*.895f,.904f,-.137f)*ry(pi));
        lamp(k,f,{},.638f,.081f,f.frost);
        k.pop();
    }
    k.pop();
    k.plate({0,.095f,4.295f},{1.076f,1.417f,.276f},.227f,f.rail,.071f);
    k.plate({0,.535f,4.139f},{.847f,.537f,.244f},.136f,f.seal,.057f);
    k.plate({0,-.337f,3.224f},{2.818f,.424f,.434f},.095f,f.bus,.044f);
    for(float side:signs){
        k.push(face({side*1.587f,.412f,3.653f},side*X,Y)*scale(-side,1,1));
        // The acute window frame follows the sloping front light. Each
        // glazing layer is separately closed to avoid paper-thin silicon.
        k.extrude({0,0,.006f},{{-1.127f,-.931f},{.971f,-.931f},{.971f,.965f},{-.414f,.965f}},
                  .067f,f.glass,.016f);
        for(auto pair:std::array<std::pair<V,V>,4>{{
            {{-1.127f,-.931f,0},{.971f,-.931f,0}},{{.971f,-.931f,0},{.971f,.965f,0}},
            {{.971f,.965f,0},{-.414f,.965f,0}},{{-.414f,.965f,0},{-1.127f,-.931f,0}}}}){
            k.beam(pair.first,pair.second,.242f,.213f,f.ash,.027f,Z);
            k.beam(pair.first+.092f*Z,pair.second+.092f*Z,.113f,.116f,f.iron,.02f,Z);
            k.bolt(pair.first+.159f*Z,Z,.057f,f.steel);
        }
        k.pop();
    }
    k.rod({0,0,4.745f},{0,0,7.727f},1.923f,f.iron,48);
    k.ellipsoid({0,0,7.462f},{1.941f,1.941f,.932f},f.white,48);
    int skin=cassette(k,2.013f,5.163f,2.013f,7.278f,pi/16-.009f,.124f,.026f);
    for(int i=0;i<16;i++){
        k.push(rz(i*tau/16));
        k.put(skin,{},i%3?f.white:f.ash);
        k.push(face({1.999f,0,6.221f},X));
        if(i%4==0){
            k.plate(Z*.055f,{1.855f,.683f,.154f},.076f,f.bus,.021f);
            k.sign(Z*.13f,1.729f,.573f,"TUG 9",f.amber,f.ink,true,true);
        }else{
            k.plate(Z*.027f,{1.784f,.545f,.083f},.072f,f.rail,.016f);
            k.screws(Z*.069f,1.648f,.406f,.031f);
            if(i%3)handle(k,f,{-.609f,0,.068f},{.609f,0,.068f},Z,.191f,.047f,f.amber);
            else k.vent({0,0,.071f},1.325f,.413f,5,f.ash);
        }
        k.pop();k.pop();
    }
    for(float z:{4.917f,7.512f}){
        k.ring(Z*z,Z,2.107f,1.903f,.394f,f.rail,64);
        k.ring(Z*z,Z,2.128f,2.084f,.224f,f.orange,64);
    }
    k.ring(Z*8.198f,Z,1.157f,.804f,.335f,f.rail,48);
    k.rod(Z*8.298f,Z*8.399f,.876f,f.bus,48);
    k.plate({0,0,8.413f},{1.118f,1.175f,.129f},.179f,f.ash,.039f);
    k.screws({0,0,8.479f},.917f,.973f,.067f);
    k.sign({0,.162f,8.479f},.974f,.476f,"TUG 9",f.amber,f.ink,true,true);
    handle(k,f,{-.348f,-.299f,8.48f},{.348f,-.299f,8.48f},Z,.151f,.045f,f.iron);
    for(int j=0;j<12;j++){
        V v=radial(tau*j/12);
        k.bolt(v*.981f+Z*8.368f,Z,.057f);
        k.beam(v*1.953f+Z*7.65f,v*1.078f+Z*8.266f,.139f,.153f,f.rail);
    }
}

void bell(Kit& k,const Finish& f,bool major){
    k.lathe({},Z,{{.435f,-.759f},{.528f,-.491f},{.481f,-.239f},{.378f,-.081f},
                   {.398f,.125f},{.596f,.561f},{.964f,1.132f},{1.119f,1.349f},
                   {1.163f,1.50f},{1.071f,1.542f},{.994f,1.359f},{.546f,.604f},
                   {.351f,.163f},{.299f,-.127f},{.446f,-.486f},{.346f,-.742f}},f.iron,major?48:18);
    k.ring(-Z*.339f,Z,.661f,.438f,.281f,f.steel,24);
    k.torus(Z*1.485f,Z,1.131f,.047f,f.steel,major?56:18,8);
    k.torus(Z*.127f,Z,.404f,.039f,f.brass,major?32:18,8);
    if(!major)return;
    for(int j=0;j<8;j++){
        float z=.479f+j*.116f;
        k.ring(Z*z,Z,.63f+.076f*j,.493f+.076f*j,.049f,j%2?f.copper:f.rail,40);
    }
    for(int j=0;j<8;j++){
        k.push(rz(j*pi/4));
        k.pipe({{.586f,0,-.437f},{.483f,0,.115f},{.664f,0,.497f},{1.183f,0,1.426f}},.045f,f.rail,10,.149f);
        k.pop();
    }
}

constexpr float starts[]{2046.f,2085.f,2129.f,2178.f,2216.f};
constexpr float rise=6,cutoff=24,decay=9;
constexpr float cant=rad(48);
float impulse(float frame){
    // This exact envelope, including the shutoff ramp, also drives advance().
    float power=0;
    for(float start:starts)
        power+=smoothstep(start,start+rise,frame)-smoothstep(start+cutoff,start+cutoff+decay,frame);
    return power;
}

void tractor(Kit& k,const Finish& f,float side,float power){
    V thrustAxis{side*sinf(cant),0,-cosf(cant)};
    V pivot{side*.89f,0,3.504f};
    // A branch of the feed manifold runs around the transit motor's dome.
    // The heavy brace and its two pivots keep the canted bell in line.
    for(float a:signs){
        V anchor{.938f*side,.526f*a,4.339f};
        k.rod({side*.419f,.491f*a,4.371f},anchor,.127f,f.rail,14);
        k.rod(anchor,pivot+.289f*Y*a,.101f,f.ash,14);
        k.rod(anchor-.121f*Y,anchor+.121f*Y,.153f,f.iron,16);
        k.bolt(anchor+a*.125f*Y,Y*a,.081f,f.steel);
        k.pipe({{side*.991f,.391f*a,4.924f},{side*1.15f,.39f*a,4.817f},
                {side*1.154f,.39f*a,4.128f},{side*.832f,.242f*a,3.594f}},
               .047f,a>0?f.brass:f.copper,12,.12f);
    }
    k.push(face(pivot,thrustAxis));
    k.rod(-Z*.842f,-Z*.24f,.408f,f.rail,32);
    k.rod({0,-.583f,-.262f},{0,.583f,-.262f},.205f,f.iron,20);
    for(float sidePin:signs)k.bolt({0,sidePin*.583f,-.262f},Y*sidePin,.112f,f.steel);
    k.ring(-Z*.538f,Z,.504f,.349f,.168f,f.ash,24);
    k.push(scale(.81f));bell(k,f,true);k.pop();
    k.rod(-Z*.267f,-Z*.138f,.266f,k.glow(V(.043f,.12f,.228f)+power*V(31.81f,48.4f,67.33f)),32);
    k.torus(Z*.24f,Z,.341f,.044f,k.glow(V(.024f)+power*V(4.62f,13.1f,27.4f)),36);
    // Two opposite transverse components cancel. Both narrow exhaust cones
    // diverge past the outer lip of the station without striking the dock.
    V origin=k.world({0,0,.694f}),axis=norm(k.dir(Z));
    k.s.light(origin,V(.014f,.041f,.084f)+V(2.63f,6.35f,12.112f)*power);
    if(power>0){
        // Let the *luminous* cross section shrink as the stream cools.
        // Shorter, hotter layers fade into the long blue tail. The optical
        // depth across each layer approaches zero before its end cap.
        auto stream=[&](float length,float radius,V emission,float noise){
            k.s.beam(origin,origin+axis*length,emission*power,radius,.002f,noise);
        };
        stream(1.34f+2.12f*power,.245f,{9.6f,13.50f,16.0f},.071f);
        stream(1.79f+4.13f*power,.370f,{2.7f,4.850f,7.40f},.088f);
        stream(2.37f+6.84f*power,.543f,{.514f,1.46f,3.45f},.115f);
        stream(3.11f+9.55f*power,.723f,{.064f,.299f,.962f},.157f);
        // The fainter ion glow spreads beyond the hot centre. Two halves
        // share their widest section and the same density at that section.
        V tail=origin+axis*(3.97f+11.32f*power);
        V crest=mix(origin,tail,.392f);
        V haze=V(.018f,.082f,.292f)*power;
        k.s.beam(crest,origin,haze,1.040f,.473f,.206f);
        k.s.beam(crest,tail,haze,1.040f,.002f,.206f);
        k.s.beam(origin,tail,V(.003f,.018f,.061f)*power,.513f,1.879f,.228f);
    }
    k.pop();
}
void engine(Kit& k,const Finish& f,float power,float side){
    k.rod(Z*4.261f,Z*8.416f,.938f,f.rail,36);
    k.ellipsoid(Z*4.37f,{.947f,.947f,.722f},f.ash,36);
    k.rod(Z*3.593f,Z*3.933f,.348f,f.iron,24);
    k.rod(Z*3.511f,Z*3.637f,.214f,f.brass,24);
    for(float z:{4.372f,4.674f,6.073f,7.71f,8.246f}){
        k.ring(Z*z,Z,1.136f,.907f,.182f,f.steel,36);
        k.ring(Z*z,Z,1.142f,1.122f,.086f,f.iron,36);
    }
    int c=cassette(k,1.061f,4.797f,1.061f,5.94f,pi/12-.016f,.156f,.023f);
    for(int i=0;i<12;i++){
        k.push(rz(i*tau/12));
        k.put(c,{},i%5?f.porcelain:f.amber);
        k.box({1.012f,0,6.868f},{.22f,.436f,1.354f},i%3?f.mli:f.rail,.037f);
        k.rod({1.119f,.178f,6.177f},{1.119f,.178f,7.62f},.037f,f.iron,10);
        k.rod({.898f,0,8.126f},{.661f,0,8.64f},.087f,f.ash,12);
        k.pop();
    }
    k.rod(Z*8.125f,Z*8.799f,.624f,f.bus,32);
    k.push(tr(0,0,9.043f));
    bell(k,f,true);
    // Transit bells are cold during a tow. The injector and concentric
    // ablative liner can be seen when looking into the inactive throat.
    k.rod(-Z*.291f,-Z*.223f,.334f,f.bus,32);
    k.torus(Z*.293f,Z,.419f,.032f,f.brass,36,8);
    for(int i=0;i<6;i++)k.ring(radial(i*tau/6)*.176f-.204f*Z,Z,.069f,.043f,.069f,f.steel,12);
    k.ring(-Z*.188f,Z,.097f,.061f,.08f,f.copper,16);
    k.pop();
    tractor(k,f,side,power);
    for(float side:signs){
        k.push(face({0,side*.939f,5.324f},side*Y,Z));
        k.plate({0,0,.218f},{.913f,.926f,.367f},.137f,f.bus,.052f);
        k.plate({0,0,.429f},{.838f,.863f,.19f},.117f,f.ash,.031f);
        k.screws({0,0,.526f},.662f,.681f,.055f);
        for(float x:signs){
            k.push(tr(.201f*x,0,.596f)*ry(rad(16)*x)*scale(.161f));
            bell(k,f,false);
            k.rod(-Z*.222f,-Z*.119f,.342f,f.seal,12);
            k.pop();
        }
        k.pop();
    }
}
} // namespace

void stationTug(Kit& k,int frame){
    Finish f(k);
    grapples(k,f,frame);
    cabin(k,f);
    float power=impulse(float(frame));
    int tank=tankFamily(k,f,true);
    // Dorsal and ventral pods clear the two side windows and keep the tow
    // torque centred on the captured flange.
    k.push(rz(pi*.5f));
    for(float side:signs){
        for(float z:{4.887f,7.569f}){
            k.box({side*2.293f,0,z},{1.33f,.891f,.544f},f.rail,.099f);
            for(float y:signs){
                k.beam({side*1.773f,y*.91f,z},{side*3.086f,y*.612f,z},.206f,.214f,f.ash);
                k.bolt({side*2.137f,.448f*y,z},y*Y,.108f,f.steel);
            }
        }
        k.push(tr(side*3.106f,0,0));engine(k,f,power,side);k.pop();
        k.put(tank,tr(side*1.452f,-1.856f,5.915f)*rz(side*pi*.839f)*scale(.447f));
        k.rod({side*1.211f,-1.546f,4.261f},{side*1.211f,-1.546f,7.871f},.114f,f.rail,12);
        k.cable({{side*1.66f,-1.46f,6.47f},{side*2.119f,-1.288f,6.47f},
            {side*2.46f,-.79f,6.145f},{side*3.11f,-.79f,6.145f}},.061f,f.copper,f.rail,.439f,.167f);
        k.push(face({side*3.91f,.067f,7.064f},side*X));
        k.plate({0,0,.228f},{1.267f,.945f,.441f},.087f,f.rail,.061f);
        k.sign({0,.094f,.452f},1.201f,.497f,"TUG 9",f.white,f.ink,true,true);
        lamp(k,f,{0,-.266f,.449f},.869f,.144f,side>0?f.green:f.red);
        k.pop();
    }
    k.pop();
}
} // namespace lantern

namespace lantern {
namespace {
struct Flight {V eye,target;float roll;};
Flight cameraFlight(float t,bool tow){
    // Short-baseline flyby, with a second much wider arc past the tug's
    // shoulder. The horizon is inertial, so the angle to it changes in shot.
    float d=t-.5f;
    float w=sinf(t*2.13f+.48f),b=sinf(6.19f*t-.62f);
    if(tow){
        return {{20.f*d,1.85f*d+.12f*b,175.f+18.4f*d},{8.28f*d,-.18f*d,0},
                rad(.384f*w-.311f*d)};
    }
    return {{30.63f*d,-4.638f*d+.43f*b,170.f+20.1f*d},
            {16.34f*d+.37f*b,1.43f*d+.32f*w,0},rad(.741f*w-.61f*d)};
}

// Integrate finite, rounded thrust pulses to position the combined mass.
// A smooth acceleration ramp is integrated twice, so no frame history is
// needed and the displacement derivative follows the visible burn timing.
float advance(float frame){
    auto ramp=[](float a,float width){
        if(a<=0.f)return 0.f;
        if(a>=width)return .5f*a*a-.5f*width*a+.15f*width*width;
        float x=a/width;
        return width*width*x*x*x*x*(.25f-.10f*x);
    };
    float sum=0;
    for(float start:starts)
        sum+=ramp(frame-start,rise)-ramp(frame-start-cutoff,decay);
    return (2.f*.000408f*cosf(cant))*sum;
}
} // namespace

void exterior(Scene& s,int frame){
    const bool tow=frame>=2041;
    float duration=tow?209.f:299.f;
    float t=(frame-(tow?2041.f:1.f))/duration;
    Flight q=cameraFlight(t,tow),a=cameraFlight(t-.5f/duration,tow),b=cameraFlight(t+.5f/duration,tow);
    auto& cam=s.cam;
    cam.eye=q.eye;cam.target=q.target;cam.roll=q.roll;
    cam.velocity=b.eye-a.eye;cam.targetVelocity=b.target-a.target;
    cam.fov=tow?59.f:48.f;cam.focus=len(q.eye-q.target);
    cam.aperture=.004f;cam.exposure=tow?1.33f:1.095f;cam.shutter=.54f;
    Orbit orbit;
    orbit.hfov=cam.fov;
    orbit.horizon=tow?.332f:.397f;
    orbit.bank=tow?8.5f:7.75f;
    orbit.stormX=.798f;orbit.stormY=.788f;orbit.stormWidth=.412f;
    orbit.sunX=.858f;
    s.sunDir=placeEarth(s.planet,tow?EarthShot::Sunrise:EarthShot::Day,t,orbit);
    s.sun=(tow?mix(V(4.74f,1.641f,.456f),V(4.94f,3.79f,2.652f),smoothstep(.4f,.94f,t)):
               V(3.945f,3.804f,3.497f))*s.planet.sunVisibility;
    s.ambient=tow?V(.047f,.069f,.123f):V(.036f,.055f,.096f);
    // Broad, cool reflected light from the hemisphere outside the frame.
    s.light({-143.f,-174.f,206.f},tow?V(.326f,.42f,.584f):V(.27f,.357f,.536f),
            {131.f,0,0},{0,107.f,87.f});
    if(tow){
        // As the upper atmosphere lights up, a low band of gold light
        // reflects onto the undersides and runs along the edge of the wheel.
        s.light({181.f,-134.f,24.f},V(1.21f,.653f,.314f)*
                (.085f+.915f*s.planet.sunVisibility),{0,0,137.f},{32.f,45.f,0});
        // A slim, brighter part of that band rakes across the sunward
        // cassette rims, cantilever struts and thermal jackets.
        s.light({198.f,-45.f,9.f},V(4.39f,1.945f,.632f)*s.planet.sunVisibility,
                {0,0,63.f},{6.5f,28.6f,0});
    }
    Kit k(s);
    if(tow){
        T angle=rz(rad(4.15f))*ry(rad(-50.5f))*rx(rad(-1.25f))*rz(rad(163));
        V course=angle.z;
        V start={-5.7f,14.851f,0};
        k.push(tr(start+course*advance(frame))*angle*tr(0,0,54.f),
               course*(advance(frame+.5f)-advance(frame-.5f)));
        stationPlant(k,frame);
        stationTug(k,frame);
        k.pop();
    }else{
        T start=tr(-4.341f,1.984f,0)*ry(rad(58))*rx(rad(-9.25f))*tr(0,0,58.f);
        k.push(start);
        stationPlant(k,frame);
        k.pop();
    }
}
} // namespace lantern
