// LANTERN • stereo mix. The clock is the cut, with frame one at the first PCM pair.
// All excitation, acoustics, dynamics and RIFF output are computed here.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using std::exp;
using std::sin;
using std::sqrt;
using std::vector;
constexpr int rate = 48000, perFrame = rate / 30, filmSamples = 2250 * perFrame;
static_assert(filmSamples == 3600000);
constexpr double tau = 2 * std::numbers::pi;
constexpr double at(double frame) { return (frame - 1) / 30; }
int samples(double sec) { return int(std::lround(rate * sec)); }
double amp(double dB) { return std::pow(10., dB / 20); }
double db(double x) { return 20 * std::log10(std::max(1e-12, x)); }
double unit(double x) { return std::clamp(x, 0., 1.); }
double ease(double a, double b, double t) {
    double x = unit((t-a)/(b-a));
    return x*x*(3-2*x);
}
double gate(double t, double dur, double rise, double fall) {
    return ease(0,rise,t)*ease(dur,dur-fall,t);
}

// A separate reproducible random stream per voice. Re-timing a voice leaves
// the samples of all subsequent voices unaffected.
struct Rng {
    uint32_t x;
    double next() {
        x ^= x<<13; x ^= x>>17; x ^= x<<5;
        return (x+.5)/4294967296.;
    }
    double uniform(double lo, double hi) { return lo+(hi-lo)*next(); }
    double noise() { return (next()-.5)*3.464101615; }
};

struct Pole {
    double k, y = 0;
    explicit Pole(double hz): k(1-exp(-tau*hz/rate)) {}
    double low(double x) { return y += k*(x-y); }
    double high(double x) { return x-low(x); }
};

// Constant-peak biquad band pass with unit RMS for white input. Smoothly
// retuning these small resonators gives the mask and the air their movement.
struct Band {
    double c{}, b{}, a{}, y1{}, y2{}, x1{}, x2{};
    Band(double hz, double q) { tune(hz,q); }
    void tune(double hz, double q) {
        double w=tau*hz/rate, alpha=sin(w)/(2*q);
        c=sqrt(alpha/(1+alpha));
        a=2*std::cos(w)/(1+alpha);
        b=(alpha-1)/(alpha+1);
    }
    double operator()(double x) {
        double y=c*(x-x2)+a*y1+b*y2;
        x2=x1; x1=x; y2=y1; y1=y;
        return y;
    }
};

struct Stereo { double l=0, r=0; };
using Track = vector<Stereo>;
using Mono = vector<float>;

// Cue gains refer to the loudest 40 ms of each source, summed energy of
// the ears. This lets a clip and a diffuse wash have comparable fader units.
double gainFor(const Mono& src, double dB) {
    double sum=0, mx=0;
    constexpr size_t width=rate/25;
    for(size_t i=0;i<src.size();i++) {
        sum+=double(src[i])*src[i];
        if(i>=width) sum-=double(src[i-width])*src[i-width];
        mx=std::max(mx,sum);
    }
    if(!(mx>1e-15)) throw std::runtime_error("inaudible audio source");
    return amp(dB)*sqrt(width/mx);
}

struct Mix {
    Track dry, send;
    Rng master{0x53435255u};
    explicit Mix(int frames): dry(frames),send(frames) {}
    Rng seed() { master.next(); return Rng{master.x}; }

    // Near ear first. A shadowed, slightly delayed far ear preserves the
    // centre of the bass. Positive azimuth is the operator's right.
    void place(const Mono& src,double start,double dB,double pan,double room=0,
               double sweep=0) {
        double g=gainFor(src,dB);
        int base=samples(start);
        Pole head(4250);
        int n=int(src.size());
        for(int i=0;i<n;i++) {
            int j=base+i;
            if(j<0 || j>=int(dry.size())) continue;
            double p=std::clamp(pan+sweep*ease(0,n,i),-.94,.94);
            double a=std::abs(p), d=22*a;
            int q=i-int(d);
            double x=g*src[i];
            double behind=q>0 ? g*std::lerp(double(src[q]),double(src[q-1]),d-int(d)):0;
            double far=std::lerp(behind,head.low(behind),a*.68);
            double l=(p>0?far:x)*sqrt(.5-.5*p);
            double r=(p<0?far:x)*sqrt(.5+.5*p);
            dry[j].l+=l; dry[j].r+=r;
            send[j].l+=room*l; send[j].r+=room*r;
        }
    }

    // A short shell response for sounds carried by the jaw seal and fabric.
    // These reflections stay attached to the listener when the set changes.
    void visor(const Mono& src,double t,double dB,double pan=0) {
        place(src,t,dB,pan);
        place(src,t+.00126,dB-16.8,-.58);
        place(src,t+.00203,dB-18.4,.57);
        place(src,t+.00567,dB-25.1,.26);
    }

