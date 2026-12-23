// Standalone Mac fixture. Include once to share the renderer's private
// linear-premultiplied tile upload with the raw material pass below.
#include "Renderer.mm"
#include <array>
#include <cstdio>

namespace {
using namespace pearl;
constexpr int W=960, H=512;
constexpr float focus=800.f;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
struct Pixel { uint8_t b,g,r,a; bool operator==(const Pixel&) const = default; };
using Image=std::vector<Pixel>;

void check(bool ok, const char* why) {
    if (!ok) { std::fprintf(stderr,"LeafLight failed: %s\n",why); std::exit(1); }
}
id<MTLTexture> target(id<MTLDevice> gpu, MTLPixelFormat fmt, int w, int h) {
    auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:w height:h mipmapped:NO];
    d.storageMode=MTLStorageModeShared;
    d.usage=MTLTextureUsageRenderTarget;
    auto t=[gpu newTextureWithDescriptor:d];
    check(t!=nil,"render target");
    return t;
}
double finish(id<MTLCommandBuffer> cmd) {
    check(cmd!=nil,"command buffer");
    [cmd waitUntilCompleted];
    if (cmd.error) NSLog(@"%@",cmd.error);
    check(cmd.status==MTLCommandBufferStatusCompleted,"GPU completion");
    return 1000.*(cmd.GPUEndTime-cmd.GPUStartTime);
}
Image readback(id<MTLTexture> t) {
    Image pixels(t.width*t.height);
    [t getBytes:pixels.data() bytesPerRow:t.width*4 fromRegion:MTLRegionMake2D(0,0,t.width,t.height) mipmapLevel:0];
    return pixels;
}
void pairPNG(const std::string& path, const Image& a, const Image& b) {
    Image pair(2*W*H);
    for (int y=0;y<H;++y) {
        std::copy_n(a.data()+y*W,W,pair.data()+y*2*W);
        std::copy_n(b.data()+y*W,W,pair.data()+y*2*W+W);
    }
    auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto source=CGDataProviderCreateWithData(nullptr,pair.data(),pair.size()*4,nullptr);
    auto image=CGImageCreate(2*W,H,8,32,2*W*4,space,
        uint32_t(kCGBitmapByteOrder32Little)|uint32_t(kCGImageAlphaPremultipliedFirst),
        source,nullptr,false,kCGRenderingIntentDefault);
    auto url=[NSURL fileURLWithPath:@(path.c_str())];
    auto dest=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    check(image && dest,"PNG destination");
    CGImageDestinationAddImage(dest,image,nullptr);
    check(CGImageDestinationFinalize(dest),"PNG write");
    CFRelease(dest); CGImageRelease(image); CGDataProviderRelease(source); CGColorSpaceRelease(space);
}

