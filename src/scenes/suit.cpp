#include "suit.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace lantern {
namespace {

// Draft the pattern in millimetres. +X is the back of a right hand, +Y is
// the index edge, +Z is proximal. Mirror the whole pattern for the left.
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
float sq(float x){return x*x;}
float bell(float x,float r){return std::exp(-sq(x/r));}
float band(float x,float a,float b,float feather){
    return smoothstep(a-feather,a,x)*smoothstep(b+feather,b,x);
}
V unit(V a,V b){return len2(a)<1e-9f?b:norm(a);}
float rounded(float cosA,float gain){return cosA*(1+gain*(1-cosA*cosA));}

struct Cloth {
    int canvas,shell,web,edge,thread,brown,orange,hem;
    int palm,suede,grip,tread,rubber,shield,guard;
    int race,blue,chrome,shadow,brass,ink;
    explicit Cloth(Kit& k){
        canvas=k.fabric({.675f,.632f,.523f},.83f,.49f);
        shell=k.fabric({.584f,.549f,.456f},.84f,.61f);
        web=k.fabric({.333f,.321f,.277f},.8f,.72f);
        edge=k.fabric({.44f,.404f,.316f},.79f,.66f);
        thread=k.fabric({.773f,.722f,.59f},.76f,.34f);
        brown=k.fabric({.159f,.132f,.095f},.85f,.74f);
        orange=k.fabric({.647f,.105f,.018f},.84f,.64f);
        hem=k.fabric({.414f,.06f,.012f},.79f,.68f);
        palm=k.fabric({.164f,.184f,.175f},.9f,.72f);
        suede=k.fabric({.274f,.268f,.221f},.86f,.73f);
        grip=k.mat({{.054f,.073f,.076f},.61f,0,.01f,{},RUBBER,.49f,1.75f,1.46f,.93f});
        tread=k.mat({{.101f,.122f,.119f},.65f,0,.02f,{},RUBBER,.58f,1.55f,1.46f,.85f});
        rubber=k.rubber({.019f,.025f,.03f},.64f,.36f);
        shield=k.mat({{.488f,.474f,.399f},.66f,0,.045f,{},RUBBER,.52f,1.6f,1.46f,.57f});
        guard=k.fabric({.716f,.666f,.554f},.87f,.54f);
        race=k.metal({.223f,.236f,.241f},.41f,.39f);
        blue=k.mat({{.041f,.152f,.402f},.294f,.76f,.39f,{},PAINT,.41f,2.55f,1.46f,.59f});
        chrome=k.metal({.494f,.516f,.501f},.245f,.34f);
        shadow=k.metal({.058f,.067f,.073f},.46f,.41f);
        brass=k.metal({.54f,.354f,.135f},.38f,.39f);
        ink=k.plain({.862f,.833f,.704f});
    }
};

// One mesh per moving part. Sample the actual garment to locate patches and
// thread so these move as one with the folds beneath. Normals are smoothed
// across interior rings, never across a cut edge or the bottom of a trim.
struct Pattern: Shape {
    Pattern(){vertices.reserve(7000);triangles.reserve(11500);}
    void cap(int first,int n,bool reverse,int mat){
        V centre{},normal{};
        for(int i=0;i<n;++i)centre+=vertices[first+i].p;
        centre/=float(n);
        for(int i=0;i<n;++i)
            normal+=cross(vertices[first+i].p-centre,vertices[first+(i+1)%n].p-centre);
        normal=norm(normal)*(reverse?-1.f:1.f);
        int top=vert(centre,normal);
        for(int i=0;i<n;++i)vert(vertices[first+i].p,normal,.22f);
        for(int i=0;i<n;++i){
            int a=top+1+i,b=top+1+(i+1)%n;
            if(reverse)tri(top,b,a,mat);else tri(top,a,b,mat);
        }
    }
    template<class Map,class Finish>
    void tube(int n,int rows,Map map,Finish finish,int capMat,bool loop=false){
        int start=int(vertices.size());
        auto ix=[&](int i,int j){
            return start+((i+n)%n)+n*(loop?(j+rows)%rows:std::clamp(j,0,rows-1));
        };
        for(int j=0;j<rows;++j)for(int i=0;i<n;++i)
            vertices.push_back(map(tau*i/n,float(j)/(rows-!loop)));
        for(int j=0;j<rows;++j)for(int i=0;i<n;++i){
            int a=ix(i,j),b=ix(i+1,j),d=ix(i,j+1);
            V du=vertices[b].p-vertices[ix(i-1,j)].p;
            V dv=vertices[d].p-vertices[ix(i,j-1)].p;
            vertices[a].n=norm(cross(du,dv));
            if(loop||j<rows-1)
                quad(a,b,ix(i+1,j+1),d,finish(tau*(i+.5f)/n,(j+.5f)/(rows-!loop)));
        }
        if(!loop){
            cap(start,n,true,capMat);
            cap(start+n*(rows-1),n,false,capMat);
        }
    }
    // Parallel-transported seam. Open ends turn under the panel at each bite.
    template<class Path>
    void cord(Path path,int steps,float r,int mat,int sides=6,bool loop=false){
        std::vector<T> frames;
        frames.reserve(steps+1);
        V last{};
        for(int i=0;i<steps+!loop;++i){
            float t=float(i)/steps,d=.2f/steps;
            V p=path(t);
            V tangent=unit(path(std::min(1.f,t+d))-path(std::max(0.f,t-d)),Z);
            V a=i?unit(last-tangent*dot(tangent,last),face({},tangent).x):face({},tangent).x;
            last=a;
            frames.push_back({a,cross(tangent,a),tangent,p});
        }
        tube(sides,int(frames.size()),[&](float a,float t){
            auto f=frames[int(std::round(t*steps))];
            return Vertex{f.point({r*std::cos(a),r*std::sin(a),0}),{},.25f,.9f};
        },[&](float,float){return mat;},mat,loop);
    }
    // Short, slightly arched stitches. Each pierces the cloth at its two ends.
    template<class Path>
    void stitch(Path path,int count,float r,int mat){
        for(int i=0;i<count;++i){
            float a=(i+.1f)/count,b=(i+.84f)/count;
            V p=path(a,-.58f*r),q=path(b,-.58f*r),m=path((a+b)*.5f,.64f*r);
            V along=unit(q-p,X),side=face({},along).x,up=cross(along,side);
            int base=int(vertices.size());
            constexpr int n=5;
            for(int j=0;j<3;++j)for(int k=0;k<n;++k){
                float u=tau*k/n;
                V radial=side*std::cos(u)+up*std::sin(u);
                int v=vert((j==0?p:j==1?m:q)+radial*r*(j==1?1.f:.76f),
                           norm(radial+along*((j-1)*.39f)),.15f,.94f);
                if(j>0){
                    int w=k==n-1?v+1-n:v+1;
                    quad(v-n,w-n,w,v,mat);
                }
            }
            for(int j=1;j<n-1;++j){
                tri(base,base+j+1,base+j,mat);
                int z=base+2*n;
                tri(z,z+j,z+j+1,mat);
            }
        }
    }

