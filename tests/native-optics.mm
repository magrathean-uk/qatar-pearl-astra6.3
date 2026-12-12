// Exercise the production Metal draw path on a small optical test chart.
// No island, app, asset pack, per-effect shader copies or portable test runner.
#include "Renderer.hpp"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace pearl;
namespace {
constexpr int width=1280, height=720;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
constexpr Vec3 seat{-.365f,1.635f,.08f};
using Image=std::vector<uint8_t>;
void check(bool ok,const char* why) {
    if (!ok) { std::fprintf(stderr,"optics failed: %s\n",why); std::exit(1); }
}
struct Rect { int left,top,right,bottom; };
struct Delta { double mean=0, signedMean=0; int peak=0; };
Delta compare(const Image& a,const Image& b,Rect region,int channel=-1) {
    Delta d;
    int n=0;
    for (int y=region.top;y<region.bottom;++y)
        for (int x=region.left;x<region.right;++x) for (int c=0;c<3;++c) {
            if (channel>=0 && channel!=c) continue;
            size_t i=(size_t(y)*width+x)*4+c;
            int diff=int(a[i])-int(b[i]);
            d.mean+=std::abs(diff);
            d.signedMean+=diff;
            d.peak=std::max(d.peak,std::abs(diff));
            ++n;
        }
    d.mean/=n;
    d.signedMean/=n;
    return d;
}
id<MTLTexture> target(id<MTLDevice> device,int w=width,int h=height) {
    auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:w height:h mipmapped:NO];
    td.storageMode=MTLStorageModeShared;
    td.usage=MTLTextureUsageRenderTarget;
    auto t=[device newTextureWithDescriptor:td];
    check(t!=nil,"target allocation");
    return t;
}
double draw(Renderer& r,id<MTLTexture> t,const Frame& f) {
    @autoreleasepool {
        auto cb=r.draw(t,f);
        check(cb!=nil,"encoding");
        [cb waitUntilCompleted];
        if (cb.error) NSLog(@"%@",cb.error);
        check(cb.status==MTLCommandBufferStatusCompleted,"GPU completion");
        return 1000.*(cb.GPUEndTime-cb.GPUStartTime);
    }
}
Image read(Renderer& r,id<MTLTexture> t,const Frame& f) {
    draw(r,t,f);
    Image data(width*height*4);
    [t getBytes:data.data() bytesPerRow:width*4 fromRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0];
    return data;
}
void save(const Image& data,const std::string& path) {
    auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto provider=CGDataProviderCreateWithData(nullptr,data.data(),data.size(),nullptr);
    auto image=CGImageCreate(width,height,8,32,width*4,space,
        uint32_t(kCGBitmapByteOrder32Little)|uint32_t(kCGImageAlphaPremultipliedFirst),
        provider,nullptr,false,kCGRenderingIntentDefault);
    auto url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]];
    auto dst=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    check(image && dst,"create chart image");
    CGImageDestinationAddImage(dst,image,nullptr);
    check(CGImageDestinationFinalize(dst),"save chart");
    CFRelease(dst);
    CGImageRelease(image);
    CGDataProviderRelease(provider);
    CGColorSpaceRelease(space);
}

