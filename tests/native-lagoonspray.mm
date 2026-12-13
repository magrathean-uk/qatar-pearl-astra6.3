// GPU probes through Pearl.metal's real lagoonSpray::apply plus the CPU gates
// on the real map's terrain. One compute dispatch, no app launch.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "LagoonSpray.hpp"
#include "RenderTypes.h"
#include "World.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace pearl;
using namespace pearl::render;
namespace ls=pearl::lagoonSpray;
static int failures=0;
static void check(bool ok,const char* why) {
    if (!ok) { std::fprintf(stderr,"Lagoon spray failed: %s\n",why); ++failures; }
}
static float luma(Vec3 c) { return .2126f*c.x+.7152f*c.y+.0722f*c.z; }

struct Probe { Vec3 scene; float raw; float material; Vec3 eye, target; float time; uint32_t pad0; };

int main(int argc,char** argv) {
  @autoreleasepool {
    if (argc!=3) { std::fprintf(stderr,"usage: probe probe.metallib pearl.map\n"); return 2; }
    // Real scene registration.
    Scene real; buildTerrain(real,loadMap(argv[2]));
    check(ls::registered(real),"real terrain lagoon not registered");
    Scene moved=real; for (auto& o:moved.objects) o.p.x+=9.f;
    check(!ls::registered(moved),"displaced scene registered");
    Scene low=real; for (auto& o:low.objects) o.p.y-=1.18f;
    check(!ls::registered(low),"sea-level water registered");
    check(!ls::registered(Scene{}),"empty scene registered");

    std::vector<Probe> probes;
    const Vec3 green{.035f,.07f,.045f}, red{.5f,.2f,.2f}, sky{.6f,.75f,.95f};
    const uint32_t on=ls::flag, night=1u<<10;
    auto site=[](int i,float h,float dx=0,float dz=0){ return Vec3{ls::sites[i][0]+dx,ls::level+h,ls::sites[i][1]+dz}; };
    auto eyeFor=[](Vec3 t,float back){ return Vec3{t.x-.70f*back,1.6f,t.z+.71f*back}; };
    auto add=[&](Vec3 bg,float depth,Vec3 eye,Vec3 target,float time=10.f,uint32_t pad0=ls::flag,uint32_t mat=Concrete) {
        probes.push_back({bg,depth>0 ? .045f/depth : 0.f,float(mat),eye,target,time,pad0});
        return probes.size()-1;
    };
    struct Site { size_t base, mid, crown, red, sky, occluded, cockpit, high, off, night, faded; };
    std::vector<Site> s3;
    for (int i=0;i<3;++i) {
        Vec3 b=site(i,1.f), m=site(i,4.f), c=site(i,ls::crests[i]-1.f,.9f,.3f), e=eyeFor(b,60);
        Site s;
        s.base=add(green,200,e,b); s.mid=add(green,200,e,m); s.crown=add(green,200,eyeFor(c,60),c);
        s.red=add(red,200,e,b); s.sky=add(sky,0,e,m);
        s.occluded=add(green,10,e,b); s.cockpit=add(green,.6f,e,b);
        s.high=add(sky,0,e,site(i,30.f)); s.off=add(green,200,e,b,10.f,0);
        s.night=add(green,200,e,b,10.f,on|night);
        s.faded=add(green,600,eyeFor(b,285),b);
        s3.push_back(s);
    }
    size_t beyond=add(green,900,eyeFor(site(1,2.f),420),site(1,2.f));
    size_t nanEye=add(green,200,Vec3{NAN,1.6f,0},site(1,2.f));
    // 60 Hz sweep through a crown: smooth but moving.
    size_t sweep=probes.size();
    Vec3 crown=site(1,ls::crests[1]-1.2f,.8f,0);
    for (int f=0;f<=120;++f) add(green,200,eyeFor(crown,50),crown,20.f+f/60.f);
    // Horizontal scan at mid-height through the middle plume: gaps and edges.
    size_t scan=probes.size();
    for (int k=0;k<=32;++k) { Vec3 t=site(1,4.8f,-6.f+12.f*k/32.f,-6.f+12.f*k/32.f); add(green,200,eyeFor(t,55),t); }
    // Foot: foam and rings only on lagoon water.
    Vec3 foot=site(0,0,1.3f,.4f), ring=site(0,0,5.2f,0);
    Vec3 footEye=foot+Vec3{-18.f,1.92f,18.f}, ringEye=ring+Vec3{-18.f,1.92f,18.f};
    auto depthTo=[](Vec3 e,Vec3 t){ return length(t-e); };
    size_t wet=add(green,depthTo(footEye,foot),footEye,foot,10.f,on,Water);
    size_t dry=add(green,depthTo(footEye,foot),footEye,foot,10.f,on,Grass);
    size_t ringA=add(green,depthTo(ringEye,ring),ringEye,ring,10.f,on,Water);
    size_t ringB=add(green,depthTo(ringEye,ring),ringEye,ring,10.4f,on,Water);

    // Observe just one aerator in parallel cross sections. Looking along the
    // lagoon can hide a missing jet behind a second plume.
    const size_t original=probes.size();
    auto front=[&](float h,float x,float time=2.1f,float depth=100.f) {
        Vec3 t=site(1,h,x);
        return add(green,depth,t+Vec3{0,0,36},t,time);
    };
    constexpr int radius=80, count=2*radius+1;
    constexpr float spacing=.025f;
    size_t profile=probes.size();
    for (float h:{.32f,2.6f,5.7f})
        for (int x=-radius;x<=radius;++x) front(h,x*spacing);
    size_t justAhead=front(2.6f,0,2.1f,35.f);
    size_t noon=front(1.f,0), towards=front(1.f,0), away=front(1.f,0);
    size_t above=add(green,95,site(1,70),site(1,0));
    size_t outside=front(4.f,6.5f);
    size_t shore=add(green,depthTo(footEye,foot),footEye-Vec3{0,1.18f,0},
                     foot-Vec3{0,1.18f,0},10.f,on,Water);
    size_t fixed=front(3.f,.2f), shifted=front(3.f,.2f);
    size_t fading=probes.size();
    Vec3 centreJet=site(1,1.f);
    for (float distance:{220.f,260.f,290.f,300.f})
        add(green,350.f,centreJet+Vec3{0,0,distance},centreJet);

    constexpr int frames=61, lag=2;
    size_t fringe=probes.size();
    for (float x:{-1.6f,-1.2f,1.2f,1.6f})
        for (int f=0;f<frames;++f) front(4.75f,x,1.7f+f/60.f);
    // Compare the time signals at two points on a rising strand. Estimate
    // the downstream position from a 6.5 m ballistic arc, two frames later.
    const float dt=lag/60.f, height=2.3f, g=9.81f;
    float vy=std::sqrt(2*g*(6.5f-height)), age=(std::sqrt(2*g*6.5f)-vy)/g;
    size_t flow=probes.size();
    for (float x:{-.24f,-.18f,.18f,.24f}) {
        for (int f=0;f<frames;++f) {
            float time=1.7f+f/60.f;
            front(height,x,time);
            front(height+vy*dt-.5f*g*dt*dt,x*(1.f+dt/age),time);
        }
    }
    size_t flowEnd=probes.size();

    const size_t n=probes.size();
    std::vector<float> in(8*n);
    std::vector<ViewData> views(n);
    const Vec3 sun=unit(Frame{}.sun);
    for (size_t i=0;i<n;++i) {
        const Probe& p=probes[i];
        Vec3 f=std::isfinite(p.eye.x) ? unit(p.target-p.eye) : Vec3{0,0,-1};
        Vec3 r=i==above ? Vec3{1,0,0} : unit(cross(f,Vec3{0,1,0})), u=cross(r,f);
        ViewData& v=views[i];
        v.right={r.x,r.y,r.z,.89f}; v.up={u.x,u.y,u.z,.5f}; v.forward={f.x,f.y,f.z,.045f};
        v.eyeTime={p.eye.x,p.eye.y,p.eye.z,p.time};
        v.sun={sun.x,sun.y,sun.z,-1.5f-p.eye.y};
        if (i==noon) v.sun={0,1,0,v.sun.w};
        if (i==towards || i==away) v.sun={0,.28f,i==towards ? -.96f : .96f,v.sun.w};
        v.viewport={1920,1080,1.f/1920,1.f/1080};
        v.pad0=p.pad0;
        float* q=&in[8*i];
        q[0]=p.scene.x;q[1]=p.scene.y;q[2]=p.scene.z;q[3]=p.raw;q[4]=p.material;q[5]=.5f;q[6]=.5f;q[7]=0;
        if (i==shifted) {
            v.jitter={.375f,-.25f,0,0};
            q[5]+=v.jitter.x*v.viewport.z;
            q[6]+=v.jitter.y*v.viewport.w;
        }
    }
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    if (!device) { std::fprintf(stderr,"no Metal device\n"); return 1; }
    NSError* error=nil;
    id<MTLLibrary> library=[device newLibraryWithURL:[NSURL fileURLWithPath:@(argv[1])] error:&error];
    id<MTLFunction> fn=[library newFunctionWithName:@"probe"];
    id<MTLComputePipelineState> pso=fn ? [device newComputePipelineStateWithFunction:fn error:&error] : nil;
    if (!pso) { std::fprintf(stderr,"pipeline: %s\n",error.localizedDescription.UTF8String); return 1; }
    id<MTLBuffer> bin=[device newBufferWithBytes:in.data() length:in.size()*4 options:MTLResourceStorageModeShared];
    id<MTLBuffer> bview=[device newBufferWithBytes:views.data() length:views.size()*sizeof(ViewData) options:MTLResourceStorageModeShared];
    id<MTLBuffer> bout=[device newBufferWithLength:n*16 options:MTLResourceStorageModeShared];
    id<MTLCommandQueue> queue=[device newCommandQueue];
    id<MTLCommandBuffer> cmd=[queue commandBuffer];
    id<MTLComputeCommandEncoder> enc=[cmd computeCommandEncoder];
    [enc setComputePipelineState:pso];
    [enc setBuffer:bin offset:0 atIndex:0]; [enc setBuffer:bview offset:0 atIndex:1]; [enc setBuffer:bout offset:0 atIndex:2];
    [enc dispatchThreads:MTLSizeMake(n,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
    [enc endEncoding]; [cmd commit]; [cmd waitUntilCompleted];
    if (cmd.status!=MTLCommandBufferStatusCompleted) {
        std::fprintf(stderr,"Metal probe dispatch failed: %s\n",cmd.error.localizedDescription.UTF8String);
        return 1;
    }
    const float* o=static_cast<const float*>(bout.contents);
    auto at=[&](size_t i){ return Vec3{o[4*i],o[4*i+1],o[4*i+2]}; };
    auto same=[&](size_t i){ Vec3 a=at(i),b=probes[i].scene; return a.x==b.x && a.y==b.y && a.z==b.z; };
    auto lift=[&](size_t i){ return luma(at(i))-luma(probes[i].scene); };
    for (size_t i=0;i<n;++i) check(std::isfinite(lift(i)),"non-finite spray radiance");

    for (int i=0;i<3;++i) {
        const Site& s=s3[i];
        std::printf("site %d: base %+.3f mid %+.3f crown %+.3f sky %+.3f night %+.3f faded %+.3f\n",i,
                    lift(s.base),lift(s.mid),lift(s.crown),lift(s.sky),lift(s.night),lift(s.faded));
        check(lift(s.base)>.15f,"jet base not visible");
        check(lift(s.mid)>.08f,"column not visible");
        check(lift(s.crown)>.03f,"crown mist not visible");
        check(at(s.red).x-at(s.base).x>.03f,"plume opaque: background lost");
        check(std::abs(luma(at(s.sky))-luma(sky))>.01f,"no plume against visible sky");
        check(same(s.occluded),"plume drawn over nearer surface");
        check(same(s.cockpit),"plume drawn over cockpit");
        check(same(s.high),"empty sky above plume changed");
        check(same(s.off),"flag clear but scene changed");
        check(lift(s.night)>.01f && lift(s.night)<lift(s.base),"night plume not dim but visible");
        check(lift(s.faded)>0 && lift(s.faded)<.25f*lift(s.base),"284 m plume not faded");
    }
    check(same(beyond),"420 m plume not culled");
    check(same(nanEye),"non-finite view not rejected");
    float step=0,lo=1e9f,hi=-1e9f;
    for (int f=0;f<=120;++f) {
        float l=luma(at(sweep+f)); lo=std::min(lo,l); hi=std::max(hi,l);
        if (f) step=std::max(step,std::abs(l-luma(at(sweep+f-1))));
    }
    std::printf("sweep: range %.4f max frame step %.4f\n",hi-lo,step);
    check(hi-lo>.01f,"crown static over two seconds");
    check(step<.06f,"crown strobes between 60 Hz frames");
    float smin=1e9f,smax=-1e9f; int clear=0;
    for (int k=0;k<=32;++k) { float l=lift(scan+k); smin=std::min(smin,l); smax=std::max(smax,l); if (l<.005f) ++clear; }
    std::printf("scan: lift %.4f..%.4f, %d clear samples of 33\n",smin,smax,clear);
    check(smax-smin>.05f && clear>=4,"mid-height plume lacks edges or gaps");
    std::printf("foot: water %+.4f grass %+.4f rings %.4f\n",lift(wet),lift(dry),std::abs(luma(at(ringA))-luma(at(ringB))));
    check(lift(wet)-lift(dry)>.01f,"no foam on lagoon water");
    check(std::abs(luma(at(ringA))-luma(at(ringB)))>.002f,"ripples do not move");

    check(lift(dry)<.01f && lift(wet)<.18f,"raised or overbright foam skirt");
    check(same(shore),"surface foam at sea level");
    check(same(outside) && lift(above)>.025f,"unbounded or missing overhead plume");
    check(lift(justAhead)<.01f,"strand leaks through a nearby occluder");
    check(lift(fixed)>.01f && length(at(fixed)-at(shifted))<.001f,"spray moved with pixel jitter");
    check(lift(fading)>lift(fading+1) && lift(fading+1)>lift(fading+2)
          && lift(fading+2)>0.f && same(fading+3),"distance fade lost its falloff or endpoint");
    check(lift(noon)>.10f && lift(noon)<.4f,"jet washed out in full sun");
    check(lift(towards)>lift(away)+.015f && lift(towards)<.5f,"forward scattering lost or excessive");
    std::printf("light: noon %.3f towards %.3f away %.3f above %.3f ahead %.3f\n",
                lift(noon),lift(towards),lift(away),lift(above),lift(justAhead));

    float width[3]={};
    for (int row=0;row<3;++row) {
        size_t start=profile+row*count;
        float sum=0, moment=0, peak=0, detail=0;
        for (int k=0;k<count;++k) {
            int x=k-radius;
            float l=lift(start+k);
            sum+=l; moment+=l*x*x; peak=std::max(peak,l);
            if (k) detail+=std::abs(l-lift(start+k-1));
        }
        width[row]=sum>0 ? spacing*std::sqrt(moment/sum) : 0.f;
        std::printf("profile %d: rms width %.3f m peak %.3f variation %.3f\n",row,width[row],peak,detail);
        check(peak>.08f && peak<.43f,"spray invisible or blown out");
        if (row==1) check(detail>3.f*peak,"smooth column without gaps between seams");
    }
    check(width[0]<.10f && width[1]>.12f && width[1]<.50f && width[2]>1.5f*width[1],
          "spray must fan from one small point and spread at the crest");

    float outerStep=0, outerRange=0;
    for (size_t row=fringe;row<flow;row+=frames) {
        float low=lift(row), high=low;
        for (int f=1;f<frames;++f) {
            float l=lift(row+f);
            low=std::min(low,l); high=std::max(high,l);
            outerStep=std::max(outerStep,std::abs(l-lift(row+f-1)));
        }
        outerRange=std::max(outerRange,high-low);
    }
    std::printf("fringe: range %.3f max 60 Hz step %.3f\n",outerRange,outerStep);
    check(outerStep<.09f && outerRange>.025f,"outer spray is static or strobes");
    float upError=0, reverseError=0, maxStep=0;
    for (size_t row=flow;row<flowEnd;row+=2*frames) {
        for (int f=lag;f<frames-lag;++f) {
            size_t p=row+2*f;
            float l=lift(p);
            upError+=std::abs(l-lift(p+2*lag+1));
            reverseError+=std::abs(l-lift(p-2*lag+1));
            maxStep=std::max(maxStep,std::abs(l-lift(p-2)));
        }
    }
    std::printf("flow: rising error %.3f reverse %.3f max 60 Hz step %.3f\n",upError,reverseError,maxStep);
    check(upError<.85f*reverseError && reverseError>1.f,"beads do not travel up and out with the water");
    check(maxStep<.09f,"strand strobes between 60 Hz frames");
    std::printf("%zu existing + %zu new probes\n",original,n-original);
    std::printf("%zu probes, %d failures\n",n,failures);
    return failures ? 1 : 0;
  }
}
