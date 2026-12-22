// LANTERN production driver. One bounded RGB pipe, two deliverable video streams.
// A .done file commits both encodes and their matching stills. See docs/FILM.md.
#include <algorithm>
#include <array>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;
namespace {
namespace fs = std::filesystem;
using std::string;
using std::to_string;
using Args = std::vector<string>;
using Fields = std::map<string,string>;
using Frames = std::vector<int>;
using Clock = std::chrono::steady_clock;

constexpr std::array ends{300,600,900,1200,1560,1860,2040,2250};
constexpr int frames = ends.back(), span = 75;
int beat(int f) { return int(std::lower_bound(ends.begin(), ends.end(), f) - ends.begin()); }
double seconds(Clock::time_point t) { return std::chrono::duration<double>(Clock::now()-t).count(); }
void require(bool ok, const string& reason) { if (!ok) throw std::runtime_error(reason); }

string digits(int f) { return to_string(10000+f).substr(1); }
string png(int f) { return "frame_"+digits(f)+".png"; }
struct Range {
    int first, last;
    int count() const { return last-first+1; }
    string name() const { return digits(first)+"-"+digits(last); }
    string movie(bool hd) const { return name() + (hd ? "_1080p.mp4" : "_4k.mp4"); }
    string done() const { return name()+".done"; }
};
string csv(const Frames& values) {
    string result;
    for (int i : values) result += (result.empty() ? "" : ",") + to_string(i);
    return result;
}
int number(const string& s, int low, int high, const string& what) {
    int n;
    auto result = std::from_chars(s.data(),s.data()+s.size(),n);
    require(result.ec==std::errc() && result.ptr==s.data()+s.size() && n>=low && n<=high,
            what + " must be an integer in " + to_string(low) + ".." + to_string(high) + ", got '" + s + "'");
    return n;
}
Frames numbers(const string& value, int high, const string& what) {
    Frames result;
    size_t start=0;
    while (true) {
        auto end=value.find(',',start);
        result.push_back(number(value.substr(start,end-start),1,high,what));
        if (end==string::npos) return result;
        start=end+1;
    }
}
Frames selections(const string& list, int n, const string& key) {
    Frames result=numbers(list,frames,key);
    require(int(result.size())==n,key+" needs "+to_string(n)+" frames");
    int prev=0;
    std::array<bool,8> seen{};
    for (int f:result) {
        require(f>prev,key+" frames must be strictly increasing");
        seen[beat(f)]=true;
        prev=f;
    }
    require(std::all_of(seen.begin(),seen.end(),[](bool x){return x;}),key+" must cover all eight beats");
    return result;
}

void help() {
    std::cout <<
        "lantern_film [--out film] [--settings src/film.settings] [one mode] [options]\n"
        "  Default   look development, audio, 30 x 75 frames, sheet and final mux\n"
        "  --segment FIRST LAST    inclusive 4K + 1080p span, with one still each second\n"
        "  --audio | --sheet | --finish     mix WAV, print contact sheet or mux existing spans\n"
        "  --animatic              960x540, full length and mix, plus one preview each second\n"
        "  --lookdev [--frames LIST]     8 ascending frame numbers, one per beat\n"
        "  --profile [--frames LIST]     20 ascending frame numbers, RGB to /dev/null\n"
        "  --spp N or N,N,N,N,N,N,N,N    --animatic-spp N    --threads N (per encode)\n"
        "  --batch N --bounces N --sky-spp N --volume-steps N --raw-mix X\n"
        "  --dry-run     print the plan only    --force     replace an existing segment\n"
        "All lists are comma-separated. Frame 1 starts at 00:00. See docs/FILM.md.\n";
}

struct Options {
    fs::path bin, root="film", settings;
    string mode="all", raw;
    bool dry=false, force=false;
    Range segment{1,span};
    Frames samples, stills, tests;
    int animatic, batch, bounces, sky, volume, threads;
    Args tracing(int spp) const {
        return {"--spp",to_string(spp),"--batch",to_string(batch),"--bounces",to_string(bounces),
                "--sky-spp",to_string(sky),"--volume-steps",to_string(volume),"--raw-mix",raw};
    }
};
string trim(const string& s) {
    auto i=s.find_first_not_of(" \t\r");
    return i==string::npos ? "" : s.substr(i,s.find_last_not_of(" \t\r")-i+1);
}
Options parse(int argc, char** argv) {
    Options o;
    o.bin=fs::absolute(argv[0]).parent_path();
#ifdef __linux__
    o.bin=fs::read_symlink("/proc/self/exe").parent_path();
#endif
    Fields fields, overrides;
    string selection;
    for (int i=1;i<argc;++i) {
        string key=argv[i];
        auto val=[&]() -> string {
            require(++i<argc && *argv[i],"missing value for "+key);
            return argv[i];
        };
        if (key=="--help" || key=="-h") { help(); std::exit(0); }
        else if (key=="--out") o.root=val();
        else if (key=="--settings") o.settings=val();
        else if (key=="--dry-run") o.dry=true;
        else if (key=="--force") o.force=true;
        else if (key=="--frames") selection=val();
        else if (key=="--segment" || key=="--audio" || key=="--sheet" || key=="--finish" ||
                 key=="--animatic" || key=="--lookdev" || key=="--profile") {
            require(o.mode=="all","choose only one mode");
            o.mode=key.substr(2);
            if (o.mode=="segment") {
                o.segment.first=number(val(),1,frames,"first");
                o.segment.last=number(val(),o.segment.first,frames,"last");
            }
        } else {
            require(key.starts_with("--"),"unexpected argument "+key);
            require(overrides.emplace(key.substr(2),val()).second,"duplicate "+key);
        }
    }
    o.root=fs::absolute(o.root);
    if (o.settings.empty()) {
        o.settings="src/film.settings";
        if (!fs::is_regular_file(o.settings)) o.settings=o.bin.parent_path()/"src/film.settings";
    }
    std::ifstream file(o.settings);
    require(file.good(),"cannot read "+o.settings.string()+" (use --settings PATH)");
    for (string line;std::getline(file,line);) {
        line=trim(line.substr(0,line.find('#')));
        if (line.empty()) continue;
        auto pos=line.find('=');
        require(pos!=string::npos,"expected key=value in "+line);
        string key=trim(line.substr(0,pos));
        require(fields.emplace(key,trim(line.substr(pos+1))).second,"duplicate key "+key);
    }
    require(file.eof(),"error reading "+o.settings.string());
    for (const auto& [key,value]:overrides) {
        require(fields.contains(key),"unknown option --"+key);
        fields[key]=value;
    }
    if (!selection.empty()) {
        require(o.mode=="profile" || o.mode=="lookdev","--frames requires --lookdev or --profile");
        fields[o.mode]=selection;
    }
    auto get=[&](const string& key) {
        auto item=fields.extract(key);
        require(!item.empty(),"missing setting "+key);
        return item.mapped();
    };
    o.stills=selections(get("lookdev"),8,"lookdev");
    o.tests=selections(get("profile"),20,"profile");
    o.samples=numbers(get("spp"),65536,"spp");
    if (o.samples.size()==1) o.samples=Frames(8,o.samples.front());
    require(o.samples.size()==8,"--spp requires one value or eight values");
    o.animatic=number(get("animatic-spp"),1,65536,"animatic-spp");
    o.batch=number(get("batch"),1,65536,"batch");
    o.bounces=number(get("bounces"),1,32,"bounces");
    o.sky=number(get("sky-spp"),1,16,"sky-spp");
    o.volume=number(get("volume-steps"),0,64,"volume-steps");
    o.threads=number(get("threads"),1,64,"threads");
    o.raw=get("raw-mix");
    size_t end;
    double raw=std::stod(o.raw,&end);
    require(std::isfinite(raw) && raw>=0 && raw<=1 && end==o.raw.size(),"--raw-mix must be in [0,1]");
    if (!fields.empty()) throw std::runtime_error("unknown setting "+fields.begin()->first);
    return o;
}

// All child programs inherit stderr. Only the renderer's RGB stream, the
// encoder's input, and the probe's small text report need redirection.
void checked(int code, const string& message) {
    if (code) throw std::system_error(code,std::generic_category(),message);
}
struct Fd {
    int fd;
    explicit Fd(int value):fd(value) {}
    Fd(const Fd&)=delete;
    ~Fd() { close(); }
    void close() { if (fd>=0) { ::close(fd); fd=-1; } }
};
class Child {
    pid_t pid=-1;
    string name;
public:
    Child(const Args& args,bool dry,int input=-1,int output=-1):name(args.front()) {
        if (name!="ffprobe") {
            std::cerr<<"RUN";
            for (const auto& arg:args) std::cerr<<" "<<std::quoted(arg);
            std::cerr<<'\n';
        }
        if (dry) return;
        std::vector<char*> cmd;
        for (auto& arg:args) cmd.push_back(const_cast<char*>(arg.c_str()));
        cmd.push_back(nullptr);
        posix_spawn_file_actions_t actions;
        checked(posix_spawn_file_actions_init(&actions),"spawn setup");
        int rc=0;
        if (input>=0) rc=posix_spawn_file_actions_adddup2(&actions,input,STDIN_FILENO);
        if (!rc && output>=0) rc=posix_spawn_file_actions_adddup2(&actions,output,STDOUT_FILENO);
        if (!rc) rc=posix_spawnp(&pid,name.c_str(),&actions,nullptr,cmd.data(),environ);
        posix_spawn_file_actions_destroy(&actions);
        checked(rc,"cannot start "+name);
    }
    Child(const Child&)=delete;
    void wait() {
        if (pid<0) return;
        int status;
        while (waitpid(pid,&status,0)<0) if (errno!=EINTR) checked(errno,"wait for "+name);
        pid=-1;
        if (WIFSIGNALED(status))
            throw std::runtime_error(name+" killed by signal "+to_string(WTERMSIG(status)));
        require(WIFEXITED(status) && WEXITSTATUS(status)==0,name+" failed, status "+to_string(status>>8));
    }
    ~Child() {
        if (pid>0) {
            kill(pid,SIGKILL);
            while (waitpid(pid,nullptr,0)<0 && errno==EINTR) {}
        }
    }
};

// Each invocation gets its own staging area on the destination filesystem.
// A killed launcher may leave a directory here. Such files are never inputs.
struct Work {
    fs::path dir;
    explicit Work(const Options& o) {
        if (o.dry) { dir=o.root/".plan"; return; }
        fs::create_directories(o.root);
        string pattern=(o.root/".work-XXXXXX").string();
        if (!mkdtemp(pattern.data())) checked(errno,"create work directory");
        dir=pattern;
    }
    Work(const Work&)=delete;
    ~Work() {
        if (dir.filename()==".plan") return;
        std::error_code ec;
        fs::remove_all(dir,ec);
        if (ec) std::cerr<<"cleanup "<<dir<<" failed: "<<ec.message()<<'\n';
    }
};
string contents(const fs::path& file) {
    std::ifstream input(file);
    require(input.good(),"cannot open "+file.string());
    std::ostringstream out;
    out<<input.rdbuf();
    return out.str();
}
void write(const fs::path& file,const string& text) {
    std::ofstream output(file);
    output<<text;
    output.close();
    require(output.good(),"cannot write "+file.string());
}
void verifyPng(const fs::path& path,int width,int height) {
    std::ifstream f(path,std::ios::binary);
    unsigned char header[24]{}, tail[12]{};
    f.read(reinterpret_cast<char*>(header),sizeof(header));
    f.seekg(-12,std::ios::end);
    f.read(reinterpret_cast<char*>(tail),sizeof(tail));
    auto match=[](unsigned char* p,int n) {
        return !p[0] && !p[1] && p[2]==n/256 && p[3]==n%256;
    };
    require(f.good() && string(reinterpret_cast<char*>(header),8)=="\x89PNG\r\n\x1a\n" &&
            match(header+16,width) && match(header+20,height) &&
            string(reinterpret_cast<char*>(tail+4),8)=="IEND\xae\x42\x60\x82",
            "wrong size, missing or incomplete PNG "+path.string());
}

// Count packets, never decode or reprocess the video at assembly time.
// MP4 timescale 30 makes each video tick one frame. The muxed sound is
// measured in sample pairs after the AAC priming edit.
void verify(const fs::path& path,const Work& work,int width=0,int count=0,bool sound=true) {
    auto report=work.dir/"probe.txt";
    Fd out(open(report.c_str(),O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0600));
    if (out.fd<0) checked(errno,"create probe report");
    Child({"ffprobe","-v","error","-count_packets","-show_entries",
           "stream=codec_type,codec_name,profile,width,height,pix_fmt,color_space,color_transfer,"
           "color_primaries,color_range,avg_frame_rate,time_base,start_pts,duration_ts,nb_read_packets,"
           "sample_rate,channels",path},false,-1,out.fd).wait();
    out.close();
    std::ifstream probe(report);
    Fields fields;
    int videos=0,audios=0;
    auto expect=[&](const string& key,const string& value) {
        require(fields[key]==value,path.string()+" expected "+key+"="+value+", got '"+fields[key]+"'");
    };
    for (string line;std::getline(probe,line);) {
        if (line=="[STREAM]") fields.clear();
        else if (line=="[/STREAM]") {
            if (fields["codec_type"]=="video") {
                ++videos;
                expect("codec_name","h264");
                expect("profile","High");
                expect("width",to_string(width));
                expect("height",to_string(width*9/16));
                expect("pix_fmt","yuv420p");
                expect("color_space","bt709");
                expect("color_primaries","bt709");
                expect("color_transfer","bt709");
                expect("color_range","tv");
                expect("avg_frame_rate","30/1");
                expect("start_pts","0");
                expect("time_base","1/30");
                expect("duration_ts",to_string(count));
                expect("nb_read_packets",to_string(count));
            } else {
                ++audios;
                expect("codec_type","audio");
                expect("codec_name",width?"aac":"pcm_s16le");
                expect("sample_rate","48000");
                expect("channels","2");
                expect("time_base","1/48000");
                expect("duration_ts","3600000");
                if (width) expect("start_pts","0");
            }
        } else if (auto pos=line.find('=');pos!=string::npos) {
            fields[line.substr(0,pos)]=line.substr(pos+1);
        }
    }
    require(videos==int(width!=0) && audios==int(sound),"stream count mismatch "+path.string());
}

void append(Args& cmd,const Args& extra) { cmd.insert(cmd.end(),extra.begin(),extra.end()); }
Args ffmpeg() { return {"ffmpeg","-hide_banner","-loglevel","warning","-nostdin","-nostats","-xerror","-y"}; }
void includeSound(Args& cmd) {
    append(cmd,{"-map","1:a:0","-c:a","aac","-b:a","256k","-ar","48000","-ac","2"});
}
void output(Args& cmd,const fs::path& path) {
    append(cmd,{"-video_track_timescale","30","-movflags","+faststart",path});
}
string convert(int width) {
    return "scale="+to_string(width)+":"+to_string(width*9/16)+
           ":flags=lanczos+accurate_rnd:in_range=full:out_range=tv:out_color_matrix=bt709,"
           "format=yuv420p,setsar=1";
}
Args encoder(const Options& o,const Work& work,Range range,bool preview) {
    auto cmd=ffmpeg();
    string threads=to_string(o.threads);
    append(cmd,{"-filter_complex_threads",threads,"-f","rawvideo","-pix_fmt","rgb24","-video_size",
                preview?"960x540":"3840x2160","-framerate","30","-i","pipe:0"});
    if (preview) {
        append(cmd,{"-i",o.root/"mix.wav","-filter_complex","[0:v]"+convert(960)+"[main]"});
    } else {
        append(cmd,{"-filter_complex","[0:v]split=2[x][y];[x]"+convert(3840)+"[main];[y]"+convert(1920)+"[hd]"});
    }
    // Independent IDRs and no B-frame reordering also cover a one-frame repair
    // followed by a normal span. Input and output share exact 30 fps timestamps.
    for (bool hd:{false,true}) {
        append(cmd,{"-map",hd?"[hd]":"[main]","-c:v","libx264","-preset","fast","-threads:v",threads,
                    "-profile:v","high","-pix_fmt","yuv420p","-color_range","tv","-colorspace","bt709",
                    "-color_primaries","bt709","-color_trc","bt709","-g","75","-bf","0","-flags","+cgop",
                    "-x264-params","open-gop=0","-crf",hd||preview?"15":"12"});
        if (preview) includeSound(cmd);
        output(cmd,work.dir/(preview?"animatic.mp4":range.movie(hd)));
        if (preview) break;
    }
    return cmd;
}

struct Film {
    const Options& o;
    Work work{o};
    fs::path segments=o.root/"segments", mix=o.root/"mix.wav";

