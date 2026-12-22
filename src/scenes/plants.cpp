#include "plants.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace lantern {
namespace {
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr float pitch=.24f, lane=.13f;
constexpr float surface(int i){return .235f+i*.655f;}
constexpr float netZ=-.2f,wireX=.036f;
constexpr float lampY=.454f;
V radial(float a){return {sinf(a),0,cosf(a)};}

// Closed tapered sweeps. Carry the previous cross section through tight bends
// instead of rebuilding the frame when a twining stem becomes vertical.
void stem(Shape& s,const std::vector<V>& path,float root,float tip,int mat,int sides=7,
          const std::vector<float>& radius={},V lateral={},float spread=1){
    const int n=int(path.size()),base=int(s.vertices.size());
    V dir=norm(path[1]-path[0]),x=alignZ(dir).x;
    if(len2(lateral)>.5f)x=lateral;
    for(int i=0;i<n;i++){
        V d=norm(path[std::min(i+1,n-1)]-path[std::max(i-1,0)]);
        V y=norm(cross(d,x)); x=cross(y,d);
        float f=float(i)/(n-1),r=radius.empty()?mix(root,tip,f):radius[i];
        float width=mix(spread,1,smoothstep(.15f,.85f,f));
        for(int j=0;j<sides;j++){
            float a=tau*j/sides;
            V tangent=x*(width*cosf(a))+y*sinf(a);
            V normal=norm(x*(cosf(a)/width)+y*sinf(a));
            s.vert(path[i]+r*tangent,normal,0,.80f+.20f*smoothstep(0,.25f,f));
        }
        if(i)for(int j=0;j<sides;j++){
            int a=base+i*sides+j,b=base+i*sides+(j+1)%sides;
            s.quad(a-sides,b-sides,b,a,mat);
        }
        if(i==0||i==n-1){
            int p=s.vert(path[i],i==0?-d:d);
            for(int j=0;j<sides;j++){
                int a=base+i*sides+j,b=base+i*sides+(j+1)%sides;
                if(!i)s.tri(p,b,a,mat);else s.tri(p,a,b,mat);
            }
        }
    }
}

// Poles are shared. Fruit has shallow longitudinal ribs and an inset
// pedicel scar. The plain form also makes nodes, anthers and water lenses.
void berry(Shape& s,T pose,V radii,int mat,int n,float ribs=0){
    int rows=n/2;
    int base=s.vert(pose*(-Y*radii.y),-pose.y);
    for(int j=1;j<rows;j++){
        float b=pi*(float(j)/rows-.5f);
        float h=sinf(b),r=cosf(b);
        float neck=ribs*smoothstep(.6f,1,h);
        for(int i=0;i<n;i++){
            float a=tau*i/n;
            float k=1+.030f*ribs*cosf(5*a)*(.5f+.5f*h);
            float scar=.14f*neck*expf(-25*r*r);
            V p=radial(a)*(r*k)+Y*(h-scar);
            V normal=radial(a)*(r-50*r*h*scar)+Y*(h*k)+radial(a+pi/2)*(.12f*ribs*sinf(5*a)*r);
            s.vert(pose*(p*radii),norm(pose.vec(normal/radii)));
        }
        for(int i=0;i<n;i++){
            int a=base+1+(j-1)*n+i,b=base+1+(j-1)*n+(i+1)%n;
            if(j==1)s.tri(base,b,a,mat);
            else s.quad(a-n,b-n,b,a,mat);
        }
    }
    int p=s.vert(pose*(Y*radii.y*(1-.14f*ribs)),pose.y);
    for(int i=0;i<n;i++)s.tri(p-n+i,p-n+(i+1)%n,p,mat);
}

enum class Blade { Lettuce, Chard, Basil, Tomato, Vine, Sepal, Petal };
struct SurfacePoint { V p,n; };

// A local sweep along the midrib. Curvature integrates into the profile,
// so an old tip can hang below the stem while a younger leaf folds inward.
struct BladeForm {
    V p,f,x;
    float length,width,start,bend,twist,phase,cup;
    Blade type;
    SurfacePoint at(float t,float u) const {
        const float q=fabsf(u),side=std::copysign(1.f,u);
        float wave=fmaxf(0,4*t*(1-t));
        float scallop=sinf(17*t+phase+.58f*side);
        float pleat=sinf(23*t+phase+side*1.34f+u);
        float tuft=.034f*(1-cosf(8*pi*(t-.24f*q)))*sinf(pi*q);
        float curl=smoothstep(.76f,1,q);
        if(type==Blade::Lettuce){
            // Each leaf occupies its own radial band. R is measured at the
            // same physical height for every blade, irrespective of its age.
            float waveEdge=.60f*pleat+.40f*sinf(27*t+2*phase+4*u);
            float flute=.5f*sinf(9*u+phase)+.5f*cosf(5*u-3*t+phase);
            float flare=(1-cup)*(1-cup);
            // Older leaves clear the flange on a rising stalk, then each
            // soft tip droops at its own angle. Keep the inner whorl upright.
            float lift=.027f*flare*smoothstep(0,.78f,t);
            float fall=flare*(.009f+.007f*sinf(phase))*smoothstep(.66f,1,t);
            float h=t*length/start+lift-fall+wave*curl*.0054f*waveEdge+
                    .010f*t*sqrtf(wave)*flute;
            float y=h+.011f*cup;
            float r=(.029f-.021f*cup)+(.149f-.137f*cup)*(1-expf(-y/.059f))-.40f*y*y;
            r+=flare*(.004f*wave*flute-.004f*t*t);
            float span=.008f+.045f*(1-t)+(.79f+.25f*cup)*powf(wave,.55f)*(.49f+.88f*t);
            float crimp=cosf(34*t+2*phase+side);
            float azimuth=u*span*(1+q*(.056f*scallop+.028f*pleat+.011f*crimp))
                           +.072f*t*sinf(phase+4*t)+.13f*twist*t*t;
            V axis=f*cosf(azimuth)+x*sinf(azimuth);
            // A staggered field of cushions between the branching veins.
            // Taper at the midrib so the axial sweep remains embedded.
            float pocket=sinf(10*pi*(t-.20f*q)+.54f*flute+.27f*phase);
            float pucker=.00245f*sinf(pi*q)*pocket*(.72f+.28f*cosf(14*u+5*t+phase));
            float fold=curl*(.0053f*waveEdge-.0049f+.0013f*crimp);
            float offset=wave*(.033f*tuft+pucker+.0024f*q*q*pleat+fold);
            V pos=p+start*(axis*(r+offset)-f*width+Y*h);
            return {pos,norm(Y*(.9f-t*.9f)-axis)};
        }
        // The longitudinal tangent rolls down with age. Along a transverse
        // section the petiole groove opens into domed, gently puckered lobes.
        float a=start-bend*t;
        float along=(sinf(start)-sinf(a))/bend;
        float high=(cosf(a)-cosf(start))/bend;
        float broad=sqrtf(wave),corrugation=.021f,margin=.012f;
        switch(type){
            case Blade::Chard:
                broad*=1.07f-.19f*t;
                corrugation=.082f;margin=.053f;break;
            case Blade::Vine:
                broad*=1.23f*(1-t*.81f)*(1+.19f*sinf(15*t-1.31f));
                corrugation=.061f;margin=.048f;break;
            case Blade::Tomato:
                broad*=1.28f-.67f*t;
                broad*=1+.135f*sinf(16*t+side*.38f-.65f);
                corrugation=.050f;margin=.034f;break;
            case Blade::Basil:
                broad*=(1.18f-.22f*t)*powf(1-t,.35f);
                corrugation=.014f;margin=.016f;break;
            case Blade::Petal: broad*=.54f+.91f*t;break;
            case Blade::Sepal: broad*=1.28f-1.12f*t;break;
            default:break;
        }
        V up=Y*cosf(a)-f*sinf(a);
        float roll=twist*t+.10f*wave*sinf(phase+4*t);
        V right=x*cosf(roll)+up*sinf(roll);
        V normal=up*cosf(roll)-x*sinf(roll);
        float w=width*(.012f+broad);
        float edge=1+q*margin*scallop;
        float fold=(type==Blade::Basil?.086f:.057f)*sinf(pi*q)
                  +tuft*(type==Blade::Chard?1.f:.54f);
        float height=q*q*cup+.10f*q+fold+q*q*corrugation*pleat;
        if(type==Blade::Basil)
            height+=.042f*sinf(phase+17*t-3*q)*sinf(pi*q)+.083f*u*sinf(phase+t*4);
        // Curl the outermost 12 percent of the lamina under itself.
        float sign=type==Blade::Chard?1:-1;
        height+=sign*.067f*curl*(.69f+.31f*pleat);
        V centre=p+length*(f*along+Y*high+x*(.024f*wave*sinf(phase+3*t)));
        return {centre+w*(right*(u*edge)+normal*height),normal};
    }
};

// Cosine spacing resolves the changing outline near the shoulders, apex
// and rolled margins without tessellating the flat central fields as heavily.
float across(float q){return q*(1.315f-.315f*q*q);}
float down(float t){return .5f*(1-cosf(pi*t));}
void skin(Shape& s,const BladeForm& form,int mat,int rim,int cols,int rows){
    int base=int(s.vertices.size());
    auto idx=[=](int x,int y){return base+2*(y*(cols+1)+x);};
    for(int j=0;j<=rows;j++)for(int i=0;i<=cols;i++){
        float u=across(2.f*i/cols-1),t=down(float(j)/rows);
        auto [p,n]=form.at(t,u);
        float ao=.78f+.22f*smoothstep(0,.29f,t);
        s.vert(p,n,0,ao); s.vert(p,-n,0,ao);
    }
    for(int j=0;j<=rows;j++)for(int i=0;i<=cols;i++){
        int a=idx(i,j);
        V dx=s.vertices[idx(std::min(i+1,cols),j)].p-s.vertices[idx(std::max(i-1,0),j)].p;
        V dy=s.vertices[idx(i,std::min(j+1,rows))].p-s.vertices[idx(i,std::max(j-1,0))].p;
        V normal=norm(cross(dx,dy));
        s.vertices[a].n=normal;
        s.vertices[a+1].n=-normal;
        if(i<cols&&j<rows){
            int b=idx(i+1,j),c=idx(i+1,j+1),d=idx(i,j+1);
            int m=(i==0||i==cols-1||j==rows-1)?rim:mat;
            s.quad(a,b,c,d,m);
            s.quad(a+1,d+1,c+1,b+1,m);
        }
    }
    for(int j=0;j<=rows;j++)for(int i=0;i<=cols;i++){
        float q=fabsf(across(2.f*i/cols-1));
        float edge=smoothstep(.87f,1,q)*sinf(pi*j/rows);
        float half=.00010f+edge*fminf(.00031f,.0031f*form.length);
        int a=idx(i,j);
        s.vertices[a].p+=half*s.vertices[a].n;
        s.vertices[a+1].p+=half*s.vertices[a+1].n;
    }
    std::vector<int> perimeter;
    for(int i=0;i<cols;i++)perimeter.push_back(idx(i,0));
    for(int i=0;i<rows;i++)perimeter.push_back(idx(cols,i));
    for(int i=cols;i>0;i--)perimeter.push_back(idx(i,rows));
    for(int i=rows;i>0;i--)perimeter.push_back(idx(0,i));
    int n=int(perimeter.size()),first=int(s.vertices.size());
    int roll=form.length>.033f?3:1;
    for(int i=0;i<n;i++){
        int a=perimeter[i];
        V tangent=s.vertices[perimeter[(i+1)%n]].p-s.vertices[perimeter[(i+n-1)%n]].p;
        V normal=norm(cross(tangent,s.vertices[a].n));
        V p=(s.vertices[a].p+s.vertices[a+1].p)*.5f;
        float radius=len(s.vertices[a].p-p);
        for(int j=1;j<=roll;j++){
            float a0=pi*j/(roll+1);
            V dir=normal*sinf(a0)+s.vertices[a].n*cosf(a0);
            s.vert(p+radius*dir,dir,1);
        }
    }
    for(int i=0;i<n;i++){
        int j=(i+1)%n,a=perimeter[i],b=perimeter[j];
        for(int h=0;h<=roll;h++){
            int c=h==roll?perimeter[i]+1:first+i*roll+h;
            int d=h==roll?perimeter[j]+1:first+j*roll+h;
            s.quad(a,c,d,b,rim); a=c;b=d;
        }
    }
}

struct Hues {
    int blade[3],edge[3],stalk,midrib,vein,calyx,flower,pollen,fruit[4];
    Hues(Kit& k,Crop species) {
        auto wax=[&](V c,float r=.36f,float coat=.3f){
            return k.mat({c,r,0,coat,{},LEAF,0});
        };
        V base,young;
        switch(species){
        case Crop::Lettuce: base={.076f,.171f,.058f};young={.254f,.357f,.118f};break;
        case Crop::Chard: base={.033f,.094f,.064f};young={.090f,.184f,.085f};break;
        case Crop::Basil: base={.047f,.151f,.060f};young={.163f,.265f,.071f};break;
        case Crop::Tomato: base={.066f,.136f,.046f};young={.169f,.276f,.076f};break;
        case Crop::Vine: base={.038f,.117f,.059f};young={.086f,.238f,.097f};break;
        }
        for(int i=0;i<3;i++){
            V c=mix(base,young,.5f*i);
            bool bibb=species==Crop::Lettuce,basil=species==Crop::Basil;
            float coat=bibb?.65f:(basil?.44f:.19f);
            float rough=bibb?.324f+.021f*i:(basil?.378f:.46f-.018f*i);
            blade[i]=wax(c,rough,coat);
            edge[i]=wax(c*V{1.12f,1.07f,1.04f},bibb?.294f:(basil?.344f:.43f),coat+.061f);
        }
        stalk=wax(species==Crop::Chard?V{.311f,.044f,.050f}:mix(base,young,.68f),.44f);
        midrib=wax(species==Crop::Chard?V{.385f,.075f,.068f}:mix(young,{.53f,.56f,.32f},.30f),.45f);
        vein=wax(mix(base,species==Crop::Chard?V{.318f,.058f,.047f}:young,.70f),.46f);
        calyx=wax({.101f,.221f,.040f});
        flower=wax({.81f,.54f,.105f});
        pollen=k.plain({.78f,.31f,.032f});
        V stages[]={{.239f,.282f,.070f},{.58f,.293f,.046f},{.56f,.111f,.035f},{.465f,.044f,.021f}};
        for(int i=0;i<4;i++)fruit[i]=k.mat({stages[i],.31f,0,.39f,{},PLAIN});
    }
};

// A parametric, bracketed L-system. A is the active apex, F an internode,
// L a leaf, C a compound leaf, R a fruit cluster, and H a grasping tendril.
// Branches inherit the turtle at their parent node, then develop in parallel.
struct Bud {char token; int index,count,order;};
using Word=std::vector<Bud>;
Word rewrite(Crop crop,int count,int stage){
    Word w={{'A',0,count,0}};
    for(int pass=0;pass<16;pass++){
        Word next;
        bool growing=false;
        for(auto bud:w){
            auto [symbol,i,n,d]=bud;
            if(symbol!='A'){next.push_back(bud);continue;}
            growing=true;
            auto emit=[&](char s){next.push_back({s,i,n,d});};
            auto fork=[&](int length){
                emit('[');next.push_back({'A',0,length,d+1});emit(']');
            };
            emit('F');
            switch(crop){
            case Crop::Lettuce: case Crop::Chard: emit('L');break;
            case Crop::Basil:
                emit('L');emit('l');
                if(!d&&(i==1||i==2||i==3))fork(2+(i==1));
                break;
            case Crop::Tomato:
                emit('C');
                if(!d&&i==1)fork(3+stage/2);
                if(!d&&(i==n-2||(i==n-4&&stage>0)))emit('R');
                if((i==n-1&&!d)||(d&&i==n-2))emit('B');
                break;
            case Crop::Vine:
                emit('L');
                if(!d&&(i==1||i==4))fork(2);
                if(!d&&i%2==1)emit('H');
                break;
            }
            if(i+1<n)next.push_back({'A',i+1,n,d});
        }
        w=std::move(next);
        if(!growing)break;
    }
    return w;
}

struct Growth {
    Crop species;
    int stage;
    Hues hue;
    KitRng rng;
    Shape plant,dew;
    Growth(Kit& k,Crop crop,int maturity):
        species(crop),stage(maturity),hue(k,crop),rng(79336+9381*int(crop)+11257*maturity){
        plant.vertices.reserve(74000);plant.triangles.reserve(141000);
    }

