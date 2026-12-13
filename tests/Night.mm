// Tiny map-free night regressions. BGRA readback is always the final display
// image, including SSAO, develop, TAA, mirrors and the real Metal optics.
#include "Renderer.hpp"
#include "Geo.hpp"
#include "NightMetal.hpp"
#include "SignsAtlas.hpp"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>

using namespace pearl;
namespace {
constexpr int W=640, H=360;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
constexpr Vec3 origin{-719.25f,0,313.5f};
constexpr float eye=1.635f, fov=.94f;
constexpr Color cream{.86f,.81f,.71f}, warm{1,.93f,.74f};
using Image=std::vector<uint8_t>;
int failures=0;

void require(bool ok, const char* why) {
    if (!ok) { std::fprintf(stderr,"Night fixture failed: %s\n",why); std::exit(2); }
}
void check(bool ok, const char* why) {
    std::printf("%s %s\n",ok ? "ok  " : "FAIL",why);
    failures+=!ok;
}
void save(const Image& image, const std::string& path) {
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto ctx=CGBitmapContextCreate(const_cast<uint8_t*>(image.data()),W,H,8,W*4,cs,
        uint32_t(kCGImageAlphaPremultipliedFirst)|uint32_t(kCGBitmapByteOrder32Little));
    auto img=CGBitmapContextCreateImage(ctx);
    auto url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]];
    auto file=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    require(file && img,"create PNG");
    CGImageDestinationAddImage(file,img,nullptr);
    require(CGImageDestinationFinalize(file),"write PNG");
    CFRelease(file); CGImageRelease(img); CGContextRelease(ctx); CGColorSpaceRelease(cs);
}

struct Rig {
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    id<MTLTexture> target;
    Renderer renderer;
    explicit Rig(const std::string& dir) {
        auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:W height:H mipmapped:NO];
        td.storageMode=MTLStorageModeShared;
        td.usage=MTLTextureUsageRenderTarget;
        target=[device newTextureWithDescriptor:td];
        require(device && target && renderer.init(device,format,dir),"initialise Metal");
    }
    Image draw(const Frame& f) {
        @autoreleasepool {
            auto cmd=renderer.draw(target,f);
            require(cmd!=nil,"encode");
            [cmd waitUntilCompleted];
            if (cmd.error) NSLog(@"%@",cmd.error);
            require(cmd.status==MTLCommandBufferStatusCompleted,"GPU completion");
            Image image(W*H*4);
            [target getBytes:image.data() bytesPerRow:W*4 fromRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0];
            return image;
        }
    }
};

float luma(Vec3 c) { return dot(c,{.2126f,.7152f,.0722f}); }
Vec3 mean(const Image& a, int x0, int y0, int x1, int y1) {
    require(x0>=0 && x1<=W && x1>x0 && y0>=0 && y1<=H && y1>y0,"sample inside frame");
    Vec3 sum;
    for (int y=y0;y<y1;++y) for (int x=x0;x<x1;++x) {
        auto p=&a[(y*W+x)*4];
        sum+={float(p[2]),float(p[1]),float(p[0])};
    }
    return sum/float((x1-x0)*(y1-y0));
}
// Local coordinates, level camera looking along -z.
Vec3 sample(const Image& a, Vec3 p, int radius=2) {
    float scale=-H/(2*p.z*std::tan(.5f*fov));
    int x=int(W*.5f+scale*p.x), y=int(H*.5f-scale*(p.y-eye));
    return mean(a,x-radius,y-radius,x+radius+1,y+radius+1);
}
Frame driver() {
    Frame f;
    f.camera={origin+Vec3{0,eye,0},0,0,0,fov};
    f.night=true;
    f.time=4.f;
    return f;
}
void add(Scene& s, Geo g, Vec3 p={}) { s.objects.push_back({s.add(std::move(g.m)),origin+p}); }