// Focal length at the measured pose is exactly height pixels.
void panel(Mesh& mesh,Rect r,float z,float grey,Material mat,bool mirror=false) {
    uint32_t start=uint32_t(mesh.v.size());
    for (int k:{0,1,3,2}) {
        int u=k&1,v=k>>1;
        float x=(u ? r.right : r.left)-width*.5f, y=height*.5f-(v ? r.bottom : r.top);
        mesh.v.push_back({{x*z/height,y*z/height,-z},{0,0,1},(mirror ? 2052.f : 0.f)+u,
                          float(v),{grey,grey,grey},mat});
    }
    for (int k:{0,1,2,0,2,3}) mesh.i.push_back(start+k);
}
void bars(Mesh& m,Rect r,float z,bool vertical=true) {
    for (int j=0;j<(vertical ? r.right-r.left : r.bottom-r.top);j+=5) {
        Rect s=r;
        if (vertical) { s.left+=j; s.right=s.left+5; }
        else { s.top+=j; s.bottom=s.top+5; }
        panel(m,s,z,j%10 ? .14f : .61f,Tyre);
    }
}
struct Chart {
    Scene scene;
    Frame pose;
    Chart() {
        pose.time=1;
        pose.camera.fov=2*std::atan(.5f);
        pose.sun=unit({.52f,.42f,.86f});
        Mesh world,cabin,traffic;
        panel(world,{-60,-80,1240,810},100,.16f,Stucco);
        panel(world,{286,100,294,108},9,1,Lamp);
        // Aim the polished patch at the sun to exercise an actual glint.
        panel(world,{346,100,354,108},9,1,Chrome);
        Vec3 highlightNormal=unit(pose.sun+unit({290,-256,720}));
        for (size_t i=world.v.size()-4;i<world.v.size();++i) world.v[i].n=highlightNormal;
        panel(world,{426,72,490,136},9,1,Lamp);
        panel(world,{550,45,775,165},9,1,Stucco);
        // Static and animated surfaces sharing Lamp must not share a mask.
        panel(traffic,{96,96,112,112},7,1,Lamp);
        bars(world,{50,210,450,445},6);
        bars(world,{830,210,1230,445},78);
        bars(world,{50,465,450,565},6,false);
        panel(world,{520,210,640,445},6,.13f,Tyre);
        panel(world,{640,210,760,445},44,.66f,Tyre);
        panel(world,{520,465,640,565},6,.13f,Tyre);
        panel(world,{640,465,760,565},6,.66f,Tyre);
        panel(world,{1110,52,1126,152},9,1,Lamp);
        bars(traffic,{1126,52,1226,152},7);
        panel(world,{0,570,1240,660},8,1,Lamp);
        panel(cabin,{0,590,1280,735},1,.15f,Interior);
        bars(cabin,{350,590,550,720},.7f);
        panel(cabin,{660,590,965,715},.9f,.17f,Paint);
        panel(cabin,{866,50,1066,150},.8f,.3f,Chrome,true);
        for (auto& v:cabin.v) v.p+=seat;
        scene.objects.push_back({scene.add(std::move(world))});
        pose.dynamic={{scene.add(std::move(cabin)),-seat},{scene.add(std::move(traffic))}};
    }
};
enum Setting { Off, Shutter, Light, Both, Neither };
void setup(Renderer& renderer,id<MTLDevice> device,const char* path,const Chart& chart,
           Setting setting,bool taa=true,bool mirrors=true) {
    auto option=[](const char* key,bool enabled) {
        if (enabled) unsetenv(key); else setenv(key,"0",1);
    };
    option("PEARL_OPTICS",setting!=Off);
    option("PEARL_OPTICS_LIGHT",setting!=Shutter && setting!=Neither);
    option("PEARL_OPTICS_SHUTTER",setting!=Light && setting!=Neither);
    option("PEARL_TAA",taa);
    option("PEARL_MIRRORS",mirrors);
    check(renderer.init(device,format,path),"renderer initialisation");
    renderer.upload(chart.scene);
}
Image pair(Renderer& r,id<MTLTexture> t,const Frame& before,const Frame& now) {
    r.resetTemporalHistory();
    draw(r,t,before);
    return read(r,t,now);
}
Frame prior(Frame now,float yaw=0,float dz=0,float dt=1.f/60) {
    now.time-=dt;
    now.camera.yaw=yaw;
    now.camera.p.z=dz;
    return now;
}
void lightChecks(id<MTLDevice> device,const char* path,const Chart& chart) {
    Renderer off,light,both;
    setup(off,device,path,chart,Off);
    setup(light,device,path,chart,Light);
    setup(both,device,path,chart,Both);
    auto t=target(device);
    const Frame& f=chart.pose;
    auto original=read(off,t,f), glow=read(light,t,f);
    check(read(both,t,f)==glow,"first draw has shutter");
    Rect core{295,101,298,107};
    auto small=compare(glow,original,core);
    auto glint=compare(glow,original,{355,101,358,107});
    auto wide=compare(glow,original,{505,80,513,128});
    auto close=compare(glow,original,{491,80,495,128});
    auto far=compare(glow,original,{150,80,215,140});
    auto wall=compare(glow,original,{565,60,760,150});
    auto dynamic=compare(glow,original,{93,93,115,115});
    auto sky=compare(glow,original,{1236,310,1240,370});
    std::printf("light /255 small=%.2f glint=%.2f short=%.2f wide=%.2f sky=%.2f far=%d wall=%d dynamic=%d\n",
                small.signedMean,glint.signedMean,close.mean,wide.mean,sky.mean,far.peak,wall.peak,dynamic.peak);
    check(small.signedMean>1 && small.peak<22,"small highlight spill");
    check(glint.signedMean>1,"reflector spill");
    check(compare(glow,original,core,2).signedMean>compare(glow,original,core,0).signedMean,
          "warm short scale");
    check(wide.signedMean>.25 && close.signedMean>wide.signedMean*2,"two local scales");
    check(sky.signedMean>.25,"sky response");
    check(!far.peak && !dynamic.peak && wall.peak<=1,"remote black, moving emitters or white wall");
    auto motion=prior(f,-.028f);
    auto a=pair(both,t,motion,f), b=pair(off,t,motion,f);
    save(b,std::string(path)+"/off.png");
    save(a,std::string(path)+"/on.png");
    if (auto old=std::getenv("PEARL_OPTICS_REFERENCE")) {
        // Optional directory containing the original shader library alone.
        Renderer legacy;
        setup(legacy,device,old,chart,Off);
        auto oldImage=pair(legacy,t,motion,f);
        auto diff=compare(b,oldImage,{0,0,width,height});
        std::printf("master off vs original mean=%.8f peak=%d/255\n",diff.mean,diff.peak);
        check(!diff.peak,"original shader comparison");
        setup(legacy,device,old,chart,Both);
        check(pair(legacy,t,motion,f)==oldImage,"missing shader fallback");
    }
    check(!compare(a,b,{0,590,1280,720}).peak,"cockpit, wheel or bonnet changed");
    check(!compare(a,b,{866,50,1066,150}).peak,"mirror changed");
    check(!compare(a,b,{1126,52,1226,152}).peak,"distant moving foreground changed");
    check(compare(a,b,{80,245,420,410}).mean>1,"combined shutter inactive");
    setup(light,device,path,chart,Off,true,false);
    auto chrome=pair(light,t,motion,f);
    check(compare(b,chrome,{875,62,1050,140}).mean>3,"test mirror was not live");
    std::puts("cockpit, wheel, bonnet, active mirror and dynamic target identical to off");
}