    void leaf(V node,V start,V f,float length,float width,float rise,float bend,int shade,Blade kind){
        bool bibb=kind==Blade::Lettuce,ruby=kind==Blade::Chard;
        bool large=bibb||ruby||kind==Blade::Vine;
        float cup=bibb?bend:(kind==Blade::Basil?-.38f:(ruby?.16f:.045f));
        BladeForm form={start,f,cross(f,Y),length,width,rise,bend,
                        rng.range(-.38f,.38f),rng.range(0,tau),cup,kind};
        int rows=bibb?64:(large?50:(kind==Blade::Basil?28:27));
        int cols=bibb?(bend<.72f?18+stage*2:14):(large?14:(kind==Blade::Basil?12:8));
        int begin=int(plant.vertices.size());
        skin(plant,form,hue.blade[shade],hue.edge[shade],cols,rows);
        auto vertex=[&](int i,int j){return plant.vertices[begin+2*(j*(cols+1)+i)];};
        // Start inside the swollen node and follow a flared leaf stalk
        // continuously up into the central rib. There is no capped joint.
        float root=bibb?.0062f:(ruby?.0055f:(kind==Blade::Basil?.0022f:.00145f));
        float radius=bibb?.0043f:(ruby?.0037f:(large?.0019f:length*.013f));
        V p0=form.at(0,0).p;
        float petiole=len(node-p0);
        V tangent=norm(form.at(.03f,0).p-p0);
        V takeoff=norm(p0-node+.42f*petiole*Y);
        auto axis=cubic(node,node+.42f*petiole*takeoff,p0-.39f*petiole*tangent,p0,8);
        std::vector<float> widths;
        for(int j=0;j<=8;j++)widths.push_back(mix(root,radius,j/8.f));
        for(int j=1;j<rows;j++){
            float t=down(float(j)/rows);
            if(t>.982f)break;
            auto v=vertex(cols/2,j);
            axis.push_back(v.p-.0001f*v.n);
            widths.push_back(.000095f+(radius-.000095f)*powf(1-t,1.38f));
        }
        stem(plant,axis,0,0,hue.midrib,large?12:8,widths,cross(f,Y),bibb?1.76f:(ruby?1.45f:1.14f));

        // Interpolate the actual cuticle. Trace along each face up to its
        // next edge so no ridge sinks into a curved lobe or bridges a fold.
        auto bladePoint=[&](float x,float y){
            int i=std::min(int(x),cols-1),j=std::min(int(y),rows-1);
            float du=x-i,dv=y-j;
            V a=vertex(i,j).p,b=vertex(i+1,j).p,c=vertex(i+1,j+1).p,d=vertex(i,j+1).p;
            return du>dv?a*(1-du)+b*(du-dv)+c*dv:a*(1-dv)+d*(dv-du)+c*du;
        };
        int pairs=large?5:(kind==Blade::Basil?4:2);
        for(int j=0;j<pairs;j++)for(int sign:{-1,1}){
            float t=.08f+.64f*(j+rng.range(-.08f,.08f))/pairs;
            float a=.5f*cols,b=rows*acosf(1-2*t)/pi;
            float dx=sign*((bibb?.317f:.40f)*cols),dy=rows*(.145f+.012f*sinf(form.phase+j));
            std::vector<float> steps{0.f,1.f};
            auto cuts=[&](float pos,float delta){
                if(fabsf(delta)<1e-6f)return;
                for(int i=int(floorf(fminf(pos,pos+delta)));i<=int(ceilf(fmaxf(pos,pos+delta)));i++){
                    float u=(i-pos)/delta;
                    if(u>.001f&&u<.999f)steps.push_back(u);
                }
            };
            cuts(a,dx);cuts(b,dy);cuts(a-b,dx-dy);
            std::sort(steps.begin(),steps.end());
            std::vector<V> line;
            float last=-1;
            for(float q:steps){
                if(q-last<.006f)continue;
                line.push_back(bladePoint(a+q*dx,b+q*dy));last=q;
            }
            float r=(ruby?.00123f:(bibb?.00104f:(large?.00071f:.00040f)))*(1-.65f*t);
            stem(plant,line,r,.000075f,hue.vein,6);
        }
        if(rng.chance(large?.85f:.31f)){
            int j=rows/2+rng.index(rows/3),i=1+rng.index(cols/2-1);
            auto v=vertex((rng.chance(.5f)?1:-1)*i+cols/2,j);
            float r=rng.range(.0012f,large?.0043f:.0027f);
            berry(dew,face(v.p+r*.55f*v.n,v.n),r*V{1,.95f,.82f},-1,r<.002f?12:r<.0036f?16:20);
        }
        // The face of a cupped leaf turns away from the aisle. Mist also
        // clings to its outer skin, often in a pair of unequal lenses.
        // Use a separate stream to keep moisture independent of branching.
        KitRng wet(rng.seed^0x3add7121u);
        if((bibb&&bend<.71f)||(kind==Blade::Basil&&length>.043f&&wet.chance(.57f))){
            int j=int(rows*wet.range(.43f,.78f));
            int side=wet.chance(.5f)?1:-1;
            int i=cols/2+side*int(wet.range(.22f,.38f)*cols);
            auto bead=[&](int a,int b,float r){
                auto v=plant.vertices[begin+2*(b*(cols+1)+a)+int(bibb)];
                berry(dew,face(v.p+r*.54f*v.n,v.n),r*V{.96f,1,.80f},-1,r<.002f?12:16);
            };
            float r=wet.range(.0021f,bibb?.0046f:.0032f);
            bead(i,j,r);
            if(wet.chance(.78f))bead(i-side,j+2,r*wet.range(.38f,.63f));
        }
    }