    void publish(const fs::path& relative) const {
        if (o.dry) return;
        fs::create_directories((o.root/relative).parent_path());
        fs::rename(work.dir/relative,o.root/relative);
    }
    void audio() const {
        const auto t=Clock::now();
        Child({o.bin/"lantern_audio",work.dir/"mix.wav"},o.dry).wait();
        if (!o.dry) verify(work.dir/"mix.wav",work);
        publish("mix.wav");
        std::cerr<<"AUDIO elapsed="<<seconds(t)<<'\n';
    }
    void sheet() const {
        const auto t=Clock::now();
        Child({o.bin/"lantern_sheet",o.root/"stills",work.dir/"contact_sheet.jpg"},o.dry).wait();
        publish("contact_sheet.jpg");
        std::cerr<<"SHEET elapsed="<<seconds(t)<<'\n';
    }

    // Adjacent selections share a renderer as long as their settings match.
    // Every invocation uses absolute frame IDs, even when a segment crosses a cut.
    void render(const Frames& list,const string& folder,int fd,bool clay=false) const {
        bool preview=folder=="preview";
        auto samples=[&](int frame) {return preview?o.animatic:o.samples[beat(frame)];};
        for (auto begin=list.begin();begin!=list.end();) {
            const auto t=Clock::now();
            int spp=samples(*begin);
            auto end=std::find_if(begin,list.end(),[&](int f){return samples(f)!=spp;});
            Args cmd={o.bin/"lantern","--out",work.dir/folder,
                      "--width",preview?"960":"3840","--height",preview?"540":"2160"};
            append(cmd,o.tracing(spp));
            if (*(end-1)-*begin+1==end-begin)
                append(cmd,{"--first",to_string(*begin),"--last",to_string(*(end-1))});
            else append(cmd,{"--frames",csv(Frames(begin,end))});
            if (clay) cmd.push_back("--clay");
            if (fd>=0) {
                cmd.push_back("--pipe");
                if (folder!="profile") append(cmd,{"--every","30"});
            }
            Child(cmd,o.dry,-1,fd).wait();
            std::cerr<<"RENDER first="<<*begin<<" last="<<*(end-1)<<" count="<<end-begin
                     <<" spp="<<spp<<" clay="<<int(clay)<<" elapsed="<<seconds(t)<<'\n';
            begin=end;
        }
    }
    void profile() const {
        Fd sink(open("/dev/null",O_WRONLY|O_CLOEXEC));
        if (sink.fd<0) checked(errno,"open /dev/null");
        render(o.tests,"profile",sink.fd);
    }
    void lookdev() const {
        for (bool clay:{false,true}) {
            string folder=clay?"lookdev/clay":"lookdev/color";
            render(o.stills,folder,-1,clay);
            if (!o.dry)
                for (int f:o.stills) verifyPng(work.dir/folder/png(f),3840,2160);
        }
        for (auto folder:{"lookdev/color","lookdev/clay"})
            for (int f:o.stills) publish(fs::path(folder)/png(f));
    }

