// Isolated Metal road fixture. Only the measured surface, no app/world build.
#include "MarsaGrade.hpp"
#include "Renderer.hpp"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

namespace {
using namespace pearl;
using namespace pearl::marsa_span;
constexpr int W=1440,H=720;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
constexpr Color rose{.775f,.48f,.35f}, pink{.747f,.579f,.569f}, slate{.285f,.282f,.263f};
struct Pixel { uint8_t b,g,r,a; bool operator==(const Pixel&) const = default; };
using Image=std::vector<Pixel>;
void check(bool ok,const char* what) {
    if (!ok) { std::fprintf(stderr,"Marsa stone failed: %s\n",what); std::exit(1); }
}
void save(const Image& data,const std::string& path) {
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto provider=CGDataProviderCreateWithData(nullptr,data.data(),data.size()*4,nullptr);
    auto image=CGImageCreate(W,H,8,32,W*4,cs,
        uint32_t(kCGBitmapByteOrder32Little)|uint32_t(kCGImageAlphaPremultipliedFirst),
        provider,nullptr,false,kCGRenderingIntentDefault);
    auto url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]];
    auto dst=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    check(image && dst,"create PNG");
    CGImageDestinationAddImage(dst,image,nullptr);
    check(CGImageDestinationFinalize(dst),"write PNG");
    CFRelease(dst);CGImageRelease(image);CGDataProviderRelease(provider);CGColorSpaceRelease(cs);
}
Image capture(Renderer& r,id<MTLTexture> t,const Frame& f,unsigned frames=0) {
    if (!frames) { r.resetTemporalHistory(); frames=r.temporalWarmupFrames(); }
    for (unsigned k=0;k<frames;++k) @autoreleasepool {
        auto cb=r.draw(t,f);
        check(cb!=nil,"submit");
        [cb waitUntilCompleted];
        if (cb.error) NSLog(@"%@",cb.error);
        check(cb.status==MTLCommandBufferStatusCompleted,"GPU completion");
    }
    Image data(W*H);
    [t getBytes:data.data() bytesPerRow:W*4 fromRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0];
    return data;
}

// Each quad has its own local origin, as on adjacent uploaded road chunks.
void patch(Scene& scene,float a,float b,float left,float right,Color c,Material m=Asphalt,
           float lift=0,bool drainage=false) {
    Mesh mesh;
    Vec3 centre=point((a+b)*.5f,(left+right)*.5f);
    for (float s:{a,b}) for (float d:{left,right}) {
        Vec3 p=point(s,d,lift);
        mesh.v.push_back({p-centre,{0,1,0},drainage?s:p.x*.25f,drainage?d:p.z*.25f,c,m});
    }
    mesh.i={0,1,2,1,3,2};
    scene.objects.push_back({scene.add(std::move(mesh)),centre});
}
Frame plan(float s,float d,float lift=0) {
    Frame f;
    f.camera={point(s,d,2.f+lift),std::atan2(axis.x,-axis.z),-1.57079633f,0,2*std::atan(H/4000.f)};
    return f; // exactly 1 mm per pixel
}
Scene street() {
    Scene sc;
    // Include the three transverse strips and two different longitudinal
    // channels from marsa::drainage, with their normal +5 mm lift and UV.
    for (int a=-170;a< -40;a+=5) {
        float t=std::clamp((-a-82.f)/90.f,0.f,1.f);
        patch(sc,a,a+5,-8,9,rose+(pink-rose)*(t*t*(3-2*t)));
    }
    patch(sc,-69,-64,18,23,rose); // ring, well outside the straight
    for (auto [a,b]:{std::pair{-160.f,-144.255f},{-143.745f,-115.f}}) {
        patch(sc,a,b,6.92f,7.36f,slate,Concrete,.005f,true);
        patch(sc,a,b,1.08f,1.35f,{.43f,.39f,.34f},Concrete,.005f,true);
    }
    patch(sc,-144.255f,-144.14f,1.08f,7.36f,slate*1.13f,Concrete,.005f,true);
    patch(sc,-144.14f,-143.86f,1.08f,7.36f,slate*.83f,Concrete,.005f,true);
    patch(sc,-143.86f,-143.745f,1.08f,7.36f,slate*1.10f,Concrete,.005f,true);
    return sc;
}
float luma(Pixel p) { return .30f*p.r+.57f*p.g+.13f*p.b; }
double difference(const Image& a,const Image& b,int top=0,int bottom=H) {
    double total=0;
    for (int i=top*W;i<bottom*W;++i) total+=std::abs(luma(a[i])-luma(b[i]));
    return total/((bottom-top)*W);
}
double detail(const Image& a,int top,int bottom) {
    double sum=0;
    for (int y=top;y<bottom;++y) for (int x=1;x<W;++x) {
        int i=y*W+x;
        sum+=std::abs(luma(a[i])-luma(a[i-1]));
    }
    return sum/((bottom-top)*(W-1));
}
void measure(const Image& im,const char* name) {
    double r=0,g=0,b=0;
    int dark=255,bright=0;
    for (Pixel p:im) {
        r+=p.r;g+=p.g;b+=p.b;
        dark=std::min(dark,int(luma(p)));bright=std::max(bright,int(luma(p)));
    }
    std::printf("%s mean RGB %.1f %.1f %.1f, Y %d..%d, near/far |dx| %.2f/%.2f\n",
        name,r/im.size(),g/im.size(),b/im.size(),dark,bright,detail(im,540,H),detail(im,0,80));
}

