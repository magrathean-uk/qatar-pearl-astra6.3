// A single compute dispatch through Pearl.metal's real scenePixel, including
// the same instance translation, clock and half-colour conversion as rear views.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "MedinaSpray.metal.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
using namespace pearl::render;
namespace ms=pearl::medinaSpray;
constexpr Vec3 island{141.06f,0,69.14f};
struct Result { Vec3 offset; float intact; Vec3 change; float green; Vec3 tilt; float normalLength; };
static_assert(sizeof(Result)==48);
static void check(bool ok,const char* why) {
    if (!ok) { std::fprintf(stderr,"Medina spray failed: %s\n",why); std::exit(1); }
}

int main(int argc,char** argv) {
  @autoreleasepool {
    check(argc==2,"expected probe.metallib");
    std::vector<Vertex> vertices;
    std::vector<ObjectData> objects;
    std::vector<ViewData> views;
    auto add=[&](Vertex v,float time,Vec3 origin=island,Vec3 eye={140,1,70},bool night=false) {
        Vec3 d=origin-eye;
        objects.push_back({{1,0,0,d.x},{0,1,0,d.y},{0,0,1,d.z},{1,1,1,1}});
        ViewData view{};
        view.eyeTime={eye.x,eye.y,eye.z,time};
        view.right={1,0,0,1}; view.up={0,1,0,1}; view.forward={0,0,-1,.045f};
        view.pad0=night ? 1u<<10 : 0;
        views.push_back(view);
        vertices.push_back(v);
        return vertices.size()-1;
    };
    auto sample=[](ms::Kind kind,float delay,float weight) {
        Vertex v{{.25f,1.1f,0},{0,0,1},0,0,{.65f,.76f,.81f},Paint};
        ms::mark(v,kind,delay,7,weight);
        return v;
    };
    Vertex jet=sample(ms::Jet,.75f,.75f);
    for (unsigned m=0;m<Count;++m) if (m!=Paint) {
        Vertex other=jet; other.mat=m; add(other,2);
    }
    for (float u:{.5f,3295.99f,3297.51f}) { Vertex v=jet; v.u=u; add(v,2); }
    for (float v:{.5f,-3296.f,-3307.75f,-3492.f}) { Vertex x=jet; x.v=v; add(x,2); }
    Vertex old=jet; old.u=3296; old.v=-3296; add(old,2);
    Vertex bronze=jet; bronze.mat=Metal; bronze.u=1784; bronze.v=-1784; add(bronze,3);
    add(jet,2,{0,0,0});
    add(jet,2); objects.back().tint.w=0;
    size_t controls=vertices.size();
    size_t start=add(sample(ms::Jet,0,0),2), end=add(sample(ms::Jet,1,1),3);
    size_t skirt=add(sample(ms::Foam,.85f,0),2);
    size_t now=add(jet,2), later=add(jet,2.0625f);
    size_t downstream=add(sample(ms::Jet,.8125f,.8125f),2.0625f);
    size_t rear=add(jet,2,island,{139,2,61},true), replay=add(jet,2);
    size_t wrap=add(jet,15.9999f), after=add(jet,16.0001f);
    for (Vec3 origin:{Vec3{139.24f,0,87.36f},Vec3{138,0,97},Vec3{140,0,193},Vec3{100,0,190}})
        add(jet,2,origin);
    size_t families=vertices.size();
    for (ms::Kind k:{ms::Drop,ms::Sheet,ms::Foam,ms::Fleck,ms::Ripple}) {
        Vertex v=sample(k,.75f,k==ms::Drop ? .75f : .01f);
        add(v,2); add(v,2.125f);
    }
    size_t sweep=vertices.size();
    for (int i=0;i<=72;++i) add(jet,4+i/120.f);

    id<MTLDevice> gpu=MTLCreateSystemDefaultDevice();
    check(gpu!=nil,"Metal device");
    NSError* err=nil;
    auto lib=[gpu newLibraryWithURL:[NSURL fileURLWithPath:@(argv[1])] error:&err];
    if (!lib) { NSLog(@"%@",err); return 1; }
    auto pipe=[gpu newComputePipelineStateWithFunction:[lib newFunctionWithName:@"probe"] error:&err];
    if (!pipe) { NSLog(@"%@",err); return 1; }
    auto queue=[gpu newCommandQueue];
    auto cmd=[queue commandBuffer];
    auto enc=[cmd computeCommandEncoder];
    [enc setComputePipelineState:pipe];
    auto bind=[&](const auto& data,int slot) {
        auto buf=[gpu newBufferWithBytes:data.data() length:data.size()*sizeof(data[0])
                                 options:MTLResourceStorageModeShared];
        [enc setBuffer:buf offset:0 atIndex:slot];
    };
    bind(vertices,0); bind(objects,1); bind(views,2);
    auto out=[gpu newBufferWithLength:vertices.size()*sizeof(Result) options:MTLResourceStorageModeShared];
    [enc setBuffer:out offset:0 atIndex:3];
    [enc dispatchThreads:MTLSizeMake(vertices.size(),1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
    [enc endEncoding]; [cmd commit]; [cmd waitUntilCompleted];
    check(cmd.status==MTLCommandBufferStatusCompleted,"compute command");
    auto r=static_cast<const Result*>(out.contents);
    auto same=[&](size_t a,size_t b) {
        return length(r[a].offset-r[b].offset)<.00001f && length(r[a].change-r[b].change)<.002f &&
               length(r[a].tilt-r[b].tilt)<.0001f;
    };
    for (size_t i=0;i<vertices.size();++i)
        check(r[i].intact==1 && length(r[i].offset)<.011f && r[i].green>.09f && r[i].green<=1 &&
              length(r[i].tilt)<.025f && std::abs(r[i].normalLength-1)<.0001f,"bounds");
    for (size_t i=0;i<controls;++i)
        check(length(r[i].offset)==0 && length(r[i].change)==0 && length(r[i].tilt)==0,
              "unrelated vertex changed");
    check(length(r[start].offset)==0 && length(r[end].offset)==0,"endpoints moved");
    check(length(r[skirt].offset)==0,"foam detached from pool");
    check(!same(now,later) && same(now,downstream),"crest did not follow flight time");
    check(same(now,rear) && same(now,replay),"view or replay mismatch");
    check(length(r[wrap].offset-r[after].offset)<.00006f &&
          length(r[wrap].change-r[after].change)<.008f,"clock wrap discontinuity");
    for (size_t i=after+1;i<families;++i) check(length(r[i].offset)>0,"missing site");
    for (size_t i=families;i<sweep;i+=2) {
        check(length(r[i].change-r[i+1].change)>.002f,"static glint");
        bool fixed=i==families+2 || i==families+8;
        if (fixed) check(length(r[i].tilt-r[i+1].tilt)>.001f,"static wall or ripple reflection");
        check(fixed ? length(r[i].offset)+length(r[i+1].offset)==0 :
              length(r[i].offset-r[i+1].offset)>.0001f,"drop, foam or fixed-rim motion");
    }
    float lo=1,hi=0,step=0;
    for (size_t i=sweep;i<vertices.size();++i) {
        lo=std::min(lo,r[i].green); hi=std::max(hi,r[i].green);
        if (i>sweep) step=std::max(step,std::abs(r[i].green-r[i-1].green));
    }
    check(hi-lo>.2f && step<.14f,"weak flow or flashing");
    std::printf("%s: %zu probes, %zu unchanged controls, linear green %.3f..%.3f, 120 Hz step %.3f\n",
                gpu.name.UTF8String,vertices.size(),controls,lo,hi,step);
  }
}
