// Contact print from the renderer's sparse PNG archive. All framing, filtering
// and typography happen here. Only the finished RGB print goes to FFmpeg.
#include "kit.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cerrno>
#include <csetjmp>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>
#include <png.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {
namespace fs = std::filesystem;
using std::string;
using std::to_string;
using Pixel = std::array<unsigned char,3>;
static_assert(sizeof(Pixel)==3);
constexpr Pixel paper{16,18,21}, ink{197,197,189};
constexpr int grid=5, margin=32, gutter=16, caption=32;
struct Layout {
    int w,h,scale,cap;
    int width() const { return 2*margin + grid*w + (grid-1)*gutter; }
    int height() const { return 2*margin + grid*(h+caption) + (grid-1)*gutter; }
    string size() const { return to_string(width())+"x"+to_string(height()); }
};
constexpr Layout production{768,432,5,18}, preview{480,270,2,16};

const auto linear=[] {
    std::array<double,256> t{};
    for (int i=0;i<256;++i) {
        double x=i/255.0;
        t[i]=x<=.04045 ? x/12.92 : std::pow((x+.055)/1.055,2.4);
    }
    return t;
}();
unsigned char srgb(double x) {
    double u=x<=.0031308 ? 12.92*x : 1.055*std::pow(x,1./2.4)-.055;
    return static_cast<unsigned char>(std::lround(255*u));
}

// Own the libpng resources outside the scope crossed by its error jump.
struct Input {
    FILE* file;
    png_structp png=png_create_read_struct(PNG_LIBPNG_VER_STRING,nullptr,nullptr,nullptr);
    png_infop info=png ? png_create_info_struct(png) : nullptr;
    ~Input() {
        if (png) png_destroy_read_struct(&png,&info,nullptr);
        if (file) std::fclose(file);
    }
};

void place(const fs::path& file, Layout l, Pixel* dest) {
    const int n=l.scale, width=n*l.w, height=n*l.h;
    std::vector<Pixel> rows(width*n);
    Input source{std::fopen(file.c_str(),"rb")};
    if (!source.file) throw std::runtime_error("cannot open "+file.string());
    auto p=source.png;
    auto info=source.info;
    if (!info) throw std::runtime_error("cannot initialize PNG reader");
    if (setjmp(png_jmpbuf(p))) throw std::runtime_error("invalid PNG "+file.string());
    png_init_io(p,source.file);
    png_set_crc_action(p,PNG_CRC_ERROR_QUIT,PNG_CRC_ERROR_QUIT);
    png_read_info(p,info);
    int intent;
    if (png_get_image_width(p,info)!=png_uint_32(width) ||
        png_get_image_height(p,info)!=png_uint_32(height) ||
        png_get_color_type(p,info)!=PNG_COLOR_TYPE_RGB || png_get_bit_depth(p,info)!=8 ||
        png_get_interlace_type(p,info)!=PNG_INTERLACE_NONE ||
        png_get_valid(p,info,PNG_INFO_tRNS) || !png_get_sRGB(p,info,&intent))
        throw std::runtime_error(file.string()+" must be a noninterlaced "+
            to_string(width)+"x"+to_string(height)+" 8-bit RGB sRGB PNG");

    // Each destination footprint is an exact n x n rectangle. Integrate all
    // source pixels once, preserving small lights without ringing or clipping.
    for (int y=0;y<l.h;++y) {
        for (int j=0;j<n;++j)
            png_read_row(p,reinterpret_cast<png_bytep>(rows.data()+j*width),nullptr);
        for (int x=0;x<l.w;++x) {
            double sum[3]{};
            for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
                auto rgb=rows[j*width+x*n+i];
                for (int k=0;k<3;++k) sum[k]+=linear[rgb[k]];
            }
            for (int k=0;k<3;++k) dest[y*l.width()+x][k]=srgb(sum[k]/(n*n));
        }
    }
    png_read_end(p,info);
    if (std::fgetc(source.file)!=EOF || std::ferror(source.file))
        throw std::runtime_error("unexpected data after PNG "+file.string());
}

// Union the round strokes on an 8x8 subpixel grid before blending. The whole
// coverage mask lives below the image, even for the last row of the print.
void timecode(int seconds, Layout l, Pixel* dest) {
    char text[16];
    std::snprintf(text,sizeof text,"%02d:%02d",seconds/60,seconds%60);
    std::vector<uint64_t> mask(l.w*caption);
    for (auto s:lantern::lettering(text,float(l.cap),.215f,.108f,1.f)) {
        float dx=s.x1-s.x0, dy=s.y0-s.y1;
        float ax=l.w*.5f+s.x0, ay=caption*.5f+2-s.y0;
        float inv=1/std::max(1e-10f,dx*dx+dy*dy);
        int left=std::max(0,int(ax+std::min(dx,0.f)-s.r));
        int top=std::max(0,int(ay+std::min(dy,0.f)-s.r));
        int right=std::min(l.w,int(ax+std::max(dx,0.f)+s.r+1));
        int bottom=std::min(caption,int(ay+std::max(dy,0.f)+s.r+1));
        for (int y=top;y<bottom;++y) for (int x=left;x<right;++x) {
            for (int j=0;j<8;++j) for (int i=0;i<8;++i) {
                float u=x+(i+.5f)/8-ax, v=y+(j+.5f)/8-ay;
                float t=std::clamp((u*dx+v*dy)*inv,0.f,1.f);
                u-=t*dx; v-=t*dy;
                if (u*u+v*v<=s.r*s.r) mask[y*l.w+x]|=uint64_t{1}<<(8*j+i);
            }
        }
    }
    for (int y=0;y<caption;++y) for (int x=0;x<l.w;++x) {
        double coverage=std::popcount(mask[y*l.w+x])/64.;
        if (coverage==0) continue;
        for (int k=0;k<3;++k)
            dest[y*l.width()+x][k]=srgb(std::lerp(linear[paper[k]],linear[ink[k]],coverage));
    }
}

