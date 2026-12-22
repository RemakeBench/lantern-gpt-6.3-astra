#pragma once
#include "render_shared.h"

namespace lantern::rt {

// Integer scrambling, then a Weyl sequence per dimension. The frame number never
// enters a sampling key. Reordering the render queue does not alter the image.
HD unsigned scramble(unsigned a) {
    a^=a>>16;a*=0x7feb352du;a^=a>>15;a*=0x846ca68bu;a^=a>>16;return a;
}
HD float unitFloat(unsigned a){return float(a>>8)*(1.f/16777216.f);}
HD float fractf(float a){return a-floorf(a);}
struct RNG {
    unsigned state;
    HD float next(){state+=0x9e3779b9u;return unitFloat(scramble(state));}
};
HD float sq(float a){return a*a;}
HD float pow5(float a){return sq(sq(a))*a;}
HD V reflected(V d,V n){return d-2*dot(d,n)*n;}
HD V limited(V a,float cap){return a*fminf(1.f,cap/fmaxf(1.e-12f,maxc(a)));}
HD V tangent(V n){
    return fabsf(n.z)<.92f?norm(V{-n.y,n.x,0}):norm(V{0,-n.z,n.y});
}
HD V cosineDir(V n,float a,float b){
    V x=tangent(n),y=cross(n,x);
    return sqrtf(a)*(x*cosf(tau*b)+y*sinf(tau*b))+n*sqrtf(fmaxf(0,1-a));
}
HD V disk(V n,float r,float a,float b){
    V x=tangent(n);
    return norm(n+(r*sqrtf(a))*(cosf(tau*b)*x+sinf(tau*b)*cross(n,x)));
}
HD float noise(float x,float y){
    float ix=floorf(x),iy=floorf(y);
    x-=ix;y-=iy;x=x*x*(3-2*x);y=y*y*(3-2*y);
    constexpr unsigned a=0xae4d23c1u,b=0xb5297a4du;
    unsigned key=unsigned(int(ix))*a+unsigned(int(iy))*b;
    return mix(mix(unitFloat(scramble(key)),unitFloat(scramble(key+a)),x),
               mix(unitFloat(scramble(key+b)),unitFloat(scramble(key+a+b)),x),y);
}
HD float filterNoise(float x,float y,float freq,float footprint) {
    float f=1-smoothstep(.29f,.83f,footprint*freq);
    return f>0?mix(.5f,noise(x*freq,y*freq),f):.5f;
}

// Return the two local slopes and valley depth of a creased insulation sheet.
// The nearest two displaced pin sites define a bisector. Its signed distance
// gives a rounded, narrow fold running into the next fold at a three-way joint.
// Filtering widens the profile before suppressing subpixel folds.
LAN_DEV V foilFold(float x,float y,float fp){
    float visible=1-smoothstep(.12f,.49f,fp);
    if(visible<=0)return {};
    int ix=int(floorf(x)),iy=int(floorf(y));
    float d0=32,d1=32;
    V first,second;
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
        unsigned h=scramble(unsigned(ix+i)*0x932d874fu+unsigned(iy+j)*0x8651437bu);
        V p{ix+i+.11f+.78f*unitFloat(h)-x,iy+j+.11f+.78f*unitFloat(scramble(h+9))-y,0};
        float d=len2(p);
        if(d<d0){second=first;d1=d0;first=p;d0=d;}
        else if(d<d1){second=p;d1=d;}
    }
    V axis=first-second;
    float inv=1/sqrtf(fmaxf(1.e-8f,len2(axis)));
    float distance=.5f*(d1-d0)*inv;
    float valley=1-smoothstep(.015f,.17f+.42f*fp,distance);
    float slope=valley*smoothstep(0,.036f+.55f*fp,distance);
    return visible*(axis*(inv*slope)+V{0,0,valley});
}

