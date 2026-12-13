// Synthetic bract triangles through the packed scene, G-buffer, deferred light
// and temporal resolve. No app or city build. See tests/native-petallight.sh.
#include "Renderer.hpp"
#include "PetalLight.metal.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
namespace {
void check(bool ok,const char* what) {
    if (!ok) { std::fprintf(stderr,"PetalLight FAILED: %s\n",what); std::exit(1); }
}
void finish(id<MTLCommandBuffer> cb) {
    [cb waitUntilCompleted];
    if (cb.error) NSLog(@"%@",cb.error);
    check(cb.status==MTLCommandBufferStatusCompleted,"GPU command");
}

void sweep(id<MTLDevice> gpu,const std::string& path) {
    NSError* error=nil;
    auto lib=[gpu newLibraryWithURL:[NSURL fileURLWithPath:@(path.c_str())] error:&error];
    check(lib!=nil,"production library");
    auto pipe=[gpu newComputePipelineStateWithFunction:[lib newFunctionWithName:@"petalProbe"] error:&error];
    check(pipe!=nil,"response probe");
    constexpr size_t n=32*257*11;
    struct Result {float r,g,b,w;};
    auto out=[gpu newBufferWithLength:sizeof(Result)*n options:MTLResourceStorageModeShared];
    auto queue=[gpu newCommandQueue];
    auto cb=[queue commandBuffer];
    auto e=[cb computeCommandEncoder];
    [e setComputePipelineState:pipe];
    [e setBuffer:out offset:0 atIndex:0];
    [e dispatchThreads:MTLSizeMake(n,1,1) threadsPerThreadgroup:MTLSizeMake(64,1,1)];
    [e endEncoding]; [cb commit]; finish(cb);
    auto results=static_cast<const Result*>(out.contents);
    size_t bypass=0,full=0;
    float worst=0;
    for (size_t j=0;j<n;++j) {
        auto v=results[j];
        if (!(v.w>=0 && v.w<=1 && std::isfinite(v.r+v.g+v.b)))
            std::fprintf(stderr,"case %zu kind %zu, sun step %zu, dust step %zu, error %g %g %g, weight %.9g\n",
                         j,j%32,(j/32)%257,j/(32*257),v.r,v.g,v.b,v.w);
        check(v.w>=0 && v.w<=1 && std::isfinite(v.r+v.g+v.b),"code or nonfinite response");
        float err=std::max({v.r,v.g,v.b});
        if (v.w==0) { ++bypass; check(err==0,"ordinary materials, dusk, full dust or recess changed"); }
        if (v.w==1) { ++full; check(err==0,"clear-day gold or chrome changed"); }
        worst=std::max(err,worst);
    }
    check(full>300 && bypass>80000 && worst<2e-6f,"dust or sun transition");
    std::printf("Metal response: %zu cases, %zu unchanged, %zu exact gold/chrome, max error %.3g\n",n,bypass,full,worst);
}

constexpr int W=384,H=192;
struct Pixel { uint8_t b,g,r,a; bool operator==(const Pixel&) const = default; };
using Image=std::vector<Pixel>;
constexpr Color red{.86f,.25f,.12f}, yellow{.95f,.78f,.18f};
constexpr Color redTint{1,.76f,.86f}, yellowTint{1.03f,1,.70f}, neutral{1,1,1};

Scene fixture(bool marked,bool controls) {
    Scene scene;
    auto add=[&](float x,float y,Color c,Color tint,float tag,Material mat=Leaves,bool frond=false) {
        Mesh m;
        float v=marked ? tag : 0.f;
        if (tag==-65536.f) v=tag; // clipped hedge, always active
        Vec3 n{0,.6f,.8f};
        m.v={{{-.48f,-.39f,.04f},n,.1f,v ? v : .1f,c,mat},
             {{ .48f,-.39f,0},n,.9f,v ? v : .1f,c,mat},
             {{0,.39f,-.04f},n,.5f,v ? v : .9f,c*1.12f,mat}};
        if (frond) for (auto& q:m.v) { q.u=2.f+.5f*q.u; q.v*=.5f; }
        m.i={0,1,2};
        float s=controls ? .54f : 1.f;
        // Raising the control row exercises breeze on the original solid V.
        scene.objects.push_back({scene.add(std::move(m)),{x,y+(controls ? 6.f : 0.f),0},0,{s,s,s},tint});
    };
    if (!controls) {
        add(-.62f,0,red,redTint,petalLight::redV);
        add( .62f,0,yellow,yellowTint,petalLight::yellowV);
    } else {
        add(-.96f,.29f,red,neutral,petalLight::redV);
        add(-.32f,.29f,yellow,neutral,petalLight::yellowV);
        add( .32f,.29f,red,yellowTint,petalLight::redV);
        add( .96f,.29f,yellow,redTint,petalLight::yellowV);
        add(-.96f,-.29f,red,redTint,0); // fully red ordinary leaf with the exact instance tint
        add(-.32f,-.29f,red,redTint,petalLight::redV,Paint);
        add( .32f,-.29f,neutral,redTint,-65536.f);
        add( .96f,-.29f,neutral,redTint,0,Leaves,true);
    }
    return scene;
}

void projection(id<MTLDevice> gpu,const std::string& path) {
    constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
    auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:W height:H mipmapped:NO];
    desc.usage=MTLTextureUsageRenderTarget;
    desc.storageMode=MTLStorageModeShared;
    auto canvas=[gpu newTextureWithDescriptor:desc];
    Renderer renderer;
    check(canvas && renderer.init(gpu,format,path),"offscreen renderer");
    check(renderer.temporalWarmupFrames()>1,"temporal resolve");
    auto shot=[&](Frame f,bool marked,bool controls,unsigned frames) {
        renderer.upload(fixture(marked,controls));
        renderer.resetTemporalHistory();
        if (controls) f.camera.p.y=6.f;
        for (unsigned j=0;j<frames;++j) @autoreleasepool {
            f.camera.p.x+=.001f;
            f.time+=1.f/60;
            finish(renderer.draw(canvas,f));
        }
        Image pixels(W*H);
        [canvas getBytes:pixels.data() bytesPerRow:W*4 fromRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0];
        return pixels;
    };
    Frame day;
    day.camera.p={0,0,5};
    day.camera.fov=.28f;
    day.sun=unit({-.697f,.585f,.421f});
    day.time=2.8f;
    Frame night=day,dusk=day,haze=day;
    night.night=true;
    night.sun={0,1,0};
    dusk.sun=unit({-.968f,.11f,-.21f});
    haze.haze=true;
    for (auto f:{night,dusk}) check(shot(f,false,false,2)==shot(f,true,false,2),"night or dusk changed");
    for (auto f:{day,haze}) check(shot(f,false,true,8)==shot(f,true,true,8),"unrelated instance or material changed");

