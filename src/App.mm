#import <Cocoa/Cocoa.h>
#import <MetalKit/MetalKit.h>
#import <AVFoundation/AVFoundation.h>
#import <GameController/GameController.h>
#import <ImageIO/ImageIO.h>
#include "Pearl.hpp"
#include "World.hpp"
#include "Motion.hpp"
#include "Renderer.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
using namespace pearl;
namespace {
constexpr float pearlPi=3.14159265358979323846f, dt=1.f/120.f;
struct Spawn { Vec3 p; float yaw; std::string label; };
struct Options { int width=1280,height=720,frames=0,fps=30,seconds=10; bool demo=false,pose=false; Pose start; std::string shot,video; };
std::vector<Spawn> spawns(const std::string& path) {
 std::ifstream f(path); std::vector<Spawn> out; std::string line;
 while(std::getline(f,line)){ auto hash=line.find('#'); if(hash!=std::string::npos)line.resize(hash); std::istringstream s(line); Spawn p{}; float degrees; if(s>>p.p.x>>p.p.z>>degrees){p.yaw=degrees*pearlPi/180; std::getline(s,p.label); out.push_back(p);} } return out;
}
struct Engine {
 Scene scene; Fleet fleet; MapData map; Motion motion; Renderer renderer; std::vector<Spawn> locations; Options opt; float time=0,lookYaw=0,lookPitch=0; int camera=0; bool keys[256]{};
 bool init(id<MTLDevice> device,const std::string& res,Options o){ opt=o; map=loadMap(res+"/pearl.map"); if(map.ways.empty()){fprintf(stderr,"Cannot load map: %s/pearl.map\n",res.c_str());return false;}
  buildTerrain(scene,map); buildRoads(scene,map); buildDistricts(scene,map); buildLandmarks(scene,map); buildLandscape(scene,map); buildStreetLife(scene,map); buildVehicles(scene,fleet);
  motion.init(map); locations=spawns(res+"/spawns.txt"); Pose p=o.start; if(!o.pose){if(!locations.empty()){p.p=locations[0].p;p.yaw=locations[0].yaw;}else p=motion.spawnNear({0,0,0},0);} motion.reset(p.p,p.yaw);
  if(!renderer.init(device,MTLPixelFormatBGRA8Unorm_sRGB,res)){fprintf(stderr,"Renderer initialisation failed\n");return false;} renderer.upload(scene); return true;
 }
 void reset(){if(opt.pose)motion.reset(opt.start.p,opt.start.yaw);else if(!locations.empty())motion.reset(locations[0].p,locations[0].yaw);else {auto p=motion.spawnNear({0,0,0},0);motion.reset(p.p,p.yaw);}}
 void jump(int n){if(n>=0 && n<(int)locations.size())motion.reset(locations[n].p,locations[n].yaw);}
 void step(){ Controls c{}; if(opt.demo)c=motion.autopilot(); else {c.throttle=keys[13]||keys[126]; c.brake=keys[1]||keys[125]; c.turn=float(keys[2]||keys[124])-float(keys[0]||keys[123]); c.handbrake=keys[49]; c.reverse=keys[15];
  GCExtendedGamepad *g=GCController.controllers.firstObject.extendedGamepad; if(g){c.turn=std::clamp(c.turn+g.leftThumbstick.xAxis.value,-1.f,1.f); c.throttle=std::max(c.throttle,g.rightTrigger.value); c.brake=std::max(c.brake,g.leftTrigger.value); c.handbrake|=g.buttonA.pressed; c.reverse|=g.buttonB.pressed;}}
  motion.step(dt,c);time+=dt; }
 Frame frame(){ auto p=motion.player(); Frame f; f.time=time; float cy=std::cos(p.yaw),sy=std::sin(p.yaw); auto local=[&](Vec3 v){ // roll, pitch, yaw about vehicle axes
   float cr=std::cos(p.roll),sr=std::sin(p.roll),cp=std::cos(p.pitch),sp=std::sin(p.pitch);
   Vec3 r{v.x*cr-v.y*sr,v.x*sr+v.y*cr,v.z}; Vec3 q{r.x,r.y*cp-r.z*sp,r.y*sp+r.z*cp}; return Vec3{q.x*cy-q.z*sy,q.y,q.x*sy+q.z*cy}; };
  Vec3 offset=camera==0?Vec3{-.365f,1.635f,.08f}:camera==1?Vec3{0,3.4f,8.f}:Vec3{0,1.55f,-2.5f}; f.camera.p=p.p+local(offset);f.camera.yaw=p.yaw+lookYaw;f.camera.pitch=p.pitch+lookPitch+(camera==1?-.12f:0);f.camera.roll=p.roll;
  drawVehicles(f,fleet,p,motion.traffic(),camera==0); animateStreetLife(f,f.camera,time); return f; }
};
bool savePNG(id<MTLTexture> tex,const std::string& path){NSUInteger w=tex.width,h=tex.height;std::vector<uint8_t> bytes(w*h*4);[tex getBytes:bytes.data() bytesPerRow:w*4 fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0]; CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB); CGContextRef ctx=CGBitmapContextCreate(bytes.data(),w,h,8,w*4,cs,CGBitmapInfo(kCGBitmapByteOrder32Little)|CGBitmapInfo(kCGImageAlphaPremultipliedFirst)); CGImageRef image=ctx?CGBitmapContextCreateImage(ctx):nullptr; NSURL *url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]]; CGImageDestinationRef dest=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr); bool ok=dest&&image; if(ok){CGImageDestinationAddImage(dest,image,nullptr);ok=CGImageDestinationFinalize(dest);} if(dest)CFRelease(dest);if(image)CGImageRelease(image);if(ctx)CGContextRelease(ctx);CGColorSpaceRelease(cs);return ok;}
}
@interface AppDelegate : NSObject<NSApplicationDelegate>
@end
@implementation AppDelegate
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app {(void)app;return YES;}
@end
@interface PearlView : MTKView<MTKViewDelegate> { @public Engine *engine; double accumulated; CFTimeInterval last; }
@end
@implementation PearlView
-(BOOL)acceptsFirstResponder{return YES;}
-(void)keyDown:(NSEvent*)e {unsigned k=e.keyCode;if(k<256)engine->keys[k]=true;if(e.isARepeat)return; if(k==8)engine->camera=(engine->camera+1)%3; if(k==51)engine->reset(); if(k==18)engine->jump(0);if(k==19)engine->jump(1);if(k==20)engine->jump(2);if(k==21)engine->jump(3);if(k==23)engine->jump(4);if(k==22)engine->jump(5);if(k==26)engine->jump(6);if(k==28)engine->jump(7);if(k==25)engine->jump(8);}
-(void)keyUp:(NSEvent*)e {if(e.keyCode<256)engine->keys[e.keyCode]=false;}
-(void)mouseDragged:(NSEvent*)e {engine->lookYaw+=e.deltaX*.004f;engine->lookPitch=std::clamp(engine->lookPitch-float(e.deltaY)*.004f,-1.3f,1.3f);}
-(void)rightMouseDown:(NSEvent*)e {(void)e;engine->lookYaw=engine->lookPitch=0;}
-(void)mtkView:(MTKView*)view drawableSizeWillChange:(CGSize)size {(void)view;(void)size;}
-(void)drawInMTKView:(MTKView*)view { CFTimeInterval now=CACurrentMediaTime(); if(last==0)last=now; accumulated+=std::min(now-last,.1);last=now;while(accumulated>=dt){engine->step();accumulated-=dt;} id<CAMetalDrawable> d=view.currentDrawable;if(d)engine->renderer.draw(d.texture,engine->frame(),d); }
@end
static bool integer(const char *s,int &v){char *e;long n=strtol(s,&e,10);if(!*s||*e||n<=0||n>16384)return false;v=(int)n;return true;}
static bool number(const char*s,float&v){char*e;v=strtof(s,&e);return *s&&!*e&&std::isfinite(v);}
static bool parse(int argc,const char **argv,Options &o){for(int i=1;i<argc;i++){std::string a=argv[i];if(a=="--demo")o.demo=true;else if(a=="--pose"&&i+3<argc){o.pose=true;if(!number(argv[++i],o.start.p.x)||!number(argv[++i],o.start.p.z)||!number(argv[++i],o.start.yaw))return false;o.start.yaw*=pearlPi/180;}else if(a=="--size"&&i+2<argc){if(!integer(argv[++i],o.width)||!integer(argv[++i],o.height))return false;}else if(a=="--benchmark"&&i+1<argc){if(!integer(argv[++i],o.frames))return false;}else if(a=="--seconds"&&i+1<argc){if(!integer(argv[++i],o.seconds))return false;}else if(a=="--fps"&&i+1<argc){if(!integer(argv[++i],o.fps)||o.fps>120)return false;}else if(a=="--shot"&&i+1<argc)o.shot=argv[++i];else if(a=="--video"&&i+1<argc)o.video=argv[++i];else return false;}return true;}
static int offline(Engine& e,id<MTLDevice> device,const Options&o){
 MTLTextureDescriptor *td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB width:o.width height:o.height mipmapped:NO];td.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;td.storageMode=MTLStorageModeShared;id<MTLTexture> texture=[device newTextureWithDescriptor:td];if(!texture){fprintf(stderr,"Cannot create capture texture\n");return 1;}
 AVAssetWriter *writer=nil;AVAssetWriterInput *input=nil;AVAssetWriterInputPixelBufferAdaptor *adaptor=nil;NSError *error=nil;
 if(!o.video.empty()){NSURL *url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:o.video.c_str()]];writer=[[AVAssetWriter alloc] initWithURL:url fileType:AVFileTypeMPEG4 error:&error];if(!writer){fprintf(stderr,"Video writer: %s\n",error.localizedDescription.UTF8String);return 1;} NSDictionary *settings=@{AVVideoCodecKey:AVVideoCodecTypeH264,AVVideoWidthKey:@(o.width),AVVideoHeightKey:@(o.height)};input=[AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo outputSettings:settings];input.expectsMediaDataInRealTime=NO;adaptor=[AVAssetWriterInputPixelBufferAdaptor assetWriterInputPixelBufferAdaptorWithAssetWriterInput:input sourcePixelBufferAttributes:@{(__bridge NSString*)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA),(__bridge NSString*)kCVPixelBufferWidthKey:@(o.width),(__bridge NSString*)kCVPixelBufferHeightKey:@(o.height)}];if(![writer canAddInput:input]){fprintf(stderr,"Cannot configure video encoder\n");return 1;}[writer addInput:input];if(![writer startWriting]){fprintf(stderr,"Cannot start video encoder\n");return 1;}[writer startSessionAtSourceTime:kCMTimeZero]; }
 int total=writer?o.seconds*o.fps:(o.frames?o.frames:1);double sim=0;auto begin=std::chrono::steady_clock::now();
 for(int i=0;i<total;i++){ @autoreleasepool {while(sim+1e-9 < double(i)/o.fps){e.step();sim+=dt;}auto t=std::chrono::steady_clock::now();id<MTLCommandBuffer> cb=e.renderer.draw(texture,e.frame());if(!cb){fprintf(stderr,"Render failed\n");return 1;}[cb waitUntilCompleted];if(cb.status==MTLCommandBufferStatusError){fprintf(stderr,"GPU render failed\n");return 1;}if(!o.shot.empty()&&i==0&&!savePNG(texture,o.shot)){fprintf(stderr,"Cannot write screenshot\n");return 1;}
 if(writer){while(!input.readyForMoreMediaData && writer.status==AVAssetWriterStatusWriting)[NSThread sleepForTimeInterval:.002];if(writer.status!=AVAssetWriterStatusWriting){fprintf(stderr,"Video encoder failed\n");return 1;}CVPixelBufferRef pb=nullptr;if(CVPixelBufferPoolCreatePixelBuffer(kCFAllocatorDefault,adaptor.pixelBufferPool,&pb)!=kCVReturnSuccess){fprintf(stderr,"Cannot allocate video frame\n");return 1;}CVPixelBufferLockBaseAddress(pb,0);[texture getBytes:CVPixelBufferGetBaseAddress(pb) bytesPerRow:CVPixelBufferGetBytesPerRow(pb) fromRegion:MTLRegionMake2D(0,0,o.width,o.height) mipmapLevel:0];CVPixelBufferUnlockBaseAddress(pb,0);BOOL ok=[adaptor appendPixelBuffer:pb withPresentationTime:CMTimeMake(i,o.fps)];CVPixelBufferRelease(pb);if(!ok){fprintf(stderr,"Cannot encode frame\n");return 1;}}
 if(o.frames)fprintf(stderr,"frame %d %.3f ms\n",i,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count()); }}
 if(writer){[input markAsFinished];dispatch_semaphore_t done=dispatch_semaphore_create(0);[writer finishWritingWithCompletionHandler:^{dispatch_semaphore_signal(done);}];dispatch_semaphore_wait(done,DISPATCH_TIME_FOREVER);if(writer.status!=AVAssetWriterStatusCompleted){fprintf(stderr,"Video finalisation failed: %s\n",writer.error.localizedDescription.UTF8String);return 1;}} if(o.frames)fprintf(stderr,"total %.3f seconds\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count());return 0;}
int main(int argc,const char **argv){@autoreleasepool {Options o;if(!parse(argc,argv,o)){fprintf(stderr,"Usage: Pearl [--pose x z yaw-degrees] [--size W H] [--shot file.png] [--benchmark frames] [--demo] [--video file.mp4 --seconds N --fps N]\n");return 2;}id<MTLDevice> device=MTLCreateSystemDefaultDevice();if(!device){fprintf(stderr,"Metal unavailable\n");return 1;}std::string resources=NSBundle.mainBundle.resourcePath.UTF8String;Engine e;if(!e.init(device,resources,o))return 1;if(!o.shot.empty()||!o.video.empty()||o.frames)return offline(e,device,o);
 [NSApplication sharedApplication];AppDelegate *delegate=[AppDelegate new];NSApp.delegate=delegate;[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];NSWindow *window=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,o.width,o.height) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];window.title=@"The Pearl Qatar";window.contentAspectRatio=NSMakeSize(16,9);PearlView *view=[[PearlView alloc] initWithFrame:window.contentView.bounds device:device];view.colorPixelFormat=MTLPixelFormatBGRA8Unorm_sRGB;view.framebufferOnly=NO;view->engine=&e;view.delegate=view;view.preferredFramesPerSecond=60;window.contentView=view;[window makeFirstResponder:view];[window center];[window makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];[NSApp run];return 0;}}