Mesh card(Material mat, float u, float v, float width=.488f, float height=.488f) {
    Mesh m;
    for (int y:{0,1}) for (int x:{0,1})
        m.v.push_back({{x-.5f,.5f-y,0},{0,0,1},u+width*x,v+height*y,{1,1,1},mat});
    m.i={0,2,1,1,2,3};
    return m;
}
Frame camera(float distance=4.5f) {
    Frame f;
    f.camera={{0,4.5f,distance},0,0,0,2*std::atan(H/(2*focus))};
    f.sun=unit({.79f,.47f,.39f});
    f.time=12.f;
    return f;
}
// Ficus on the left, sidra on the right. For the moving view layer smaller
// cards with different aspect, orientation and shade against each other.
Scene sprays(bool layered) {
    Scene s;
    s.add(card(Leaves,2.506f,.006f));
    s.add(card(Leaves,2.006f,.506f));
    for (unsigned kind:{0u,1u}) {
        float x=kind ? 1.26f : -1.26f;
        Color tint=kind ? Color{.74f,.88f,.56f} : Color{.80f,.93f,.64f};
        if (!layered) {
            s.objects.push_back({kind,{x,4.5f,0},0,{2.35f,2.35f,1},tint});
            continue;
        }
        for (int j=-3;j<=3;++j) for (int k=-3;k<=3;++k) {
            float phi=2.4f*j+1.34f*k+kind;
            float h=1.37f+.47f*std::cos(3*phi);
            float y=.58f*k+.22f*std::sin(3*phi);
            float z=.78f*std::sin(phi)-.16f*(j*j+k*k);
            Color c=tint*(.78f+.09f*k+.08f*std::cos(phi));
            Instance i{kind,{x*1.68f+.63f*j,y+4.5f,z},.9f*std::cos(phi),{h*.94f,h,1},c};
            i.pitch=.76f*std::sin(2*phi);
            i.roll=phi;
            s.objects.push_back(i);
        }
    }
    return s;
}
Scene controls() {
    Scene s;
    auto add=[&](Mesh m,Color tint={1,1,1}) {
        auto k=s.add(std::move(m));
        s.objects.push_back({k,{(int(k%5)-2)*1.06f,k<5?5.08f:3.92f,0},0,{1,1,1},tint});
    };
    add(card(Leaves,2.006f,.006f));                       // palm
    add(card(Leaves,2.506f,.506f));                       // hedge sprig
    add(card(Leaves,.1f,.1f),{.27f,.39f,.16f});          // solid foliage
    add(card(Leaves,.1f,-65536.f,.8f,0),{.23f,.39f,.08f});
    add(card(Sign,2.506f,.006f));
    add(card(Facade,.506f,.006f));
    add(card(Facade,.006f,.506f));                       // commercial pane
    add(card(Paint,2.506f,.006f),{.63f,.2f,.1f});
    add(card(Grass,0,0),{.32f,.46f,.10f});
    add(card(Leaves,4.506f,.006f),{.37f,.48f,.22f});
    return s;
}

float luma(Pixel p) { return .2126f*p.r+.7152f*p.g+.0722f*p.b; }
struct Stats {
    double mean=0, dark=0, bright=0;
    std::array<double,3> detail{};
};
// Select both sides from the same baseline foliage mask. Keep sky boundaries
// out of the contrast score so a ragged silhouette cannot improve the result.
Stats measure(const Image& image,const Image& baseline,int half) {
    Stats s;
    std::vector<float> values;
    const int step[]={1,4,12};
    int count[3]{};
    auto green=[&](int i) {
        Pixel p=baseline[i];
        return p.g>p.r+6 && p.g>p.b+12;
    };
    for (int y=0;y<H-12;++y) for (int x=half*W/2;x<(half+1)*W/2-12;++x) {
        int i=y*W+x;
        if (!green(i)) continue;
        float v=luma(image[i]);
        values.push_back(v);
        s.mean+=v;
        for (int k=0;k<3;++k) for (int d:{1,W}) {
            int j=i+step[k]*d;
            if (!green(j)) continue;
            s.detail[k]+=std::min(56.f,std::abs(v-luma(image[j])));
            ++count[k];
        }
    }
    check(values.size()>20000,"too little foliage in chart");
    std::sort(values.begin(),values.end());
    s.mean/=values.size();
    s.dark=values[values.size()/100];
    s.bright=values[values.size()*99/100];
    for (int k=0;k<3;++k) s.detail[k]/=count[k];
    return s;
}
void quality(const Image& a,const Image& b) {
    for (int half:{0,1}) {
        auto x=measure(a,a,half), y=measure(b,a,half);
        std::printf("  %s mean %.1f/%.1f p01 %.1f/%.1f p99 %.1f/%.1f |dY| 1,4,12 px",
                    half?"sidra":"ficus",x.mean,y.mean,x.dark,y.dark,x.bright,y.bright);
        for (int k=0;k<3;++k) std::printf(" %.2f/%.2f",x.detail[k],y.detail[k]);
        std::puts("");
        check(y.detail[1]>1.12*x.detail[1] && y.detail[2]>1.10*x.detail[2],"inadequate mid-scale relief");
        check(y.detail[0]<2.2*x.detail[0],"excess pixel contrast");
        check(std::abs(y.mean-x.mean)<12 && y.dark>x.dark*.63 && y.bright<x.bright+37,
              "tone drift or crushed shadows/highlights");
    }
}
double change(const Image& a,const Image& b) {
    double sum=0;
    for (size_t i=0;i<a.size();++i) sum+=std::abs(luma(a[i])-luma(b[i]));
    return sum/a.size();
}

