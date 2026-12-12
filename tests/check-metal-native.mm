// Standalone Metal smoke check. Arguments: resourceDir [road.png [water.png]].
// Link with Renderer.mm, the frameworks in Renderer.hpp and -Isrc.
// This deliberately has no dependency on the Cocoa app or world generator.
#include "Renderer.hpp"
#import <ImageIO/ImageIO.h>
#include <array>
#include <cassert>
#include <cstdio>

using namespace pearl;

namespace {
using Pixel = std::array<uint8_t,4>; // BGRA
constexpr auto format = MTLPixelFormatBGRA8Unorm_sRGB;

id<MTLTexture> target(id<MTLDevice> device, unsigned w, unsigned h) {
    auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:w height:h mipmapped:NO];
    d.storageMode = MTLStorageModeShared;
    d.usage = MTLTextureUsageRenderTarget;
    id<MTLTexture> t = [device newTextureWithDescriptor:d];
    assert(t);
    return t;
}

Pixel pixel(id<MTLTexture> t, unsigned x, unsigned y) {
    Pixel p{};
    [t getBytes:p.data() bytesPerRow:4 fromRegion:MTLRegionMake2D(x,y,1,1) mipmapLevel:0];
    assert(p[3]==255);
    return p;
}

void save(id<MTLTexture> t, const char* path) {
    const NSUInteger w = t.width, h = t.height, stride = 4*w;
    std::vector<uint8_t> pixels(stride*h);
    [t getBytes:pixels.data() bytesPerRow:stride fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0];
    CGColorSpaceRef rgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef c = CGBitmapContextCreate(pixels.data(),w,h,8,stride,rgb,
        uint32_t(kCGBitmapByteOrder32Little)|uint32_t(kCGImageAlphaPremultipliedFirst));
    CGImageRef image = CGBitmapContextCreateImage(c);
    NSURL* url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
    auto dst = CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    assert(dst);
    CGImageDestinationAddImage(dst,image,nullptr);
    bool saved = CGImageDestinationFinalize(dst);
    assert(saved);
    CFRelease(dst);
    CGImageRelease(image);
    CGContextRelease(c);
    CGColorSpaceRelease(rgb);
}

void complete(id<MTLCommandBuffer> cmd) {
    assert(cmd && cmd.status>=MTLCommandBufferStatusCommitted);
    [cmd waitUntilCompleted];
    if (cmd.error) NSLog(@"%@",cmd.error);
    assert(cmd.status==MTLCommandBufferStatusCompleted);
}

Mesh cube(Material m) {
    Mesh mesh;
    auto face = [&](Vec3 u, Vec3 v) {
        Vec3 n = cross(u,v);
        uint32_t first = uint32_t(mesh.v.size());
        for (unsigned corner : {0,1,3,2}) {
            float x = corner&1, y = corner>>1;
            mesh.v.push_back({n*.5f+u*(x-.5f)+v*(y-.5f),n,x,1-y,{1,1,1},m});
        }
        for (unsigned index : {0,1,2,0,2,3}) mesh.i.push_back(first+index);
    };
    Vec3 x{1,0,0}, y{0,1,0}, z{0,0,1};
    face(x,y); face(-x,y); face(z,x); face(-z,x); face(y,z); face(y,-z);
    return mesh;
}

// A row of neutral calibration boxes, shadow casters and reflective panels.
// Heights and widths are deliberately simple so contact errors are visible.
Scene fixture() {
    Scene scene;
    for (uint32_t m=0;m<Count;++m) scene.add(cube(Material(m)));
    auto box = [&](Material m, Vec3 p, Vec3 size, Color c) {
        scene.objects.push_back({m,p,0,size,c});
    };
    Color cream{.96f,.92f,.84f}, black{.11f,.105f,.095f};
    box(Asphalt,{0,-.05f,-60},{10,.1f,140},{.29f,.29f,.28f});
    box(Pavers,{-6.5f,0,-60},{3,.23f,140},{.68f,.61f,.55f});
    box(Grass,{6.5f,0,-60},{3,.22f,140},{.36f,.45f,.16f});
    box(Water,{13,-1.55f,-60},{10,.1f,140},{.03f,.45f,.51f});
    box(Stone,{8,-.75f,-60},{.32f,1.8f,140},cream);
    box(Stone,{18,-.75f,-60},{.32f,1.8f,140},cream);
    for (int b=0;b<7;++b) {
        float z = -4-16*b;
        Color wall = b%2 ? Color{.91f,.55f,.40f} : Color{.54f,.71f,.82f};
        box(Stucco,{-12,6.5f,z},{8,13,15.8f},wall);
        box(Facade,{22,7,z},{8,14,15.8f},{.32f,.50f,.64f});
        box(Concrete,{-5,.063f,z},{.22f,.135f,15.96f},cream);
        for (int k=0;k<4;++k) {
            float h = .5f+k*3.1f;
            box(Stone,{-7.92f,h,z},{.45f,.21f,16},cream);
            box(Tile,{17.91f,h,z},{.38f,.15f,16},cream);
            for (int a=-6;a<=6;a+=3) {
                box(Stone,{-7.97f,h+1.46f,z+a},{.25f,2.06f,1.57f},cream);
                box(Glass,{-7.82f,h+1.46f,z+a},{.08f,1.82f,1.24f},{.15f,.26f,.34f});
                box(Wood,{-7.75f,h+1.46f,z+a},{.08f,1.82f,.07f},black);
            }
        }
        for (int k=0;k<4;++k)
            box(RoadMark,{0,.001f,z-4*k},{.12f,.002f,1.85f},cream);
        box(Bark,{6,2.8f,z},{.47f,5.6f,.43f},{.40f,.28f,.18f});
        box(Leaves,{6,5.7f,z},{4.9f,3.95f,5},{.32f,.48f,.13f});
        box(Metal,{-5.56f,2.2f,z},{.13f,4.4f,.13f},black);
        box(Lamp,{-5.56f,4.4f,z},{.25f,.58f,.25f},{1,.82f,.55f});
        box(Sign,{5.8f,1.95f,z+1},{.65f,.7f,.07f},{.8f,.1f,.06f});
        box(Metal,{5.8f,1,z+1},{.04f,2,.04f},black);
        box(Paint,{-3.45f,.63f,z},{1.9f,.79f,4.6f},b%2 ? cream : Color{.17f,.32f,.55f});
        box(Glass,{-3.45f,1.23f,z},{1.72f,.48f,3.01f},{.15f,.17f,.18f});
        box(Chrome,{-3.45f,.35f,z+2.32f},{1.89f,.12f,.06f},cream);
        box(Cloth,{-3.45f,1.53f,z},{1.75f,.12f,3.08f},cream);
        for (float a : {-1.5f,1.5f}) for (float x : {-4.33f,-2.57f})
            box(Tyre,{x,.31f,z+a},{.26f,.62f,.62f},black);
    }
    box(Interior,{1.6f,.8f,3},{3,.50f,.36f},{.19f,.16f,.15f});
    box(Paint,{1.6f,.95f,2.55f},{2,.09f,.56f},cream);
    box(Sand,{0,-.4f,-180},{220,.2f,100},cream);
    return scene;
}
} // namespace