// A 1 mm orthographic-equivalent chart at an integral 200/100 mm station.
// Fold each course separately. A stack bond fails the opposite-phase test.
void bond(const Image& image,const char* name,int inset=10,int sideInset=20) {
    struct Bin {
        double sum=0,n=0;
        void add(float x) { sum+=x;++n; }
        double mean() const { return sum/n; }
    };
    std::array<Bin,100> side{};
    Bin head,offset,face;
    for (int y=inset;y<H-inset;++y) for (int x=sideInset;x<W-sideInset;++x) {
        int mm=x-W/2+1000;
        int end=(H/2-y-1+1000+(mm/100%2)*100)%200;
        float v=luma(image[y*W+x]);
        side[mm%100].add(v);
        if (mm%100<12 || mm%100>=88) continue;
        if (end<2 || end>=198) head.add(v);
        if (end>=98 && end<102) offset.add(v);
        if (end>=25 && end<75) face.add(v);
    }
    double gap=.5*(side[0].mean()+side[99].mean()),mid=.5*(face.mean()+gap);
    int width=0;
    for (int k=-9;k<=9;++k) if (side[(k+100)%100].mean()<mid) ++width;
    std::printf("%s 100 mm joint %.1f, 200 mm joint %.1f, alternate %.1f, face %.1f, width %d mm\n",
        name,gap,head.mean(),offset.mean(),face.mean(),width);
    check(gap<face.mean()-5 && gap>face.mean()*.35,"long seam contrast");
    check(head.mean()<offset.mean()-4,"end joints not staggered every second course");
    check(width>=3 && width<=5,"mortar width");
}
// Reproject the nearest 180 lines onto the grade. Compare pixels centred
// on long joints with the two neighbouring faces. Uncorrelated asphalt
// grain can have a large adjacent-pixel difference but no course signal.
double contrast(const Image& image,const Frame& f) {
    double sum=0,count=0;
    float focal=H/(2*std::tan(.5f*f.camera.fov));
    for (int y=540;y<H;++y) {
        float v=(y+.5f-H/2)/focal;
        float z=f.camera.p.y/(v*std::cos(f.camera.pitch)-std::sin(f.camera.pitch));
        for (int x=80;x<W-80;++x) {
            float d=(x+.5f-W/2)*z/focal;
            if (std::abs(std::remainder(d,.10f))>.0013f) continue;
            int i=y*W+x,k=int(std::round(.016f*focal/z));
            sum+=.5f*(luma(image[i-k])+luma(image[i+k]))-luma(image[i]);
            ++count;
        }
    }
    return sum/count;
}
double centre(const Image& image) {
    double sum=0;
    for (int y=110;y<310;++y) for (int x=W/2-150;x<W/2+150;++x) sum+=luma(image[y*W+x]);
    return sum/(300*200);
}
// Move through the Halton cycle with real history. On level ground the
// previous image coordinates follow directly from the forward translation.
void motion(Renderer& r,id<MTLTexture> target,Frame f) {
    Image old=capture(r,target,f);
    constexpr float step=.07f;
    float focal=H/(2*std::tan(.5f*f.camera.fov));
    float cp=std::cos(f.camera.pitch),sp=std::sin(f.camera.pitch);
    double worst=0;
    for (int frame=0;frame<12;++frame) {
        f.camera.p+=axis*step;
        f.time+=1.f/60;
        Image current=capture(r,target,f,1);
        double sum=0;
        for (int y=20;y<100;++y) {
            float v=y+.5f-H/2;
            float z=f.camera.p.y/(v*cp/focal-sp);
            float py=H/2-.5f+(v*z+focal*step*sp)/(z+step*cp);
            for (int x=520;x<920;++x) {
                float px=W/2-.5f+(x+.5f-W/2)*z/(z+step*cp);
                int j=int(py)*W+int(px);
                auto row=[&](int k){return std::lerp(luma(old[k]),luma(old[k+1]),px-int(px));};
                sum+=std::abs(luma(current[y*W+x])-std::lerp(row(j),row(j+W),py-int(py)));
            }
        }
        worst=std::max(worst,sum/(80*400));
        old.swap(current);
    }
    std::printf("Moving 4.2 m/s, sun y %.3f, worst distant reprojected mean |dY| %.3f\n",f.sun.y,worst);
    check(worst<2.5,"distant motion shimmer");
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        check(argc==2,"output directory");
        std::string out=argv[1];
        auto gpu=MTLCreateSystemDefaultDevice();
        check(gpu!=nil,"no Metal device");
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:W height:H mipmapped:NO];
        desc.storageMode=MTLStorageModeShared;
        desc.usage=MTLTextureUsageRenderTarget;
        auto target=[gpu newTextureWithDescriptor:desc];
        check(target!=nil,"target");
        Renderer a,b;
        check(a.init(gpu,format,out+"/before") && b.init(gpu,format,out+"/after"),"pipelines");
        std::printf("%s, %d x %d, %u samples\n",gpu.name.UTF8String,W,H,b.temporalWarmupFrames());
        check(b.temporalWarmupFrames()>1,"TAA disabled");
        Scene sc=street();
        a.upload(sc);b.upload(sc);
        Frame f=plan(-151.5f,4.2f);
        f.camera.p.y=1.49f;f.camera.pitch=-.175f;f.camera.fov=2*std::atan(H/5340.f);
        Image before=capture(a,target,f),after=capture(b,target,f);
        save(before,out+"/before.png");save(after,out+"/after.png");
        measure(before,"Before");measure(after,"After");
        Frame sun=f;sun.sun=unit(axis+Vec3{0,.157f,0});
        Image sunset=capture(b,target,sun);
        save(sunset,out+"/low-sun.png");measure(sunset,"Low sun");
        motion(b,target,sun);
        sun.sun=unit(axis*.8f+across*.6f+Vec3{0,.157f,0});
        double side=centre(capture(b,target,sun));
        std::printf("Low sun, same elevation, centre Y oblique %.1f, aligned %.1f\n",side,centre(sunset));
        check(centre(sunset)>side+8,"missing up-road reflection");
        Frame approach=f;
        approach.camera.p=point(-106.f,4.45f,1.49f);
        auto east=capture(b,target,approach);
        save(east,out+"/approach.png");measure(east,"Approach");
        Frame back=f;
        back.camera.p=point(-84.f,-3.f,1.49f);
        back.camera.yaw-=3.14159265f;
        back.sun=unit({-.968f,.11f,-.21f}); // late afternoon preset
        auto west=capture(b,target,back);
        save(west,out+"/outbound.png");measure(west,"Outbound sunset");
        Image field=capture(b,target,plan(-142.8f,4.2f));
        Image cross=capture(b,target,plan(-144.f,4.2f,.005f));
        save(field,out+"/field.png");save(cross,out+"/cross.png");
        auto plaza=capture(b,target,plan(-66.f,20.f));
        save(plaza,out+"/plaza.png");
        // An off-camera canopy blocks direct sun, as on the shop straight.
        auto covered=sc;
        patch(covered,-160,-90,-15,15,rose,Stucco,6);
        b.upload(covered);
        auto shaded=capture(b,target,f);
        save(shaded,out+"/shade.png");measure(shaded,"Shade");
        check(centre(shaded)<centre(after)*.85,"excessive light in shade");
        b.upload(sc);
        bond(field,"Avenue");
        bond(plaza,"Plaza");
        bond(cross,"Drain",125);
        bond(capture(b,target,plan(-142.8f,7.2f,.005f)),"Edge",10,570);
        double oldContrast=contrast(before,f),newContrast=contrast(after,f);
        std::printf("Projected longitudinal joint contrast %.2f -> %.2f\n",oldContrast,newContrast);
        check(newContrast>oldContrast+6,"missing driver detail after TAA");
        check(detail(after,0,80)<detail(after,540,H),"distant aliasing");
        motion(b,target,f);
        f.camera.p+=across*.0007f;
        auto moved=capture(b,target,f);
        std::printf("0.7 mm lateral shift, near/far mean |dY| %.3f/%.3f\n",
                    difference(after,moved,540,H),difference(after,moved,0,80));
        check(difference(after,moved,0,80)<1,"distant subpixel shift");
        Scene whole,split;
        patch(whole,-146,-144,-5,-3,rose);
        patch(split,-146,-145.127f,-5,-3,rose);
        patch(split,-145.127f,-144,-5,-3,rose);
        b.upload(whole);
        auto chart=capture(b,target,plan(-145,-4));
        b.upload(split);
        double delta=difference(chart,capture(b,target,plan(-145,-4)));
        std::printf("Changing chunk origin and split, mean |dY| %.3f\n",delta);
        check(delta<.5,"joint phase changed with chunking");
        Scene control;
        patch(control,-147,-143,3,3.5f,{.31f,.315f,.32f});
        patch(control,-147,-143,3.5f,4,rose,Concrete,.005f);
        patch(control,-147,-143,4,4.5f,rose,Pavers);
        patch(control,-147,-143,4.5f,5,rose,RoadMark,.01f);
        patch(control,-22,-18,3,4,rose);
        patch(control,-22,-18,4,5,rose,Tile);
        patch(control,-147,-143,19,21,rose);
        patch(control,-147,-143,-5,-3,rose,Asphalt,.03f);
        patch(control,-233,-229,3,5,pink);
        a.upload(control);b.upload(control);
        for (Frame test:{plan(-145,4),plan(-20,4),plan(-145,20),plan(-145,-4),plan(-231,4)}) {
            auto old=capture(a,target,test),now=capture(b,target,test);
            check(old==now,"ordinary surface changed");
        }
        for (bool night:{false,true}) {
            auto test=plan(-145,4);
            test.night=night;test.haze=!night;
            auto old=capture(a,target,test),now=capture(b,target,test);
            check(old==now,"ordinary surface changed at night or in haze");
        }
        std::puts("Marsa stone passed, controls identical");
    }
}
