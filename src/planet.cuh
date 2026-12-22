#pragma once
#include "planet.h"

namespace lantern::orbital {

// Local equal-scale coordinates on a tangent chart. One unit = one kilometre.
struct Q {
    float x,y;
    HD Q operator-() const {return {-x,-y};}
    HD Q operator+(Q b) const {return {x+b.x,y+b.y};}
    HD Q operator-(Q b) const {return {x-b.x,y-b.y};}
    HD Q operator*(float k) const {return {x*k,y*k};}
    HD Q operator/(float k) const {return *this*(1/k);}
};
HD Q rotate(Q a,float t) {
    float c=cosf(t),s=sinf(t); return {a.x*c-a.y*s,a.x*s+a.y*c};
}
HD float sq(float x){return x*x;}
HD float rr(Q a) {return sq(a.x)+sq(a.y);}
HD float curve(float x){return x*x*(3-2*x);}
HD V extinction(V x){return {expf(-x.x),expf(-x.y),expf(-x.z)};}
HD Q tangent(const Planet& p,V v){return {dot(v,p.east),dot(v,p.north)};}
HD Q chart(const Planet& p,V n) {
    return tangent(p,n)*earthRadiusKm+Q{p.drift,.17f*p.drift};
}

// Unsigned operations keep the same noise field for all frames and both targets.
constexpr uint32_t hx=0x9e3779b9u,hy=0x671dd6abu;
HD float unit(uint32_t h) {
    h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16;
    return float(h>>8)*(1.f/16777216.f);
}
HD uint32_t key(int i,int j){return uint32_t(i)*hx+uint32_t(j)*hy;}
HD float value(Q a) {
    float i=floorf(a.x),j=floorf(a.y),tx=curve(a.x-i),ty=curve(a.y-j);
    uint32_t h=key(int(i),int(j));
    return 2*mix(mix(unit(h),unit(h+hx),tx),mix(unit(h+hy),unit(h+hx+hy),tx),ty)-1;
}
HD float field(Q p,float pixel,int bands,float persistence=.57f){
    float sum=0,amp=1;
    for(int i=0;i<bands && pixel<1.3f;++i){
        sum+=amp*(1-smoothstep(.3f,1.3f,pixel))*value(p);
        p={1.635f*p.x-1.213f*p.y+21.47f,1.213f*p.x+1.635f*p.y-5.82f};
        amp*=persistence;
        pixel*=2.036f;
    }
    return sum;
}
HD float ridgeDistance(Q p) {
    // Distance to the nearest town centre. Nine cells avoid clipped kernels at boundaries.
    float x=floorf(p.x),y=floorf(p.y),d=2;
    for(int j=-1;j<2;++j)for(int i=-1;i<2;++i) {
        uint32_t h=key(int(x)+i,int(y)+j);
        Q dt={p.x-x-i-.12f-.76f*unit(h),p.y-y-j-.12f-.76f*unit(h+731u)};
        d=fminf(d,rr(dt)*(.53f+unit(h+176u)));
    }
    return d;
}

// The two scale heights are integrated separately. Each sample's incident sunlight
// takes a second slant path out to space. A negative solar elevation can therefore
// illuminate a high layer while the ground below remains in shadow.
constexpr float H0=8.1f,H1=1.35f;
constexpr V betaR={.0058f,.01355f,.0331f},betaM={.004f,.0039f,.0037f};
HD float slant(float mu,float H) {
    float h=.5f*mu;
    return H/(h+sqrtf(h*h+2*H/(pi*earthRadiusKm)));
}
HD V solarT(float mu,float alt) {
    V od=betaR*(slant(fabsf(mu),H0)*expf(-alt/H0))+
         betaM*(slant(fabsf(mu),H1)*expf(-alt/H1));
    float cover=1;
    if(mu<0) {
        // Full chord at the tangent altitude, less the outgoing near segment.
        float s=sqrtf(fmaxf(0.f,1-mu*mu));
        float hmin=alt-(earthRadiusKm+alt)*mu*mu/(1+s);
        if(hmin< -1.5f) return {};
        cover=smoothstep(-1.5f,1.5f,hmin);
        od=betaR*(sqrtf(tau*earthRadiusKm*H0)*expf(-hmin/H0))+
           betaM*(sqrtf(tau*earthRadiusKm*H1)*expf(-hmin/H1))-od;
    }
    return extinction(vmax(od,0))*cover;
}
struct Aerial {
    V scatter,transmission;
};
HD Aerial atmosphere(float rayHeight,float h,float sunDotPoint,float sunDotRay,float night) {
    // h >= 0 integrates between the last opaque surface and the top of
    // atmosphere. h < 0 sees both sides of a chord above the limb.
    if(rayHeight>84) return {V{},V(1)};
    const float R=earthRadiusKm;
    float g=.792f;
    float phaseR=3.f/(16*pi)*(1+sq(sunDotRay));
    float m=fmaxf(.01f,1+g*g-2*g*sunDotRay);
    float phaseM=(1-g*g)/(4*pi*m*sqrtf(m));
    V flux={3.48f,3.54f,3.64f};
    V moon=V(.0015f,.009f,.039f)*night;
    bool chord=h<0;
    float end=chord?0:sqrtf(fmaxf(0.f,(h-rayHeight)*(2*R+h+rayHeight)));
    float span=sqrtf(fmaxf(0.f,(84-rayHeight)*(2*R+84+rayHeight)))-end;
    V trans=1,front={},back={};
    // Non-uniform quadratic steps resolve the dense aerosol layer near h=0.
    constexpr int steps=9;
    for(int i=0;i<steps;++i) {
        float ds=span*(2*i+1)/(steps*steps);
        float dist=end+span*(i*(i+1)+.5f)/(steps*steps);
        float rad=sqrtf(sq(R+rayHeight)+sq(dist));
        float alt=fmaxf(0.f,rad-R);
        V r=betaR*expf(-alt/H0),a=betaM*expf(-alt/H1);
        V od=r+a,at=extinction(od*ds);
        V source=(V(.67f,.94f,1.19f)*r*phaseR+a*(phaseM*.94f))*flux/(od+1.e-11f);
        V light=solarT((sunDotPoint-sunDotRay*dist)/rad,alt);
        front=front*at+(source*light+moon)*(1-at);
        if(chord) {
            V other=solarT((sunDotPoint+sunDotRay*dist)/rad,alt);
            back+=trans*(source*other+moon)*(1-at);
        }
        trans*=at;
    }
    return {front+trans*back,chord?trans*trans:trans};
}

// Convective towers grow under an ice anvil. Every slice through the storm
// samples the SAME continuous cloud top, so the lit caps line up with their
// shoulders and the shadows cast into the next spiral band.
struct StormColumn {
    float water,top,highlight;
};
HD StormColumn convection(const Planet& p,Q km,float pixel,float z=10.5f,float projected=0) {
    float w=1/p.radius,f=pixel*w,foot=w*sqrtf(sq(pixel)+sq(projected));
    Q a=km*w;
    float r=sqrtf(rr(a));
    if(r>=1.67f) return {};
    float outer=1-smoothstep(.74f,1.61f,r);
    float shear=smoothstep(.036f,.61f,r);
    float dx=field(a*3.4f+Q{56,17},foot*3.4f,5);
    float dy=field(a*4.7f+Q{33,11},foot*4.7f,5);
    Q volume={sinf(1.14f*z),cosf(1.27f*z)};
    float tufts=field(a*19.f+Q{7,43}+volume*.37f,f*19.f,4,.63f);
    Q q=a+volume*(.008f*shear)+Q{dx,dy}*(.013f+.054f*shear)+Q{tufts,-tufts}*(.004f+.007f*shear);
    float d=sqrtf(rr(q));

    // A tilted, ragged eye open to lower cloud. Parcels are advected through
    // a logarithmic radial shear. Two rates of rotation pull apart the bands.
    float billow=field(a*56+Q{11,9}+volume*1.21f,f*73,4,.61f);
    float iceGrain=field(a*133+Q{49,12}+volume*1.9f,f*168,3,.57f);
    float wall=sqrtf(sq(.96f*q.x)+sq(1.08f*q.y+.09f*q.x))+.008f*tufts+.005f*billow;
    float eye=.009f+.991f*smoothstep(.058f,.132f,wall);
    float rim=expf(-sq((wall-.123f)/.049f));
    float theta=logf(.154f+mix(r,d,.41f));
    Q wind=rotate(q,4.62f*theta+.088f*dy+.5f);
    Q ice=rotate(q,5.51f*theta+.061f*dx-.63f);
    Q arm=wind/fmaxf(.04f,d);
    float lanes=field(wind*3.7f+Q{-2,8},foot*18.f,5,.59f);
    float fine=field(ice*11.9f+Q{9,19}+volume*.41f,foot*65.f,5,.60f);
    float bands=.19f*(arm.x*arm.x-arm.y*arm.y)+.23f*arm.y+.39f*lanes+.24f*fine;
    float core=1-smoothstep(.14f,.62f,d);
    float mass=.415f-.59f*d+bands+.36f*core+.32f*rim+.12f*billow+.115f*dy;
    float water=smoothstep(-.19f,1.23f,mass)*eye*outer;

    // Convective heads occupy pockets along the leading edges. Eroding their
    // shoulders at successively smaller scales breaks up the ice shelf.
    Q parcel=rotate(a,1.13f*logf(.2f+r)+.24f)*22.4f+Q{dy,dx+.4f*tufts}*.24f+volume*.48f;
    float cap=1-smoothstep(.012f,.40f,ridgeDistance(parcel));
    cap=mix(cap,.57f,smoothstep(.004f,.021f,foot));
    float active=smoothstep(-.30f,.73f,.71f*lanes+.39f*dx+.22f*tufts+.53f*rim);
    float convectiveMix=.34f+.66f*active;
    float top=8.17f+1.95f*core+2.62f*rim+1.13f*lanes+.84f*fine+.65f*dy+
              convectiveMix*(1.16f*tufts+.65f*billow+.43f*iceGrain)+(cap-.29f)*(.57f+2.98f*active);
    float crest=smoothstep(.18f,.89f,.55f*tufts+.25f*billow+.36f*lanes+.32f*rim);
    return {water*p.storm,top,.82f+.09f*dx+.15f*active+.63f*crest};
}

struct Weather {
    float opacity,height;
};
HD Weather cirrus(Q km,float pixel,float layerPhase=0) {
    // Elongated high-altitude fibres follow the jet stream.
    Q q={km.x*.46f,km.y+km.x*.15f};
    q.y+=33*field(q*.0043f+Q{14,37},pixel*.0043f,4);
    float stream=field(q*.010f+Q{40,-11},pixel*.010f,6);
    float fibres=field(Q{q.x*.021f,q.y*.091f},pixel*.065f,5,.63f);
    float veil=.37f*smoothstep(.19f,1.42f,stream+.42f*fibres);
    float net=1-(1-veil);
    float finish=field(km*.65f+Q{6+.65f*layerPhase,36+1.42f*layerPhase},pixel*.65f,4);
    return {net,.29f*veil+.17f*fibres+.26f*finish};
}
HD Weather cumulus(const Planet& p,Q km,float pixel) {
    Q q=rotate(km,-.37f);
    float warp=field(q*.011f+Q{2,-19},pixel*.011f,4);
    q=q+Q{17*warp,24*warp};
    float synoptic=field(q*.0043f+Q{-8.2f,5.f},pixel*.0043f,5);
    Q parcel=p.storm>0?Q{q.x*.73f,q.y*.98f}:Q{q.x*.56f,q.y*1.16f};
    float cell=field(parcel*.043f+Q{31.4f,4.9f},pixel*.043f,6,.63f);
    float hummock=field(km*.26f+Q{54.8f,62.5f},pixel*.26f,5,.68f);
    float cellEdge=.5f-.82f*fabsf(cell);
    float density=.54f*synoptic+.34f*warp+.25f*cellEdge+.49f*cell+.44f*hummock;
    if(p.storm>0) {
        // Warm, moist parcels organize into larger banks. Elsewhere isolated
        // towers die back to translucent scraps at the edges of the storm.
        float region=field(q*.0035f+Q{58,-7},pixel*.0035f,4);
        float broad=field(parcel*.021f+Q{16,52},pixel*.021f,5,.57f);
        float clumping=smoothstep(-.34f,.47f,.77f*region+.25f*synoptic-.35f*warp);
        float cloud=.53f*synoptic+.33f*warp+.18f*cellEdge+.092f*region
                   +mix(.51f,.30f,clumping)*cell+mix(.08f,.32f,clumping)*broad
                   +mix(.36f,.17f,clumping)*hummock;
        float coverage=smoothstep(.125f,.54f,sqrtf(rr(km))/p.radius);
        float opacity=smoothstep(.193f,.91f,cloud)*coverage;
        return {opacity,cloud+.32f*hummock+.14f*broad};
    }
    return {smoothstep(.22f,.92f,density),density+.46f*hummock};
}

HD float leg(Q p,Q first,Q last) {
    Q segment=last-first,q=p-first;
    float t=clamp01((q.x*segment.x+q.y*segment.y)/rr(segment));
    return rr(q-segment*t);
}
HD float roadLight(float distance2,float size,float f) {
    float width2=size*size+sq(.59f*f);
    float d=distance2/width2;
    return (expf(-d)+.087f*expf(-d*.089f))*(size/sqrtf(width2));
}
// A transport spine follows the river to the delta. Feeder routes branch
// from its stations to the estuary and port towns. Bends and the thin
// streetlights remain anchored to the same geographical coordinates.
HD float corridors(Q a,float f,float detail,float light) {
    if(a.x< -1.32f||a.x>.12f||a.y<-.87f||a.y>1.14f) return 0;
    Q q=a+Q{field(a*14+Q{14,16},f*14,4),field(a*11+Q{-9,-17},f*11,4)}*.016f;
    q=q+Q{detail*.0024f,field(a*82+Q{17,12},f*82,3)*.0024f};
    Q high={-.871f,.319f},inlet={-.754f,.075f},bend={-.663f,.008f};
    Q mid={-.558f,-.052f},port={-.501f,-.196f},delta={-.44f,-.294f};
    float trunk=fminf(leg(q,high,inlet),leg(q,inlet,bend));
    trunk=fminf(trunk,fminf(leg(q,bend,mid),leg(q,mid,port)));
    trunk=fminf(trunk,fminf(leg(q,port,delta),leg(q,delta,{-.37f,-.48f})));
    Q hill={-.556f,.285f},shelf={-.814f,-.117f},mouth={-.425f,-.023f};
    Q beach={-.662f,-.283f},quay={-.441f,.47f};
    float feeders=fminf(leg(q,mid,mouth),leg(q,mouth,{-.323f,.117f}));
    feeders=fminf(feeders,fminf(leg(q,bend,hill),leg(q,hill,quay)));
    feeders=fminf(feeders,fminf(leg(q,{-.961f,-.069f},shelf),leg(q,bend,shelf)));
    feeders=fminf(feeders,fminf(leg(q,port,beach),leg(q,beach,shelf)));
    feeders=fminf(feeders,fminf(leg(q,beach,{-.805f,-.426f}),leg(q,beach,{-.565f,-.385f})));
    feeders=fminf(feeders,fminf(leg(q,delta,{-.595f,-.377f}),leg(q,quay,{-.277f,.603f})));
    float nearest=fminf(trunk,feeders);
    if(nearest>.003f) return 0;
    float villages=field(a*49.f+Q{17,24},f*49.f,4,.59f);
    float lamps=field(a*294.f+Q{12,97},f*294.f,3);
    float density=smoothstep(-.57f,.67f,detail+.76f*villages+.13f*light);
    float lights=mix(smoothstep(.02f,.64f,lamps+.31f*light),.38f,smoothstep(.0009f,.0038f,f));
    float road=.175f*roadLight(trunk,.00137f,f)+.122f*roadLight(feeders,.00102f,f);
    float stops=smoothstep(.15f,.93f,villages+.57f*detail+.29f*lamps);
    float houses=.141f*expf(-nearest/.000083f)*stops*lights;
    return houses+road*(.19f+.70f*density)*(.57f+1.78f*lights);
}
HD V cityLights(Q a,float f,float coast,float river) {
    // A river or coastline seeds an urban corridor. Individual towns develop
    // blocks, bright intersections, isolated ports and a diffuse sodium halo.
    float population=field(a*5.1f+Q{11.3f,-7.2f},f*5.1f,5);
    float coastDensity=expf(-fabsf(coast)*17);
    float riverDensity=expf(-fabsf(river)*22);
    float network=.004f+1.8f*coastDensity+1.2f*riverDensity;
    Q cells=a*11.7f+Q{field(a*4+Q{8,12},f*4,3),field(a*4+Q{-10,-6},f*4,3)}*1.33f;
    float townShape=ridgeDistance(cells);
    float satellites=ridgeDistance(rotate(a*34,.73f));
    float town=expf(-townShape*44.f);
    float core=expf(-townShape*403.f);
    float development=(network+.37f*smoothstep(.33f,.97f,population))
                    *clamp01(.46f+.95f*population+.68f*town);
    float detail=field(rotate(a*76.f,.53f),f*76,4,.65f);
    Q blocks=rotate(a*423.f,.42f)+Q{detail,.74f*detail};
    float streets=field(blocks,f*423.f,3);
    float lit=smoothstep(.03f,.44f,detail*.55f+streets);
    float roads=smoothstep(.80f,.988f,cosf(blocks.x*2.8f)*cosf(blocks.y*1.5f));
    float blockLight=mix(lit+.48f*roads,.39f,smoothstep(.001f,.0045f,f));
    float ports=expf(-satellites*213.f);
    float delta=fminf(fabsf(coast-.011f),fabsf(river-.008f));
    float filament=expf(-delta/(.002f+f*.23f));
    float watts=development*(.006f+.21f*town+1.32f*core+.64f*ports)*(.07f+2.03f*blockLight);
    watts+=smoothstep(.15f,.89f,population+.75f*detail+.45f*ports)*network
          *(.002f+.18f*blockLight+.21f*filament);
    watts+=filament*(.11f+.23f*blockLight)*clamp01(.43f+.87f*detail+.68f*population);
    watts+=corridors(a,f,detail,blockLight);
    V hue=mix(V(1,.39f,.09f),V(1,.79f,.51f),smoothstep(.17f,1,detail-.58f*population));
    return hue*watts;
}

HD V surface(const Planet& p,V n,V d,V sun,Q km,float pixel,float shadow) {
    float w=1/p.halfWidth;
    Q a=km*w;float f=pixel*w;
    bool urban=p.mode==EarthShot::Dusk||p.mode==EarthShot::Sunrise;
    float muS=dot(n,sun),muV=fmaxf(0.f,-dot(n,d));
    float coarse=.34f*field(a*2.65f+Q{-23.3f,5.7f},f*2.65f,8,.59f);
    float fine=.064f*field(a*23.9f+Q{16.3f,14},f*23.9f,6,.58f);
    float coast=-a.x-(urban?.285f:.99f)+.19f*sinf(4.6f*a.y+.4f)+coarse+fine;
    float river=a.x+.58f+.24f*sinf(3*a.y+.4f)+.51f*coarse+1.6f*fine;
    float bank=smoothstep(.0007f,.003f+f,fabsf(river));
    float dry=bank*smoothstep(-.001f-f,.001f+f,coast);
    float forest=field(a*9+Q{-17,2},f*9,7);
    float relief=field(a*28+Q{18,2},f*28,6);
    float shallows=expf(-fabsf(coast)*29.f);
    V ocean=mix(V(.0018f,.023f,.062f),V(.016f,.152f,.185f),shallows);
    V soil=mix(V(.049f,.092f,.049f),V(.27f,.206f,.101f),smoothstep(-.51f,.92f,forest));
    soil*=clamp01(.86f+.31f*relief);
    V diffuse=mix(ocean,soil,dry);
    V land=diffuse*fmaxf(0.f,muS)*(3.5f/pi);
    if(muS>0 && dry<.99f) {
        V halfVec=norm(sun-d);
        float nh=fmaxf(0.f,dot(n,halfVec)),vh=fmaxf(0.f,-dot(d,halfVec));
        float rough=sq(.105f+.031f*relief);
        float dggx=rough/(pi*sq(1+(rough-1)*nh*nh));
        float fres=.021f+.979f*powf(clamp01(1-vh),5);
        float sparkle=1+.38f*field(km*.74f,pixel*.74f,3);
        land+=V(1,.97f,.90f)*(sparkle*(1-dry)*fres*dggx*.875f/fmaxf(.16f,muV));
    }
    land*=solarT(muS,0.f)*mix(1.f,.32f,shadow);
    if(urban) {
        V nightOcean={.0027f,.0047f,.013f},nightLand={.004f,.0053f,.009f};
        V night=mix(nightOcean,nightLand,dry);
        if(dry>0) {
            V cities=cityLights(a,f,coast,river)*dry;
            if(p.mode==EarthShot::Sunrise) {
                // Keep a darker stretch of coast under the title and credit.
                float u=a.x+.563f,v=a.y+.062f-.31f*u;
                float basin=expf(-sq(sq(u/.31f))-sq(v/.119f));
                float inlet=expf(-sq(u/.144f)-sq((v+.151f)/.094f));
                float quiet=fmaxf(basin,inlet);
                cities*=(1-.69f*quiet)/(1+3*quiet*maxc(cities));
            }
            night+=cities;
        }
        land+=night*smoothstep(.018f,-.18f,muS);
    }
    return land;
}

HD V cloudLight(Weather c,Weather neighbor,float cosSun,float h,float solarObstruction,float night) {
    float relief=clamp01(.53f+.75f*(c.height-neighbor.height)+.23f*(c.opacity-neighbor.opacity));
    float shade=.27f+.79f*relief;
    float fullness=.81f+.19f*c.opacity;
    V direct=V(.9f,.978f,1.05f)*shade*solarT(cosSun,h);
    direct*=(.06f+fmaxf(0.f,cosSun))*(1-.51f*solarObstruction);
    V indirect=V(.065f,.089f,.125f)*smoothstep(-.13f,.22f,cosSun);
    indirect+=V(.009f,.017f,.039f)*(night*shade);
    return fullness*(indirect+direct);
}
HD float normDistance(float tangentHeight,float altitude) {
    return sqrtf(fmaxf(0.f,(altitude-tangentHeight)*(2*earthRadiusKm+altitude+tangentHeight)));
}
struct Layer {
    Q km;
    float pixel,cosSun,cosView;
    Q shadowStep;
};
HD Layer layer(const Planet& p,V offset,V d,V sun,float b,float hmin,float h,float angle) {
    float t=normDistance(hmin,h);
    V n=(offset-d*t)/(earthRadiusKm+h);
    float view=t/(earthRadiusKm+h),light=dot(n,sun);
    float pixel=angle*(b-t)/sqrtf(fmaxf(view,.12f));
    return {chart(p,n),pixel,light,view,tangent(p,sun-n*light)/fmaxf(.16f,light)};
}
HD float weatherShadow(const Planet& p,Q km,float f) {
    float shadow=cirrus(km,f).opacity;
    if(p.storm>0) {
        StormColumn cloud=convection(p,km,f);
        shadow=1-(1-shadow)*expf(-cloud.water*.67f*fmaxf(0.f,cloud.top-5.8f));
    }
    return shadow;
}
HD V cyclone(const Planet& p,V offset,V d,V sun,float b,float hmin,float pixel,
             float haze,V base,float& h) {
    constexpr int layers=7;
    constexpr float dz=10.3f/layers;
    for(int i=0;i<layers;++i) {
        float z=5.9f+(i+.5f)*dz;
        Layer slice=layer(p,offset,d,sun,b,hmin,z,pixel);
        // Filter each slanted slice across the finite vertical path, too.
        float projected=.43f*dz*sqrtf(fmaxf(0.f,1-sq(slice.cosView)))/fmaxf(.08f,slice.cosView);
        StormColumn column=convection(p,slice.km,slice.pixel,z,projected);
        float thick=smoothstep(-1.85f,1.85f,column.top-z);
        float tauView=.46f*haze*dz*column.water*thick/fmaxf(.34f,slice.cosView);
        if(tauView<.0001f) continue;
        float alpha=1-expf(-tauView);

        // Integrate an oblique path to the light from this slice. A cap casts
        // a blue shadow over the lower shelf on its sun-opposed side.
        float step=1.28f+.38f*fmaxf(0.f,12.2f-z);
        StormColumn neighbor=convection(p,slice.km+slice.shadowStep*step,slice.pixel,z,projected);
        float horizon=mix(column.top,neighbor.top,.75f);
        float water=mix(column.water,neighbor.water,.73f);
        float depth=fmaxf(0.f,horizon-z)*water/fmaxf(.26f,slice.cosSun);
        float slope=column.top-neighbor.top;
        float lobe=.53f+.47f*slope/sqrtf(2.1f+slope*slope);
        float beam=(.40f+.98f*lobe)*expf(-.70f*depth)*(.54f+.46f*column.water);
        V direct=V(.93f,1.02f,1.14f)*solarT(slice.cosSun,z)*
                (beam*fmaxf(0.f,slice.cosSun+.05f)*column.highlight);
        V diffuse=V(.090f,.117f,.162f)*smoothstep(-.13f,.22f,slice.cosSun);
        base=mix(base,direct+diffuse,alpha);
        h=mix(h,z,alpha);
    }
    return base;
}
// Ice streaming off the upper anvil follows a wider, slower spiral than
// the convective wall. It lays a broken, translucent layer over detached rain bands.
HD V outflow(const Planet& p,Layer high,V base,float& h){
    Q q=high.km/p.radius;
    float r=sqrtf(rr(q)),f=high.pixel/p.radius;
    if(r>=2.08f || r<=.15f) return base;
    float curl=field(q*3.5f+Q{48,19},f*3.5f,4);
    Q jet=rotate(q,2.47f*logf(.42f+r)-.71f+.14f*curl);
    float deck=field(jet*2.7f+Q{-32.8f,25.f},f*6.7f,5,.54f);
    float edges=field(jet*15.7f+Q{51,24},f*38,4,.64f);
    float stray=field(q*36+Q{14,31},f*36.f,4);
    float width=smoothstep(.15f,.73f,r)*(1-smoothstep(1.11f,2.08f,r));
    float plume=.33f*deck+.13f*edges+.09f*stray-.26f*q.x+.12f*jet.y;
    float veil=.48f*width*smoothstep(-.12f,.65f,plume);
    veil*=p.storm*smoothstep(.045f,.18f,high.cosView);
    V ice=V(.41f,.477f,.565f)*clamp01(.64f+.21f*deck+.22f*edges+.21f*stray);
    h=mix(h,14.5f,veil);
    return mix(base,ice,veil);
}
HD V oceanAndCloud(const Planet& p,V offset,V d,V sun,float b,float hmin,float pixel,float& h){
    constexpr float R=earthRadiusKm;
    float t=normDistance(hmin,0);
    V n=(offset-d*t)/R;
    Q km=chart(p,n);
    float light=dot(n,sun);
    float view=t/R;
    float f=pixel*(b-t)/sqrtf(fmaxf(.12f,view));
    Q sunStep=tangent(p,sun-n*light)/fmaxf(.16f,light);

    // The two cloud decks are intersected independently. Shadows move with
    // respect to the cloud bases as the sun gets low and the view drifts.
    Layer low=layer(p,offset,d,sun,b,hmin,2.7f,pixel);
    Weather lo=cumulus(p,low.km,low.pixel);
    float shadow=0,overhead=0;
    if(light>.003f) {
        Weather a=cumulus(p,km+sunStep*2.7f,f);
        float c=weatherShadow(p,km+sunStep*11.4f,f);
        shadow=1-(1-a.opacity)*(1-c);
        overhead=weatherShadow(p,low.km+low.shadowStep*8.7f,low.pixel);
    }
    V base=surface(p,n,d,sun,km,f,shadow);
    bool daylight=p.mode==EarthShot::Day||p.mode==EarthShot::Dock;
    float weight=daylight?1:.65f;
    float haze=smoothstep(.006f,.085f,view);
    float loOpacity=lo.opacity*haze*weight*.85f;
    if(loOpacity>.0005f) {
        Weather other=cumulus(p,low.km+low.shadowStep*1.17f,low.pixel);
        V diffuse=cloudLight(lo,other,low.cosSun,2.7f,overhead,p.night);
        base=mix(base,diffuse,loOpacity);
    }
    h=2.7f*loOpacity;
    if(p.storm>0 && rr(km)<sq(p.radius*1.7f+16.f/fmaxf(view,.007f)))
        base=cyclone(p,offset,d,sun,b,hmin,pixel,haze,base,h);
    int layers=daylight?3:1;
    for(int i=0;i<layers;++i){
        float extent=(i+.5f)/layers,z=7.8f+5.1f*extent;
        Layer high=layer(p,offset,d,sun,b,hmin,z,pixel);
        float phase=6*(extent-.5f);
        Q drift=daylight?rotate(high.km,.033f*phase)-high.km:Q{};
        Weather hi=cirrus(high.km+drift,high.pixel,phase);
        if(p.storm>0) hi.opacity*=smoothstep(.11f,.97f,sqrtf(rr(high.km))/p.radius);
        if(hi.opacity>.0001f){
            float volume=clamp01(1.24f+.84f*hi.height-.98f*extent);
            float alpha=1-expf(-3.6f*hi.opacity*volume*haze*weight/layers);
            Weather other=cirrus(high.km+drift+high.shadowStep*(3.8f-2.4f*extent),high.pixel,phase);
            V diffuse=cloudLight(hi,other,high.cosSun,z,(1-extent)*other.opacity,p.night);
            base=mix(base,diffuse,alpha);
            h=mix(h,z,alpha);
        }
    }
    if(p.storm>0) base=outflow(p,layer(p,offset,d,sun,b,hmin,14.5f,pixel),base,h);
    return base;
}

// A ray through the folded magnetic curtain can meet a far wall, a return
// and a nearer wall over the dark ground. Their roots move together in the
// tangent chart. Finite knot width softens the turning points under motion.
HD V aurora(const Planet& p,V d,float altitude,float width) {
    if(p.mode!=EarthShot::Dusk || altitude< -150 || altitude>545 || dot(d,p.horizon)<.17f)
        return {};
    float arc=atan2f(dot(d,p.right),dot(d,p.horizon));
    float t=p.time;
    float km=arc*2800+46*t,px=width*2800;
    float flow=field({km*.0027f+6,t*.45f+3},px*.0027f,3);
    float x=km-altitude*(.126f+.088f*sinf(km*.0046f+.67f*t)+.069f*flow-.000068f*km);
    bool remote=x>820;
    float center=remote?1353.f+43*sinf(t*1.72f):244.f-34.f*sinf(t*2.08f);
    float radius=remote?128.f+18.f*sinf(t*2.58f):112.f+18.f*cosf(t*2.14f);
    float u=(x-center)/radius;
    float envelope=1-smoothstep(.7f,remote?3.72f:3.24f,fabsf(u));
    if(remote) envelope*=smoothstep(822.f,997.f,x);
    float bend=remote?-1.f:1.f;
    float deep=remote?51.f:77.f;
    float soft=fmaxf(remote?41.f:21.f,px)/radius;
    float start=smoothstep(-soft,soft,1+u),end=smoothstep(-soft,soft,1-u);
    float base=72.f+23.f*sinf(.0051f*x-.42f*t+.58f)+13*flow-
               (remote?23.f-.162f*(x-center):52.f+.062f*(x-center))*envelope;
    float coarse=field({x*.0073f+9,t*.28f-4},px*.0073f,4);
    float amplitude=.42f+.56f*expf(-sq((x-85.f)/410))+.64f*expf(-sq((x-1200)/320));
    amplitude*=.84f+.19f*sinf(.009f*x+flow)+.19f*coarse;
    V sum={};
    for(int i=-1;i<=1;++i){
        float cover=i<0?start:i>0?end:start*end;
        if(cover<=0) continue;
        float branch=i==0?asinf(.966f*fmaxf(-1.f,fminf(1.f,u)))/(2*asinf(.966f)):
              i*(.5f+.46f*(sqrtf(fmaxf(0.f,1-i*u)+.04f)-.2f));
        float foot=base+bend*envelope*deep*branch;
        float nearTip=expf(-sq((1-fabsf(u))/.21f));
        float coord=x+18*flow+76*branch*envelope;
        float side=i==0?1-fabsf(u):1-i*u;
        float feather=smoothstep(-.12f,.67f,side);
        float fold=field({coord*.012f-11,t*.31f-.52f},px*.012f,4);
        foot+=7*coarse+3.8f*fold;
        float high=65.f+29.f*coarse+23.f*fold+19.f*sinf(x*.0033f+t*.47f);
        high=fmaxf(23.f,high)*mix(.41f,mix(1.f,i==0?.65f:i<0?.79f:1.04f,envelope),feather);
        float dy=altitude-foot;
        float thread=field({coord*.128f+17,t*.74f+dy*.0017f},px*.128f,4,.57f);
        float ribs=field({coord*.037f,t*.42f+.0034f*dy},px*.037f,4,.61f);
        float q=fmaxf(0.f,dy/high);
        float shimmer=field({coord*.195f-15.f,t*.73f+.0024f*dy},px*.195f,3);
        float ramp=smoothstep(-15.f,7.f,dy)*expf(-1.66f*q);
        float power=fmaxf(.03f,.62f+.33f*fold+.28f*ribs+.22f*thread+.17f*shimmer);
        float line=expf(-sq((dy-3)/10.f));
        float lum=(ramp*power+.25f*line)*(.86f+.12f*nearTip);
        V green=V(.017f,.283f,.153f),purple=V(.094f,.023f,.124f);
        V colour=mix(green,purple,smoothstep(.74f,1.77f,q));
        float density=mix(.56f,i<0?1-.34f*envelope:i==0?(remote?.47f:.72f):1,feather);
        sum+=colour*(lum*density*cover);
    }
    return sum*(.31f+.83f*p.night)*fmaxf(0.f,amplitude)*smoothstep(-150.f,-74.f,altitude)
         *(1-smoothstep(365.f,545.f,altitude));
}
HD V stars(const Planet& p,V d,float width) {
    if(p.night<=0 || width>.003f) return {};
    Q a={dot(p.right,d)*126,dot(p.up,d)*126};
    int x=int(floorf(a.x)),y=int(floorf(a.y));
    uint32_t seed=key(x,y)+939u;
    float density=unit(seed);
    if(density>.11f)return {};
    Q center={x+.20f+.6f*unit(seed+11u),y+.20f+.6f*unit(seed+37u)};
    float radius=.013f+.009f*unit(seed+5u);
    float r2=sq(radius)+sq(width*57);
    float bright=.014f/(.032f+density*9);
    V color=mix(V(.59f,.81f,1),V(1,.83f,.72f),unit(seed+17u));
    return color*(expf(-rr(a-center)/r2)*(sq(radius)/r2)*bright*p.night);
}
HD V solarDisc(const Planet& p,V d,V sun,const Aerial& air,float width,bool visible) {
    if(dot(d,sun)<.975f) return {};
    V delta=d-sun;
    float a=len(delta);
    float r=.00465f;
    float cover=1-smoothstep(r-width*.52f,r+width*.52f,a);
    V source={};
    if(visible) source=V(262,250,228)*cover*air.transmission;
    if(p.mode!=EarthShot::Sunrise) return source;
    float warm=smoothstep(.12f,.45f,p.time)*(1-smoothstep(.10f,.22f,a));
    float scatter=expf(-fabsf(dot(delta,p.up))*73);
    source+=V(.68f,.22f,.047f)*(warm*expf(-a*25.f)*(.58f-.28f*p.sunVisibility)*(.48f+.52f*scatter));
    source+=V(.12f,.046f,.096f)*(warm*expf(-a*15.f)*(.21f+.79f*scatter));
    if(p.sunVisibility<=0) return source;
    float theta=atan2f(dot(delta,p.right),dot(delta,p.up));
    float flare=expf(-a*44)*.51f+expf(-a*240)*3.8f;
    float blades=expf(-fabsf(sinf(4*theta+.38f))*a*1060.f)*expf(-a*39)*2.36f;
    blades+=expf(-fabsf(cosf(4*theta+.38f))*a*840.f)*expf(-a*87)*.91f;
    V hue=mix(V(1,.35f,.075f),V(1,.77f,.45f),p.sunVisibility);
    return source+hue*((flare+blades)*p.sunVisibility*(1-smoothstep(.14f,.204f,a)));
}
} // namespace lantern::orbital

