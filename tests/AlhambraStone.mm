// Focused Metal proof. Synthetic panels use the actual road tint and projection.
#include "Renderer.hpp"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace pearl;
constexpr int W=960,H=480;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
constexpr Color stone{.50f,.495f,.485f},ordinary{.31f,.315f,.324f};
constexpr Vec3 origin{140.65f,0,78.73f},across{-.157611f,0,.987501f};
struct Pixel { uint8_t b,g,r,a; bool operator==(const Pixel&) const = default; };
using Image=std::vector<Pixel>;
float y(Pixel p) { return .3f*p.r+.57f*p.g+.13f*p.b; }
void check(bool ok,const char* what) {
    if (!ok) { std::fprintf(stderr,"Alhambra stone failed: %s\n",what); std::exit(1); }
}
void save(const Image& im,const std::string& file) {
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto data=CGDataProviderCreateWithData(nullptr,im.data(),im.size()*4,nullptr);
    auto cg=CGImageCreate(W,H,8,32,W*4,cs,uint32_t(kCGBitmapByteOrder32Little)|
        uint32_t(kCGImageAlphaPremultipliedFirst),data,nullptr,false,kCGRenderingIntentDefault);
    auto url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:file.c_str()]];
    auto dest=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    check(cg && dest,"PNG creation");
    CGImageDestinationAddImage(dest,cg,nullptr);
    check(CGImageDestinationFinalize(dest),"PNG write");
    CFRelease(dest); CGImageRelease(cg); CGDataProviderRelease(data); CGColorSpaceRelease(cs);
}
Image draw(Renderer& renderer,id<MTLTexture> t,const Frame& f,bool reset=true) {
    if (reset) renderer.resetTemporalHistory();
    unsigned frames=reset ? renderer.temporalWarmupFrames() : 1;
    for (unsigned k=0;k<frames;++k) @autoreleasepool {
        auto cb=renderer.draw(t,f);
        [cb waitUntilCompleted];
        if (cb.error) NSLog(@"%@",cb.error);
        check(cb && cb.status==MTLCommandBufferStatusCompleted,"GPU completion");
    }
    Image im(W*H);
    [t getBytes:im.data() bytesPerRow:W*4 fromRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0];
    return im;
}
void panel(Scene& s,float left,float right,float front,float back,Material m=Asphalt,
           Color c=stone,float h=0,float offset=0,Vec3 normal={0,1,0}) {
    Mesh mesh;
    Vec3 centre{(left+right)/2,0,(front+back)/2};
    for (float x:{left,right}) for (float z:{front,back})
        mesh.v.push_back({Vec3{x,h,z}-centre,normal,x*.25f+offset,z*.25f,c,m});
    mesh.i={0,1,2,1,3,2};
    s.objects.push_back({s.add(std::move(mesh)),centre});
}
Frame chart(Vec3 centre) {
    Frame f;
    f.camera={centre+Vec3{0,2,0},std::atan2(-across.x,across.z),-1.57079633f,0,2*std::atan(.24f)};
    return f; // 2 mm per pixel
}
struct Mean {
    double total=0;
    int n=0;
    void add(double d) { total+=d; ++n; }
    double get() const { check(n>0,"empty sample"); return total/n; }
};
double delta(const Image& a,const Image& b,int top=0,int end=H) {
    Mean m;
    for (int j=top;j<end;++j) for (int i=W/4;i<3*W/4;++i)
        m.add(std::abs(y(a[j*W+i])-y(b[j*W+i])));
    return m.get();
}
double detail(const Image& a,int top,int end) {
    Mean m;
    for (int j=top;j<end;++j) for (int i=W/4;i<3*W/4;++i)
        m.add(std::abs(y(a[j*W+i])-y(a[j*W+i-1])));
    return m.get();
}
// Sample circular arcs, the clipped return from the preceding row and
// the uncut key. Straight courses or isolated full circles fail this chart.
void pattern(const Image& a) {
    Mean seams[7],faces[7],key,edge,inside,red,green,blue,split,whole;
    for (int j=0;j<H;++j) for (int i=0;i<W;++i) {
        auto p=a[j*W+i];
        red.add(p.r); green.add(p.g); blue.add(p.b);
        float u=(i+.5f-W/2)*.002f,v=(j+.5f-H/2)*.002f+.4f;
        float r=std::hypot(u,v),d=std::hypot(std::abs(u)-.6928203f,v+.4f)-.8f;
        if (v>.08f && v<.31f) {
            if (std::abs(d)<.002f) edge.add(y(p));
            if (d>.017f && d<.033f) inside.add(y(p));
        }
        if (std::abs(u)>.48f*v) continue;
        if (r>.045f && r<.135f) key.add(y(p));
        for (int k=0;k<7;++k) {
            float s=r-(.164f+.106f*k);
            if (std::abs(s)<.002f) seams[k].add(y(p));
            if (s<-.024f && s>-.067f) {
                faces[k].add(y(p));
                if (k && std::abs(u)<.011f) (k%2 ? whole : split).add(y(p));
            }
        }
    }
    std::printf("Chart RGB %.1f %.1f %.1f, key %.1f, return %.1f / %.1f, arc contrasts",
        red.get(),green.get(),blue.get(),key.get(),edge.get(),inside.get());
    for (int k=0;k<7;++k) std::printf(" %.1f",faces[k].get()-seams[k].get());
    std::puts("");
    check(std::abs(red.get()-blue.get())<21,"stone colour cast");
    check(key.get()>faces[3].get()+10 && key.get()<faces[3].get()+52,"key contrast");
    check(edge.get()+6<inside.get(),"interlocking return");
    std::printf("Central joints %.1f, alternate uncut faces %.1f\n",split.get(),whole.get());
    check(split.get()+4<whole.get(),"missing staggered head joints");
    for (int k=0;k<7;++k) check(seams[k].get()+6<faces[k].get(),"concentric courses");
}

