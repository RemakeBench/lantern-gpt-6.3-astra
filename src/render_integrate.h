#pragma once
#include "render_surface.h"

namespace lantern::rt {

// Use the projected solid angle of each source at the shading point as a cheap
// proposal. The reservoir returns its exact discrete probability. One rectangle
// is chosen before both MIS techniques so this discrete factor cancels in MIS.
struct Choice {int id=-1;float pmf=0;};
LAN_DEV float falloff(const Emitter& light,V toLamp) {
    if(light.cone0<=-1.f)return 1.f;
    float d=-dot(light.dir,toLamp);
    return light.cone0<light.cone1?smoothstep(light.cone0,light.cone1,d):float(d>=light.cone0);
}
LAN_DEV Choice chooseLight(const Params& p,const Surface& s,RNG& rng){
    if(p.nLights==1)return {0,1};
    Choice c;float sum=0;
    for(int i=0;i<p.nLights;i++){
        const Emitter& l=p.lights[i];
        V d=l.p-s.p;
        float r2=fmaxf(1.e-8f,len2(d));
        d=d/sqrtf(r2);
        float nl=dot(s.n,d);
        float facing=(s.kind==LEAF?fabsf(nl):fmaxf(nl,0));
        float profile=l.area>0?.11f+.89f*fabsf(dot(d,l.n)):1;
        float weight=l.weight*falloff(l,d)*(.08f+.92f*facing)*profile/(r2+.18f*l.area);
        sum+=weight;
        if(weight>0&&rng.next()*sum<weight)c={i,weight};
    }
    if(c.id>=0)c.pmf/=sum;
    return c;
}
LAN_DEV float mis(float a,float b){return sq(a)/(sq(a)+sq(b)+1e-35f);}
LAN_DEV float rectPdf(const Emitter& l,V wi,float dist2){
    return dist2/fmaxf(1.e-13f,l.area*fabsf(dot(l.n,wi)));
}
LAN_DEV V rectangleHit(const Params& p,const Ray& r,float maxT,Choice choice,float pdf){
    if(choice.id<0)return {};
    const Emitter& l=p.lights[choice.id];
    if(l.area<=0)return {};
    float denom=dot(l.n,r.d);
    if(fabsf(denom)<.00001f)return {};
    float t=dot(l.p-r.o,l.n)/denom;
    if(t<=0||t>maxT)return {};
    V delta=r.o+r.d*t-l.p;
    if(fabsf(dot(delta,l.u))>len2(l.u)||fabsf(dot(delta,l.v))>len2(l.v))return {};
    float w=mis(pdf,rectPdf(l,r.d,t*t));
    return l.Le*(w*falloff(l,r.d)*expf(-p.fog*t)/choice.pmf);
}
LAN_DEV float rayBias(V pos){return fmaxf(.0000025f,maxc(vabs(pos))*.00000036f);}
LAN_DEV V offsetOrigin(const Surface& s,V wi) {
    // The two faces of a closed leaf are one scattering sheet. A transmission
    // event has already crossed the 0.20 mm blade, including its opposite face.
    // The same origin is used for next-event shadows and sampled continuations.
    float epsilon=rayBias(s.p);
    if(dot(s.ng,wi)>0)return s.p+s.ng*epsilon;
    if(s.kind==LEAF&&dot(s.n,wi)<0)epsilon+=.00032f;
    return s.p-s.ng*epsilon;
}
LAN_DEV float sunPdf(const Params& p){return 1.f/(pi*sq(fmaxf(.00002f,p.sunRadius)));}
template<class Tracer>
LAN_DEV V directLighting(const Params& p,const Tracer& trace,const Surface& s,const Lobe& l,
                         const Ray& ray,RNG& rng,Choice choice) {
    V value={};
    if(maxc(p.sun)>0){
        float a=rng.next(),b=rng.next();
        V d=disk(p.sunDir,p.sunRadius,a,b);
        if((dot(d,s.n)>0||s.kind==LEAF)&&!trace.blocked({offsetOrigin(s,d),d,ray.time},1.e15f)){
            Eval e=evalBSDF(s,l,-ray.d,d);
            value=p.sun*e.value*mis(sunPdf(p),e.pdf);
        }
    }
    if(choice.id<0)return value;
    const Emitter& light=p.lights[choice.id];
    V q=light.p;
    if(light.area>0) {
        float u=2*rng.next()-1,v=2*rng.next()-1;
        q+=u*light.u+v*light.v;
    }
    V delta=q-s.p;
    float d2=fmaxf(len2(delta),1.e-10f),d=sqrtf(d2);
    V wi=delta/d;
    if(dot(wi,s.n)<=0&&s.kind!=LEAF)return value;
    float F=falloff(light,wi);
    if(F<=0||trace.blocked({offsetOrigin(s,wi),wi,ray.time},d-3*rayBias(q)))return value;
    Eval e=evalBSDF(s,l,-ray.d,wi);
    float w=1/fmaxf(.0001f,d2);
    if(light.area>0){
        float lightPdf=rectPdf(light,wi,d2);
        w=mis(lightPdf,e.pdf)/fmaxf(1.e-10f,lightPdf);
    }
    return value+light.Le*e.value*(F*expf(-p.fog*d)*w/choice.pmf);
}

// Clip the ray to the finite axial slab and cylindrical bound of each light
// shaft. Stratify only along this interval. Dust lives in world space and drifts.
LAN_DEV V inscatter(const Params& p,const Ray& ray,float maxT,RNG& rng){
    if(p.volumeSteps==0)return {};
    V sum={};
    for(int i=0;i<p.nBeams;i++){
        const auto& b=p.beams[i];
        float length=len(b.b-b.a);
        if(length<.0001f)continue;
        V axis=(b.b-b.a)/length,offset=ray.o-b.a;
        float z=dot(offset,axis),dz=dot(ray.d,axis);
        float t0=0,t1=maxT;
        if(fabsf(dz)>.0000001f) {
            float c=-z/dz,d=(length-z)/dz;
            t0=fmaxf(t0,fminf(c,d));t1=fminf(t1,fmaxf(c,d));
        }else if(z<0||z>length)continue;
        if(t0>=t1)continue;
        V u=offset-z*axis,v=ray.d-dz*axis;
        float a=dot(v,v),m=dot(u,v),c=dot(u,u)-sq(fmaxf(b.r0,b.r1));
        if(a>1e-10f){
            float discriminant=m*m-a*c;
            if(discriminant<=0)continue;
            float h=sqrtf(discriminant);
            t0=fmaxf(t0,(-m-h)/a);t1=fminf(t1,(-m+h)/a);
        }else if(c>=0)continue;
        if(t0>=t1)continue;
        float ds=(t1-t0)/p.volumeSteps;
        float density=0;
        for(int j=0;j<p.volumeSteps;j++) {
            float t=t0+(j+rng.next())*ds;
            float f=clamp01((z+t*dz)/length);
            float r=mix(b.r0,b.r1,f);
            float r2=len2(u+t*v)/fmaxf(1e-10f,r*r);
            if(r2>=1)continue;
            V pos=ray.o+t*ray.d;
            float w=(1-smoothstep(.45f,1,r2))*(1-smoothstep(.84f,1,f))*expf(-t*p.fog);
            float drift=.00031f*p.frame;
            float x=pos.x+.38f*pos.z+drift,y=pos.y-.45f*pos.z-drift;
            float dust=.65f*noise(x*6,y*6)+.35f*noise(x*24,y*24);
            float densityScale=(.21f+b.r0*b.r0)/(.21f+r*r);
            density+=w*fminf(2,densityScale)*fmaxf(0,1+b.noise*(2*dust-1));
        }
        sum+=b.color*(density*ds);
    }
    return sum;
}

LAN_DEV Ray cameraRay(const Params& p,int x,int y,int sample,unsigned key,RNG& rng) {
    // A randomly shifted low-discrepancy R2 lattice in the pixel, and independent
    // stratification in shutter time. A circular aperture focuses on the lens plane.
    float sx=fractf(unitFloat(key)+.754877666f*sample);
    float sy=fractf(unitFloat(scramble(key^66127u))+.56984029f*sample);
    float t=fractf((sample+rng.next())/p.spp+unitFloat(scramble(key^56734233u)));
    T cam=cameraBasis(p.cam,(t-.5f)*p.cam.shutter);
    V d=cameraDirection(p,cam,x+sx,y+sy);
    if(p.cam.aperture<=0)return {cam.p,d,t};
    float a=sqrtf(rng.next())*p.cam.aperture,theta=tau*rng.next();
    V jitter=a*(cosf(theta)*cam.x+sinf(theta)*cam.y);
    V focus=d*(p.cam.focus/fmaxf(1e-6f,-dot(d,cam.z)));
    return {cam.p+jitter,norm(focus-jitter),t};
}

template<class Tracer>
LAN_DEV Pixel integrate(const Params& p,const Tracer& trace,int x,int y,int sample){
    unsigned key=scramble(unsigned(x)+unsigned(y)*0x77763251u+0x3d42192fu);
    RNG rng{scramble(key^(0x473acdefu*unsigned(sample+1)))};
    Ray ray=cameraRay(p,x,y,sample,key,rng);
    V original=ray.d,throughput=1;
    Pixel result;
    float cap=22.f/p.cam.exposure;
    V backOrigin,backDir,backWeight;
    float mass=0,backDistance=0;
#ifdef __CUDACC__
#pragma unroll 1
#endif
    for(int leg=0;leg<2;++leg){
        if(leg){
            if(mass==0.f)break;
            // With a large direct sample budget, stratify the low-energy
            // reflection across groups of primary samples. The equal-sized
            // strata change execution cost without changing its expectation.
            int stride=p.spp>=48&&p.spp%4==0?4:(p.spp>=16&&p.spp%2==0?2:1);
            if((sample&(stride-1))!=int(key&unsigned(stride-1)))break;
            ray={backOrigin,backDir,ray.time};
            throughput=backWeight*(mass*stride);
            cap*=stride;
        }
        bool transmitted=leg==0;
        float prevPdf=0;
        Choice prev;
        int bounce=0;
        float width=leg?p.pixelAngle*backDistance:0.f,spread=p.pixelAngle;
        float remainingFog=p.fogDistance-(leg?backDistance:0.f);
        for(int segment=0;segment<p.bounces+6;++segment){
            Hit h=trace.intersect(ray,1.e15f);
            bool miss=h.inst<0;
            float d=miss?1.e4f:h.t;
            if(prev.id>=0){
                V seen=rectangleHit(p,ray,d,prev,prevPdf);
                result.beauty+=limited(throughput*seen,cap);
            }
            if(!leg&&segment==0&&p.nBeams>0)result.beauty+=inscatter(p,ray,d,rng);
            if(p.fog>0&&remainingFog>0){
                float distance=fminf(remainingFog,d);
                remainingFog-=distance;
                float transmittance=expf(-p.fog*distance);
                result.beauty+=throughput*p.fogColor*(1-transmittance);
                throughput*=transmittance;
            }
            if(miss){
                // Keep the original procedural sky separate from the path filter.
                // Straight-through window transmission retains its spectral tint.
                if(p.planet.enabled&&transmitted&&dot(original,ray.d)>.999998f){
                    result.sky+=throughput;
                }else{
                    V environment=sampleEnv(p,ray.d);
                    if(prevPdf>0&&len2(ray.d-p.sunDir)<sq(p.sunRadius)) {
                        const float pdf=sunPdf(p);
                        environment+=p.sun*(pdf*mis(prevPdf,pdf));
                    }
                    if(transmitted)result.sharp+=throughput*environment;
                    else result.beauty+=limited(throughput*environment,cap);
                }
                break;
            }
            width+=spread*h.t;
            Surface s=surface(p,ray,h,width);
            bool glass=s.kind==GLASS||s.kind==WATER;
            bool luminousInk=!glass&&maxc(s.Le)>.001f&&maxc(s.base)<.00001f;
            if(transmitted){
                // Bare ink is a separate radiometric layer. The reflection guide on
                // the glass remains continuous across every glyph and screen rule.
                if(!glass&&!luminousInk){
                    result.normal=s.n;
                    result.albedo=clamp01(s.base);
                }else if(segment==0){
                    result.normal=s.n;
                    result.albedo=glass?V{.25f}:V{.065f};
                }
                result.sharp+=throughput*s.Le;
            }else result.beauty+=limited(throughput*s.Le,cap*.39f);
            // Uncoated phosphor or glowing ink is a source, not a glossy reflector.
            // Its cover glass, if present, is a separate object. Coated luminous
            // surfaces keep their reflected lobes and still pass through denoising.
            if(luminousInk)break;
            if(glass){
                V dOut;
                float F=dielectric(s,ray.d,dOut);
                if(transmitted&&s.kind==GLASS&&F<1.f){
                    // Follow direct transmission with its exact weight. Importance
                    // resample the reflected paths from all interfaces into ONE
                    // extra continuation. There is no stochastic on/off modulation
                    // of lettering, even for a low-index cover with F near .01.
                    V candidate=throughput*F;
                    float weight=maxc(candidate);
                    mass+=weight;
                    if(weight>0&&(mass==weight||rng.next()*mass<weight)){
                        backDir=scatterGlass(reflected(ray.d,s.n),s,rng);
                        backOrigin=offsetOrigin(s,backDir);
                        backWeight=candidate/weight;
                        backDistance=width/p.pixelAngle;
                    }
                    throughput*=s.base*(1-F);
                }else if(rng.next()<F){
                    dOut=reflected(ray.d,s.n);
                    transmitted=false;
                }else throughput*=s.base;
                dOut=scatterGlass(dOut,s,rng);
                ray={offsetOrigin(s,dOut),dOut,ray.time};
                prev.id=-1;prevPdf=0;
                continue;
            }
            transmitted=false;
            Lobe l=lobes(s,-dot(s.n,ray.d));
            Choice choice=chooseLight(p,s,rng);
            V direct=directLighting(p,trace,s,l,ray,rng,choice);
            V floor=s.base*p.ambient*(1-.55f*s.metal);
            result.beauty+=limited(throughput*s.ao*(direct+floor),cap*(bounce==0?2.7f:.55f));

            if(++bounce>=p.bounces)break;
            V wi=sampleBSDF(s,l,-ray.d,rng);
            if(len2(wi)<.2f)break;
            Eval e=evalBSDF(s,l,-ray.d,wi);
            if(e.pdf<1.e-12f)break;
            throughput*=s.ao*e.value/e.pdf;
            if(maxc(throughput)<.00001f)break;
            if(bounce>=2){
                float keep=fminf(.91f,fmaxf(.12f,maxc(throughput)));
                if(rng.next()>=keep)break;
                throughput/=keep;
            }
            prev=choice;prevPdf=e.pdf;
            spread=fmaxf(spread,.065f*sq(s.rough));
            ray={offsetOrigin(s,wi),wi,ray.time};
        }
    }
    result.beauty=vmin(1.e4f,vmax(0,result.beauty));
    return result;
}

template<class Tracer>
LAN_DEV void integratePixel(const Params& p,const Tracer& trace,int x,int y){
    unsigned i=unsigned(y)*p.w+x;
    Pixel sum;
    if(p.sampleBegin>0){
        sum.beauty=p.beauty[i];sum.albedo=p.albedo[i];sum.normal=p.normal[i];
        sum.sky=p.coverage[i];sum.sharp=p.sharp[i];
    }
    for(int sample=p.sampleBegin;sample<p.sampleEnd;++sample){
        Pixel q=integrate(p,trace,x,y,sample);
        sum.beauty+=q.beauty;sum.albedo+=q.albedo;sum.normal+=q.normal;
        sum.sky+=q.sky;sum.sharp+=q.sharp;
    }
    if(p.sampleEnd==p.spp){
        const float inv=1.f/p.spp;
        sum.beauty*=inv;sum.albedo*=inv;sum.normal=norm(sum.normal);
        sum.sky*=inv;sum.sharp*=inv;
    }
    p.beauty[i]=sum.beauty;p.albedo[i]=sum.albedo;p.normal[i]=sum.normal;
    p.coverage[i]=sum.sky;p.sharp[i]=sum.sharp;
}
} // namespace lantern::rt
