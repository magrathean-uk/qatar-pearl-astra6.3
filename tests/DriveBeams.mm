// Small, independent Metal scenes. Read the actual display result after
// material response, night exposure, temporal resolve and optics.
#include "Renderer.hpp"
#include "Geo.hpp"
#include "DrivingLights.hpp"
#import <ImageIO/ImageIO.h>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
using namespace pearl::render;
namespace {
constexpr int W=768,H=432;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
constexpr Vec3 origin{-599.375f,12.45f,65.014f};
constexpr float eye=1.635f, fov=.94f;
constexpr Color cream{.86f,.81f,.71f};
using Image=std::vector<uint8_t>;
int failures=0;

void require(bool ok, const char* why) {
    if (!ok) { std::fprintf(stderr,"Drive light fixture failed: %s\n",why); std::exit(2); }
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
            renderer.resetTemporalHistory();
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
Vec3 sample(const Image& image, const Frame& f, Vec3 local, int radius=2) {
    auto c=f.camera;
    auto axes=rotation(c.yaw,c.pitch,c.roll);
    Vec3 d=origin+local-c.p;
    float k=-H/(2*dot(d,axes.z)*std::tan(.5f*c.fov));
    int x=int(W*.5f+k*dot(d,axes.x)), y=int(H*.5f-k*dot(d,axes.y));
    return mean(image,x-radius,y-radius,x+radius+1,y+radius+1);
}
Frame driver() {
    Frame f;
    f.camera={origin+Vec3{0,eye,0},0,-.07f,0,fov};
    f.night=true;
    f.time=4.f;
    return f;
}
void light(Frame& f, Pose car={},bool brake=false) {
    car.p+=origin;
    auto& a=f.drivingLights;
    a.cars[a.count++]=driveLight(car,{.768f,1.061f,-2.445f},{.795f,1.079f,2.464f},brake,1,1);
}
void add(Scene& s,Geo g) { s.objects.push_back({s.add(std::move(g.m)),origin}); }
Scene road(bool detail=false) {
    Scene s;
    Geo g;
    g.quad({-24,0,16},{24,0,16},{24,0,-125},{-24,0,-125},
           {.31f,.315f,.325f},Asphalt,.25f,.25f);
    if (detail) {
        for (int side:{-1,1}) {
            g.box({side*2.1f,.012f,-43},{.21f,.012f,84},{.93f,.86f,.67f},RoadMark);
            g.box({side*4.5f,.085f,-43},{.28f,.17f,85},cream,Stone);
            g.box({side*6.f,.073f,-43},{2.75f,.146f,85},cream,Pavers);
            g.box({side*3.75f,2.01f,-22},{1.52f,1.1f,.08f},cream,Sign);
            g.box({side*3.75f,.72f,-22},{.07f,1.45f,.07f},cream,Metal);
        }
        g.box({3.1f,.69f,-15},{.45f,1.38f,.33f},{.45f,.47f,.55f},Cloth);
        g.box({-3.1f,.72f,-16},{1.6f,1.44f,3.9f},cream,Paint);
        g.box({0,.91f,-1.92f},{2,.28f,.63f},cream,Paint);
    }
    add(s,std::move(g));
    return s;
}
float gain(const Image& on,const Image& off,const Frame& f,Vec3 p,int r=2) {
    return luma(sample(on,f,p,r))-luma(sample(off,f,p,r));
}
void lane(Rig& rig,const std::string& root) {
    Frame f=driver();
    auto sky=rig.draw(f);
    light(f);
    check(rig.draw(f)==sky,"empty sky has no projected or airborne beam");
    rig.renderer.upload(road(true));
    Frame dark=driver();
    auto off=rig.draw(dark), on=rig.draw(f);
    save(off,root+"/lane-off.png"); save(on,root+"/lane.png");
    Vec3 a=sample(on,f,{0,0,-12});
    float far=gain(on,off,f,{0,0,-48},1);
    std::printf("Lane at 12 m %.1f %.1f %.1f, 48 m lift %.1f\n",a.x,a.y,a.z,far);
    check(luma(a)>72 && luma(a)<159 && a.z>a.x+2 && a.z<a.x+32,"cool readable asphalt with highlight headroom");
    check(far>18 && gain(on,off,f,{0,0,-91},0)<3,"useful beyond 40 m, smooth finite reach");
    check(gain(on,off,f,{2.1f,.018f,-12},1)>50,"lane paint returns light");
    check(gain(on,off,f,{4.4f,.17f,-18},0)>12,"kerb receives the skirt");
    check(gain(on,off,f,{3.75f,2.01f,-21.96f})>14,"sign remains readable above the cut-off");
    check(gain(on,off,f,{3.1f,.56f,-14.835f})>20 &&
          gain(on,off,f,{-3.1f,.55f,-14.05f})>20,"pedestrian clothing and bodywork");
    check(std::abs(gain(on,off,f,{0,1.05f,-1.9f}))<2,"no light on the source bonnet");
    check(rig.draw(f)==on && rig.draw(dark)==off,"deterministic and no stale lights after removal");
    f.night=false;
    dark.night=false;
    check(rig.draw(f)==rig.draw(dark),"day images byte-identical even with stale lamp records");
    f.night=true;
    f.drivingLights.cars[0].right.y=NAN;
    check(rig.draw(f)==off,"non-finite source cannot reach the shader");
    Frame full=driver();
    for (unsigned i=0;i<DriveLimit;++i) light(full,{{float(i)-3,0,-5.f*i}},i&1);
    check(rig.draw(full)!=off,"all projector rows available at capacity");
}
void alignment(Rig& rig,const std::string& root) {
    Scene s;
    Geo g;
    g.box({0,1.5f,-6.1f},{14,3,.2f},{.49f,.49f,.49f},Concrete);
    add(s,std::move(g));
    rig.renderer.upload(s);
    Frame f=driver();
    auto off=rig.draw(f);
    light(f);
    auto on=rig.draw(f);
    save(on,root+"/wall.png");
    auto lift=[&](float x,float y) { return gain(on,off,f,{x,y,-6}); };
    std::printf("Wall left %.1f, centre %.1f, right %.1f, high %.1f\n",
                lift(-.83f,.67f),lift(0,.67f),lift(1,.67f),lift(0,1.61f));
    check(lift(-.83f,.67f)>lift(0,.67f)+10 && lift(1,.67f)>lift(0,.67f)+10,
          "two distinct low-beam centres on the near wall");
    check(lift(1.46f,1.03f)>lift(-1.46f,1.03f)+7 && lift(0,1.61f)<2,
          "gentle rise to the right, dark above the dipped band");
    Frame tilted=driver(); light(tilted,{{},0,.058f,.14f});
    auto bank=rig.draw(tilted);
    save(bank,root+"/tilt.png");
    check(gain(bank,off,tilted,{-1,1.37f,-6})>gain(bank,off,tilted,{1,1.37f,-6})+18 &&
          gain(bank,off,tilted,{0,1.22f,-6})>lift(0,1.22f)+12,
          "positive pitch raises the band, positive roll lowers its right edge");
    rig.renderer.upload(road());
    Frame left=driver(); light(left,{{},-.37f});
    Frame right=driver(); light(right,{{},.37f});
    auto l=rig.draw(left), r=rig.draw(right);
    check(gain(l,r,left,{-5.8f,0,-15})>35 && gain(r,l,right,{5.8f,0,-15})>35,
          "yaw moves both beams, independently of camera");
    Frame moved=left; moved.camera.p.x+=1.75f; moved.camera.yaw=-.22f;
    check(std::abs(luma(sample(rig.draw(moved),moved,{-5.8f,0,-15}))-
                   luma(sample(l,left,{-5.8f,0,-15})))<9,"turning the eye leaves the pool on the road");
}
void traffic(Rig& rig,const std::string& root) {
    rig.renderer.upload(road());
    auto f=driver();
    auto off=rig.draw(f);
    light(f,{{0,0,-16}});
    auto tail=rig.draw(f);
    Frame stop=driver(); light(stop,{{0,0,-16}},true);
    auto brake=rig.draw(stop);
    Frame towards=driver(); light(towards,{{0,0,-16},3.14159265f});
    auto head=rig.draw(towards);
    save(brake,root+"/brake.png"); save(head,root+"/oncoming.png");
    Vec3 p{.79f,0,-12.1f};
    Vec3 d=sample(off,f,p), t=sample(tail,f,p), b=sample(brake,f,p), h=sample(head,f,{0,0,-7});
    std::printf("Tail red %.1f -> %.1f -> %.1f, oncoming %.1f %.1f %.1f\n",
                d.x,t.x,b.x,h.x,h.y,h.z);
    check(t.x>d.x+5 && b.x>t.x+12 && b.x<135 && b.y<d.y+8,"restrained running red deepens under braking");
    check(luma(h)>69 && h.z>h.x+2 && gain(brake,off,f,{0,0,-6})<2,
          "oncoming light reaches road ahead, receding red stays close");
    check(gain(brake,off,f,{0,0,-16})<2,"no emission between the two bumpers");
    auto s=road();
    Geo fence;
    fence.box({0,.9f,-12.48f},{4,1.8f,.32f},cream,Concrete);
    add(s,std::move(fence));
    rig.renderer.upload(s);
    Vec3 behind{.79f,0,-11.25f};
    float open=sample(brake,f,behind).x-sample(off,f,behind).x;
    float closed=sample(rig.draw(stop),f,behind).x-sample(rig.draw(driver()),f,behind).x;
    std::printf("Brake red behind a barrier +%.1f -> +%.1f\n",open,closed);
    check(open>15 && closed<open*.3f,"short red spill is screened by a wall");
}
void grades(Rig& rig) {
    for (float slope:{-.09f,.105f}) {
        Scene s=road();
        auto& surface=s.objects.front();
        surface.yaw=1.82f;
        surface.pitch=slope;
        surface.roll=.047f;
        const auto axes=rotation(surface.yaw,slope,surface.roll);
        rig.renderer.upload(s);
        Frame f=driver();
        f.camera={origin+axes*Vec3{-.365f,eye,.08f},surface.yaw,slope-.07f,surface.roll,fov};
        auto off=rig.draw(f);
        light(f,{{},surface.yaw,slope,surface.roll});
        auto on=rig.draw(f);
        check(gain(on,off,f,axes*Vec3{0,0,-12})>40 &&
              gain(on,off,f,axes*Vec3{0,0,-48},1)>18,
              slope>0 ? "beams climb with the banked road" : "beams follow a descending grade");
    }
}
void blocking(Rig& rig,const std::string& root) {
    auto f=driver();
    f.camera.p.y+=5.f;
    f.camera.pitch=-.43f;
    Scene s=road();
    rig.renderer.upload(s);
    light(f);
    auto bare=rig.draw(f);
    Geo g;
    g.box({0,1,-10},{2.6f,2,.32f},cream,Concrete);
    add(s,std::move(g));
    rig.renderer.upload(s);
    auto blocked=rig.draw(f);
    save(blocked,root+"/blocked.png");
    f.drivingLights={};
    auto off=rig.draw(f);
    Vec3 p{0,0,-18};
    float a=gain(bare,off,f,p), b=gain(blocked,off,f,p);
    std::printf("Beyond wall %.1f -> %.1f\n",a,b);
    check(a>40 && b<.22f*a && gain(blocked,off,f,{0,.48f,-9.84f})>35,
          "wall receives the beam and screens the ground beyond");
    check(gain(blocked,off,f,{4.6f,0,-18})>15,"outside edge of obstruction still lit");
    auto street=road();
    Geo van;
    van.box({0,.87f,0},{1.95f,1.74f,4.5f},cream,Paint);
    f.dynamic.push_back({street.add(std::move(van.m)),origin+Vec3{0,0,-10}});
    rig.renderer.upload(street);
    light(f);
    auto stopped=rig.draw(f);
    f.dynamic[0].p.x+=6;
    auto moved=rig.draw(f);
    check(gain(moved,stopped,f,p)>42,"moving traffic releases its shadow without a scene upload");
    f.dynamic.clear();
    // The same height from above can be a thin wall or an open canopy.
    f.camera.p.y=origin.y+12;
    f.camera.pitch=-.65f;
    for (bool roof:{false,true}) {
        Scene high=road();
        Geo box;
        if (roof) box.box({0,4.92f,-10},{8,.16f,6},cream,Concrete);
        else box.box({0,2.5f,-10},{3,5,.32f},cream,Concrete);
        add(high,std::move(box));
        rig.renderer.upload(high);
        f.drivingLights={};
        auto dim=rig.draw(f);
        light(f);
        float lift=gain(rig.draw(f),dim,f,{0,0,-26});
        std::printf("Behind %s +%.1f\n",roof ? "canopy" : "high wall",lift);
        check(roof ? lift>35 : lift<15,roof ? "broad overhead canopy stays open" : "high wall screens the lane");
    }
    Scene materials;
    Geo surfaces;
    for (int i=0;i<4;++i) {
        constexpr Material m[]={Interior,Facade,Glass,Lamp};
        float x=(i-1.5f)*.86f;
        surfaces.quad({x-.4f,.05f,-9},{x+.4f,.05f,-9},{x+.4f,1.22f,-9},{x-.4f,1.22f,-9},cream,m[i]);
    }
    add(materials,std::move(surfaces));
    rig.renderer.upload(materials);
    f=driver();
    auto before=rig.draw(f);
    light(f);
    check(rig.draw(f)==before,"interior, windows and luminous panels excluded");
}
void mirrors(Rig& rig,const std::string& root) {
    Scene s;
    Geo mirror,wall;
    mirror.quadUV({-.765f,1.435f,-.92f},{.035f,1.435f,-.92f},
                  {.035f,1.835f,-.92f},{-.765f,1.835f,-.92f},{1,1,1},Chrome,2052,1,2053,0);
    Frame f=driver();
    f.camera.pitch=0;
    f.dynamic.push_back({s.add(std::move(mirror.m)),origin+Vec3{.365f,0,-.08f}});
    wall.box({0,1,11},{16,4,.1f},cream,Stucco);
    add(s,std::move(wall));
    rig.renderer.upload(s);
    auto off=rig.draw(f);
    light(f,{{0,0,2},3.14159265f});
    auto on=rig.draw(f);
    save(on,root+"/mirror.png");
    check(luma(mean(on,353,225,411,238))>luma(mean(off,353,225,411,238))+20,
          "rear view uses the actual projector behind the eye");
    // Force the real clipped waterfront path with current and empty bindings.
    Scene quay;
    Geo g;
    g.quad({-50,-1.5f,1},{50,-1.5f,1},{50,-1.5f,-110},{-50,-1.5f,-110},{.1f,.4f,.5f},Water);
    g.box({0,2,-15},{24,7,.5f},cream,Stucco);
    add(quay,std::move(g));
    rig.renderer.upload(quay);
    f=driver();
    auto unlit=rig.draw(f);
    light(f);
    auto lit=rig.draw(f);
    save(lit,root+"/quay.png");
    check(gain(lit,unlit,f,{0,.4f,-14.75f})>30,"quay wall with water reflection enabled");
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        require(argc==2,"usage: native-drivebeams <fixture-dir>");
        for (auto name:{"PEARL_TAA","PEARL_OPTICS","PEARL_OPTICS_LIGHT","PEARL_MIRRORS"}) unsetenv(name);
        std::string dir=argv[1];
        Rig rig(dir);
        lane(rig,dir);
        alignment(rig,dir);
        traffic(rig,dir);
        grades(rig);
        blocking(rig,dir);
        mirrors(rig,dir);
        std::printf("Driving light fixture: %d failures\n",failures);
        return failures ? 1 : 0;
    }
}