void controls(Renderer& a,Renderer& b,id<MTLTexture> t) {
    Scene sc;
    panel(sc,138,140,77,81,Asphalt,ordinary);
    panel(sc,140,140.2f,77,81,RoadMark);
    panel(sc,140.2f,140.4f,77,81,Metal);
    panel(sc,140.4f,140.6f,77,81,Pavers);
    panel(sc,140.6f,140.8f,77,81,Paint);
    panel(sc,140.8f,141,77,81,Concrete);
    panel(sc,141,141.2f,77,81,Asphalt,stone,.12f);
    panel(sc,141.2f,141.4f,77,81,Asphalt,stone,0,.1f);
    panel(sc,141.4f,142,77,81,Asphalt,stone,0,0,{0,.8f,.6f});
    panel(sc,202,206,77,81);
    panel(sc,138,143,67,71,Asphalt,{.26f,.29f,.30f});
    panel(sc,138,143,82,86);
    Frame f=chart({140,0,84});
    f.dynamic.push_back(sc.objects.back());
    sc.objects.pop_back();
    a.upload(sc); b.upload(sc);
    for (Frame view:{chart(origin),chart({204,0,79}),chart({140,0,69}),f}) {
        check(draw(a,t,view)==draw(b,t,view),"excluded surface changed");
    }
    for (bool night:{false,true}) {
        f=chart(origin); f.haze=!night; f.night=night;
        check(draw(a,t,f)==draw(b,t,f),"excluded surface changed in haze or night");
    }
    std::puts("Negative controls byte-identical");
}

