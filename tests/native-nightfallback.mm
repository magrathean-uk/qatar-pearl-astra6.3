// Reject just one creation call. The queue, shaders, resources, encoders and
// readback all come from the real Metal device, including under API validation.
#include "Renderer.hpp"
#include "DrivingLights.hpp"
#include "Geo.hpp"
#include "NightTypes.h"
#include <cstdio>
#include <cstdlib>

using namespace pearl;
using namespace pearl::render;
enum class Fault { None, Blockers, Stops, Night, Day, Empty };

@interface SetupDevice : NSObject
@property(nonatomic,strong) id<MTLDevice> gpu;
@property(nonatomic) Fault fault;
@property(nonatomic) int hits;
@end

@implementation SetupDevice
- (id)forwardingTargetForSelector:(SEL)selector { return self.gpu; }
- (id<MTLComputePipelineState>)newComputePipelineStateWithFunction:(id<MTLFunction>)fn
                                                             error:(NSError**)error {
    if (self.fault==Fault::Blockers && [fn.name isEqualToString:@"driveBlockers"]) {
        ++self.hits;
        if (error) *error=[NSError errorWithDomain:@"NightFixture" code:1 userInfo:nil];
        return nil;
    }
    return [self.gpu newComputePipelineStateWithFunction:fn error:error];
}
- (id<MTLRenderPipelineState>)newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor*)d
                                                             error:(NSError**)error {
    if ((self.fault==Fault::Night && [d.label isEqualToString:@"nightOcclusion"]) ||
        (self.fault==Fault::Day && [d.label isEqualToString:@"occlusion"])) {
        ++self.hits;
        if (error) *error=[NSError errorWithDomain:@"NightFixture" code:2 userInfo:nil];
        return nil;
    }
    return [self.gpu newRenderPipelineStateWithDescriptor:d error:error];
}
- (id<MTLBuffer>)newBufferWithLength:(NSUInteger)length options:(MTLResourceOptions)options {
    if (self.fault==Fault::Stops && length==DriveBlockBytes && options==MTLResourceStorageModePrivate) {
        ++self.hits;
        return nil;
    }
    return [self.gpu newBufferWithLength:length options:options];
}
- (id<MTLBuffer>)newBufferWithBytes:(const void*)data length:(NSUInteger)length options:(MTLResourceOptions)options {
    if (self.fault==Fault::Empty && length==sizeof(NightGrid)) {
        ++self.hits;
        return nil;
    }
    return [self.gpu newBufferWithBytes:data length:length options:options];
}
@end

