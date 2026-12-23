// Render the actual arrival kit in isolation. No city build or app instance.
#include "Renderer.hpp"
#include "RenderScene.hpp"
#include "DrivingLights.hpp"
#include "LandmarksHotels.hpp"
#include "LandmarksMarsaSpan.hpp"
#include "RegisMonuments.hpp"
#include "RegisPodium.hpp"
#import <ImageIO/ImageIO.h>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
namespace {
constexpr int W=960,H=540;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
using Image=std::vector<uint8_t>;
int failures=0;

void require(bool ok,const char* message) {
    if (!ok) { std::fprintf(stderr,"St Regis fixture failed: %s\n",message); std::exit(2); }
}
void check(bool ok,const char* message) {
    std::printf("%s %s\n",ok ? "ok  " : "FAIL",message);
    failures+=!ok;
}
void save(const Image& image,const std::string& path) {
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
    Renderer renderer;
    id<MTLTexture> target;
    std::string dir;
    explicit Rig(const char* path):dir(path) {
        auto device=MTLCreateSystemDefaultDevice();
        auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:W height:H mipmapped:NO];
        td.storageMode=MTLStorageModeShared;
        td.usage=MTLTextureUsageRenderTarget;
        target=[device newTextureWithDescriptor:td];
        require(device && target && renderer.init(device,format,dir),"initialise Metal");
    }
    Image draw(const Frame& f,const char* name=nullptr,bool keepHistory=false) {
        @autoreleasepool {
            if (!keepHistory) renderer.resetTemporalHistory();
            auto cmd=renderer.draw(target,f);
            require(cmd!=nil,"encode");
            [cmd waitUntilCompleted];
            if (cmd.error) NSLog(@"%@",cmd.error);
            require(cmd.status==MTLCommandBufferStatusCompleted,"GPU completion");
            Image image(W*H*4);
            [target getBytes:image.data() bytesPerRow:W*4 fromRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0];
            if (name) save(image,dir+"/"+name+".png");
            return image;
        }
    }
};

Frame look(Vec3 eye,Vec3 centre,float fov=.94f) {
    Vec3 d=unit(centre-eye);
    Frame f;
    f.camera={eye,std::atan2(d.x,-d.z),std::asin(d.y),0,fov};
    f.night=true;
    f.time=4;
    return f;
}

float luma(Vec3 c) { return dot(c,{.2126f,.7152f,.0722f}); }
struct Patch {
    Vec3 mean{};
    float dark=255,bright=0;
    int hot=0;
};
Patch region(const Image& image,int x,int y,int rx,int ry) {
    require(x>=rx && y>=ry && x+rx<W && y+ry<H,"sample bounds");
    Patch p;
    for (int j=y-ry;j<=y+ry;++j) for (int i=x-rx;i<=x+rx;++i) {
        auto b=&image[(j*W+i)*4];
        Vec3 c={float(b[2]),float(b[1]),float(b[0])};
        p.mean+=c;
        p.dark=std::min(p.dark,luma(c));
        p.bright=std::max(p.bright,luma(c));
        p.hot+=luma(c)>202;
    }
    p.mean=p.mean/float((2*rx+1)*(2*ry+1));
    return p;
}
Patch sample(const Image& image,const Frame& f,Vec3 p,int rx=3,int ry=3) {
    auto c=f.camera;
    auto axes=render::rotation(c.yaw,c.pitch,c.roll);
    Vec3 d=p-c.p;
    float k=-H/(2*dot(d,axes.z)*std::tan(.5f*c.fov));
    return region(image,int(W*.5f+k*dot(d,axes.x)),int(H*.5f-k*dot(d,axes.y)),rx,ry);
}