    Frames stills(Range r) const {
        Frames result;
        for (int i=r.first;i<=r.last;++i) if ((i-1)%30==0) result.push_back(i);
        return result;
    }
    void stream(Range r,bool preview) const {
        int handles[2];
        if (pipe(handles)<0) checked(errno,"open RGB pipe");
        Fd rx(handles[0]),tx(handles[1]);
        for (int fd:handles)
            if (fcntl(fd,F_SETFD,FD_CLOEXEC)<0) checked(errno,"set close-on-exec");
        // The launcher holds the write end between renderers. Only closing
        // the final copy signals end-of-stream. Never spool a raw frame.
        Child ff(encoder(o,work,r,preview),o.dry,rx.fd);
        rx.close();
        Frames list(r.count());
        std::iota(list.begin(),list.end(),r.first);
        const string folder=preview?"preview":"stills";
        render(list,folder,tx.fd);
        tx.close();
        ff.wait();
        if (o.dry) return;
        if (preview) verify(work.dir/"animatic.mp4",work,960,frames);
        else verifyPair(work.dir,r);
        for (int f:stills(r)) verifyPng(work.dir/folder/png(f),preview?960:3840,preview?540:2160);
    }
    void animatic() const {
        audio();
        Range full{1,frames};
        stream(full,true);
        for (int f:stills(full)) publish(fs::path("preview")/png(f));
        publish("animatic.mp4");
    }

