// Production renderer and Metal library. No map, app or extra shader entry points.
#include "Renderer.hpp"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <array>
#include <bitset>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace pearl;
namespace {
constexpr int width=960, height=360;
constexpr float focus=400, origin=-1457.5f, pitch=6.6f;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
struct Pixel { uint8_t b,g,r,a; bool operator==(const Pixel&) const = default; };
using Image=std::vector<Pixel>;

void check(bool ok,const char* reason) {
    if (!ok) { std::fprintf(stderr,"merchants: %s\n",reason); std::exit(1); }
}
void save(const Image& data,const std::string& file,int w=width,int h=height) {
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto provider=CGDataProviderCreateWithData(nullptr,data.data(),data.size()*4,nullptr);
    auto image=CGImageCreate(w,h,8,32,w*4,cs,
        uint32_t(kCGBitmapByteOrder32Little)|uint32_t(kCGImageAlphaPremultipliedFirst),
        provider,nullptr,false,kCGRenderingIntentDefault);
    auto url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:file.c_str()]];
    auto dst=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    check(image && dst,"create PNG");
    CGImageDestinationAddImage(dst,image,nullptr);
    check(CGImageDestinationFinalize(dst),"save PNG");
    CFRelease(dst);CGImageRelease(image);CGDataProviderRelease(provider);CGColorSpaceRelease(cs);
}

// Four red/green bands encode a unique cell independently of illumination.
// A narrow blue centre line makes the motion behind the glass measurable.
void chart(const std::string& path) {
    Image sheet(1024*1024);
    for (int y=0;y<1024;++y) for (int x=0;x<1024;++x) {
        int cell=x/256+4*(y/256);
        bool red=cell&(1<<((y%256)/64));
        Pixel colour=red ? Pixel{8,8,248,255} : Pixel{8,248,8,255};
        if (std::abs(x%256-128)<6) colour={255,8,8,255};
        sheet[y*1024+x]=colour;
    }
    save(sheet,path,1024,1024);
}
struct Time { double cpu,gpu; };
Time draw(Renderer& r,id<MTLTexture> t,const Frame& f) {
    @autoreleasepool {
        using Clock=std::chrono::steady_clock;
        auto start=Clock::now();
        auto cb=r.draw(t,f);
        auto submit=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        check(cb!=nil,"encode");
        [cb waitUntilCompleted];
        if (cb.error) NSLog(@"%@",cb.error);
        check(cb.status==MTLCommandBufferStatusCompleted,"GPU completion");
        return {submit,1000.*(cb.GPUEndTime-cb.GPUStartTime)};
    }
}
Image capture(Renderer& r,id<MTLTexture> t,const Frame& f) {
    draw(r,t,f);
    Image data(width*height);
    [t getBytes:data.data() bytesPerRow:width*4 fromRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0];
    return data;
}

