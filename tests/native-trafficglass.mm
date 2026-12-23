// Background traffic glass in a headless daylight scene (docs/TrafficGlass.md). Draws real fleet meshes through the
// actual vertex, material and reflection passes without the app, island or asset pack.
// Usage: native-trafficglass <resourceDir with Pearl.metallib> <outDir> [lc]
//   default: traffic styles, parked against moving, tagged against untagged glass, with checks
//   lc:      the LC300 alone; writes raw frames so the script can prove its pixels are unchanged
#include "Renderer.hpp"
#include "RenderScene.hpp"
#include "Vehicles.hpp"
#include "TrafficGlass.metal.h"
#import <ImageIO/ImageIO.h>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace pearl;
namespace {
constexpr int width=960,height=400;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
constexpr float driverStep=3;        // levels by which the driver darkens the seat and the far windows behind him
constexpr size_t cabinPixels=200;    // of 384,000; the smallest view of the openings covers several thousand
struct Pixel { uint8_t b,g,r,a; };
using Image=std::vector<Pixel>;
int failures=0;
void check(bool ok,const char* what,const std::string& where) {
    if (!ok) { std::fprintf(stderr,"Traffic glass failed: %s (%s)\n",what,where.c_str()); ++failures; }
}
void fatal(bool ok,const char* what) { if (!ok) { std::fprintf(stderr,"Traffic glass fatal: %s\n",what); std::exit(1); } }
void save(const Image& data,const std::string& file) {
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto provider=CGDataProviderCreateWithData(nullptr,data.data(),data.size()*4,nullptr);
    auto image=CGImageCreate(width,height,8,32,width*4,cs,
        uint32_t(kCGBitmapByteOrder32Little)|uint32_t(kCGImageAlphaPremultipliedFirst),
        provider,nullptr,false,kCGRenderingIntentDefault);
    auto url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:file.c_str()]];
    auto dst=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    fatal(image && dst,"create PNG");
    CGImageDestinationAddImage(dst,image,nullptr);
    fatal(CGImageDestinationFinalize(dst),"save PNG");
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
    Fixture(const char* resources,const char* dir,uint32_t style):out(dir) {
        auto device=MTLCreateSystemDefaultDevice();
        fatal(device && renderer.init(device,format,resources),"Metal initialisation");
        auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:width height:height mipmapped:NO];
        td.storageMode=MTLStorageModeShared;
        td.usage=MTLTextureUsageRenderTarget;
        target=[device newTextureWithDescriptor:td];
        fatal(target!=nil,"render target");
        auto car=vehicles::buildCar(style);
        trim.mesh=scene.add(std::move(car.parked));
        trim.p={-1871,3,542}; trim.yaw=.77f; trim.roll=-.012f; trim.pitch=.02f;
        basis=render::rotation(trim.yaw,trim.pitch,trim.roll);
        Instance paint=trim;
        paint.mesh=scene.add(std::move(car.paint));
        paint.tint=style==0 ? Color{.097f,.174f,.337f} : Color{.93f,.93f,.91f};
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
    Image draw(const Shot& shot,bool moving,const std::string& tag) {
        Frame f=camera(shot);
        // Same mesh and pose in both draws. Only the instance list changes.
        scene.objects.resize(1);
        if (moving) f.dynamic.push_back(trim); else scene.objects.push_back(trim);
        renderer.upload(scene);
        auto cb=renderer.draw(target,f);
        fatal(cb!=nil,"encode");
        [cb waitUntilCompleted];
        fatal(cb.status==MTLCommandBufferStatusCompleted,"draw");
        Image data(width*height);
        [target getBytes:data.data() bytesPerRow:width*4 fromRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0];
        save(data,out+"/"+tag+".png");
        return data;
    }
    float sample(const Image& image,const Shot& shot,Vec3 p) const {
        render::View v(camera(shot),width,height);
        Vec3 d=world(p)-v.eye;
        float scale=.5f*height/(v.data.up.w*dot(d,v.front));
        int x=int(.5f*width+scale*dot(d,v.rightAxis)), y=int(.5f*height-scale*dot(d,v.upAxis));
        fatal(x>=2 && x<width-2 && y>=2 && y<height-2,"sample in frame");
        float sum=0;
        for (int j=y-2;j<=y+2;++j) for (int i=x-2;i<=x+2;++i) sum+=image[j*width+i].g;
        return sum/25;
    }
    // The largest darkening over the driver's head. A pillar or the cabin mirror can hide part of it from outside.
    float driverIn(const Image& parked, const Image& moving, const Shot& shot, Vec3 head) const {
        float most=-255;
        for (float x:{-.05f,0.f,.05f}) for (float y:{-.06f,0.f,.06f}) {
            Vec3 p=head+Vec3{x,y,0};
            most=std::max(most,sample(parked,shot,p)-sample(moving,shot,p));
        }
        return most;
    }
};
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        fatal(argc>=3,"usage: native-trafficglass resources out [lc]");
        if (argc==4 && std::string(argv[3])=="lc") {
            Fixture lc(argv[1],argv[2],1);
            const Shot shots[]={{"lc-front",{0,1.65f,-6.8f},{0,1.59f,0},.16f},{"lc-side",{-5.f,1.60f,.18f},{0,1.58f,.58f},.305f}};
            for (const Shot& s:shots) for (int moving=0;moving<2;++moving) {
                std::string tag=std::string(s.name)+(moving ? "-traffic" : "-parked");
                Image im=lc.draw(s,moving,tag);
                FILE* f=std::fopen((std::string(argv[2])+"/"+tag+".raw").c_str(),"wb");
                fatal(f,"raw"); std::fwrite(im.data(),4,im.size(),f); std::fclose(f);
            }
            std::puts("LC300 frames written");
            return 0;
        }
        const uint32_t styles[]={0,2,3,4,5,6,7};
        for (uint32_t style:styles) {
            Fixture fx(argv[1],argv[2],style);
            const float* k=traffic::kCabins[style];
            const float belt=k[0],roof=k[1],hw=k[2],zH=k[4],zB=k[7],zF=k[9],head=k[12];
            const float xs=.43f*hw;
            const float L=vehicles::spec(style).L;
            const Shot shots[]={
                {"side",{-6.5f,1.55f,zF-.1f},{0,belt+.15f,zF-.1f},.42f},
                // Far enough forward that no A pillar or wing mirror stands before the driver in any style.
                {"quarter",{-3.0f,1.6f,-6.4f},{0,belt+.1f,0},.40f},
                {"rear",{-1.2f,1.7f,.5f*L+6.5f},{0,belt+.1f,0},.36f},
                {"front",{.6f,1.55f,-.5f*L-6.0f},{0,belt+.1f,0},.36f},
                {"street",{-9.f,1.62f,-14.f},{0,belt,0},.26f},
            };
            std::string name=vehicles::spec(style).name;
            const Vec3 driver={-xs,head+.035f,zF-.15f};
            std::vector<Image> cabins;
            for (const Shot& s:shots) {
                std::string where=name+"-"+s.name;
                Image parked=fx.draw(s,false,where+"-parked"), moving=fx.draw(s,true,where+"-traffic");
                auto at=[&](const Image& im,Vec3 p) { return fx.sample(im,s,p); };
                const std::string view=s.name;
                if (view=="front" || view=="quarter") {
                    float face=fx.driverIn(parked,moving,s,driver);
                    std::printf("%s driver %.1f\n",where.c_str(),face);
                    check(face>driverStep,"driver only in moving cars",where);
                }
                if (view=="front") {
                    Vec3 rest={xs,head,zF+.012f};
                    check(std::fabs(at(parked,rest)-at(moving,rest))<3,"passenger headrest changed with occupancy",where);
                }
                if (view=="side") {
                    float face=at(parked,driver)-at(moving,driver);
                    std::printf("%s driver %.1f\n",where.c_str(),face);
                    check(face>driverStep,"driver only in moving cars",where);
                    Vec3 seat={xs,head-.30f,zF};
                    check(std::fabs(at(parked,seat)-at(moving,seat))<3,"far seat changed with occupancy",where);
                    // The near headrest stands against the far window: open glass above it is brighter.
                    Vec3 rest={-xs,head,zF+.02f}, above={-xs,std::min(head+.15f,roof-.05f),zF+.02f};
                    float contrast=at(parked,above)-at(parked,rest);
                    std::printf("%s headrest contrast %.1f\n",where.c_str(),contrast);
                    check(contrast>3,"headrest readable against the far window",where);
                }
                cabins.push_back(std::move(parked));
            }
            // Untagged control: the same panes without the reserved UVs stay flat dark glass.
            Shot side=shots[0];
            for (auto& v:fx.scene.meshes[fx.trim.mesh].v)
                if (v.mat==Glass && v.u>=traffic::kTagBase && v.u<=traffic::kTagEnd) v.u=.5f;
            // From every direction a car with cabins must differ from one without.
            std::vector<Image> flat;
            for (size_t i=0;i<cabins.size();++i) {
                const std::string where=name+"-"+shots[i].name;
                flat.push_back(fx.draw(shots[i],false,where+"-untagged"));
                size_t changed=0;
                for (size_t k=0;k<flat[i].size();++k) changed+=std::abs(int(cabins[i][k].g)-int(flat[i][k].g))>4;
                std::printf("%s cabin pixels %zu\n",where.c_str(),changed);
                check(changed>=cabinPixels,"cabin missing behind the glass",where);
            }
            const Image &tagged=cabins[0], &plain=flat[0];
            Vec3 window={0,.5f*(belt+roof),.5f*(std::max(zH,zB-.5f)+zB)};
            if (style==2) window={0,.5f*(belt+roof),-1.0f};
            float gain=fx.sample(tagged,side,window)-fx.sample(plain,side,window);
            std::printf("%s cabin over flat glass %.1f\n",name.c_str(),gain);
            check(gain>4,"cabin visible through the near pane",name);
        }
        if (failures) { std::fprintf(stderr,"%d traffic glass checks failed\n",failures); return 1; }
        std::puts("Traffic glass passed");
    }
}
