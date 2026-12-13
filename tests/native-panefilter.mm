// Synthetic strip readback, before tone mapping or temporal accumulation.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

namespace {
constexpr unsigned flats=0x71591e75u, offices=0x71591e15u;
struct Probe {
    float x,y,w,h;
    unsigned key=flats, material=pearl::Glass, shop=0, pad=0;
};
static_assert(sizeof(Probe)==32);
struct Pixel {
    float r,g,b,lit;
    double light() const { return 2*lit*(.2126*r+.7152*g+.0722*b); }
};
int failures=0;
void check(bool ok,const char* what) {
    if (!ok) { std::fprintf(stderr,"FAIL %s\n",what); ++failures; }
}
struct Chart {
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    id<MTLCommandQueue> queue=[device newCommandQueue];
    id<MTLRenderPipelineState> pipeline;

    explicit Chart(const char* path) {
        NSError* error=nil;
        id<MTLLibrary> lib=[device newLibraryWithURL:[NSURL fileURLWithPath:@(path)] error:&error];
        if (!lib || !queue) { NSLog(@"No Metal device or library %@",error); std::exit(1); }
        auto* desc=[MTLRenderPipelineDescriptor new];
        desc.vertexFunction=[lib newFunctionWithName:@"paneVertex"];
        desc.fragmentFunction=[lib newFunctionWithName:@"paneChart"];
        desc.colorAttachments[0].pixelFormat=MTLPixelFormatRGBA32Float;
        pipeline=[device newRenderPipelineStateWithDescriptor:desc error:&error];
        if (!pipeline) { NSLog(@"Pane pipeline %@",error); std::exit(1); }
    }
    std::vector<Pixel> run(std::vector<Probe> probes) const {
        @autoreleasepool {
            constexpr size_t width=512;
            size_t n=probes.size(), height=2*((n+255)/256);
            probes.resize(width*height/4);
            id<MTLBuffer> input=[device newBufferWithBytes:probes.data() length:probes.size()*sizeof(Probe)
                                                  options:MTLResourceStorageModeShared];
            auto* tex=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA32Float
                            width:width height:height mipmapped:NO];
            tex.storageMode=MTLStorageModeShared;
            tex.usage=MTLTextureUsageRenderTarget;
            id<MTLTexture> target=[device newTextureWithDescriptor:tex];
            auto* pass=[MTLRenderPassDescriptor renderPassDescriptor];
            pass.colorAttachments[0].texture=target;
            pass.colorAttachments[0].storeAction=MTLStoreActionStore;
            id<MTLCommandBuffer> cb=[queue commandBuffer];
            id<MTLRenderCommandEncoder> draw=[cb renderCommandEncoderWithDescriptor:pass];
            [draw setRenderPipelineState:pipeline];
            [draw setFragmentBuffer:input offset:0 atIndex:0];
            [draw drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [draw endEncoding];
            [cb commit];
            [cb waitUntilCompleted];
            if (cb.status!=MTLCommandBufferStatusCompleted) { NSLog(@"Chart %@",cb.error); std::exit(1); }
            std::vector<Pixel> pixels(width*height);
            [target getBytes:pixels.data() bytesPerRow:width*sizeof(Pixel)
                  fromRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0];
            for (size_t i=0;i<n;++i) {
                Pixel p=pixels[2*(i%256)+2*width*(i/256)];
                if (!(std::isfinite(p.r+p.g+p.b+p.lit) && std::min({p.r,p.g,p.b})>=0 &&
                      std::max({p.r,p.g,p.b})<=1 && (p.lit==0 || p.lit==1))) {
                    std::fprintf(stderr,"Invalid result at probe %zu\n",i); std::exit(1);
                }
                pixels[i]=p;
            }
            pixels.resize(n);
            return pixels;
        }
    }
};

void controls(const Chart& chart) {
    auto values=chart.run({{.5f,.5f,.03f,.03f}, {5.5f,.5f,.03f,.03f},
        {.2f,.2f,.02f,.02f,flats,pearl::Facade}, {.2f,.7f,.02f,.02f,flats,pearl::Facade},
        {.2f,.2f,2,2,flats,pearl::Glass,1}, {.2f,.2f,2,2,0},
        {1.9f,1.4f,1.8f,1.8f}, {4.2f,6.3f,2,2}, {1.5f,1.5f,0,0},
        {.01f,.59f,50,0}, {4.9f,6.f,0,80}, {7,5,70,90},
        {.2f,.21f,.02f,.02f,flats+14,pearl::Facade}});
    auto same=[](Pixel p,Pixel q) {
        return p.lit==q.lit && std::max({std::abs(p.r-q.r),std::abs(p.g-q.g),std::abs(p.b-q.b)})<.00002f;
    };
    Pixel unchanged{.04f,.08f,.075f,0};
    check(same(values[0],unchanged) && same(values[1],{.1128461f,.1539068f,.1758447f,1}),"near glass");
    check(same(values[2],unchanged) && same(values[3],{.0515611f,.0823172f,.0671852f,1}),"atlas");
    check(same(values[4],{.0998312f,.1613695f,.1335069f,1}) && same(values[5],unchanged),"shops and excluded glass");
    check(same(values[6],{.0248086f,.0336117f,.0400139f,1}) &&
          same(values[7],{.009f,.00567f,.00279f,1}),"distant clusters");
    check(same(values[8],unchanged),"zero footprint on a dark room");
    check(values[9].lit && values[10].lit && values[11].lit,"extreme finite footprints");
    check(same(values[12],{.0411486f,.0379288f,.0198234f,1}),"lit atlas folds");
}

// Integrate the original rooms numerically using point footprints on the GPU.
// Each chart samples identical metre coordinates at fine and coarse scale.
void compare(const Chart& chart,float w,float h,int nx,int ny,unsigned key,bool corner=false) {
    std::vector<Probe> probes;
    probes.reserve(768*(1+nx*ny));
    for (int i=0;i<768;++i) {
        float x=2+(i%32)*.5f+((i*47)%101+.5f)/202;
        float y=2+(i/32)*.5f+((i*31)%103+.5f)/206;
        unsigned seed=key;
        if (corner) {
            // Separate strips rooted at the bottom of individual storeys.
            x=(i%32+.5f)/32;
            y=(i/32+.5f)/40;
            seed+=(i/32)*0x105100u;
        }
        probes.push_back({x,y,w,h,seed});
        float left=std::max(0.f,x-w*.5f), bottom=std::max(0.f,y-h*.5f);
        for (int j=0;j<ny;++j) for (int k=0;k<nx;++k)
            probes.push_back({left+(k+.5f)/nx*(x+w*.5f-left),bottom+(j+.5f)/ny*(y+h*.5f-bottom),0,0,seed});
    }
    auto values=chart.run(std::move(probes));
    double got=0,want=0,error=0,energy=0;
    int dark=0,bright=0,hot=0,cool=0,refCool=0;
    for (size_t i=0;i<values.size();) {
        Pixel p=values[i++];
        double actual=p.light(), ref=0;
        hot+=actual>.04 && p.r>1.5*p.b;
        cool+=actual>.04 && p.b>1.2*p.r;
        double red=0,blue=0;
        for (int j=0;j<nx*ny;++j) {
            Pixel pt=values[i++];
            ref+=pt.light();
            red+=pt.r*pt.lit;
            blue+=pt.b*pt.lit;
        }
        ref/=nx*ny;
        refCool+=ref>.04 && blue>1.2*red;
        got+=actual;
        want+=ref;
        error+=(actual-ref)*(actual-ref);
        energy+=ref*ref;
        dark+=actual==0;
        bright+=actual>.09;
    }
    std::printf("%s %.2f x %.2f mean %.6f target %.6f relative RMS %.4f dark %d bright %d warm %d cool %d/%d\n",
                corner ? "strips" : key==flats ? "homes" : "offices",w,h,got/768,want/768,std::sqrt(error/energy),dark,bright,hot,cool,refCool);
    check(std::abs(got-want)<.06*want,"mean radiance");
    if (std::max(w,h)<=4) {
        check(error<.01*energy,"location and brightness of resolved rooms");
        check(dark>30 && bright>25,"retained dark and bright rooms");
        check(hot>20 && (corner || cool>0) && std::abs(cool-refCool)<=std::max(2,refCool/5),
              "warm and cool light counts match point integration");
    } else {
        check(error<.5*energy && bright>15,"oblique contrast beyond four bays");
    }
}

void motion(const Chart& chart,char axis) {
    std::vector<Probe> probes;
    for (int row=0;row<64;++row) for (int i=0;i<=256;++i) {
        float x=2.13f+(row%8)*1.31f, y=2.18f+row*.191f;
        float w=.05f+i/112.f, h=.08f;
        if (axis=='Z') h=w;  // fixed room receding to a grouped pin
        else x+=i/64.f;
        if (axis=='Y') { std::swap(x,y); std::swap(w,h); }
        if (axis=='G') { w=1.65f+i/48.f; h=.1f+i/200.f; } // across the support limit
        probes.push_back({x,y,w,h});
    }
    auto values=chart.run(probes);
    double peak=0,steps=0,nearPeak=0;
    size_t biggest=0;
    for (size_t i=0;i<values.size();++i) if (i%257) {
        double d=std::abs(values[i].light()-values[i-1].light());
        if (std::max(probes[i].w,probes[i].h)<=.08f) nearPeak=std::max(nearPeak,d);
        else if (d>peak) { peak=d; biggest=i; }
        steps+=d*d;
    }
    double rms=std::sqrt(steps/(64*256));
    std::printf("travel %c near peak %.6f filtered peak %.6f at %.3f x %.3f full RMS %.6f\n",
                axis,nearPeak,peak,probes[biggest].w,probes[biggest].h,rms);
    if (axis=='X' || axis=='Y') {
        check(std::abs(nearPeak-(axis=='X' ? .133423 : .076488))<.0001,"sharp near divider unchanged");
        check(peak<.08 && rms<.004,"no abrupt changes during glancing travel");
    } else if (axis=='Z') check(peak<.015,"continuous transition to distant clusters");
    else check(peak<.05 && rms<.003,"stable across the support limit");
}

void distance(const Chart& chart) {
    std::vector<Probe> probes;
    for (int j=0;j<48;++j) for (int i=0;i<64;++i)
        probes.push_back({i*.5f+.25f,j*.5f+.25f,2.25f,1.9f});
    auto values=chart.run(std::move(probes));
    double total=0,peak=0;
    for (Pixel p:values) { total+=p.light(); peak=std::max(peak,p.light()); }
    std::printf("both coarse mean %.6f peak %.6f\n",total/values.size(),peak);
    check(std::abs(total/values.size()-.030468)<.0001 && std::abs(peak-.133380)<.0001,
          "original cluster brightness and contrast at true distance");
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        if (argc!=2) return 2;
        Chart chart(argv[1]);
        controls(chart);
        compare(chart,.45f,.08f,24,4,flats);
        compare(chart,1.8f,.08f,48,4,flats);
        compare(chart,.08f,1.8f,4,48,flats);
        compare(chart,1.8f,.08f,48,4,offices);
        compare(chart,.76f,.72f,16,16,flats);
        compare(chart,3.8f,.08f,60,4,flats);
        compare(chart,.08f,3.8f,4,60,flats);
        compare(chart,6.4f,.08f,96,3,offices);
        compare(chart,1.8f,.08f,48,4,flats,true);
        for (char axis:{'X','Y','Z','G'}) motion(chart,axis);
        distance(chart);
        std::printf("%d pane failures\n",failures);
        return failures!=0;
    }
}
