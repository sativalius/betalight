#pragma once
#include "protocol.hpp"
#include <array>
namespace ui {
struct Vec {
    float x,y,z;
    Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(float f)const{return {x*f,y*f,z*f};}
};
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
struct AttitudeView {
    float roll=0,pitch=0,yaw=0,zero=0;
    bool valid=false;
    void read(const bf::Bytes& data) {
        bf::check(data.size()==6,"Invalid attitude data");
        roll=bf::s16(data,0)/10.f;
        pitch=bf::s16(data,2)/10.f;
        yaw=bf::s16(data,4);
        valid=true;
    }
    Vec axes[3]{};
    // Betaflight North-West-Up rotation. Yaw is reported clockwise.
    void orient() {
        constexpr float deg=0.01745329252f;
        float a=roll*deg,b=pitch*deg,c=(zero-yaw)*deg;
        float sa=sinf(a),ca=cosf(a),sb=sinf(b),cb=cosf(b),sc=sinf(c),cc=cosf(c);
        axes[0]={cc*cb,sc*cb,-sb};
        axes[1]={cc*sb*sa-sc*ca,sc*sb*sa+cc*ca,cb*sa};
        axes[2]=cross(axes[0],axes[1]);
    }
    Vec transform(Vec v)const{return axes[0]*v.x+axes[1]*v.y+axes[2]*v.z;}
};
struct Quad:AttitudeView {
    static constexpr int w=160,h=116,W=2*w,H=2*h;
    alignas(8) std::array<uint16_t,w*h> rgb{};
    std::array<float,W*H> depths;
    std::array<unsigned,W*H> pixels;
    Vec project(Vec p)const {
        auto q=transform(p);
        return {W*.5f-68*q.y,H*.5f-68*(.6f*q.x+.8f*q.z),.6f*q.z-.8f*q.x};
    }
    static unsigned shade(unsigned color,float f) {
        auto mix=[&](int n){return unsigned(std::min(255.f,((color>>n)&255)*f))<<n;};
        return mix(16)|mix(8)|mix(0);
    }
    void tri(Vec a,Vec b,Vec c,unsigned color) {
        Vec n=transform(cross(b-a,c-a));
        float length=std::sqrt(dot(n,n));
        if(length<.00001f) return;
        float light=std::abs(dot(n,{-.37f,.26f,.89f}))/length;
        color=shade(color,.46f+.66f*light);
        a=project(a);b=project(b);c=project(c);
        int x0=std::max(0,int(std::min({a.x,b.x,c.x}))),x1=std::min(W-1,int(std::max({a.x,b.x,c.x})));
        int y0=std::max(0,int(std::min({a.y,b.y,c.y}))),y1=std::min(H-1,int(std::max({a.y,b.y,c.y})));
        b=b-a;c=c-a;
        float det=b.x*c.y-b.y*c.x;
        if(std::abs(det)<.001f)return;
        for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++) {
            float u=((x-a.x)*c.y-(y-a.y)*c.x)/det,v=((y-a.y)*b.x-(x-a.x)*b.y)/det;
            if(u<0 || v<0 || u+v>1)continue;
            float depth=a.z+b.z*u+c.z*v;
            int k=y*W+x;
            if(depth>depths[k]) {depths[k]=depth;pixels[k]=color;}
        }
    }
    void face(Vec a,Vec b,Vec c,Vec d,unsigned color) {
        tri(a,b,c,color);tri(a,c,d,color);
    }
    void beam(Vec a,Vec b,float half,float thick,unsigned color) {
        auto t=b-a;
        Vec side=Vec{-t.y,t.x,0}*(half/std::sqrt(t.x*t.x+t.y*t.y));
        Vec v[4]={a+side,b+side,b-side,a-side},z{0,0,thick};
        face(v[0],v[1],v[2],v[3],color);
        face(v[0]+z,v[1]+z,v[2]+z,v[3]+z,color);
        for(int i=0;i<4;i++){int j=(i+1)%4;face(v[i],v[j],v[j]+z,v[i]+z,color);}
    }
    void ring(Vec center,float inner,float outer,float height,unsigned color) {
        Vec u{1,0,0},z{0,0,height};
        for(int i=1;i<=28;i++) {
            float rad=i*6.2831853f/28;
            Vec v{cosf(rad),sinf(rad),0};
            auto a=center+u*inner,b=center+v*inner,c=center+v*outer,d=center+u*outer;
            face(a,b,c,d,color);face(a+z,b+z,c+z,d+z,color);
            face(c,d,d+z,c+z,color);
            if(inner>0) face(a,b,b+z,a+z,color);
            u=v;
        }
    }
    void render() {
        orient();
        depths.fill(-10);
        for(int y=0;y<H;y++) for(int x=0;x<W;x++)
            pixels[y*W+x]=(y==H/2 || x==W/2)?0x454749:
                ((x-W/2)%36==0 || (y-H/2)%24==0)?0x292a2c:0x1d1e20;
        for(float x:{-.77f,.77f}) for(float y:{-.84f,.84f}) {
            unsigned paint=x>0?0xffbe00:0xd9e1ef;
            beam({0,0,-.10f},{x,y,-.1f},.12f,.14f,0x89919c);
            beam({0,0,.041f},{x,y,.041f},.05f,.015f,0x31343b);
            ring({x,y,0},.42f,.495f,.13f,paint);
            ring({x,y,.02f},0,.18f,.18f,0x535d6a);
            ring({x,y,.20f},.08f,.165f,.04f,paint);
            ring({x,y,.21f},0,.057f,.105f,0xe3e9ee);
            if(x<0) beam({x-.48f,y,-.015f},{x-.36f,y,-.015f},.13f,.19f,0xff4639);
        }
        beam({-.65f,0,-.16f},{.65f,0,-.16f},.29f,.30f,0x656d76);
        beam({-.47f,0,.14f},{.48f,0,.14f},.24f,.20f,0x303947);
        for(float y:{-.22f,.22f}) beam({-.45f,y,.34f},{.48f,y,.34f},.023f,.02f,0xf6f7fa);
        beam({.45f,0,.15f},{.67f,0,.15f},.21f,.19f,0xffbb00);
        beam({-.65f,0,.14f},{-.54f,0,.14f},.22f,.09f,0xff4130);
        tri({.41f,0,.36f},{.05f,-.2f,.36f},{.05f,.2f,.36f},0xffbd00);
        beam({-.31f,0,.345f},{.06f,0,.345f},.075f,.015f,0xffbd00);
        for(int i=0;i<w*h;i++) {
            int k=(i/w)*W*2+(i%w)*2;
            auto avg=[&](int shift) {
                unsigned n=0;
                for(int p:{k,k+1,k+W,k+W+1}) n+=(pixels[p]>>shift)&255;
                return n/4;
            };
            rgb[i]=((avg(16)>>3)<<11)|((avg(8)>>2)<<5)|(avg(0)>>3);
        }
    }
};
} // namespace ui