    // Short cross-wall returns, then an eight-path orthogonal feedback
    // network. Different path lengths share the same low-frequency RT60.
    void reflections() {
        constexpr int delays[]={809,941,1151,1303,1567,1747,1999,2281};
        vector<double> lines[8];
        double damp[8]{}, decay[8]{};
        for(int k=0;k<8;k++) {
            lines[k].resize(delays[k]);
            decay[k]=std::pow(.001,delays[k]/(.62*rate)) / sqrt(8.);
        }
        Pole left(5600),right(5360);
        for(int i=0;i<int(dry.size());i++) {
            auto tap=[&](int n) { return i>=n?send[i-n]:Stereo{}; };
            Stereo a=tap(241),b=tap(367),c=tap(521),d=tap(803),e=tap(1207);
            double l=.35*a.r+.22*b.l-.18*c.r+.11*d.l+.09*e.r;
            double r=.32*b.l+.24*a.r+.21*c.l-.13*d.r+.08*e.l;
            double y[8];
            for(int k=0;k<8;k++) {
                double v=lines[k][i%delays[k]];
                damp[k]+=.38*(v-damp[k]);
                y[k]=damp[k];
            }
            l+=.155*(y[0]+y[3]-y[5]+y[6]);
            r+=.155*(y[1]-y[2]+y[4]+y[7]);
            for(int step=1;step<8;step*=2) {
                for(int k=0;k<8;k++) if(!(k&step)) {
                    double x=y[k], z=y[k+step];
                    y[k]=x+z; y[k+step]=x-z;
                }
            }
            for(int k=0;k<8;k++) {
                double feed=(k&1 ? c.r : c.l)*(k&2 ? -.86 : .86);
                lines[k][i%delays[k]]=feed+y[k]*decay[k];
            }
            dry[i].l+=left.low(l);
            dry[i].r+=right.low(r);
        }
        Track{}.swap(send);
    }
};

// Air first passes a constriction, then the helmet. The two directions of
// flow have different formants, pressure curves and reed behaviour.
void breath(Mix& m,double start,double dur,double level,bool in,double colour) {
    auto r=m.seed();
    Band throat(in?530:365,2.6),mouth(in?1360:810,2.25),nasal(2420,3.7);
    Band cloth(3760,1.05),chest(184,2.8),reed(658,6);
    Pole slow(6), fast(37), mask(in?4650:3120), blow(1270);
    double offset=r.uniform(0,tau), timing=r.uniform(.28,.44);
    double onset=r.uniform(.15,.27), coast=r.uniform(.29,.43);
    double part=r.uniform(.31,.69), catchDepth=r.uniform(.09,.32);
    Mono src(samples(dur));
    for(int i=0;i<int(src.size());i++) {
        double t=double(i)/rate,u=t/dur, swell=sin(.5*tau*u);
        double take=ease(0,timing,u), release=ease(.66,1,u);
        double curve=in? .59+.31*take-.24*release : 1.18-.78*u;
        double flutter=slow.low(r.noise())*4.2+fast.low(r.noise())*.84;
        double catchAtLip=1-catchDepth*exp(-190*(u-part)*(u-part));
        double pressure=curve*gate(u,1,in?onset:onset*.54,in?.28:coast)*catchAtLip;
        if((i&31)==0) {
            throat.tune(colour*(in?370+224*take:475-178*u),2.65);
            mouth.tune(colour*(in?1140+344*swell:915-235*u),2.16);
            nasal.tune(colour*(in?2240+488*u:1900+318*swell),3.0);
        }
        double air=r.noise(),body=r.noise();
        double x=.56*throat(air)+.32*mouth(air)+.34*chest(body);
        x+=(in?.27:.15)*nasal(air)+(.07+.09*swell)*cloth(r.noise());
        double valve=reed(body)*(.16+.06*sin(t*52+offset))*ease(.19,0,u);
        x=mask.low(x+.22*blow.low(body)+valve);
        src[i]=float(pressure*x*std::clamp(1+flutter+.054*sin(11*t+offset),.44,1.65));
    }
    m.visor(src,start,level,in?-.03:.025);
}

enum Material { hull, steel, cast, rail, rubber, key, pin, clasp };
struct Contact {
    double base, time, grit, bite;
    std::array<double,6> weight;
};
// Modes stand for the loaded body, face, rim and three smaller fittings.
// Time is the e-folding time of the first mode. Each higher mode loses
// energy faster. The contact patch supplies a much shorter noise impulse.
constexpr Contact surfaces[]={
    { 54,.137, 319,.30,{1,.71,.45,.27,.16,.10}}, // pressure hull
    {151,.085,2420,.83,{.8,.78,.55,.44,.30,.23}}, // locking nose
    {104,.067,1380,.65,{1,.68,.55,.24,.19,.10}}, // carriage, gearbox
    {233,.123,1640,.39,{.8,.98,.43,.29,.12,.08}}, // handrail
    {128,.034, 693,.52,{1,.66,.36,.11,.04,.01}}, // rubber
    {412,.016,3200,.98,{1,.91,.85,.42,.24,.10}}, // sprung key
    {582,.025,4100,.62,{.55,.88,.76,.59,.27,.18}}, // retaining pin
    {218,.043,2120,.66,{1,.85,.69,.51,.43,.20}}  // release
};
void hit(Mix& m,Material material,double start,double dB,double pan,double room,
         double pitch=1) {
    const auto& s=surfaces[material];
    auto r=m.seed();
    double dur=6*s.time;
    Mono src(samples(dur));
    double f0=s.base*pitch*r.uniform(.97,1.03);
    constexpr double modes[]={1,1.736,2.891,4.34,7.673,11.27};
    for(int k=0;k<6;k++) {
        double freq=f0*modes[k]*r.uniform(.972,1.028);
        double time=s.time*r.uniform(.78,1.18)/(1+.24*k);
        double decay=exp(-1/(time*rate));
        double w=tau*freq/rate, x=0, y=-sin(w), a=2*std::cos(w);
        double gain=s.weight[k]*r.uniform(.84,1.16);
        for(auto& v:src) {
            double z=a*x-y;
            v+=float(gain*z);
            gain*=decay;
            y=x; x=z;
        }
    }
    Band body(s.grit*pitch,.83),edge(1.67*s.grit*pitch,1.42);
    double grit=s.bite,decay=exp(-1/(rate*s.time*.235));
    for(int i=0;i<int(src.size());i++) {
        double n=r.noise(),t=double(i)/rate;
        double x=src[i]+grit*(body(n)+.38*edge(n));
        src[i]=float(x*gate(t,dur,.00029,.014));
        grit*=decay;
    }
    m.place(src,start,dB,pan,room);
}