Geo lantern() {
    Geo g;
    g.box({0,2,0},{.10f,4,.10f},{.10f,.10f,.10f},Metal);
    g.box({0,4.2f,0},{.17f,.24f,.17f},warm,Lamp);
    g.box({0,4.2f,0},{.32f,.5f,.32f},{.80f,.86f,.84f},Glass);
    g.box({0,4.49f,0},{.45f,.08f,.45f},{.10f,.10f,.10f},Metal);
    return g;
}
Scene street(float lightX, bool walls=true) {
    Scene s;
    Geo g;
    g.quad({-6,0,1},{6,0,1},{6,0,-40},{-6,0,-40},{.31f,.315f,.325f},Asphalt,.25f,.25f);
    for (int side : {-1,1}) {
        g.box({side*6.7f,.04f,-19},{1.4f,.08f,40},cream,Pavers);
        if (walls) g.box({side*7.5f,3.f,-16},{.20f,6.f,21.f},cream,Stucco);
        g.box({side*5.f,.012f,-18},{.15f,.012f,35},{.93f,.86f,.67f},RoadMark);
    }
    g.box({0,8,-38.2f},{59,16,.4f},cream,Stucco);
    for (int k=-8;k<=8;++k) {
        float x=k*3.2f;
        g.quadUV({x-1.35f,.2f,-37.9f},{x+1.35f,.2f,-37.9f},
                 {x+1.35f,3.6f,-37.9f},{x-1.35f,3.6f,-37.9f},
                 {.93f,.93f,.93f},Facade,.006f,.994f,.494f,.506f);
        for (int j=0;j<4;++j) {
            float y=4.25f+j*2.9f;
            g.quad({x-1,y,-37.9f},{x+1,y,-37.9f},{x+1,y+2,-37.9f},{x-1,y+2,-37.9f},
                   {.26f,.36f,.41f},Glass);
        }
    }
    add(s,std::move(g));
    if (lightX) add(s,lantern(),{lightX,0,-10});
    return s;
}

void layout(id<MTLDevice> device) {
    using namespace pearl::render;
    Scene s;
    add(s,lantern(),{-3.7f,0,-10});
    add(s,lantern(),{3.7f,1.75f,-22});
    const auto data=collectNightLights(s);
    NightBuffers buffers;
    require(buffers.init(device),"empty buffer");
    buffers.upload(device,s);
    auto matches=[](id<MTLBuffer> buffer, const void* source, size_t size) {
        return buffer && buffer.length==size && std::memcmp(buffer.contents,source,size)==0;
    };
    check(data.grid.lightCount==2 &&
          matches(buffers.grid,&data.grid,sizeof(NightGrid)) &&
          matches(buffers.emitters,data.emitters.data(),data.emitters.size()*sizeof(NightEmitter)) &&
          matches(buffers.ranges,data.ranges.data(),data.ranges.size()*sizeof(NightRange)) &&
          matches(buffers.indices,data.indices.data(),data.indices.size()*sizeof(RenderUInt)),
          "Metal buffers match the two collected lamps and complete cell table byte for byte");
    buffers.upload(device,{});
    const NightGrid zero{};
    check(!buffers.grid && !buffers.emitters && !buffers.ranges && !buffers.indices &&
          matches(buffers.empty,&zero,sizeof(zero)),"replacement drops all four stale buffers");
}

