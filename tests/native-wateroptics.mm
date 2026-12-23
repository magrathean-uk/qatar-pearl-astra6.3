// Native regressions for the shipped G-buffer, planar mirror and display paths.
#include "Renderer.hpp"
#include "Geo.hpp"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace pearl;
namespace {
constexpr int W=1152, H=648;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
using Image=std::vector<uint8_t>;
void check(bool ok,const char* what) {
    if (!ok) { std::fprintf(stderr,"Water optics failed: %s\n",what); std::exit(1); }
}
void finish(id<MTLCommandBuffer> cb) {
    check(cb!=nil,"encoding");
    [cb waitUntilCompleted];
    if (cb.error) NSLog(@"%@",cb.error);
    check(cb.status==MTLCommandBufferStatusCompleted,"GPU completion");
}

void probe(id<MTLDevice> device,const std::string& dir) {
    NSError* error=nil;
    auto path=[NSString stringWithUTF8String:(dir+"/Pearl.metallib").c_str()];
    auto lib=[device newLibraryWithURL:[NSURL fileURLWithPath:path] error:&error];
    auto pipeline=[device newComputePipelineStateWithFunction:[lib newFunctionWithName:@"waterChart"] error:&error];
    check(pipeline!=nil,"probe pipeline");
    auto tex=[device newTextureWithDescriptor:[MTLTextureDescriptor
        texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:2 height:2 mipmapped:NO]];
    // Clear, distant red facade, invalid close green ground, distant red facade.
    const _Float16 rgba[]={0,0,0,0, 1,0,0,.04f, 0,1,0,.25f, 1,0,0,.04f};
    [tex replaceRegion:MTLRegionMake2D(0,0,2,2) mipmapLevel:0 withBytes:rgba bytesPerRow:16];
    constexpr int count=257;
    auto out=[device newBufferWithLength:count*16*sizeof(float) options:MTLResourceStorageModeShared];
    auto queue=[device newCommandQueue];
    auto cmd=[queue commandBuffer];
    auto e=[cmd computeCommandEncoder];
    [e setComputePipelineState:pipeline];
    [e setTexture:tex atIndex:0];
    [e setBuffer:out offset:0 atIndex:0];
    [e dispatchThreads:MTLSizeMake(count,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
    [e endEncoding]; [cmd commit]; finish(cmd);
    auto p=static_cast<const float*>(out.contents);
    float peak=0,coarse=0;
    float energy=0;
    for (int i=0;i<count;++i,p+=16) {
        float t=i/256.f;
        check((!i || p[0]<=p[-16]+1.e-6f) && p[0]>=.0203f && p[0]<=1.00001f,"monotone Fresnel");
        if (!i) check(std::abs(p[0]-1)<1.e-5f,"grazing reflection");
        if (i==256) check(std::abs(p[0]-.02037f)<.0001f,"normal-incidence reflection");
        peak=std::max(peak,p[1]); coarse=std::max(coarse,p[2]);
        check(p[1]<.00032f && p[3]<.0036f,"water slope and roughness quantisation");
        check(std::abs(p[4]-t)<.0001f && std::abs(p[7]-t)<.0001f,"premultiplied sky edge");
        check(std::abs(p[8]-t)<.0001f && p[9]==0 && std::abs(p[10]-t)<.0001f &&
              std::abs(p[11]+t-1)<.0001f,"foreground leaked through bilinear depth");
        if (i && i<count-1)
            check(std::abs(p[12]-(.4f*t+2.5f*(1-t)*(1-t)))<.001f,"mirror gather order");
        check(p[14]<.0001f,"subpixel capillaries survived foreshortening");
        energy+=p[13]*p[13];
    }
    std::printf("Worst unit normal error %.7f, coarse oct %.7f\n",peak,coarse);
    check(peak*5<coarse,"sub-code slope precision");
    check(energy>count,"filter erased resolved cross-waves");
}

id<MTLTexture> target(id<MTLDevice> device,int w,int h) {
    auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:w height:h mipmapped:NO];
    td.usage=MTLTextureUsageRenderTarget;
    td.storageMode=MTLStorageModeShared;
    auto t=[device newTextureWithDescriptor:td];
    check(t!=nil,"render target");
    return t;
}
Image render(Renderer& renderer,id<MTLTexture> t,const Frame& f) {
    @autoreleasepool {
        finish(renderer.draw(t,f));
        Image data(W*H*4);
        [t getBytes:data.data() bytesPerRow:W*4 fromRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0];
        return data;
    }
}
void save(const Image& data,const std::string& name) {
    auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto provider=CGDataProviderCreateWithData(nullptr,data.data(),data.size(),nullptr);
    auto image=CGImageCreate(W,H,8,32,W*4,space,kCGBitmapByteOrder32Little|uint32_t(kCGImageAlphaPremultipliedFirst),
                             provider,nullptr,false,kCGRenderingIntentDefault);
    auto url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:name.c_str()]];
    auto dst=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    check(image && dst,"chart image");
    CGImageDestinationAddImage(dst,image,nullptr);
    check(CGImageDestinationFinalize(dst),"save PNG");
    CFRelease(dst); CGImageRelease(image); CGDataProviderRelease(provider); CGColorSpaceRelease(space);
}

