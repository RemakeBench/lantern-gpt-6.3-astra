// Geometry-only smoke tests. No rays, rasterization, assets or external libraries.
#include "kit.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <tuple>

using namespace lantern;
namespace {
int problems=0;
bool finite(V v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
bool near(float a,float b,float e=1.e-5f){return std::abs(a-b)<e;}
bool near(V a,V b,float e=1.e-5f){return len(a-b)<e;}
using Point=std::tuple<int,int,int>;
Point weld(V p){return {int(std::round(p.x*100000)),int(std::round(p.y*100000)),int(std::round(p.z*100000))};}
using Edge=std::pair<Point,Point>;
void inspect(const char* name,const Mesh& mesh,bool topology=true){
    std::map<Edge,int> balance;
    size_t badVertex=0,emptyFace=0,inward=0,open=0;
    double volume=0;
    for(auto v:mesh.vertices){
        if(!finite(v.p)||!finite(v.n)||!near(len(v.n),1,2.e-4f)||
           v.ao<0||v.ao>1||v.edge<0||v.edge>1)badVertex++;
    }
    for(auto f:mesh.triangles){
        auto a=mesh.vertices.at(f.a),b=mesh.vertices.at(f.b),c=mesh.vertices.at(f.c);
        V d=cross(b.p-a.p,c.p-a.p);
        if(!(len2(d)>0))emptyFace++;
        if(dot(d,a.n+b.n+c.n)<-.00001f*len(d))inward++;
        volume+=double(dot(a.p,cross(b.p,c.p)))/6;
        if(topology){
            Point p=weld(a.p),q=weld(b.p),r=weld(c.p);
            for(auto e:{Edge{p,q},Edge{q,r},Edge{r,p}}){
                if(e.first==e.second)continue;
                if(e.first<e.second)balance[e]++;
                else balance[{e.second,e.first}]--;
            }
        }
    }
    for(auto& [k,count]:balance)if(count)open++;
    if(badVertex||emptyFace||inward||open||mesh.triangles.empty()||volume<=0){
        ++problems;
        std::printf("FAIL %-19s (%zu verts %zu faces) invalid=%zu collapsed=%zu inverted=%zu unmatched=%zu volume=%.9g\n",name,
            mesh.vertices.size(),mesh.triangles.size(),badVertex,emptyFace,inward,open,volume);
    }
}
void textMetric(const std::string& str,float stroke,bool stencil){
    Scene s; Kit k(s);
    k.text({},str,1,k.plain(.6f),.2f,stroke,1,0,.025f,stencil);
    auto strokes=lettering(str,1,.2f,stroke,1,0,stencil);
    assert(!strokes.empty());
    float width=textWidth(str,1,.2f,stroke);
    for(auto e:strokes){
        assert(e.x0-e.r>=-.5f*width-.001f);
        assert(e.x0+e.r<=.5f*width+.001f);
        assert(e.x1-e.r>=-.5f*width-.001f);
        assert(e.x1+e.r<=.5f*width+.001f);
    }
    for(auto& mesh:s.meshes)inspect(str.c_str(),mesh,false);
    for(auto& i:s.instances){
        for(auto v:s.meshes[i.mesh].vertices){
            auto p=i.transform.point(v.p);
            assert(finite(p));
            assert(p.z>=0&&p.z<=.02501f);
        }
    }
}
}
int main(){
    Scene s;Kit k(s);
    int metal=k.metal({.4f,.4f,.45f});
    assert(k.metal({.4f,.4f,.45f})==metal);
    int paint=k.paint({.8f,.4f,.05f});
    assert(metal!=paint);
    auto last=[&](const char* name){inspect(name,s.meshes.at(s.instances.back().mesh));};
    k.box({},{.45f,.23f,.008f},paint);last("box");
    k.box({},{.4f,.3f,.2f},paint,0);last("flat box");
    k.box({},{.01f,.01f,.01f},paint,.0049f,4);last("rounded cube");
    k.plate({},{.45f,.23f,.008f},.017f,paint);last("plate");
    k.frame({},{1.2f,1.8f,.19f},.18f,.16f,metal);last("frame");
    k.frame({},{.4f,1.8f,.04f},.03f,.09f,metal);last("square reveal");
    k.beam({1,2,1},{1,3,1},.04f,.02f,metal);last("upright");
    k.rod({1,2,1},{1,3,1},.2f,metal);last("rod");
    k.rod({1,2,1},{1,3,1},.2f,metal,6,0);last("hex shaft");
    k.cone({1,2,1},{1,3,1},0,.25f,metal);last("cone");
    k.cone({1,2,1},{1,3,1},.15f,.25f,metal);last("taper");
    k.ring({},{0,1,0},1,.85f,.1f,metal);last("ring");
    k.torus({},{0,1,0},1,.04f,metal);last("torus");
    k.arc({},{0,0,1},1,.02f,.4f,2.9f,metal);last("arc");
    k.ellipsoid({},{.2f,.6f,.42f},paint);last("globe");
    k.extrude({},{{0,1},{-.35f,.25f},{-1,0},{0,-1},{1,0},{.35f,.25f}},.05f,metal,.008f);last("stamped return");
    k.lathe({},{0,0,1},{{0,-.4f},{.3f,-.4f},{.39f,-.35f},{.4f,.4f},{.37f,.47f},{0,.47f}},paint);last("lathed part");
    k.pipe({{-1,0,0},{0,0,0},{0,1,0},{0,1,1}},.04f,metal,12,.2f);last("elbow");
    k.hose({1,1,0},{0,0,0},{0,.8f,0},{1,.8f,2},.018f,paint);last("hose");
    k.loft({{{1,0,0},.018f,.021f},{{1,.1f,0},.014f,.022f},{{1.01f,.23f,0},.02f,.023f}},paint);last("loft");
    k.bolt({},{0,0,1},.006f,metal);last("hex bolt");
    k.screws({},.23f,.18f,.005f);
    k.vent({},.28f,.12f,6,metal);
    k.hazard({},.64f,.09f,paint);
    k.cable({{0,0,0},{.2f,.3f,0},{.6f,.28f,0},{.75f,.44f,.08f}},.01f,metal);
    k.sign({},.45f,.065f,"DOCK A",paint,metal);
    auto unit=face({1,2,3},{0,0,1});
    assert(near(unit.x,{1,0,0})&&near(unit.y,{0,1,0}));
    auto size=s.instances.size();
    k.begin(); k.box({1,0,0},.012f,metal);k.bolt({1,0,.006f},{0,0,1},.004f);
    auto part=k.end();
    assert(s.instances.size()==size&&part.size()==2);
    k.push(tr(5,0,0),{.3f,0,0},{0,0,.1f});
    k.stamp(part,tr(0,2,0));k.pop();
    auto instance=s.instances.at(size);
    assert(near(instance.transform.p,{6,2,0}));
    assert(near(instance.velocity,{.1f,.1f,0}));
    assert(near(instance.angular,{0,0,.1f}));
    size_t before=s.meshes.size();
    for(int i=0;i<10000;i++)k.stamp(part,tr(float(i),0,0));
    assert(s.meshes.size()==before&&s.instances.size()==size+20002);
    for(int i=33;i<127;i++)textMetric(std::string(1,char(i)),.11f,false);
    textMetric("LANTERN",.037f,false);textMetric("rendered in C++",.085f,false);
    textMetric("LANTERN-4 / DECOM",.11f,false);
    textMetric("DOCK A",.13f,true);
    textMetric("DEORBIT BURN  T-14:22:07",.122f,false);
    textMetric("CREW ABOARD  0",.122f,false);
    textMetric("LIFE SUPPORT LOAD  1,204 PLANTS",.122f,false);
    textMetric("ABORT",.15f,false);
    textMetric("DEORBIT CANCELLED",.136f,false);
    textMetric("TOW REQUEST SENT · TUG 9 · ACK",.11f,false);
    if(problems)return 1;
    std::printf("KIT PASS · %zu meshes • %zu instances • %zu materials • ASCII and all title/tablet/CRT lines\n",
                s.meshes.size(),s.instances.size(),s.materials.size());
}