// A few tapering, slightly curved score marks from a single tool strike. Keep
// the entire cluster within a jittered patch so none stop at a lattice border.
LAN_DEV float scratches(float u,float v,float span,float fp,float activity){
    float cell=.049f+.116f*smoothstep(.36f,1.72f,span);
    float px=fp/cell;
    if(px>.08f||activity<.075f)return 0;
    float x=(.934f*u-.357f*v)/cell+14.27f;
    float y=(.934f*v+.357f*u)/cell+4.38f;
    int ix=int(floorf(x)),iy=int(floorf(y));
    unsigned seed=scramble(unsigned(ix)*0x47ad873bu+unsigned(iy)*0x7f945c2bu);
    float strength=smoothstep(.02f,.29f,activity-.79f*unitFloat(seed));
    if(strength<=0)return 0;
    x-=ix+.354f+.28f*unitFloat(scramble(seed+31));
    y-=iy+.362f+.28f*unitFloat(scramble(seed+73));
    float angle=pi*unitFloat(scramble(seed+33)),cs=cosf(angle),sn=sinf(angle);
    float s=cs*x-sn*y,t=sn*x+cs*y;
    float result=0;
    if(fabsf(t)<.16f&&fabsf(s)<.35f){
        float bend=.51f*(unitFloat(scramble(seed+61))-.5f);
        for(int i=-1;i<=1;i++){
            unsigned k=scramble(seed+unsigned(1+i)*7897u+1);
            float a=unitFloat(k),b=unitFloat(scramble(k+29));
            float axial=s+(a-.5f)*.12f;
            float length=(i?.115f:.178f)+.085f*b;
            float tip=1-smoothstep(.58f*length,length,fabsf(axial));
            float lateral=t+i*(.018f+.035f*b)+axial*(bend*axial+.125f*(a-.5f));
            float r=(.0036f+.0058f*a)*tip;
            float blur=.74f*px+.0011f;
            float mark=clamp01(.5f+(r-fabsf(lateral))/(2*blur))*fminf(1,r/blur);
            result=fmaxf(result,mark*(i?.55f:1.f)*(.58f+.42f*b));
        }
    }
    return result*strength*(1-smoothstep(.025f,.08f,px));
}

// Recover distance to a physical edge from the planar patches of Kit's milled
// plates and rounded boxes. Other meshes rely on their sculpted edge/AO masks.
LAN_DEV float jointBand(V local,V unit,V a,V b,V c,V dimensions,float span,float fp) {
    float d=1.e3f;
    if(fabsf(unit.z)>.9999f&&c.x==0&&c.y==0&&a.z==b.z&&a.z==c.z){
        V ab=(a-b)*dimensions,ap=local-b*dimensions;
        d=fabsf(ap.x*ab.y-ap.y*ab.x)/sqrtf(fmaxf(1.e-15f,len2(ab)));
    }else if(maxc(vabs(unit))>.9999f&&maxc(vabs(a))==.5f&&maxc(vabs(b))==.5f&&maxc(vabs(c))==.5f){
        V delta=vmax(vmax(vabs(a),vabs(b)),vabs(c))*dimensions-vabs(local);
        d=minc(delta+vabs(unit));
    }
    float radius=.0023f+.026f*fminf(1.38f,span);
    return (1-smoothstep(0,radius+.55f*fp,d))*radius/(radius+.55f*fp);
}

struct Surface {
    V p,n,ng,base,Le;
    float rough,metal,coat,ior,ao;
    int kind;
    bool front;
};