void catchSpring(Mix& m,double t,double db,double pan,double scale=1) {
    hit(m,pin,t-.013,db-8.1,pan,.29,1.14*scale);
    hit(m,clasp,t,db,pan,.57,scale);
    hit(m,cast,t+.009,db-3.3,pan,.39,scale);
    hit(m,pin,t+.043,db-11,pan,.36,.79*scale);
}

// The crest of one fold tends to excite the next. Random spacing and the
// fine-grained noise floor keep cloth distinct from a powered movement.
void rub(Mix& m,double t,double dur,double dB,double pan,double pitch=1,
         double sweep=0) {
    auto r=m.seed();
    Band cotton(575*pitch,1.25),weave(2364*pitch,1.05),shell(207*pitch,1.63);
    Mono src(samples(dur));
    double bump=0,fall=exp(-1/(.009*rate));
    double phase=r.uniform(0,tau);
    for(int i=0;i<int(src.size());i++) {
        double u=double(i)/src.size();
        if(r.next()<.00123) bump=r.uniform(.26,1.25);
        bump*=fall;
        double force=gate(u,1,.25,.34)*(.63+.27*sin(10.1*u+phase)+bump);
        double x=r.noise();
        src[i]=float(force*(.69*cotton(x)+.57*shell(x)+(.37+bump*.18)*weave(x)));
    }
    m.place(src,t,dB,pan,.093,sweep);
}

// Stick-slip: a sequence of shortening then lengthening releases drives
// two coupled resonances. No fixed loop or periodic sample buffer.
void strain(Mix& m,double t,double dur,double dB,double pan,double pitch,double room) {
    auto r=m.seed();
    Band skin(278*pitch,11),rib(128*pitch,9),wire(790*pitch,19),bite(1190*pitch,3);
    Mono src(samples(dur));
    double next=0,strike=0,slip=.97;
    for(int i=0;i<int(src.size());i++) {
        double u=double(i)/src.size();
        if(i>=next) {
            next+=rate*r.uniform(.68,1.35)/(pitch*(19+62*sin(.5*tau*u)));
            strike=r.uniform(.5,1.32);
            slip=r.uniform(.942,.987);
        }
        if(!(i&63)) skin.tune(pitch*(244+91*sin(.5*tau*u)),13);
        strike*=slip;
        double v=(strike+.018)*r.noise();
        double x=.68*rib(v)+skin(v)+.38*wire(v)+.19*bite(v);
        src[i]=float(x*gate(u,1,.2,.35));
    }
    m.place(src,t,dB,pan,room);
}

// Positive-displacement drive. Rotor, commutator, reduction gears and
// bearings all respond to the same instantaneous speed. "run" is the
// fraction of the travel spent accelerating (also the braking fraction).
void motor(Mix& m,double start,double dur,double dB,double pan,double peak,
           double run,double sweep=0,double arrive=0) {
    auto r=m.seed();
    Band axle(.39*peak,2.2), vent(peak*1.22,1.42),gear(peak*3.3,2.15);
    Pole load(11);
    double rotor=r.uniform(0,tau),speedVariation=r.uniform(1.4,2.2);
    Mono src(samples(dur));
    for(int i=0;i<int(src.size());i++) {
        double t=double(i)/rate,u=t/dur;
        double rpm=std::min({u/run,(1-u)/run,1.});
        double modulation=load.low(r.noise());
        double w=peak*(.14+.86*rpm)*(1+.012*sin(tau*speedVariation*t)+.13*modulation);
        rotor+=tau*w/(6*rate);
        double turn=rotor+.026*sin(2*rotor);
        double shaft=.36*sin(turn)+.25*sin(2*turn+.2);
        double mesh=.56*sin(6*turn)+.26*sin(12*turn+.6)+.117*sin(18*turn+1.7);
        double n=r.noise();
        double rough=.45*axle(n)+.27*vent(n)+.135*gear(n);
        double x=shaft+mesh+rough*(1+.19*sin(3*rotor));
        src[i]=float(gate(u,1,.06,.07)*sqrt(rpm)*x*(1-arrive*ease(.75,0,u)));
    }
    m.place(src,start,dB,pan,.51,sweep);
}

// Ventilation has separate slow turning, blade and turbulent components.
// Fixed duct resonances colour the variable speed impeller.
void fan(Mix& m,double t,double dur,double dB,double pan,double hz,double tint,
         double rise=.24,double tail=.45,double sweep=0,double room=.36) {
    auto r=m.seed();
    Band tube(112*tint,1.75),duct(322*tint,1.8),wind(764*tint,1.32);
    Band air(1931*tint,1.18),bearing(hz*4.7,8.3);
    Pole buffeting(1.2),wander(.59);
    Mono src(samples(dur));
    double a=r.uniform(0,tau),phase=a;
    for(int i=0;i<int(src.size());i++) {
        double s=double(i)/rate,n=r.noise();
        double wobble=std::clamp(.97+.075*sin(1.89*s+phase)+buffeting.low(n)*9,.58,1.36);
        double speed=1+.007*sin(.72*s+phase)+.88*wander.low(r.noise());
        a+=tau*hz*speed/rate;
        double blades=.27*sin(a)+.22*sin(5*a+.31*sin(a))+.10*sin(10*a+.3);
        double sound=.8*tube(n)+.54*duct(n)+.39*wind(n)+.17*air(n)+.20*bearing(n);
        src[i]=float(gate(s,dur,rise,tail)*(sound*wobble*(1+.084*sin(5*a))+blades));
    }
    m.place(src,t,dB,pan,room,sweep);
}

