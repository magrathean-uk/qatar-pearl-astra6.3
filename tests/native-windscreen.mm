// Same headless draws with and without the production develop invocation.
#include "Geo.hpp"
#include "Renderer.hpp"
#include "RenderScene.hpp"
#include "Vehicles.hpp"
#include <cstdio>
#include <cstdlib>

using namespace pearl;
using namespace pearl::render;
namespace {
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
struct Pixel { uint8_t b,g,r,a; bool operator==(const Pixel&) const = default; };
using Image=std::vector<Pixel>;
void require(bool ok, const char* why) {
    if (!ok) { std::fprintf(stderr,"Windscreen failed: %s\n",why); std::exit(1); }
}

struct Chart {
    Scene scene;
    uint32_t cabin, wheel, card, roof, plain, screen, strip, flag;
    std::array<MirrorLocal,3> faces;
    Chart() {
        Geo road;
        road.quad({-60,0,20},{60,0,20},{60,0,-80},{-60,0,-80},{.32f,.32f,.32f},Asphalt);
        for (float x:{-2.f,2.f}) {
            road.box({x,.005f,-24},{.11f,.01f,40},{.96f,.96f,.92f},RoadMark);
            road.box({x*6,1.5f,-21},{10,3,9},{.73f,.67f,.62f},Stucco);
        }
        road.box({0,1.5f,9},{18,3,.1f},{.85f,.06f,.03f},Stucco);
        scene.objects.push_back({scene.add(std::move(road.m))});
        cabin=scene.add(vehicles::buildCockpit());
        wheel=scene.add(vehicles::buildSteeringWheel());
        faces=mirrorGeometry(scene.meshes[cabin]);
        Mesh copy=scene.meshes[cabin];
        for (auto& v:copy.v) if (mirrorTag(v)>=0) v.u=0;
        plain=scene.add(std::move(copy));
        Geo board, canopy, cover, target, blocker;
        board.box({-.36f,1.63f,-.16f},{.8f,.52f,.01f},{.4f,.5f,.6f},Stucco);
        canopy.box({0,3.6f,0},{9,.10f,9},{.5f,.5f,.5f},Concrete);
        cover.box({0,1.444f,-.35f},{2,.10f,.01f},{.2f,.2f,.2f},Stucco);
        // Put a matt strip just below the sun. Hiding the sun behind a
        // separate small flag must remove its glint from this same strip.
        target.box({-.085f,2.94f,-6.92f},{1,.46f,.01f},{.4f,.4f,.4f},Stucco);
        blocker.box({-.045f,3.555f,-7.92f},{.22f,.22f,.01f},{.4f,.4f,.4f},Stucco);
        card=scene.add(std::move(board.m));
        roof=scene.add(std::move(canopy.m));
        screen=scene.add(std::move(cover.m));
        strip=scene.add(std::move(target.m));
        flag=scene.add(std::move(blocker.m));
    }

