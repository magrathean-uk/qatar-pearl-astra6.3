// Native-resolution sign atlas: loader unit checks plus a small synthetic
// scene through the production Renderer and Metal library. No map or app.
#include "Renderer.hpp"
#include "SignTexture.hpp"
#include "SignsAtlas.hpp"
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
constexpr float focus=700, eyeY=1.6f;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
struct Pixel { uint8_t b,g,r,a; bool operator==(const Pixel&) const = default; };
using Image=std::vector<Pixel>;

void check(bool ok,const char* reason) {
    if (!ok) { std::fprintf(stderr,"signs: FAIL %s\n",reason); std::exit(1); }
}
NSString* ns(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()]; }

bool savePNG(CGImageRef image,const std::string& file) {
    auto dst=CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:ns(file)],CFSTR("public.png"),1,nullptr);
    if (!dst) return false;
    CGImageDestinationAddImage(dst,image,nullptr);
    bool ok=CGImageDestinationFinalize(dst);
    CFRelease(dst);
    return ok;
}
void save(const Image& data,const std::string& file) {
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto provider=CGDataProviderCreateWithData(nullptr,data.data(),data.size()*4,nullptr);
    auto image=CGImageCreate(width,height,8,32,width*4,cs,
        uint32_t(kCGBitmapByteOrder32Little)|uint32_t(kCGImageAlphaPremultipliedFirst),
        provider,nullptr,false,kCGRenderingIntentDefault);
    check(image && savePNG(image,file),"save PNG");
    CGImageRelease(image);CGDataProviderRelease(provider);CGColorSpaceRelease(cs);
}
// RGBA sRGB bytes, tightly packed.
void saveRGBA(const std::vector<uint8_t>& px,size_t w,size_t h,const std::string& file) {
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto ctx=CGBitmapContextCreate((void*)px.data(),w,h,8,w*4,cs,kCGImageAlphaPremultipliedLast);
    auto image=CGBitmapContextCreateImage(ctx);
    check(image && savePNG(image,file),"save chart PNG");
    CGImageRelease(image);CGContextRelease(ctx);CGColorSpaceRelease(cs);
}
// The pre-change renderer path: ImageIO thumbnail to 1024 at high quality.
void legacySheet(const std::string& from,const std::string& to) {
    auto src=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:ns(from)],nullptr);
    check(src,"open Sign.png");
    NSDictionary* o=@{(__bridge NSString*)kCGImageSourceCreateThumbnailFromImageAlways:@YES,
                      (__bridge NSString*)kCGImageSourceCreateThumbnailWithTransform:@YES,
                      (__bridge NSString*)kCGImageSourceThumbnailMaxPixelSize:@1024};
    auto img=CGImageSourceCreateThumbnailAtIndex(src,0,(__bridge CFDictionaryRef)o);
    CFRelease(src);
    check(img && CGImageGetWidth(img)==1024 && savePNG(img,to),"legacy 1024 sheet");
    CGImageRelease(img);
}
std::vector<uint8_t> readLevel(id<MTLDevice> gpu,id<MTLCommandQueue> q,id<MTLTexture> t,NSUInteger level) {
    NSUInteger s=std::max<NSUInteger>(1,t.width>>level);
    id<MTLBuffer> b=[gpu newBufferWithLength:s*s*4 options:MTLResourceStorageModeShared];
    auto cmd=[q commandBuffer];auto blit=[cmd blitCommandEncoder];
    [blit copyFromTexture:t sourceSlice:0 sourceLevel:level sourceOrigin:MTLOriginMake(0,0,0)
               sourceSize:MTLSizeMake(s,s,1) toBuffer:b destinationOffset:0
      destinationBytesPerRow:s*4 destinationBytesPerImage:s*s*4];
    [blit endEncoding];[cmd commit];[cmd waitUntilCompleted];
    auto p=static_cast<uint8_t*>(b.contents);
    return {p,p+s*s*4};
}