namespace lantern {
// detail 1 for camera rays, 2 for a filtered environment map, 0 for secondary
// diffuse rays that already include direct sunlight by next-event estimation.
HD V sky(const Planet& p,V d,V sun,float rayFootprint=.00024f,int detail=1) {
    using namespace orbital;
    if(!p.enabled) return {};
    float b=dot(p.center,d);
    V offset=d*b-p.center;
    float tangentHeight=b>0?len(offset)-earthRadiusKm:1.e4f;
    if(detail==0) {
        if(tangentHeight>=0)return {};
        V n=norm(offset-d*normDistance(tangentHeight,0));
        return p.gain*(V(.114f,.169f,.245f)*fmaxf(0.f,dot(n,sun))+
                       V(.003f,.006f,.014f));
    }
    float width=detail==2?fmaxf(.010f,rayFootprint):fmaxf(rayFootprint,.000025f);
    V albedo={};float h=-1;
    if(tangentHeight<0) albedo=oceanAndCloud(p,offset,d,sun,b,tangentHeight,width,h);
    else albedo=stars(p,d,width);
    Aerial air=atmosphere(tangentHeight,h,dot(offset,sun),dot(d,sun),p.night);
    V light=air.scatter+albedo*air.transmission+aurora(p,d,tangentHeight,width);
    // Faint airglow persists even after the direct solar path closes.
    if(p.night>0 && tangentHeight<90)
        light+=V(.0045f,.027f,.089f)*(p.night*expf(-sq((tangentHeight-13.f)/14.f)));
    light+=solarDisc(p,d,sun,air,width,tangentHeight>=0);
    return p.gain*vmax(light,0);
}
} // namespace lantern