    // Rounded, welted leather or moulded pad. Map(u,v,height) is a curved
    // piece of the pattern. Both the underside and the edge return are real.
    template<class Map>
    void patch(Map map,int nx,int ny,float height,int top,int border,float round=.19f){
        int base=int(vertices.size()),sheet=(nx+1)*(ny+1);
        auto idx=[&](int i,int j){return base+std::clamp(i,0,nx)+(nx+1)*std::clamp(j,0,ny);};
        for(int layer=0;layer<2;++layer){
            for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i){
                float u=2.f*i/nx-1,v=2.f*j/ny-1;
                float x=u*std::sqrt(1-2*round*sq(v)),y=v*std::sqrt(1-2*round*sq(u));
                float d=std::min(std::min(i,nx-i)*1.f,std::min(j,ny-j)*1.f);
                float lift=height*(.36f+.56f*smoothstep(0,1.43f,d)+.08f*(1-sq(u)*sq(v)));
                vert(map(x,y,layer?-.51f:lift),{},d<1?.8f:.13f,layer?.65f:d<1?.79f:1.f);
            }
            for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i){
                int off=sheet*layer,a=idx(i,j)+off;
                V du=vertices[idx(i+1,j)+off].p-vertices[idx(i-1,j)+off].p;
                V dv=vertices[idx(i,j+1)+off].p-vertices[idx(i,j-1)+off].p;
                vertices[a].n=norm(cross(du,dv))*(layer?-1.f:1.f);
                if(i==nx||j==ny)continue;
                int b=a+1,d=a+nx+1,c=d+1;
                bool rim=i==0||j==0||i==nx-1||j==ny-1;
                if(layer)quad(a,d,c,b,border);else quad(a,b,c,d,rim?border:top);
            }
        }
        auto side=[&](int a,int b){
            quad(vertices[b].p,vertices[a].p,vertices[a+sheet].p,vertices[b+sheet].p,border,.63f,.78f);
        };
        for(int i=0;i<nx;++i){
            side(idx(i,0),idx(i+1,0));side(idx(i+1,ny),idx(i,ny));
        }
        for(int j=0;j<ny;++j){
            side(idx(nx,j),idx(nx,j+1));side(idx(0,j+1),idx(0,j));
        }
    }
};

// Axes for the four digits. Larger radius on the index and middle fingers,
// recessed little finger and an arc to the knuckle line.
constexpr float widths[]={11.95f,12.26f,11.37f,10.28f,13.45f};
constexpr float bases[]={36.3f,11.55f,-12.65f,-35.15f};
constexpr float fingerLength[]={96.5f,102.f,95.f,79.8f};
constexpr float spread[]={10.8f,2.9f,-4.1f,-12.3f};

enum class Pose {Grip,Tablet,Reach};
struct Hand {
    Pose pose;
    float radius,curl,side;
    V thumb{};                         // desired tablet pad contact
    float back()const{return pose==Pose::Tablet?0.f:radius;}
    float grip(int f)const {
        if(pose==Pose::Tablet)return 1;
        if(pose==Pose::Reach&&f==0)return 0;
        float q=clamp01(curl);
        return q+q*(1-q)*(.145f*(f-1.f));
    }
    // The tablet is pinched at its edge. The wrist fans outward, leaving
    // room for the joint between the thumb and the heel of the hand.
    float flare(float t)const{return pose==Pose::Tablet?15.f*smoothstep(.29f,.85f,t):0;}
    float offset()const{return pose==Pose::Grip&&side<0?1.f:0.f;}
    V wrist()const{return {back()+25.f+flare(1)+4*offset(),-5.6f-7*offset(),100.f};}
    V digit(int f,float t)const{
        float w=widths[f],c=grip(f);
        float s=t*fingerLength[f]-9.f;
        float y=bases[f]+spread[f]*smoothstep(.03f,1,t)*(1-c)
                        +(f-1.5f)*smoothstep(.5f,1,t)*c*.8f;
        float knuckle=.96f*bell(t-.12f,.18f)+.54f*bell(t-.427f,.16f)
                      +.48f*bell(t-.723f,.135f);
        float distance=w+1.4f+knuckle-1.58f*t;
        if(pose==Pose::Tablet){
            // Unroll the far side into a flat gripping plane. The centre
            // of the first bend stands a few mm clear of the tablet corner.
            float bend=20.f,zStart=-radius+7.7f,l=s+zStart;
            float angle=std::clamp(l/bend,0.f,.5f*pi);
            float flat=std::max(0.f,l-.5f*pi*bend);
            float dr=(distance-12.3f)*smoothstep(0,1.37f,angle);
            return V{(bend+dr)*std::cos(angle)-flat,y,
                zStart-(bend+dr)*std::sin(angle)-std::min(l,0.f)};
        }
        // The splayed reach and the grasp share the same arc length. Curl
        // bends the centre line about a virtual cylinder of variable radius.
        if(pose==Pose::Grip){
            // The index stays clear of the trigger. On the shaft the middle
            // fingertip reaches furthest, and the little finger trails it.
            constexpr float draw[]={-5.f,13.35f,4.35f,-7.6f};
            constexpr float rise[]={.23f,.88f,2.67f,4.77f};
            constexpr float crush[]={1.27f,1.81f,1.47f,1.02f};
            float support=sq(c)*smoothstep(f==0?.689f:.375f,.985f,t);
            s+=draw[f]*support;
            y+=rise[f]*support;
            distance-=crush[f]*sq(c)*smoothstep(.66f,.899f,t);
        }
        float rest=pose==Pose::Reach&&f==0?0.f:(.102f+.033f*f);
        float k=mix(rest,1.f,c);
        float arc=radius+w+1.f;
        float angle=s*k/arc;
        float x=(radius+distance)-2*sq(std::sin(.5f*angle))*arc/std::max(.0001f,k);
        float z=k<.0001f?-s:-arc*std::sin(angle)/k;
        float d=distance-w-1;
        x+=d*(std::cos(angle)-1);
        z-=d*std::sin(angle);
        return {x,y,z};
    }
    V opposable(float t)const{
        if(pose==Pose::Tablet){
            // Just under the distal joint lies the centre of the key pad.
            // Its path ends in a level patch tangent to the key, including
            // when the key is held down and the tablet is still moving.
            V target=thumb+12.7f*Z;
            V dir=unit(V{-1,-.22f-.143f*side+(thumb.y-10.f)*.015f,0},-X);
            if(t>=.80f)return target+dir*((t-.80f)*69.f);
            float shortReach=1-smoothstep(16,40,-thumb.x);
            V root={31+4*shortReach,-11+.16f*thumb.y-2.5f*side,69+.24f*(target.z-32)};
            V joint=mix(root,target,.39f)+V{-6.5f,17.f+2.4f*side,6.5f};
            float span=std::clamp(.334f*len(target-root),21.f,29.f);
            return bezier(root,joint,target-span*dir,target,t/.8f);
        }
        float r=radius;
        V p0={r+10,13-3*offset(),54};
        V p1={r-7,36-5*offset(),r+22+2*offset()};
        V p2=mix(V{-r-34,57,r+23},V{-r-15,55,r+12},curl);
        V p3=mix(V{-r-40,62,-6},V{-r-11.7f,59,-7+5*offset()},curl);
        return bezier(p0,p1,p2,p3,t);
    }
};