void gas(Mix& m,double start,double dur,double dB,double pan,double pitch,
         bool spray=false,double sweep=0) {
    auto r=m.seed();
    Band cavity(381*pitch,1.32),jet(1528*pitch,1.2),fine(3650*pitch,1.14);
    Pole eddy(37);
    Mono src(samples(dur));
    for(int i=0;i<int(src.size());i++) {
        double t=double(i)/rate,u=t/dur;
        if(!(i&63)) {
            double w=spray?1+.075*sin(t*7):1.33-.62*u;
            jet.tune(1528*pitch*w,1.7);
            cavity.tune(381*pitch*w,1.02);
        }
        double n=r.noise(), pulse=1+1.56*eddy.low(r.noise());
        double flow=spray?.86+.113*sin(91*t):exp(-1.84*u);
        double x=(spray?.13:.54)*cavity(n)+jet(n)+(spray?.74:.42)*fine(n);
        src[i]=float(x*flow*pulse*gate(u,1,spray?.073:.028,spray?.09:.38));
    }
    m.place(src,start,dB,pan,.44,sweep);
}

// The panel sounder has a compliant diaphragm and a short settling dip.
// Repeated indications use the same package and slightly different gates.
void sounder(Mix& m,double t,double seconds,double dB,double pan,double hz) {
    Mono src(samples(seconds+.041));
    double a=0;
    for(int i=0;i<int(src.size());i++) {
        double v=double(i)/rate;
        double freq=hz*(1+.052*exp(-v*179)-.006*ease(0,seconds,v));
        a+=tau/rate*freq;
        double x=sin(a)+.095*sin(2*a+.27)+.142*sin(3*a)+.048*sin(5*a);
        double hold=.87+.13*exp(-39*v);
        src[i]=float(ease(0,.003,v)*hold*x*exp(-166*std::max(0.,v-seconds)));
    }
    m.place(src,t,dB,pan,.43);
}

// The first tick of a wetted surface followed by the upward sweep of a
// trapped bubble. A drifting bead in free flight gets no impact.
void droplet(Mix& m,double t,double dB,double pan,double hz) {
    auto r=m.seed();
    Band tap(hz*1.81,2.1),leaf(584,1.93);
    Mono src(samples(.093));
    double phase=0;
    for(int i=0;i<int(src.size());i++) {
        double s=double(i)/rate;
        phase+=tau*hz/rate*(1+.59*(1-exp(-80*s)));
        double n=r.noise();
        double x=sin(phase)*exp(-99*s)+.68*tap(n)*exp(-302*s)+.39*leaf(n)*exp(-71*s);
        src[i]=float(x*gate(s,.093,.00056,.015));
    }
    m.place(src,t,dB,pan,.64);
}

void lifeSupport(Mix& m) {
    // Breath length, pauses and depth are performed independently of cuts.
    // A held breath over contact, the look, and the decision. The longest
    // release starts just after acknowledgement and continues into space.
    struct Cycle { double take,len,release,out,level,colour; };
    constexpr Cycle cycles[]={
        { .48,1.55, 2.30,2.05,-30.9,.94}, { 5.46,1.57, 7.37,2.43,-30.0,1.03},
        {10.43,1.49,12.19,2.23,-27.6,1.0}, {15.68,1.71,19.92,2.26,-26.5,1.04},
        {23.23,1.37,25.32,1.77,-25.4,1.0}, {28.04,1.53,29.99,2.13,-26.6,.95},
        {32.76,1.03,34.97,1.67,-29.3,1.06},{37.67,1.19,39.17,1.56,-27.8,.93},
        {41.37,1.28,43.76,1.65,-27.1,1.03},{46.19,1.11,48.73,1.57,-25.5,1.11},
        {51.87,1.62,53.90,2.24,-28.4,.94}, {57.16,1.18,59.21,2.35,-29.0,1.03},
        {62.83,1.65,66.73,2.69,-25.9,.98}, {70.44,1.68,72.66,2.43,-31.4,.92}
    };
    for(const auto& c:cycles) {
        breath(m,c.take,c.len,c.level,true,c.colour);
        breath(m,c.release,c.out,c.level+(c.take==62.83?1.8:-1.2),false,c.colour);
    }
    // The only continuous sound present on both sides of the cut is the
    // private recirculator. Its noise reaches the ears through different paths.
    fan(m,0,75,-35.6,-.18,51.6,.79,.66,.85,0,0);
    fan(m,0,75,-39.1,.42,49.7,.62,.78,.73,0,0);
    rub(m,3.32,.7,-36.5,.21,.54);
    strain(m,4.45,.67,-37.3,-.16,.68,0);
    rub(m,8.93,.85,-34.2,-.22,.61);
}

void docking(Mix& m) {
    fan(m,9.954,10.24,-28.9,-.48,72.9,.96,.13,.31);
    fan(m,9.973,10.19,-30.4,.54,38.6,1.63,.18,.29);
    // Corrections made at the two columns. Small rolls in their boots and
    // a little structure-borne chatter from the attitude control valves.
    rub(m,at(325),.64,-31.5,.44,.69);
    strain(m,at(364),.47,-32.2,-.36,1.56,.24);
    hit(m,cast,at(369),-31.7,-.48,.43);
    rub(m,at(397),.63,-31.8,-.47,.78);
    hit(m,clasp,at(435),-31.2,.38,.37,.74);
    rub(m,at(459),.49,-33.5,.39,.81);
    strain(m,at(481),.96,-31.7,.51,.57,.45);
    rub(m,at(515),.81,-32.3,-.46,.74);
    sounder(m,at(552),.056,-27.1,.03,1275);
    hit(m,rubber,at(572),-19.7,-.085,.24,.79);
    hit(m,hull,at(572)+.005,-15.4,.01,.37);
    hit(m,cast,at(572)+.065,-24.7,.26,.52);
    for(int f:{584,593}) {
        double side=f==584?-.32:.33, scale=f==584?1.06:.94;
        motor(m,at(f-9),.3,-25.2,side,321*scale,.28);
        hit(m,steel,at(f),-18.1,side,.43,scale);
        hit(m,hull,at(f)+.013,-17.5,.5*side,.44,.94*scale);
        hit(m,clasp,at(f)+.058,-23.1,-.42*side,.46,scale);
    }
}