void mirror(Renderer& a,Renderer& b,id<MTLTexture> t,const std::string& out) {
    // Only the cabin camera can see this patch. UV 2052 tags a centre mirror.
    Scene sc;
    panel(sc,112,168,80,133);
    Mesh mirror;
    for (float u:{0.f,1.f}) for (float v:{0.f,1.f})
        mirror.v.push_back({{-.365f+(u-.5f)*.72f,1.635f+(.5f-v)*.36f,-.57f},
                            {0,0,1},2052+u,v,{1,1,1},Chrome});
    mirror.i={0,1,2,1,3,2};
    Frame f;
    f.dynamic.push_back({sc.add(std::move(mirror)),origin});
    f.camera={origin+Vec3{-.365f,1.635f,.08f},0,0,0,.7f};
    a.upload(sc); b.upload(sc);
    auto old=draw(a,t,f),now=draw(b,t,f);
    save(now,out+"/rear.png");
    std::printf("Rear road delta %.2f, sky %.2f\n",delta(old,now,310,380),delta(old,now,110,180));
    check(delta(old,now,310,380)>1 && delta(old,now,110,180)==0,"rear-view material");
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        check(argc==2,"output directory");
        std::string out=argv[1];
        auto gpu=MTLCreateSystemDefaultDevice();
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:W height:H mipmapped:NO];
        d.storageMode=MTLStorageModeShared; d.usage=MTLTextureUsageRenderTarget;
        auto t=[gpu newTextureWithDescriptor:d];
        check(t!=nil,"render target");
        Renderer a,b;
        check(a.init(gpu,format,out+"/control") && b.init(gpu,format,out+"/stone"),"Metal pipelines");
        check(b.temporalWarmupFrames()>1,"TAA");
        Scene sc;
        panel(sc,80,198,46,284);
        a.upload(sc); b.upload(sc);
        auto plan=chart(origin+across*.4f);
        auto field=draw(b,t,plan);
        save(field,out+"/fan.png");
        pattern(field);
        Scene split;
        panel(split,138,140.88f,76,81);
        panel(split,140.88f,143,76,81);
        b.upload(split);
        double diff=delta(field,draw(b,t,plan));
        std::printf("Changing chunk origin and split, mean delta %.3f\n",diff);
        check(diff<.6,"chunk phase");
        Scene patch;
        panel(patch,138,143,76,81,Asphalt,{.50f,.495f,.475f},.003f);
        b.upload(patch);
        Frame raised=plan;
        raised.camera.p.y+=.003f;
        check(delta(field,draw(b,t,raised))<.6,"repair patch intrudes");
        b.upload(sc);
        Frame frontage=plan;
        frontage.camera.p=origin+across*5.5f+Vec3{0,1.635f,0};
        frontage.camera.pitch=-.30f;
        frontage.camera.fov=.45f;
        save(draw(b,t,frontage),out+"/frontage.png");
        Frame f;
        f.camera={origin+Vec3{0,1.635f,0},2.81f,-.37f,0,.65f};
        auto road=draw(b,t,f);
        save(road,out+"/oblique.png");
        double near=detail(road,360,H),far=detail(road,0,24);
        std::printf("Oblique horizontal contrast, near %.2f, far %.2f\n",near,far);
        check(near>1 && far<near*.4,"projected joint fade");
        f.camera.p+=right(f.camera.yaw)*.0008f;
        auto moved=draw(b,t,f);
        double close=delta(road,moved,360,H),mid=delta(road,moved,165,265),distant=delta(road,moved,0,24);
        std::printf("0.8 mm sidestep, near/middle/far mean delta %.3f / %.3f / %.3f\n",close,mid,distant);
        check(close<4 && mid<2 && distant<1,"subpixel stability");
        double worst=0;
        for (int j=0;j<8;++j) {
            f.camera.p+=forward(f.camera.yaw)*.075f;
            f.time+=1.f/60;
            auto next=draw(b,t,f,false);
            worst=std::max(worst,delta(moved,next,0,24));
            moved.swap(next);
        }
        std::printf("4.5 m/s worst distant frame delta %.3f\n",worst);
        check(worst<2,"distant motion shimmer");
        auto clear=draw(b,t,f);
        for (bool night:{false,true}) {
            f.night=night; f.haze=!night;
            auto now=draw(b,t,f);
            save(now,out+(night ? "/night.png" : "/haze.png"));
            check(delta(now,draw(a,t,f),330,H)>1,"night or haze lost stone");
            check(delta(now,clear)>1,"unchanged lighting");
        }
        controls(a,b,t);
        mirror(a,b,t,out);
        Renderer bare;
        check(bare.init(gpu,format,out+"/bare"),"procedural fallback");
        bare.upload(sc);
        pattern(draw(bare,t,plan));
        std::puts("Alhambra stone passed");
    }
}