void loaderChecks(id<MTLDevice> gpu,const std::string& sheet,const std::string& out) {
    auto q=[gpu newCommandQueue];
    auto t0=std::chrono::steady_clock::now();
    id<MTLTexture> t=signtex::load(gpu,q,ns(sheet));
    double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
    check(t!=nil,"native load");
    check(t.width==4096 && t.height==4096 && t.textureType==MTLTextureType2D,"native 4096 2D texture");
    check(t.mipmapLevelCount==13,"full mip chain");
    check(t.pixelFormat==MTLPixelFormatRGBA8Unorm_sRGB,"sRGB format");
    check(t.storageMode==MTLStorageModePrivate,"private storage");
    double mib=t.allocatedSize/1048576.0;
    check(mib<95,"allocation under 95 MiB");
    // Bytes are the sheet's own sRGB encoding, untouched (opaque sheet).
    auto level0=readLevel(gpu,q,t,0);
    auto src=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:ns(sheet)],nullptr);
    auto img=CGImageSourceCreateImageAtIndex(src,0,nullptr);CFRelease(src);
    check(CGImageGetWidth(img)==4096,"source width");
    std::vector<uint8_t> ref(4096*4096*4);
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto ctx=CGBitmapContextCreate(ref.data(),4096,4096,8,4096*4,cs,kCGImageAlphaPremultipliedLast);
    CGContextSetBlendMode(ctx,kCGBlendModeCopy);
    CGContextDrawImage(ctx,CGRectMake(0,0,4096,4096),img);
    CGContextRelease(ctx);CGColorSpaceRelease(cs);CGImageRelease(img);
    check(level0==ref,"level 0 equals the sRGB decode of Sign.png");
    // Missing and corrupt sheets fall back; the placeholder is 1x1.
    check(signtex::load(gpu,q,ns(out+"/missing.png"))==nil,"missing file -> nil");
    [[NSData dataWithBytes:"not a png" length:9] writeToFile:ns(out+"/corrupt.png") atomically:YES];
    check(signtex::load(gpu,q,ns(out+"/corrupt.png"))==nil,"corrupt file -> nil");
    auto ph=signtex::placeholder(gpu);
    check(ph && ph.width==1 && ph.height==1,"1x1 placeholder");
    // Mips filter in linear light: alternating 0/255 columns average to
    // linear 0.5, encoded 188, not the gamma-space 128.
    std::vector<uint8_t> bars(64*64*4);
    for (int i=0;i<64*64;++i) {uint8_t v=(i%64)&1 ? 255 : 0;bars[i*4]=bars[i*4+1]=bars[i*4+2]=v;bars[i*4+3]=255;}
    saveRGBA(bars,64,64,out+"/bars.png");
    auto bt=signtex::load(gpu,q,ns(out+"/bars.png"));
    check(bt && bt.width==64 && bt.mipmapLevelCount==7,"bars load");
    auto l1=readLevel(gpu,q,bt,1);
    int mid=l1[(16*32+16)*4];
    check(std::abs(mid-188)<=3,"sRGB-correct mip filtering");
    std::printf("loader: 4096x4096 sRGB, 13 mips, %.1f MiB private, level 0 exact, load %.0f ms, "
                "bars mip1 %d (linear-correct 188), missing/corrupt -> fallback\n",mib,ms,mid);
}

// ---- Synthetic scene --------------------------------------------------------
struct Quad { float x0,y0,x1,y1; };
void quad(Mesh& m,Quad q,float u0,float v0,float u1,float v1,uint32_t mat,Color c={.96f,.96f,.96f}) {
    uint32_t base=m.v.size();
    // top-left, top-right, bottom-right, bottom-left; v grows downward.
    m.v.push_back({{q.x0,q.y1,0},{0,0,1},u0,v0,c,mat});
    m.v.push_back({{q.x1,q.y1,0},{0,0,1},u1,v0,c,mat});
    m.v.push_back({{q.x1,q.y0,0},{0,0,1},u1,v1,c,mat});
    m.v.push_back({{q.x0,q.y0,0},{0,0,1},u0,v1,c,mat});
    for (int k:{0,1,2,0,2,3}) m.i.push_back(base+k);
}
const signs::AtlasPanel& panel(const char* name) {
    for (const auto& p:signs::kAtlas) if (std::string(p.name)==name) return p;
    check(false,"atlas panel");
    return signs::kAtlas[0];
}
void atlasQuad(Mesh& m,Quad q,const signs::AtlasPanel& p) {
    const float s=float(signs::kAtlasSize), inset=4;
    quad(m,q,2+(p.x+inset)/s,(p.y+inset)/s,2+(p.x+p.w-inset)/s,(p.y+p.h-inset)/s,Sign);
}
// World layout, all faces at z = 0 looking along +z toward the camera.
constexpr Quad fascia{-2,1.9f,2,1.9f+4*304.f/2016}, blade{-1.6f,1.08f,-.7f,1.08f+.9f*128/480},
               plain{.1f,.95f,.6f,1.45f}, pane{1.1f,.8f,1.9f,1.7f};
