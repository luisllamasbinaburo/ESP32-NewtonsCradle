// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <new>
#include <math.h>
#include <algorithm>
#include <string.h>

namespace demo {
static float clamp(float x,float a,float b) { return std::max(a,std::min(b,x)); }
static int sat(int n) { return n<0?0:n>255?255:n; }
static uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}
static uint16_t metal(int l,int theme) {
    if (l>=247) return rgb(255,255,255);
    if (theme==1) return rgb(l*5/4,l,l/2);
    if (theme==2) return rgb(l/2,l,l*5/4);
    return rgb(l*9/10,l,l+14);
}
bool Scene::begin(int w,int h) {
    if (w<W*2/3 || w>2*W || h<H*2/3 || h>2*H) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; carry_=tick_=0; gx_=gy_=0; paused_=false; theme_=0;
    hits_=0; count_=1; release();
    draw();
    return true;
}
void Scene::tilt(float x,float y) {
    gx_=clamp(x*config::TiltGain,-1,1);
    gy_=clamp(y*config::TiltGain,-1,1);
}
void Scene::action() {
    if (paused_) return;
    count_=count_%2+1;
    release();
}
void Scene::update(uint32_t dt) {
    if (!paused_) {
        carry_+=std::min(dt,uint32_t(500));
        while (carry_>=25) { carry_-=25; tick_=(tick_+1)%120000; step(); }
    }
    draw();
}
void Scene::release() {
    for (int i=0;i<5;i++) { angle_[i]=i<count_?-.88f:0.f; speed_[i]=0; }
}
void Scene::step() {
    // Five independent pendulums. At contact, resolve relative speed along
    // the line between centres, projected onto each pendulum tangent.
    constexpr float dt=.0025f;
    for (int sub=0;sub<10;sub++) {
        float s[5],c[5];
        for (int i=0;i<5;i++) {
            float a=angle_[i];
            speed_[i]+=dt*(-24.f*sinf(a-gx_*.12f)-.025f*speed_[i]);
            angle_[i]+=dt*speed_[i];
            s[i]=sinf(angle_[i]); c[i]=cosf(angle_[i]);
        }
        for (int pass=0;pass<2;pass++) for (int k=0;k<4;k++) {
            int i=pass?3-k:k,j=i+1;
            float dx=26+72*(s[j]-s[i]),dy=72*(c[j]-c[i]);
            float d=sqrtf(dx*dx+dy*dy);
            if (d>=26 || d<.01f) continue;
            float u=(dx*c[i]-dy*s[i])/d,v=(dx*c[j]-dy*s[j])/d;
            float closing=u*speed_[i]-v*speed_[j];
            if (closing<=0) continue;
            if (closing>.9f) ++hits_;
            float impulse=1.998f*closing/(u*u+v*v+.0001f);
            speed_[i]-=impulse*u;
            speed_[j]+=impulse*v;
        }
    }
}
void Scene::line(int x,int y,int u,int v,uint16_t c) {
    int length=std::max(1,std::max(abs(x-u),abs(y-v)));
    for (int k=0;k<=length;k++) {
        int i=x+(u-x)*k/length,j=y+(v-y)*k/length;
        if (unsigned(i)<W && unsigned(j)<H) pixels_[j*W+i]=c;
    }
}
void Scene::draw() {
    for (int y=0;y<H;y++) for (int x=0;x<W;x++) {
        int v=std::max(0,55-abs(x-120)/4-abs(y-79)/2);
        pixels_[y*W+x]=rgb(v/3+5,v/2+9,v+18);
    }
    for (int j=0;j<17;j++) {
        int edge=24-std::min(j,9);
        int l=j<9?60+j*3:j==9?174:47-j;
        line(edge,114+j,239-edge,114+j,rgb(l,l*2/3,l/3));
    }
    for (int x:{30,209}) for (int i=-3;i<=3;i++)
        line(x+i,10,x+i,117,metal(100+104*(i==-1)-abs(i)*24,theme_));
    for (int j=0;j<8;j++) line(28,7+j,211,7+j,metal(45+std::max(0,205-abs(j-2)*72),theme_));
    for (int i=0;i<5;i++) {
        int pivot=68+i*26,x=pivot+int(roundf(72*sinf(angle_[i]))),y=18+int(roundf(72*cosf(angle_[i])));
        for (int k=-3;k<=3;k++) line(pivot+k,13,pivot+k,18,metal(160-abs(k)*31,theme_));
        line(pivot-2,18,x-1,y,rgb(110,131,153));
        line(pivot+2,18,x+1,y,rgb(196,216,237));
        for (int j=-1;j<=1;j++) line(x-11+abs(j)*4,118+j,x+11-abs(j)*4,118+j,rgb(40,25,22));
        for (int a=-13;a<=13;a++) for (int b=-13;b<=13;b++) {
            int r=a*a+b*b;
            if (r>169 || unsigned(x+a)>=W || unsigned(y+b)>=H) continue;
            float z=sqrtf(169.f-r);
            int l=105-int(b*z*1.25f)-a*4;
            if (b>=0) l=34+int(b*z*1.35f);
            if (b==0 || b==1) l=14;
            if (r>137) l=210-(r-137)*4;
            if ((a+5)*(a+5)+(b+6)*(b+6)<12 || (a==9 && b<3 && b>-7)) l=255;
            pixels_[(y+b)*W+x+a]=metal(l,theme_);
        }
    }
}
void Scene::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}
}