void shutterChecks(id<MTLDevice> device,const char* path,const Chart& chart,bool taa) {
    Renderer off,shutter;
    setup(off,device,path,chart,Off,taa);
    setup(shutter,device,path,chart,Shutter,taa);
    auto t=target(device);
    const Frame& f=chart.pose;
    auto sharp=[&](const Frame& frame,const char* what) {
        auto a=read(off,t,frame), b=read(shutter,t,frame);
        check(a==b,what);
    };
    for (unsigned i=0;i<off.temporalWarmupFrames();++i) sharp(f,"first draw or warmup");
    for (int i=1;i<=8;++i) sharp(prior(f,0,0,-i/60.f),"stationary jitter");
    auto noStreak=[&](Frame prev,const char* what) {
        auto a=pair(off,t,prev,f), b=pair(shutter,t,prev,f);
        check(a==b,what);
    };
    noStreak(prior(f,-.025f,0,0),"zero delta");
    noStreak(prior(f,-.025f,0,-.016f),"time reversal");
    noStreak(prior(f,-.025f,0,.2f),"stalled time");
    noStreak(prior(f,-.4f),"camera turn cut");
    noStreak(prior(f,0,2),"camera translation cut");
    Rect near{80,245,420,410}, far{860,245,1200,410};
    auto travel=prior(f,0,.24f);
    auto forward=pair(shutter,t,travel,f), reference=pair(off,t,travel,f);
    auto nearChange=compare(forward,reference,near), farChange=compare(forward,reference,far);
    auto pan=prior(f,-.028f);
    auto turn=pair(shutter,t,pan,f), fixed=pair(off,t,pan,f);
    auto left=compare(turn,fixed,near), right=compare(turn,fixed,far);
    auto transverse=compare(turn,fixed,{80,475,420,555});
    auto broken=compare(turn,fixed,{638,250,642,400});
    auto unbroken=compare(turn,fixed,{638,475,642,555});
    std::printf("TAA %d /255 translation near=%.2f far=%.2f turn near=%.2f far=%.2f transverse=%.2f "
                "depth edge=%.2f continuous=%.2f\n",taa,nearChange.mean,farChange.mean,left.mean,
                right.mean,transverse.mean,broken.mean,unbroken.mean);
    check(nearChange.mean>3 && !farChange.peak,"translation parallax");
    check(left.mean>3 && right.mean>3 && transverse.mean<left.mean*.35,"directional rotation");
    check(broken.mean<1 && unbroken.mean>4,"depth rejection");
    check(!compare(turn,fixed,{0,590,1280,720}).peak &&
          !compare(turn,fixed,{1126,52,1226,152}).peak,"shutter escaped motion mask");
    sharp(prior(f,0,0,-1.f/60),"stopped after pan, blurred history");
    off.resetTemporalHistory();
    shutter.resetTemporalHistory();
    sharp(pan,"explicit reset");
    auto other=target(device,401,225);
    draw(shutter,other,pan);
    draw(off,other,pan);
    sharp(f,"resize");
    if (!taa) {
        auto fast=pair(shutter,t,prior(f,-.012f),f);
        auto slow=pair(shutter,t,prior(f,-.024f,0,1.f/30),f);
        auto rate60=compare(fast,fixed,near).mean, rate30=compare(slow,fixed,near).mean;
        std::printf("matched yaw rate /255 60 Hz=%.2f 30 Hz=%.2f\n",rate60,rate30);
        check(rate60>1 && std::abs(rate60-rate30)<.1*rate60,"exposure across frame rates");
    }
    setup(shutter,device,path,chart,Neither,taa);
    check(pair(shutter,t,pan,f)==fixed,"both components disabled vs master off");
}

