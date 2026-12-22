#pragma once
#include "render_shared.h"
#include <chrono>
#include <filesystem>
#include <memory>
#include <string>
#include <cstdio>

namespace lantern::rt {
struct Options {
    int width=3840,height=2160,spp=8,bounces=3,skySpp=1,volumeSteps=6;
    int first=1,last=-1,step=1,every=0,batch=8;
    std::vector<int> frames;
    std::filesystem::path out="frames";
    std::string test;
    bool denoise=true,clay=false,pipe=false,inventory=false,statsOnly=false;
    float gain=1,bloom=1,grain=1,shutter=-1;
    float rawMix=.03f;
};
struct Timer {
    using Clock=std::chrono::steady_clock;
    Clock::time_point t=Clock::now();
    double elapsed() const {return std::chrono::duration<double>(Clock::now()-t).count();}
};
struct Statistics {
    double accel=0,trace=0,denoise=0,post=0;
    int newBuilds=0,moving=0;
};
struct Packed {
    Params p;
    std::vector<Vertex> vertices;
    std::vector<Tri> triangles;
    std::vector<MeshOffset> offsets;
    std::vector<Emitter> lights;
    Packed(const Scene& scene,const Options& opts,int frame);
};
using Image=std::vector<unsigned char>;
struct Renderer {
    virtual ~Renderer()=default;
    virtual Image render(const Scene&,const Packed&,Statistics&)=0;
};
std::unique_ptr<Renderer> createRenderer(const Options&);
void testScene(Scene&,const Options&);
void title(Image&,int frame,int w,int h);
void writePng(const std::filesystem::path&,int w,int h,const Image&);
} // namespace lantern::rt
