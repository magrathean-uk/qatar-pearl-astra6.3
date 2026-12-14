// Recess light integration (docs/RecessLight.md). Production renderer and
// Metal library with an isolated synthetic courtyard; no map, app or island.
// Checks neutral, missing, corrupt, mismatched and disabled files against the
// old pipeline pixel for pixel, material and dynamic gating, the base-vertex
// lookup, darkening bounds, sky, reuploads and the G-buffer code helpers.
#include "Renderer.hpp"
#include "Recess.hpp"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

using namespace pearl;
namespace {
constexpr int width=960, height=540;
constexpr float focus=640;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
struct Pixel { uint8_t b,g,r,a; bool operator==(const Pixel&) const = default; };
using Image=std::vector<Pixel>;

void check(bool ok,const char* reason) {
    if (!ok) { std::fprintf(stderr,"recess: FAIL %s\n",reason); std::exit(1); }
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
Image beside(const Image& a,const Image& b) {
    Image out(width*2*height);
    for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
        out[y*width*2+x]=a[y*width+x];out[y*width*2+width+x]=b[y*width+x];
    }
    return out;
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
Image capture(Renderer& r,id<MTLTexture> t,const Frame& f,unsigned frames=1) {
    r.resetTemporalHistory();
    for (unsigned k=0;k<frames;++k) gpuDraw(r,t,f);
    Image data(width*height);
    [t getBytes:data.data() bytesPerRow:width*4 fromRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0];
    return data;
}

// Tessellated quad: origin o, edges a and b, constant normal and material.
void quad(Mesh& m,Vec3 o,Vec3 a,Vec3 b,Vec3 n,Color c,Material mat,int sa,int sb) {
    uint32_t base=uint32_t(m.v.size());
    for (int j=0;j<=sb;++j) for (int i=0;i<=sa;++i) {
        float s=float(i)/sa, t=float(j)/sb;
        m.v.push_back({o+a*s+b*t,n,length(a)*s*.5f,length(b)*t*.5f,c,mat});
    }
    bool flip=dot(cross(a,b),n)<0;
    for (int j=0;j<sb;++j) for (int i=0;i<sa;++i) {
        uint32_t p=base+j*(sa+1)+i, q=p+1, r=p+(sa+1), s=r+1;
        if (flip) m.i.insert(m.i.end(),{p,r,q,q,r,s});
        else m.i.insert(m.i.end(),{p,q,r,q,s,r});
    }
}
// Courtyard corner: a shaded warm left wall (x=-3, faces +x), a sunlit green
// back wall (z=-12, faces +z) and a stone floor. The vertical corner edge is
// at x=-3, z=-12.
constexpr float X0=-3, Z0=-12, X1=5, Z1=-4, H=7;
const Color leftTint{.86f,.6f,.48f}, backTint{.55f,.8f,.5f}, floorTint{.62f,.62f,.6f};
Mesh corner() {
    Mesh m;
    quad(m,{X0,0,Z1},{0,0,Z0-Z1},{0,H,0},{1,0,0},leftTint,Stucco,32,28);
    quad(m,{X0,0,Z0},{X1-X0,0,0},{0,H,0},{0,0,1},backTint,Stucco,32,28);
    quad(m,{X0,0,Z0},{X1-X0,0,0},{0,0,Z1-Z0},{0,1,0},floorTint,Stone,32,32);
    return m;
}
Mesh ground() {
    Mesh m;
    for (Vec3 p:{Vec3{-60,0,-60},{60,0,-60},{60,0,60},{-60,0,60}})
        m.v.push_back({p,{0,1,0},p.x*.5f,p.z*.5f,{.6f,.57f,.52f},Concrete});
    m.i={0,2,1,0,3,2};
    return m;
}
// Every non-receiving surface the brief names, as small boxes in a row.
Mesh specials() {
    Mesh m;
    const Material mats[]={Glass,Sign,Lamp,Water,Facade,Interior,Leaves,Paint,Chrome,Cloth,Grass,Asphalt,Pavers,Sand,Bark,Tyre,RoadMark};
    float x=-6;
    for (Material mat:mats) {
        Color c{.7f,.66f,.6f};
        quad(m,{x,0,-6},{1.2f,0,0},{0,2.4f,0},{0,0,1},c,mat,4,6);
        quad(m,{x,0,-7.2f},{0,0,1.2f},{0,2.4f,0},{-1,0,0},c,mat,4,6);
        quad(m,{x,2.4f,-7.2f},{1.2f,0,0},{0,0,1.2f},{0,1,0},c,mat,4,4);
        x+=.75f;
    }
    return m;
}
// Analytic stand-in for the bake: coverage rises towards the corner edge and
// the floor seam, cubic falloff to 2.2 m like the baker.
std::vector<uint8_t> shelter(const Mesh& m,bool leftOnly=false) {
    std::vector<uint8_t> v(m.v.size(),255);
    for (size_t k=0;k<m.v.size();++k) {
        const auto& p=m.v[k].p; const auto& n=m.v[k].n;
        bool left=n.x>.5f, back=n.z>.5f;
        if (leftOnly && !left) continue;
        float d=1e9f;
        if (left) d=std::min(p.z-Z0,p.y);
        else if (back) d=std::min(p.x-X0,p.y);
        else d=std::min(p.x-X0,p.z-Z0);
        float t=std::clamp(1.f-d/2.2f,0.f,1.f);
        float coverage=.85f*t*t*(3-2*t);
        v[k]=uint8_t(std::lround(255*(1-coverage)));
    }
    return v;
}
struct Record { const Mesh* mesh; std::vector<uint8_t> bytes; };
enum class Damage { None, Checksum, Truncated, Magic };
void writePao(const std::string& path,std::vector<Record> recs,Damage damage=Damage::None) {
    std::vector<std::pair<recess::Key,size_t>> order;
    for (size_t i=0;i<recs.size();++i) order.push_back({recess::key(*recs[i].mesh),i});
    std::sort(order.begin(),order.end(),[](auto& a,auto& b){return a.first<b.first;});
    recess::Header h{};
    std::memcpy(h.magic,damage==Damage::Magic ? "PRECAO02" : "PRECAO01",8);
    h.count=uint32_t(recs.size());h.checksum=recess::seed;
    std::string body;
    for (auto& [k,i]:order) {
        check(recs[i].bytes.size()==k.vertices,"fixture byte count");
        h.bytes+=k.vertices;
        h.checksum=recess::checksum(recess::checksum(h.checksum,&k,sizeof k),recs[i].bytes.data(),k.vertices);
        body.append(reinterpret_cast<const char*>(&k),sizeof k);
        body.append(reinterpret_cast<const char*>(recs[i].bytes.data()),k.vertices);
    }
    if (damage==Damage::Checksum) body[sizeof(recess::Key)+7]^=1;
    if (damage==Damage::Truncated) body.pop_back();
    std::ofstream out(path,std::ios::binary|std::ios::trunc);
    out.write(reinterpret_cast<const char*>(&h),sizeof h);
    out.write(body.data(),std::streamsize(body.size()));
    out.close();
    check(bool(out),"write fixture file");
    Recess probe;
    check(probe.load(path)==(damage==Damage::None),"fixture file validity as intended");
}

Frame pose() {
    Frame f;f.camera.p={2.5f,1.6f,2.f};f.camera.yaw=-.22f;f.camera.pitch=.12f;
    f.camera.fov=2*std::atan(height/(2*focus));
    f.sun=unit({-.55f,.62f,.55f});
    f.time=12.f;
    return f;
}
enum Class { Other, Left, Back, Sky, Edge };
Class classify(Pixel p) {
    if (p.b>p.r+12 && p.b+6>=p.g && p.r<p.g) return Sky;
    if (p.r>p.g+12 && p.r>p.b+12) return Left;
    if (p.g>p.r+12 && p.g>p.b+8) return Back;
    return Other;
}
// Classes of the reference image, keeping only pixels whose 7x7 block agrees
// so antialiasing across a boundary never enters an exact comparison.
std::vector<Class> interior(const Image& im) {
    std::vector<Class> raw(im.size()), out(im.size(),Edge);
    for (size_t i=0;i<im.size();++i) raw[i]=classify(im[i]);
    for (int y=3;y<height-3;++y) for (int x=3;x<width-3;++x) {
        Class c=raw[y*width+x];
        bool same=true;
        for (int dy=-3;dy<=3 && same;++dy) for (int dx=-3;dx<=3;++dx)
            if (raw[(y+dy)*width+x+dx]!=c) {same=false;break;}
        // The ground on both sides of a cast shadow is classified Other.
        // Mark its one-pixel antialiased rim too, from the reference alone.
        if (same && c==Other) {
            Pixel p=im[y*width+x];
            for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx) {
                Pixel q=im[(y+dy)*width+x+dx];
                if (std::abs(int(p.g)-q.g)>40) same=false;
            }
        }
        if (same) out[y*width+x]=c;
    }
    return out;
}
float lum(Pixel p) { return .2126f*p.r+.7152f*p.g+.0722f*p.b; }
struct Compare { size_t n=0,changed=0; double before=0,after=0,minRatio=1e9; };
Compare compare(const Image& a,const Image& b,const std::vector<Class>& cls,Class want) {
    Compare c;
    for (size_t i=0;i<a.size();++i) if (cls[i]==want) {
        ++c.n;
        c.changed+=!(a[i]==b[i]);
        c.before+=lum(a[i]);c.after+=lum(b[i]);
        if (lum(a[i])>8) c.minRatio=std::min(c.minRatio,double(lum(b[i])/lum(a[i])));
    }
    if (c.n) {c.before/=c.n;c.after/=c.n;}
    return c;
}
// Largest channel increase away from silhouettes. FXAA may pick another blend
// direction on an edge whose contrast changed; those pixels are counted only.
int maxBrighter(const Image& a,const Image& b,const std::vector<Class>& cls) {
    int m=0, at=0, over=0, edges=0;
    for (size_t i=0;i<a.size();++i) {
        if (cls[i]==Edge) {
            edges+=std::max({int(b[i].r)-a[i].r,int(b[i].g)-a[i].g,int(b[i].b)-a[i].b})>2;
            continue;
        }
        int d=std::max({int(b[i].r)-a[i].r,int(b[i].g)-a[i].g,int(b[i].b)-a[i].b});
        over+=d>2;
        if (d>m) {m=d;at=int(i);}
    }
    if (m>2) std::printf("  brightest change %d at %d,%d (%d pixels over 2), before %d %d %d after %d %d %d\n",
                         m,at%width,at/width,over,a[at].r,a[at].g,a[at].b,b[at].r,b[at].g,b[at].b);
    std::printf("  silhouette pixels brightened by more than 2: %d\n",edges);
    check(edges<width*height/1000,"many silhouette pixels brightened");
    return m;
}
size_t differing(const Image& a,const Image& b) {
    size_t n=0;for (size_t i=0;i<a.size();++i) n+=!(a[i]==b[i]);return n;
}

// G-buffer code helpers from Pearl.metal, run on the GPU (kernels compiled by
// native-recess.sh into a test-only library that includes Pearl.metal).
void codes(id<MTLDevice> gpu,const std::string& lib) {
    NSError* error=nil;
    id<MTLLibrary> l=[gpu newLibraryWithURL:[NSURL fileURLWithPath:[NSString stringWithUTF8String:lib.c_str()]] error:&error];
    check(l!=nil,"code test library");
    id<MTLCommandQueue> q=[gpu newCommandQueue];
    auto run=[&](NSString* name,id<MTLBuffer> out,NSUInteger n) {
        id<MTLComputePipelineState> p=[gpu newComputePipelineStateWithFunction:[l newFunctionWithName:name] error:&error];
        check(p!=nil,"code test pipeline");
        id<MTLCommandBuffer> cb=[q commandBuffer];
        id<MTLComputeCommandEncoder> e=[cb computeCommandEncoder];
        [e setComputePipelineState:p];[e setBuffer:out offset:0 atIndex:0];
        [e dispatchThreads:MTLSizeMake(n,1,1) threadsPerThreadgroup:MTLSizeMake(64,1,1)];
        [e endEncoding];[cb commit];[cb waitUntilCompleted];
        check(cb.status==MTLCommandBufferStatusCompleted,"code test run");
    };
    id<MTLBuffer> dec=[gpu newBufferWithLength:256*8 options:MTLResourceStorageModeShared];
    run(@"recessDecodeAll",dec,256);
    auto d=static_cast<const float*>(dec.contents);
    for (uint32_t c=0;c<256;++c) {
        check(uint32_t(d[2*c])==(c&31u),"material decode keeps the low five bits");
        check(std::abs(d[2*c+1]-float(c>>5)/7.f)<1e-6f,"recess decode of the high three bits");
    }
    // Materials 0..31 (Count is the lit mirror, Count+1 the passenger stage
    // tag) at 33 coverages and 64 dithers, stored as an 8-bit byte.
    constexpr uint32_t M=32,C=33,D=64;
    id<MTLBuffer> enc=[gpu newBufferWithLength:M*C*D*4 options:MTLResourceStorageModeShared];
    run(@"recessEncodeGrid",enc,M*C*D);
    auto e=static_cast<const uint32_t*>(enc.contents);
    auto receiver=[](uint32_t m){return m==Stucco||m==Concrete||m==Stone||m==Tile||m==Wood||m==Metal;};
    for (uint32_t m=0;m<M;++m) for (uint32_t c=0;c<C;++c) {
        double mean=0;
        for (uint32_t k=0;k<D;++k) {
            uint32_t code=e[(m*C+c)*D+k];
            check(code<256 && (code&31u)==m,"encoded material survives");
            if (!receiver(m) || c==0) check(code==m,"neutral or special code unchanged (incl. Count)");
            mean+=code>>5;
        }
        if (receiver(m)) check(std::abs(mean/D-7.*c/(C-1))<.07,"dithered level is unbiased");
    }
    std::printf("codes: 256 decodes, %u encodes exact; specials, Count and zero coverage neutral\n",M*C*D);
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        check(argc==2,"expected output directory");
        std::string out=argv[1], dir=out+"/lit", file=dir+"/ambient/recess.pao";
        auto gpu=MTLCreateSystemDefaultDevice();
        check(gpu!=nil,"Metal device");
        std::printf("Metal %s\n",gpu.name.UTF8String);
        codes(gpu,out+"/codes.metallib");
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:width height:height mipmapped:NO];
        desc.storageMode=MTLStorageModeShared;desc.usage=MTLTextureUsageRenderTarget;
        auto target=[gpu newTextureWithDescriptor:desc];check(target!=nil,"target");

