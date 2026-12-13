// Scalar layout and pavers of the Qanat park brick entrance (ParkApron.metal.h),
// checked on the 2 cm lattice and against the built Street 201 kerbs.
#include "Map.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>

using namespace pearl;
using std::abs, std::max, std::min, std::floor, std::sin, std::cos;
using uint=unsigned int;
static float smoothstep(float lo,float hi,float x) {
    float t=std::clamp((x-lo)/(hi-lo),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
#ifndef PEARL_PARK_APRON
constexpr bool expected=true;
#else
constexpr bool expected=PEARL_PARK_APRON!=0;
#endif
#include "VergeWater.metal.h"
#include "ParkApron.metal.h"
namespace pa=parkApron;

[[maybe_unused]] static float luma(const pa::Paver& p) { return .2126f*p.r+.7152f*p.g+.0722f*p.b; }

#if PEARL_PARK_APRON
static void checkLayout() {
    // Street 201 lane, edge dashes, gutter and kerb line stay asphalt.
    for (float u : {0.f,1.5f,2.62f,2.7f,2.9f,3.1f,3.3f,3.45f})
        for (float s=-12.f;s<=12.f;s+=.05f) assert(pa::layout(u,s,.01f).brick==0.f && pa::layout(u,s,.01f).course==0.f);
    auto g=pa::layout(6.f,-.5f,.002f);
    assert(g.brick>.999f && g.course==0.f);
    g=pa::layout(3.74f,-.3f,.002f);
    assert(g.course>.999f && g.brick==0.f);
    g=pa::layout(11.02f,-1.f,.002f);
    assert(g.course>.999f && g.brick==0.f);
    assert(pa::layout(11.6f,-1.f,.002f).course==0.f && pa::layout(6.f,4.f,.002f).brick==0.f);
    double brick=0,course=0;
    for (int j=-750;j<=750;++j) for (int i=-750;i<=750;++i) {
        float x=-376.f+.02f*i,z=-771.f+.02f*j;
        auto q=vergeWater::station(x,z);
        auto l=pa::layout(q.u,q.s,.01f);
        float c=l.brick+l.course;
        assert(l.brick>=0.f && l.course>=0.f && c<=1.0001f);
        if (c>0.f) assert(pa::box(x,z) && q.u>3.5f && q.u<11.3f && abs(q.s+.089f*q.u)<=3.35f);
        brick+=l.brick*.0004; course+=l.course*.0004;
    }
    std::printf("Mouth, %.2f m2 brick and %.2f m2 edge course inside the kerb feet\n",brick,course);
    assert(brick>30. && brick<45. && course>1.8 && course<3.4);
    // Filtered transition: no step larger than a pixel's share.
    float prev=0;
    for (int k=0;k<=8400;++k) {
        float u=3.3f+.001f*k, c=pa::layout(u,-.4f,.012f).brick+pa::layout(u,-.4f,.012f).course;
        assert(abs(c-prev)<.1f); prev=c;
    }
}

static void checkPavers() {
    // Running bond: joints across s at 0.2 m, offset by half a brick each row.
    float r0=pa::kBrick0+.05f, r1=pa::kBrick0+.15f;
    assert(pa::paver(r0,0.f,.001f,.001f,.5f,.5f).joint>.9f);
    assert(pa::paver(r1,0.f,.001f,.001f,.5f,.5f).joint<.05f);
    assert(pa::paver(r1,.1f,.001f,.001f,.5f,.5f).joint>.9f);
    assert(pa::paver(pa::kBrick0+.1f,.05f,.001f,.001f,.5f,.5f).joint>.9f);
    // Close up: varied rose, terracotta, grey and pale bricks with dark joints.
    int family[4]={},n=0;
    double lo=1,hi=0,sum=0,sum2=0;
    for (int r=0;r<60;++r) for (int c=-14;c<14;++c) {
        float u=pa::kBrick0+(r+.5f)*pa::kShort, s=(c+.5f-.5f*r)*pa::kLong;
        auto p=pa::paver(u,s,.002f,.002f,.5f,.5f);
        assert(p.joint<.01f && p.r>p.b && p.r<.5f && p.b>.08f);
        float warm=p.r/p.b;
        ++family[warm<1.4f ? 0 : warm>1.95f ? 1 : p.g/p.r>.71f ? 3 : 2];
        float y=luma(p); lo=min(lo,(double)y); hi=max(hi,(double)y); sum+=y; sum2+=y*y; ++n;
    }
    double mean=sum/n, sd=std::sqrt(sum2/n-mean*mean);
    std::printf("Close bricks, grey %d terracotta %d rose %d pale %d, luma %.3f..%.3f sd %.3f\n",
                family[0],family[1],family[2],family[3],lo,hi,sd);
    for (int f : family) assert(f>n/14);
    assert(sd>.012 && hi-lo>.06);
    assert(luma(pa::paver(r0,0.f,.001f,.001f,.5f,.5f))<.6f*luma(pa::paver(r1,0.f,.001f,.001f,.5f,.5f)));
    // Far and grazing: one flat mean, no moire, the same average colour.
    double cr=0,cg=0,cb=0,fr=0,fg=0,fb=0,jsharp=0,jsoft=0,flo=1,fhi=0;
    int m=0;
    for (int j=0;j<700;++j) for (int i=0;i<300;++i) {
        float u=pa::kBrick0+.01f*j+.0013f*i, s=-2.f+.0137f*i;
        auto a=pa::paver(u,s,.001f,.001f,.5f,.5f), b=pa::paver(u,s,.6f,.15f,.5f,.5f);
        cr+=a.r; cg+=a.g; cb+=a.b; fr+=b.r; fg+=b.g; fb+=b.b; jsharp+=a.joint; jsoft+=b.joint;
        flo=min(flo,(double)luma(b)); fhi=max(fhi,(double)luma(b)); ++m;
        for (float w : {.02f,.05f,.1f,.3f}) {
            auto x=pa::paver(u,s,w*2.f,w,.5f,.5f);
            assert(x.r>=0.f && x.r<=1.f && x.joint>=0.f && x.joint<=1.f && abs(x.tu)<=.3f && abs(x.ts)<=.3f);
        }
    }
    cr/=m; cg/=m; cb/=m; fr/=m; fg/=m; fb/=m; jsharp/=m; jsoft/=m;
    std::printf("Mean close (%.3f %.3f %.3f) far (%.3f %.3f %.3f), joints %.3f/%.3f, far luma range %.4f\n",
                cr,cg,cb,fr,fg,fb,jsharp,jsoft,fhi-flo);
    assert(abs(cr-fr)<.1*fr && abs(cg-fg)<.1*fg && abs(cb-fb)<.1*fb);
    assert(abs(jsharp-jsoft)<.3*jsoft && fhi-flo<.004);
    assert(pa::paver(r0,0.f,.6f,.6f,.5f,.5f).tu==0.f);
    // Dust and speck channels move the value without leaving the palette.
    auto d0=pa::paver(6.05f,.1f,.002f,.002f,0.f,0.f), d1=pa::paver(6.05f,.1f,.002f,.002f,1.f,1.f);
    assert(luma(d1)>luma(d0)*1.1f && d1.r<.55f);
}

static void checkKerbs() {
    const auto map=loadMap("assets/pearl.map");
    Scene roads;
    buildRoads(roads,map);
    int asphalt=0,feet=0,marks=0;
    float worst=0;
    for (const auto& o:roads.objects) {
        if (o.nearD || o.yaw) continue;
        for (const auto& v:roads.meshes[o.mesh].v) {
            Vec3 p=v.p+o.p;
            if (!pa::box(p.x,p.z)) continue;
            auto q=vergeWater::station(p.x,p.z);
            auto l=pa::layout(q.u,q.s,.01f);
            bool inside=q.u>pa::kCourse0 && q.u<pa::kCourse1 && abs(q.s+.089f*q.u)<3.35f;
            if (v.mat==Asphalt && pa::eligible(v.mat,p.y,v.n.y,false) && l.brick>0.f) ++asphalt;
            if ((v.mat==Paint || v.mat==RoadMark) && l.brick+l.course>0.f) ++marks;
            if (inside && v.mat==Stone && abs(p.y)<.0001f && abs(v.n.y)<.1f) {
                worst=max(worst,abs(vergeWater::kerb(q.u,q.s))); ++feet;
            }
        }
    }
    std::printf("Mouth, %d level asphalt vertices under brick, %d kerb feet (%.3f m worst), %d marks\n",
                asphalt,feet,worst,marks);
    assert(asphalt>0 && feet>=4 && worst<.06f && marks==0);
}

static void timing() {
    auto t0=std::chrono::steady_clock::now();
    float acc=0;
    for (int k=0;k<2000000;++k) {
        auto l=pa::look(3.4f+k*4e-6f,-3.f+(k%997)*.006f,.004f,.004f,.5f,.5f);
        acc+=l.p.r*l.cover;
    }
    double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t0).count()/2e6;
    std::printf("look() %.1f ns per in-mouth sample on this host (checksum %.1f)\n",ns,acc);
}
#endif

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    for (uint m=0;m<=Count;++m) {
        assert(!pa::eligible(m,0.f,1.f,true));
        assert(pa::eligible(m,0.f,1.f,false)==(expected && m==Asphalt));
        assert(!pa::eligible(m,.005f,1.f,false) && !pa::eligible(m,0.f,.95f,false));
    }
    assert(!pa::box(-384.f,-771.f) && pa::box(-376.f,-771.f));
#if PEARL_PARK_APRON
    checkLayout();
    checkPavers();
    checkKerbs();
    timing();
#else
    std::puts("Park apron disabled");
#endif
}