Scene scene() {
    Scene s;Mesh m;
    atlasQuad(m,fascia,panel("sunbul"));
    atlasQuad(m,blade,panel("blade_street_201"));
    quad(m,plain,.5f,.5f,.5f,.5f,Sign,{.9f,.2f,.15f});           // untextured contract sign
    quad(m,pane,.506f,.506f,.994f,.994f,Facade,{.944f,.944f,.93f}); // other atlas material
    Mesh wall;quad(wall,{-6,0,6,4},0,0,3,2,Stucco,{.8f,.75f,.65f});
    for (auto& v:wall.v) v.p.z=-.05f;
    s.objects.push_back({s.add(std::move(m)),{0,0,0}});
    s.objects.push_back({s.add(std::move(wall)),{0,0,0}});
    return s;
}
Frame pose(float d) {
    Frame f;f.camera.p={0,eyeY,d};f.camera.fov=2*std::atan(height/(2*focus));
    f.sun=unit({.49f,.74f,.48f});
    return f;
}
struct Rect { int l,t,r,b; };
Rect project(Quad q,float d,int inset=2) {
    auto sx=[&](float x){return int(std::lround(width*.5f+x*focus/d));};
    auto sy=[&](float y){return int(std::lround(height*.5f+(eyeY-y)*focus/d));};
    Rect r{sx(q.x0)+inset,sy(q.y1)+inset,sx(q.x1)-inset,sy(q.y0)-inset};
    check(r.l>=1 && r.t>=1 && r.r<width-1 && r.b<height-1 && r.r>r.l && r.b>r.t,"projection in frame");
    return r;
}
float lum(const Pixel& p) { return .2126f*p.r+.7152f*p.g+.0722f*p.b; }
// Edge contrast at the highest spatial frequency the frame holds: the 3x3
// high-pass |I - box3(I)| averaged over its strongest 10 % (the lettering
// edges; flat panel colour would otherwise dominate), in 8-bit luma units.
double detail(const Image& a,Rect r) {
    std::vector<float> hp;
    for (int y=r.t;y<r.b;++y) for (int x=r.l;x<r.r;++x) {
        float box=0;
        for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx) box+=lum(a[(y+dy)*width+x+dx]);
        hp.push_back(std::abs(lum(a[y*width+x])-box/9));
    }
    size_t k=std::max<size_t>(1,hp.size()/10);
    std::nth_element(hp.begin(),hp.begin()+k,hp.end(),std::greater<float>());
    double sum=0;for (size_t i=0;i<k;++i) sum+=hp[i];
    return sum/k;
}
double meanDiff(const Image& a,const Image& b,Rect r) {
    double s=0;int n=0;
    for (int y=r.t;y<r.b;++y) for (int x=r.l;x<r.r;++x) {
        auto p=a[y*width+x],q=b[y*width+x];
        s+=std::abs(p.r-q.r)+std::abs(p.g-q.g)+std::abs(p.b-q.b);n+=3;
    }
    return s/n;
}
double gpuDraw(Renderer& r,id<MTLTexture> t,const Frame& f) {
    @autoreleasepool {
        auto cb=r.draw(t,f);
        check(cb!=nil,"encode");
        [cb waitUntilCompleted];
        if (cb.error) NSLog(@"%@",cb.error);
        check(cb.status==MTLCommandBufferStatusCompleted,"GPU completion");
        return 1000.*(cb.GPUEndTime-cb.GPUStartTime);
    }
}
Image capture(Renderer& r,id<MTLTexture> t,const Frame& f) {
    gpuDraw(r,t,f);
    Image data(width*height);
    [t getBytes:data.data() bytesPerRow:width*4 fromRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0];
    return data;
}