void scenes(id<MTLDevice> gpu,const std::string& out,bool bare) {
    auto canvas=target(gpu,format,W,H);
    Renderer a,b;
    const char* suffix=bare?"-bare":"";
    check(a.init(gpu,format,out+"/before"+suffix) && b.init(gpu,format,out+"/after"+suffix),"renderer setup");
    check(a.temporalWarmupFrames()>1 && a.temporalWarmupFrames()==b.temporalWarmupFrames(),"TAA required");
    auto upload=[&](const Scene& scene) { a.upload(scene);b.upload(scene); };
    auto shot=[&](Renderer& r,const Frame& f,bool still=true) {
        if (still) r.resetTemporalHistory();
        unsigned n=still?r.temporalWarmupFrames():1;
        for (unsigned j=0;j<n;++j) @autoreleasepool { finish(r.draw(canvas,f)); }
        return readback(canvas);
    };
    auto same=[&](const char* why,const Frame& f) {
        Image before=shot(a,f), after=shot(b,f);
        check(before==after,why);
        std::printf("  %s identical\n",why);
    };
    upload(sprays(false));
    if (bare) { same("missing leaf atlas",camera());return; }
    auto compare=[&](const char* name,const Frame& f) {
        Image before=shot(a,f), after=shot(b,f);
        pairPNG(out+"/"+name+".png",before,after);
        std::printf("%s\n",name);
        quality(before,after);
    };
    compare("near",camera());
    Frame haze=camera(); haze.haze=true;
    compare("haze",haze);
    Frame night=camera(); night.night=true;
    same("night",night);
    Frame low=camera(); low.sun=unit({1,.01f,.1f});
    same("low sun",low);
    upload(controls());
    same("palm, hedge, solids, sign, facade, shop, paint and grass",camera());
    upload(sprays(true));
    compare("canopy",camera(8));
    Frame backlit=camera(8);
    backlit.sun=Frame{}.sun;
    compare("backlit",backlit);
    Frame distant=camera(108);
    distant.camera.fov=.09f; // still resolved at 108 m, exercise the range fade alone
    same("distant canopy",distant);
    Scene tiny=sprays(false);
    for (auto& i:tiny.objects) i.scale={.08f,.08f,1};
    upload(tiny);
    same("sub-16 px sprays",camera());
    upload(sprays(true));

    Frame f=camera(12);
    Image previousA=shot(a,f), previousB=shot(b,f);
    double motionA=0,motionB=0;
    for (int j=1;j<=16;++j) {
        f.camera.p.x+=.006f; // roughly 0.4 px per frame, two complete jitter cycles
        f.time+=1.f/60;
        Image nextA=shot(a,f,false), nextB=shot(b,f,false);
        motionA+=change(nextA,previousA);
        motionB+=change(nextB,previousB);
        previousA=std::move(nextA); previousB=std::move(nextB);
    }
    pairPNG(out+"/moving.png",previousA,previousB);
    std::printf("  moving |dY| %.3f/%.3f\n",motionA/16,motionB/16);
    check(motionA>0 && motionB<1.5*motionA,"excess motion energy");
}

