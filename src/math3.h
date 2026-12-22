#pragma once
#include <cmath>
#include <cstdint>
#ifdef __CUDACC__
#define HD __host__ __device__ inline
#else
#define HD inline
#endif

namespace lantern {
constexpr float pi = 3.14159265358979323846f;
constexpr float tau = 2.0f*pi;
HD constexpr float rad(float x) {return x*(pi/180);}
struct V {
    float x,y,z;
    HD constexpr V(): x(0),y(0),z(0){}
    HD constexpr V(float v): x(v),y(v),z(v){}
    HD constexpr V(float X,float Y,float Z): x(X),y(Y),z(Z){}
    HD float &operator[](int i){return i==0?x:(i==1?y:z);}
    HD float operator[](int i) const{return i==0?x:(i==1?y:z);}
    HD constexpr V operator-() const{return {-x,-y,-z};}
    HD V& operator+=(V b){x+=b.x;y+=b.y;z+=b.z;return *this;}
    HD V& operator-=(V b){x-=b.x;y-=b.y;z-=b.z;return *this;}
    HD V& operator*=(V b){x*=b.x;y*=b.y;z*=b.z;return *this;}
    HD V& operator/=(V b){x/=b.x;y/=b.y;z/=b.z;return *this;}
};
HD constexpr V operator+(V a,V b) {return {a.x+b.x,a.y+b.y,a.z+b.z};}
HD constexpr V operator-(V a,V b) {return {a.x-b.x,a.y-b.y,a.z-b.z};}
HD constexpr V operator*(V a,V b) {return {a.x*b.x,a.y*b.y,a.z*b.z};}
HD constexpr V operator*(V a,float b){return {a.x*b,a.y*b,a.z*b};}
HD constexpr V operator*(float b,V a){return a*b;}
HD constexpr V operator/(V a,V b) {return {a.x/b.x,a.y/b.y,a.z/b.z};}
HD constexpr V operator/(V a,float x) {return a*(1.f/x);}
HD constexpr float dot(V a,V b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
HD constexpr V cross(V a,V b) {return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
HD constexpr float len2(V v){return dot(v,v);}
HD float len(V v){return sqrtf(len2(v));}
HD V norm(V v){float q=len2(v);return q>1.e-28f?v/sqrtf(q):V{};}
HD V vmin(V a,V b){return {fminf(a.x,b.x),fminf(a.y,b.y),fminf(a.z,b.z)};}
HD V vmax(V a,V b){return {fmaxf(a.x,b.x),fmaxf(a.y,b.y),fmaxf(a.z,b.z)};}
HD float maxc(V v){return fmaxf(v.x,fmaxf(v.y,v.z));}
HD float minc(V v){return fminf(v.x,fminf(v.y,v.z));}
HD V vabs(V v){return {fabsf(v.x),fabsf(v.y),fabsf(v.z)};}
HD float clamp01(float a){return fminf(1,fmaxf(0,a));}
HD V clamp01(V a){return vmin(1,vmax(0,a));}
HD constexpr V mix(V a,V b,float t){return a+(b-a)*t;}
HD constexpr float mix(float a,float b,float t){return a+(b-a)*t;}
HD float smoothstep(float a,float b,float x){float u=clamp01((x-a)/(b-a));return u*u*(3-2*u);}
HD float luma(V a){return dot(a,{.2126f,.7152f,.0722f});}

// Column-major affine basis. All angles in radians. Transform A*B applies B first.
struct T {
    V x={1,0,0},y={0,1,0},z={0,0,1},p={};
    HD V vec(V a) const {return x*a.x+y*a.y+z*a.z;}
    HD V point(V a) const {return p+vec(a);}
    HD V transpose(V a) const {return {dot(a,x),dot(a,y),dot(a,z)};}
};
HD T operator*(const T& a,const T& b){return {a.vec(b.x),a.vec(b.y),a.vec(b.z),a.point(b.p)};}
HD V operator*(const T& a,V b){return a.point(b);}
HD T tr(V p){T r;r.p=p;return r;}
HD T tr(float x,float y,float z){return tr(V{x,y,z});}
HD T scale(V v){return {{v.x,0,0},{0,v.y,0},{0,0,v.z},{}};}
HD T scale(float x,float y,float z){return scale(V{x,y,z});}
HD T rx(float a){float s=sinf(a),c=cosf(a);return {{1,0,0},{0,c,s},{0,-s,c},{}};}
HD T ry(float a){float s=sinf(a),c=cosf(a);return {{c,0,-s},{0,1,0},{s,0,c},{}};}
HD T rz(float a){float s=sinf(a),c=cosf(a);return {{c,s,0},{-s,c,0},{0,0,1},{}};}
HD T axisAngle(V axis,float a){
    V u=norm(axis); float s=sinf(a),c=cosf(a);
    V x={1,0,0},y={0,1,0},z={0,0,1};
    return {c*x+(1-c)*u.x*u+s*cross(u,x),c*y+(1-c)*u.y*u+s*cross(u,y),c*z+(1-c)*u.z*u+s*cross(u,z),{}};
}
HD T alignZ(V dir,V up={0,1,0}){
    V z=norm(dir); if(fabsf(dot(z,up))>.9999f)up=fabsf(z.z)<.98f?V{0,0,1}:V{1,0,0};
    V x=norm(cross(up,z));return {x,cross(z,x),z,{}};
}
HD T inverse(const T&a) {
    V u=cross(a.y,a.z),v=cross(a.z,a.x),w=cross(a.x,a.y);
    float d=1.f/dot(a.x,u);
    T r={V{u.x,v.x,w.x}*d,V{u.y,v.y,w.y}*d,V{u.z,v.z,w.z}*d,{}};
    r.p=-r.vec(a.p);return r;
}
} // namespace lantern
