// A single compute dispatch through Pearl.metal's real scenePixel, including
// the same instance translation, clock and half-colour conversion as rear views.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "MedinaSpray.metal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
using namespace pearl::render;
namespace ms=pearl::medinaSpray;
constexpr Vec3 island{141.06f,0,69.14f};
constexpr Vec3 court{120.836f,0,190.857f}, courtEye{117.4f,1.6f,184.2f};
struct Result { Vec3 offset; float intact; Vec3 change; float green; Vec3 tilt; float normalLength; };
static_assert(sizeof(Result)==48);
static void check(bool ok,const char* why) {
    if (!ok) { std::fprintf(stderr,"Medina spray failed: %s\n",why); std::exit(1); }
}

int main(int argc,char** argv) {
  @autoreleasepool {
    check(argc==2 || argc==3,"expected probe.metallib [original-results.bin]");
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
    // Everything above is the original pool fixture; its results stay bit-exact.
    const size_t original=vertices.size();

    // Medina Centrale splash court (docs/MedinaSplash.md): U = 3298 + seconds,
    // static Paint within 3 m of the drain, world y -0.03..3.70.
    constexpr float bearing=.17904f; // atan2(.178,.984), the court east axis
    auto splash=[&](ms::Kind kind,float delay,float weight,Vec3 p={.25f,1.1f,0}) {
        Vertex v=sample(kind,delay,weight);
        v.p=p;
        v.u+=float(ms::Splash-ms::Clock); // as MedinaSplash.hpp shifts the shared encoder
        return v;
    };
    // Place a vertex at a world position through a yawed instance. Normals
    // that are vertical stay comparable after the rotation.
    auto place=[&](Vertex v,float time,Vec3 world,float yaw=0,Vec3 eye=courtEye,bool night=false) {
        float c=std::cos(yaw),s=std::sin(yaw);
        Vec3 turned{c*v.p.x-s*v.p.z,v.p.y,s*v.p.x+c*v.p.z};
        size_t i=add(v,time,world-turned,eye,night);
        if (yaw!=0) {
            auto& m=objects.back();
            m.x.x=c; m.x.z=s; m.z.x=-s; m.z.z=c;
        }
        return i;
    };
    auto ring=[&](float r,float a,float y) { return court+right(a)*r+Vec3{0,y,0}; };
    auto deck=[](float r) { return .003f+.012f*std::max(0.f,r-.78f); };
    Vertex hit=splash(ms::Jet,.75f,.75f);
    const Vec3 above=court+Vec3{0,1.1f,0};

    // Court controls: nothing here may change by a single bit.
    const size_t courtControls=vertices.size();
    for (unsigned m=0;m<Count;++m) if (m!=Paint) { Vertex v=hit; v.mat=m; place(v,2,above); }
    for (float u:{3297.5f,std::nextafter(3298.f,0.f),std::nextafter(3299.5f,4000.f),3300.f}) {
        Vertex v=hit; v.u=u; place(v,2,above);
    }
    for (float v:{.5f,-3296.f,-3307.75f,-3492.f}) { Vertex x=hit; x.v=v; place(x,2,above); }
    place(jet,2,above);                                  // original pool clock on the court
    for (Vec3 p:{Vec3{141.06f,1.1f,69.14f},Vec3{139.24f,1.1f,87.36f},Vec3{140,1.1f,193},Vec3{100,1.1f,190}})
        place(hit,2,p);                                   // court clock at the five pools
    place(hit,2,above); objects.back().tint.w=0;          // moving car or pedestrian
    for (float a:{0.f,1.3f,2.9f,4.4f}) place(hit,2,ring(3.002f,a,1.1f));
    place(hit,2,court+Vec3{0,-.0302f,0}); place(hit,2,court+Vec3{0,3.7003f,0});
    place(hit,2,ring(2.9f,.4f,3.71f)); place(hit,2,ring(2.9f,3.6f,-.04f));
    for (Vec3 p:{Vec3{0,.5f,3.05f},Vec3{3.04f,.2f,0}}) {   // the instance origin alone is inside
        Vertex v=hit; v.p=p; v.n={0,1,0};
        add(v,2,court+Vec3{.01f,0,-.02f},courtEye);
        auto& m=objects.back(); float c=std::cos(.7f),s=std::sin(.7f);
        m.x.x=c; m.x.z=s; m.z.x=-s; m.z.z=c;
    }
    for (Vec3 p:{ring(1.69f,.8f,deck(1.69f)),ring(4.2f,2.f,deck(4.2f))}) {
        Vertex floor{{0,0,0},{0,1,0},16+p.x*.593f,16+p.z*.593f,{.96f,.93f,.87f},Paint};
        place(floor,2,p);                                 // wet stone, ordinary UVs
        floor.u=0; floor.v=0; place(floor,2,p);           // recess lens disc
    }

    const size_t courtActive=vertices.size();
    // Ground emitters: the flush nozzle ring is pinned but still glints.
    size_t nozzle=place(splash(ms::Jet,0,0,{0,0,0}),2,ring(1.165f,.3f,deck(1.165f)));
    size_t nozzleLater=place(splash(ms::Jet,0,0,{0,0,0}),2.125f,ring(1.165f,.3f,deck(1.165f)));
    size_t stem=place(splash(ms::Jet,.12f,.1f,{0,0,0}),2,ring(2.266f,5.1f,.02f));
    size_t lowFoam=place(splash(ms::Foam,1.36f,.01f,{0,0,0}),2,ring(2.5f,4.f,-.0295f));
    size_t topEdge=place(hit,2,court+Vec3{0,3.6995f,0});
    size_t rimEdge=place(hit,2,ring(2.998f,2.2f,1.1f));
    size_t firstTick=place(splash(ms::Jet,0,.3f),2,above);
    size_t lastTick=place(splash(ms::Jet,1.5f,.75f),3,above);
    // Arc: the tallest head (2.17 m), its drift and landing, through a yawed instance.
    constexpr float rise=2.17f, drift=.135f+.019f*5, g=9.81f;
    const Vec3 from{0,.001f,0},to{drift,-drift*.012f,0};
    const float duration=std::sqrt(2*rise/g)+std::sqrt(2*(rise+from.y-to.y)/g);
    auto flight=[&](float t) { return from+(to-from)*t+Vec3{0,.5f*g*duration*duration*t*(1-t),0}; };
    const float yaw=bearing+.785398f+3.14159265f;
    const Vec3 outlet=ring(2.266f,bearing+.785398f,deck(2.266f));
    const size_t arc=vertices.size();
    for (int i=0;i<=16;++i) {
        float t=i/16.f;
        Vertex v=splash(ms::Jet,duration*t,t,flight(t)); v.n={0,1,0};
        Vec3 w=outlet+Vec3{std::cos(yaw)*v.p.x,v.p.y,std::sin(yaw)*v.p.x};
        place(v,2,w,yaw);
    }
    const size_t arcEnd=vertices.size();
    Vertex peak=splash(ms::Jet,.75f,.75f); peak.n={0,1,0};
    size_t nowCourt=place(peak,2,above), laterCourt=place(peak,2.0625f,above);
    Vertex next=splash(ms::Jet,.8125f,.8125f); next.n={0,1,0};
    size_t downCourt=place(next,2.0625f,above);
    // Co-registration: every one of the 24 outlets, stem, crest and the
    // outermost landing bead, with the inward and an outward instance yaw.
    const size_t outlets=vertices.size();
    for (float r:{1.165f,1.69f,2.266f}) for (int i=0;i<8;++i) for (float turn:{3.14159265f,0.f}) {
        float a=bearing+i*.785398f, y=a+turn;
        Vec3 base=ring(r,a,deck(r));
        for (auto [kind,t,lift]:{std::tuple{ms::Jet,.1f,.1f},{ms::Jet,.5f,.5f},{ms::Fleck,1.f,.01f}}) {
            Vec3 local=flight(t)+(kind==ms::Fleck ? Vec3{.074f+.147f,.03f,0} : Vec3{});
            Vertex v=splash(kind,duration*t,lift,local); v.n={0,1,0};
            place(v,2,base+Vec3{std::cos(y)*local.x,local.y,std::sin(y)*local.x},y);
        }
    }
    // The real-map spray extremes reported by the court builder.
    for (Vec3 p:{Vec3{118.939667f,1.1f,190.857f},Vec3{123.124336f,1.1f,190.857f},
                 Vec3{120.836f,1.1f,188.590561f},Vec3{120.836f,1.1f,193.126007f},
                 Vec3{121.2f,-.021063f,190.4f},Vec3{120.5f,2.202916f,191.1f}})
        place(peak,2,p);
    const size_t outletsEnd=vertices.size();
    // Duplicate tags: one plume vertex on two heads, and the rear view.
    size_t twinA=place(peak,2,ring(1.69f,.2f,1.1f),.2f+3.14159265f);
    size_t twinB=place(peak,2,ring(1.69f,2.6f,1.1f),2.6f+3.14159265f);
    size_t rearCourt=place(peak,2,above,0,{121,2,199},true), replayCourt=place(peak,2,above);
    size_t wrapCourt=place(peak,15.9999f,above), afterCourt=place(peak,16.0001f,above);
    const size_t courtFamilies=vertices.size();
    for (ms::Kind k:{ms::Drop,ms::Sheet,ms::Foam,ms::Fleck,ms::Ripple}) {
        Vertex v=splash(k,.75f,k==ms::Drop ? .75f : .01f);
        place(v,2,above); place(v,2.125f,above);
    }
    const size_t courtSweep=vertices.size();
    for (int i=0;i<=72;++i) place(peak,4+i/120.f,ring(.9f,1.f,.6f));
    const size_t courtEnd=vertices.size();

    // Pearl Boulevard. Project the surveyed positions independently of the
    // shader's folded bank calculation, through eye-relative yawed instances.
    const Vec3 boulevardEye{-1310.f,1.635f,-121.f};
    auto basin=[&](ms::Kind kind,float delay,float weight) {
        Vertex v=sample(kind,delay,weight);
        v.u+=float(ms::Boulevard-ms::Clock);
        v.n={0,1,0};
        return v;
    };
    std::vector<Vec3> heads;
    for(float sign:{-1.f,1.f}) for(float x:{12.30f,16.50f,21.90f,26.10f}) {
        for(float z:x<20 ? std::array{-.85f,3.20f} : std::array{-12.50f,-7.80f})
            heads.push_back(Vec3{-1317.5f,0,-154}+right(-.192f)*(sign*x)-forward(-.192f)*z);
    }
    Vertex flow=basin(ms::Jet,.75f,.5f);
    Vec3 sight=heads.front()+Vec3{0,2.98f,0};
    for(Vec3 p:{island,court,Vec3{139.24f,0,87.36f},Vec3{138,0,97},Vec3{140,0,193},
                Vec3{100,0,190},Vec3{-1317.5f,0,-154}})
        place(flow,2,p+Vec3{0,1,0});
    place(jet,2,sight); place(hit,2,sight);             // no other UV clock in the basin
    place(flow,2,sight); objects.back().tint.w=0;
    for(float u:{3299.99f,3302.251f}) { Vertex v=flow; v.u=u; place(v,2,sight); }
    for(float v:{-3299.99f,-3307.75f,-3492.f}) { Vertex x=flow; x.v=v; place(x,2,sight); }
    for(unsigned m=0;m<Count;++m) if(m!=Paint) { Vertex v=flow; v.mat=m; place(v,2,sight); }
    for(Vec3 p:heads) {
        for(Vec3 d:{Vec3{0,.229f,0},Vec3{0,3.301f,0},Vec3{1.003f,1,0},Vec3{0,1,-1.003f}})
            place(flow,2,p+d,-.192f,boulevardEye);
    }
    const size_t basinActive=vertices.size();
    for(Vec3 p:heads) {
        place(basin(ms::Jet,0,0),2,p+Vec3{0,.245f,0},-.192f,boulevardEye);
        place(flow,2,p+Vec3{.12f,3.295f,0},-.192f,boulevardEye);
        place(basin(ms::Drop,1.34f,.89f),2,p+Vec3{.46f,1.25f,0},-.192f,boulevardEye);
        place(basin(ms::Foam,1.60f,.01f),2,p+Vec3{.53f,.275f,0},-.192f,boulevardEye);
        place(basin(ms::Ripple,2.25f,0),2,p+Vec3{.997f,.251f,0},-.192f,boulevardEye);
    }
    const size_t startFlow=place(flow,2,sight,-.192f,boulevardEye);
    size_t nextFlow=place(flow,2.0625f,sight,-.192f,boulevardEye);
    size_t transported=place(basin(ms::Jet,.8125f,.5f),2.0625f,sight,-.192f,boulevardEye);
    size_t rearFlow=place(flow,2,sight,-.192f,{-1324.f,2,-181},true);

    // The roadside lawn and lagoon must not share the four short jets.
    // Project the nozzles from the arc, independently of the shader test.
    const Vec3 gateEye{-1258.f,1.78f,-132.f},gate{-1243.70f,.784f,-157.20f};
    const float gateYaw=std::atan2(.915f,.403f);
    const size_t welcome=vertices.size();
    for(float sign:{-1.f,1.f}) for(bool outer:{false,true}) {
        Vec3 p=gate+right(gateYaw)*(sign*(outer ? 2.525f : .849f)-.154f)
                   +forward(gateYaw)*(outer ? 1.38f : 1.17f);
        place(flow,2,p+Vec3{0,.75f,0},gateYaw,gateEye);
        place(flow,2.125f,p+Vec3{0,.75f,0},gateYaw,gateEye);
        place(basin(ms::Drop,.46f,.7f),2,p+Vec3{0,1.11f,.14f},gateYaw,gateEye);
        place(basin(ms::Ripple,.94f,0),2,p+Vec3{.35f,0,0},gateYaw,gateEye);
        for(Vec3 d:{Vec3{0,-.05f,0},Vec3{0,1.2f,0},Vec3{.41f,.3f,0},Vec3{0,.3f,-.41f}})
            place(flow,2,p+d,gateYaw,gateEye);
        place(hit,2,p,0,gateEye);
    }

    // Floresta fountain: the jet ring at 15.3 m and the centre cluster. Each
    // inside probe is a pair of times, each outside probe stands just past one bound.
    const Vec3 floresta{1205.45f,0,45.30f},florestaEye{1188.f,1.635f,60.f};
    const size_t fountain=vertices.size();
    for(auto [r,y]:{std::pair{15.3f,1.1f},{14.71f,1.1f},{15.89f,1.1f},{15.3f,.44f},{15.3f,1.75f},
                    {0.f,1.7f},{1.29f,1.7f},{.72f,1.19f},{.72f,2.37f}})
        for(float a:{.157f,1.728f,3.299f,4.869f}) {
            Vec3 p=floresta+right(a)*r+Vec3{0,y,0};
            place(flow,2,p,a,florestaEye); place(flow,2.125f,p,a,florestaEye);
        }
    const size_t fountainEnd=vertices.size();
    for(auto [r,y]:{std::pair{14.69f,1.1f},{15.91f,1.1f},{15.3f,.42f},{15.3f,1.766f},
                    {1.31f,1.7f},{.72f,1.17f},{.72f,2.39f}})
        for(float a:{.157f,1.728f,3.299f,4.869f})
            place(flow,2,floresta+right(a)*r+Vec3{0,y,0},a,florestaEye);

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
    if (argc==3) {
        // Raw original-fixture results, for a bit comparison against the
        // library before the court clock existed.
        FILE* f=std::fopen(argv[2],"wb");
        check(f && std::fwrite(r,sizeof(Result),original,f)==original && std::fclose(f)==0,"dump");
    }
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
    for (size_t i=sweep;i<original;++i) {
        lo=std::min(lo,r[i].green); hi=std::max(hi,r[i].green);
        if (i>sweep) step=std::max(step,std::abs(r[i].green-r[i-1].green));
    }
    check(hi-lo>.2f && step<.14f,"weak flow or flashing");
    // Splash court.
    for (size_t i=courtControls;i<courtActive;++i)
        check(length(r[i].offset)==0 && length(r[i].change)==0 && length(r[i].tilt)==0,
              "court control changed");
    check(length(r[nozzle].offset)==0 && length(r[nozzle].change)>0 &&
          length(r[nozzle].change-r[nozzleLater].change)>.002f,"ground emitter not pinned or not lit");
    for (size_t i:{stem,lowFoam,topEdge,rimEdge,firstTick,lastTick})
        check(length(r[i].offset)>0,"court bound or clock edge inactive");
    check(length(r[arc].offset)==0 && length(r[arcEnd-1].offset)==0,"court arc endpoints moved");
    for (size_t i=arc+1;i+1<arcEnd;++i) check(length(r[i].offset)>0,"court arc station static");
    check(!same(nowCourt,laterCourt) && same(nowCourt,downCourt),"court crest did not follow flight time");
    for (size_t i=outlets;i<outletsEnd;++i) check(length(r[i].offset)>0,"court outlet outside bound");
    check(!same(twinA,twinB),"duplicate heads share one phase");
    check(same(nowCourt,rearCourt) && same(nowCourt,replayCourt),"court view or replay mismatch");
    check(length(r[wrapCourt].offset-r[afterCourt].offset)<.00006f &&
          length(r[wrapCourt].change-r[afterCourt].change)<.008f,"court clock wrap discontinuity");
    for (size_t i=courtFamilies;i<courtSweep;i+=2) {
        check(length(r[i].change-r[i+1].change)>.002f,"static court glint");
        bool fixed=i==courtFamilies+2 || i==courtFamilies+8;
        if (fixed) check(length(r[i].tilt-r[i+1].tilt)>.001f,"static court wall or ripple reflection");
        check(fixed ? length(r[i].offset)+length(r[i+1].offset)==0 :
              length(r[i].offset-r[i+1].offset)>.0001f,"court drop, foam or fixed-rim motion");
    }
    float courtLo=1,courtHi=0,courtStep=0;
    for (size_t i=courtSweep;i<courtEnd;++i) {
        courtLo=std::min(courtLo,r[i].green); courtHi=std::max(courtHi,r[i].green);
        if (i>courtSweep) courtStep=std::max(courtStep,std::abs(r[i].green-r[i-1].green));
    }
    check(courtHi-courtLo>.2f && courtStep<.14f,"weak court flow or flashing");
    for(size_t i=courtEnd;i<basinActive;++i)
        check(length(r[i].offset)==0 && length(r[i].change)==0 && length(r[i].tilt)==0,
              "Boulevard control changed");
    for(size_t i=basinActive;i<startFlow;i+=5) {
        check(length(r[i].offset)==0 && length(r[i].change)>0,"Boulevard launch ring detached or unlit");
        check(length(r[i+1].offset)>0 && length(r[i+2].offset)>0 && length(r[i+3].offset)>0,
              "Boulevard crest, falling drop or impact static");
        check(length(r[i+4].offset)==0 && length(r[i+4].tilt)>0,"Boulevard ripple detached or unlit");
    }
    check(!same(startFlow,nextFlow) && same(startFlow,transported) && same(startFlow,rearFlow),
          "Boulevard flow lost flight time or view agreement");
    for(size_t i=welcome;i<fountain;i+=9) {
        check(length(r[i].offset)>0 && !same(i,i+1) && length(r[i+2].offset)>0 &&
              length(r[i+3].tilt)>0,"Porto Arabia plume, droplet or ripple static");
        for(size_t j=i+4;j<i+9;++j)
            check(length(r[j].offset)==0 && length(r[j].change)==0 && length(r[j].tilt)==0,
                  "Porto Arabia motion outside the fountain");
    }
    for(size_t i=fountain;i<fountainEnd;i+=2)
        check(length(r[i].offset)>0 && length(r[i+1].offset)>0 && !same(i,i+1),"Floresta jet static");
    for(size_t i=fountainEnd;i<vertices.size();++i)
        check(length(r[i].offset)==0 && length(r[i].change)==0 && length(r[i].tilt)==0,
              "Floresta motion outside the fountain");
    std::printf("%s: %zu probes, %zu unchanged controls, linear green %.3f..%.3f, 120 Hz step %.3f\n",
                gpu.name.UTF8String,original,controls,lo,hi,step);
    std::printf("splash court: %zu probes, %zu unchanged controls, %zu outlet samples, "
                "linear green %.3f..%.3f, 120 Hz step %.3f\n",courtEnd-original,
                courtActive-courtControls,outletsEnd-outlets,courtLo,courtHi,courtStep);
    std::printf("Pearl Boulevard: %zu probes, %zu unchanged controls, %zu outlets\n",
                welcome-courtEnd,basinActive-courtEnd,heads.size());
    std::printf("Porto Arabia: %zu probes, 20 unchanged controls, 4 outlets\n",fountain-welcome);
    std::printf("Floresta: %zu probes, %zu unchanged controls\n",vertices.size()-fountain,vertices.size()-fountainEnd);
  }
}