// Render the production G-buffer directly to separate cutout coverage from
// TAA/FXAA, which deliberately mix adjacent colours. A full screen of
// alternating 120 px cards stresses the material pass alone at 3840 x 2160.
void coverage(id<MTLDevice> gpu,const std::string& out) {
    constexpr int w=3840,h=2160,cell=120;
    auto queue=[gpu newCommandQueue];
    auto colour=target(gpu,albedoFormat,w,h), surface=target(gpu,surfaceFormat,w,h);
    auto view=render::View(camera(6),w,h).data;
    TileData stats{};
    auto path=out+"/after/textures";
    auto atlas=tiles(gpu,@(path.c_str()),false,view.albedos,stats);
    check(atlas && (view.albedos&(1u<<Leaves)),"leaf atlas missing");
    auto mip=[queue commandBuffer];
    auto blit=[mip blitCommandEncoder];
    [blit generateMipmapsForTexture:atlas];
    [blit endEncoding]; [mip commit]; finish(mip);
    auto zero=[gpu newTextureWithDescriptor:[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:
        MTLPixelFormatRGBA8Unorm width:1 height:1 mipmapped:NO]];
    uint32_t neutral=0x80808080;
    [zero replaceRegion:MTLRegionMake2D(0,0,1,1) mipmapLevel:0 withBytes:&neutral bytesPerRow:4];
    // Before, after, then the variant for meshes without leaf cards.
    id<MTLRenderPipelineState> state[3];
    for (int k:{0,1}) {
        auto file=out+(k?"/after":"/before")+"/Pearl.metallib";
        NSError* error=nil;
        auto lib=[gpu newLibraryWithURL:[NSURL fileURLWithPath:@(file.c_str())] error:&error];
        if (!lib) NSLog(@"%@",error);
        state[k]=pipeline(gpu,lib,@"packedSceneVertex",@"material",albedoFormat,MTLPixelFormatInvalid,surfaceFormat);
        check(state[k]!=nil,"material pipeline");
        if (!k) continue;
        const bool on=true;
        auto values=[MTLFunctionConstantValues new];
        [values setConstantValue:&on type:MTLDataTypeBool withName:@"solidMesh"];
        state[2]=pipeline(gpu,lib,@"packedSceneVertex",@"material",albedoFormat,MTLPixelFormatInvalid,surfaceFormat,values);
        check(state[2]!=nil,"solid material pipeline");
    }
    std::vector<geometry::PackedVertex> vertices;
    std::vector<geometry::Attribute> attributes;
    Scene pair=sprays(false);
    for (int k:{0,1}) for (auto index:pair.meshes[k].i) {
        Vertex v=pair.meshes[k].v[index];
        v.p.x+=k-.5f;
        vertices.push_back({v.p,v.u,v.v,uint32_t(attributes.size())});
        attributes.push_back({v.n,v.c,v.mat});
    }
    std::vector<render::ObjectData> objects;
    float size=2*view.up.w*6*cell/h;
    for (int y=0;y<h/cell;++y) for (int x=0;x<w/cell;x+=2) {
        Vec3 p{(x+1-w/(2*cell))*size,(y+.5f-h/(2*cell))*size,-6};
        objects.push_back(render::place({0,p,0,{size,size,1}},{}).data);
    }
    auto instances=[gpu newBufferWithBytes:objects.data() length:objects.size()*sizeof(objects[0])
                                  options:MTLResourceStorageModeShared];
    auto draw=[&](int k) {
        @autoreleasepool {
            auto cmd=[queue commandBuffer];
            auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
            colourTarget(pass,0,colour); colourTarget(pass,1,surface);
            for (int j:{0,1}) pass.colorAttachments[j].loadAction=MTLLoadActionClear;
            auto e=[cmd renderCommandEncoderWithDescriptor:pass];
            [e setRenderPipelineState:state[k]];
            [e setVertexBytes:vertices.data() length:vertices.size()*sizeof(vertices[0]) atIndex:0];
            [e setVertexBuffer:instances offset:0 atIndex:1];
            [e setVertexBytes:&view length:sizeof(view) atIndex:2];
            [e setVertexBytes:attributes.data() length:attributes.size()*sizeof(attributes[0]) atIndex:4];
            [e setFragmentBytes:&view length:sizeof(view) atIndex:0];
            [e setFragmentBytes:&stats length:sizeof(stats) atIndex:1];
            for (int j:{0,4,5,6}) [e setFragmentTexture:zero atIndex:j];
            for (int j:{1,2,3}) [e setFragmentTexture:atlas atIndex:j];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:vertices.size() instanceCount:objects.size()];
            [e endEncoding]; [cmd commit];
            return finish(cmd);
        }
    };
    std::array<float,256> linear{};
    for (int j=0;j<256;++j) linear[j]=srgbToLinear(j/255.f);
    for (int frame:{0,1}) {
        view.jitter.x=.375f*frame;
        view.eyeTime.w+=frame/60.f;
        draw(0);
        Image a=readback(colour), packed=readback(surface);
        draw(1);
        Image b=readback(colour);
        check(packed==readback(surface),"normal, roughness or temporal mask changed");
        size_t covered=0, changed=0;
        for (size_t i=0;i<a.size();++i) {
            check(a[i].a==b[i].a,"cutout coverage or material ID changed");
            // Green in the raw sRGB attachment, allowing for 8-bit rounding.
            float old=linear[a[i].g], now=linear[b[i].g];
            check(now>=.59f*old-.004f && now<=1.77f*old+.008f,"unbounded colour gain");
            covered+=a[i].a==Leaves;
            changed+=a[i]!=b[i];
        }
        std::printf("  4K frame %d, %zu covered, %zu changed colours\n",frame,covered,changed);
        check(covered>a.size()/4 && covered<a.size()*3/4 && changed>covered/2,"invalid cutout fixture");
        // The solid variant cannot discard, so the same cards lose their holes.
        draw(2);
        Image filled=readback(colour);
        size_t whole=0;
        for (auto p:filled) whole+=p.a==Leaves;
        std::printf("  solid variant covers %zu\n",whole);
        check(whole>covered+a.size()/8,"solid variant still discards");
    }
    // Warm the GPU again after CPU readback. Counterbalance draw order and
    // use paired changes to limit the effect of clock and background load.
    for (int k:{0,1,1,0,0,1}) draw(k);
    std::array<double,15> ms[2], delta;
    for (int i=0;i<15;++i) {
        for (int k:{i%2,1-i%2}) ms[k][i]=draw(k);
        delta[i]=ms[1][i]-ms[0][i];
    }
    for (auto& times:ms) std::sort(times.begin(),times.end());
    std::sort(delta.begin(),delta.end());
    double a=ms[0][7], b=ms[1][7];
    std::printf("  4K material pass median GPU ms %.3f/%.3f (median paired delta %+.3f)\n",a,b,delta[7]);
    check(a>0 && b>0 && delta[7]<a*.20+.15,"material pass regression or unavailable GPU timestamps");

    // Constant straight Y=1/8 across a linear-premultiplied alpha ramp.
    // The existing coverage shade varies. The *additional* gain must not.
    auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
        width:4 height:1 mipmapped:NO];
    d.textureType=MTLTextureType2DArray;
    d.storageMode=MTLStorageModeShared;
    atlas=[gpu newTextureWithDescriptor:d];
    uint8_t ramp[]={8,8,8,64, 8,8,8,64, 8,8,8,64, 28,28,28,224};
    [atlas replaceRegion:MTLRegionMake2D(0,0,4,1) mipmapLevel:0 slice:0
               withBytes:ramp bytesPerRow:16 bytesPerImage:16];
    view.albedos=1u<<Leaves;
    draw(0); Image old=readback(colour);
    draw(1); Image now=readback(colour);
    float lo=10,hi=0;
    int solid=0,cut=0;
    for (int y=40;y<80;++y) for (int x=10;x<110;++x) { // inside first ficus card
        int i=y*w+x;
        check(old[i].a==now[i].a,"alpha ramp coverage changed");
        if (old[i].a!=Leaves) { ++cut;continue; }
        ++solid;
        float gain=linear[now[i].g]/linear[old[i].g];
        lo=std::min(lo,gain);hi=std::max(hi,gain);
    }
    std::printf("  constant-colour alpha ramp gain %.3f..%.3f\n",lo,hi);
    check(cut>100 && solid>1000 && lo>1.3f && hi-lo<.08f,"gain depends on premultiplication");
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        check(argc==2,"expected output directory");
        auto gpu=MTLCreateSystemDefaultDevice();
        check(gpu!=nil,"Metal device");
        std::printf("LeafLight on %s, before/after\n",gpu.name.UTF8String);
        for (bool bare:{false,true}) @autoreleasepool { scenes(gpu,argv[1],bare); }
        coverage(gpu,argv[1]);
    }
}