// Two surveyed eyes select the real exposure field. A flat test quay,
// warm panes, roof gaps and side walls make matching image bands repeatable.
Frame pose(bool porto,bool dark) {
    Frame f;
    f.camera=porto ? Camera{{-839.5f,1.53f,137.5f},-.85505f,0,0,.79f}
                   : Camera{{-452.0143f,-.1186f,-795.8914f},.32131f,0,0,.79f};
    f.sun=unit(right(f.camera.yaw)*.47f-forward(f.camera.yaw)*.81f+Vec3{0,.34f,0});
    f.night=dark;
    f.time=4;
    return f;
}
Scene chart(const Frame& f,bool lamps=true,bool wet=true) {
    Scene s;
    auto add=[&](Geo& g) {
        auto p=f.camera.p; p.y=0;
        s.objects.push_back({s.add(std::move(g.m)),p,f.camera.yaw});
    };
    Geo floor;
    floor.quad({-100,-1.5f,2},{100,-1.5f,2},{100,-1.5f,-120},{-100,-1.5f,-120},
               {.1f,.45f,.5f},wet ? Water : Concrete);
    add(floor);
    Geo bank;
    auto panel=[&](float x,float y,float w,float h,float d,Color c,Material m=Stucco) {
        bank.quad({x,y,-d},{x+w,y,-d},{x+w,y+h,-d},{x,y+h,-d},c,m);
    };
    panel(-48,-1.5f,96,2,49.7f,{.62f,.57f,.5f});
    for (int j=-3;j<3;++j) {
        float x=j*12, top=(j==0 || j==-2) ? 12.f : 15.f;
        panel(x,.45f,12,top,50,{.87f,j%2 ? .68f : .82f,.55f});
        for (int k=0;k<4;++k) {
            for (float h=1;h<top-1;h+=3.f) {
                bool lit=lamps && f.night && (k==1 || k==3);
                panel(x+.8f+k*3,h,1.38f,1.94f,49.94f,lit ? Color{1,.72f,.41f} : Color{.16f,.2f,.23f},
                      lit ? Lamp : Stucco);
            }
        }
    }
    for (int side:{-1,1})
        bank.box({side*15.f,-.6f,-26},{.6f,1.8f,48},{.69f,.64f,.59f},Stone);
    add(bank);
    return s;
}