void timing(id<MTLDevice> device,const char* path,const Chart& chart,int w,int h) {
    Renderer off,on;
    setup(off,device,path,chart,Off);
    setup(on,device,path,chart,Both);
    auto t=target(device,w,h);
    struct Samples { std::array<double,9> base{}, lens{}, delta{}; };
    Samples drive,glance;
    Frame frame=chart.pose;
    frame.camera.yaw=-.36f;
    frame.camera.p.z=3.92f;
    // Match the renderer's three slots. Measure the whole GPU interval so
    // overlapping command buffers do not count the same time twice.
    std::array<Frame,3> burst;
    auto measure=[&](Renderer& renderer) {
        id<MTLCommandBuffer> buffers[3];
        for (size_t j=0;j<burst.size();++j) {
            buffers[j]=renderer.draw(t,burst[j]);
            check(buffers[j]!=nil,"timing draw");
        }
        for (auto cb:buffers) {
            [cb waitUntilCompleted];
            check(cb.status==MTLCommandBufferStatusCompleted,"timing GPU completion");
        }
        return 1000.*(buffers[burst.size()-1].GPUEndTime-buffers[0].GPUStartTime)/burst.size();
    };
    // Interleave both kinds of motion at the same resolution to share the
    // same GPU warm-up and vary which renderer submits first within a pair.
    for (int i=-3;i<int(drive.delta.size());++i) for (bool pan:{false,true}) {
        for (auto& pose:burst) {
            frame.time+=1.f/60;
            frame.camera.yaw+=pan ? .018f : .002f;
            frame.camera.p.z-=pan ? .048f : .17f;
            // Keep the driver's eye in the same cabin throughout the run.
            auto& car=frame.dynamic[0];
            car.yaw=frame.camera.yaw;
            car.p=frame.camera.p-right(car.yaw)*seat.x-Vec3{0,seat.y,0}+forward(car.yaw)*seat.z;
            pose=frame;
        }
        double a=measure(i%2 ? on : off);
        double b=measure(i%2 ? off : on);
        if (i<0) continue;
        auto& s=pan ? glance : drive;
        s.base[i]=i%2 ? b : a;
        s.lens[i]=i%2 ? a : b;
        s.delta[i]=s.lens[i]-s.base[i];
    }
    for (bool pan:{false,true}) {
        auto& s=pan ? glance : drive;
        for (auto p:{&s.base,&s.lens,&s.delta}) std::sort(p->begin(),p->end());
        std::printf("synthetic %s %dx%d GPU ms/frame (%zu paired bursts) median off=%.3f on=%.3f "
                    "paired delta=%.3f IQR=[%.3f,%.3f]\n",pan ? "pan" : "drive",w,h,s.delta.size(),
                    s.base[4],s.lens[4],s.delta[4],s.delta[2],s.delta[6]);
    }
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        check(argc==2,"supply built metallib directory");
        auto device=MTLCreateSystemDefaultDevice();
        check(device!=nil,"Metal device");
        std::printf("Optics on %s\n",device.name.UTF8String);
        Chart chart;
        @autoreleasepool { lightChecks(device,argv[1],chart); }
        @autoreleasepool { shutterChecks(device,argv[1],chart,true); }
        @autoreleasepool { shutterChecks(device,argv[1],chart,false); }
        if (!std::getenv("PEARL_OPTICS_QUICK")) {
            @autoreleasepool { timing(device,argv[1],chart,2560,1440); }
            @autoreleasepool { timing(device,argv[1],chart,3840,2160); }
        }
    }
}
