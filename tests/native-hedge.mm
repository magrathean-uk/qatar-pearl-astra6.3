// Clipped hedge leaf material (docs/Hedge.md). Production renderer and Metal
// library with synthetic patches; no map, app or island build.
#include "Renderer.hpp"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace pearl;
namespace {
constexpr int width=960, height=540;
constexpr float focus=640;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
constexpr float clippedV=-65536.f;   // LandscapeSmall.cpp, LandscapeFurniture.cpp, Hedge.metal.h
struct Pixel { uint8_t b,g,r,a; bool operator==(const Pixel&) const = default; };
using Image=std::vector<Pixel>;

void check(bool ok,const char* reason) {
    if (!ok) { std::fprintf(stderr,"hedge: %s\n",reason); std::exit(1); }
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

// A clipped box hedge: two flanks, flat top and end caps, finely tessellated
// like the near templates. Abraj body and sunlit-top tints.
void quad(Mesh& m,Vec3 o,Vec3 a,Vec3 b,Vec3 n,Color c,bool clipped,int sa,int sb) {
    uint32_t base=uint32_t(m.v.size());
    for (int j=0;j<=sb;++j) for (int i=0;i<=sa;++i) {
        float s=float(i)/sa, t=float(j)/sb;
        m.v.push_back({o+a*s+b*t,n,.05f+.9f*s,clipped ? clippedV : .05f+.9f*t,c,Leaves});
    }
    bool flip=dot(cross(a,b),n)<0;
    for (int j=0;j<sb;++j) for (int i=0;i<sa;++i) {
        uint32_t p=base+j*(sa+1)+i, q=p+1, r=p+(sa+1), s=r+1;
        if (flip) m.i.insert(m.i.end(),{p,r,q,q,r,s});
        else m.i.insert(m.i.end(),{p,q,r,q,s,r});
    }
}
Mesh hedge(bool clipped,float L=2.4f,float H=1.f,float W=.9f,float y0=0.f) {
    Mesh m;
    const Color body{.15f,.29f,.062f}, top{.23f,.39f,.075f};
    float hw=W*.5f;
    for (float s:{-1.f,1.f}) {
        quad(m,{-L*.5f,y0,s*hw},{L,0,0},{0,H,0},{0,0,s},body,clipped,12,6);
        quad(m,{s*L*.5f,y0,-hw},{0,0,W},{0,H,0},{s,0,0},body,clipped,4,6);
    }
    quad(m,{-L*.5f,y0+H,-hw},{L,0,0},{0,0,W},{0,1,0},top,clipped,12,4);
    return m;
}
// Plump clipped cone like the Abraj median topiary: smooth normals around.
Mesh cone(bool clipped,float H=3.1f,float R=.7f) {
    Mesh m;
    const int S=24,T=10;
    for (int j=0;j<=T;++j) for (int k=0;k<=S;++k) {
        float t=float(j)/T, a=6.2831853f*k/S, r=R*(1-t)*(1+.26f*std::sin(t*3.14159265f))+.002f;
        Vec3 d{std::cos(a),0,std::sin(a)};
        Color c{.15f+.08f*t,.29f+.1f*t,.062f+.013f*t};
        m.v.push_back({{d.x*r,.16f+(H-.16f)*t,d.z*r},unit(d*(H-.16f)+Vec3{0,R,0}),
                       .05f+.9f*k/S,clipped ? clippedV : .05f+.9f*t,c,Leaves});
    }
    for (int j=0;j<T;++j) for (int k=0;k<S;++k) {
        uint32_t a=j*(S+1)+k, b=a+1, c=a+(S+1), d=c+1;
        m.i.insert(m.i.end(),{a,c,d,a,d,b});
    }
    return m;
}
Mesh ground() {
    Mesh m;
    for (Vec3 p:{Vec3{-30,0,-30},{30,0,-30},{30,0,30},{-30,0,30}})
        m.v.push_back({p,{0,1,0},p.x*.5f,p.z*.5f,{.62f,.58f,.52f},Concrete});
    m.i={0,2,1,0,3,2};
    return m;
}
Scene patch(bool clipped,Vec3 at={0,0,0},float yaw=0,float y0=0) {
    Scene s;
    s.objects.push_back({s.add(ground()),{0,-.002f,0}});
    s.objects.push_back({s.add(hedge(clipped,2.4f,1.f,.9f,y0)),at,yaw});
    return s;
}
Frame pose(Vec3 eye={0,1.75f,2.9f},float pitch=-.42f) {
    Frame f;f.camera.p=eye;f.camera.pitch=pitch;f.camera.fov=2*std::atan(height/(2*focus));
    f.sun=unit({.42f,.78f,.47f});
    f.time=12.f;
    return f;
}
struct Box { int l,t,r,b; };
// Select the visible planes from their corners. A colour cut split both
// faces under calibrated midday light and let two overlapping samples pass.
// At yaw zero the farthest pair of corners sets the inscribed width.
Box region(const Frame& frame, bool topFace, float inset=.2f, float base=0) {
    const Camera& c=frame.camera;
    auto edge=[&](float y,float z) {
        float up=y+base-c.p.y, ahead=c.p.z-z;
        float d=ahead*std::cos(c.pitch)+up*std::sin(c.pitch);
        float dy=up*std::cos(c.pitch)-ahead*std::sin(c.pitch);
        return std::pair{height*.5f-focus*dy/d,focus*1.2f/d};
    };
    auto a=topFace?edge(1,-.45f):edge(1,.45f);
    auto b=topFace?edge(1,.45f):edge(0,.45f);
    float half=(1-2*inset)*std::min(a.second,b.second);
    float pad=(b.first-a.first)*inset;
    Box q{int(std::ceil(width*.5f-half)), int(std::ceil(a.first+pad)),
          int(width*.5f+half), int(b.first-pad)};
    check(q.l>=0 && q.t>=0 && q.r<=width && q.b<=height && q.r-q.l>20 && q.b-q.t>8,
          "hedge plane projects outside the fixture");
    return q;
}
float lum(Pixel p) { return .3f*p.r+.57f*p.g+.13f*p.b; }
struct Stats { double r,g,b,mean,detail,dark,bright,peak; };
Stats stats(const Image& im,Box q) {
    Stats s{};
    std::vector<float> ls;
    double n=0;
    for (int y=q.t;y<q.b;++y) for (int x=q.l;x<q.r;++x) {
        Pixel p=im[y*width+x];
        s.r+=p.r;s.g+=p.g;s.b+=p.b;n++;ls.push_back(lum(p));
        s.peak=std::max<double>(s.peak,std::max({p.r,p.g,p.b}));
        if (x>q.l && y>q.t) {
            float local=lum(p)-.5f*(lum(im[y*width+x-1])+lum(im[(y-1)*width+x]));
            s.detail+=std::abs(local);
        }
    }
    s.r/=n;s.g/=n;s.b/=n;s.detail/=n;
    std::sort(ls.begin(),ls.end());
    for (float v:ls) s.mean+=v;
    s.mean/=n;
    size_t k=ls.size()/20;
    for (size_t i=0;i<k;++i) {s.dark+=ls[i];s.bright+=ls[ls.size()-1-i];}
    s.dark/=double(k);s.bright/=double(k);
    return s;
}
double diff(const Image& a,const Image& b,Box q) {
    double sum=0;
    for (int y=q.t;y<q.b;++y) for (int x=q.l;x<q.r;++x) {
        Pixel p=a[y*width+x],o=b[y*width+x];
        sum+=std::abs(p.r-o.r)+std::abs(p.g-o.g)+std::abs(p.b-o.b);
    }
    return sum/(3.*(q.r-q.l)*(q.b-q.t));
}
Image beside(const Image& a,const Image& b) {
    Image out(width*2*height);
    for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
        out[y*width*2+x]=a[y*width+x];out[y*width*2+width+x]=b[y*width+x];
    }
    return out;
}
void report(const char* name,const Stats& s) {
    std::printf("%-12s rgb %.1f %.1f %.1f  mean %.1f  detail %.2f  dark5%% %.1f  bright5%% %.1f  peak %.0f\n",
                name,s.r,s.g,s.b,s.mean,s.detail,s.dark,s.bright,s.peak);
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        check(argc==2,"expected output directory");
        std::string out=argv[1];
        setenv("PEARL_TAA","0",1);setenv("PEARL_OPTICS","0",1);unsetenv("PEARL_MIRRORS");
        auto gpu=MTLCreateSystemDefaultDevice();
        check(gpu!=nil,"Metal device");
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:width height:height mipmapped:NO];
        desc.storageMode=MTLStorageModeShared;desc.usage=MTLTextureUsageRenderTarget;
        auto target=[gpu newTextureWithDescriptor:desc];check(target!=nil,"target");
        std::printf("Metal %s\n",gpu.name.UTF8String);
        Renderer plain,leafy;
        check(plain.init(gpu,format,out+"/plain") && leafy.init(gpu,format,out+"/hedge"),"init");