        // Environment is read at init. All renderers share one resource folder.
        Renderer off,lit,offTaa,litTaa;
        setenv("PEARL_OPTICS","0",1);setenv("PEARL_MIRRORS","0",1);
        setenv("PEARL_TAA","0",1);
        setenv("PEARL_RECESS","0",1);check(off.init(gpu,format,dir),"init off");
        unsetenv("PEARL_RECESS");check(lit.init(gpu,format,dir),"init lit");
        unsetenv("PEARL_TAA");
        setenv("PEARL_RECESS","0",1);check(offTaa.init(gpu,format,dir),"init off TAA");
        unsetenv("PEARL_RECESS");check(litTaa.init(gpu,format,dir),"init lit TAA");

        Scene scene;
        scene.objects.push_back({scene.add(ground()),{0,-.002f,0}});
        scene.objects.push_back({scene.add(corner())});           // base vertex 4
        scene.add(specials());                                     // uploaded, unplaced
        const Mesh& wall=scene.meshes[1];
        Frame f=pose();
        auto shot=[&](Renderer& r,const Scene& s,const Frame& at,unsigned frames=1) {
            r.upload(s);return capture(r,target,at,frames);
        };

        writePao(file,{{&wall,shelter(wall)}});
        const Image before=shot(off,scene,f);
        const auto cls=interior(before);
        size_t nl=std::count(cls.begin(),cls.end(),Left), nb=std::count(cls.begin(),cls.end(),Back),
               ns=std::count(cls.begin(),cls.end(),Sky);
        std::printf("classes: left %zu back %zu sky %zu\n",nl,nb,ns);
        save(before,out+"/before.png");
        check(nl>=4000 && nb>=4000 && ns>=2000,"fixture regions (see before.png)");