    string record(const fs::path& dir,Range r) const {
        std::ostringstream text;
        text<<"format=lantern-v1\nfirst="<<r.first<<"\nlast="<<r.last<<"\nspp="<<csv(o.samples)
            <<"\nbatch="<<o.batch<<"\nbounces="<<o.bounces<<"\nsky-spp="<<o.sky
            <<"\nvolume-steps="<<o.volume<<"\nraw-mix="<<o.raw<<"\nthreads="<<o.threads
            <<"\ncrf=12,15\nbytes_4k="<<fs::file_size(dir/r.movie(false))
            <<"\nbytes_1080p="<<fs::file_size(dir/r.movie(true))<<"\n";
        return text.str();
    }
    void verifyPair(const fs::path& dir,Range r) const {
        verify(dir/r.movie(false),work,3840,r.count(),false);
        verify(dir/r.movie(true),work,1920,r.count(),false);
    }
    void checkRecord(Range r) const {
        require(contents(segments/r.done())==record(segments,r),
                "settings or sizes changed for "+r.name()+" (check settings, transfer, or use --force to render again)");
        verifyPair(segments,r);
    }
    std::vector<Range> completed() const {
        std::vector<Range> result;
        if (!fs::is_directory(segments)) return result;
        for (const auto& item:fs::directory_iterator(segments)) {
            if (item.path().extension()!=".done") continue;
            string s=item.path().stem().string();
            require(s.size()==9 && s[4]=='-',"bad segment name "+s);
            int first=number(s.substr(0,4),1,frames,s);
            result.push_back({first,number(s.substr(5),first,frames,s)});
        }
        std::sort(result.begin(),result.end(),[](Range a,Range b){return a.first<b.first;});
        return result;
    }
    void segment(Range r) const {
        auto t=Clock::now();
        if (!o.dry) for (auto prior:completed()) {
            if (prior.last<r.first || prior.first>r.last) continue;
            require(prior.name()==r.name(),"overlapping spans "+prior.name()+" and "+r.name());
            if (!o.force) {
                checkRecord(r);
                for (int f:stills(r)) verifyPng(o.root/"stills"/png(f),3840,2160);
                std::cerr<<"REUSE span="<<r.name()<<" elapsed="<<seconds(t)<<'\n';
                return;
            }
        }
        stream(r,false);
        if (!o.dry) {
            write(work.dir/r.done(),record(work.dir,r));
            fs::create_directories(segments);
            fs::remove(segments/r.done()); // invalidate an older version only at commit
            for (bool hd:{false,true}) fs::rename(work.dir/r.movie(hd),segments/r.movie(hd));
            for (int f:stills(r)) publish(fs::path("stills")/png(f));
            fs::rename(work.dir/r.done(),segments/r.done());
        }
        std::cerr<<"SEGMENT span="<<r.name()<<" frames="<<r.count()<<" elapsed="<<seconds(t)<<'\n';
    }