void passage(Mix& m) {
    hit(m,clasp,at(601),-22.5,-.19,.47);
    gas(m,at(601),1.68,-19.7,-.11,.88,false,-.48);
    gas(m,at(601)+.019,1.33,-22.2,.12,.83,false,.54);
    for(double side:{-1.,1.}) {
        motor(m,at(601),44./30,-24.2,.21*side,224+8*side,.37,.47*side);
        hit(m,cast,at(645)+.014*side,-22.9,.64*side,.68,1+.09*side);
    }
    fan(m,20.37,10.4,-33.8,-.55,39.7,.75,1.5,1.37,.61);
    fan(m,20.96,8.64,-36.1,.75,61.3,.82,.9,1.44,-.56);
    // A little movement in the attachment eye, nothing on the free objects.
    hit(m,pin,at(671),-34.7,-.64,.76,.83);
    hit(m,pin,at(671)+.067,-37.2,-.72,.65,.72);
    strain(m,at(698),.61,-31.9,-.32,.77,.83);
    rub(m,at(723),.71,-27.7,.62,.95,-.21);
    rub(m,at(739),.39,-24.8,.37,.84);
    hit(m,rubber,at(747),-19.3,.39,.23,1.16);
    hit(m,rail,at(747)+.004,-24.1,.49,.61,.89);
    strain(m,at(760),.57,-24.6,.43,1.23,.35);
    rub(m,at(771),1.2,-25.7,.43,.89,.25);
    strain(m,at(793),.69,-29.6,.59,.69,.52);
    rub(m,at(816),.58,-25.6,.59,1.17,.19);
    hit(m,rail,at(824),-32.7,.73,.51,1.04);
    rub(m,at(829),.53,-31.4,.72,.86);
    strain(m,at(869),.76,-29.8,-.41,.51,.83);
}

void avionics(Mix& m) {
    fan(m,29.91,9.10,-29.9,.65,46.5,1.45,.77,1.12,-.43);
    fan(m,30.05,8.03,-32.1,-.58,84.7,1.76,1.36,.32,.33);
    rub(m,at(909),.51,-29.4,-.29,.76);
    strain(m,at(951),1.24,-32.1,-.46,.59,.6);
    rub(m,at(986),.77,-27.8,.64,.87,-.36);
    hit(m,rubber,at(1009),-23.8,.29,.21);
    rub(m,at(1010),.32,-26.9,.23,1.34);
    catchSpring(m,at(1020),-19.3,.23,1.18);
    strain(m,at(1021),21./30,-25.4,.23,1.68,.34);
    catchSpring(m,at(1044),-18.7,.34,.89);
    // A nested slide runs mostly on small bearings. It takes up the slack,
    // then the races and the woven lead emerge on opposite sides.
    hit(m,cast,at(1052),-23.1,.21,.43,1.27);
    rub(m,at(1051),.51,-24.6,.02,.97);
    rub(m,at(1057),87./30,-22.9,-.05,.66);
    strain(m,at(1066),1.39,-26.8,.18,1.86,.42);
    strain(m,at(1103),1.17,-27.9,-.13,1.38,.43);
    rub(m,at(1088),.87,-28.9,-.32,1.34,-.18);
    rub(m,at(1127),.79,-26.5,-.33,1.58,-.17);
    for(int j=0;j<5;j++) {
        // The spring behind each contact opens; the display itself is silent.
        double t=at(1100+11*j);
        hit(m,pin,t,-25.2-.55*j,-.18+.055*j,.23,1.11-.033*j);
        hit(m,key,t+.008,-26.6-.23*j,-.12+.055*j,.26,.77);
    }
    hit(m,cast,at(1144),-19.8,.06,.45,.92);
    hit(m,rubber,at(1144)+.027,-23.1,.21,.29,.83);
    rub(m,at(1151),.51,-31.8,-.42,1.38);
}