    void rosette(V p,V f,float age) {
        if(species==Crop::Lettuce){
            float size=.76f+.115f*stage;
            float y=.011f*age;
            float r=(.029f-.021f*age)+(.149f-.137f*age)*(1-expf(-y/.059f))-.40f*y*y;
            V base=Y*(.026f+.015f*age)+f*(size*r);
            float h=.071f+.068f*sinf(age*pi*.84f)-.029f*powf(age,4.f);
            leaf(p,base,f,h*size*rng.range(.967f,1.04f),r,size,age,int(age*2.99f),Blade::Lettuce);
            return;
        }
        float size=(.76f+.125f*stage)*rng.range(.94f,1.05f);
        float a=.49f+age*1.02f+rng.range(-.058f,.058f);
        float petiole=.077f*size*(1-.36f*age);
        V anchor=p+petiole*(f*cosf(a)+Y*sinf(a));
        float length=.165f*size*(1-.58f*age*age);
        leaf(p,anchor,f,length,length*.315f,a+.21f,mix(1.08f,.25f,age),int(age*2.99f),Blade::Chard);
    }

    void herb(V p,V f,float age,int order){
        float l=(.094f-.048f*age)*rng.range(.91f,1.1f)*(order?.79f:1.f);
        V q=p+l*(.22f*f+.16f*Y);
        float asymmetry=.13f*sinf(143*p.y+f.x+1.69f*f.z);
        leaf(p,q,f,l,.348f*l,.45f+.62f*age+asymmetry,1.14f-asymmetry,int(age*2.97f),Blade::Basil);
    }