    void finish() const {
        auto t=Clock::now();
        auto spans=o.dry && o.mode=="all" ? std::vector<Range>{} : completed();
        if (o.dry && spans.empty()) {
            for (int i=1;i<=frames;i+=span) spans.push_back({i,i+span-1});
        }
        int expected=1;
        for (auto r:spans) {
            require(r.first==expected,"gap or overlap before "+r.name()+", expected frame "+to_string(expected));
            expected=r.last+1;
        }
        require(expected==frames+1,"missing final span beginning at "+to_string(expected));
        if (!o.dry) {
            verify(mix,work);
            for (auto r:spans) checkRecord(r);
        }
        for (bool hd:{false,true}) {
            auto manifest=work.dir/"concat.ffconcat";
            // All names below are generated from checked integers. No caller
            // path is ever interpolated into the concat demuxer's syntax.
            std::ostringstream list;
            list<<"ffconcat version 1.0\n"<<std::fixed<<std::setprecision(6);
            // Compute offsets from frame counts, avoiding accumulated
            // millisecond rounding if several spans end between seconds.
            for (auto r:spans)
                list<<"file ../segments/"<<r.movie(hd)<<"\nduration "<<r.count()/30.0<<'\n';
            if (!o.dry) write(manifest,list.str());
            auto cmd=ffmpeg();
            append(cmd,{"-f","concat","-safe","0","-i",manifest,"-i",mix,"-map","0:v:0","-c:v","copy"});
            includeSound(cmd);
            auto path=work.dir/(hd?"lantern_1080p.mp4":"lantern_4k.mp4");
            output(cmd,path);
            Child(cmd,o.dry).wait();
            if (!o.dry) verify(path,work,hd?1920:3840,frames);
        }
        publish("lantern_4k.mp4");
        publish("lantern_1080p.mp4");
        std::cerr<<"MUX frames="<<frames<<" spans="<<spans.size()<<" elapsed="<<seconds(t)<<'\n';
    }