void garden(Mix& m) {
    rub(m,at(1225),.74,-25.5,.63,.91,-.41);
    hit(m,rubber,at(1250),-23.6,.24,.22,1.19);
    hit(m,cast,at(1251),-26.6,.17,.49,1.38);
    strain(m,at(1250),58./30,-23.6,.09,1.18,.63);
    rub(m,at(1253),1.76,-25.9,.29,.88,.18);
    // A 169 degree sweep, with the pawl taking more teeth per second near
    // the middle. Find actual crossings of the shaft travel in garden.cpp.
    auto shaft=[](double u) {
        return .86*ease(0,1,u)+.14*u-.021*sin(tau*u);
    };
    auto r=m.seed();
    for(int i=0;i<13;i++) {
        double lo=0,hi=1;
        for(int k=0;k<17;k++) {
            double u=(lo+hi)*.5;
            if(shaft(u)<(i+.5)/13) lo=u; else hi=u;
        }
        hit(m,clasp,at(1250+58*lo),r.uniform(-31.4,-27.9),.13,.49,.8);
    }
    catchSpring(m,at(1309),-17.5,.12,.76);
    hit(m,hull,at(1309)+.025,-19.4,.02,.52,1.25);
    rub(m,at(1310),.49,-27.9,.18,1.03,.38);
    gas(m,at(1312),.73,-26.1,.02,.74,false,-.52);
    motor(m,at(1312),52./30,-21.4,-.02,302,.44,-.64);
    strain(m,at(1322),1.08,-25.6,-.46,.69,.52);
    hit(m,rubber,at(1364),-20.4,-.64,.43,.79);
    hit(m,cast,at(1364)+.027,-24.1,-.59,.56,.81);

    // The wall-mounted fans widen into stereo as the hatch travels left.
    // Outside the little alcove, quieter pumps carry into the following shot.
    fan(m,at(1317),9.17,-28.3,.69,37.1,1.45,1.64,.76,.12);
    fan(m,at(1320),10.09,-28.5,-.51,43.7,1.17,1.88,1.29,-.29);
    fan(m,at(1340),9.06,-32.7,.06,69.3,1.94,1.76,1.26,-.23);
    droplet(m,at(1369),-32.9,.65,1287);
    droplet(m,at(1380),-30.8,-.49,1874);
    droplet(m,at(1382),-34.6,-.54,2092);
    droplet(m,at(1413),-32.1,.53,1017);
    // G-03. Slew, then elevation, then the small delayed tilt. Hold the
    // space after the tilt completely free of motor noise.
    motor(m,at(1424),24./30,-22.9,.14,579,.43,-.07);
    motor(m,at(1429),22./30,-27.5,.10,372,.4);
    motor(m,at(1442),16./30,-28.7,.09,423,.44);
    hit(m,key,at(1458),-30.4,.08,.32,.69);
    motor(m,at(1480),28./30,-25.1,.24,308,.35,.12);
    motor(m,at(1482),21./30,-23.8,.07,527,.45,-.13);
    hit(m,key,at(1502),-24.3,.33,.52,.84);
    gas(m,at(1502),57./30,-23.9,.30,1.34,true,.17);
    // The fine spray is a continuous pressure envelope. Small impacts are
    // sparse, delayed by the packet travel time to the leaves.
    for(int i=0;i<27;i++) {
        double time=at(r.uniform(1511,1561)), level=r.uniform(-42.5,-31.8);
        double p=r.uniform(.33,.68), f=r.uniform(1270,2930);
        droplet(m,time,level,p,f);
    }
    hit(m,key,at(1556),-30.1,.43,.32,1.12);
}

// Inverse of the integrated speed profile in robot.cpp. A pad touches the
// deck at the end of the upper run and the first half turn of the sprocket.
double shoeFrame(double metres) {
    double x=metres*(115-23)/2.13;
    if(x<11.5) return 1665+sqrt(46*x);
    if(x>80.5) return 1780-sqrt(46*(92-x));
    return 1665+11.5+x;
}

void cupola(Mix& m) {
    // Move past one vent at the observation port. The terminal shot and
    // observation shot share a single uninterrupted acoustic space.
    fan(m,at(1561),15.99,-31.9,-.51,37.1,.9,.4,.73,.41);
    fan(m,at(1561),15.99,-32.9,.71,59.2,1.14,.48,.71,-.28);
    strain(m,at(1617),1.53,-30.8,-.48,.58,.71);
    droplet(m,at(1638),-35.6,-.76,1162);

    motor(m,at(1665),115./30,-23.2,.82,278,.2,-.72,.56);
    constexpr double pitch=(4*.181+tau*.11)/34;
    constexpr double front=2*.181+tau*.11/2;
    auto r=m.seed();
    for(double d=std::fmod(front,pitch);d<=2.13;d+=pitch) {
        double f=shoeFrame(d);
        double speed=std::min({1.,(f-1665)/23,(1780-f)/23});
        double pan=.77-.67*ease(1680,1741,f);
        double level=-30+5*ease(1672,1737,f)+db(sqrt(speed));
        double shoePitch=r.uniform(.91,1.1);
        hit(m,rubber,at(f),level+r.uniform(-2.8,.84),pan,.52,shoePitch*1.55);
        hit(m,pin,at(f)+.004,level+r.uniform(-12,-7),pan-.07,.42,.89*shoePitch);
    }
    motor(m,at(1710),54./30,-27.9,.49,461,.48,-.44);
    motor(m,at(1756),25./30,-31.5,.06,363,.4);
    hit(m,rubber,at(1782),-24.3,.14,.38,.81);
    hit(m,clasp,at(1782)+.015,-28.9,.15,.41,.75);
    motor(m,at(1792),47./30,-25.8,.11,481,.44,.26);
    motor(m,at(1797),27./30,-31.3,.16,347,.44,.19);
}

void choice(Mix& m) {
    rub(m,at(1859),.69,-25.3,-.29,.84,.18);
    rub(m,at(1862),.48,-26.8,.45,1.07,-.16);
    hit(m,pin,at(1876),-30.7,-.43,.16,.66);
    hit(m,rubber,at(1876)+.01,-26.1,.21,.18,1.36);
    // No alarm. Silence in the approach to the switch, right-of-centre
    // over-centre snap, then the little sounder next to the display.
    rub(m,at(1940),.36,-29.6,.56,1.26,-.11);
    hit(m,rubber,at(1964),-27.5,.35,.1,1.3);
    strain(m,at(1964),5./30,-29.1,.37,2.38,.12);
    hit(m,key,at(1969),-19.9,.36,.16,1.06);
    hit(m,rubber,at(1969)+.002,-21.7,.31,.18,.93);
    hit(m,pin,at(1969)+.016,-27.3,.36,.23,.73);
    sounder(m,at(1974),.085,-23.7,-.34,992);
    hit(m,key,at(1981),-25.9,.34,.16,1.33);
    rub(m,at(1988),.43,-33.3,.39,1.21);
    sounder(m,at(1994),.044,-24.2,-.34,1503);
    sounder(m,at(1994)+.094,.098,-23.8,-.34,1503);
}