        // 1. Darkening: fractional, where sheltered, never brighter, sky intact.
        const Image after=shot(lit,scene,f);
        save(beside(before,after),out+"/pair.png",2*width);
        Compare L=compare(before,after,cls,Left), B=compare(before,after,cls,Back), S=compare(before,after,cls,Sky);
        std::printf("left wall  mean %.2f -> %.2f  min ratio %.3f changed %zu/%zu\n",L.before,L.after,L.minRatio,L.changed,L.n);
        std::printf("back wall  mean %.2f -> %.2f  min ratio %.3f changed %zu/%zu\n",B.before,B.after,B.minRatio,B.changed,B.n);
        check(S.changed==0,"sky changed");
        check(L.after<L.before*.985 && L.after>L.before*.70,"shaded wall darkening outside 1.5..30%");
        check(L.minRatio>.55,"recess darker than the indirect-only bound");
        check(B.after<=B.before && B.after>B.before*.85,"sunlit wall darkening outside bounds");
        // Shelter is fractional. The two wall colours start at different
        // luminances and equal 8-bit deltas are not equal attenuation.
        check(L.before>0 && B.before>0 && L.after/L.before<B.after/B.before,
              "sunlit wall lost a larger fraction of its light than the shaded wall");
        int up=maxBrighter(before,after,cls);
        std::printf("largest brightening %d\n",up);
        check(up<=2,"recess light brightened a pixel");