    void run() const {
        auto start=Clock::now();
        std::cerr<<"FILM task="<<o.mode<<" dry="<<int(o.dry)<<" out="<<o.root<<" settings="<<o.settings
                 <<" spp="<<csv(o.samples)<<" batch="<<o.batch<<" bounces="<<o.bounces
                 <<" sky_spp="<<o.sky<<" volume_steps="<<o.volume<<" raw_mix="<<o.raw
                 <<" animatic_spp="<<o.animatic<<" threads="<<o.threads<<'\n';
        if (o.mode=="all" || o.mode=="lookdev") lookdev();
        if (o.mode=="all" || o.mode=="audio") audio();
        if (o.mode=="all") for (int i=1;i<=frames;i+=span) segment({i,i+span-1});
        if (o.mode=="segment") segment(o.segment);
        if (o.mode=="all" || o.mode=="sheet") sheet();
        if (o.mode=="all" || o.mode=="finish") finish();
        if (o.mode=="animatic") animatic();
        if (o.mode=="profile") profile();
        std::cerr<<"FILM_COMPLETE task="<<o.mode<<" dry="<<int(o.dry)<<" elapsed="<<seconds(start)<<'\n';
    }
};
} // namespace

int main(int argc,char** argv) {
    try {
        const auto options=parse(argc,argv);
        Film{options}.run();
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"FILM ERROR: "<<e.what()<<'\n';
        return 1;
    }
}