    void compound(V p,V f,float age,int order){
        float size=(order?.76f:1.f)*(1-.32f*age)*rng.range(.9f,1.05f);
        V q=p+size*(.089f*f+Y*(.013f+age*.035f));
        auto rachis=cubic(p,p+Y*.03f+.017f*f,q-.04f*f+.008f*Y,q,12);
        stem(plant,rachis,.0024f,.0012f,hue.stalk,9);
        for(int i=0;i<2;i++)for(int sign:{-1,1}){
            V direction=ry(sign*(1.26f-.25f*i)).vec(f);
            float l=size*(.052f+.009f*i);
            V joint=rachis[4+4*i];
            leaf(joint,joint+.007f*direction,direction,l,.34f*l,.29f+rng.range(-.21f,.33f),
                 1.04f,int(age*2.8f),Blade::Tomato);
        }
        leaf(q,q+.008f*f,f,.074f*size,.022f*size,.32f+age*.49f,1.11f,int(age*2.8f),Blade::Tomato);
    }

    void star(V p,float radius,bool bloom){
        T mount=tr(p)*(bloom?rx(-1.28f):T{});
        Shape petals;
        for(int j=0;j<5;j++){
            V f=radial(tau*j/5);
            BladeForm l={{},f,cross(f,Y),radius,(bloom?.31f:.24f)*radius,
                         bloom?.45f:.83f,bloom?.84f:1.83f,.15f,float(j),-.16f,
                         bloom?Blade::Petal:Blade::Sepal};
            int m=bloom?hue.flower:hue.calyx;
            skin(petals,l,m,m,6,16);
        }
        plant.append(petals,mount);
        if(bloom)berry(plant,mount*tr(-.003f*Y),{.0028f,.0052f,.0028f},hue.pollen,14);
        else berry(plant,mount*tr(-.002f*Y),{.0038f,.0055f,.0038f},hue.calyx,22);
    }

    void truss(V p,bool bloom,bool upper){
        V f=radial((upper?.78f:-.46f)+rng.range(-.13f,.13f));
        float reach=bloom?.084f:.127f;
        V q=p+reach*f-Y*(bloom?.008f:.028f);
        auto path=cubic(p,p+.038f*f+.021f*Y,q-.047f*f+.04f*Y,q,24);
        stem(plant,path,.0028f,.0016f,hue.stalk,10);
        int n=bloom||stage==0?3:4;
        for(int j=0;j<n;j++){
            V a=path[6+6*j];
            float size=bloom?.012f:rng.range(.022f,.0295f)*(upper?.91f:1.f)*(stage==0?.69f:1.f);
            float spread=(bloom?.018f:.034f)*(j%2?1:-1);
            V b=a+cross(f,Y)*spread+f*.009f-Y*(bloom?.016f:.031f+.013f*j);
            berry(plant,tr(a),{.0026f,.0027f,.0026f},hue.stalk,10);
            stem(plant,cubic(a,a+.010f*Y+cross(f,Y)*(.32f*spread),b+.026f*Y,b,14),.0018f,.0014f,hue.stalk,9);
            if(bloom){star(b,.012f,true);continue;}
            int rank=std::clamp(1+stage+(upper?0:1)-j/2,0,3);
            berry(plant,tr(b-Y*(size*.91f)),size*V{1,.97f,.96f},hue.fruit[rank],80,1);
            star(b,size*.83f,false);
        }
    }

    void runner(V p,V f,float age,int order){
        float l=rng.range(.094f,.122f)*(1-.33f*age)*(order?.68f:1.f);
        V q=p+l*(f*.32f+Y*.21f);
        leaf(p,q,f,l,l*.455f,.33f+rng.range(-.17f,.33f),1.27f,int(2.72f*age),Blade::Vine);
    }

    void tendril(V p){
        V wire{wireX,p.y+.017f,netZ+lane};
        V start=wire+.00244f*Z;
        auto spine=cubic(p,p+Y*.024f,start-.018f*X,start,12);
        std::vector<float> width;
        for(int j=0;j<=12;j++)width.push_back(mix(.00116f,.00095f,j/12.f));
        float turns=3.05f+.38f*sinf(80*p.y);
        for(int j=1;j<=84;j++){
            float t=j/84.f,r=mix(.00095f,.00047f,t*t);
            float h=.022f*(t+.08f*sinf(pi*t));
            spine.push_back(wire+Y*h+radial(t*tau*turns)*(.00152f+r));
            width.push_back(r);
        }
        stem(plant,spine,0,0,hue.midrib,8,width);
    }