        // 2. Same vertex_id with full base vertex: only the left wall's bytes dark.
        writePao(file,{{&wall,shelter(wall,true)}});
        Image leftOnly=shot(lit,scene,f);
        Compare L2=compare(before,leftOnly,cls,Left), B2=compare(before,leftOnly,cls,Back);
        std::printf("left-only bytes: left changed %zu, back changed %zu\n",L2.changed,B2.changed);
        check(L2.changed>L2.n/20 && L2.after<L2.before,"left wall bytes did not reach the left wall");
        check(B2.changed==0,"left wall bytes leaked onto the back wall (vertex offset)");

        // 3. Exact fallbacks: neutral bytes, missing, damaged, mismatched, disabled.
        auto exact=[&](const char* what,const Image& im) {
            size_t n=differing(before,im);
            std::printf("%-26s %zu differing pixels\n",what,n);
            check(n==0,what);
        };
        writePao(file,{{&wall,std::vector<uint8_t>(wall.v.size(),255)}});
        exact("neutral 255 file",shot(lit,scene,f));
        std::remove(file.c_str());
        exact("missing file",shot(lit,scene,f));
        for (Damage d:{Damage::Checksum,Damage::Truncated,Damage::Magic}) {
            writePao(file,{{&wall,shelter(wall)}},d);
            exact(d==Damage::Checksum ? "bad checksum" : d==Damage::Truncated ? "truncated" : "bad magic",shot(lit,scene,f));
        }
        Mesh changed=wall;changed.v[0].p.y+=1e-3f;
        writePao(file,{{&changed,std::vector<uint8_t>(changed.v.size(),0)}});
        exact("changed mesh (no match)",shot(lit,scene,f));
        writePao(file,{{&wall,shelter(wall)}});
        exact("PEARL_RECESS=0",shot(off,scene,f));