        Frame f=pose();
        auto render=[&](Renderer& r,bool clipped,const Frame& at,Vec3 p={0,0,0},float yaw=0,float y0=0) {
            r.upload(patch(clipped,p,yaw,y0));
            return capture(r,target,at);
        };
        Image oldTagged=render(plain,true,f), oldPlain=render(plain,false,f);
        Image newTagged=render(leafy,true,f), newPlain=render(leafy,false,f);
        Box face=region(f,false), top=region(f,true,.25f);
        check(top.b<=face.t,"top and flank samples overlap");
        std::printf("face %d,%d-%d,%d top %d,%d-%d,%d\n",face.l,face.t,face.r,face.b,top.l,top.t,top.r,top.b);
        save(oldTagged,out+"/before.png");save(newTagged,out+"/after.png");
        save(beside(oldTagged,newTagged),out+"/pair.png",2*width);

        // No tile: the tagged body renders exactly as an ordinary solid leaf body.
        check(oldTagged==oldPlain,"tagged hedge changed without Hedge.png");
        // With the tile: only tagged foliage changes.
        check(newPlain==oldPlain,"untagged solid Leaves changed with Hedge.png present");
        Stats a=stats(oldTagged,face), b=stats(newTagged,face), c=stats(oldTagged,top), d=stats(newTagged,top);
        report("face before",a);report("face after",b);report("top before",c);report("top after",d);
        for (const Stats* s:{&b,&d}) {
            check(s->g>s->r && s->r>s->b,"clipped leaf hue left warm olive green");
            check(s->peak<250,"blown white highlight on the clipped hedge");
            check(s->dark>3,"pitch black leaf gaps");
            check(s->bright>s->dark*1.7,"too little light and shade between leaves");
        }
        check(b.detail>a.detail*2.5 && b.detail>2.5,"flank lacks fine leaf relief");
        check(d.detail>c.detail*2.5 && d.detail>2.5,"lit top lacks fine leaf relief");
        check(b.mean>a.mean*.6 && b.mean<a.mean*1.45 && d.mean>c.mean*.6 && d.mean<c.mean*1.45,
              "clipped hedge tone drifted from its tint");
        check(d.mean>b.mean,"sunlit top no lighter than the flank");