namespace {
constexpr int W=320,H=180;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
struct Pixel { uint8_t b,g,r,a; bool operator==(const Pixel&) const = default; };
using Image=std::vector<Pixel>;

void require(bool ok,const char* message) {
    if (!ok) { std::fprintf(stderr,"Night fallback failed: %s\n",message); std::exit(1); }
}

Image draw(Renderer& renderer,id<MTLTexture> target,const Frame& frame) {
    @autoreleasepool {
        Image pixels(W*H);
        auto rect=MTLRegionMake2D(0,0,W,H);
        [target replaceRegion:rect mipmapLevel:0 withBytes:pixels.data() bytesPerRow:W*4];
        auto cmd=renderer.draw(target,frame);
        require(cmd!=nil,"encode");
        [cmd waitUntilCompleted];
        if (cmd.error) NSLog(@"%@",cmd.error);
        require(cmd.status==MTLCommandBufferStatusCompleted && !cmd.error,"GPU completion");
        [target getBytes:pixels.data() bytesPerRow:W*4 fromRegion:rect mipmapLevel:0];
        return pixels;
    }
}

Scene quay(Frame& frame) {
    Scene scene;
    Geo water,bank,mirror;
    water.quad({-32,-1.5f,1},{32,-1.5f,1},{32,-1.5f,-48},{-32,-1.5f,-48},{.1f,.4f,.5f},Water);
    scene.objects.push_back({scene.add(std::move(water.m))});
    bank.box({0,2,-16},{28,7,.4f},{.86f,.81f,.71f},Stucco);
    bank.box({-7,4.2f,-13},{.2f,.2f,.2f},{1,.93f,.74f},Lamp);
    bank.box({0,1.5f,10},{20,6,.2f},{.9f,.08f,.04f},Paint);
    scene.objects.push_back({scene.add(std::move(bank.m))});
    mirror.quadUV({-.645f,1.765f,-.92f},{-.085f,1.765f,-.92f},
                  {-.085f,1.965f,-.92f},{-.645f,1.965f,-.92f},{1,1,1},Chrome,2052,1,2053,0);
    frame.dynamic.push_back({scene.add(std::move(mirror.m)),{.365f,0,-.08f}});
    frame.camera.p={0,1.635f,0};
    frame.sun={.4f,.68f,.61f};
    frame.drivingLights.cars[0]=driveLight({},{.77f,1.06f,-2.45f},{.79f,1.08f,2.46f},false,1,1);
    frame.drivingLights.count=1;
    return scene;
}

void run(id<MTLDevice> gpu,id<MTLTexture> target,const char* dir,bool spatial) {
    std::vector<Image> day;
    for (auto fault:{Fault::None,Fault::Blockers,Fault::Stops,Fault::Night,Fault::Day,Fault::Empty}) @autoreleasepool {
        if (spatial && fault!=Fault::None && fault!=Fault::Stops) continue;
        auto setup=[SetupDevice new];
        setup.gpu=gpu;
        setup.fault=fault;
        bool control=fault==Fault::None;
        Renderer renderer;
        bool loaded=renderer.init(control ? gpu : (id<MTLDevice>)setup,format,dir);
        require(setup.hits==(control ? 0 : 1),"expected creation failure reached exactly once");
        if (fault==Fault::Day || fault==Fault::Empty) {
            require(!loaded,"required daylight resources must still fail init");
            continue;
        }
        require(loaded,"optional resource rejection prevented startup");
        Frame frame;
        Scene scene=quay(frame);
        // Start with a night request before upload, then switch repeatedly with
        // live driving lights. Preserve temporal history across rejected requests.
        frame.night=!control;
        auto sky=draw(renderer,target,frame);
        if (control) day.push_back(sky);
        else require(sky==day.front(),"pre-upload daylight sky");
        renderer.upload(scene);
        size_t step=0;
        for (bool request:{false,true,true,false,true,false}) {
            frame.night=!control && request;
            auto image=draw(renderer,target,frame);
            ++step;
            if (control) day.push_back(std::move(image));
            else require(image==day[step],"fallback changed daylight pixels or history");
        }
        if (!control) continue;
        const auto& first=day[1];
        auto rear=first[53*W+160];
        require(first[90*W+160].g>100 && first!=sky,"lit daytime quay");
        if (renderer.temporalWarmupFrames()>1) require(first!=day[2],"daylight history advances");
        if (!spatial) require(rear.r>rear.b+50,"red wall visible in the cabin mirror");
        frame.night=true;
        auto night=draw(renderer,target,frame);
        require(first[90*W+160].g>night[90*W+160].g+40,"normal night darkens the quay");
        frame.night=false;
        require(draw(renderer,target,frame)==first,"normal night to day resets history");
        frame.night=true;
        frame.drivingLights.count=0;
        auto unlit=draw(renderer,target,frame);
        require(night[102*W+160].g>unlit[102*W+160].g+20,"normal dipped beam reaches the wall");
        std::printf("%s: quay green day %d, night %d, dipped beam lift %d\n",
                    spatial ? "FXAA/chrome" : "Default",first[90*W+160].g,night[90*W+160].g,
                    night[102*W+160].g-unlit[102*W+160].g);
    }
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        require(argc==2,"expected fixture directory");
        for (auto key:{"PEARL_TAA","PEARL_OPTICS","PEARL_MIRRORS","PEARL_OPTICS_LIGHT"}) unsetenv(key);
        auto gpu=MTLCreateSystemDefaultDevice();
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:W height:H mipmapped:NO];
        d.usage=MTLTextureUsageRenderTarget;
        d.storageMode=MTLStorageModeShared;
        auto target=[gpu newTextureWithDescriptor:d];
        require(gpu && target,"Metal device and target");
        run(gpu,target,argv[1],false);
        setenv("PEARL_TAA","0",1);
        setenv("PEARL_OPTICS","0",1);
        setenv("PEARL_MIRRORS","0",1);
        run(gpu,target,argv[1],true);
        std::puts("Night fallback passed: healthy day/night, three optional faults, two required faults, FXAA and chrome");
    }
    return 0;
}