void road(Rig& rig, const std::string& root) {
    Frame f=driver();
    auto& r=rig.renderer;
    Image sky=rig.draw(f); // before any scene upload
    Vec3 zenith=mean(sky,190,5,450,28), rim=mean(sky,190,172,450,180);
    std::printf("Sky %.1f %.1f %.1f, horizon %.1f %.1f %.1f\n",
                zenith.x,zenith.y,zenith.z,rim.x,rim.y,rim.z);
    check(zenith.z>zenith.x+6 && luma(zenith)<40 && luma(rim)>luma(zenith)+7 &&
          luma(rim)<80,"dark navy sky, soft low horizon and empty buffers");
    r.upload(street(-3.7f));
    Frame day=f; day.night=false;
    day.sun={0,1,0}; // no directional change to trigger a camera-cut reset
    Image daylight=rig.draw(day);
    rig.draw(day);
    Image left=rig.draw(f);
    save(left,root+"/street.png");
    rig.draw(f);
    check(rig.draw(day)==daylight,"night to day resets colour and jitter");
    r.resetTemporalHistory();
    check(rig.draw(f)==left,"day to night matches a cold night frame");
    Frame other=f;
    other.sun=unit({-.4f,.125f,-.89f});
    other.time+=31;
    r.resetTemporalHistory();
    check(rig.draw(other)==left,"static street independent of solar direction and time");
    r.upload(street(3.7f));
    Image right=rig.draw(f);
    r.upload(street(0));
    Image empty=rig.draw(f);
    Vec3 a{-2.45f,0,-10}, b{2.45f,0,-10};
    Vec3 lit=sample(left,a,4), dim=sample(empty,a,4);
    std::printf("Asphalt under light %.1f %.1f %.1f, no emitters %.1f %.1f %.1f\n",
                lit.x,lit.y,lit.z,dim.x,dim.y,dim.z);
    check(luma(lit)>luma(dim)+32 && lit.x>lit.z+12 && luma(dim)>9,
          "warm local pool and navigable unlit asphalt after re-upload");
    check(luma(lit)>luma(sample(left,b,4))+22 &&
          luma(sample(right,b,4))>luma(sample(right,a,4))+22,"pool follows the world lamp across the road");
    Vec3 wall{-7.4f,2.3f,-10};
    check(luma(sample(left,wall))>luma(sample(empty,wall))+25,"vertical wall receives the lamp");
    check(luma(sample(left,{-3.7f,4.2f,-10}))>211,"enclosed bulb lights its glass cover");
    // Remove the two return walls. Otherwise their silhouettes cross the
    // outer windows when the observer moves, changing the visible samples.
    r.upload(street(0,false));
    auto front=rig.draw(f);
    Frame moved=f;
    moved.camera.p.x+=1.2f;
    auto shifted=rig.draw(moved);
    int litCount=0, changed=0;
    for (int k=-6;k<=6;++k) for (int j=0;j<4;++j) {
        Vec3 centre{k*3.2f,5.25f+j*2.9f,-37.9f};
        float old=luma(sample(front,centre));
        float now=luma(sample(shifted,centre-Vec3{1.2f,0,0}));
        litCount+=old>75;
        if (std::abs(old-now)>12.f) {
            std::printf("Changed pane %d,%d: %.1f to %.1f\n",k,j,old,now);
            ++changed;
        }
    }
    std::printf("Occupied upper panes %d/52\n",litCount);
    check(litCount>=5 && litCount<=28,"mixed residential and office glazing");
    check(changed==0,"window illumination belongs to the facade under camera travel");
    check(luma(sample(empty,{0,1.9f,-37.9f}))>110,"map-free shop fallback");
    r.upload({});
    check(rig.draw(f)==sky,"empty scene replaces the previous light grid");
}

void receivers(Rig& rig, const std::string& root) {
    auto f=driver();
    Scene s=street(-3.7f);
    rig.renderer.upload(s);
    auto bare=rig.draw(f);
    Geo g;
    g.box({-1, .78f,-12},{1.6f,1.35f,2.3f},cream,Paint);
    g.box({-4.5f,.36f,-7.9f},{1.1f,.72f,1},{.21f,.46f,.12f},Leaves);
    g.box({0,1.1f,-1.27f},{2,.27f,.3f},{.26f,.23f,.22f},Interior);
    for (const auto& tile:signs::kAtlas) if (std::string_view(tile.name)=="blade_street_201") {
        constexpr float size=signs::kAtlasSize;
        g.quadUV({2.1f,1.9f,-6},{4.9f,1.9f,-6},{4.9f,2.65f,-6},{2.1f,2.65f,-6},
                 {1,1,1},Sign,2+tile.x/size,(tile.y+tile.h)/size,2+(tile.x+tile.w)/size,tile.y/size);
    }
    add(s,std::move(g));
    rig.renderer.upload(s);
    auto on=rig.draw(f);
    save(on,root+"/receivers.png");
    s.objects.erase(s.objects.begin()+1); // same receivers without the lantern
    rig.renderer.upload(s);
    auto off=rig.draw(f);
    Vec3 shade{.4f,0,-12}, car{-1,.85f,-10.85f}, hedge{-4.5f,.72f,-7.93f};
    auto delta=[&](Vec3 p) { return luma(sample(on,p))-luma(sample(off,p)); };
    float shadow=luma(sample(bare,shade))-luma(sample(on,shade));
    std::printf("Paint +%.1f, hedge +%.1f, occluded asphalt -%.1f\n",delta(car),delta(hedge),shadow);
    check(delta(car)>25 && delta(hedge)>12,"lamp reaches paint and foliage");
    check(shadow>6,"vehicle interrupts the pool on its far side");
    check(luma(sample(on,{0,1.15f,-1.12f}))<32,"dark dashboard silhouette");
    int letters=0, dark=0;
    for (int y=128;y<163;++y) for (int x=451;x<600;++x) {
        float l=luma(mean(on,x,y,x+1,y+1));
        letters+=l>113;
        dark+=l<73;
    }
    check(letters>35 && dark>400,"sign retains bright lettering and a dark field");
}