int main(int argc, char** argv) {
    @autoreleasepool {
        if (argc<2) return 2;
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        if (!device) return 3;
        Renderer renderer;
        if (!renderer.init(device,format,argv[1])) return 4;
        Frame f;
        id<MTLTexture> small = target(device,319,179);
        complete(renderer.draw(small,f));
        auto sky = pixel(small,159,89);
        assert(sky[0]>190 && sky[1]>190 && sky[2]>190);
        Scene test;
        test.add(cube(Stucco));
        renderer.upload(test);
        f.dynamic.push_back({0,{0,0,-3},0,{2,2,1},{.95f,.05f,.04f}});
        complete(renderer.draw(small,f));
        auto red = pixel(small,159,89);
        assert(red[2]>160 && red[0]<90 && red[1]<90);
        f.dynamic.clear();
        complete(renderer.draw(small,f));
        assert(pixel(small,159,89)==sky);
        for (int row=0;row<100;++row) for (int col=0;col<200;++col) {
            test.objects.push_back({0,{(col-100)*.38f,0,-42-row*.5f},0,
                                      {.36f,.65f,.36f},{.95f,.05f,.04f}});
        }
        renderer.upload(test);
        complete(renderer.draw(small,f));
        auto crowd = pixel(small,159,89);
        assert(crowd[2]>crowd[0]+80);
        renderer.upload(fixture());
        f.camera = {{1.6f,1.65f,4},0,-.073f,0,.956f};
        id<MTLTexture> medium = target(device,1280,720);
        id<MTLCommandBuffer> last = nil;
        for (int i=0;i<5;++i) {
            f.time = i/60.f;
            last = renderer.draw(medium,f);
        }
        complete(last);
        assert(pixel(medium,640,40)[0]>pixel(medium,640,468)[0]);
        std::printf("%s, 1280x720 sample %.2f ms GPU\n",device.name.UTF8String,
                    1000*(last.GPUEndTime-last.GPUStartTime));
        id<MTLTexture> large = target(device,3840,2160);
        complete(renderer.draw(large,f));
        double elapsed = 0;
        for (int frame=0;frame<3;++frame) {
            f.time += 1/60.f;
            last = renderer.draw(large,f);
            complete(last);
            elapsed += last.GPUEndTime-last.GPUStartTime;
        }
        auto road = pixel(large,1920,1404);
        assert(road[0]>10 && road[0]<200);
        std::printf("3840x2160 three-frame mean %.2f ms GPU, road RGB %u %u %u\n",
                    1000*elapsed/3,road[2],road[1],road[0]);
        if (argc>=3) save(large,argv[2]);
        f.camera = {{9,1.65f,-12},.44f,-.19f,0,.986f};
        complete(renderer.draw(medium,f));
        if (argc>=4) save(medium,argv[3]);
        std::array<Pixel,32> waves;
        for (unsigned i=0;i<waves.size();++i) waves[i] = pixel(medium,540+7*i,590);
        f.time += 1;
        complete(renderer.draw(medium,f));
        unsigned changed = 0;
        for (unsigned i=0;i<waves.size();++i) changed += waves[i]!=pixel(medium,540+7*i,590);
        assert(changed>8);
        complete(renderer.draw(small,f));
        CAMetalLayer* layer = [CAMetalLayer layer];
        layer.device = device;
        layer.pixelFormat = format;
        layer.framebufferOnly = YES;
        layer.drawableSize = CGSizeMake(320,180);
        id<CAMetalDrawable> drawable = [layer nextDrawable];
        assert(drawable);
        assert(!renderer.draw(small,f,drawable));
        complete(renderer.draw(drawable.texture,f,drawable));
        std::puts("Metal smoke passed");
    }
}
