// Compile from game/. The film remains immutable and its main is never called.
#define main lantern_offline_main
#include "../../../src/audio.cpp"
#undef main

namespace {
using std::string;
constexpr auto root = "public/cargo/audio/";
constexpr int hz = rate / 2;
using Wav = vector<int16_t>;

// 2:1 decimation. The 9.9 kHz corner leaves the entire mask passband intact.
// Use a circular extension for loops and zero extension elsewhere.
Track decimate(const Track& src, bool loop) {
    constexpr int width = 40;
    std::array<double, 2*width+1> kernel{};
    double sum = 0;
    for (int i=-width;i<=width;i++) {
        const double w=tau*i/(2*width), x=tau*i*9900/rate;
        double h=(.42+.5*std::cos(w)+.08*std::cos(2*w))*(i?sin(x)/x:1.);
        sum+=h;
        kernel[i+width]=h;
    }
    for(auto& h:kernel)h/=sum;
    int n=int(src.size());
    Track out(n/2);
    for(int i=0;i<n-1;i+=2)for(int j=-width;j<=width;j++) {
        int k=i+j;
        if (k<0||k>=n) {
            if(!loop)continue;
            k=k<0?k+n:k-n;
        }
        auto s=src[k]; auto& v=out[i/2];
        double a=kernel[j+width];
        v.l+=s.l*a; v.r+=s.r*a;
    }
    return out;
}

// Overlap the final and initial material at constant power. Cut well inside
// both the fade-in and fade-out of each longer fan, motor or gas stem.
Track seam(const Track& src,int first,int size,int blend) {
    if(first<0||size<=0||blend<0||blend>size||first+size+blend>int(src.size()))
        throw std::out_of_range("stem window");
    Track out(src.begin()+first,src.begin()+first+size);
    if(blend)for(int i=0;i<blend;i++){
        double a=.25*tau*ease(0,blend,i);
        auto& s=out[i]; auto v=src[first+size+i];
        s={s.l*sin(a)+v.l*std::cos(a),s.r*sin(a)+v.r*std::cos(a)};
    }
    return out;
}

struct Bank {
    string name;
    int channels;
    Wav data{};
    Rng rng{0xb73a2d19};
    void put(const string& title,const Mix& m,double from=0,double length=0,double blend=0) {
        auto take=seam(m.dry,samples(from),length?samples(length):int(m.dry.size()),samples(blend));
        auto audio=decimate(take,blend>0);
        double peak=0,energy=0,maxEnergy=0;
        constexpr size_t window=hz/25;
        auto square=[this](Stereo s){ return s.l*s.l+(channels==1?0:s.r*s.r); };
        for(size_t i=0;i<audio.size();i++) {
            auto s=audio[i];
            peak=std::max({peak,std::abs(s.l),std::abs(s.r)});
            energy+=square(s);
            if(i>=window)energy-=square(audio[i-window]);
            maxEnergy=std::max(energy,maxEnergy);
        }
        bool ir=title=="cabin";
        if(peak<1e-7 || !std::isfinite(peak))throw std::runtime_error(title);
        // Leave 2 dB for inter-sample peaks. Store the reciprocal 40 ms RMS
        // (both ears) so runtime gain is in the film's original fader units.
        double g=ir?1:.79/peak;
        double trim=ir?1:1/(g*sqrt(maxEnergy/window));
        std::cout<<"  "<<title<<": ['"<<name<<"', "<<data.size()/channels<<", "
                 <<audio.size()<<", "<<std::setprecision(7)<<trim<<"],\n";
        auto pcm=[&](double x) {
            double y=std::round(x*32768*g+rng.next()-rng.next());
            if(!(y>=-32768 && y<=32767)) throw std::runtime_error(title);
            data.push_back(int16_t(y));
        };
        for(auto s:audio) {
            pcm(s.l);
            if(channels==2)pcm(s.r);
        }
    }
    void write() {
        std::ofstream f(root+name+".wav",std::ios::binary|std::ios::trunc);
        f.exceptions(std::ios::badbit|std::ios::failbit);
        auto small=[&](int v){f.put(v&255);f.put(v>>8&255);};
        auto word=[&](int v){small(v);small(v>>16);};
        f.write("RIFF",4); word(36+2*data.size()); f.write("WAVEfmt ",8);
        word(16); small(1); small(channels); word(hz); word(hz*channels*2);
        small(channels*2);small(16); f.write("data",4);word(data.size()*2);
        for(auto v:data)small(v);
        f.close();
        std::cerr<<name<<": "<<(44+2*data.size())<<" bytes\n";
    }
};

void helmet() {
    Bank bank{"suit",2};
    struct Cycle { int index; double in,out,tint; };
    // A subset of lifeSupport's performed takes. Jump to each voice's seed,
    // keeping the visor's near/far delays and individual pressure curves.
    for(auto [i,take,release,colour]:{
        Cycle{0,1.55,2.05,.94}, {1,1.57,2.43,1.03},{2,1.49,2.23,1.0},
        {4,1.37,1.77,1},{6,1.03,1.67,1.06},{7,1.19,1.56,.93},
        {9,1.11,1.57,1.11},{12,1.65,2.69,.98}}) {
        for(int j=0;j<2;j++) {
            double dur=j?release:take;
            Mix m(samples(dur));
            for(int k=0;k<2*i+j;k++)m.seed();
            breath(m,0,dur,-27,!j,colour);
            bank.put((j?"out":"in")+std::to_string(i),m);
        }
    }
    Mix air(samples(11.6));
    fan(air,0,11.6,-35.6,-.18,51.6,.79,.66,.85,0,0);
    fan(air,0,11.6,-39.1,.42,49.7,.62,.78,.73,0,0);
    bank.put("recirculator",air,.78,9.1,.72);
    {
        // tow() uses absolute cue times. Only the first two isolated pulses
        // fit this scratch track. There is no call to the film's master mix.
        Mix m(samples(70.6));
        tow(m);
        bank.put("thrust",m,at(2046),1.11);
        bank.put("return",m,at(2085),1.11);
        bank.put("coupling",m,at(2046)+.21,.41,.16);
    }
    bank.write();
}

void ventilation() {
    Bank bank{"vent",1};
    struct Fan { string name; double motor,tint,period; };
    int i=0;
    for(auto [name,motor,tint,period]:{
        Fan{"port",72.9,.96,6.35},{"starboard",38.6,1.63,7.09},
        {"duct",39.7,.75,6.84},{"grille",61.3,.82,6.21},
        {"power",46.5,1.45,7.25},{"relay",84.7,1.76,6.02},
        {"grow",37.1,1.45,7.63},{"drain",43.7,1.17,6.75},
        {"pump",69.3,1.94,5.7},{"glass",59.2,1.14,7.0}}) {
        Mix m(samples(period+2));
        for(int k=0;k<i;k++)m.seed();
        ++i;
        fan(m,0,period+2,-29,0,motor,tint);
        bank.put(name,m,.41,period,.86);
    }
    bank.write();
}

void hardware() {
    Bank bank{"gear",1};
    for(auto [type,name]:{std::pair{hull,"hull"},{steel,"steel"},{cast,"cast"},
                         {rail,"rail"},{rubber,"rubber"},{key,"button"},{pin,"pin"},{clasp,"clasp"}}) {
        Mix m(samples(6*surfaces[type].time));
        hit(m,type,0,-24,0,0);
        bank.put(name,m);
    }
    auto clip=[&](string id,double dur,auto call,double start=0,double len=0,double blend=0) {
        Mix m(samples(dur));call(m);bank.put(id,m,start,len,blend);
    };
    clip("spring",.44,[](Mix&m){catchSpring(m,.013,-19,0);});
    clip("sleeve",.51,[](Mix&m){rub(m,0,.51,-26,0,.81);});
    clip("cuff",.32,[](Mix&m){rub(m,0,.32,-27,0,1.34);});
    clip("flex",.69,[](Mix&m){strain(m,0,.69,-25,0,.69,.52);});
    clip("pull",.57,[](Mix&m){strain(m,0,.57,-25,0,1.23,.35);});
    clip("joint",1.96,[](Mix&m){strain(m,0,1.96,-25,0,1.18,.63);},.46,.61,.17);
    clip("feed",.73,[](Mix&m){gas(m,0,.73,-26,0,.74);});
    clip("jet",1.88,[](Mix&m){gas(m,0,1.88,-24,0,.56,true);},.23,1.13,.2);
    clip("mist",1.90,[](Mix&m){gas(m,0,1.90,-24,0,1.34,true);},.21,1.15,.25);
    clip("drop",.093,[](Mix&m){droplet(m,0,-31,0,1554);});
    clip("door",1.73,[](Mix&m){motor(m,0,1.73,-21.4,0,302,.44);});
    clip("slew",.8,[](Mix&m){motor(m,0,.8,-22.9,0,579,.43);});
    clip("tilt",.53,[](Mix&m){motor(m,0,.53,-28.7,0,423,.44);});
    clip("drive",3.8,[](Mix&m){motor(m,0,3.8,-23.2,0,278,.2);},.89,1.48,.31);
    clip("panel",.097,[](Mix&m){sounder(m,0,.056,-27.1,0,1275);});
    bank.write();
}

void sequences() {
    Bank bank{"bridge",2};
    auto take=[&](string name,double dur,auto perform) {
        Mix m(samples(dur));
        perform(m);
        m.reflections();
        bank.put(name,m);
    };
    take("mooring",1.72,[](Mix&m){
        hit(m,rubber,0,-19.7,-.085,.24,.79);
        hit(m,hull,.005,-15.4,.01,.37);
        hit(m,cast,.065,-24.7,.26,.52);
        for(double side:{-.32,.33}) {
            double t=side<0?.4:.7,scale=side<0?1.06:.94;
            motor(m,t-.3,.3,-25.2,side,321*scale,.28);
            hit(m,steel,t,-18.1,side,.43,scale);
            hit(m,hull,t+.013,-17.5,.5*side,.44,.94*scale);
            hit(m,clasp,t+.058,-23.1,-.42*side,.46,scale);
        }
    });
    take("seal",2.12,[](Mix&m){
        hit(m,clasp,0,-22.5,-.19,.47);
        gas(m,0,1.68,-19.7,-.11,.88,false,-.48);
        gas(m,.019,1.33,-22.2,.12,.83,false,.54);
        for(double side:{-1.,1.}) {
            motor(m,0,44./30,-24.2,.21*side,224+8*side,.37,.47*side);
            hit(m,cast,44./30+.014*side,-22.9,.64*side,.68,1+.09*side);
        }
    });
    take("raise",.95,[](Mix&m){
        rub(m,0,.69,-25.3,-.29,.84,.18);
        rub(m,.1,.48,-26.8,.45,1.07,-.16);
        hit(m,pin,.57,-30.7,-.43,.16,.66);
        hit(m,rubber,.58,-26.1,.21,.18,1.36);
    });
    take("confirm",1.47,[](Mix&m){
        hit(m,key,0,-19.9,.36,.16,1.06);
        hit(m,rubber,.002,-21.7,.31,.18,.93);
        hit(m,pin,.016,-27.3,.36,.23,.73);
        sounder(m,5./30,.085,-23.7,-.34,992);
        hit(m,key,.4,-25.9,.34,.16,1.33);
        rub(m,19./30,.43,-33.3,.39,1.21);
        sounder(m,25./30,.044,-24.2,-.34,1503);
        sounder(m,25./30+.094,.098,-23.8,-.34,1503);
    });
    // Stereo impulse response of the actual cross-wall and feedback network.
    // Two samples of input energy compensate for the 2:1 decimator.
    take("cabin",.63,[](Mix&m){m.send[0]={2,2};});
    bank.write();
}
}

int main() {
    fs::create_directories(root);
    std::cout<<"// Generated by buildtools/audio/export.cpp. Bank, first frame, frame count, gain at 0 dB.\n"
               "export const rate = "<<hz<<"\nexport const stems = {\n";
    hardware();
    sequences();
    helmet();
    ventilation();
    std::cout<<"} as const\n";
    for(auto id:{"collar","isolator","spool","breach","irrigate","track","nod","mitt"}) {
        string name=string(id)+".mp3";
        fs::copy_file("higgsfield/"+name,root+name,fs::copy_options::overwrite_existing);
    }
}