        // 4. Special and non-receiving materials stay as they were at zero bytes.
        Scene sp;
        sp.objects.push_back({sp.add(ground()),{0,-.002f,0}});
        sp.objects.push_back({sp.add(specials())});
        writePao(file,{{&sp.meshes[1],std::vector<uint8_t>(sp.meshes[1].v.size(),0)}});
        Image spOff=shot(off,sp,f), spLit=shot(lit,sp,f);
        save(spLit,out+"/specials.png");
        size_t spDiff=differing(spOff,spLit);
        std::printf("%-26s %zu differing pixels\n","specials at zero bytes",spDiff);
        check(spDiff==0,"glass, sign, lamp, water, facade, interior, leaves, paint, chrome, cloth or ground changed");

        // 5. Dynamic draws sharing a baked mesh stay neutral.
        Scene dyn;
        dyn.objects.push_back({dyn.add(ground()),{0,-.002f,0}});
        dyn.add(corner());
        writePao(file,{{&dyn.meshes[1],shelter(dyn.meshes[1])}});
        Frame moving=f;moving.dynamic.push_back({1});
        Image dynOff=shot(off,dyn,moving), dynLit=shot(lit,dyn,moving);
        size_t dynDiff=differing(dynOff,dynLit);
        std::printf("%-26s %zu differing pixels\n","dynamic instance",dynDiff);
        check(dynDiff==0,"dynamic draw of a baked mesh changed");

