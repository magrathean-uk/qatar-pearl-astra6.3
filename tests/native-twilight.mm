// Golden-hour sky layer through the production Metal path (Renderer.mm and
// Pearl.metal): day output unchanged, twilight engaged under a low sun with
// the photographed sun under the frame sun, smooth blend, and fallback for a
// missing, partial, corrupt or disabled layer. Sky and a Gulf water plane only.
#include "Renderer.hpp"
#import <ImageIO/ImageIO.h>
#import <CoreGraphics/CoreGraphics.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace pearl;
namespace {
constexpr int W=640, H=360;
using Image=std::vector<uint8_t>;
int failures=0;
void check(bool ok,const char* why) {
    std::printf("%s %s\n",ok?"ok  ":"FAIL",why);
    if (!ok) ++failures;
}
void fatal(bool ok,const char* why) { if (!ok) { std::fprintf(stderr,"twilight fatal: %s\n",why); std::exit(1); } }
Scene water() {
    Scene s; Mesh m;
    const float r=2500.f;
    Vec3 corners[4]={{-r,-1.5f,-r},{r,-1.5f,-r},{r,-1.5f,r},{-r,-1.5f,r}};
    for (auto c:corners) { Vertex v; v.p=c; v.n={0,1,0}; v.u=c.x/4; v.v=c.z/4; v.c={.35f,.55f,.55f}; v.mat=Water; m.v.push_back(v); }
    m.i={0,2,1,0,3,2};
    s.objects.push_back({s.add(std::move(m))});
    return s;
}
Vec3 sunAt(float y,float azimuth) { // azimuth: atan2(z,x) of the sun
    float h=std::sqrt(1-y*y);
    return {h*std::cos(azimuth),y,h*std::sin(azimuth)};
}
struct Shot { Frame frame; Vec3 sun; };
Shot shot(float sunY) {
    Shot s;
    s.sun=sunAt(sunY,-2.88f); // west-north-west, like the marina golden-hour view
    float yaw=std::atan2(s.sun.x,-s.sun.z);
    s.frame.camera={{0,2.f,0},yaw,.12f,0,.62f};
    s.frame.time=5.f;
    s.frame.sun=s.sun;
    return s;
}
// Projected pixel of a world direction for the shot camera.
void project(const Camera& c,Vec3 d,float& px,float& py) {
    Vec3 f{std::sin(c.yaw)*std::cos(c.pitch),std::sin(c.pitch),-std::cos(c.yaw)*std::cos(c.pitch)};
    Vec3 r{std::cos(c.yaw),0,std::sin(c.yaw)};
    Vec3 u=cross(r,f);
    float t=std::tan(c.fov*.5f), a=float(W)/H, z=dot(d,f);
    px=(dot(d,r)/z/(t*a)*.5f+.5f)*W;
    py=(.5f-dot(d,u)/z/t*.5f)*H;
}
struct Renderers {
    id<MTLDevice> device; id<MTLTexture> target;
    Image draw(const std::string& dir,const Frame& f,double* ms=nullptr) {
        Renderer r;
        fatal(r.init(device,MTLPixelFormatBGRA8Unorm_sRGB,dir),"renderer initialisation");
        r.upload(water());
        r.resetTemporalHistory();
        id<MTLCommandBuffer> cb=nil;
        for (unsigned i=0;i<r.temporalWarmupFrames();++i) {
            @autoreleasepool {
                cb=r.draw(target,f);
                fatal(cb!=nil,"encoding");
                [cb waitUntilCompleted];
                fatal(cb.status==MTLCommandBufferStatusCompleted,"GPU completion");
            }
        }
        if (ms) {
            double best=1e9;
            for (int i=0;i<12;++i) @autoreleasepool {
                auto b=r.draw(target,f); [b waitUntilCompleted];
                best=std::min(best,1000.*(b.GPUEndTime-b.GPUStartTime));
            }
            *ms=best;
        }
        Image data(size_t(W)*H*4);
        [target getBytes:data.data() bytesPerRow:W*4 fromRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0];
        return data;
    }
};
double meanDiff(const Image& a,const Image& b,int top,int bottom) {
    double s=0; size_t n=0;
    for (int y=top;y<bottom;++y) for (int x=0;x<W;++x) for (int c=0;c<3;++c) {
        size_t i=(size_t(y)*W+x)*4+c; s+=std::abs(int(a[i])-int(b[i])); ++n;
    }
    return s/n;
}
double channel(const Image& a,int c,int top,int bottom) { // BGRA: 0 blue, 2 red
    double s=0; for (int y=top;y<bottom;++y) for (int x=0;x<W;++x) s+=a[(size_t(y)*W+x)*4+c];
    return s/(double(bottom-top)*W);
}
float luma(const Image& a,int x,int y) { size_t i=(size_t(y)*W+x)*4; return .0722f*a[i]+.7152f*a[i+1]+.2126f*a[i+2]; }
void savePNG(const Image& a,const std::string& path) {
    CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef ctx=CGBitmapContextCreate((void*)a.data(),W,H,8,W*4,cs,uint32_t(kCGImageAlphaPremultipliedFirst)|uint32_t(kCGBitmapByteOrder32Little));
    CGImageRef img=CGBitmapContextCreateImage(ctx);
    NSURL* url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]];
    CGImageDestinationRef d=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    CGImageDestinationAddImage(d,img,nullptr); CGImageDestinationFinalize(d);
    CFRelease(d); CGImageRelease(img); CGContextRelease(ctx); CGColorSpaceRelease(cs);
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
    fatal(argc==2,"usage: native-twilight <fixture-dir>");
    const std::string root=argv[1];
    Renderers g{MTLCreateSystemDefaultDevice(),nil};
    fatal(g.device!=nil,"Metal device");
    auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB width:W height:H mipmapped:NO];
    td.storageMode=MTLStorageModeShared; td.usage=MTLTextureUsageRenderTarget;
    g.target=[g.device newTextureWithDescriptor:td];
    fatal(g.target!=nil,"target");
    const std::string full=root+"/full", none=root+"/none", partial=root+"/partial", corrupt=root+"/corrupt";

    // Above sun.y=.325 the warm radiance disappears. The clear-day shader
    // reuses the same texture for wisps, while marine haze suppresses them.
    Shot day=shot(.413f);
    Image dayFull=g.draw(full,day.frame), dayNone=g.draw(none,day.frame);
    savePNG(dayFull,root+"/day-golden.png"); savePNG(dayNone,root+"/day-fallback.png");
    check(dayFull!=dayNone,"clear-day wisps missing with a valid layer");
    for (float y:{.33f,.413f}) {
        Shot hazy=shot(y);
        hazy.frame.haze=true;
        check(g.draw(full,hazy.frame)==g.draw(none,hazy.frame),
              "golden radiance leaked into hazy daylight above the blend end");
    }

    // Golden hour.
    double msFull=0, msNone=0;
    Shot low=shot(.161f);
    Image lowFull=g.draw(full,low.frame), lowNone=g.draw(none,low.frame);
    g.draw(full,low.frame,&msFull); g.draw(none,low.frame,&msNone); // timing runs extra frames
    savePNG(lowFull,root+"/low-golden.png"); savePNG(lowNone,root+"/low-fallback.png");
    float sx,sy; project(low.frame.camera,low.sun,sx,sy);
    int horizon=0; { float hx,hy; project(low.frame.camera,unit(Vec3{low.sun.x,0,low.sun.z}),hx,hy); horizon=int(hy); }
    std::printf("sun pixel (%.1f,%.1f) horizon row %d\n",sx,sy,horizon);
    fatal(sy>10 && sy<horizon-10 && sx>10 && sx<W-10,"sun inside the sky region of the test view");
    double skyDiff=meanDiff(lowFull,lowNone,0,horizon-4), waterDiff=meanDiff(lowFull,lowNone,horizon+8,H);
    std::printf("low sun mean |golden-fallback| sky %.2f water %.2f\n",skyDiff,waterDiff);
    check(skyDiff>6,"golden layer changes the low-sun sky");
    check(waterDiff>1,"water reflects the golden sky (shared sky)");
    double warmFull=channel(lowFull,2,0,horizon)/std::max(1.,channel(lowFull,0,0,horizon));
    double warmNone=channel(lowNone,2,0,horizon)/std::max(1.,channel(lowNone,0,0,horizon));
    std::printf("sky red/blue golden %.3f fallback %.3f\n",warmFull,warmNone);
    check(warmFull>warmNone,"golden sky is warmer than the day panorama at the same sun");
    // Single sun: the brightest sky pixel sits on the frame sun and nothing
    // else in the sky saturates (the photographed sun is capped under the disc).
    float peak=0; int px=0, py=0;
    for (int y=0;y<horizon-2;++y) for (int x=0;x<W;++x) if (luma(lowFull,x,y)>peak) { peak=luma(lowFull,x,y); px=x; py=y; }
    std::printf("brightest sky pixel (%d,%d) luma %.1f\n",px,py,peak);
    check(std::hypot(px-sx,py-sy)<8,"brightest sky pixel sits on the frame sun");
    float far=0;
    for (int y=0;y<horizon-2;++y) for (int x=0;x<W;++x)
        if (std::hypot(x-sx,y-sy)>40) far=std::max(far,luma(lowFull,x,y));
    std::printf("brightest sky pixel beyond 40 px of the sun luma %.1f\n",far);
    check(far<252.f,"no second saturated sun away from the frame sun");

    // Smooth blend by sun height.
    double prev=skyDiff; bool monotonic=true;
    for (float y:{.2f,.25f,.3f}) {
        Shot s=shot(y);
        double d=meanDiff(g.draw(full,s.frame),g.draw(none,s.frame),0,horizon-4);
        std::printf("sun y=%.2f sky difference %.2f\n",y,d);
        monotonic=monotonic && d<=prev+.5 && d>0;
        prev=d;
    }
    check(monotonic,"golden contribution fades steadily from y=.17 to .325");

    // Graceful fallback.
    check(g.draw(partial,low.frame)==lowNone,"truncated layer falls back to the day sky");
    check(g.draw(corrupt,low.frame)==lowNone,"corrupt layer falls back to the day sky");
    setenv("PEARL_GOLDEN","0",1);
    check(g.draw(full,low.frame)==lowNone,"PEARL_GOLDEN=0 disables the layer");
    unsetenv("PEARL_GOLDEN");
    std::printf("GPU ms per frame (best of 12, %dx%d): golden %.3f fallback %.3f\n",W,H,msFull,msNone);
    std::printf("%s\n",failures?"twilight checks FAILED":"twilight checks passed");
    return failures?1:0;
    }
}