struct Band { int top,bottom; };
constexpr Band farBand{386,425}, nearBand{485,548};
double diff(const Image& a,const Image& b,Band rows) {
    double sum=0;
    for (int y=rows.top;y<rows.bottom;++y) for (int x=240;x<W-240;++x)
        for (int c=0;c<3;++c) {
            int i=(y*W+x)*4+c;
            sum+=std::abs(int(a[i])-b[i]);
        }
    return sum/((rows.bottom-rows.top)*(W-480)*3);
}
double luma(const Image& a,Band rows,int first=240,int end=W-240) {
    double sum=0;
    for (int y=rows.top;y<rows.bottom;++y) for (int x=first;x<end;++x) {
        const auto* p=&a[(y*W+x)*4];
        sum+=.2126*p[2]+.7152*p[1]+.0722*p[0];
    }
    return sum/((rows.bottom-rows.top)*(end-first));
}
void lowSun(Renderer& r,id<MTLTexture> t,const std::string& dir) {
    auto f=pose(true,false);
    f.sun=unit(forward(f.camera.yaw)+Vec3{0,.135f,0});
    auto scene=chart(f);
    scene.objects.pop_back(); // open sky across the water
    r.upload(scene);
    auto a=render(r,t,f);
    save(a,dir+"/sun.png");
    // Flat reflection at y = H/2 + focal * .135 = 429 px.
    constexpr Band path{405,453};
    double core=luma(a,path,W/2-7,W/2+7);
    double sides=.5*(luma(a,path,300,370)+luma(a,path,W-370,W-300));
    int clipped=0;
    for (int y=path.top;y<path.bottom;++y) for (int x=W/2-120;x<W/2+120;++x)
        clipped+=a[4*(W*y+x)+1]>=254;
    std::printf("Low sun reflection %.2f sides %.2f clipped green %d/11520\n",core,sides,clipped);
    check(core>sides+15 && clipped<115,"missing sun path or broad clipping");
}
// A lagoon at -0.32 m, 1.18 m above the plane of the mirror pass. Land starts
// 20 m out at -0.08 m. A true reflected ray has already climbed over it there.
Scene raised(const Frame& f,Color land,const Color* wall) {
    Scene s;
    Geo g;
    g.quad({-100,-.32f,2},{100,-.32f,2},{100,-.32f,-20},{-100,-.32f,-20},{.32f,.72f,.70f},Water);
    g.quad({-100,-.32f,-20},{100,-.32f,-20},{100,-.08f,-20},{-100,-.08f,-20},{.5f,.5f,.5f},Stucco);
    g.quad({-100,-.08f,-20},{100,-.08f,-20},{100,-.08f,-120},{-100,-.08f,-120},land,Stucco);
    if (wall) g.quad({-100,-.08f,-20.2f},{100,-.08f,-20.2f},{100,3,-20.2f},{-100,3,-20.2f},*wall,Stucco);
    auto p=f.camera.p; p.y=0;
    s.objects.push_back({s.add(std::move(g.m)),p,f.camera.yaw});
    return s;
}
void lagoon(Renderer& r,id<MTLTexture> t,const std::string& dir) {
    const Color red{.70f,.06f,.06f}, blue{.06f,.06f,.70f};
    // From 1.85 m above the water, 9.2 to 16.7 m away on a level lens.
    constexpr Band water{410,480};
    for (bool dark:{false,true}) {
        auto f=pose(true,dark);
        auto shot=[&](Color land,const Color* wall) {
            r.upload(raised(f,land,wall));
            return render(r,t,f);
        };
        auto open=shot(red,nullptr);
        double underside=diff(open,shot(blue,nullptr),water);
        auto banked=shot(red,&red);
        double bank=diff(banked,shot(red,&blue),water);
        save(banked,dir+(dark ? "/lagoon-night.png" : "/lagoon.png"));
        std::printf("Raised water %s land underside %.3f bank %.3f\n",dark ? "night" : "day",underside,bank);
        check(underside<.2,"raised water mirrors the underside of the land");
        if (!dark) check(bank>3,"raised water lost its far bank");
    }
}
// Pure camera rotation has an exact homography for every ray, including
// rays reflected by the moving surface when scene time is held fixed.
double panError(const Image& before,const Image& turned,float yaw,float fov,Band rows) {
    float focal=.5f*H/std::tan(.5f*fov);
    double error=0;
    for (int y=rows.top;y<rows.bottom;++y) for (int x=240;x<W-240;++x) {
        float u=(x+.5f-W*.5f)/focal;
        float z=std::cos(yaw)-u*std::sin(yaw);
        float px=W*.5f-.5f+focal*(u*std::cos(yaw)+std::sin(yaw))/z;
        float py=H*.5f-.5f+(y+.5f-H*.5f)/z;
        int left=int(px), top=int(py);
        for (int c=0;c<3;++c) {
            const auto* p=&before[4*(top*W+left)+c];
            double a=std::lerp(p[0],p[4],px-left), b=std::lerp(p[W*4],p[W*4+4],px-left);
            error+=std::abs(turned[4*(y*W+x)+c]-std::lerp(a,b,py-top));
        }
    }
    return error/((rows.bottom-rows.top)*(W-480)*3);
}
void motion(Renderer& r,id<MTLTexture> t,const std::string& dir,bool porto,bool dark,Renderer* old) {
    auto f=pose(porto,dark);
    auto scene=chart(f);
    std::string name=dark ? "night" : porto ? "marina" : "canal";
    r.upload(scene);
    auto initial=render(r,t,f);
    save(initial,dir+"/"+name+".png");
    constexpr Band bands[]={farBand,nearBand};
    if (old) {
        old->upload(scene);
        auto reference=render(*old,t,f);
        save(reference,dir+"/reference/"+name+".png");
        check(diff(initial,reference,{140,300})<.01,"dry facade changed");
        double jitter[2]{};
        for (int i=1;i<8;++i) {
            auto frame=render(*old,t,f);
            for (int k=0;k<2;++k) jitter[k]=std::max(jitter[k],diff(reference,frame,bands[k]));
        }
        std::printf("%s reference pause max %.4f / %.4f\n",name.c_str(),jitter[0],jitter[1]);
    }
    double pause[2]{},peak[2]{},sum[2]{};
    auto later=initial;
    for (int i=-6;i<=15;++i) {
        f.time=4.f+std::max(i,0)/60.f;
        auto next=render(r,t,f);
        for (int k=0;k<2;++k) {
            if (i<=0) pause[k]=std::max(pause[k],diff(next,initial,bands[k]));
            else {
                double change=diff(next,later,bands[k]);
                peak[k]=std::max(peak[k],change);
                sum[k]+=change;
            }
        }
        later=std::move(next);
    }
    auto turn=f;
    constexpr float yaw=.013f;
    turn.camera.yaw+=yaw;
    auto panned=render(r,t,turn);
    for (int k=0;k<2;++k) {
        auto rows=bands[k];
        double travel=diff(initial,later,rows);
        double pan=panError(later,panned,yaw,f.camera.fov,rows), unaligned=diff(later,panned,rows);
        std::printf("%s rows %d..%d /255 mean %.2f pause max %.4f step mean/peak %.3f/%.3f "
                    "1/4s %.3f pan aligned/raw %.3f/%.3f\n",name.c_str(),rows.top,rows.bottom,
                    luma(initial,rows),pause[k],sum[k]/15,peak[k],travel,pan,unaligned);
        // Shared contact lighting still samples jittered neighbours. Keep
        // that residual below half a code and below a quarter of real motion.
        check(pause[k]<.5 && pause[k]<.25*sum[k]/15,"jitter moved the paused reflection");
        check(sum[k]/15>.08 && peak[k]<travel*.67 && travel>.8,"smooth subsecond reflected motion");
        check(pan<unaligned*.5,"reflection swam under a fixed-time camera turn");
    }
    if (dark) {
        r.upload(chart(f,false));
        auto unlit=render(r,t,f);
        for (auto rows:{farBand,nearBand}) {
            double base=luma(unlit,rows), gain=luma(later,rows)-base;
            std::printf("Night rows %d..%d dark %.2f lamp gain %.2f\n",rows.top,rows.bottom,base,gain);
            check(base>1 && base<42 && gain>4,"dark water or lost window light");
        }
    }
}