        // 6. Reuploads are idempotent, including after another scene.
        writePao(file,{{&wall,shelter(wall)}});
        Image again=shot(lit,scene,f);
        shot(lit,sp,f);
        Image third=shot(lit,scene,f);
        check(again==after && third==after,"reupload changed the image");
        std::printf("reuploads identical\n");

        // 7. Temporal path: darkening bounded, sky intact, neutral exact, no banding.
        const unsigned warm=litTaa.temporalWarmupFrames();
        Image tOff=shot(offTaa,scene,f,warm), tLit=shot(litTaa,scene,f,warm);
        save(beside(tOff,tLit),out+"/temporal.png",2*width);
        Compare T=compare(tOff,tLit,cls,Left), TS=compare(tOff,tLit,cls,Sky);
        int tUp=maxBrighter(tOff,tLit,cls);
        std::printf("temporal (%u frames): left %.2f -> %.2f, min ratio %.3f, largest brightening %d\n",
                    warm,T.before,T.after,T.minRatio,tUp);
        check(T.after<T.before*.985 && T.after>T.before*.70 && TS.changed==0,"temporal darkening");
        check(tUp<=3,"temporal brightening");
        auto step=[&](const Image& im) {
            double s=0;size_t n=0;
            for (int y=1;y<height;++y) for (int x=1;x<width;++x)
                if (cls[y*width+x]==Left && cls[y*width+x-1]==Left) {s+=std::abs(lum(im[y*width+x])-lum(im[y*width+x-1]));++n;}
            return s/double(std::max<size_t>(n,1));
        };
        double r0=step(tOff), r1=step(tLit), r2=step(before), r3=step(after);
        std::printf("shaded wall pixel step: temporal %.3f -> %.3f, single frame %.3f -> %.3f\n",r0,r1,r2,r3);
        check(r1<r0+1.f,"visible dither or banding on the shaded wall (temporal)");
        check(r3<r2+2.5f,"visible dither or banding on the shaded wall (single frame)");
        writePao(file,{{&wall,std::vector<uint8_t>(wall.v.size(),255)}});
        check(shot(litTaa,scene,f,warm)==tOff,"temporal neutral file changed the image");

        // Diagnostic timing, interleaved.
        writePao(file,{{&wall,shelter(wall)}});
        off.upload(scene);lit.upload(scene);
        constexpr int n=11;
        std::array<double,n> t[2];
        for (int j=-2;j<n;++j) for (int k=0;k<2;++k) {
            double ms=gpuDraw(k ? lit : off,target,f);
            if (j>=0) t[k][j]=ms;
        }
        for (auto& v:t) std::sort(v.begin(),v.end());
        std::printf("GPU median ms off/lit %.3f/%.3f (%dx%d)\n",t[0][n/2],t[1][n/2],width,height);
        std::printf("recess: PASS\n");
    }
}