// The grip compresses locally under a few tenths of a mm of preload. Keep
// the outer guard, welt and pads on the same contact surface as the shell.
float compress(float q) {
    if(q>.75f)return q;
    return .75f-.90f*std::tanh((.75f-q)/.9f);
}
V contact(const Hand& h,V p,bool thumb=false){
    if(h.pose==Pose::Grip){
        float d=std::sqrt(sq(p.x)+sq(p.z));
        if(d<h.radius+.75f && d>1e-5f){
            float scale=(h.radius+compress(d-h.radius))/d;
            p.x*=scale;p.z*=scale;
        }
    }
    if(h.pose==Pose::Tablet){
        if(thumb){
            if(p.x<.5f&&p.z<h.radius)p.z=h.radius+compress(p.z-h.radius);
        }else{
            V corner{std::max(p.x,0.f),0,std::max(std::abs(p.z)-h.radius,0.f)};
            float d=len(corner);
            if(d>0&&d<.75f){
                p+=corner*V{1,0,p.z<0?-1.f:1.f}*((compress(d)-d)/d);
            }else if(d==0){
                if(p.x>std::abs(p.z)-h.radius)p.x=compress(p.x);
                else p.z=std::copysign(h.radius+compress(std::abs(p.z)-h.radius),p.z);
            }
        }
    }
    return p;
}

