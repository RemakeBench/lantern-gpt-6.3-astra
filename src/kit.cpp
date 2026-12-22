#include "kit.h"
#include <algorithm>
#include <bit>
#include <cassert>
#include <cmath>
#include <initializer_list>
#include <numeric>
#include <utility>

namespace lantern {
namespace {
constexpr V Z{0,0,1};
constexpr V Y{0,1,0};
constexpr V X{1,0,0};

// Keys point into the current scene's mesh registry. Hash scalar values one at
// a time to avoid padding bytes, pointer values or process-dependent iteration.
inline uint64_t hashStep(uint64_t h,uint32_t word) {
    h^=word;
    h*=0x100000001b3ULL;
    return h^(h>>33);
}
inline uint64_t hfloat(uint64_t h,float v){return hashStep(h,std::bit_cast<uint32_t>(v));}
inline uint64_t hvec(uint64_t h,V p){return hfloat(hfloat(hfloat(h,p.x),p.y),p.z);}
inline uint64_t key(int type,std::initializer_list<float> values) {
    uint64_t h=hashStep(0xcbf29ce484222325ULL,type);
    for(float v:values)h=hfloat(h,v);
    return h;
}
inline uint64_t pathKey(int type,const std::vector<XY>& poly,std::initializer_list<float> values){
    uint64_t h=key(type,values);
    for(auto p:poly) h=hfloat(hfloat(h,p.x),p.y);
    return h;
}
// Quantise *only* shape ratios. A placement always has exact outside dimensions.
// Shared profiles remain reusable as a rod between animated endpoints changes length.
inline float ratio(float x,int bins=256){
    return std::round(x*bins)/bins;
}
inline float bevelRatio(float value,float maximum){
    if(value<=0)return 0;
    int e=0;
    float v=std::frexp(value,&e);
    return std::min(std::ldexp(ratio(v,32),e),maximum);
}
inline V clean(V p,V fallback=Z){return len2(p)>1e-20f?norm(p):fallback;}
inline float autoBevel(float b,float m,float fraction){return std::clamp(b>=0?b:m*fraction,0.f,.49f*m);}
inline XY operator+(XY a,XY b){return {a.x+b.x,a.y+b.y};}
inline XY operator-(XY a,XY b){return {a.x-b.x,a.y-b.y};}
inline XY operator*(XY a,float b){return {a.x*b,a.y*b};}
inline float side(XY a,XY b){return a.x*b.y-a.y*b.x;}
inline float inner(XY a,XY b){return a.x*b.x+a.y*b.y;}
inline XY unit2(XY a){float q=inner(a,a);return q>1.e-25f?a*(1.f/std::sqrt(q)):XY{0,0};}
inline XY cw(XY a){return {a.y,-a.x};}
inline V xyz(XY p,float z=0){return {p.x,p.y,z};}
inline int ringIndex(int i,int n){return i<0?i+n:i>=n?i-n:i;}
}

uint32_t KitRng::next(){
    uint32_t z=(seed+=0x9e3779b9u);
    z=(z^(z>>16))*0x21f0aaadu;
    z=(z^(z>>15))*0x735a2d97u;
    return z^(z>>15);
}
float KitRng::unit(){return (next()>>8)*(1.f/16777216.f);}
T face(V center,V normal,V up){
    T f=alignZ(clean(normal),clean(up,Y)); f.p=center; return f;
}
V bezier(V a,V b,V c,V d,float t){
    float u=1-t;
    return a*(u*u*u)+b*(3*u*u*t)+c*(3*u*t*t)+d*(t*t*t);
}
std::vector<V> cubic(V a,V b,V c,V d,int steps){
    steps=std::max(1,steps);
    std::vector<V> path; path.reserve(steps+1);
    for(int i=0;i<=steps;i++)path.push_back(bezier(a,b,c,d,float(i)/steps));
    return path;
}
std::vector<V> elbow(const std::vector<V>& poly,float radius,int steps){
    if(poly.size()<3||radius<=0)return poly;
    std::vector<V> path; path.push_back(poly.front());
    steps=std::max(2,steps);
    for(size_t i=1;i+1<poly.size();i++){
        V p=poly[i],a=p-poly[i-1],b=poly[i+1]-p;
        float l=std::min(len(a),len(b)); if(l<1e-7f) continue;
        a=norm(a); b=norm(b);
        V axis=cross(a,b); float ca=std::clamp(dot(a,b),-1.f,1.f);
        if(len2(axis)<1e-8f||ca<-.9999f){path.push_back(p);continue;}
        float angle=std::acos(ca);
        float t=std::min(.48f*l,radius*std::tan(angle*.5f));
        axis=norm(axis);
        V c=p-a*t+cross(axis,a)*(t/std::tan(angle*.5f));
        V base=p-a*t-c;
        for(int j=0;j<=steps;j++)path.push_back(c+axisAngle(axis,angle*j/steps).vec(base));
    }
    path.push_back(poly.back()); return path;
}

int Shape::vert(V p,V n,float e,float ao){
    vertices.push_back({p,n,e,ao});return int(vertices.size())-1;
}
void Shape::tri(int a,int b,int c,int m){triangles.push_back({a,b,c,m});}
void Shape::quad(int a,int b,int c,int d,int m){tri(a,b,c,m);tri(a,c,d,m);}
void Shape::addFace(V a,V b,V c,int m,float e,float ao){
    V n=norm(cross(b-a,c-a));
    if(len2(n)<.5f)return;
    int i=vert(a,n,e,ao);vert(b,n,e,ao);vert(c,n,e,ao);tri(i,i+1,i+2,m);
}
void Shape::quad(V a,V b,V c,V d,int m,float e,float ao){
    V n=norm(cross(b-a,d-a));
    int i=vert(a,n,e,ao);vert(b,n,e,ao);vert(c,n,e,ao);vert(d,n,e,ao);quad(i,i+1,i+2,i+3,m);
}
void Shape::append(const Mesh& m,T pose,int overrideMat){
    auto base=int(vertices.size());
    auto inv=inverse(pose);
    bool mirror=dot(pose.x,cross(pose.y,pose.z))<0;
    vertices.reserve(vertices.size()+m.vertices.size());
    triangles.reserve(triangles.size()+m.triangles.size());
    for(const auto& v:m.vertices)vert(pose.point(v.p),norm(inv.transpose(v.n)),v.edge,v.ao);
    for(auto t:m.triangles){
        if(mirror)std::swap(t.a,t.b);
        tri(t.a+base,t.b+base,t.c+base,overrideMat<0?t.mat:overrideMat);
    }
}
void Shape::grid(const std::vector<V>& p,int cols,int rows,int m,bool wu,bool wv,bool invert){
    if(cols<2||rows<2||p.size()<size_t(cols*rows))return;
    int base=int(vertices.size());
    auto idx=[&](int x,int y){return (wu?ringIndex(x,cols):std::clamp(x,0,cols-1))+
                                     (wv?ringIndex(y,rows):std::clamp(y,0,rows-1))*cols;};
    for(int y=0;y<rows;y++)for(int x=0;x<cols;x++){
        V a=p[idx(x+1,y)]-p[idx(x-1,y)],b=p[idx(x,y+1)]-p[idx(x,y-1)];
        vert(p[idx(x,y)],clean(invert?cross(b,a):cross(a,b)));
    }
    for(int y=0;y<rows-!wv;y++)for(int x=0;x<cols-!wu;x++){
        int a=base+idx(x,y),b=base+idx(x+1,y),c=base+idx(x+1,y+1),d=base+idx(x,y+1);
        if(invert)quad(a,d,c,b,m);else quad(a,b,c,d,m);
    }
}

Kit::Kit(Scene& scene):s(scene){shapes.reserve(384);materials.reserve(96);stack.reserve(16);}
void Kit::push(T local,V delta,V angular){
    stack.push_back({xf,vel,spin});
    vel+=xf.vec(delta)+cross(spin,xf.vec(local.p));
    float a=len(angular); if(a>1e-12f)spin+=norm(xf.vec(angular))*a;
    xf=xf*local;
}
void Kit::pop(){
    assert(!stack.empty());
    auto last=stack.back();stack.pop_back();
    xf=last.pose;vel=last.v;spin=last.w;
}
int Kit::mat(Material m){
    uint64_t h=hvec(hvec(key(0,{m.rough,m.metal,m.coat,m.wear,m.scale,m.ior,m.touch,float(m.kind)}),m.base),m.emission);
    if(auto it=materials.find(h);it!=materials.end())return it->second;
    return materials[h]=s.material(m);
}
int Kit::plain(V base,float r){return mat({base,r,0,0,{},PLAIN,0});}
int Kit::paint(V base,float r,float w,float t){return mat({base,r,0,.38f,{},PAINT,w,1,1.46f,t});}
int Kit::metal(V base,float r,float w){return mat({base,r,1,.06f,{},METAL,w});}
int Kit::rubber(V base,float r,float t){return mat({base,r,0,.02f,{},RUBBER,.12f,1,1.46f,t});}
int Kit::fabric(V base,float r,float w){return mat({base,r,0,0,{},FABRIC,w});}
int Kit::glow(V e,V base,int kind){return mat({base,.38f,0,0,e,kind,0});}
int Kit::glass(V b,float ior,float r,int kind){return mat({b,r,0,0,{},kind,0,1,ior});}
int Kit::make(Mesh m){return m.triangles.empty()?-1:s.mesh(std::move(m));}
void Kit::put(int id,T local,int m){
    if(id<0)return;
    T pose=xf*local;
    if(!recording.empty()){recording.back().parts.push_back({id,m,pose});return;}
    s.instance(id,pose,m,vel+cross(spin,xf.vec(local.p)),spin);
}
int Kit::mesh(Mesh data,int m,T local){
    int id=make(std::move(data));put(id,local,m);return id;
}
void Kit::begin(){
    recording.push_back({{xf,vel,spin},{}});
    xf={};vel={};spin={};
}
Kit::Assembly Kit::end(){
    assert(!recording.empty());
    auto r=std::move(recording.back());recording.pop_back();
    xf=r.state.pose;vel=r.state.v;spin=r.state.w;
    return std::move(r.parts);
}
void Kit::stamp(const Assembly& a,T local,int overrideMat){
    for(const auto& p:a)put(p.mesh,local*p.pose,overrideMat<0?p.mat:overrideMat);
}
template<class Build> int Kit::cached(uint64_t h,Build build) {
    auto it=shapes.find(h);
    if(it!=shapes.end())return it->second;
    int id=make(build());
    shapes.emplace(h,id);return id;
}

namespace {
// Six patches of a cube map projected onto the sphere around each corner
// of a reduced box. The flat middle sections and edge fillets share the
// same boundary samples. Normals are precompensated for instance scaling.
Shape roundedBox(V q,int segments){
    Shape m;
    for(int face=0;face<6;face++){
        int w=face/2,u=(w+1)%3,v=(w+2)%3;
        float sign=face%2?-1.f:1.f;
        if(sign<0)std::swap(u,v);
        if(q.x==0){
            V a,b,c;a[w]=sign*.5f;b[u]=.5f;c[v]=.5f;
            m.quad(a-b-c,a+b-c,a+b+c,a-b+c);continue;
        }
        int n=2*(segments+1),start=int(m.vertices.size());
        for(int j=0;j<n;j++)for(int i=0;i<n;i++){
            V oct,d;
            oct[w]=d[w]=sign;
            oct[u]=i<=segments?-1:1; oct[v]=j<=segments?-1:1;
            d[u]=float(i-segments-(i>segments))/segments;
            d[v]=float(j-segments-(j>segments))/segments;
            d=norm(d);
            V p=oct*(V(.5f)-q)+q*d;
            m.vert(p,norm(d/q),clamp01((1-std::abs(d[w]))*6.f));
            if(i&&j){
                int a=start+(j-1)*n+i-1;
                m.quad(a,a+1,a+n+1,a+n);
            }
        }
    }
    return m;
}
struct ProfilePoint {XY p,n;};
using Profile=std::vector<ProfilePoint>;
// A rounded rectangle with a straight length along every side. Each quarter
// circle includes the endpoints so a tangent straight follows the curved join.
Profile roundRect(float w,float h,float r,int n){
    Profile p; p.reserve(4*(n+1));
    for(int i=0;i<4;i++){
        V base{(i==0||i==3?1.f:-1.f)*(.5f*w-r),(i<2?1.f:-1.f)*(.5f*h-r),0};
        for(int j=0;j<=n;j++){
            float a=(i+float(j)/n)*pi*.5f;
            XY normal{std::cos(a),std::sin(a)};
            p.push_back({{base.x+normal.x*r,base.y+normal.y*r},normal});
        }
    }
    return p;
}
// A profiled sweep through four side rings and a pre-inset rim. Keep the
// planar interior free of residual edge wear, including the aperture reveal.
Shape rimmedPanel(float w,float h,float d,float c,float border,float b,int n){
    bool frame=border>0;
    Profile outer=roundRect(w,h,c,n),innerPart;
    if(frame){
        float r2=std::clamp(c-border,.004f*std::min(w-2*border,h-2*border),.499f*std::min(w-2*border,h-2*border));
        innerPart=roundRect(w-2*border,h-2*border,r2,n);
    }
    Shape result;
    int count=int(outer.size());
    auto makeRow=[&](const Profile& profile,int facing,float offset,float z,float radialN,float zN,float wear,float ao){
        int base=int(result.vertices.size());
        for(auto v:profile){
            V p=xyz(v.p-v.n*(facing*offset),z);
            V norm=xyz(v.n*(radialN*facing),zN);
            result.vert(p,norm,wear,ao);
        }
        return base;
    };
    auto between=[&](int a,int b,bool reverse){
        for(int i=0;i<count;i++){
            int j=(i+1)%count;
            if(reverse)result.quad(a+i,b+i,b+j,a+j);
            else result.quad(a+i,a+j,b+j,b+i);
        }
    };
    auto sides=[&](const Profile& p,int sign)->std::array<int,2>{
        float ao=sign>0?1:.81f;
        int a=makeRow(p,sign,0,-d*.5f+b,1,0,0,ao);
        int z=makeRow(p,sign,0,d*.5f-b,1,0,0,ao);
        between(a,z,sign<0);
        std::array<int,2> ends;
        for(int i=0;i<2;i++){
            int s=i?1:-1;
            int base=i?z:a;
            if(b>0){
                // Circular fillet. Normals remain continuous on both tangencies.
                int mid=makeRow(p,sign,b*.292893f,s*(d*.5f-b*.292893f),.70710678f,s*.70710678f,1,ao);
                between(base,mid,s*sign<0);
                base=mid;
            }
            ends[i]=makeRow(p,sign,b,s*d*.5f,0,s,0,1);
            if(b>0)between(base,ends[i],s*sign<0);
        }
        return ends;
    };
    auto out=sides(outer,1);
    if(frame){
        auto in=sides(innerPart,-1);
        between(out[0],in[0],true);
        between(out[1],in[1],false);
    } else {
        for(int i=0;i<2;i++){
            float s=i?1:-1;
            auto center=result.vert(Z*(d*.5f*s),Z*s);
            for(int j=0;j<count;j++){
                int a=out[i]+j,b=out[i]+(j+1)%count;
                if(i)result.tri(a,b,center);else result.tri(a,center,b);
            }
        }
    }
    return result;
}

std::vector<XY> preparePolygon(const std::vector<XY>& src){
    std::vector<XY> p;
    for(auto q:src) if(p.empty()||inner(p.back()-q,p.back()-q)>1e-16f)p.push_back(q);
    if(p.size()>1&&inner(p.back()-p[0],p.back()-p[0])<1e-16f)p.pop_back();
    float area=0;
    for(size_t i=0;i<p.size();i++)area+=side(p[i],p[(i+1)%p.size()]);
    if(area<0)std::reverse(p.begin(),p.end());
    return p;
}
std::vector<Tri> ears(const std::vector<XY>& points){
    std::vector<int> index(points.size());
    std::iota(index.begin(),index.end(),0);
    std::vector<Tri> faces;
    while(index.size()>=3){
        int n=int(index.size());
        int i=0;
        for(;i<n;i++){
            int a=index[(i+n-1)%n],b=index[i],c=index[(i+1)%n];
            XY p=points[a],q=points[b],r=points[c];
            if(side(q-p,r-q)<=1e-17f)continue;
            bool occluded=false;
            for(int j:index){
                if(j==a||j==b||j==c)continue;
                XY test=points[j];
                if(side(q-p,test-p)>=0&&side(r-q,test-q)>=0&&side(p-r,test-r)>=0){
                    occluded=true;break;
                }
            }
            if(!occluded){faces.push_back({a,b,c});break;}
        }
        if(i>=n)break;
        index.erase(index.begin()+i);
    }
    return faces;
}
Shape polygonBody(const std::vector<XY>& src,float d,float bevel){
    auto poly=preparePolygon(src);
    int n=int(poly.size());
    Shape m;
    if(n<3)return m;
    float b=std::clamp(bevel,0.f,.475f*d);
    std::vector<XY> inset=poly,normals(n);
    for(int i=0;i<n;i++){
        XY a=poly[i],q=poly[(i+1)%n]-a;
        normals[i]=unit2(cw(q));
        b=std::min(b,.28f*std::sqrt(inner(q,q)));
    }
    for(int i=0;i<n;i++){
        XY a=normals[(i+n-1)%n],c=normals[i];
        XY miter=(a+c)*(1.f/std::max(.18f,1+inner(a,c)));
        inset[i]=poly[i]-miter*b;
    }
    float z=d*.5f;
    for(int i=0;i<n;i++){
        int j=(i+1)%n;
        V a=xyz(poly[i],b-z),q=xyz(poly[j],b-z);
        V c=xyz(poly[i],z-b),r=xyz(poly[j],z-b);
        m.quad(a,q,r,c);
        if(b>0){
            m.quad(c,r,xyz(inset[j],z),xyz(inset[i],z),-1,1);
            m.quad(q,a,xyz(inset[i],-z),xyz(inset[j],-z),-1,1);
        }
    }
    for(auto t:ears(inset)){
        m.addFace(xyz(inset[t.a],z),xyz(inset[t.b],z),xyz(inset[t.c],z));
        m.addFace(xyz(inset[t.c],-z),xyz(inset[t.b],-z),xyz(inset[t.a],-z));
    }
    return m;
}
}
void Kit::box(V p,V size,int m,float b,int n){
    size=vabs(size);
    float dim=minc(size); if(dim<1e-8f)return;
    b=autoBevel(b,dim,.09f);
    V q;
    for(int i=0;i<3;i++)q[i]=bevelRatio(b/size[i],.49f);
    n=b==0?1:std::clamp(n,1,12);
    int id=cached(key(1,{q.x,q.y,q.z,float(n)}),[=]{return roundedBox(q,n);});
    put(id,tr(p)*scale(size),m);
}
void Kit::plate(V p,V size,float corner,int m,float b,int n){
    size=vabs(size); if(minc(size)<1e-8f)return;
    if(corner<=1e-7f){box(p,size,m,b);return;}
    float c=std::min(corner,.4995f*std::min(size.x,size.y));
    b=std::min(c*.94f,autoBevel(b,minc(size),.12f));
    n=std::clamp(n,1,64);
    int id=cached(key(2,{size.x,size.y,size.z,c,b,float(n)}),
                  [=]{return rimmedPanel(size.x,size.y,size.z,c,0,b,n);});
    put(id,tr(p),m);
}
void Kit::frame(V p,V size,float corner,float border,int m,float b,int n){
    size=vabs(size); float minor=std::min(size.x,size.y);
    if(border<=0||minc(size)<1e-8f)return;
    if(border*2>=minor){plate(p,size,corner,m,b,n);return;}
    b=autoBevel(b,std::min(border,size.z),.12f);
    float c=std::clamp(corner,std::max(1e-5f*minor,b*1.05f),.4995f*minor);
    n=std::clamp(n,1,64);
    int id=cached(key(3,{size.x,size.y,size.z,c,border,b,float(n)}),
                  [=]{return rimmedPanel(size.x,size.y,size.z,c,border,b,n);});
    put(id,tr(p),m);
}
void Kit::beam(V a,V b,float w,float h,int m,float bevel,V up){
    float l=len(b-a);if(l<1e-8f)return;
    push(face((a+b)*.5f,b-a,up));box({},{w,h,l},m,bevel);pop();
}
void Kit::extrude(V center,const std::vector<XY>& poly,float d,int m,float b){
    if(poly.size()<3||d<1e-8f)return;
    int id=cached(pathKey(4,poly,{d,b}),[&]{return polygonBody(poly,d,b);});
    put(id,tr(center),m);
}

namespace {
// Revolve an R,Z profile. A true pole emits one triangle per sector. At
// sharp profile breaks use split normals. Small radial counts give machined
// polygonal sides, e.g. on a six-sided socket head.
Shape spun(const std::vector<XY>& rz,int sides,bool closed,bool fillets=false){
    Shape result;
    int count=int(rz.size());
    if(count<2)return result;
    struct Band {float x,z;};
    std::vector<Band> normal;
    int steps=count-!closed;
    for(int j=0;j<steps;j++){
        XY d=unit2(cw(rz[(j+1)%count]-rz[j]));
        normal.push_back({d.x,d.y});
    }
    std::vector<V> circle;
    for(int i=0;i<sides;i++){
        float a=i*tau/sides;
        circle.push_back({std::cos(a),std::sin(a),0});
    }
    bool hard=sides<=8;
    for(int j=0;j<steps;j++){
        XY a=rz[j],b=rz[(j+1)%count];
        if((a.x<=0&&b.x<=0)||inner(b-a,b-a)<1.e-20f)continue;
        Band nn=normal[j];
        auto joint=[&](int other){
            if(fillets||(!closed&&(other<0||other>=steps)))return nn;
            Band n=normal[ringIndex(other,steps)];
            if(n.x*nn.x+n.z*nn.z<.88f)return nn;
            XY sum=unit2({n.x+nn.x,n.z+nn.z});
            return Band{sum.x,sum.y};
        };
        Band na=joint(j-1),nb=joint(j+1);
        float edge=fillets&&std::abs(b.x-a.x)>0&&std::abs(b.y-a.y)>0
                    &&std::abs(b.y-a.y)<.24f?1.f:0.f;
        float ao=nn.x<-.25f?.82f:1.f;
        int start=int(result.vertices.size());
        for(int i=0;i<sides;i++){
            V u=circle[i],v=circle[(i+1)%sides];
            if(hard){
                V mid=norm(u+v);
                V nh=norm(mid*nn.x+Z*(nn.z*dot(u,mid)));
                int k=result.vert(u*a.x+Z*a.y,nh,edge,ao);
                result.vert(v*a.x+Z*a.y,nh,edge,ao);
                result.vert(v*b.x+Z*b.y,nh,edge,ao);
                result.vert(u*b.x+Z*b.y,nh,edge,ao);
                if(a.x>0)result.tri(k,k+1,k+2);
                if(b.x>0)result.tri(k,k+2,k+3);
            } else {
                result.vert(u*a.x+Z*a.y,u*na.x+Z*na.z,edge,ao);
                result.vert(u*b.x+Z*b.y,u*nb.x+Z*nb.z,edge,ao);
            }
        }
        if(!hard)for(int i=0;i<sides;i++){
            int u=start+2*i,v=start+2*((i+1)%sides);
            if(a.x>0)result.tri(u,v,v+1);
            if(b.x>0)result.tri(u,v+1,u+1);
        }
    }
    return result;
}

Shape ballShape(int n){
    Shape m;
    int rows=std::max(4,(n+1)/2);
    int low=m.vert(-Z,-Z),high=m.vert(Z,Z);
    for(int j=1;j<rows;j++){
        float a=pi*(float(j)/rows-.5f);
        float z=std::sin(a),r=std::cos(a);
        int s=int(m.vertices.size());
        for(int i=0;i<n;i++){
            float b=tau*i/n;
            V p{r*std::cos(b),r*std::sin(b),z};m.vert(p,p);
        }
        for(int i=0;i<n;i++){
            int u=s+i,v=s+(i+1)%n;
            if(j==1)m.tri(low,v,u);
            else m.quad(u-n,v-n,v,u);
            if(j==rows-1)m.tri(high,u,v);
        }
    }
    return m;
}
void capRing(Shape& m,const std::vector<V>& p,int first,int n,V center,V normal,bool reverse){
    int c=m.vert(center,normal);
    for(int i=0;i<n;i++)m.vert(p[first+i],normal,.45f);
    for(int i=0;i<n;i++){
        int a=c+1+i,b=c+1+(i+1)%n;
        if(reverse)m.tri(c,b,a);else m.tri(c,a,b);
    }
}
Shape arcBody(float tube,float sweep,int n,int sides,bool full){
    Shape m;
    int rows=n+!full;
    // Arc parameter is the U coordinate. At theta=0, U runs +Y and
    // V runs +Z, so U cross V points out along +X.
    std::vector<V> p;
    p.reserve(rows*sides);
    for(int j=0;j<sides;j++){
        float a=tau*j/sides;
        float r=1+tube*std::cos(a),z=tube*std::sin(a);
        for(int i=0;i<rows;i++){
            float b=i*sweep/n;V d{std::cos(b),std::sin(b),0};
            V pos=d*r+Z*z;
            m.vert(pos,d*std::cos(a)+Z*std::sin(a));
            p.push_back(pos);
        }
    }
    for(int j=0;j<sides;j++)for(int i=0;i<n;i++){
        int a=rows*j,b=rows*((j+1)%sides),next=(i+1)%rows;
        m.quad(a+i,a+next,b+next,b+i);
    }
    if(!full){
        std::vector<V> first,last;
        for(int j=0;j<sides;j++){first.push_back(p[j*rows]);last.push_back(p[(j+1)*rows-1]);}
        V finalDir{std::cos(sweep),std::sin(sweep),0};
        capRing(m,first,0,sides,X,-Y,false);
        capRing(m,last,0,sides,finalDir,cross(Z,finalDir),true);
    }
    return m;
}
Shape loftBody(const std::vector<Section>& section,int sides,V up,bool caps){
    Shape m;
    int count=int(section.size());
    if(count<2)return m;
    std::vector<V> points;
    points.reserve(count*sides);
    V lastDir{},tangent{},x{},y{};
    V firstDir=clean(section[1].p-section[0].p);
    for(int i=0;i<count;i++){
        V u=i?norm(section[i].p-section[i-1].p):V{};
        V v=i+1<count?norm(section[i+1].p-section[i].p):V{};
        tangent=clean(u+v,clean(u,firstDir));
        if(!i){T f=face({},tangent,up);x=f.x;y=f.y;}
        else {
            // Parallel transport avoids the corkscrew at a vertical span.
            V axis=cross(lastDir,tangent);
            float proj=dot(lastDir,tangent);
            if(proj>-.99999f)x+=cross(axis,x)+cross(axis,cross(axis,x))/(1+proj);
            y=clean(cross(tangent,x),y);
            x=clean(cross(y,tangent),x);
        }
        lastDir=tangent;
        for(int j=0;j<sides;j++){
            float theta=j*tau/sides;
            points.push_back(section[i].p+x*(section[i].rx*std::cos(theta))+y*(section[i].ry*std::sin(theta)));
        }
    }
    m.grid(points,sides,count,-1,true,false);
    for(int i=0;i<count;i++)for(int j=0;j<sides;j++){
        auto& v=m.vertices[i*sides+j];
        v.edge=section[i].edge;v.ao=section[i].ao;
    }
    if(caps){
        capRing(m,points,0,sides,section.front().p,-firstDir,true);
        capRing(m,points,(count-1)*sides,sides,section.back().p,tangent,false);
    }
    return m;
}
}
void Kit::rod(V a,V b,float r,int m,int n,float bevel){cone(a,b,r,r,m,n,bevel);}
void Kit::cone(V a,V b,float ra,float rb,int m,int n,float bevel){
    ra=std::abs(ra);rb=std::abs(rb);
    float r=std::max(ra,rb),l=len(b-a);
    if(r<1e-8f||l<1e-8f)return;
    n=std::clamp(n,3,512);
    float a0=ratio(ra/r,1024),a1=ratio(rb/r,1024);
    float edge=autoBevel(bevel,std::min(l,r),.067f);
    float qr=bevelRatio(edge/r,.49f),qz=bevelRatio(edge/l,.49f);
    int id=cached(key(5,{a0,a1,qr,qz,float(n)}),[=]{
        std::vector<XY> p;
        if(a0>0){
            p.push_back({0,-.5f});
            if(qr>0)p.push_back({std::max(0.f,a0-std::min(qr,a0*.7f)),-.5f});
        }
        p.push_back({a0,-.5f+(a0>0?qz:0)});
        p.push_back({a1,.5f-(a1>0?qz:0)});
        if(a1>0){
            if(qr>0)p.push_back({std::max(0.f,a1-std::min(qr,a1*.7f)),.5f});
            p.push_back({0,.5f});
        }
        return spun(p,n,false,true);
    });
    put(id,face((a+b)*.5f,b-a)*scale(r,r,l),m);
}
void Kit::ring(V p,V axis,float outer,float inner,float d,int m,int n,float bevel){
    if(outer<1e-8f||d<1e-8f||inner>=outer)return;
    if(inner<=0){V z=clean(axis)*(.5f*d);rod(p-z,p+z,outer,m,n,bevel);return;}
    n=std::clamp(n,3,1024);
    float ri=std::clamp(ratio(inner/outer,4096),.0001f,.9999f);
    float edge=autoBevel(bevel,std::min(d,outer-inner),.105f);
    float qr=bevelRatio(edge/outer,(1-ri)*.48f),qz=bevelRatio(edge/d,.48f);
    int id=cached(key(6,{ri,qr,qz,float(n)}),[=]{
        return spun({{ri+qr,-.5f},{1-qr,-.5f},{1,-.5f+qz},{1,.5f-qz},
                     {1-qr,.5f},{ri+qr,.5f},{ri,.5f-qz},{ri,-.5f+qz}},n,true,true);
    });
    put(id,face(p,axis)*scale(outer,outer,d),m);
}
void Kit::torus(V p,V axis,float major,float minor,int m,int n,int sides){
    arc(p,axis,major,minor,0,tau,m,n,sides);
}
void Kit::arc(V p,V axis,float major,float minor,float a0,float a1,int m,int n,int sides){
    if(major<1e-8f||minor<1e-8f||std::abs(a1-a0)<1e-7f)return;
    if(a1<a0)std::swap(a0,a1);
    n=std::clamp(n,3,1024);sides=std::clamp(sides,3,128);
    bool full=a1-a0>tau-1.e-5f;
    float sweep=full?tau:a1-a0;
    float tube=bevelRatio(minor/major,.999f);
    int id=cached(key(7,{tube,sweep,float(n),float(sides)}),[=]{return arcBody(tube,sweep,n,sides,full);});
    put(id,face(p,axis)*rz(a0)*scale(major),m);
}
void Kit::sphere(V p,float r,int m,int n){ellipsoid(p,V(r),m,n);}
void Kit::ellipsoid(V p,V radii,int m,int n){
    radii=vabs(radii);if(minc(radii)<1e-8f)return;
    n=std::clamp(n,5,256);
    int id=cached(key(8,{float(n)}),[=]{return ballShape(n);});
    put(id,tr(p)*scale(radii),m);
}
void Kit::lathe(V p,V axis,const std::vector<XY>& rz,int m,int n,bool closed){
    if(rz.size()<2)return;
    n=std::clamp(n,3,1024);
    int id=cached(pathKey(9,rz,{float(n),float(closed)}),[&]{return spun(rz,n,closed);});
    put(id,face(p,axis),m);
}
void Kit::loft(const std::vector<Section>& section,int m,int sides,V up,bool caps){
    if(section.size()<2)return;
    sides=std::clamp(sides,3,256);
    V base=section.front().p;
    std::vector<Section> part;
    uint64_t h=hvec(key(10,{float(sides),float(caps)}),up);
    for(auto v:section){
        v.p-=base;
        if(!part.empty()&&len2(v.p-part.back().p)<1.e-15f)continue;
        v.rx=std::max(v.rx,1.e-7f);v.ry=std::max(v.ry,1.e-7f);
        part.push_back(v);
        h=hvec(h,v.p);
        h=hfloat(hfloat(hfloat(hfloat(h,v.rx),v.ry),v.edge),v.ao);
    }
    if(part.size()<2)return;
    int id=cached(h,[&]{return loftBody(part,sides,up,caps);});
    put(id,tr(base),m);
}
void Kit::pipe(const std::vector<V>& path,float radius,int m,int sides,float bend){
    if(path.size()<2||radius<=0)return;
    if(path.size()==2){rod(path[0],path[1],radius,m,sides);return;}
    std::vector<Section> sections;
    for(auto p:elbow(path,bend))sections.push_back({p,radius,radius});
    loft(sections,m,sides,Y,true);
}
void Kit::hose(V a,V b,V c,V d,float r,int m,int steps,int sides){
    pipe(cubic(a,b,c,d,steps),r,m,sides);
}

void Kit::bolt(V base,V normal,float r,int steel,int recess,int sides){
    if(r<1.e-8f)return;
    if(steel<0)steel=metal({.32f,.34f,.345f},.37f);
    if(recess<0)recess=rubber({.009f,.011f,.014f},.77f);
    sides=std::clamp(sides,3,32);
    // All four surfaces are one instanced part. The dark portion sits well
    // below the head, so an oblique ray sees the real inner socket wall.
    int id=cached(key(11,{float(steel),float(recess),float(sides)}),[=]{
        Shape bolt;
        auto stack=[&](std::vector<XY> profile,int facets,int material,bool closed=true){
            bolt.append(spun(profile,facets,closed,true),{},material);
        };
        stack({{.37f,-.032f},{1.055f,-.032f},{1.115f,.02f},{1.115f,.114f},
               {1.06f,.162f},{.37f,.162f}},20,steel);
        stack({{.37f,.143f},{.91f,.143f},{.992f,.204f},{.992f,.498f},
               {.877f,.594f},{.421f,.594f},{.368f,.545f},{.368f,.214f}},sides,steel);
        stack({{0,.013f},{.39f,.013f},{.39f,.221f},{0,.221f}},sides,recess,false);
        return bolt;
    });
    put(id,face(base,normal)*scale(r));
}
void Kit::screws(V base,float w,float h,float r,int steel,int recess){
    for(int i:{-1,1})for(int j:{-1,1})bolt(base+V{i*w*.5f,j*h*.5f,0},Z,r,steel,recess);
}
void Kit::vent(V base,float w,float h,int rows,int rim,int dark){
    if(w<=0||h<=0||rows<=0)return;
    if(dark<0)dark=rubber({.008f,.011f,.015f},.77f);
    float border=std::min(w,h)*.094f;
    float insideH=h-2*border,insideW=w-2*border,pitch=insideH/rows;
    float depth=std::max(.6f*border,pitch*.89f);
    float corner=border*1.23f;
    push(tr(base));
    plate(Z*(depth*.082f),{w,h,depth*.17f},corner,dark);
    frame(Z*(depth*.565f),{w*.993f,h*.993f,depth*.9f},corner,border,rim);
    for(int i=0;i<rows;i++){
        V center{0,-insideH*.5f+pitch*(i+.5f),depth*.55f};
        push(tr(center)*rx(.825f));
        box({}, {insideW+.18f*border,pitch*.835f,pitch*.165f},rim,pitch*.055f,1);
        // Folded leading edge, returning over the duct to hide the cut end.
        box({0,.368f*pitch,.065f*pitch},{insideW,pitch*.115f,pitch*.105f},rim,.027f*pitch,1);
        pop();
    }
    if(w>h*2.6f){
        box({0,0,.47f*depth},{border*.23f,insideH,depth*.64f},dark);
    }
    screws(Z*(depth*1.013f),w-border*1.26f,h-border*1.26f,border*.213f);
    pop();
}
void Kit::cable(const std::vector<V>& path,float r,int jacket,int clampMat,float spacing,float bend){
    auto p=elbow(path,bend);
    if(p.size()<2||r<=0)return;
    if(clampMat<0)clampMat=metal({.21f,.223f,.244f},.43f);
    pipe(p,r,jacket,12);
    auto ferrule=[&](V a,V b){
        V dir=clean(b-a);
        float l=std::min(4.5f*r,.42f*len(b-a));
        if(l<1e-7f)return;
        cone(a,a+dir*(l*.72f),r*1.47f,r*1.28f,clampMat,16);
        ring(a+dir*(l*.708f),dir,r*1.41f,r*.96f,.25f*r,clampMat,16);
        for(int i=0;i<3;i++)ring(a+dir*(l*(.786f+.081f*i)),dir,r*(1.19f-.03f*i),r*.97f,.178f*r,jacket,12);
    };
    ferrule(p[0],p[1]);ferrule(p.back(),p[p.size()-2]);
    if(spacing<=0)return;
    float count=0,next=spacing*.75f;
    for(size_t i=1;i<p.size();i++){
        V a=p[i-1],d=p[i]-a;float l=len(d);
        if(l<=1.e-8f)continue;
        while(next<count+l){
            V q=a+d*((next-count)/l);
            push(face(q,d));
            ring({},Z,r*1.134f,.986f*r,r*1.2f,clampMat,16,.04f*r);
            box({0,-1.135f*r,0},{r*.86f,r*.375f,r*1.33f},clampMat);
            box({0,-1.335f*r,0},{r*.48f,r*.09f,r*.91f},jacket,.018f*r);
            pop();
            next+=spacing;
        }
        count+=l;
    }
}
void Kit::hazard(V base,float w,float h,int yellow,int dark,float pitch){
    if(w<=0||h<=0)return;
    if(pitch<=0)pitch=h*1.72f;
    if(dark<0)dark=paint({.017f,.018f,.016f},.51f,.35f);
    float d=std::min(w,h)*.025f;
    push(tr(base));
    box(Z*(.5f*d),{w,h,d},dark,.13f*d,1);
    auto clip=[](const std::vector<XY>& poly,float boundary,bool lower){
        std::vector<XY> q;
        if(poly.empty())return q;
        XY prev=poly.back();
        for(XY cur:poly){
            bool inPrev=lower?prev.x>=boundary:prev.x<=boundary;
            bool inCur=lower?cur.x>=boundary:cur.x<=boundary;
            if(inPrev!=inCur)q.push_back({boundary,mix(prev.y,cur.y,(boundary-prev.x)/(cur.x-prev.x))});
            if(inCur)q.push_back(cur);
            prev=cur;
        }
        return q;
    };
    float l=-w*.5f,r=w*.5f;
    int n=std::min(8192,int((w+h)/(2*pitch))+2);
    for(int i=-n;i<=n;i++){
        float x=i*pitch;
        std::vector<XY> p={{0,-h*.5f},{.52f*pitch,-h*.5f},{.52f*pitch+.79f*h,h*.5f},{.79f*h,h*.5f}};
        p=clip(clip(p,l-x,true),r-x,false);
        if(p.size()>=3)extrude({x,0,d*1.18f},p,.42f*d,yellow,d*.064f);
    }
    pop();
}
void Kit::sign(V base,float w,float h,std::string_view label,int panel,int ink,bool fasteners,bool stencil){
    if(w<=0||h<=0)return;
    float minor=std::min(w,h);
    float d=.062f*minor;
    push(tr(base));
    plate(Z*(d*.49f),{w,h,d},minor*.072f,panel,d*.14f);
    if(fasteners)screws(Z*(d*.992f),w-minor*.202f,h-minor*.202f,minor*.043f);
    float stroke=.122f,tracking=.185f;
    float usable=fasteners?std::max(w*.61f,w-.464f*minor):w*.91f;
    float cap=std::min(h*.62f,usable/std::max(.01f,textWidth(label,1,tracking,stroke)));
    text(Z*(d*.998f),label,cap,ink,tracking,stroke,1,0,.023f,stencil);
    pop();
}
#include "kit_font.inl"
} // namespace lantern