    void generate(){
        struct Turtle { V p,aim;float yaw; };
        bool compact=species==Crop::Lettuce||species==Crop::Chard;
        int nodes[]={10+stage*2,7+stage*2,5+stage,6+stage,6+stage};
        Turtle t={{0,-.006f,0},Y,rng.range(0,tau)};
        std::vector<Turtle> stack;
        // Flared root crown hidden part-way in the damp plug.
        if(compact)berry(plant,tr(Y*.012f),{.014f,.021f,.014f},hue.midrib,26);
        else berry(plant,tr(t.p),V{.0075f,.017f,.0075f},hue.stalk,20);
        for(auto [symbol,i,n,d]:rewrite(species,nodes[int(species)],stage)){
            float age=float(i)/(n-1);
            V f=radial(t.yaw);
            switch(symbol){
            case 'F': {
                float radius=(compact?.0065f:.0039f)*(d?.59f:1.f)*(1-.56f*age);
                V p=t.p;
                float step=compact?.0032f:(species==Crop::Basil?.041f:.045f);
                if(species==Crop::Basil&&!d)step*=1-.31f*smoothstep(.67f,1,age);
                float angle=species==Crop::Basil?pi/2:rad(137.51f);
                t.yaw+=angle+rng.range(-.16f,.16f);
                t.p+=norm(t.aim+f*rng.range(.03f,.19f))*step*(d?.83f:1.f);
                if(species==Crop::Vine&&!d){
                    t.p.x=.017f*sinf(i*1.9f);
                    t.p.z=(netZ+lane+.009f)*smoothstep(-1,2,float(i));
                    t.yaw=(i%2?-1:1)*rng.range(.57f,1.56f);
                }
                if(compact)t.p=Y*(.010f+.020f*age);
                else{
                    V advance=(t.p-p)*.31f;
                    stem(plant,cubic(p,p+advance+.001f*f,t.p-advance+.001f*f,t.p,4),
                         radius,radius*.925f,hue.stalk,12);
                    berry(plant,tr(t.p),radius*V{1.24f,1.79f,1.24f},hue.stalk,14);
                }
                break;
            }
            case '[':
                stack.push_back(t);
                t.aim=norm(Y+.83f*radial(t.yaw+pi));
                t.yaw+=pi*.71f;
                break;
            case ']':t=stack.back();stack.pop_back();break;
            case 'l':case 'L':
                if(compact)rosette(t.p,f,age);
                else if(species==Crop::Vine)runner(t.p,f,age,d);
                else {
                    herb(t.p,symbol=='l'?-f:f,age,d);
                    // The youngest opposite pair emerges between the open
                    // leaves. Their petioles enclose the growing tip.
                    if(symbol=='l'&&!d&&i==n-1){
                        for(float sign:{-1.f,1.f}){
                            V tip=cross(f,Y)*sign;
                            leaf(t.p,t.p+.007f*Y+.003f*tip,tip,.024f+.003f*sign,
                                 .0061f,1.31f,.35f,2,Blade::Basil);
                        }
                    }
                }
                break;
            case 'C':compound(t.p,f,age,d);break;
            case 'B':truss(t.p,true,d==0);break;
            case 'R':truss(t.p,false,i==n-2);break;
            case 'H':tendril(t.p);break;
            }
        }
    }
};

struct Finish {
    int enamel,petrol,frame,grip,steel,brass,seal,hose,cord,amber,red,ink,pilot;
    explicit Finish(Kit& k):
        enamel(k.paint({.64f,.604f,.495f},.35f,.44f,.13f)),
        petrol(k.paint({.028f,.119f,.13f},.38f,.40f)),
        frame(k.paint({.061f,.08f,.087f},.38f,.51f)),
        grip(k.paint({.71f,.373f,.068f},.34f,.56f,.82f)),
        steel(k.metal({.47f,.48f,.49f},.32f,.31f)),
        brass(k.metal({.46f,.281f,.098f},.34f,.34f)),
        seal(k.rubber({.011f,.018f,.018f})),hose(k.rubber({.014f,.04f,.048f},.53f)),
        cord(k.fabric({.39f,.37f,.285f},.67f,.12f)),
        amber(k.paint({.80f,.34f,.035f},.4f,.29f)),
        red(k.paint({.64f,.074f,.018f},.39f,.48f,.65f)),
        ink(k.plain({.013f,.024f,.025f})),pilot(k.glow({.73f,2.4f,.59f})){}
};

void netPot(Kit& k,const Finish& m){
    k.lathe({},Y,{{.041f,-.025f},{.0445f,-.025f},{.045f,-.021f},
        {.045f,-.010f},{.052f,-.010f},{.053f,-.008f},{.053f,-.003f},
        {.051f,-.001f},{.046f,-.001f},{.046f,.005f},{.044f,.007f},
        {.042f,.007f},{.041f,.005f}},m.frame,56);
    k.ring({0,-.073f,0},Y,.032f,.014f,.004f,m.frame,40);
    k.torus({0,-.046f,0},Y,.038f,.0021f,m.frame,40,8);
    for(int i=0;i<14;i++){
        V r=radial(tau*i/14);
        k.beam(.031f*r-.073f*Y,.043f*r-.023f*Y,.0065f,.0041f,m.frame,.0008f);
    }
    for(int i=0;i<3;i++){
        V r=radial(i*pi/3);
        k.beam(.026f*r-.072f*Y,-.026f*r-.072f*Y,.003f,.003f,m.frame,.0006f);
    }
    int moss=k.fabric({.064f,.034f,.016f},.81f,.41f);
    k.cone(-.071f*Y,-.020f*Y,.023f,.035f,moss,24);
    k.cone(-.02f*Y,-.004f*Y,.035f,.041f,moss,32);
    // Capillary bundles leave the slotted wall between adjacent webs.
    // The lowest white root hairs hang below the basket toward the return.
    Shape roots;
    int root=k.plain({.49f,.409f,.254f},.67f);
    for(int i=0;i<14;i++){
        float a=tau*(i+.5f)/14;
        V r=radial(a),q=radial(a+pi/2);
        float y=-.053f-.007f*sinf(5*a);
        V tip=(.031f+.004f*cosf(7*a))*r+(.003f*sinf(3*a))*q-Y*(.091f+.011f*sinf(2*a));
        auto bundle=cubic(r*.023f+y*Y,r*.056f+y*Y,r*.029f-.073f*Y,tip,12);
        stem(roots,bundle,.00165f,.00032f,root,7);
        for(int sign:{-1,1}){
            V p=bundle[5+sign];
            stem(roots,cubic(p,p+.003f*r+.005f*sign*q,tip+.005f*sign*q+.009f*Y,
                       tip+sign*.005f*q+.002f*Y,8),.00069f,.00013f,root,5);
        }
        V spool=r*.009f-Y*.069f;
        stem(roots,cubic(spool,spool-.012f*Y,tip*.8f+.004f*q,
                    .017f*r-(.098f+.009f*cosf(3*a))*Y,9),.00105f,.00019f,root,6);
    }
    k.mesh(std::move(roots));
    int pebbles[]={k.plain({.102f,.043f,.018f}),k.plain({.045f,.025f,.016f}),
                   k.plain({.198f,.091f,.042f}),k.plain({.105f,.091f,.055f})};
    KitRng rng(4168);
    for(int i=0;i<35;i++){
        V p=radial(2.4f*i)*(.036f*sqrtf(i/35.f))-.003f*Y;
        k.push(tr(p)*ry(rng.unit()*pi)*rz(rng.range(-.55f,.55f)));
        k.ellipsoid({},{rng.range(.004f,.008f),.005f,.006f},pebbles[rng.index(4)],14);
        k.pop();
    }
}

// Square-to-round bulkhead tiles for the lid. A circular hole through the
// full thickness accepts the net pot. Small chamfers catch the lamp at the rim.
Shape lid(int mat){
    Shape s;
    constexpr int n=40;
    std::vector<V> rows;
    for(int i=0;i<8;i++){
        for(int j=0;j<n;j++){
            V r=radial(tau*j/n);
            V box=r*(V{.11975f,0,.1f}/maxc(vabs(r)));
            V a[]={{.047f*r.x,-.018f,.047f*r.z},box*.99f-.018f*Y,box-.017f*Y,
                   box-.011f*Y,box*.99f-.010f*Y,r*.048f-.010f*Y,r*.046f-.012f*Y,
                   r*.046f-.017f*Y};
            rows.push_back(a[i]);
        }
    }
    // Use the true edge normals on each flat panel instead of interpolating
    // the bevel response across the broad run between sockets.
    for(int i=0;i<8;i++)for(int j=0;j<n;j++){
        int a=i*n+j,b=i*n+(j+1)%n,c=((i+1)%8)*n+(j+1)%n,d=((i+1)%8)*n+j;
        s.quad(rows[a],rows[b],rows[c],rows[d],mat,i==0||i==4?0:1,i==0?.7f:1.f);
    }
    return s;
}

void drip(Kit& k,const Finish& m){
    k.rod({0,-.004f,-.082f},{0,.009f,-.082f},.0084f,m.brass,6);
    k.ring({0,.008f,-.082f},Y,.0088f,.004f,.004f,m.seal,12);
    k.pipe({{0,.008f,-.082f},{0,.028f,-.082f},{0,.028f,-.029f},{0,.014f,-.029f}},
           .0032f,m.hose,8,.011f);
    k.cone({0,.018f,-.029f},{0,.008f,-.029f},.0055f,.0036f,m.brass,10);
    k.ring({0,.007f,-.029f},Y,.0038f,.0016f,.003f,m.seal,10);
}

void channel(Kit& k,const Finish& m,int tile,const Kit::Assembly& spigot){
    // Open trough with a sealed lid and separate end caps.
    k.box({0,-.117f,0},{1.688f,.014f,.205f},m.petrol,.0035f);
    for(float side:{-1.f,1.f}){
        k.box({0,-.064f,side*.097f},{1.684f,.094f,.011f},m.enamel,.002f);
        k.box({0,-.0195f,side*.096f},{1.687f,.005f,.012f},m.seal,.001f);
        k.box({0,-.102f,side*.103f},{1.69f,.009f,.008f},m.petrol,.002f);
        k.push(tr(.846f*side,-.069f,0)*ry(side*pi/2));
        k.plate({0,0,0},{.215f,.115f,.017f},.014f,m.petrol,.0025f);
        k.screws({0,0,.0085f},.18f,.091f,.0058f);
        k.pop();
    }
    k.rod({-.871f,-.001f,-.082f},{.835f,-.001f,-.082f},.0056f,m.hose,10);
    // Supply elbow has a brass tail at x=-.870. The locking ferrule
    // forms the other side of the joint. Drain the far end via its hex cap.
    k.push(tr(0,-.001f,-.082f));
    k.rod(-.871f*X,-.866f*X,.0089f,m.seal,16);
    k.rod(-.866f*X,-.852f*X,.0101f,m.steel,6);
    k.rod(-.852f*X,-.846f*X,.0082f,m.brass,16);
    k.rod(.813f*X,.826f*X,.0083f,m.brass,16);
    k.rod(.826f*X,.830f*X,.0079f,m.seal,16);
    k.rod(.830f*X,.841f*X,.0092f,m.steel,6);
    k.rod(.841f*X,.843f*X,.0064f,m.amber,16);
    k.pop();
    for(int i=-3;i<=3;i++){
        k.put(tile,tr(pitch*i,0,0));
        k.stamp(spigot,tr(pitch*i,0,0));
        if(i%2){
            k.ring({pitch*i-.072f,-.001f,-.082f},X,.0078f,.0053f,.009f,m.steel,12);
            k.box({pitch*i-.072f,-.008f,-.082f},{.011f,.005f,.015f},m.steel,.001f);
        }
    }
    for(float s:{-1.f,1.f}){
        for(float t:{-1.f,1.f}){
            float x=.669f*s+t*.083f;
            k.plate({x,-.06f,.108f},{.029f,.061f,.012f},.006f,m.frame,.0015f);
            k.bolt({x,-.081f,.114f},Z,.005f);
            k.bolt({x,-.039f,.114f},Z,.005f);
        }
        k.pipe({{.669f*s-.083f,-.06f,.11f},{.669f*s-.083f,-.06f,.164f},
                {.669f*s+.083f,-.06f,.164f},{.669f*s+.083f,-.06f,.11f}},.009f,m.grip,12,.023f);
        k.box({.445f*s,-.059f,.1045f},{.063f,.102f,.009f},m.steel,.003f);
        k.box({.445f*s,-.063f,.112f},{.050f,.039f,.01f},m.frame,.002f);
        k.box({.445f*s,-.058f,.119f},{.035f,.035f,.006f},m.enamel,.002f);
        k.rod({.445f*s-.024f,-.045f,.123f},{.445f*s+.024f,-.045f,.123f},.006f,m.steel,12);
        k.bolt({.445f*s,-.067f,.122f},Z,.006f);
    }
}

void valve(Kit& k,const Finish& m,bool feed){
    // Oriented toward the open end of the stack. The disc is supported by
    // three spokes on the packing gland, with an index mark on the rim.
    k.rod(-Y*.034f,Y*.034f,.025f,m.brass,12);
    for(int i:{-1,1})k.rod(Y*(i*.027f),Y*(i*.039f),.028f,m.steel,6);
    k.rod(Z*.013f,Z*.041f,.014f,m.brass,12);
    k.rod(Z*.034f,Z*.043f,.018f,m.steel,6);
    k.rod(Z*.039f,Z*.061f,.008f,m.steel,10);
    int grip=feed?m.red:m.grip;
    k.torus(Z*.054f,Z,.049f,.0067f,grip,30,8);
    for(int i=0;i<3;i++){
        k.push(rz(i*tau/3));
        k.beam(Z*.054f,Z*.054f+Y*.048f,.009f,.006f,grip,.0013f);
        k.pop();
    }
    k.bolt(Z*.061f,Z,.009f);
}

void plumbing(Kit& k,const Finish& m){
    for(float side:{-1.f,1.f}){
        float x=.92f*side;
        k.rod({x,0,0},{x,1.8f,0},.015f,m.hose);
        k.rod({x,0,0},{x,.026f,0},.034f,m.frame,14);
        k.rod({x,.018f,0},{x,.044f,0},.026f,m.steel,6);
        k.rod({x,1.797f,0},{x,1.814f,0},.020f,m.brass,6);
        for(int t=0;t<3;t++){
            float y=surface(t);
            k.push(tr(x,y,0)*ry(side*pi/2));
            k.rod(-Y*.107f,-Y*.041f,.022f,m.brass,12);
            // A full swept elbow emerges from each side of the tee. The
            // two-piece coupler can be backed off with a wrench at the tray.
            for(float j:{-1.f,1.f}){
                k.pipe({{.011f*j,-.073f,0},{lane*j,-.073f,0},{lane*j,-.073f,-.039f}},
                       .013f,m.brass,22,.025f);
                auto end=[&](float a,float b,float r,int mat,int n=20){
                    k.rod({j*lane,-.073f,-a},{j*lane,-.073f,-b},r,mat,n);
                };
                k.rod({j*.021f,-.073f,0},{j*.035f,-.073f,0},.017f,m.brass,14);
                end(.027f,.035f,.016f,m.brass);
                end(.034f,.042f,.0145f,m.steel);
                end(.041f,.055f,.023f,m.steel,6);
                end(.055f,.058f,.019f,m.seal);
                end(.058f,.062f,.022f,m.brass,12);
                end(.062f,.068f,.026f,m.seal);
            }
            k.push(tr(0,.075f,0)); valve(k,m,side<0);k.pop();
            k.pop();
            if(side<0)for(float j:{-1.f,1.f}){
                float z=(lane-.082f)*j;
                k.pipe({{x,y-.073f,0},{x,y-.014f,0},{x,y-.001f,z},{-.869f,y-.001f,z}},
                       .0056f,m.hose,9,.012f);
                k.rod({-.896f,y-.001f,z},{-.870f,y-.001f,z},.0095f,m.brass,6);
            }
        }
    }
}

void trellis(Kit& k,const Finish& m,float half=.849f){
    k.push(tr(0,0,netZ));
    Shape mesh;
    for(float side:{-1.f,1.f}){
        float x=side*half;
        k.rod({x,-.018f,0},{x,.440f,0},.006f,m.steel);
        k.box({x,-.005f,0},{.042f,.012f,.030f},m.frame,.003f);
        for(float sign:{-1.f,1.f})k.bolt({x+sign*.014f,.001f,0},Y,.0048f);
        k.ring({x,.011f,0},Y,.010f,.0055f,.023f,m.brass,18);
        k.rod({x,.425f,0},{x,.440f,0},.009f,m.brass,12);
        for(float y:{.023f,.421f}){
            k.box({x,y,0},{.024f,.018f,.017f},m.frame,.003f);
            k.bolt({x,y,-.0085f},-Z,.0046f);
        }
        // Split collars carry axial tension. Swaged sleeves hold the braided
        // horizontals and the thimbles keep the cord clear of the steel pole.
        for(int j=1;j<5;j++){
            float y=.023f+.0795f*j;
            k.ring({x,y,0},Y,.0083f,.0059f,.010f,m.frame,16);
            k.rod({x-side*.004f,y,.0015f},{x-side*.013f,y,.0015f},.0041f,m.brass,8);
            k.rod({x-side*.013f,y,.0015f},{x-side*.020f,y,.0015f},.00265f,m.steel,12);
            k.bolt({x,y,-.0081f},-Z,.0029f);
        }
    }
    for(float y:{.023f,.421f})k.rod({-half,y,0},{half,y,0},.005f,m.frame);
    for(int j=1;j<5;j++){
        float y=.023f+.0795f*j;
        stem(mesh,{{-half+.018f,y,.0015f},{half-.018f,y,.0015f}},.00145f,.00145f,m.cord,9);
    }
    for(int i=-7;i<=6;i++){
        float x=i*.12f+wireX;
        if(fabsf(x)>half-.01f)continue;
        stem(mesh,{{x,.022f,0},{x,.422f,0}},.0016f,.0016f,m.cord,12);
        for(float y:{.023f,.421f}){
            float sign=y<.25f?1.f:-1.f;
            k.ring({x,y,0},X,.0068f,.0047f,.008f,m.brass,12);
            k.rod({x,y+.004f*sign,0},{x,y+.013f*sign,0},.0029f,m.steel,10);
        }
        for(int j=1;j<5;j++){
            float y=.023f+.0795f*j;
            berry(mesh,tr(x,y,.0008f),{.0035f,.0034f,.003f},m.cord,10);
        }
    }
    k.mesh(std::move(mesh));
    k.pop();
}

void luminaire(Kit& k,const Finish& m){
    // Twin finned heat sinks. A lip shields the source at grazing angles.
    for(float z:{-lane,lane}){
        k.push(tr(0,lampY,z));
        k.box({0,.031f,0},{1.753f,.021f,.172f},m.petrol,.005f);
        k.box({0,.017f,0},{1.711f,.015f,.148f},m.steel,.003f);
        k.box({0,.01f,0},{1.695f,.008f,.095f},m.seal,.002f);
        for(float s:{-1.f,1.f}){
            k.box({0,.045f,s*.052f},{1.733f,.013f,.009f},m.steel,.002f);
            k.beam({-.852f,.012f,s*.069f},{.852f,.012f,s*.069f},.009f,.024f,m.enamel,.002f);
            k.box({.86f*s,.021f,0},{.037f,.052f,.186f},m.frame,.005f);
            k.bolt({.86f*s,.023f,.093f},Z,.007f);
        }
        for(int i=-2;i<=2;i++){
            float x=i*.42f;
            k.box({x,.024f,0},{.011f,.047f,.178f},m.frame,.002f);
            k.bolt({x,.025f,.089f},Z,.0042f);
        }
        k.pop();
    }
    k.box({.891f,lampY+.024f,0},{.031f,.04f,.405f},m.frame,.005f);
    k.box({-.891f,lampY+.024f,0},{.031f,.04f,.405f},m.frame,.005f);
    k.hose({-.863f,lampY+.015f,-.188f},{-.905f,lampY+.009f,-.207f},
          {-.916f,lampY-.047f,-.201f},{-.942f,lampY-.039f,-.206f},.007f,m.hose,9);
    k.rod({-.941f,lampY-.05f,-.206f},{-.941f,lampY-.025f,-.206f},.015f,m.steel,10);
}

void lightBay(Kit& k,float power,bool direct){
    V color{1.f,.778f,.436f};
    int bright=k.glow(color*power*7.2f,{.73f,.65f,.45f});
    // The bright undersides are broken into replaceable diffuser tiles.
    for(float z:{-lane,lane})for(int i=-2;i<=1;i++){
        float x=.42f*(i+.5f);
        k.box({x,lampY+.004f,z},{.404f,.012f,.086f},bright,.004f);
    }
    if(direct&&power>0)k.s.light(k.world({0,lampY-.008f,.031f}),color*power*6.4f,
                              k.dir({.825f,0,0}),k.dir({0,0,.164f}));
}

void structure(Kit& k,const Finish& m){
    // Feet align with pads on the next frame. Side knees retain the shelf
    // ends. Diagonals brace the back without obscuring the working face.
    for(float side:{-1.f,1.f}){
        float x=.946f*side;
        for(float z:{-.273f,.273f}){
            k.box({x,.012f,z},{.098f,.024f,.095f},m.frame,.005f);
            k.box({x,.037f,z},{.061f,.044f,.062f},m.steel,.004f);
            k.box({x,1.116f,z},{.042f,2.145f,.044f},m.petrol,.006f);
            k.box({x,2.19f,z},{.097f,.020f,.094f},m.frame,.004f);
            for(int i:{-1,1})for(int j:{-1,1})
                k.bolt({x+i*.037f,.024f,z+j*.035f},Y,.006f);
            for(float y:{.08f,2.139f})
                k.box({x,y,z},{.049f,.026f,.051f},m.amber,.0025f);
        }
        k.beam({x,2.152f,-.272f},{x,2.152f,.272f},.042f,.039f,m.frame,.005f);
        k.beam({x,.125f,-.28f},{0,2.154f,-.28f},.021f,.026f,m.steel,.003f);
    }
    for(int i=0;i<4;i++){
        float y=surface(i)-.14f;
        for(float z:{-.264f,.264f}){
            k.box({0,y,z},{1.904f,.032f,.04f},m.frame,.005f);
            for(int side:{-1,1}){
                k.push(tr(.935f*side,y,z)*ry(z<0?pi:0));
                k.plate({0,0,.028f},{.081f,.078f,.011f},.01f,m.steel,.002f);
                k.screws({0,0,.033f},.057f,.052f,.006f);
                k.pop();
            }
        }
        for(float x:{-.883f,-.727f,0.f,.727f,.883f})
            k.box({x,y,0},{.038f,.032f,.529f},m.frame,.004f);
        if(i==3)continue;
        for(float x:{-.727f,.727f}){
            for(float z:{-.224f,.224f})k.box({x,y+.015f,z},{.044f,.018f,.037f},m.steel,.003f);
        }
    }
    k.rod({-.941f,.013f,-.206f},{-.941f,2.145f,-.206f},.009f,m.hose,12);
    for(int i=0;i<4;i++){
        float y=surface(i)-.14f;
        k.box({-.944f,y,-.234f},{.021f,.023f,.054f},m.steel,.002f);
        k.ring({-.941f,y,-.206f},Y,.012f,.008f,.021f,m.steel,14);
    }
    k.box({0,2.138f,-.258f},{1.884f,.058f,.043f},m.frame,.006f);
    k.box({0,2.134f,.26f},{1.883f,.067f,.057f},m.petrol,.006f);
    k.box({-.636f,2.13f,.256f},{.45f,.097f,.107f},m.frame,.008f);
    k.vent({-.681f,2.13f,.3095f},.279f,.069f,4,m.steel);
    k.ring({-.472f,2.13f,.315f},Z,.021f,.012f,.014f,m.steel,18);
    k.ellipsoid({-.472f,2.13f,.318f},{.014f,.014f,.007f},m.pilot,14);
    k.pipe({{-.941f,2.136f,-.207f},{-.911f,2.136f,-.199f},{-.911f,2.136f,.235f},
             {-.85f,2.136f,.235f}},.009f,m.hose,10,.021f);
    k.sign({.713f,2.135f,.2885f},.349f,.056f,"NUTRIENT RETURN",m.enamel,m.ink);
}

void plaque(Kit& k,const Finish& m,int index){
    const char* names[]={"BIBB LETTUCE","RUBY CHARD","GENOVESE BASIL","CHERRY TOMATO","MINI CUCUMBER"};
    k.plate({0,0,.003f},{.373f,.074f,.007f},.009f,m.frame,.0015f);
    k.sign({0,0,.0065f},.351f,.060f,names[index],m.enamel,m.ink,false);
    for(int j:{-1,1}){
        k.plate({.178f*j,0,.011f},{.017f,.066f,.012f},.003f,m.steel,.001f);
        k.bolt({.178f*j,0,.017f},Z,.0055f);
    }
    V markers[]={{.52f,.64f,.10f},{.52f,.053f,.083f},{.18f,.47f,.054f},
                 {.75f,.157f,.017f},{.038f,.24f,.15f}};
    k.box({-.207f,0,.004f},{.024f,.063f,.009f},k.paint(markers[index]),.002f);
}

// Bake the repeated cup as one multi-material mesh. Its .075 m body has many
// little roots, struts and substrate grains but needs just one placement.
int bake(Kit& k,const Kit::Assembly& parts){
    size_t nv=0,nt=0;
    for(auto p:parts){
        nv+=k.s.meshes[p.mesh].vertices.size();
        nt+=k.s.meshes[p.mesh].triangles.size();
    }
    Shape mesh;mesh.vertices.reserve(nv);mesh.triangles.reserve(nt);
    for(auto p:parts)mesh.append(k.s.meshes[p.mesh],p.pose,p.mat);
    return k.make(std::move(mesh));
}

int waterMaterial(Kit& k){return k.glass({.974f,.994f,.987f},1.333f,.022f,WATER);}

// Condensation left from previous cycles. Sample actual, aisle-facing blade
// triangles in shelf coordinates so each drop stays put on its own leaf.
void mistResidue(Kit& k,int meshId,T pose,V target,int slot){
    KitRng rng(91752u+slot);
    T inv=inverse(pose);
    const auto& mesh=k.s.meshes[meshId];
    float reach=slot?.245f:.151f;
    std::vector<SurfacePoint> points;
    for(int i=0;i<400&&points.size()<(slot?4u:10u);i++){
        Tri t=mesh.triangles[rng.index(int(mesh.triangles.size()))];
        auto a=mesh.vertices[t.a],b=mesh.vertices[t.b],c=mesh.vertices[t.c];
        if(len2(cross(b.p-a.p,c.p-a.p))<9.e-12f)continue;
        V p=pose*((a.p+b.p+c.p)/3),n=norm(inv.transpose(a.n+b.n+c.n));
        if(p.z<.155f||len2(p-target)>reach*reach||n.z+.42f*n.y<.38f)continue;
        bool free=true;
        for(auto drop:points)if(len2(drop.p-p)<.00012f)free=false;
        if(free)points.push_back({p,n});
    }
    int water=waterMaterial(k);
    for(auto [p,n]:points){
        float r=rng.range(.0018f,.0042f);
        k.push(face(p+n*r*.54f,n));
        k.ellipsoid({},r*V{.98f,1,.78f},water,20);
        k.pop();
    }
}

void servicePatch(Kit& k,const Finish& m){
    k.push(tr(-.314f,-.059f,lane+.1025f));
    k.plate({0,0,.0015f},{.150f,.070f,.0032f},.012f,m.seal,.0006f);
    k.plate({0,0,.005f},{.146f,.065f,.004f},.010f,m.petrol,.0008f);
    k.screws({0,0,.007f},.122f,.043f,.0045f);
    k.push(tr(-.025f,0,.0074f)*rz(-.19f));
    k.box({},{.016f,.059f,.0008f},m.amber,.0002f);
    k.pop();
    k.pop();
}
} // namespace