struct Finger {
    const Hand& h;
    int f;
    T cuff;
    bool thumb()const{return f==4;}
    bool saddle()const{return thumb()&&h.pose!=Pose::Tablet;}
    V centre(float t)const{return thumb()?h.opposable(t):h.digit(f,t);}
    T frame(float t)const{
        V tangent=unit(centre(t+.002f)-centre(t-.002f),-Z);
        if(thumb()&&h.pose==Pose::Tablet&&t>=.7999f)tangent=norm(centre(t+.002f)-centre(t));
        V dorsal=unit(cross(thumb()?Y:-Y,tangent),X);
        return {dorsal,cross(tangent,dorsal),tangent,centre(t)};
    }
    float hinge(float t,float a)const {
        float phase=.013f*std::sin(a+.65f*f);
        return thumb()?bell(t-.544f+phase,.062f):
                    bell(t-.439f+phase,.054f)+bell(t-.704f-phase,.044f)*.83f;
    }
    V freeSkin(float a,float t,float lift)const{
        T m=frame(t);
        float load=(!thumb()&&h.pose==Pose::Grip)?sq(h.grip(f)):0;
        // The distal phalanges roll around the shaft by different amounts.
        // Carry the side seam and tread around with the actual finger.
        constexpr float turn[]={.18f,-.32f,.28f,.11f,0};
        a+=turn[f]*load*smoothstep(.65f,.918f,t);
        float c=std::cos(a),s=std::sin(a),hingeShape=hinge(t,a);
        float w=widths[f];
        float crease=(1.5f*bell(t-.377f+.018f*s,.017f)
                      +1.18f*bell(t-.653f-.012f*s,.019f));
        if(thumb())crease=1.52f*bell(t-.467f+.018f*s,.024f);
        float root=bell(t,.282f);
        float nail=smoothstep(.652f,thumb()?.789f:.827f,t);
        float side=w*(1-.104f*t-.036f*nail)+(.95f*root+.68f*hingeShape);
        float press=clamp01(-c)*crease;
        float depth=w*(1.053f-.112f*t)+1.7f*root+1.14f*hingeShape-press;
        float wrink=.46f*std::sin(48*t+1.6f*s+.7f*f)*(.23f+root+.82f*hingeShape);
        if(thumb()){
            side+=3.f*root;
            depth=mix(depth+4.5f*root,11.35f,nail);
            wrink*=1-nail;
            if(h.pose==Pose::Tablet){
                float heel=bell(t-.224f,.214f)*(1-smoothstep(.43f,.701f,t));
                side+=4.35f*heel;
                depth+=3.25f*heel;
                wrink+=heel*.77f*std::sin(35*t+2*s);
                float tuck=.46f+.54f*smoothstep(0,.178f,t);
                side*=tuck;
                depth*=tuck;
            }
        }
        constexpr float ends[]={.836f,.865f,.844f,.806f,.854f};
        constexpr float taper[]={.953f,1.f,.928f,.86f,1.f};
        float end=thumb()?.854f:mix(.885f,ends[f],load);
        float nose=std::max(0.f,(t-end)/(1-end));
        float pressure=load*smoothstep(.679f,.857f,t);
        // A loaded rubber pad spreads sideways and assumes the cylinder's
        // curvature. The outer shell shortens over the distal joint.
        float cap=std::sqrt(std::max(.003f,1-sq(nose)*(1-.14f*pressure*(1-nose))));
        side+=pressure*(.38f+.43f*clamp01(-c));
        side*=mix(1,taper[f],pressure);
        depth*=1-.067f*pressure*clamp01(c);
        float x=rounded(c,.155f-.056f*pressure)*((depth+wrink)*cap+lift);
        float y=rounded(s,.154f-.085f*pressure)*((side+.35f*wrink)*cap+lift);
        V p=m.point({x,y,0});
        if(thumb()&&h.pose==Pose::Tablet&&t>.64f){
            // The contact plane through the pad apex follows the key. Keep
            // the sides of the pad from passing through it on the downstroke.
            p.z=std::max(p.z,h.thumb.z-.04f);
        }
        return p;
    }
    V gusset(float a,float t,float lift)const;
    V surf(float a,float t,float lift=0)const{
        V p=saddle()&&t<.402f?gusset(a,t,lift):freeSkin(a,t,lift);
        return contact(h,p,thumb());
    }
    void sew(Pattern& m,const Cloth& c)const {
        m.tube(thumb()?40:32,61,[&](float a,float t){
            float crease=hinge(t,a)*clamp01(-std::cos(a));
            float exposed=clamp01(.22f+.4f*hinge(t,a)+.41f*smoothstep(.8f,.98f,t));
            return Vertex{surf(a,t),{},exposed,1-.25f*crease-.15f*bell(t,.2f)};
        },[&](float a,float t){
            if(t>.843f)return t>.932f?c.grip:c.tread;
            if(saddle()&&t<.133f)return std::cos(a)<-.21f?c.palm:c.shell;
            if(std::cos(a)<-.25f)return c.palm;
            if(std::cos(a)<.26f)return c.suede;
            return c.guard;
        },c.grip);

        // Gusset edge bindings follow a shallow S through both joints.
        for(float s:{-1.f,1.f}){
            auto seam=[&](float u,float gap,float z){
                float t=mix(saddle()?.025f:.061f,.856f,u);
                float tuck=1.35f*smoothstep(.786f,.843f,t);
                return surf(s*(1.36f+.062f*std::sin(8*t+.4f*f)+gap),t,z-tuck);
            };
            m.cord([&](float u){return seam(u,0,.12f);},35,.71f,c.edge);
            m.stitch([&](float u,float z){return seam(u,-.125f,z+.12f);},16,.263f,c.thread);
        }
        if(thumb()){
            // A crescent of facing follows the thumb from inside the palm
            // around the thenar mound. Both ends tuck into the side seams.
            auto turn=[&](float u,float inset,float lift){
                float a=mix(-2.39f,1.44f,u);
                float t=(saddle()?.147f:.244f)+.027f*std::cos(a+.4f)+inset;
                float tuck=1.12f*(1-band(u,.10f,.90f,.095f));
                return surf(a,t,lift-tuck);
            };
            m.cord([&](float u){return turn(u,0,.095f);},50,.765f,c.edge);
            m.stitch([&](float u,float z){return turn(u,.026f,z+.11f);},21,.304f,c.thread);
        }
        // Floating armour over the PIP joint. The low skirt stays tucked
        // behind a stitched facing while the raised protector flexes.
        float kn=thumb()?.548f:.44f;
        float span=thumb()?.149f:.121f;
        auto pad=[&](float u,float v,float z){
            return surf(.898f*u,kn+v*span+.019f*u,z);
        };
        m.patch(pad,10,8,2.2f,c.shield,c.edge);
        for(float p:{-.49f,.16f,.65f}){
            m.patch([&](float u,float v,float z){
                return pad(.76f*u,p+.123f*v,2.05f+z);
            },8,4,.95f,c.guard,c.shield,.15f);
        }
        // Two rubber lands either side of the interphalangeal joint plus
        // a separate, thicker contact pad on the fingertip.
        auto grip=[&](float centre,float length,float half,float height){
            m.patch([&](float u,float v,float z){
                return surf(pi+u*half,centre+v*length,z);
            },10,10,height,c.grip,c.tread);
        };
        if(!thumb()){
            grip(.239f,.126f,1.046f,1.41f);
            grip(.565f,.078f,1.034f,1.29f);
        }else grip(.345f,.126f,.952f,1.34f);
        grip(.80f,.117f,1.14f,1.35f);
        for(int i=0;i<3;++i){
            float t=.848f+i*.032f;
            m.cord([&](float u){
                float a=mix(-1.12f,1.12f,u);
                return surf(a,t-.013f*sq(a),.12f);
            },12,.43f,c.grip,5);
        }
        // The rubber cap returns over the nail, with a beefier rolled rim.
        m.cord([&](float u){
            return surf(mix(-1.42f,1.42f,u),.838f-.013f*std::cos(tau*u),.1f);
        },16,.7f,c.tread);
    }
};

