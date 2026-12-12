// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <vector>
#include <cstdio>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Failed at %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main() {
    for (int w : {240,320}) {
        int h=w*135/240;
        demo::Scene p,q;
        CHECK(!p.begin(0,0));
        CHECK(p.begin(w,h) && q.begin(w,h));
        p.tilt(.6f,-.2f); q.tilt(.6f,-.2f);
        p.action(); q.action();
        for (int t=0;t<500;t+=50) p.update(50);
        for (int t=0;t<500;t+=25) q.update(25);
        CHECK(p.hits()>0 && p.hits()==q.hits());
        std::vector<uint16_t> a(w*h),b(w*h),guard(w*h+2,1234);
        p.composeRows(0,h,a.data());
        q.composeRows(0,h,b.data());
        CHECK(a==b);
        for (int y=0;y<h;y+=7)
            p.composeRows(y,h-y<7?h-y:7,guard.data()+1+y*w,true);
        CHECK(guard.front()==1234 && guard.back()==1234);
        for (int i=0;i<w*h;i++) CHECK(guard[i+1]==uint16_t((a[i]<<8)|(a[i]>>8)));
        for (int i=1;i<=3;i++) {
            p.nextTheme(); p.update(0);
            p.composeRows(0,h,b.data());
            CHECK((a==b)==(i==3));
        }
        p.togglePause(); p.action(); p.update(500);
        p.composeRows(0,h,b.data());
        CHECK(a==b);
        p.togglePause(); p.update(350);
        p.composeRows(0,h,b.data());
        CHECK(a!=b);
        q.update(350); q.action(); q.update(250); p.update(250);
        p.composeRows(0,h,a.data()); q.composeRows(0,h,b.data());
        CHECK(a!=b);
        for (int j=0;j<20;j++) {
            p.tilt(j%2?-1.f:1.f,j%3?1.f:-1.f);
            p.action(); p.update(250);
        }
    }
}