Hydroponics::Hydroponics(Kit& kit):k(kit){
    Finish m(k);
    k.begin();netPot(k,m);int pot=bake(k,k.end());
    cup={{pot,-1,{}}};
    int tile=k.make(lid(m.enamel));
    k.begin();drip(k,m);auto spigot=k.end();
    k.begin();channel(k,m,tile,spigot);auto trough=k.end();
    k.begin();trellis(k,m);luminaire(k,m);auto shelf=k.end();

    k.begin();
    structure(k,m);plumbing(k,m);
    for(int i=0;i<3;i++){
        k.stamp(shelf,tr(0,surface(i),0));
        k.stamp(trough,tr(0,surface(i),lane));
        k.stamp(trough,tr(0,surface(i),-lane)*scale(1,1,-1));
    }
    frame=k.end();
    for(int i=0;i<5;i++){
        k.begin();plaque(k,m,i);labels[i]=k.end();
        for(int j=0;j<3;j++){
            Growth crop(k,Crop(i),j);crop.generate();
            cultivars[i][j]={k.make(std::move(crop.plant)),k.make(std::move(crop.dew))};
        }
    }
}

void Hydroponics::plant(T pose,Crop crop,int stage){
    auto model=cultivars[int(crop)][stage];
    k.put(model.foliage,pose);
    k.put(model.water,pose,waterMaterial(k));
}

