// One LC in a headless daylight scene. Exercise the actual vertex, material
// and reflection passes without the app, island, asset pack or extra shaders.
#include "Renderer.hpp"
#include "RenderScene.hpp"
#include "Vehicles.hpp"
#import <ImageIO/ImageIO.h>
#include <cstdio>
#include <cstdlib>
#include <string_view>

using namespace pearl;
namespace {
constexpr int width=960,height=352;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
struct Pixel { uint8_t b,g,r,a; };
using Image=std::vector<Pixel>;
void check(bool ok,const char* reason) {
    if (!ok) { std::fprintf(stderr,"Passenger glass failed: %s\n",reason); std::exit(1); }
}
void save(const Image& data,const std::string& file) {
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto provider=CGDataProviderCreateWithData(nullptr,data.data(),data.size()*4,nullptr);
    auto image=CGImageCreate(width,height,8,32,width*4,cs,
        uint32_t(kCGBitmapByteOrder32Little)|uint32_t(kCGImageAlphaPremultipliedFirst),
        provider,nullptr,false,kCGRenderingIntentDefault);
    auto url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:file.c_str()]];
    auto dst=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    check(image && dst,"create PNG");
    CGImageDestinationAddImage(dst,image,nullptr);
    check(CGImageDestinationFinalize(dst),"save PNG");
    CFRelease(dst); CGImageRelease(image); CGDataProviderRelease(provider); CGColorSpaceRelease(cs);
}

struct Shot { const char* name; Vec3 eye,aim; float fov; };
struct Fixture {
    Renderer renderer;
    id<MTLTexture> target;
    Scene scene;
    Instance trim;
    render::Basis basis;
    std::string out;
    Fixture(const char* path):out(path) {
        auto device=MTLCreateSystemDefaultDevice();
        check(device && renderer.init(device,format,path),"Metal initialisation");
        auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
                width:width height:height mipmapped:NO];
        td.storageMode=MTLStorageModeShared;
        td.usage=MTLTextureUsageRenderTarget;
        target=[device newTextureWithDescriptor:td];
        check(target!=nil,"render target");
        auto lc=vehicles::buildCar(1);
        trim.mesh=scene.add(std::move(lc.parked));
        trim.p={-1871,3,542}; trim.yaw=.77f; trim.roll=-.042f; trim.pitch=.064f;
        basis=render::rotation(trim.yaw,trim.pitch,trim.roll);
        Instance paint=trim;
        paint.mesh=scene.add(std::move(lc.paint));
        paint.tint={.93f,.93f,.91f};
        scene.objects={paint};
    }
    Vec3 world(Vec3 p) const { return trim.p+basis*p; }
    Frame camera(const Shot& s) const {
        Frame f;
        Vec3 d=basis*(s.aim-s.eye);
        f.camera={world(s.eye),std::atan2(d.x,-d.z),std::atan2(d.y,std::hypot(d.x,d.z)),0,s.fov};
        f.sun=basis*unit({.77f,.45f,.38f});
        return f;
    }
    Image draw(const Shot& shot,bool occupied) {
        Frame f=camera(shot);
        // Keep *exactly* the same mesh and pose in both draws. Only the
        // renderer's classification of the instance changes.
        scene.objects.resize(1);
        if (occupied) f.dynamic.push_back(trim);
        else scene.objects.push_back(trim);
        renderer.upload(scene);
        auto cb=renderer.draw(target,f);
        check(cb!=nil,"encode");
        [cb waitUntilCompleted];
        if (cb.error) NSLog(@"%@",cb.error);
        check(cb.status==MTLCommandBufferStatusCompleted,"draw");
        Image data(width*height);
        [target getBytes:data.data() bytesPerRow:width*4
              fromRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0];
        save(data,out+"/"+shot.name+(occupied ? "-traffic.png" : "-parked.png"));
        return data;
    }
    float sample(const Image& image,const Shot& shot,Vec3 p) const {
        render::View v(camera(shot),width,height);
        Vec3 d=world(p)-v.eye;
        float scale=.5f*height/(v.data.up.w*dot(d,v.front));
        int x=int(.5f*width+scale*dot(d,v.rightAxis)), y=int(.5f*height-scale*dot(d,v.upAxis));
        check(x>=3 && x<width-3 && y>=3 && y<height-3,"sample in frame");
        float sum=0;
        for (int j=y-3;j<=y+3;++j) for (int i=x-3;i<=x+3;++i)
            sum+=image[j*width+i].g;
        return sum/49;
    }
};
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        check(argc==2,"missing output directory");
        Fixture fixture(argv[1]);
        const Shot views[]={
            {"front",{0,1.65f,-6.8f},{0,1.59f,0},.16f},
            {"left",{-2.3f,1.76f,-5.7f},{0,1.58f,.45f},.235f},
            {"right",{3.7f,1.55f,-5.2f},{0,1.58f,.45f},.235f},
            {"side",{-5.f,1.60f,.18f},{0,1.58f,.58f},.305f},
            {"rear",{0,1.74f,7.8f},{0,1.58f,1.65f},.165f},
            {"low",{2.55f,1.04f,-6.35f},{0,1.58f,.45f},.225f},
            {"distant",{0,2.24f,-112.f},{0,1.58f,.45f},.09f},
        };
        constexpr Vec3 head={-.365f,1.632f,.144f};
        for (const Shot& s:views) {
            std::string_view name=s.name;
            auto empty=fixture.draw(s,false),driver=fixture.draw(s,true);
            auto brightness=[&](Vec3 p) {return fixture.sample(empty,s,p);};
            auto delta=[&](Vec3 p) {return brightness(p)-fixture.sample(driver,s,p);};
            float face=delta(head),glass=delta({head.x,head.y,-.62f});
            std::printf("%s parked minus traffic, projected head %.1f, pane %.1f\n",s.name,face,glass);
            if (name=="rear" || name=="distant")
                check(std::abs(face)<2,"driver behind restraints or beyond detail range");
            else check(face>6,"driver only in dynamic trim");
            check(std::abs(delta({.365f,1.58f,.41f}))<2,"passenger seat changed with occupancy");
            if (name=="left" || name=="right")
                check(std::abs(glass)<2,"driver stuck to windscreen instead of moving in projection");
            if (name=="front") {
                float gap=brightness({.12f,1.625f,.41f});
                check(gap>brightness({.365f,1.58f,.41f})+4,"front headrest missing");
                check(gap>brightness({.026f,1.765f,-.274f})+10,"cabin mirror missing");
            }
            if (name=="side") {
                float door=brightness({0,1.62f,-.17f}),row=brightness({0,1.62f,.83f});
                check(door>row+16 && row>brightness({0,1.62f,1.55f})+3,"side tint or bowed pane");
            }
            if (name=="rear")
                check(brightness({.162f,1.57f,1.55f})>brightness({0,1.51f,1.55f})+10,"rear bench");
        }
        // Move every tagged opening into the gap between reserved UV ranges.
        // Ordinary Glass must still use the same path for both instance lists.
        for (auto& v:fixture.scene.meshes[fixture.trim.mesh].v)
            if (v.mat==Glass && v.u>=1024 && v.u<=1029) v.u=1025.5f;
        Shot control=views[0];
        control.name="unmarked";
        auto a=fixture.draw(control,false),b=fixture.draw(control,true);
        check(std::abs(fixture.sample(a,control,head)-fixture.sample(b,control,head))<2,
              "unmarked glass received a driver");
        std::puts("Passenger glass passed");
    }
}