struct Palm {
    const Hand& h;
    T cuff;
    // A closed metacarpal sweep with distinct dorsal/thenar silhouettes.
    // The inner gusset swells toward the thumb, leaving a crease through
    // the heel. The last few folds take up wrist deflection at the bearing.
    V surf(float a,float t,float lift=0)const{
        float c=std::cos(a),s=std::sin(a),cu=rounded(c,.276f),su=rounded(s,.243f);
        float y=su*(41+9*smoothstep(0,.16f,t)-6*smoothstep(.43f,.79f,t));
        float saddle=smoothstep(.46f,.94f,t);
        float leading=1-smoothstep(0,.20f,t);
        float back=h.back()+15.5f+5.3f*smoothstep(.08f,.50f,t)+(4.2f+4*h.offset())*saddle+h.flare(t);
        float deep=7.8f+9.5f*smoothstep(-.03f,.12f,t)+5.3f*smoothstep(.13f,.5f,t)+18.7f*saddle;
        float thenar=5.5f*bell(y-28,16)*bell(t-.49f,.205f);
        if(h.pose==Pose::Grip)
            thenar+=(6.1f+4.2f*h.curl)*bell(y-34,19)*bell(t-.341f,.155f);
        float ulnar=3.4f*bell(y+26,15)*bell(t-.38f,.227f);
        float islands=0;
        for(float pos:bases)islands+=bell(y-pos,9.6f);
        float dorsal=(1.9f*islands-.62f)*bell(t-.19f,.21f);
        float t0=t+.053f*s+.019f*std::sin(3*a+4*t);
        float fold=1.8f*bell(t0-.58f,.043f)-1.25f*bell(t0-.63f,.026f)
                   +1.5f*bell(t0-.73f,.036f)-1.55f*bell(t0-.77f,.024f)
                   +1.32f*bell(t0-.84f,.042f)
                   +.55f*std::sin(39*t+3*s+1.25f*std::sin(a*4+12*t))*bell(t-.4f,.28f);
        deep+=fold+(c>0?dorsal:thenar+ulnar);
        float x=back+(deep+lift)*cu;
        float z=-7.f+107*t+leading*(7.2f*sq(su)-2.7f*su);
        y+=su*(fold+lift)+1.7f*bell(t-.4f,.21f)+h.wrist().y*saddle;
        // Spread the bend over the heel so that the inner wrist cannot
        // fold back through the pressure shell as the operator pulls.
        V centre{back,h.wrist().y*saddle,z};
        V crossSection=V{x,y,z}-centre;
        V turned=mix(crossSection,cuff.vec(crossSection),smoothstep(.34f,1,t));
        V rim=cuff.vec({(43.5f+lift)*c,(43.5f+lift)*s,0});
        return contact(h,centre+mix(turned,rim,smoothstep(.67f,1,t)));
    }
    void sew(Pattern& m,const Cloth& c)const{
        m.tube(64,49,[&](float a,float t){
            return Vertex{surf(a,t),{},.45f*bell(t-.15f,.15f),1-.19f*bell(t-.87f,.09f)};
        },[&](float a,float t){
            if(t>.84f)return c.web;
            if(std::cos(a)<-.25f&&t<.63f)return c.palm;
            return std::cos(a)>.34f?c.canvas:c.shell;
        },c.shell);
        // The back facing distributes stress out of the four finger webs.
        auto shield=[&](float u,float v,float z){
            return surf(u*(.976f-.148f*v)+.045f,.385f+.227f*v+.027f*u*u,z);
        };
        m.patch(shield,30,19,1.65f,c.guard,c.edge,.16f);
        for(float side:{-1.f,1.f}){
            auto seam=[&](float u,float gap,float z){
                float t=.08f+.79f*u;
                return surf(side*(1.302f-.19f*bell(u-.55f,.24f)+gap),t,z);
            };
            // A bound edge bridges the tightest gathers at the inside
            // wrist. Its cord has greater bending stiffness than the cloth.
            m.cord([&](float u){
                return seam(u,0,.18f)*.52f+
                      (seam(u-.024f,0,.18f)+seam(u+.024f,0,.18f))*.24f;
            },46,.69f,c.edge);
            m.stitch([&](float u,float z){return seam(u,.049f,z+.14f);},23,.31f,c.thread);
        }
        m.stitch([&](float u,float z){
            float a=u*1.76f-.88f;
            return shield(a,.89f-.12f*sq(a),1.57f+z);
        },21,.32f,c.thread);
        // Padded knuckles with separate lapped skirts, each biased toward
        // its own finger instead of lying along a straight horizontal bar.
        constexpr float angles[]={.708f,.19f,-.218f,-.704f};
        constexpr float sizes[]={.216f,.191f,.19f,.225f};
        for(int f=0;f<4;++f){
            auto knuckle=[&](float u,float v,float z){
                float angle=angles[f]+u*sizes[f];
                float t=.158f+.112f*v+(f==3?.023f:.002f*f);
                return surf(angle,t,z+.82f*(1+v));
            };
            m.patch(knuckle,10,10,2.72f,c.shield,c.web,.215f);
            m.patch([&](float u,float v,float z){
                return knuckle(.76f*u,.68f*v,2.43f+z);
            },10,8,1.23f,c.guard,c.shield);
        }
        // Broken palm reinforcement permits the heel to fold across a rail.
        for(float side:{-1.f,1.f}){
            m.patch([&](float u,float v,float z){
                float a=pi+side*(.519f+.039f*v)+.49f*u;
                return surf(a,.341f+.197f*v+.047f*u,z);
            },12,12,1.97f,c.grip,c.suede);
        }
        // Wrist welt standing just in front of the metal retaining lip.
        for(float t:{.754f,.818f}){
            m.cord([&](float u){
                float a=tau*u;
                return surf(a,t+.013f*std::sin(2*a),.37f);
            },76,1.01f,t>.8f?c.brown:c.edge,7,true);
        }
    }
};

// Use the actual heel and cuff orientation as the sewing pattern. The
// annulus starts under the palm, rises through the facing and transitions
// tangentially into the free thumb. The visible joint has no cut end.
V Finger::gusset(float a,float t,float lift)const{
    float c=std::cos(a),s=std::sin(a);
    Palm base{h,cuff};
    float angle=pi-.286f+.053f*h.offset()-(.446f+.016f*lift)*s+.061f*c;
    float lat=.549f+(.173f+.008f*lift)*c+.014f*s;
    V under=base.surf(angle,lat,-4.7f);
    V lip=base.surf(angle,lat,5.9f);
    constexpr float end=.402f;
    V tip=freeSkin(a,end,lift);
    V tangent=(freeSkin(a,end+.003f,lift)-freeSkin(a,end-.003f,lift))/.006f;
    return bezier(under,lip,tip-tangent*(end/3),tip,t/end);
}