Scene marina(bool luminous) {
    Scene s;
    Geo g;
    g.quad({-120,-1.5f,1},{120,-1.5f,1},{120,-1.5f,-210},{-120,-1.5f,-210},
           {.1f,.5f,.5f},Water);
    add(s,std::move(g));
    Geo bank;
    bank.box({0,3,-36.5f},{50,9,1},cream,Stucco);
    if (luminous) bank.box({0,3,-35.9f},{9,2,.1f},{1,.69f,.31f},Lamp);
    add(s,std::move(bank));
    return s;
}
void water(Rig& rig, const std::string& root) {
    Frame f=driver();
    rig.renderer.upload(marina(false));
    Image dark=rig.draw(f);
    rig.renderer.upload(marina(true));
    Image bright=rig.draw(f);
    save(bright,root+"/marina.png");
    Vec3 before=mean(dark,280,236,360,279), after=mean(bright,280,236,360,279);
    std::printf("Quay reflection %.1f to %.1f\n",luma(before),luma(after));
    check(luma(before)<46 && luma(after)>luma(before)+17 && after.x>after.z+9,
          "dark sea reflects the illuminated quay below the horizon");
}

void cabin(Rig& rig) {
    Scene s;
    Geo mirror;
    mirror.quadUV({-.765f,1.435f,-.92f},{.035f,1.435f,-.92f},
                  {.035f,1.835f,-.92f},{-.765f,1.835f,-.92f},{1,1,1},Chrome,2052,1,2053,0);
    Frame f=driver();
    f.dynamic.push_back({s.add(std::move(mirror.m)),origin+Vec3{.365f,0,-.08f}});
    Geo back;
    back.box({0,1,11},{16,4,.1f},cream,Stucco);
    add(s,std::move(back));
    rig.renderer.upload(s);
    auto off=rig.draw(f);
    add(s,lantern(),{1.5f,0,8});
    rig.renderer.upload(s);
    auto on=rig.draw(f);
    float a=luma(mean(off,298,174,340,187)), b=luma(mean(on,298,174,340,187));
    std::printf("Rear wall %.1f to %.1f\n",a,b);
    check(a<74 && b>a+20,"rear mirror sees a lamp behind the driver");
}
} // namespace

int main(int argc, char** argv) {
    @autoreleasepool {
        require(argc==2,"usage: native-night <fixture-dir>");
        const std::string root=argv[1];
        for (auto name:{"PEARL_TAA","PEARL_OPTICS","PEARL_OPTICS_LIGHT","PEARL_MIRRORS"}) unsetenv(name);
        Rig rig(root);
        require(rig.renderer.temporalWarmupFrames()>1,"temporal pipeline");
        layout(rig.device);
        road(rig,root);
        water(rig,root);
        cabin(rig);
        Rig shops(root+"/retail");
        rig.renderer.upload({});
        Frame low=driver();
        low.sun=unit({.2f,.14f,-1});
        check(shops.draw(low)==rig.draw(low),"photographic day and golden skies cannot leak into night");
        low.night=false;
        check(shops.draw(low)!=rig.draw(low),"photographic sky is active in the day control");
        receivers(shops,root);
        shops.renderer.upload(street(-3.7f));
        auto retail=shops.draw(driver());
        save(retail,root+"/retail.png");
        check(luma(mean(retail,210,165,430,190))>49,"retail atlas retains display light");
        std::printf("Night fixture: %d failures\n",failures);
        return failures ? 1 : 0;
    }
}