double batch(Renderer& r,id<MTLTexture> t,Frame f) {
    @autoreleasepool {
        auto first=r.draw(t,f);
        f.time+=1.f/60;
        auto second=r.draw(t,f);
        f.time+=1.f/60;
        auto last=r.draw(t,f);
        finish(last); finish(second); finish(first);
        return (last.GPUEndTime-first.GPUStartTime)*1000./3;
    }
}
void timePairs(Renderer& r,Renderer& old,id<MTLDevice> device,bool wet,bool open=false) {
    auto f=pose(true,false);
    f.camera.pitch=-.155f;
    auto scene=chart(f,true,wet);
    if (open) scene.objects.pop_back();
    r.upload(scene); old.upload(scene);
    auto t=target(device,3840,2160);
    std::vector<double> deltas,before,after;
    for (int i=-3;i<9;++i) {
        f.time+=.05f;
        double a,b;
        if (i%2) { a=batch(old,t,f); b=batch(r,t,f); }
        else { b=batch(r,t,f); a=batch(old,t,f); }
        if (i>=0) { deltas.push_back(b-a); before.push_back(a); after.push_back(b); }
    }
    for (auto* v:{&before,&after,&deltas}) std::sort(v->begin(),v->end());
    std::printf("4K %s GPU ms reference %.3f current %.3f paired median %+.3f IQR [%+.3f,%+.3f]\n",
                open ? "sky" : wet ? "quay" : "dry",before[4],after[4],deltas[4],deltas[2],deltas[6]);
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        check(argc==2,"expected resource directory");
        std::string dir=argv[1];
        auto device=MTLCreateSystemDefaultDevice();
        check(device!=nil,"Metal device");
        std::printf("%s\n",device.name.UTF8String);
        probe(device,dir);
        auto t=target(device,W,H);
        Renderer r,old;
        check(r.init(device,format,dir),"renderer");
        auto reference=std::getenv("PEARL_WATER_REFERENCE");
        bool compare=reference && *reference;
        if (compare) check(old.init(device,format,dir+"/reference"),"reference renderer");
        motion(r,t,dir,false,false,compare ? &old : nullptr);
        motion(r,t,dir,true,false,compare ? &old : nullptr);
        motion(r,t,dir,true,true,compare ? &old : nullptr);
        lowSun(r,t,dir);
        lagoon(r,t,dir);
        if (compare) {
            timePairs(r,old,device,true);
            timePairs(r,old,device,true,true);
            timePairs(r,old,device,false);
        }
    }
}