// The elbow lies in cuff coordinates. Draft the tape and welt paths on
// the same wrinkled surface, so they stay attached as the arm extends.
struct Sleeve {
    V elbow;
    float side;
    float length;
    Sleeve(V p,float hand):elbow(p),side(hand),length(std::max(len(p),1.f)){}
    float tapeMid()const{return std::min(.411f,(106.f-7.8f*side)/length);}
    float tapeWidth()const{return std::min(.111f,22.7f/length);}
    float tape(float a,float t)const{
        return tapeMid()+t*tapeWidth()+.009f*std::sin(2*a+.27f*side)+.0036f*std::sin(5*a+.3f)
                +.0024f*std::sin(9*a+1.26f*t+.36f*side);
    }
    T spine(float t)const{
        V source=(Z*length-elbow);
        V p=elbow*t+source*(t*sq(sq(1-t)));
        V tangent=unit(elbow+source*(sq(1-t)*(1-t)*(1-5*t)),Z);
        return face(p,tangent,Y)*rz(side*(.133f+.201f*t));
    }
    // Oblique draw folds taper out on either side of a seam. Several
    // fork into smaller creases. The bias-cut tape restricts their depth.
    float folds(float a,float t)const{
        float x=t+.016f*side;
        float spiral=.103f*std::sin(a-.47f*side);
        float low=.027f*std::sin(2*a+1.15f)+.009f*std::sin(4*a+5*x);
        float f=0;
        auto draw=[&](float d,float w,float strength){
            f+=strength*(bell(d,w)-.86f*bell(d+w*1.02f,w*.64f)
                                   -.35f*bell(d-w*1.43f,w*.80f));
        };
        draw(x-.115f-low,.029f,3.65f+.94f*std::cos(a));
        draw(x-.185f+.57f*spiral+.31f*low,.032f,3.68f+.9f*std::sin(a));
        draw(x-.241f-.74f*spiral+.29f*low,.026f,3.29f*sq(.5f+.5f*std::sin(a)));
        draw(x-.272f-low-.51f*spiral,.043f,3.9f*sq(.5f+.5f*std::cos(a-.46f)));
        draw(x-.389f+1.34f*spiral-.41f*low,.036f,3.35f*sq(.5f-.5f*std::cos(a+1)));
        draw(x-.545f+.57f*spiral+.37f*low,.048f,4.3f*(.78f+.22f*std::sin(2*a)));
        draw(x-.658f-.96f*spiral-low,.039f,4.12f*(.6f+.4f*std::cos(a+.4f)));
        draw(x-.758f+.57f*spiral-low,.046f,5.24f*(.67f+.33f*std::cos(2*a+.4f)));
        draw(x-.858f-.36f*spiral+.92f*low,.033f,3.08f-.87f*std::sin(a));
        draw(x-.926f+.041f*std::sin(a+2),.04f,3.3f);
        float bias=std::sin(7*a+12*t+.68f*std::sin(3*a+t));
        float pinch=std::sin(10*a-9*t+.9f*side+1.5f*std::sin(2*a+t));
        float taper=band(t,tape(a,-1),tape(a,1),.056f);
        // Short gathers radiate from the lock and end in a pair of
        // diagonally loaded folds. The tape cinches the cloth down at
        // its hems, leaving the fabric just outside each hem free to puff.
        float z=length*t;
        float seam=length*(t-tape(a,0));
        float edge=length*tapeWidth();
        float pull=bell(z-37,22)*smoothstep(12,23,z);
        float pinchLine=13*a-.071f*z+.6f*std::sin(3*a+.058f*z);
        float lock=pull*(2.07f*std::sin(pinchLine)+1.12f*std::sin(8*a+.09f*z-.3f*side));
        // The left and right panels have opposite grain and pick up the
        // elbow load on different sides of the sewn longitudinal welt.
        float pullSide=a-1.99f+.33f*side;
        float crease=z-52-18*side*std::sin(pullSide)-4.7f*std::sin(a*3+.34f*side);
        float tension=std::exp(2.4f*(std::cos(pullSide)-1));
        float compression=tension*(3.28f*bell(crease-8.6f,8.5f)-4.43f*bell(crease,5.1f)
                          +2.13f*bell(crease+8.7f,6.6f));
        float buckle=std::abs(seam)-edge;
        float roll=1.75f*bell(buckle-9,8)-1.7f*bell(buckle-1,4.7f);
        return (f+.92f*bias+.81f*pinch+.43f*std::sin(17*a+t*43+.49f*pinch)
                +1.94f*std::sin(4*a+5*t-.6f*side))*(1-.265f*taper)
                *smoothstep(.026f,.081f,t)+lock+roll+compression;
    }
    V surf(float a,float t,float lift=0)const{
        float z=t*length;
        float r=45.2f+12.7f*smoothstep(8,48,z)+5.2f*smoothstep(26,83,z)
                      +10.4f*smoothstep(.21f,.82f,t)-4.6f*smoothstep(.90f,1,t);
        float dr=folds(a,t)+lift;
        float flatten=smoothstep(9,47,z);
        float rx=r-2.57f*flatten+dr,ry=r+1.78f*flatten+dr;
        return spine(t).point({rx*std::cos(a),ry*std::sin(a),0});
    }
    void sew(Pattern& m,const Cloth& c)const{
        m.tube(96,121,[&](float a,float t){
            float d=folds(a,t);
            return Vertex{surf(a,t),{},clamp01(.08f+d*.065f),
                          1-.27f*clamp01(-d*.22f)-.27f*bell(t,.078f)};
        },[&](float a,float t){
            if(t<.04f)return c.web;
            return std::cos(a)<-.56f?c.shell:c.canvas;
        },c.shell);
        // Flat-felled seams run along the arm on either side of the tape.
        for(float p:{.739f,2.16f,4.24f,5.43f}){
            auto bind=[&](float u,float bias,float z){
                float t=.045f+.93f*u;
                float a=p+bias+.028f*std::sin(6*t+.72f*p);
                float tuck=1.8f*band(t,tape(a,-1),tape(a,1),.006f);
                return surf(a,t,z-tuck);
            };
            m.cord([&](float u){return bind(u,0,.13f);},112,.99f,c.edge);
            m.cord([&](float u){return bind(u,.036f,.16f);},112,.56f,c.shell);
            m.stitch([&](float u,float z){
                return bind(u,.07f,z+.16f);
            },65,.326f,c.thread);
        }
        // A single pattern includes the double-thickness lap. Its grain
        // and both lines of sewing continue through the biased joint. The
        // raised fold uses extra circumferential samples at the turn only.
        auto lapCentre=[&](float v){
            return 2.093f+.167f*(1-side)+side*.022f*v+.005f*std::sin(v*4);
        };
        auto bias=[&](float u,float v){
            float d=u-pi,j=std::abs(d);
            float x=j<.54f?j*.295f:mix(.54f*.295f,pi,(j-.54f)/(pi-.54f));
            return lapCentre(v)+std::copysign(x,d);
        };
        auto thickness=[&](float a,float v){
            float offset=std::remainder(a-lapCentre(v),tau);
            float lap=band(offset,-.087f,.078f,.031f);
            float press=bell(offset-.121f,.026f)+bell(offset+.135f,.03f);
            float gather=.41f*std::sin(17*a+.8f*v+.38f*side)*bell(std::abs(v)-.72f,.23f);
            return 1.78f+.36f*bell(std::abs(v)-.945f,.068f)+gather+
                   1.15f*lap-.31f*press+.17f*std::sin(8*a-2*v+.67f*side);
        };
        auto tapeFace=[&](float a,float v,float relief=0){
            return surf(a,tape(a,v),thickness(a,v)+relief);
        };
        constexpr int steps=26,n=steps+5;
        m.tube(176,n,[&](float u,float t){
            int i=int(std::round(t*n));
            float v=std::clamp((i-1)*2.f/steps-1,-1.f,1.f);
            if(i==n-2)v=.71f;
            if(i==n-1)v=-.71f;
            float a=bias(u,v);
            bool outer=i>0&&i<=steps+1;
            float riser=std::abs(v)==1?-.59f:-5.95f;
            V p=outer?tapeFace(a,v,std::abs(v)==1?-.48f:0):surf(a,tape(a,v),riser);
            return Vertex{p,{},std::abs(v)>.9f?.6f:.13f,outer?.98f:.68f};
        },[&](float u,float t){
            int i=int(t*n);
            float d=std::abs(u-pi)*.295f;
            return i<2||i>steps-1||(d>.082f&&d<.105f)?c.hem:c.orange;
        },c.hem,true);
        for(float s:{-1.f,1.f}){
            m.cord([&](float u){
                float a=tau*u;
                return tapeFace(a,s*.98f,-.23f);
            },154,.55f,c.hem,6,true);
            m.stitch([&](float u,float z){
                float a=tau*u;
                return tapeFace(a,s*.845f,.02f+z);
            },110,.34f,c.thread);
        }
        for(float dir:{-1.f,1.f}){
            m.stitch([&](float u,float z){
                float v=1.66f*(u-.5f),a=lapCentre(v)+.061f*dir;
                return tapeFace(a,v,.05f+z);
            },11,.31f,c.thread);
        }
        // A sewn webbing loop and folded anti-snag keeper on the elbow side
        // of the band. The free end doubles back and fastens with a snap.
        auto tab=[&](float x,float y,float z){
            float a=1.376f+x*.21f-.03f*y;
            float t=.697f+.109f*y;
            return surf(a,t,z+.9f*bell(y+.64f,.24f));
        };
        m.patch(tab,12,24,2.53f,c.shell,c.edge,.092f);
        m.patch([&](float x,float y,float z){
            return tab(x*.916f,.57f*y-.34f,2.27f+z);
        },10,14,2.15f,c.guard,c.edge,.16f);
        for(float p:{-.72f,.72f}){
            m.stitch([&](float u,float z){return tab(p,u-.8f,4.58f+z);},10,.351f,c.thread);
        }
    }
};