    Frame driver(Pose pose={}) const {
        Frame f;
        auto b=rotation(pose.yaw,pose.pitch,pose.roll);
        f.camera={pose.p+b*vehicles::kEye,pose.yaw,pose.pitch-.0135f,pose.roll,.942478f};
        f.sun=b*unit({-.28f,.38f,-.88f});
        f.dynamic.push_back({wheel,pose.p+b*Vec3{-.45f,1.18f,-.44f},pose.yaw,
                             {1,1,1},{1,1,1},0,6000,pose.pitch-.436f,pose.roll});
        f.dynamic.push_back({cabin,pose.p,pose.yaw,{1,1,1},{.93f,.93f,.91f},0,6000,pose.pitch,pose.roll});
        return f;
    }
};

struct Delta {
    double mean=0, bias=0;
    int peak=0, changed=0;
};
struct Pair {
    Image a,b;
    int w,h;
    Delta measure(float left=0,float top=0,float right=1,float bottom=1) const {
        Delta d;
        int n=0;
        for (int y=int(h*top);y<int(h*bottom);++y) for (int x=int(w*left);x<int(w*right);++x) {
            int i=y*w+x;
            d.changed+=a[i]!=b[i];
            for (int diff:{a[i].r-b[i].r,a[i].g-b[i].g,a[i].b-b[i].b}) {
                d.peak=std::max(d.peak,std::abs(diff));
                d.mean+=std::abs(diff);
                d.bias+=diff;
                ++n;
            }
        }
        d.mean/=n; d.bias/=n;
        return d;
    }
    void identical(const char* why) const { require(a==b,why); }
    double reflectionX() const {
        double sum=0, weight=0;
        for (int y=h*6/10;y<h*8/10;++y) for (int x=0;x<w;++x) {
            int i=y*w+x;
            int lift=std::max(0,int(a[i].g)-b[i].g);
            sum+=x*lift;
            weight+=lift;
        }
        require(weight>0,"missing reflection");
        return sum/weight;
    }
    void proof(const std::string& dir) const {
        // Native output above, signed change about grey below, magnified 24x.
        auto file=std::fopen((dir+"/chart.ppm").c_str(),"wb");
        require(file!=nullptr,"chart output");
        std::fprintf(file,"P6\n%d %d\n255\n",w,2*h);
        for (auto p:a) for (int value:{p.r,p.g,p.b}) std::fputc(value,file);
        for (size_t i=0;i<a.size();++i)
            for (int d:{a[i].r-b[i].r,a[i].g-b[i].g,a[i].b-b[i].b})
                std::fputc(std::clamp(128+24*d,0,255),file);
        require(std::fclose(file)==0,"save chart");
    }
};

struct Test {
    Renderer glass, reference;
    id<MTLTexture> target;
    Test(id<MTLDevice> gpu, const Chart& chart, const std::string& dir) {
        require(glass.init(gpu,format,dir) && reference.init(gpu,format,dir+"/base"),"renderer init");
        glass.upload(chart.scene);
        reference.upload(chart.scene);
        resize(gpu,640,360);
    }
    void resize(id<MTLDevice> gpu,int w,int h) {
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:w height:h mipmapped:NO];
        desc.storageMode=MTLStorageModeShared;
        desc.usage=MTLTextureUsageRenderTarget;
        target=[gpu newTextureWithDescriptor:desc];
        require(target!=nil,"target allocation");
    }
    Image draw(Renderer& renderer,const Frame& f) {
        @autoreleasepool {
            auto cb=renderer.draw(target,f);
            require(cb!=nil,"encode");
            [cb waitUntilCompleted];
            if (cb.error) NSLog(@"%@",cb.error);
            require(cb.status==MTLCommandBufferStatusCompleted && !cb.error,"GPU completion");
            Image image(target.width*target.height);
            [target getBytes:image.data() bytesPerRow:target.width*4
                 fromRegion:MTLRegionMake2D(0,0,target.width,target.height) mipmapLevel:0];
            return image;
        }
    }
    Pair compare(const char* name,const Frame& f) {
        Pair p{draw(glass,f),draw(reference,f),int(target.width),int(target.height)};
        auto all=p.measure(), lower=p.measure(.21f,.64f,.77f,.81f);
        std::printf("%-20s %6d changed   mean %.4f   peak %d   lower %+.4f\n",
                    name,all.changed,all.mean,all.peak,lower.bias);
        return p;
    }
};