// Suited listener again, no propagation through space. The pressure shape
// matches the plume integrator. Only flex in the shared structure reaches us.
void tow(Mix& m) {
    for(int f:{2046,2085,2129,2178,2216}) {
        auto r=m.seed();
        Band coupling(61,3.72),brace(128,3.14),seat(207,2.53);
        Pole foam(174);
        Mono src(33*perFrame);
        for(int i=0;i<int(src.size());i++) {
            double t=double(i)/perFrame,n=r.noise();
            double thrust=ease(0,6,t)*ease(33,24,t);
            double x=.74*coupling(n)+.65*brace(n)+.33*seat(n);
            src[i]=float(foam.low(x*thrust));
        }
        m.visor(src,at(f),-24.9-.012*(f-2046),.03);
    }
}

// Two linear sections for the K-weighted meter at 48 kHz.
struct Filter {
    double b0,b1,b2,a1,a2,z1=0,z2=0;
    double operator()(double x) {
        double y=b0*x+z1;
        z1=b1*x-a1*y+z2;
        z2=b2*x-a2*y;
        return y;
    }
};
struct Meter {
    Filter shelf{1.53512485958697,-2.69169618940638,1.19839281085285,
                 -1.69065929318241,.73248077421585};
    Filter rumble{1,-2,1,-1.99004745483398,.99007225036621};
    double power(double x) {
        double y=rumble(shelf(x));
        return y*y;
    }
};
double loudness(const Track& audio) {
    // 400 ms with a 100 ms hop, absolute then relative gate.
    std::array<double,4> hist{};
    vector<double> blocks;
    Meter left,right;
    constexpr int hop=rate/10;
    for(int j=0;j+hop<=int(audio.size());j+=hop) {
        double part=0;
        for(int i=j;i<j+hop;i++) part+=left.power(audio[i].l)+right.power(audio[i].r);
        hist[(j/hop)%4]=part;
        if(j>=3*hop) {
            double mean=(hist[0]+hist[1]+hist[2]+hist[3])/(4*hop);
            if(mean>std::pow(10.,(-70+.691)*.1)) blocks.push_back(mean);
        }
    }
    auto gateMean=[&](double threshold) {
        double sum=0;
        int n=0;
        for(double block:blocks) if(block>=threshold) { sum+=block; n++; }
        if(!n) throw std::runtime_error("no audible programme");
        return sum/n;
    };
    return -.691+10*std::log10(gateMean(gateMean(0)*.1));
}

// A four-times interpolated peak estimate. Three fractional phases of a
// finite, raised-cosine windowed sinc plus the original samples.
double peak4(const Track& audio) {
    constexpr int lobes=10;
    double table[3][2*lobes];
    for(int j=0;j<3;j++) {
        double sum=0;
        for(int k=0;k<2*lobes;k++) {
            double x=k-lobes+1-(j+1)*.25;
            double w=sin(x*tau*.5)/(x*tau*.5)*(.5+.5*std::cos(x*tau*.5/lobes));
            table[j][k]=w;
            sum+=w;
        }
        for(double& w:table[j]) w/=sum;
    }
    double peak=0;
    for(int i=0;i<int(audio.size());i++) {
        peak=std::max({peak,std::abs(audio[i].l),std::abs(audio[i].r)});
        if(i<lobes-1||i+lobes>=int(audio.size())) continue;
        for(const auto& phase:table) {
            Stereo s;
            for(int k=0;k<2*lobes;k++) {
                const auto& tap=audio[i+k-lobes+1];
                s.l+=tap.l*phase[k]; s.r+=tap.r*phase[k];
            }
            peak=std::max({peak,std::abs(s.l),std::abs(s.r)});
        }
    }
    return peak;
}

double fade(int i,int n) {
    return gate(double(i)/rate,double(n-1)/rate,.25,.5);
}
void finish(Track& audio,bool test) {
    int n=int(audio.size());
    double w=tau*27/rate, c=std::cos(w), k=1/(1+sin(w)/sqrt(2.));
    Filter l{.5*(1+c)*k,-(1+c)*k,.5*(1+c)*k,-2*c*k,2*k-1},r=l;
    for(int i=0;i<n;i++) {
        double v=fade(i,n);
        auto& s=audio[i];
        if(!(std::isfinite(s.l)&&std::isfinite(s.r))) throw std::runtime_error("nonfinite signal");
        s={v*l(s.l),v*r(s.r)};
    }
    double before=loudness(audio), gain=amp((test?-24.:-20.5)-before);
    // Offline stereo-linked lookahead. Build an envelope in both directions
    // around peaks. Smooth on the scale of a millisecond to protect the bass.
    constexpr double limit=.716;
    vector<float> env(n);
    double attack=exp(-1/(rate*.009)),release=exp(-1/(rate*.073));
    double attenuation=0;
    for(int i=n-1;i>=0;i--) {
        double x=gain*std::max(std::abs(audio[i].l),std::abs(audio[i].r));
        attenuation=std::max(attack*attenuation,1-limit/std::max(limit,x));
        env[i]=float(attenuation);
    }
    Pole ramp(315);
    Stereo mean;
    double total=0,deepest=1;
    attenuation=0;
    for(int i=0;i<n;i++) {
        attenuation=std::max(attenuation*release,double(env[i]));
        double trim=1-ramp.low(attenuation);
        deepest=std::min(deepest,trim);
        Stereo& s=audio[i];
        s.l*=gain*trim; s.r*=gain*trim;
        mean.l+=s.l; mean.r+=s.r;
        total+=fade(i,n);
    }
    for(int i=0;i<n;i++) {
        double v=fade(i,n)/total;
        audio[i].l-=mean.l*v;
        audio[i].r-=mean.r*v;
    }
    double peak=peak4(audio);
    double ceiling=std::min(1.,amp(-2.3)/peak);
    for(auto& s:audio) { s.l*=ceiling; s.r*=ceiling; }
    std::cerr<<std::fixed<<std::setprecision(2)
             <<"AUDIO input="<<before<<" LUFS  gain="<<db(gain)
             <<" dB  deepest trim="<<db(deepest)
             <<" dB  ceiling trim="<<db(ceiling)<<" dB\n";
}