LAN_DEV Surface surface(const Params& p,const Ray& ray,const Hit& h,float footprint) {
    const Instance& inst=p.instances[h.inst];
    const MeshOffset m=p.meshes[inst.mesh];
    const Tri tri=p.triangles[m.tri+h.tri];
    const Vertex* verts=p.vertices+m.vertex;
    Vertex a=verts[tri.a],b=verts[tri.b],c=verts[tri.c];
    float w=1-h.u-h.v;
    T xf=atTime(inst,(ray.time-.5f)*p.cam.shutter);
    V normal=w*a.n+h.u*b.n+h.v*c.n;
    V geom=cross(b.p-a.p,c.p-a.p);
    V tx=cross(xf.y,xf.z),ty=cross(xf.z,xf.x),tz=cross(xf.x,xf.y);
    float orientation=dot(tx,xf.x)<0?-1.f:1.f;
    V n=orientation*norm(tx*normal.x+ty*normal.y+tz*normal.z);
    V ng=orientation*norm(tx*geom.x+ty*geom.y+tz*geom.z);
    if(len2(n)<.5f)n=ng;
    if(dot(n,ng)<0)ng=-ng;
    bool front=dot(ng,ray.d)<=0;
    if(!front){n=-n;ng=-ng;}
    if(dot(n,ray.d)>-.001f)n=norm(n-(dot(n,ray.d)+.002f)*ray.d);
    V hit=ray.o+ray.d*h.t;
    float edge=clamp01(w*a.edge+h.u*b.edge+h.v*c.edge);
    float ao=clamp01(w*a.ao+h.u*b.ao+h.v*c.ao);
    Material mat=p.materials[inst.mat<0?tri.mat:inst.mat];
    if(p.clay){
        // A luminous filament still emits. The structure, including lettering,
        // receives one neutral diffuse finish, independent of all surface masks.
        if(mat.kind==GLASS||mat.kind==WATER)
            return {hit,n,ng,V{.94f},mat.emission,.02f,0,0,mat.ior,1,mat.kind,front};
        return {hit,n,ng,V{.49f},mat.emission,.61f,0,0,1,1,PLAIN,front};
    }
    V base=mat.base,Le=mat.emission;
    int kind=mat.kind;
    float rough=mat.rough,metal=mat.metal,coat=mat.coat;
    if(kind!=PLAIN) {
        V dimensions={len(xf.x),len(xf.y),len(xf.z)};
        V local=(w*a.p+h.u*b.p+h.v*c.p)*dimensions*mat.scale;
        float u=local.x+.663f*local.z+.114f*local.y;
        float v=local.y+.708f*local.z-.179f*local.x;
        float fp=footprint*mat.scale/(.25f+.75f*fabsf(dot(n,ray.d)));
        // Derive the phase from object data. A translating or rotating prop must
        // carry every nick with it even when adjacent animated text changes.
        V phase=dimensions*.47f+mat.base*.73f;
        float patina=filterNoise(u+phase.x+.17f*phase.z,v+phase.y,4.5f,fp);
        float grain=filterNoise(u,v,82,fp);
        float fine=filterNoise(v+.073f,u-.31f,310,fp);
        float touch=mat.touch,wear=mat.wear;
        V ut=norm(xf.x+xf.z*.62f),vt=norm(xf.y+xf.z*.76f);
        if(kind==PAINT||kind==METAL||kind==RUBBER||kind==MIRROR) {
            float pits=filterNoise(1.9f*u+.018f,v-.23f,20,fp);
            float crack=filterNoise(5.7f*u-.18f,1.1f*v,132,2*fp);
            float scar=(.46f*grain+.31f*fine+.23f*pits);
            float abrasion=smoothstep(.78f,.89f,crack)*touch;
            float cavity=1-ao;
            float soot=wear*(.65f*cavity+.46f*smoothstep(.56f,.9f,patina)*pits);
            float chipField=scar+.24f*edge+.091f*touch+.12f*(patina-.5f)+.16f*abrasion;
            float damage=smoothstep(.98f-.31f*wear,1.03f-.31f*wear,chipField)*fminf(1,wear*6);
            float primer=smoothstep(.93f-.31f*wear,.98f-.31f*wear,chipField)*fminf(1,wear*6);
            float relief=.026f*wear+.012f*rough;
            base*=1+(patina-.5f)*.36f*wear+(fine-.5f)*.1f;
            base*=1-fminf(.72f,soot);
            rough=rough+(grain-.5f)*(.12f*wear+.06f)+.17f*soot-.12f*touch*patina;
            if(kind==PAINT){
                // Heat and boot traffic leave irregular oxides in the joints.
                // Contact polishing is broader and less deep than tool damage.
                V extent=dimensions*mat.scale;
                float span=maxc(vmax(vabs(a.p),vmax(vabs(b.p),vabs(c.p)))*extent);
                float seam=jointBand(local,normal,a.p,b.p,c.p,extent,span,fp);
                float boundary=clamp01(.87f*seam+.52f*edge+1.28f*cavity);
                float plume=filterNoise(u*1.9f+.17f*v+.867f,v*.46f-.11f*u,16,1.9f*fp);
                float streak=filterNoise(1.03f*u-.39f*v-.202f,v*.37f+.08f*u,7.6f,fp*1.19f);
                float residue=smoothstep(.25f,.81f,.47f*plume+.31f*streak+.22f*grain);
                float stain=wear*(boundary*(.29f+1.14f*residue)+.105f*residue);
                float polish=touch*smoothstep(.37f,.84f,.46f*patina+.54f*plume);
                float activity=wear*(.58f+.94f*boundary+.84f*touch);
                float scores=scratches(u+.117f*phase.x,v+.127f*phase.y,span,fp,activity);
                base*=1-stain*V{.34f,.46f,.54f};
                base*=1+.131f*wear*(streak-.5f)+.093f*polish;
                rough+=.17f*stain-.081f*polish;
                coat*=1-.44f*stain;
                base=mix(base,V{.17f,.096f,.056f},.8f*primer);
                base=mix(base,V{.32f,.34f,.37f}*(.6f+.8f*pits),damage);
                V cut=mix(V{.39f,.352f,.29f},V{.126f,.089f,.061f},smoothstep(.12f,.43f,luma(base)));
                base=mix(base,cut,scores*.57f);
                metal=mix(metal,.92f,damage);
                rough=mix(rough,.34f,damage);
                metal=mix(metal,.52f,scores);
                rough=mix(rough,.28f,scores);
                coat*=(1-primer)*(1-.67f*scores);
                relief+=.04f*primer+.09f*scores;
            }
            if(kind==METAL){
                // Fine, intersecting drawn-grain lines. Their tails fall away
                // before they alias. Avoid the high-contrast bars of a single
                // stretched lattice across the whole width of a retaining ring.
                float drawn=filterNoise(1.94f*u-.023f*v,.17f*v+.019f*u,690,fp*1.92f);
                float polish=filterNoise(.41f*v-.17f*u,1.26f*u+.055f*v,1180,fp*1.31f);
                float brush=.63f*(drawn-.5f)+.37f*(polish-.5f);
                base*=1.f+.093f*brush;
                rough+=.084f*brush;
                metal*=1.f-.3f*soot;
            }
            if(kind==MIRROR){metal=1;relief=.002f*wear;rough=mat.rough+wear*.02f*grain;}
            if(kind==RUBBER){rough+=.15f*(grain-.5f);base=mix(base,V{.09f},.24f*damage);}
            n=norm(n+relief*(ut*(fine-.5f)+vt*(grain-.5f)));
        } else if(kind==FOIL){
            // Broad tension across the tie points, branching folds stretched
            // with the strip, and a second layer of smaller transverse creases.
            float g1=filterNoise(1.1f*u+.61f*v,.54f*v-.27f*u,27,fp*1.25f)-.5f;
            float g2=filterNoise(.93f*v-.39f*u,1.1f*u+.66f*v,35,fp*1.4f)-.5f;
            float a=.81f*u+.586f*v,b=.81f*v-.586f*u;
            V f=foilFold(a*103+g2*.57f+13.7f,b*48+g1*.43f,fp*103);
            V g=foilFold(b*214+g1*.93f,a*148+g2*.89f+37.2f,fp*214);
            float dx=.53f*f.x+.235f*g.y+.24f*g1;
            float dy=.28f*f.y+.35f*g.x+.27f*g2;
            V sx=norm(xf.x),sy=norm(xf.y),sz=norm(xf.z);
            V A=norm(sx+.114f*sy+.663f*sz),B=norm(sy-.179f*sx+.708f*sz);
            V slope=(.81f*dx-.586f*dy)*A+(.586f*dx+.81f*dy)*B;
            n=norm(n+slope-dot(n,slope)*n);
            base*=(1-.155f*f.z-.077f*g.z)*(.94f+.12f*grain);
            metal=1;rough+=.071f*f.z+.044f*g.z+.057f*(fine-.5f);
        } else if(kind==FABRIC){
            // Two irregular, locally bent yarn families. The footprint of the
            // narrow axis governs each lobe independently. Multiplying two
            // periodic weave signals produces false low frequencies on sleeves.
            float U=.906f*u+.423f*v+.0013f*(grain-.5f);
            float W=.906f*v-.423f*u+.00077f*(fine-.5f);
            float warp=filterNoise(U,.145f*W,1540,fp*1.27f)-.5f;
            float weft=filterNoise(W,.179f*U,1305,fp*1.32f)-.5f;
            float tuft=filterNoise(.83f*u-.59f*v,.34f*u+.71f*v,433,fp*1.18f)-.5f;
            float thread=.52f*warp+.48f*weft;
            base*=1+.219f*thread+.109f*tuft+.076f*(grain-.5f)+.28f*wear*(patina-.55f);
            n=norm(n+(.084f*(grain-.5f)+.09f*warp)*ut+(.055f*tuft+.085f*weft)*vt);
            rough+=.084f*thread+.053f*tuft;
        } else if(kind==LEAF){
            float speck=filterNoise(u,v,120,fp);
            base*=.89f+.18f*grain+.11f*(speck-.5f);
            n=norm(n+.086f*(grain-.5f)*ut+.056f*(speck-.5f)*vt);
            coat=fmaxf(.18f,coat);
        } else if(kind==CRT){
            float scan=(1-smoothstep(.00035f,.0013f,fp))*cosf(local.y*3640);
            Le*=.94f+.13f*scan;
        } else if(kind==GLASS){
            float r=len(V{u-.017f,(v+.009f)*.67f,0});
            float print=smoothstep(.58f,.83f,patina)*(.5f+.5f*sinf(r*12400))*(1-smoothstep(.00012f,.0004f,fp));
            rough+=wear*(.15f*print+.06f*grain);
            base*=1-wear*(.085f*print+.024f*grain);
        }
        if(dot(n,ng)<.02f||dot(n,ray.d)>-.002f)n=ng;
    }
    return {hit,n,ng,vmax(base,0.f),Le,fminf(1,fmaxf(.02f,rough)),clamp01(metal),clamp01(coat),
            mat.ior,ao,kind,front};
}