[[noreturn]] void error(const string& what) {
    throw std::system_error(errno,std::generic_category(),what);
}

struct StagedJpeg {
    string path;
    int fd;
    explicit StagedJpeg(const fs::path& out)
        : path((out.parent_path()/".sheet-XXXXXX").string()), fd(mkstemp(path.data())) {
        if (fd<0) error("cannot stage "+out.string());
    }
    StagedJpeg(const StagedJpeg&)=delete;
    ~StagedJpeg() {
        if (fd>=0) close(fd);
        if (!path.empty()) unlink(path.c_str());
    }
    void publish(const fs::path& out) {
        unsigned char start[2],end[2];
        auto size=lseek(fd,0,SEEK_END);
        if (size<4 || pread(fd,start,2,0)!=2 || pread(fd,end,2,size-2)!=2 ||
            start[0]!=0xff || start[1]!=0xd8 || end[0]!=0xff || end[1]!=0xd9)
            throw std::runtime_error("incomplete JPEG");
        if (fsync(fd)<0) error("flushing JPEG");
        int rc=close(fd);
        fd=-1;
        if (rc<0) error("closing JPEG");
        fs::rename(path,out);
        path.clear();
    }
};

void encode(const fs::path& out, Layout l, const std::vector<Pixel>& print) {
    StagedJpeg stage(out);
    string size=l.size();
    int input[2];
    if (pipe(input)<0) error("encoder pipe");
    pid_t child=fork();
    if (child<0) error("starting encoder");
    if (child==0) {
        // No filenames or shell in the encoder command. Its stdout is the
        // exclusive temporary file on the destination filesystem.
        close(input[1]);
        // The caller may have closed stdin before starting the job.
        int source=dup(input[0]), target=dup(stage.fd);
        if (source<0 || target<0) _exit(126);
        close(input[0]); close(stage.fd);
        if (dup2(source,STDIN_FILENO)<0 || dup2(target,STDOUT_FILENO)<0) _exit(126);
        close(source); close(target);
        execlp("ffmpeg","ffmpeg","-v","error","-xerror","-nostdin","-filter_threads","1",
               "-f","rawvideo","-pixel_format","rgb24","-video_size",size.c_str(),"-i","pipe:0",
               "-frames:v","1","-c:v","mjpeg","-threads","1","-pix_fmt","yuvj444p",
               "-q:v","2","-f","image2pipe","pipe:1",static_cast<char*>(nullptr));
        _exit(127);
    }
    close(input[0]);
    signal(SIGPIPE,SIG_IGN);
    auto bytes=reinterpret_cast<const unsigned char*>(print.data());
    size_t remaining=print.size()*sizeof(Pixel);
    while (remaining) {
        auto n=write(input[1],bytes,remaining);
        if (n<0 && errno==EINTR) continue;
        if (n<=0) break;
        bytes+=n;
        remaining-=n;
    }
    close(input[1]);
    int status;
    while (waitpid(child,&status,0)<0) if (errno!=EINTR) error("waiting for encoder");
    if (WIFEXITED(status) && WEXITSTATUS(status)==127) throw std::runtime_error("cannot execute ffmpeg");
    if (remaining || !WIFEXITED(status) || WEXITSTATUS(status)!=0)
        throw std::runtime_error("FFmpeg JPEG encode failed");
    stage.publish(out);
}

void assemble(const fs::path& dir, const fs::path& out, Layout l) {
    if (out.extension()!=".jpg" && out.extension()!=".jpeg")
        throw std::invalid_argument("output must end in .jpg or .jpeg");
    std::array<fs::path,grid*grid> files;
    for (int i=0;i<grid*grid;++i) {
        char name[32];
        std::snprintf(name,sizeof name,"frame_%04d.png",1+90*i);
        files[i]=dir/name;
        if (!fs::is_regular_file(files[i])) throw std::runtime_error("missing still "+files[i].string());
    }
    std::vector<Pixel> print(l.width()*l.height(),paper);
    for (int i=0;i<grid*grid;++i) {
        int x=margin+(i%grid)*(l.w+gutter);
        int y=margin+(i/grid)*(l.h+caption+gutter);
        Pixel* tile=print.data()+y*l.width()+x;
        place(files[i],l,tile);
        timecode(3*i,l,tile+l.h*l.width());
    }
    encode(out,l,print);
    std::cerr<<"SHEET "<<out<<" "<<l.size()<<" frames=1..2161 step=90 tile="<<l.w<<"x"<<l.h<<"\n";
}
} // namespace

int main(int argc,char** argv) try {
    bool help=argc==2 && string(argv[1])=="--help";
    if (argc!=3 && !(argc==4 && string(argv[3])=="--preview")) {
        std::cerr<<"Usage: lantern_sheet STILLS_DIR OUTPUT.jpg [--preview]\n"
                    "Read frame_0001.png through frame_2161.png every 90 frames.\n"
                    "Use 3840x2160 sources by default, or 960x540 with --preview.\n";
        return help ? 0 : 2;
    }
    assemble(argv[1],argv[2],argc==4 ? preview : production);
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"lantern_sheet: "<<e.what()<<"\n";
    return 1;
}