void pane(Mesh& m,float x,float bottom,float w,float h,int quadrant) {
    uint32_t base=m.v.size();
    for (int k:{0,1,3,2}) {
        float u=k&1,v=k>>1;
        m.v.push_back({{x+w*(u-.5f),bottom+h*(1-v),0},{0,0,1},
                       .5f*(quadrant&1)+.006f+.488f*u,.5f*(quadrant>>1)+.006f+.488f*v,
                       {.944f,.944f,.93f},Facade});
    }
    for (int k:{0,1,2,0,2,3}) m.i.push_back(base+k);
}
Scene street(bool sameQuadrant=false) {
    Scene s;
    for (int lod:{0,1}) {
        Mesh m;
        for (int side:{0,1}) {
            float x=side ? 1.65f : -1.65f;
            pane(m,x,.15f,2.822f,3.38f,(lod || sameQuadrant) ? 2 : 2+side);
            pane(m,x,4.f,2.822f,2.65f,side);
        }
        auto id=s.add(std::move(m));
        for (int j=-11;j<=11;++j)
            s.objects.push_back({id,{origin+pitch*j,0,0},0,{1,1,1},{.973f,.96f,.98f},
                                 lod ? 15.f : 0.f,lod ? 220.f : 15.f});
    }
    return s;
}
Frame pose(float x=origin,float y=3.5f,float z=12.f) {
    Frame f; f.camera.p={x,y,z};f.camera.fov=2*std::atan(height/(2*focus));
    f.sun=unit({.49f,.74f,.48f});
    return f;
}
int sx(float x,Vec3 eye) {return int(width*.5f+(x-eye.x)*focus/eye.z);}
int sy(float y,Vec3 eye) {return int(height*.5f+(eye.y-y)*focus/eye.z);}
int identity(const Image& frame,Vec3 eye,float x,bool mirrored=false) {
    int id=0;
    for (int j=0;j<4;++j) {
        int py=sy(.15f+3.38f*(1-(j+.5f)*.25f),eye);
        for (float side:{-.66f,.66f}) {
            int px=sx(x+side,eye);
            if (mirrored) px=width-1-px;
            check(px>=0 && px<width && py>=0 && py<height,"projection");
            auto c=frame[py*width+px];
            check(std::abs(int(c.r)-c.g)>25,"chart band has no readable colour");
            if (side<0) id|=int(c.r>c.g)<<j;
            else check(bool(id&(1<<j))==(c.r>c.g),"room splits across a pane");
        }
    }
    return id;
}
float line(const Image& data,Vec3 eye,float x) {
    int centre=sx(x,eye), total=0,n=0;
    for (int dx=-12;dx<=12;++dx) {
        auto p=data[sy(1.41f,eye)*width+centre+dx];
        if (p.b>std::max(p.r,p.g)+30) {total+=dx;++n;}
    }
    check(n>0,"missing parallax marker");
    return float(total)/n;
}
void continuity(id<MTLDevice> gpu,id<MTLTexture> t,const std::string& path) {
    chart(path+"/chart/textures/Merchants.png");
    Renderer r;check(r.init(gpu,format,path+"/chart"),"chart init");
    Scene s=street();r.upload(s);
    std::bitset<16> rooms;
    std::array<std::bitset<16>,4> previous{};
    int count=0;
    for (int j=-9;j<=9;j+=3) {
        float x=origin+pitch*j;
        auto a=pose(x),b=pose(x+6.173f,2.75f,17.39f),c=pose(x-17.25f,1.7f,61.5f);
        auto near=capture(r,t,a),far=capture(r,t,b),small=capture(r,t,c);
        if (j==0) {save(near,path+"/chart.png");save(far,path+"/moved.png");}
        for (int k=-1;k<=1;++k) {
            std::bitset<16> pair;
            for (float side:{-1.65f,1.65f}) {
                float cx=x+pitch*k+side;
                int id=identity(near,a.camera.p,cx);
                check(id==identity(far,b.camera.p,cx),"room changed across view, culling or LOD");
                check(id==identity(small,c.camera.p,cx),"room changed at coarse mip");
                check(!pair[id],"duplicate room in a bay");
                for (auto recent:previous) check(!recent[id],"room repeated within five adjoining bays");
                pair.set(id);rooms.set(id);++count;
            }
            previous[(count/2)%previous.size()]=pair;
        }
    }
    check(rooms.all(),"not all 16 rooms were visible");
    float x=origin+1.65f;
    auto left=pose(x-5),right=pose(x+5);
    auto a=capture(r,t,left);
    std::reverse(s.objects.begin(),s.objects.end());r.upload(s);
    auto b=capture(r,t,left);
    check(a==b,"instance order changed the image");
    float shift=line(capture(r,t,right),right.camera.p,x)-line(a,left.camera.p,x);
    check(shift>2 && shift<10,"expected shallow parallax");

    // Face away from the street. A synthetic centre mirror fills the middle
    // of the image with the same focal length as the direct view.
    constexpr Vec3 seat{-.365f,1.635f,.08f};
    Mesh mirror;
    float h=2*std::tan(.45f);
    pane(mirror,0,-.5f*h,2*h,h,0);
    for (auto& v:mirror.v) {
        v.p+=seat+Vec3{0,0,-1};v.mat=Chrome;
        v.u=2052.f+(v.u-.006f)/.488f;v.v=(v.v-.006f)/.488f;
    }
    auto forward=pose(origin,seat.y,10);
    auto direct=capture(r,t,forward);
    auto back=pose(origin,seat.y,9);
    back.camera.yaw=3.14159265f;
    back.dynamic.push_back({s.add(std::move(mirror)),back.camera.p+Vec3{seat.x,-seat.y,seat.z},back.camera.yaw});
    r.upload(s);
    auto reflected=capture(r,t,back);save(reflected,path+"/mirror.png");
    for (float side:{-1.65f,1.65f})
        check(identity(direct,forward.camera.p,origin+side)==identity(reflected,forward.camera.p,origin+side,true),
              "rear mirror room mismatch");

    // A single hotel window straddles the origin. Both triangles must still
    // agree, including at a rotated, nonuniformly scaled world placement.
    Scene one;Mesh single;pane(single,0,.15f,2.822f,3.38f,3);
    constexpr Vec3 anchor{1267.25f,0,-938.5f};
    constexpr float angle=.79f;
    one.objects.push_back({one.add(std::move(single)),anchor,angle,{.91f,1,1.1f}});
    r.upload(one);
    auto singleRoom=[&](float offset) {
        auto view=pose(offset,1.8f,9);
        Vec3 eye=view.camera.p;
        view.camera.p=anchor+pearl::right(angle)*offset-pearl::forward(angle)*eye.z+Vec3{0,eye.y,0};
        view.camera.yaw=angle;
        return identity(capture(r,t,view),eye,0);
    };
    check(singleRoom(-3.46f)==singleRoom(2.38f),"single room changed");
    std::printf("chart %zu rooms, %d panes stable, reorder exact, parallax %.2f px, mirror matched\n",
                rooms.count(),count,shift);
}