struct Lobe {
    V F0;
    float alpha,clearAlpha,diffuseProb,layerProb,leafProb;
};
LAN_DEV Lobe lobes(const Surface& s,float ndv) {
    V f0=mix(V{.039f},s.base,s.metal);
    float a=fmaxf(.001f,sq(s.rough));
    float l=s.coat*.12f;
    float spec=mix(.29f,.99f,s.metal)+pow5(1-ndv)*.45f*(1-s.metal);
    float d=fmaxf(0,1-spec)*(1-l);
    return {f0,a,fmaxf(.008f,a*.25f),d,l,s.kind==LEAF?.39f:0.f};
}
LAN_DEV V schlick(V f0,float v){return f0+(1-f0)*pow5(1-clamp01(v));}

// Sample visible GGX microfacet normals in the ellipsoid's projected hemisphere.
LAN_DEV V sampleGGX(V n,V wo,float alpha,float r,float angle){
    V x=tangent(n),y=cross(n,x);
    V v=norm(V{alpha*dot(wo,x),alpha*dot(wo,y),dot(wo,n)});
    float l=v.x*v.x+v.y*v.y;
    V a=l<1.e-14f?V{1,0,0}:V{-v.y,v.x,0}/sqrtf(l);
    V b=cross(v,a);
    float u=sqrtf(r)*cosf(tau*angle);
    float w=mix(sqrtf(fmaxf(0,1-u*u)),sqrtf(r)*sinf(tau*angle),.5f+.5f*v.z);
    V h=a*u+b*w+v*sqrtf(fmaxf(0,1-u*u-w*w));
    return norm(x*(h.x*alpha)+y*(h.y*alpha)+n*fmaxf(0,h.z));
}
LAN_DEV V sampleBSDF(const Surface& s,const Lobe& l,V wo,RNG& rng){
    float k=rng.next(),u=rng.next(),v=rng.next();
    if(k<l.diffuseProb)return cosineDir(k<l.leafProb*l.diffuseProb?-s.n:s.n,u,v);
    float alpha=k>1-l.layerProb?l.clearAlpha:l.alpha;
    V h=sampleGGX(s.n,wo,alpha,u,v);
    V wi=reflected(-wo,h);
    // A reflected lobe below the horizon is a rejected sample, not transmission.
    return dot(wi,s.n)>0?wi:V{};
}
struct GGX {float f,pdf;};
LAN_DEV GGX ggx(float nv,float nl,float nh,float a) {
    float a2=a*a;
    float d=a2/(pi*sq((1-nh*nh)+nh*nh*a2));
    float gv=sqrtf(a2+(1-a2)*nv*nv),gl=sqrtf(a2+(1-a2)*nl*nl);
    return {.5f*d/fmaxf(1e-7f,nl*gv+nv*gl),.5f*d/(gv+nv)};
}
// Return f_r times |N.L| and the full directional mixture density.
struct Eval {V value;float pdf;};
LAN_DEV Eval evalBSDF(const Surface& s,const Lobe& l,V wo,V wi){
    float nl=dot(s.n,wi),nv=fmaxf(.0001f,dot(s.n,wo));
    if(nl<=0){
        if(l.leafProb>0&&nl<0){
            float tr=-nl/pi;
            return {tr*V{.44f,.52f,.36f}*s.base,tr*l.diffuseProb*l.leafProb};
        }
        return {{},0};
    }
    V h=norm(wo+wi);
    float nh=clamp01(dot(h,s.n)),vh=clamp01(dot(wo,h));
    auto base=ggx(nv,nl,nh,l.alpha);
    V f=schlick(l.F0,vh);
    float grazing=.5f+2*s.rough*sq(vh);
    float roughDiffuse=(1+(grazing-1)*pow5(1-nl))*(1+(grazing-1)*pow5(1-nv));
    V diff=s.base*((1-s.metal)*roughDiffuse/pi)*(1-f);
    if(l.leafProb>0)diff*=.72f;
    if(s.kind==FABRIC)diff+=s.base*(.21f*pow5(1-vh));
    V sum=diff+f*base.f;
    float pdf=nl/pi*l.diffuseProb*(1-l.leafProb)+(1-l.diffuseProb-l.layerProb)*base.pdf;
    if(l.layerProb>0) {
        auto clear=ggx(nv,nl,nh,l.clearAlpha);
        float Fc=s.coat*(.04f+.96f*pow5(1-vh));
        sum=sum*(1-Fc)+Fc*clear.f;
        pdf+=l.layerProb*clear.pdf;
    }
    return {sum*nl,pdf};
}

// The Fresnel energy split is separate from the sampling decision. This lets
// a camera path transmit an unbroken image of a luminous display and still
// trace a physically weighted specular reflection from its protective pane.
LAN_DEV float dielectric(const Surface& s,V incident,V& transmitted){
    float eta=s.front?1.f/s.ior:s.ior,cosi=fmaxf(0,-dot(s.n,incident));
    float sint2=eta*eta*(1-cosi*cosi);
    float cost=sqrtf(fmaxf(0,1-sint2));
    float F=sint2>=1?1.f:.5f*(sq((eta*cosi-cost)/(eta*cosi+cost))+sq((cosi-eta*cost)/(cosi+eta*cost)));
    transmitted=norm(incident*eta+s.n*(eta*cosi-cost));
    return clamp01(F);
}
LAN_DEV V scatterGlass(V d,const Surface& s,RNG& rng){
    if(s.rough>.03f){
        float u=rng.next(),v=rng.next();
        d=disk(d,.55f*sq(s.rough),u,v);
    }
    return d;
}
} // namespace lantern::rt