void checkDaylight(id<MTLDevice> gpu, const Chart& c, const char* dir) {
    Test test(gpu,c,dir);
    Frame f=c.driver();
    auto sun=test.compare("sun",f);
    sun.proof(dir);
    auto centre=sun.measure(.41f,.425f,.59f,.53f), lower=sun.measure(.21f,.64f,.77f,.81f);
    require(lower.bias>.3 && lower.mean<3 && centre.mean<.4,"faint lower image and clear sight line");
    require(sun.measure(0,.91f,1,1).peak==0 && sun.measure(.004f,.78f,.025f,.853f).peak==0,
            "dashboard, wheel or A-pillar changed");
    require(sun.measure(.41f,.85f,.77f,.865f).peak==0,"bonnet changed");
    require(sun.measure().mean<1.5 && sun.measure().peak<12,"excessive absorption or flare");

    auto shade=f;
    shade.dynamic.push_back({c.roof});
    require(test.compare("under cover",shade).measure(.21f,.64f,.77f,.81f).bias<=0,"roof leaked light");
    shade=f;
    shade.dynamic.push_back({c.screen});
    require(test.compare("hidden leather",shade).measure(.21f,.60f,.77f,.74f).bias<=0,"imaginary dash");
    shade=f;
    shade.sun.z=-shade.sun.z;
    auto away=test.compare("sun behind",shade);
    require(away.measure(.21f,.64f,.77f,.81f).bias<=0,"rear sun lit the dash image");
    auto swept=away.measure(.41f,.33f,.59f,.46f), rim=away.measure(.77f,.015f,.96f,.13f);
    std::printf("swept %.4f   rim %.4f\n",swept.bias,rim.bias);
    require(rim.bias<swept.bias-.02,"unwiped edge indistinguishable from centre");
    auto glare=f;
    glare.sun=unit({.04f,.24f,-1});
    glare.dynamic.push_back({c.strip});
    auto sky=test.compare("sun exposed",glare).measure(.505f,.279f,.54f,.308f);
    glare.dynamic.push_back({c.flag});
    auto blocked=test.compare("sun occluded",glare).measure(.505f,.279f,.54f,.308f);
    std::printf("glint %+.4f   blocked %+.4f\n",sky.bias,blocked.bias);
    require(sky.bias>.10 && blocked.bias<=0,"sun occlusion");
    auto turn=f;
    turn.camera.yaw=.24f;
    auto moved=test.compare("head turn",turn);
    require(sun.reflectionX()-moved.reflectionX()>35,"reflection fixed to the picture");
    f.haze=true;
    auto haze=test.compare("haze",f).measure(.21f,.64f,.77f,.81f);
    require(haze.bias>0 && haze.bias<lower.bias,"haze did not soften the reflection");
    f.haze=false;
    f.night=true;
    test.compare("night",f).identical("night changed");
    f.night=false;
    require(test.compare("day again",f).a==sun.a,"daylight did not return");
    f.dynamic.push_back({c.card});
    test.compare("inside card",f).identical("opaque near geometry changed");
    f=c.driver();
    f.dynamic.back().mesh=c.plain;
    test.compare("untagged cockpit",f).identical("untagged Chrome activated glass");
    f=c.driver();
    f.dynamic.back().farD=0;
    test.compare("culled cabin",f).identical("invisible cabin activated glass");
    f=c.driver();
    f.dynamic.clear();
    test.compare("independent eye",f).identical("clean eye changed");
    f=c.driver();
    f.camera.p.x+=.34f;
    test.compare("outside seat",f).identical("offset eye activated glass");
    f.camera.p={0,3.4f,8};
    test.compare("chase",f).identical("third person changed");
    f=c.driver();
    f.camera.yaw=3.14159265f;
    test.compare("look back",f).identical("rear view changed");
    for (const auto& face:c.faces) {
        require(face.present,"missing real mirror");
        Vec3 d=face.centre-f.camera.p;
        f.camera.yaw=std::atan2(d.x,-d.z);
        f.camera.pitch=std::atan2(d.y,std::hypot(d.x,d.z));
        auto m=test.compare("mirror",f);
        require(m.measure(.48f,.48f,.52f,.52f).peak==0,"reflective face changed");
        setenv("PEARL_MIRRORS","0",1);
        auto chrome=test.draw(test.glass,f);
        unsetenv("PEARL_MIRRORS");
        require(Pair{m.a,std::move(chrome),m.w,m.h}.measure(.48f,.48f,.52f,.52f).peak>10,
                "expected a working rear view");
    }
    f=c.driver({{1,.09f,-3},.64f,.071f,-.052f});
    require(test.compare("bank and pitch",f).measure(.21f,.64f,.77f,.81f).bias>.3,"tilted car lost its reflection");
    setenv("PEARL_MIRRORS","0",1);
    require(test.compare("mirrors off",c.driver()).a==sun.a,"mirror switch also switched glass");
    unsetenv("PEARL_MIRRORS");
    test.resize(gpu,427,241);
    require(test.compare("odd size",c.driver()).measure(.21f,.64f,.77f,.81f).bias>.3,"resize lost its reflection");
    f=c.driver();
    f.camera.fov=.872665f;
    require(test.compare("50 degree lens",f).measure(.21f,.64f,.77f,.81f).bias>.3,"narrow lens lost glass");
}

void motion(id<MTLDevice> gpu, const Chart& c, const char* dir) {
    setenv("PEARL_MIRRORS","0",1);
    unsetenv("PEARL_TAA");
    Test test(gpu,c,dir);
    require(test.glass.temporalWarmupFrames()>1,"temporal path unavailable");
    double previous=0;
    for (int i=0;i<5;++i) {
        auto f=c.driver({{0,0,-.14f*i},.005f*i,.002f*i,-.001f*i});
        f.time=i/60.f;
        f.camera.p.x+=.004f*i;
        f.camera.yaw+=.022f*i;
        auto p=test.compare("moving, no mirrors",f);
        auto d=p.measure(.21f,.64f,.77f,.81f);
        require(d.bias>.3 && (i==0 || std::abs(d.bias-previous)<.45),"moving dash response");
        previous=d.bias;
    }
    auto f=c.driver();
    f.night=true;
    test.compare("moving to night",f).identical("night inherited glass");
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        require(argc==2,"expected metallib directory");
        for (auto key:{"PEARL_OPTICS","PEARL_OPTICS_LIGHT","PEARL_OPTICS_SHUTTER","PEARL_MIRRORS"}) unsetenv(key);
        auto gpu=MTLCreateSystemDefaultDevice();
        require(gpu!=nil,"Metal device");
        Chart chart;
        setenv("PEARL_TAA","0",1);
        checkDaylight(gpu,chart,argv[1]);
        motion(gpu,chart,argv[1]);
        std::puts("LC300 windscreen checks passed");
    }
}
