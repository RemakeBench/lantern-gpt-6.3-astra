#pragma once
// LANTERN · Procedural workshop. All dimensions in metres, Y up, signs face +Z.
// One Kit per Scene/frame. Pass Kit by reference so all builders share instances.
#include "core.h"
#include <array>
#include <cstdint>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace lantern {

// Small repeatable random stream. Never key detail variation to frame number.
struct KitRng {
    uint32_t seed;
    explicit KitRng(uint32_t seed=7324): seed(seed) {}
    uint32_t next();
    float unit();                         // [0,1)
    float range(float lo,float hi) {return lo+(hi-lo)*unit();}
    bool chance(float p) {return unit()<p;}
    int index(int n) {return int((uint64_t(next())*uint32_t(n))>>32);}
    V jitter(float r) {return {range(-r,r),range(-r,r),range(-r,r)};}
};

// A +Z facing, +Y upright local frame for a panel. '+' rotation is CCW in XY.
T face(V center,V normal={0,0,1},V up={0,1,0});
V bezier(V a,V b,V c,V d,float t);
std::vector<V> cubic(V a,V b,V c,V d,int steps=16);
std::vector<V> elbow(const std::vector<V>& poly,float radius,int steps=5);

// General-purpose mesh editor for unusual parts. Use CCW winding from outside.
// addFace/quad use flat normals. strip/grid accept a smooth row-major control net.
struct Shape : Mesh {
    int vert(V p,V n,float edge=0,float ao=1);
    void tri(int a,int b,int c,int mat=-1);
    void quad(int a,int b,int c,int d,int mat=-1);
    void addFace(V a,V b,V c,int mat=-1,float edge=0,float ao=1);
    void quad(V a,V b,V c,V d,int mat=-1,float edge=0,float ao=1);
    void append(const Mesh& m,T pose={},int mat=-1);
    void grid(const std::vector<V>& points,int cols,int rows,int mat=-1,
              bool wrapU=false,bool wrapV=false,bool invert=false);
};
struct XY { float x,y; };                      // XY profile, or {radius,z} on lathe
struct Section { V p; float rx,ry; float edge=0,ao=1; }; // loft radius per axis

// Hand-drawn vector font, laid out in XY cap-height units. No external data.
// Width and pen tracking include end caps. align -1 left, 0 center, +1 right.
// Each Stroke in lettering() has two points in XY (y up) and half-width r.
struct Stroke {float x0,y0,x1,y1,r;};
float textWidth(std::string_view str,float h=1,float tracking=.2f,
                float stroke=.11f,float widthScale=1);
std::vector<Stroke> lettering(std::string_view str,float h=1,float tracking=.2f,
             float stroke=.11f,float widthScale=1,int align=0,bool stencil=false);

struct Kit {
    Scene& s;
    T xf{};                                // current local to world
    V vel{},spin{};                        // world displacement and rotation /frame
    explicit Kit(Scene& scene);
    Kit(const Kit&)=delete;
    Kit& operator=(const Kit&)=delete;

    // push transforms local to parent. Motion vectors in parent axes, radians/frame.
    // A parent spin also displaces children about the parent's pivot.
    void push(T local,V delta={},V angular={});
    void pop();
    V world(V p) const {return xf.point(p);}
    V dir(V d) const {return xf.vec(d);}

    // Materials are linear RGB. Merge identical materials within this Kit.
    int mat(Material material);
    int plain(V base,float rough=.65f);
    int paint(V base,float rough=.4f,float wear=.25f,float touch=0);
    int metal(V base,float rough=.32f,float wear=.2f);
    int rubber(V base={.015f,.018f,.024f},float rough=.68f,float touch=0);
    int fabric(V base,float rough=.8f,float wear=.3f);
    int glow(V emission,V base={},int kind=PLAIN);
    int glass(V base={.96f,.99f,1},float ior=1.46f,float rough=.04f,int kind=GLASS);

    // Custom instancing. make() stores geometry, put() places it with current pose.
    // A material of -1 uses triangle materials. mesh() is make + put.
    int make(Mesh mesh);
    void put(int id,T local={},int mat=-1);
    int mesh(Mesh mesh,int mat=-1,T local={});
    // Record a subassembly as a set of placements, not expanded vertices.
    // begin/end remove the template from the live scene. stamp replays it.
    struct Part {int mesh,mat; T pose;};
    using Assembly=std::vector<Part>;
    void begin();
    Assembly end();
    void stamp(const Assembly& assembly,T local={},int overrideMat=-1);

    // All sizes are FULL extents except radii. bevel=-1 auto, 0 square.
    void box(V center,V size,int mat,float bevel=-1,int segments=2);
    void plate(V center,V size,float corner,int mat,float bevel=-1,int segments=5);
    void frame(V center,V size,float corner,float border,int mat,float bevel=-1,int segments=6);
    void beam(V a,V b,float width,float height,int mat,float bevel=-1,V up={0,1,0});
    void rod(V a,V b,float radius,int mat,int n=16,float bevel=-1);
    void cone(V a,V b,float radiusA,float radiusB,int mat,int n=24,float bevel=-1);
    void ring(V center,V axis,float outer,float inner,float depth,int mat,int n=48,float bevel=-1);
    void torus(V center,V axis,float major,float minor,int mat,int n=48,int sides=10);
    // Arc starts at +X of face(center,axis), ends CCW at a1, radians.
    void arc(V center,V axis,float major,float minor,float a0,float a1,int mat,int n=36,int sides=8);
    void sphere(V center,float radius,int mat,int n=24);
    void ellipsoid(V center,V radii,int mat,int n=32);
    // XY polygon in local coords, extruded in Z around center. No self-intersection.
    void extrude(V center,const std::vector<XY>& xy,float depth,int mat,float bevel=0);
    // R/Z contour outside runs toward +Z, bottom to top. Closed by default.
    void lathe(V center,V axis,const std::vector<XY>& rz,int mat,int n=48,bool closed=true);
    void pipe(const std::vector<V>& path,float radius,int mat,int sides=10,float bend=0);
    void hose(V a,V b,V c,V d,float radius,int mat,int steps=16,int sides=10);
    void loft(const std::vector<Section>& sections,int mat,int sides=20,V up={0,1,0},bool caps=true);

    // Prefabricated parts. For flat (XY) equipment, specify the center of the
    // mounting surface, which lies immediately behind the fitting.
    void bolt(V base,V normal,float radius,int steel=-1,int recess=-1,int sides=6);
    void screws(V base,float width,float height,float radius,int steel=-1,int recess=-1);
    void vent(V base,float width,float height,int rows,int rim,int dark=-1);
    void cable(const std::vector<V>& path,float radius,int jacket,int clamp=-1,
               float spacing=.21f,float bend=.035f);
    void hazard(V base,float width,float height,int yellow,int dark=-1,float pitch=0);
    void sign(V base,float width,float height,std::string_view label,int panel,int ink,
              bool fasteners=true,bool stencil=false);
    // Text origin is the center of its cap-height line. Straddles y=0, depth
    // extruded toward +Z, in cap units. Use plain() for ink and glow() for CRT.
    void text(V center,std::string_view str,float h,int mat,float tracking=.2f,
              float stroke=.11f,float widthScale=1,int align=0,float depth=.03f,bool stencil=false);

private:
    struct State { T pose; V v,w; };
    struct Recording {State state; Assembly parts;};
    std::vector<State> stack;
    std::vector<Recording> recording;
    std::unordered_map<uint64_t,int> shapes,materials;
    template<class Build> int cached(uint64_t key,Build build);
};

} // namespace lantern