T perch(float a,float r,float z=0){
    V radial={std::cos(a),std::sin(a),0};
    return face(radial*r+Z*z,radial,-Z);
}

void disconnect(Kit& k,const Cloth& c,float side){
    // Captured sleeve and glove ferrules with two flexible packing rings.
    k.lathe({},Z,{{37,-12.8f},{44.2f,-12.8f},{46,-12.4f},{47.5f,-11.2f},
        {48.3f,-9.4f},{48.3f,10},{47.8f,12},{46.1f,13.1f},{37,13.1f}},c.rubber,76);
    k.lathe({},Z,{{42,-11.7f},{47.6f,-11.7f},{49.5f,-11},{50.6f,-10.2f},
        {50.6f,-8.8f},{49.9f,-8.3f},{48.1f,-8.3f},{47.8f,8},{50.1f,8.3f},
        {51,9.4f},{51,11.3f},{50.4f,11.9f},{47.7f,12.7f},{42,12.7f}},c.race,76);
    k.ring({},Z,51.1f,47.6f,15.6f,c.shadow,80,.51f);
    k.ring({},Z,52.6f,49.6f,12.9f,c.blue,84,.76f);
    k.torus(Z*6.8f,Z,50.87f,.78f,c.chrome,84,8);
    k.torus(-Z*7.8f,Z,50.64f,.56f,c.chrome,84,8);
    for(float z:{-10.2f,10.9f}){
        k.ring(Z*z,Z,50.99f,48.1f,1.12f,c.chrome,80,.27f);
    }
    k.torus(Z*13.f,Z,45.7f,1.16f,c.web,80,8);
    k.torus(-Z*12.2f,Z,44.7f,1.15f,c.web,80,8);
    // Keeper recesses are interrupted by witness marks, pivot and socket.
    for(float a:{-.26f,-1.24f,-2.14f,3.04f,1.558f}){
        k.push(perch(a,52.26f));
        k.plate({0,0,.11f},{9.8f,5.95f,.94f},2.42f,c.shadow,.3f,4);
        k.plate({0,0,.48f},{8.7f,4.89f,.51f},2.32f,c.race,.17f,4);
        k.bolt({0,0,.79f},Z,1.91f,c.chrome,c.rubber);
        k.pop();
    }
    // Spring latch. The tab hooks under a separate keeper. Its long edges
    // wrap down around a cross-pin held between the two cheek plates.
    k.push(perch(.954f,51.45f));
    k.plate({0,0,-.57f},{31.4f,17.8f,3.72f},2.93f,c.shadow,.56f);
    k.plate({0,0,1.19f},{30.7f,16.74f,1.55f},2.65f,c.race,.42f);
    for(float y:{-6.72f,6.72f}){
        k.plate({-9.2f,y,3.4f},{9.8f,2.66f,4.4f},1.26f,c.chrome,.71f);
        k.plate({11.6f,y,3.32f},{6.7f,2.51f,3.23f},1.1f,c.race,.68f);
        k.bolt({-11.88f,y,5.53f},Z,1.08f,c.race,c.rubber);
    }
    k.rod({-7.93f,-8.55f,4.5f},{-7.93f,8.55f,4.5f},1.51f,c.chrome,14,.23f);
    k.rod({-7.93f,-5.25f,4.5f},{-7.93f,5.25f,4.5f},2.38f,c.shadow,20,.43f);
    k.rod({11,-7.37f,4.63f},{11,7.37f,4.63f},1.01f,c.chrome,14,.19f);
    k.push(tr(1.9f,0,5.13f)*ry(-.033f));
    k.plate({},{22.1f,9.45f,2.9f},1.83f,c.chrome,.75f);
    k.plate({.85f,0,1.17f},{17.52f,7.7f,1.41f},1.6f,c.blue,.46f);
    k.plate({10,0,-.86f},{3.9f,8.38f,3.7f},1.27f,c.shadow,.53f);
    k.push(tr(.9f,0,1.92f)*scale(side,1,.61f));
    // Low enamel beads follow the same pen paths as the panel lettering.
    Pattern legend;
    for(auto l:lettering("LOCK",3.45f,.18f,.136f)){
        V a{l.x0,l.y0,0},b{l.x1,l.y1,0};
        legend.cord([&](float t){return mix(a,b,t);},1,l.r,c.ink,8);
    }
    k.mesh(std::move(legend));
    k.pop();
    k.pop();
    k.pop();
    for(float a:{.447f,2.56f}){
        for(float sign:{-1.f,1.f}){
            k.push(perch(a,52.42f,sign*3.47f));
            k.box({0,0,.19f},{2.41f,4.64f,.39f},c.ink,.12f,1);
            k.pop();
        }
        k.push(perch(a,50.7f,10.45f));
        k.box({0,0,.15f},{2.26f,1.84f,.55f},c.ink,.16f,1);
        k.pop();
    }

    // Capped service socket and captive outer sleeve. A raised gasket and
    // toothed knurl leave the ring usable with the other hand pressurised.
    k.push(perch(2.014f,50.92f));
    k.plate({0,0,-.37f},{25.7f,21.9f,3.79f},4.82f,c.rubber,.68f);
    k.plate({0,0,1.64f},{24.85f,20.7f,2.21f},4.15f,c.race,.53f);
    k.screws({0,0,2.76f},19.52f,15.45f,1.38f,c.chrome,c.shadow);
    k.rod(Z*2.2f,Z*5.48f,8.69f,c.shadow,30,.58f);
    k.ring(Z*4.35f,Z,8.91f,7.55f,1.16f,c.brass,32,.27f);
    k.lathe({},Z,{{0,4.89f},{7.64f,4.89f},{8.1f,5.33f},{8.17f,7.91f},
            {7.48f,8.58f},{6.15f,8.58f},{5.72f,7.99f},{5.72f,7.16f},{0,7.16f}},c.chrome,40,false);
    for(int i=0;i<20;++i){
        k.push(rz(tau*i/20));
        k.box({8.12f,0,6.55f},{.68f,.87f,2.29f},c.race,.2f,1);
        k.pop();
    }
    k.rod(Z*7.13f,Z*7.76f,5.68f,c.rubber,28,.22f);
    k.plate(Z*8.28f,{9.31f,3.71f,1.94f},1.38f,c.shadow,.53f);
    k.plate(Z*9.25f,{6.52f,1.1f,.31f},.48f,c.brass,.13f);
    k.pop();
}

