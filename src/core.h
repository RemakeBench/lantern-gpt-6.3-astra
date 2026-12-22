#pragma once
#include "math3.h"
#include "planet.h"
#include <vector>
#include <utility>

namespace lantern {
enum MaterialKind : int { PLAIN, PAINT, METAL, RUBBER, FABRIC, FOIL, GLASS, WATER, LEAF, CRT, MIRROR };
// Linear RGB values. Paint over metal. wear and touch in [0,1]. Emission is radiance, independent of base.
struct Material {
    V base={.5f,.5f,.5f};
    float rough=.45f,metal=0,coat=0;
    V emission={};
    int kind=PAINT;
    float wear=.18f,scale=1,ior=1.46f,touch=0;
};
struct Vertex { V p,n; float edge=0,ao=1; };
struct Tri { int a,b,c,mat=-1; };
struct Mesh { std::vector<Vertex> vertices; std::vector<Tri> triangles; };
struct Instance {
    int mesh;
    T transform;
    int mat=-1;              // Negative uses triangle material
    V velocity={},angular={}; // World displacement and axis-angle vector per frame
};
struct Camera {
    V eye={},target={0,0,-1},up={0,1,0};
    float fov=46;              // Horizontal field of view, degrees. 74 deg = ~24mm
    float focus=3,aperture=.001f; // Focus distance and lens radius in metres
    float exposure=1;          // Linear gain
    float roll=0;              // Radians
    float shutter=.5f;         // Fraction of one frame
    V velocity={},targetVelocity={}; // Optional displacement per frame in world space
    float visor=0;             // 0..1
};
// Area light is a two-sided rectangle of half-axes u,v with radiance color, added as a
// virtual source. When u=v=0 it's a punctual light with intensity color / distance^2.
// Optional direction and cone for spotlights, half-angle and softness in degrees.
struct Light {
    V p,color,u={},v={};
    V dir={0,0,-1};
    float cone=180,soft=5;
};
// Truncated volumetric beam. Use in addition to a spot/area/sun light. color is
// inscattered radiance per metre near the source. r0,r1 control the cone/cylinder.
struct Beam {
    V a,b,color;
    float r0=.1f,r1=.5f;
    float noise=.35f;
};
struct Scene {
    Camera cam;
    Planet planet;
    V sunDir={.55f,.8f,.5f}; // points TOWARDS sun, normalized by renderer
    V sun={};                 // Irradiance, e.g. 3.5 for space sunlight
    float sunRadius=.00465f;  // Radians
    V ambient={.008f,.012f,.018f}; // Diffuse bounce floor in shade
    V background={};          // Escaped rays when the planet is disabled
    float fog=0;              // m^-1 extinction
    float fogDistance=7;       // metres to edge of local atmosphere
    V fogColor={.04f,.055f,.07f};
    std::vector<Light> lights;
    std::vector<Beam> beams;
    std::vector<Mesh> meshes;
    std::vector<Instance> instances;
    std::vector<Material> materials;
    int material(Material m){materials.push_back(m);return int(materials.size())-1;}
    int mesh(Mesh m){meshes.push_back(std::move(m));return int(meshes.size())-1;}
    void instance(int meshId,T xf={},int mat=-1,V velocity={},V angular={}){
        instances.push_back({meshId,xf,mat,velocity,angular});
    }
    void light(V p,V color,V u={},V v={}){lights.push_back({p,color,u,v});}
    void spot(V p,V color,V dir,float cone,float soft=6){lights.push_back({p,color,{},{},norm(dir),cone,soft});}
    void beam(V a,V b,V color,float r0,float r1,float noise=.35f){beams.push_back({a,b,color,r0,r1,noise});}
};
void buildScene(Scene& s,int frame);
} // namespace lantern