    auto active=[&](Frame f,unsigned frames) {
        auto a=shot(f,false,false,frames), b=shot(f,true,false,frames);
        int redGain=0,yellowGain=0,changed=0;
        for (size_t j=0;j<a.size();++j) {
            if (a[j]==b[j]) continue;
            ++changed;
            if (j%W<W/2) redGain+=(b[j].r-b[j].g)-(a[j].r-a[j].g);
            else yellowGain+=(b[j].g-b[j].b)-(a[j].g-a[j].b);
        }
        std::printf("Projection %.1f m%s, %d changed pixels, red and yellow separation %+d / %+d\n",
                    f.camera.p.z,f.haze ? " haze" : "",changed,redGain,yellowGain);
        check(changed && redGain>0 && yellowGain>0,"projected red or yellow lost");
        return b;
    };
    auto first=active(day,8);
    check(first==shot(day,true,false,8),"non-repeatable motion and jitter");
    active(haze,2);
    for (float distance:{29.9f,30.1f,33.9f,34.1f,90.f,209.f}) {
        day.camera.p.z=distance;
        active(day,1);
    }
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        check(argc==2,"resource directory");
        auto gpu=MTLCreateSystemDefaultDevice();
        check(gpu!=nil,"Metal device");
        std::string path=argv[1];
        sweep(gpu,path+"/Pearl.metallib");
        projection(gpu,path);
        std::puts("PetalLight native PASS");
    }
}