void pressStud(Kit& k,const Sleeve& sleeve,const Cloth& c){
    const float a=1.388f,t=.667f;
    V p=sleeve.surf(a,t,4.1f);
    V v=norm(sleeve.surf(a,t+.01f)-sleeve.surf(a,t-.01f));
    V u=norm(sleeve.surf(a+.035f,t)-sleeve.surf(a-.035f,t));
    k.push(face(p,cross(u,v),v));
    k.rod(-Z*1.97f,Z*.23f,5.61f,c.web,20,.62f);
    k.ring(Z*.24f,Z,4.61f,2.97f,1.26f,c.race,24,.47f);
    k.lathe({},Z,{{0,-.5f},{3.76f,-.5f},{3.76f,.71f},{3.44f,1.34f},
        {2.91f,1.62f},{1.68f,1.79f},{0,1.84f}},c.chrome,24,false);
    k.pop();
}

// Estimate rotation between two orthonormal frames over the shutter.
// Multiplication by side accounts for axial vectors under reflection.
V rotation(T from,T to) {
    return .5f*(cross(from.x,to.x-from.x)+cross(from.y,to.y-from.y)+cross(from.z,to.z-from.z));
}
T wristPose(const Hand& h,V root){
    V wrist=h.wrist();
    V forearm=unit(root-wrist,Z);
    return face(wrist,unit(mix(Z,forearm,.61f),Z),Y);
}
void assemble(Kit& k,Hand h,T frame,V root,SuitMotion motion) {
    Cloth c(k);
    T mm=frame*scale(.001f*h.side,.001f,.001f);
    T inv=inverse(mm);
    V elbow=inv.point(root);
    V dRoot=inv.vec(motion.rootVelocity-motion.velocity-cross(motion.angular,root-frame.p));
    T wrist=wristPose(h,elbow),nextWrist=wristPose(h,elbow+dRoot);
    k.push(mm,motion.velocity,motion.angular);

    Pattern palm;
    Palm{h,wrist}.sew(palm,c);
    k.mesh(std::move(palm));
    Hand next=h;
    next.curl=clamp01(h.curl+motion.curlDelta);
    next.thumb+=inv.vec(motion.thumbDelta);
    for(int f=0;f<5;++f){
        Finger part{h,f,wrist},after{next,f,nextWrist};
        Pattern digit;
        part.sew(digit,c);
        // Each digit is continuous. Follow its distal joint at shutter
        // time, preserving smooth silhouettes through all three bends.
        float t=f==4?.80f:.68f;
        T a=part.frame(t),b=after.frame(t);
        for(auto& v:digit.vertices)v.p-=a.p;
        k.push(tr(a.p),b.p-a.p,rotation(a,b)*h.side);
        k.mesh(std::move(digit));
        k.pop();
    }
    k.push(wrist,{},rotation(wrist,nextWrist)*h.side);
    disconnect(k,c,h.side);
    Sleeve sleeve(inverse(wrist).point(elbow),h.side);
    Pattern fabric;
    sleeve.sew(fabric,c);
    V arm=unit(elbow-wrist.p,Z);
    V dArm=cross(arm,unit(elbow+dRoot-wrist.p,Z)-arm);
    k.push({}, {},wrist.transpose(dArm-rotation(wrist,nextWrist))*h.side);
    k.mesh(std::move(fabric));
    pressStud(k,sleeve,c);
    k.pop();
    k.pop();
    k.pop();
}

T grasp(V centre,V thumbSide,V towardOperator){
    V y=unit(thumbSide,Y);
    V z=towardOperator-y*dot(towardOperator,y);
    z=unit(z,face({},y).x);
    return {cross(y,z),y,z,centre};
}
} // namespace

void suitGrip(Kit& k,bool right,V root,V centre,V axis,float radius,float curl,V wristDir,SuitMotion motion){
    Hand h{Pose::Grip,std::clamp(radius*1000,15.f,29.f),clamp01(curl),right?1.f:-1.f};
    assemble(k,h,grasp(centre,axis,wristDir),root,motion);
}

void suitTablet(Kit& k,bool right,V root,V edge,V front,V up,float thickness,V thumbContact,SuitMotion motion){
    T frame=grasp(edge,up,front);
    Hand h{Pose::Tablet,std::clamp(thickness*500,5.f,28.f),1,right?1.f:-1.f};
    h.thumb=frame.transpose(thumbContact-edge)*V{h.side*1000,1000,1000};
    assemble(k,h,frame,root,motion);
}

void suitReach(Kit& k,bool right,V root,V indexTip,V direction,V thumbSide,float curl,SuitMotion motion){
    T frame=face(indexTip,-unit(direction,-Z),thumbSide);
    Hand h{Pose::Reach,21,clamp01(curl),right?1.f:-1.f};
    V offset=frame.vec(h.digit(0,1)*V{h.side*.001f,.001f,.001f});
    frame.p-=offset;
    motion.velocity-=cross(motion.angular,offset);
    assemble(k,h,frame,root,motion);
}
} // namespace lantern