        // World lock: the symmetric body turned half a revolution about its
        // centre keeps the same texture; UV mapping would mirror it.
        Image turned=render(leafy,true,f,{0,0,0},3.14159265f);
        double lock=diff(turned,newTagged,face);
        check(lock<1.5,"clipped leaf texture follows the instance instead of the world");
        // The same body moved by 0.37 m along its face keeps the leaves where
        // they are in the world (static plantings only; hedges never move).
        Image moved=render(leafy,true,f,{.37f,0,0});
        double slide=diff(moved,newTagged,face);
        std::printf("world lock %.2f, moved %.2f\n",lock,slide);
        check(slide<1.5,"texture did not stay in the world when the body moved");

        // No clipped wind: a tagged body high enough for the breeze holds still,
        // the same untagged body moves.
        Frame high=pose({0,6.25f,2.9f});
        Frame later=high;later.time+=2.35f;
        Image t0=render(leafy,true,high,{0,0,0},0,4.5f), t1=capture(leafy,target,later);
        Box upper=region(high,false,.1f,4.5f);
        Image p0=render(leafy,false,high,{0,0,0},0,4.5f), p1=capture(leafy,target,later);
        double still=diff(t0,t1,upper), sway=diff(p0,p1,upper);
        check(still==0,"tagged clipped hedge moved in the breeze");
        check(sway>.05,"control: untagged high foliage should sway");

        // A clipped cone: smooth blend between the side projections.
        auto conical=[&](Renderer& r) {
            Scene s;s.objects.push_back({s.add(ground()),{0,-.002f,0}});
            s.objects.push_back({s.add(cone(true)),{0,0,-.6f}});
            r.upload(s);
            return capture(r,target,pose({0,1.9f,3.4f},-.05f));
        };
        Image coneOld=conical(plain), coneNew=conical(leafy);
        save(beside(coneOld,coneNew),out+"/cone.png",2*width);
        // Centre of the planted cone, below its narrow tip and above its foot.
        Box coneFace{width/2-45,height/2-69,width/2+45,height/2+69};
        Stats co=stats(coneOld,coneFace), cn=stats(coneNew,coneFace);
        report("cone before",co);report("cone after",cn);
        check(cn.g>cn.r && cn.r>cn.b && cn.peak<250 && cn.detail>co.detail*2.5,"clipped cone material");

        // Distance views for the lead; the relief fades by 55 m.
        Frame far=pose({0,2.2f,24.f},-.08f);
        Image farOld=render(plain,true,far), farNew=render(leafy,true,far);
        save(beside(farOld,farNew),out+"/far.png",2*width);
        Box farFace=region(far,false,.1f);
        Stats e=stats(farOld,farFace), g=stats(farNew,farFace);
        report("far before",e);report("far after",g);
        check(g.mean>e.mean*.6 && g.mean<e.mean*1.45,"far hedge tone drifted");

        // Diagnostic timing: a hedge filling most of the frame, interleaved.
        Frame close=pose({0,1.1f,1.6f},-.2f);
        plain.upload(patch(true));leafy.upload(patch(true));
        constexpr int n=15;
        std::array<double,n> gpuT[2];
        for (int j=-2;j<n;++j) for (int k=0;k<2;++k) {
            int i=(j+k+2)%2;
            Time t=draw(i ? leafy : plain,target,close);
            if (j>=0) gpuT[i][j]=t.gpu;
        }
        auto median=[](auto& v){std::sort(v.begin(),v.end());return v[n/2];};
        double g0=median(gpuT[0]), g1=median(gpuT[1]);
        save(capture(leafy,target,close),out+"/close.png");
        std::printf("fallback exact, untagged exact, world lock %.2f, moved %.2f, breeze tagged %.2f untagged %.2f\n",
                    lock,slide,still,sway);
        std::printf("%d interleaved pairs %dx%d close-up GPU median ms plain/hedge %.3f/%.3f\n",n,width,height,g0,g1);
    }
}
