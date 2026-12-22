// The film is a pure function of the frame number. No random state crosses a frame boundary.
#include "render.h"
#include "kit.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <future>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <png.h>
#include <csetjmp>

namespace fs=std::filesystem;
namespace lantern::rt {

static void check(bool condition,const std::string& message){
    if(!condition)throw std::invalid_argument(message);
}
static bool finite(V a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
Packed::Packed(const Scene& s,const Options& o,int frame){
    p.cam=s.cam;p.planet=s.planet;
    p.cam.exposure*=o.gain;
    if(o.shutter>=0)p.cam.shutter=o.shutter;
    check(p.cam.fov>1&&p.cam.fov<175&&p.cam.focus>0&&p.cam.exposure>0,"invalid camera lens");
    check(finite(s.cam.eye)&&finite(s.cam.target)&&len2(s.cam.target-s.cam.eye)>1e-10f,"invalid camera pose");
    p.sunDir=norm(s.sunDir);p.sun=s.sun;p.ambient=s.ambient;p.background=s.background;
    p.fogColor=s.fogColor;p.fog=s.fog;p.fogDistance=s.fogDistance;p.sunRadius=s.sunRadius;
    p.frame=frame;p.w=o.width;p.h=o.height;p.spp=o.spp;p.bounces=o.bounces;
    p.clay=o.clay;p.skySpp=o.skySpp;p.volumeSteps=o.volumeSteps;
    p.pixelAngle=2*tanf(.5f*rad(s.cam.fov))/float(p.w);
    p.sampleEnd=p.spp;
    size_t nv=0,nt=0;for(const Mesh& m:s.meshes){nv+=m.vertices.size();nt+=m.triangles.size();}
    check(nv<4294967296ull&&nt<4294967296ull,"mesh buffer index overflow");
    vertices.reserve(nv);triangles.reserve(nt);offsets.reserve(s.meshes.size());
    std::vector<bool> missing;
    for(const Mesh& m:s.meshes){
        offsets.push_back({unsigned(vertices.size()),unsigned(triangles.size())});
        bool unspecified=false;
        for(const auto& v:m.vertices){
            if(!finite(v.p)||!finite(v.n)||!std::isfinite(v.edge)||!std::isfinite(v.ao))
                throw std::invalid_argument("invalid vertex data on mesh "+std::to_string(offsets.size()-1));
        }
        for(auto t:m.triangles){
            if(size_t(t.a)>=m.vertices.size()||size_t(t.b)>=m.vertices.size()||size_t(t.c)>=m.vertices.size())
                throw std::invalid_argument("triangle vertex out of range on mesh "+std::to_string(offsets.size()-1));
            if(t.mat<0||size_t(t.mat)>=s.materials.size())unspecified=true;
        }
        missing.push_back(unspecified);
        vertices.insert(vertices.end(),m.vertices.begin(),m.vertices.end());
        triangles.insert(triangles.end(),m.triangles.begin(),m.triangles.end());
    }
    unsigned long long expanded=0;
    for(const auto& i:s.instances){
        if(size_t(i.mesh)>=s.meshes.size()||s.meshes[i.mesh].triangles.empty())
            throw std::invalid_argument("missing/empty instance mesh "+std::to_string(i.mesh));
        if(i.mat>=int(s.materials.size())||(i.mat<0&&missing[i.mesh]))
            throw std::invalid_argument("missing instance material on mesh "+std::to_string(i.mesh));
        const T& t=i.transform;
        const float det=dot(cross(t.x,t.y),t.z);
        if(!finite(t.p)||!std::isfinite(det)||fabsf(det)<1e-24f)
            throw std::invalid_argument("singular transform on mesh "+std::to_string(i.mesh));
        expanded+=s.meshes[i.mesh].triangles.size();
    }
    for(const auto& l:s.lights){
        V c=cross(l.u,l.v);
        float area=4*len(c);
        if(maxc(l.color)<=0)continue;
        float outer=cosf(rad(std::clamp(l.cone,0.f,180.f)));
        float inner=cosf(rad(std::clamp(l.cone-l.soft,0.f,180.f)));
        if(l.cone>=180)outer=inner=-2;
        float weight=luma(l.color)*(area>0?area:1);
        lights.push_back({l.p,l.color,l.u,l.v,norm(c),norm(l.dir),area,weight,outer,inner});
    }
    p.vertices=vertices.data();p.triangles=triangles.data();p.meshes=offsets.data();
    p.instances=s.instances.data();p.materials=s.materials.data();p.nMat=int(s.materials.size());
    p.lights=lights.data();p.nLights=int(lights.size());p.beams=s.beams.data();p.nBeams=int(s.beams.size());
    if(o.inventory||o.statsOnly) {
        std::fprintf(stderr,"INVENTORY frame=%d meshes=%zu vertices=%zu triangles=%zu instances=%zu expanded_triangles=%llu materials=%d lights=%d beams=%d planet=%d\n",
            frame,s.meshes.size(),vertices.size(),triangles.size(),s.instances.size(),expanded,p.nMat,p.nLights,p.nBeams,p.planet.enabled);
    }
}

void writePng(const fs::path& file,int w,int h,const Image& rgb){
    auto temp=file.string()+".part";
    std::vector<png_bytep> rows(h);
    for(int y=0;y<h;++y)rows[y]=const_cast<unsigned char*>(rgb.data())+3ull*w*y;
    FILE* f=std::fopen(temp.c_str(),"wb");
    if(!f)throw std::runtime_error("open for writing: "+temp);
    auto p=png_create_write_struct(PNG_LIBPNG_VER_STRING,nullptr,nullptr,nullptr);
    auto info=p?png_create_info_struct(p):nullptr;
    if(!p||!info||setjmp(png_jmpbuf(p))){
        if(p)png_destroy_write_struct(&p,&info);
        std::fclose(f);throw std::runtime_error("PNG failed: "+temp);
    }
    png_init_io(p,f);
    png_set_IHDR(p,info,w,h,8,PNG_COLOR_TYPE_RGB,PNG_INTERLACE_NONE,PNG_COMPRESSION_TYPE_DEFAULT,PNG_FILTER_TYPE_DEFAULT);
    png_set_sRGB(p,info,PNG_sRGB_INTENT_PERCEPTUAL);
    png_set_compression_level(p,1);png_set_filter(p,PNG_FILTER_TYPE_BASE,PNG_FILTER_SUB);
    png_write_info(p,info);png_write_image(p,rows.data());png_write_end(p,info);
    png_destroy_write_struct(&p,&info);
    if(std::fclose(f)!=0)throw std::runtime_error("write incomplete: "+temp);
    fs::rename(temp,file);
}

// Analytic coverage of round-ended strokes. The same alphabet is milled into the ship.
void title(Image& rgb,int frame,int w,int h){
    if(frame<2090)return;
    float fade=smoothstep(2090,2144,float(frame));
    auto text=[&](std::string_view words,float x,float y,float cap,float tracking,float stroke,float width,V ink){
        const auto paths=lettering(words,cap,tracking,stroke,width);
        int y0=std::max(0,int(y-cap)),y1=std::min(h,int(y+cap+2));
        std::vector<float> alpha(size_t(y1-y0)*w);
        for(const Stroke& s:paths){
            V a{x+s.x0,y-s.y0,0},b{x+s.x1,y-s.y1,0},d=b-a;
            float inv=1.f/fmaxf(1e-9f,len2(d));
            int left=int(fmaxf(0,fminf(a.x,b.x)-s.r-2)),right=int(fminf(w,fmaxf(a.x,b.x)+s.r+2));
            int top=int(fmaxf(y0,fminf(a.y,b.y)-s.r-2)),bottom=int(fminf(y1,fmaxf(a.y,b.y)+s.r+2));
            for(int j=top;j<bottom;++j)for(int i=left;i<right;++i){
                V q=V{i+.5f,j+.5f,0}-a;
                float distance=len(q-d*clamp01(dot(q,d)*inv));
                float& k=alpha[(j-y0)*w+i];
                k=fmaxf(k,clamp01(s.r+.5f-distance));
            }
        }
        for(int j=y0;j<y1;++j)for(int i=0;i<w;++i){
            float a=alpha[(j-y0)*w+i]*fade;
            unsigned char* p=rgb.data()+3*(j*w+i);
            for(int k=0;k<3;++k)p[k]=static_cast<unsigned char>(mix(float(p[k]),ink[k],a)+.5f);
        }
    };
    text("LANTERN",.5f*w,.720f*h,.066f*h,.56f,.039f,1.1f,{250,246,231});
    text("rendered in C++",.5f*w,.805f*h,.017f*h,.18f,.091f,1,{228,225,209});
    if(frame>=2236){
        float g=1-smoothstep(2235,2250,float(frame));
        for(unsigned char& v:rgb)v=static_cast<unsigned char>(v*g+.5f);
    }
}

static Options parse(int argc,char** argv){
    Options o;
#ifdef LANTERN_CPU_SMOKE
    o.width=320;o.height=180;o.spp=2;o.denoise=false;
#endif
    for(int i=1;i<argc;i++){
        std::string k=argv[i];
        auto val=[&]()->std::string{if(++i>=argc)throw std::invalid_argument("missing value for "+k);return argv[i];};
        if(k=="--width")o.width=std::stoi(val());
        else if(k=="--height")o.height=std::stoi(val());
        else if(k=="--spp")o.spp=std::stoi(val());
        else if(k=="--bounces")o.bounces=std::stoi(val());
        else if(k=="--batch")o.batch=std::stoi(val());
        else if(k=="--sky-spp")o.skySpp=std::stoi(val());
        else if(k=="--volume-steps")o.volumeSteps=std::stoi(val());
        else if(k=="--first")o.first=std::stoi(val());
        else if(k=="--last")o.last=std::stoi(val());
        else if(k=="--step")o.step=std::stoi(val());
        else if(k=="--frames"){
            std::istringstream s(val());std::string n;
            while(std::getline(s,n,','))o.frames.push_back(std::stoi(n));
        }
        else if(k=="--test")o.test=val();
        else if(k=="--out")o.out=val();
        else if(k=="--every")o.every=std::stoi(val());
        else if(k=="--pipe")o.pipe=true;
        else if(k=="--clay")o.clay=true;
        else if(k=="--inventory")o.inventory=true;
        else if(k=="--stats-only")o.statsOnly=true;
        else if(k=="--no-denoise")o.denoise=false;
        else if(k=="--gain")o.gain=std::stof(val());
        else if(k=="--bloom")o.bloom=std::stof(val());
        else if(k=="--grain")o.grain=std::stof(val());
        else if(k=="--shutter")o.shutter=std::stof(val());
        else if(k=="--raw-mix")o.rawMix=std::stof(val());
        else if(k=="--help"){
            std::fprintf(stderr,
                "lantern [--frames 1,31,... | --first F --last F --step 1] [--width 3840 --height 2160]\n"
                "  [--spp 8 --bounces 3 --batch 8 --sky-spp 1 --volume-steps 6] [--clay] [--test material|earth]\n"
                "  [--out frames] [--pipe [--every 30]] [--inventory] [--stats-only] [--no-denoise] [--raw-mix .03]\n"
                "  [--gain 1 --bloom 1 --grain 1 --shutter .5]\n"
                "Outputs frame_0001.png etc. --pipe sends RGB24 bytes to stdout. All logs use stderr.\n");
            std::exit(0);
        }else throw std::invalid_argument("unknown argument "+k);
    }
    if(o.last<0)o.last=o.first;
    check(o.width>=16&&o.width<=16384&&o.height>=16&&o.height<=16384,"invalid dimensions");
    check(o.spp>=1&&o.spp<=65536&&o.skySpp>=1&&o.skySpp<=16&&o.batch>0,"invalid sampling options");
    check(o.volumeSteps>=0&&o.volumeSteps<=64&&o.bounces>=1&&o.bounces<=32,"invalid volume steps or bounces");
    check(o.step>0&&o.first>=1&&o.last<=2250&&o.first<=o.last,"invalid range");
    check(o.test.empty()||o.test=="material"||o.test=="earth","--test must be material or earth");
    if(o.frames.empty())for(int i=o.first;i<=o.last;i+=o.step)o.frames.push_back(i);
    for(int f:o.frames)check(f>=1&&f<=2250,"frame number must be in 1..2250");
#ifdef LANTERN_TESTS_ONLY
    check(!o.test.empty(),"tests-only build requires --test material or --test earth");
#endif
#ifdef LANTERN_CPU_SMOKE
    check(o.statsOnly||(o.width<=320&&o.height<=180&&o.spp<=4&&o.skySpp<=4&&o.frames.size()==1),
          "Mac smoke limit is a single frame up to 320x180, 4 spp");
#endif
    return o;
}

static int run(int argc,char** argv){
    Options o=parse(argc,argv);
    Timer job;std::future<void> writer;
    if(!o.statsOnly&&(!o.pipe||o.every>0))fs::create_directories(o.out);
    auto renderer=o.statsOnly?nullptr:createRenderer(o);
    for(int frame:o.frames) {
        Timer timer;
        Scene scene;
        if(!o.test.empty())testScene(scene,o);
#ifndef LANTERN_TESTS_ONLY
        else buildScene(scene,frame);
#endif
        Packed packed(scene,o,frame);double build=timer.elapsed();
        if(o.statsOnly)continue;
        Statistics stats;
        Image img=renderer->render(scene,packed,stats);
        if(o.test.empty()&&!o.clay)title(img,frame,o.width,o.height);
        double render=timer.elapsed();
        if(writer.valid())writer.get();
        writer=std::async(std::launch::async,[&,frame,img=std::move(img)]{
            if(o.pipe){
                if(std::fwrite(img.data(),1,img.size(),stdout)!=img.size()||std::fflush(stdout)!=0)
                    throw std::runtime_error("failed to write RGB24 pipe");
            }
            if(!o.pipe||(o.every>0&&(frame-1)%o.every==0)){
                char name[64];std::snprintf(name,sizeof name,"frame_%04d.png",frame);
                writePng(o.out/name,o.width,o.height,img);
            }
        });
        std::fprintf(stderr,"FRAME frame=%d width=%d height=%d spp=%d bounces=%d clay=%d scene=%.4f accel=%.4f trace=%.4f denoise=%.4f post=%.4f new_gas=%d moving=%d render=%.4f total=%.4f\n",
                     frame,o.width,o.height,o.spp,o.bounces,int(o.clay),build,stats.accel,stats.trace,stats.denoise,
                     stats.post,stats.newBuilds,stats.moving,render,timer.elapsed());
    }
    if(writer.valid())writer.get();
    std::fprintf(stderr,"COMPLETE frames=%zu elapsed=%.4f\n",o.frames.size(),job.elapsed());
    return 0;
}

} // namespace lantern::rt
int main(int argc,char** argv){
    try{return lantern::rt::run(argc,argv);}
    catch(const std::exception& e){std::fprintf(stderr,"LANTERN ERROR: %s\n",e.what());return 1;}
}