void Hydroponics::cluster(T pose,Crop species,int seed,float size){
    KitRng rng(unsigned(seed)*87u+7233u);
    k.stamp(cup,pose);
    plant(pose*scale(size),species,rng.index(3));
}

void Hydroponics::socket(T pose,bool net){
    Finish m(k);
    k.push(pose);
    k.mesh(lid(m.enamel));
    k.box({0,-.113f,0},{.238f,.014f,.203f},m.petrol,.003f);
    for(float side:{-1.f,1.f}){
        k.box({0,-.062f,side*.097f},{.238f,.091f,.009f},m.enamel,.002f);
        k.box({side*.115f,-.062f,0},{.008f,.091f,.188f},m.petrol,.002f);
    }
    if(net){
        k.box({0,-.020f,-.070f},{.409f,.020f,.034f},m.frame,.003f);
        k.push(tr(0,0,lane));trellis(k,m,.179f);k.pop();
    }
    k.pop();
}

void Hydroponics::rack(T pose,int serial,float power,bool sampleLights){
    KitRng rng(unsigned(serial)*9217u+678133u);
    Finish m(k);
    k.push(pose);
    k.stamp(frame);
    k.text({0,2.136f,.289f},"GROW  /  "+std::to_string(serial),.039f,m.enamel,.195f,.14f);
    constexpr Crop front[]={Crop::Chard,Crop::Tomato,Crop::Lettuce,Crop::Basil};
    for(int level=0;level<3;level++){
        k.push(tr(0,surface(level),0));
        lightBay(k,power,sampleLights);
        if(serial==2&&level==0)servicePatch(k,m);
        for(int side:{-1,1}){
            Crop crop=front[(unsigned(serial)+level)%4];
            if(side<0)crop=(unsigned(serial)+level)%3!=0?Crop::Vine:
                            (crop==Crop::Basil?Crop::Chard:Crop::Basil);
            k.stamp(labels[int(crop)],tr(0,-.058f,side*(lane+.1025f))*ry(side<0?pi:0));
            int previous=-1;
            for(int i=-3;i<=3;i++){
                T position=tr(pitch*i,0,lane*side);
                k.stamp(cup,position*ry(tau*rng.unit()));
                bool vine=crop==Crop::Vine,tomato=crop==Crop::Tomato;
                float size=rng.range(.882f,1.065f);
                float rotation=vine?0.f:(tomato?rng.range(-.65f,.65f):tau*rng.unit());
                int stage=rng.chance(.13f)?0:1+rng.index(2);
                if(stage==previous&&stage>0)stage=3-stage;
                if(i==0&&side==1&&level==1){stage=2;size=1;}
                previous=stage;
                float width=size*rng.range(.918f,1.057f);
                float height=size*rng.range(.951f,1.032f);
                if(tomato&&rng.chance(.47f))width=-width;
                T growth=vine?scale(1,size,1):scale(width,height,size);
                if(crop==Crop::Lettuce){
                    float lean=rotation+1.7f*i+stage;
                    growth=rx(.064f*sinf(lean))*rz(.049f*cosf(lean))*
                           scale(1,1+.054f*cosf(2*lean),1)*growth;
                }
                T local=position*ry(rotation)*growth;
                plant(local,crop,stage);
                if(serial==2&&level==1&&side==1&&std::abs(i)<=1)
                    mistResidue(k,cultivars[int(crop)][stage].foliage,local,mistTarget-Y*surface(level),i);
            }
        }
        k.pop();
    }
    k.pop();
}

} // namespace lantern