Scene court() {
    Scene s;
    landmarks::arrival::build(s);
    // The uphill view sees just these two runs of the mapped street bays.
    landmarks::BayLibrary bays(s,false);
    bays.frontage(s,{-685.14f,0,-18.19f},landmarks::arrival::court.front(),27);
    bays.frontage(s,{-660.31f,0,99.67f},{-719.43f,0,130.28f},32);
    regispodium::Site site;
    regispodium::apron(s,site);
    regispodium::Nursery plants{s};
    plants.pots();
    Geo north,low,south;
    regispodium::northLawn(north,site);
    regispodium::lowerBanks(low,site);
    regispodium::southGarden(south,site);
    plants.plantings(north,low,south);
    for (Geo* bank:{&north,&low,&south}) landmarks::put(s,bank->finish(s),{});
    Geo g;
    {
        using namespace regismonuments::detail;
        sculpture(s);
        Plants kit(s);
        soil(g,regis::upper,regis::innerUpper);
        plinth(g);
        boxwood(g,kit);
        oliveTree(g,s);
        bougainvillea(g,kit);
        soil(g,regis::lower,regis::innerLower);
        fountain(s,g);
        lowerGarden(s,kit);
    }
    // The drive's real triangles, with just the finishes under test.
    for (const auto& q:regis::detail::deck().panels) {
        using namespace regis::detail;
        bool slate=q.finish==Slate;
        bool slab=q.finish==Course || q.finish==Limestone;
        g.quad(q.a,q.b,q.c,q.d,slate ? regispodium::slate : regispodium::blush,
               slate ? Pavers : slab ? Stone : Concrete,.55f,.55f);
    }
    landmarks::put(s,g.finish(s),{});
    using namespace landmarks::marsaspan;
    auto marker=s.add(kiosk(false));
    auto floor=s.add(kioskFloor());
    for (float u:kKiosks) for (float side:{1.f,-1.f}) {
        Vec3 pos=marsa_span::point(u,kKioskD*side);
        landmarks::put(s,marker,pos,kYaw);
        landmarks::put(s,floor,pos,kYaw);
    }
    return s;
}
// The same dynamic receivers in the inner lane and well outside the site.
// Keep a wall of equal neutral tints so a material leak is easy to measure.
void controls(Rig& rig) {
    Scene s;
    Geo g;
    constexpr Material panels[]={Interior,Cloth,Paint,Glass,Facade};
    for (int i=0;i<5;++i)
        landmarks::panel(g,(i-2)*1.27f,.23f,0,1.17f,1.54f,{.61f,.61f,.61f},panels[i]);
    auto mesh=g.finish(s);
    rig.renderer.upload(s);
    Vec3 centre{-614.44f,12.45f,86.f};
    Frame lane=look(centre+Vec3{0,1.635f,8},centre+Vec3{0,1,0});
    lane.dynamic.push_back({mesh,centre});
    Frame away=lane;
    away.camera.p.x+=512;
    away.dynamic[0].p.x+=512;
    auto local=rig.draw(lane,"receivers"),distant=rig.draw(away,"offsite");
    bool protectedSurfaces=true;
    for (int i=0;i<5;++i) {
        Vec3 p=centre+Vec3{(i-2)*1.27f,1,0};
        auto a=sample(local,lane,p,9,9).mean;
        auto b=sample(distant,away,p+Vec3{512,0,0},9,9).mean;
        std::printf("Material %u, local %.1f, distant %.1f\n",panels[i],luma(a),luma(b));
        if (panels[i]==Paint)
            check(luma(a)>luma(b)+12 && a.x>a.z+7,"warm highlight on passing bodywork");
        else protectedSurfaces&=length(a-b)<3;
    }
    check(protectedSurfaces,"no spill on Interior, Cloth, Glass or Facade controls");
    lane.night=false;
    away.night=false;
    auto day=rig.draw(lane,"day"),elsewhere=rig.draw(away);
    Vec3 p=centre+Vec3{0,1,0};
    check(length(sample(day,lane,p).mean-sample(elsewhere,away,p+Vec3{512,0,0}).mean)<2,
          "the same paint in daylight");

    // Inspect the actual relief alone, including the normally hidden side.
    Scene letters;
    Vec3 axis=unit(Vec3{-1,0,4}),out=unit(Vec3{-4,0,-1});
    landmarks::arrival::inscription(letters,landmarks::angle(axis));
    rig.renderer.upload(letters);
    Vec3 at=landmarks::arrival::lobby+Vec3{0,8.89f,0};
    auto back=rig.draw(look(at-out*8,at));
    auto face=rig.draw(look(at+out*8,at));
    letters.objects.front().p.x+=512;
    rig.renderer.upload(letters);
    at.x+=512;
    auto other=rig.draw(look(at+out*8,at),"offsite-relief");
    check(region(face,W/2,H/2,202,169).hot>1500 && region(back,W/2,H/2,202,169).hot==0 &&
          region(other,W/2,H/2,202,169).hot==0,"only the court-facing relief emits at its actual wall");
}