void report(const Track& audio,bool test) {
    Stereo sum;
    double power=0,peak=0;
    for(auto s:audio) {
        sum.l+=s.l; sum.r+=s.r;
        peak=std::max({peak,std::abs(s.l),std::abs(s.r)});
        power+=s.l*s.l+s.r*s.r;
    }
    double tp=db(peak4(audio));
    std::cerr<<"AUDIO pairs="<<audio.size()<<"  stereo 48000 Hz PCM16"
             <<"  integrated="<<loudness(audio)<<" LUFS  sample peak="<<db(peak)
             <<" dBFS  4x peak="<<tp<<" dBTP  RMS="<<db(sqrt(power/(2*audio.size())))
             <<" dBFS  DC="<<db(std::abs(sum.l)/audio.size())<<","
             <<db(std::abs(sum.r)/audio.size())<<" dBFS\n";
    if(tp>-2.1 || !(peak>0 && peak<1)) throw std::runtime_error("bad delivery level");
    if(test) return;
    constexpr int edges[]={0,10,20,30,40,52,62,68,75};
    for(int j=0;j<8;j++) {
        double l=0,r=0,lr=0,pk=0;
        for(int i=edges[j]*rate;i<edges[j+1]*rate;i++) {
            auto s=audio[i];
            l+=s.l*s.l; r+=s.r*s.r; lr+=s.l*s.r;
            pk=std::max({pk,std::abs(s.l),std::abs(s.r)});
        }
        std::cerr<<"AUDIO shot "<<j+1<<"  RMS="
                 <<db(sqrt((l+r)/(2*rate*(edges[j+1]-edges[j]))))
                 <<" dBFS  peak="<<db(pk)<<" dBFS  stereo correlation="<<lr/sqrt(l*r)<<"\n";
    }
}

namespace fs=std::filesystem;
void writeMix(const fs::path& target,Track& audio,bool test) {
    // Quantize once, then meter the signal actually written to the file.
    Rng dither{0x39867302u};
    int n=int(audio.size());
    for(int i=0;i<n;i++) {
        auto pcm=[&](double x) {
            double a=dither.next(), b=dither.next();
            double q=std::round(x*32768+(a-b)*fade(i,n));
            if(!(q>=-32768 && q<=32767)) throw std::runtime_error("PCM overflow");
            return q/32768.;
        };
        audio[i]={pcm(audio[i].l),pcm(audio[i].r)};
    }
    report(audio,test);
    if(!target.parent_path().empty()) fs::create_directories(target.parent_path());
    fs::path temp=target;
    temp+=".writing";
    if(fs::exists(temp)) throw std::runtime_error("temporary WAV already exists: "+temp.string());
    try {
        std::ofstream out;
        out.exceptions(std::ios::badbit|std::ios::failbit);
        out.open(temp,std::ios::binary|std::ios::trunc);
        auto le16=[&](uint16_t x){ out.put(char(x&255)); out.put(char(x>>8)); };
        auto le32=[&](uint32_t x){ le16(uint16_t(x)); le16(uint16_t(x>>16)); };
        out.write("RIFF",4); le32(36+4*n); out.write("WAVEfmt ",8);
        le32(16); le16(1); le16(2); le32(rate); le32(rate*4); le16(4); le16(16);
        out.write("data",4); le32(4*n);
        for(const auto& s:audio) {
            le16(uint16_t(int(s.l*32768)));
            le16(uint16_t(int(s.r*32768)));
        }
        out.close();
        if(fs::file_size(temp)!=44+size_t(n)*4) throw std::runtime_error("short WAV");
        fs::rename(temp,target);
    } catch(...) {
        std::error_code ec;
        fs::remove(temp,ec);
        throw;
    }
}
} // namespace

int main(int argc,char** argv) {
    bool test=argc==3 && std::string_view(argv[1])=="--audition";
    if(!test && (argc!=2 || std::string_view(argv[1]).starts_with("--"))) {
        std::cerr<<"Usage: lantern_audio [--audition] path/to/mix.wav\n";
        return argc==2 && std::string_view(argv[1])=="--help"?0:2;
    }
    try {
        Mix mix(test?2*rate:filmSamples);
        if(test) {
            breath(mix,.13,1.69,-26,true,1.02);
        } else {
            lifeSupport(mix);
            docking(mix);
            passage(mix);
            avionics(mix);
            garden(mix);
            cupola(mix);
            choice(mix);
            tow(mix);
            mix.reflections();
        }
        finish(mix.dry,test);
        writeMix(argv[argc-1],mix.dry,test);
    } catch(const std::exception& e) {
        std::cerr<<"lantern_audio: "<<e.what()<<"\n";
        return 1;
    }
    return 0;
}