void sceneChecks(id<MTLDevice> gpu,id<MTLTexture> target,const std::string& out) {
    // Allocation deltas per pack, measured around init.
    auto make=[&](Renderer& r,const char* pack) {
        size_t before=gpu.currentAllocatedSize;
        check(r.init(gpu,format,out+"/"+pack),"renderer init");
        return (gpu.currentAllocatedSize-before)/1048576.0;
    };
    // The first renderer of a process also pays for what Metal allocates once, some
    // 5 MiB of pipelines and heaps. Pay that before the first pack is measured.
    Renderer first;
    make(first,"none");
    Renderer native,legacy,none;
    double mNative=make(native,"native"),mLegacy=make(legacy,"legacy"),mNone=make(none,"none");
    check(mNative-mNone<95,"native pack adds under 95 MiB");
    std::printf("init allocation MiB: native %.1f, legacy-1024 %.1f, no-sign %.1f (native extra %.1f)\n",
                mNative,mLegacy,mNone,mNative-mNone);
    Scene s=scene();
    native.upload(s);legacy.upload(s);none.upload(s);

    double nearRatio=0,farRatio=0;
    for (float d:{3.5f,7.f,14.f,28.f}) {
        auto f=pose(d);
        auto a=capture(native,target,f),b=capture(legacy,target,f),c=capture(none,target,f);
        char name[64];
        std::snprintf(name,sizeof name,"/native-%02d.png",int(d));save(a,out+name);
        std::snprintf(name,sizeof name,"/legacy-%02d.png",int(d));save(b,out+name);
        if (d==3.5f) save(c,out+"/nosign-03.png");
        Rect rf=project(fascia,d),rb=project(blade,d),rp=project(plain,d),rq=project(pane,d);
        // Untextured signs and other materials are untouched by the sign path.
        check(meanDiff(a,b,rp)==0 && meanDiff(a,c,rp)==0,"plain sign changed");
        check(meanDiff(a,b,rq)==0 && meanDiff(a,c,rq)==0,"facade atlas changed");
        // Lettering is present (not the vertex colour) wherever Sign.png exists.
        check(detail(a,rf)>detail(c,rf)+1 && detail(b,rf)>detail(c,rf)+1,"sign artwork missing");
        double df=detail(a,rf)/detail(b,rf),db=detail(a,rb)/detail(b,rb);
        std::printf("d %4.1f m: fascia %4dpx detail native/legacy %.2f/%.2f (x%.2f), blade %3dpx %.2f/%.2f (x%.2f), "
                    "fascia texels/px native %.1f legacy %.1f\n",d,rf.r-rf.l,detail(a,rf),detail(b,rf),df,
                    rb.r-rb.l,detail(a,rb),detail(b,rb),db,2016.f/(4*focus/d),504.f/(4*focus/d));
        if (d==3.5f) nearRatio=std::min(df,db);
        if (d==3.5f) check(db>1.2,"street blade lettering not sharper at 3.5 m");
        if (d==28.f) farRatio=std::max(df,db);
    }
    check(nearRatio>1.08,"native lettering not sharper at close range");
    check(farRatio<1.6,"distant lettering over-sharpened (aliasing)");

    // Test chart: 6-texel-period bars (3-texel strokes, about the stroke width
    // of the blade and fascia lettering in the 4096 sheet) through both
    // resolutions. At 1024 the period is 1.5 texels, past that sheet's Nyquist.
    {
        Renderer chartNative,chartLegacy;
        check(chartNative.init(gpu,format,out+"/chart") && chartLegacy.init(gpu,format,out+"/chart-legacy"),"chart init");
        chartNative.upload(s);chartLegacy.upload(s);
        for (float d:{2.f,2.8f}) {
            auto f=pose(d);
            auto a=capture(chartNative,target,f),b=capture(chartLegacy,target,f);
            if (d==2.f) {save(a,out+"/chart-native.png");save(b,out+"/chart-legacy.png");}
            // Contrast transfer at exactly the bar frequency, row by row:
            // amplitude of the fundamental over the mean (aliases elsewhere
            // in the spectrum do not count).
            const double period=6.*4./2008.*focus/d;
            auto transfer=[&](const Image& im) {
                int t=int(height*.5f+(eyeY-fascia.y1)*focus/d)+4,b=int(height*.5f+(eyeY-fascia.y0)*focus/d)-4;
                // At two metres the top of this real fascia projects above the image.
                // Measure every visible interior row, keeping the four-pixel edge inset.
                t=std::max(0,t); b=std::min(height,b);
                check(t<b,"chart fascia outside viewport");
                double total=0;int rows=0;
                for (int y=t;y<b;++y) {
                    double c=0,s=0,m=0;int n=0;
                    for (int x=20;x<width-20;++x) {
                        double v=lum(im[y*width+x]),w=2*M_PI*x/period;
                        c+=v*std::cos(w);s+=v*std::sin(w);m+=v;++n;
                    }
                    total+=2*std::sqrt(c*c+s*s)/n/std::max(m/n,1.);++rows;
                }
                return total/rows;
            };
            double na=transfer(a),la=transfer(b);
            std::printf("chart d %.1f m, 6-texel bars = %.2f px: contrast at bar frequency native %.3f legacy %.3f (x%.1f)\n",
                        d,period,na,la,na/std::max(la,1e-6));
            if (d==2.f) check(na>.25 && na>3*la,"chart bars not resolved by the native atlas");
        }
    }

    // Rear mirror: the cabin view samples the same native atlas.
    constexpr Vec3 seat{-.365f,1.635f,.08f};
    Mesh mirror;
    float h=2*std::tan(.45f);
    quad(mirror,{-h,-.5f*h,h,.5f*h},2052,0,2053,1,Chrome);
    for (auto& v:mirror.v) v.p+=seat+Vec3{0,0,-1};
    Scene withMirror=scene();
    auto back=pose(6);back.camera.yaw=3.14159265f;back.camera.p.y=seat.y;
    back.dynamic.push_back({withMirror.add(std::move(mirror)),back.camera.p+Vec3{seat.x,-seat.y,seat.z},back.camera.yaw});
    native.upload(withMirror);legacy.upload(withMirror);none.upload(withMirror);
    auto ma=capture(native,target,back),mb=capture(legacy,target,back),mc=capture(none,target,back);
    save(ma,out+"/mirror-native.png");save(mc,out+"/mirror-nosign.png");
    Rect centre{width/2-200,height/2-90,width/2+200,height/2+90};
    double mirrorSign=meanDiff(ma,mc,centre),mirrorRes=meanDiff(ma,mb,centre);
    check(mirrorSign>.5,"rear mirror lost sign artwork");

    // Water below the panels: the waterfront pass must still run.
    Scene wet=scene();
    Mesh water;
    for (Vec3 p:{Vec3{-30,-1.5f,0},{30,-1.5f,0},{30,-1.5f,20},{-30,-1.5f,20}})
        water.v.push_back({p,{0,1,0},0,0,{.11f,.38f,.49f},Water});
    water.i={0,1,2,0,2,3};
    wet.objects.push_back({wet.add(std::move(water)),{0,0,0}});
    native.upload(wet);none.upload(wet);
    auto wf=pose(9);wf.camera.p.y=1.2f;
    auto wa=capture(native,target,wf),wc=capture(none,target,wf);
    save(wa,out+"/water-native.png");
    Rect lowerBand{40,height-120,width-40,height-10};
    double waterSign=meanDiff(wa,wc,lowerBand);
    double waterMean=0;for (int x=lowerBand.l;x<lowerBand.r;++x) waterMean+=lum(wa[(height-40)*width+x]);
    waterMean/=lowerBand.r-lowerBand.l;
    check(waterMean>2,"water rendered black");

    // GPU cost, interleaved medians at the close pose.
    native.upload(s);legacy.upload(s);
    auto f=pose(3.5f);
    constexpr int n=21;
    std::array<double,n> tn{},tl{};
    for (int j=-3;j<n;++j) for (int k=0;k<2;++k) {
        double ms=gpuDraw(((j+k)&1) ? legacy : native,target,f);
        if (j>=0) ((j+k)&1 ? tl : tn)[j]=ms;
    }
    std::sort(tn.begin(),tn.end());std::sort(tl.begin(),tl.end());
    std::printf("mirror delta vs no-sign %.2f, vs legacy %.2f; water delta vs no-sign %.2f (mean %.1f); "
                "GPU median ms native %.3f legacy %.3f\n",mirrorSign,mirrorRes,waterSign,waterMean,tn[n/2],tl[n/2]);
    check(tn[n/2]<tl[n/2]*1.25+.25,"native atlas draw cost not negligible");
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        check(argc==3,"usage: native-signs <outdir> <Sign.png>");
        setenv("PEARL_TAA","0",1);setenv("PEARL_OPTICS","0",1);unsetenv("PEARL_MIRRORS");
        std::string out=argv[1],sheet=argv[2];
        auto gpu=MTLCreateSystemDefaultDevice();
        check(gpu!=nil,"Metal device");
        std::printf("Metal %s\n",gpu.name.UTF8String);
        loaderChecks(gpu,sheet,out);
        legacySheet(sheet,out+"/legacy/textures/Sign.png");
        {
            std::vector<uint8_t> bars(size_t(4096)*4096*4);
            for (size_t i=0;i<size_t(4096)*4096;++i) {
                uint8_t v=(i%4096)%6<3 ? 236 : 24;
                bars[i*4]=bars[i*4+1]=bars[i*4+2]=v;bars[i*4+3]=255;
            }
            saveRGBA(bars,4096,4096,out+"/chart/textures/Sign.png");
            legacySheet(out+"/chart/textures/Sign.png",out+"/chart-legacy/textures/Sign.png");
        }
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:width height:height mipmapped:NO];
        desc.storageMode=MTLStorageModeShared;desc.usage=MTLTextureUsageRenderTarget;
        auto target=[gpu newTextureWithDescriptor:desc];check(target!=nil,"target");
        sceneChecks(gpu,target,out);
        std::printf("native signs: PASS\n");
    }
}