struct Diff { double mean, signedMean; };
Diff compare(const Image& a,const Image& b,int l,int top,int r,int bottom) {
    double sum=0,change=0;
    for (int y=top;y<bottom;++y) for (int x=l;x<r;++x) {
        auto p=a[y*width+x],q=b[y*width+x];
        for (int delta:{p.r-q.r,p.g-q.g,p.b-q.b}) {
            sum+=std::abs(delta);change+=delta;
        }
    }
    double n=(r-l)*(bottom-top)*3;
    return {sum/n,change/n};
}
void timing(Renderer& legacy,Renderer& retail,id<MTLTexture> target,const Frame& frame) {
    constexpr int n=15;
    std::array<double,n> cpu[2],gpu[2];
    for (int j=-2;j<n;++j) for (int k=0;k<2;++k) {
        int i=(j+k+2)%2;
        Time t=draw(i ? retail : legacy,target,frame);
        if (j<0) continue;
        cpu[i][j]=t.cpu;gpu[i][j]=t.gpu;
    }
    auto median=[](auto& v){std::sort(v.begin(),v.end());return v[n/2];};
    double oldCPU=median(cpu[0]),newCPU=median(cpu[1]),oldGPU=median(gpu[0]),newGPU=median(gpu[1]);
    std::printf("%d interleaved pairs, %dx%d legacy/retail medians ms, CPU submit %.3f/%.3f GPU %.3f/%.3f\n",
                n,width,height,oldCPU,newCPU,oldGPU,newGPU);
}
void photos(id<MTLDevice> gpu,id<MTLTexture> t,const std::string& path) {
    Renderer legacy,retail;
    check(legacy.init(gpu,format,path+"/legacy") && retail.init(gpu,format,path+"/retail"),"photo init");
    auto s=street();
    legacy.upload(s);retail.upload(s);
    auto f=pose();
    auto old=capture(legacy,t,f),now=capture(retail,t,f);
    save(old,path+"/legacy.png");save(now,path+"/retail.png");
    auto upper=compare(now,old,0,75,width,155);
    auto lower=compare(now,old,0,188,width,286);
    check(upper.mean==0,"residential pixels changed");
    check(lower.mean>8 && lower.signedMean < -5,"expected darker, distinct displays");
    legacy.upload(street(true));
    auto both=capture(legacy,t,f);
    check(compare(both,old,390,185,450,285).mean==0 && compare(both,old,510,185,570,285).mean>8,
          "legacy shop quadrants no longer select separate pictures");
    legacy.upload(s);
    // A moving copy can share a draw batch with the static shops. Its tint
    // remains a colour and its original lower quadrants remain in use.
    auto moving=f;
    moving.dynamic.push_back({0,{origin,0,2},0,{1,1,1},{.81f,.74f,.94f}});
    auto dynamicOld=capture(legacy,t,moving),dynamicNew=capture(retail,t,moving);
    check(compare(dynamicOld,dynamicNew,514,200,565,290).mean==0,"dynamic tint or bank changed");
    timing(legacy,retail,t,f);
    auto along=pose(origin-7,1.7f,5.8f);along.camera.yaw=1.f;
    save(capture(retail,t,along),path+"/oblique.png");

    Mesh water;
    for (Vec3 p:{Vec3{-60,-1.5f,0},{60,-1.5f,0},{60,-1.5f,25},{-60,-1.5f,25}})
        water.v.push_back({p,{0,1,0},0,0,{.11f,.38f,.49f},Water});
    water.i={0,1,2,0,2,3};
    s.objects.push_back({s.add(std::move(water)),{origin,0,0}});
    retail.upload(s);legacy.upload(s);
    f=pose(origin,1.635f,18.f);
    auto pond=capture(retail,t,f);save(pond,path+"/water.png");
    auto reflection=compare(pond,capture(legacy,t,f),100,289,860,350);
    check(reflection.mean>1,"waterfront pass missed storefronts");
    std::printf("legacy quadrants OK, residential delta %.2f, shops mean absolute %.2f signed %.2f, water delta %.2f\n",
                upper.mean,lower.mean,lower.signedMean,reflection.mean);
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        check(argc==2,"expected output directory");
        setenv("PEARL_TAA","0",1);setenv("PEARL_OPTICS","0",1);unsetenv("PEARL_MIRRORS");
        auto gpu=MTLCreateSystemDefaultDevice();
        check(gpu!=nil,"Metal device");
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:width height:height mipmapped:NO];
        desc.storageMode=MTLStorageModeShared;desc.usage=MTLTextureUsageRenderTarget;
        auto target=[gpu newTextureWithDescriptor:desc];check(target!=nil,"target");
        std::printf("Metal %s\n",gpu.name.UTF8String);
        continuity(gpu,target,argv[1]);
        photos(gpu,target,argv[1]);
    }
}