void run(Rig& rig) {
    rig.renderer.upload(court());
    auto drive=look({-627.8f,14.085f,57.9f},{-604.2f,16.9f,70.5f});
    // The first frame of a new renderer may differ from all later ones by a level or two in a few dozen
    // pixels, where the GPU removes hidden surfaces. Compare two settled frames, so that only what the
    // other views leave behind can tell them apart.
    rig.draw(drive);
    auto arrival=rig.draw(drive,"arrival");
    auto bird=look({-620.9f,14.085f,62.95f},{-604.2f,17.85f,68.1f},.685f);
    auto bronze=rig.draw(bird,"falcon");
    auto hall=look({-605.3f,14.085f,81.95f},{-585,17.32f,82.25f},.735f);
    auto lobby=rig.draw(hall,"lobby");
    auto portico=look({-618.1f,14.085f,66.6f},{-614.44f,16.38f,90.41f});
    auto dome=rig.draw(portico,"canopy");
    auto north=look({-599.375f,14.085f,65.014f},{-610,15.5f,38});
    auto gallery=rig.draw(north,"north");
    auto lower=look({-744.1f,2.10f,37.85f},{-725.56f,2.49f,38.81f},.7f);
    auto fountain=rig.draw(lower,"landing");
    auto hill=look({-710.1f,4.72f,61.1f},{-670.4f,11.2f,79.67f});
    auto approach=rig.draw(hill,"incline");
    auto bridge=look(marsa_span::point(61.f,2.8f,1.635f),marsa_span::point(77.8f,0,2.41f));
    auto crossing=rig.draw(bridge,"crossing");
    check(rig.draw(drive)==arrival,"same pose after the other views");

    auto wall=[](float x,float y,float z=0) {
        return landmarks::arrival::lobby+unit(Vec3{-1,0,4})*x+Vec3{0,y,0}+unit(Vec3{-4,0,-1})*z;
    };
    auto crest=sample(lobby,hall,wall(0,9.96f,.118f),35,34);
    auto title=sample(lobby,hall,wall(0,8.04f,.109f),85,10);
    auto subtitle=sample(lobby,hall,wall(0,7.14f,.109f),85,10);
    auto gap=sample(lobby,hall,wall(0,8.62f),42,2);
    std::printf("Crest and lines above 202/255: %d %d %d. Gap peak %.1f\n",
                crest.hot,title.hot,subtitle.hot,gap.bright);
    check(crest.hot>380 && title.hot>430 && subtitle.hot>175 && gap.bright<170 &&
          title.hot<1530 && subtitle.hot<980,"ivory crest, both lines, open counters and unlit gap");
    bool doors=true;
    for (int j=-1;j<=1;++j) for (float side:{-1.f,1.f})
        doors&=sample(lobby,hall,wall(j*3.089f+side*.598f,1.39f,-3.161f)).dark>178;
    check(doors,"all six lobby leaves illuminated together");
    auto pool=sample(lobby,hall,wall(0,0,2.8f));
    auto slate=sample(lobby,hall,wall(0,0,9.1f));
    check(luma(pool.mean)>luma(slate.mean)+36 && pool.bright<216 && slate.dark>15,
          "pool near the arch with dark, readable paving between pools");
    auto cheek=sample(bronze,bird,{-604.2f,20.3f,68.1f},35,34);
    auto curl=sample(bronze,bird,{-605.6f,19.59f,64.97f},9,5);
    auto lip=sample(bronze,bird,{-606.28f,14.62f,66.52f},23,6);
    auto base=sample(bronze,bird,{-606.6f,12.97f,66.39f},23,5);
    auto olive=sample(bronze,bird,{-607.53f,16.07f,72.85f},11,6);
    std::printf("Cheek RGB %.1f %.1f %.1f, curl %.1f, plinth %.1f to %.1f, olive %.1f\n",
                cheek.mean.x,cheek.mean.y,cheek.mean.z,luma(curl.mean),
                luma(lip.mean),luma(base.mean),luma(olive.mean));
    check(luma(cheek.mean)>102 && cheek.mean.x>cheek.mean.z+43 && cheek.bright-cheek.dark>75
          && luma(curl.mean)>62,"honey bronze, dark folds and continuous light on the curled cheek");
    check(luma(lip.mean)>135 && lip.bright<233 && luma(lip.mean)>luma(base.mean)+26,
          "tapered plinth brightens towards its lip");
    check(olive.mean.y>52 && olive.mean.y>olive.mean.z+20,"lit olive at the plinth");
    auto ribs=sample(dome,portico,{-614.44f,22.32f,90.41f},89,27);
    check(ribs.hot>110 && ribs.hot<820 && luma(ribs.mean)<119,"lantern ribs stand off the copper");
    check(luma(sample(gallery,north,{-616.44f,15.13f,42.f},40,24).mean)>79,"gallery portal");
    check(luma(sample(fountain,lower,{-724.84f,3.837f,38.04f}).mean)>103,"pearl on the landing");
    check(luma(sample(crossing,bridge,marsa_span::point(77.8f,7.94f,2.3f),50,48).mean)>72,
          "bridge kiosk follows the measured deck rise");
    auto stone=sample(approach,hill,{-679.37f,16.5f,107.4f},2,4);
    std::printf("Street bay on approach %.1f %.1f %.1f\n",stone.mean.x,stone.mean.y,stone.mean.z);
    check(luma(stone.mean)>66 && stone.mean.x>stone.mean.z+14,"warm pilaster from the incline");

    // Advance the actual temporal resolve and shutter history at 3.2 m/s.
    auto moved=hall;
    rig.draw(hall);
    bool attached=true;
    for (int i=0;i<6;++i) {
        moved.camera.p.z+=3.2f/30.f;
        moved.time+=1.f/30.f;
        auto translated=rig.draw(moved,nullptr,true);
        attached&=sample(translated,moved,wall(0,8.04f,.109f),86,10).hot>420 &&
                  sample(translated,moved,wall(0,8.62f),42,2).hot==0;
    }
    check(attached,"inscription tracks the masonry in motion");
    auto headlights=hall;
    Pose car{hall.camera.p-Vec3{0,1.635f,0},hall.camera.yaw};
    headlights.drivingLights.cars[0]=render::driveLight(car,{.768f,1.061f,-2.445f},
                                                        {.795f,1.079f,2.464f},false,1,1);
    headlights.drivingLights.count=1;
    auto beams=rig.draw(headlights,"beams");
    auto lit=sample(beams,hall,wall(0,0,9.1f));
    check(luma(lit.mean)>luma(slate.mean)+10 && sample(beams,hall,wall(0,9.96f,.118f),35,34).hot>380,
          "moving headlights add to paving below the lit sign");
    controls(rig);
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        require(argc==2,"expected resource directory");
        Rig rig(argv[1]);
        run(rig);
        return failures!=0;
    }
}
