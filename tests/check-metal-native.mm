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
Mesh quad(Material material, Vec3 a, Vec3 b, Vec3 c, Vec3 d,
          Vec3 normal, float u0, float u1, float v0, float v1) {
    Mesh mesh;
    mesh.v = {{a,normal,u0,v0,{1,1,1},material},
              {b,normal,u1,v0,{1,1,1},material},
              {c,normal,u1,v1,{1,1,1},material},
              {d,normal,u0,v1,{1,1,1},material}};
    mesh.i = {0,1,2,0,2,3};
    return mesh;
}

// Small integration fixture: the same canopy is rendered as a cutout, a
// solid and absent, so its visible and cast-shadow coverage can be compared.
Scene illuminationFixture(int canopy) {
    Scene scene;
    auto add = [&](Mesh m, Color tint) {
        auto id=scene.add(std::move(m));
        scene.objects.push_back({id,{},0,{1,1,1},tint});
    };
    add(quad(Asphalt,{-8,0,-14},{0,0,-14},{0,0,6},{-8,0,6},{0,1,0},0,5,0,12),{.30f,.30f,.29f});
    add(quad(Grass,{0,0,-14},{8,0,-14},{8,0,6},{0,0,6},{0,1,0},0,5,0,12),{.34f,.47f,.18f});
    add(quad(Facade,{-7,5,-13},{-2,5,-13},{-2,.3f,-13},{-7,.3f,-13},{0,0,1},.006f,.494f,.006f,.494f),{.95f,.95f,.95f});
    add(quad(Glass,{2,5,-13},{7,5,-13},{7,.3f,-13},{2,.3f,-13},{0,0,1},0,1,0,1),{.33f,.48f,.56f});
    if (canopy) {
        float u0=canopy==1 ? 2.005f : .005f;
        float u1=canopy==1 ? 2.495f : .495f;
        add(quad(Leaves,{-3,2.7f,-9},{3,2.7f,-9},{3,2.7f,-3},{-3,2.7f,-3},{0,1,0},u0,u1,.005f,.495f),{.96f,.96f,.96f});
    }
    return scene;
}

int illumination(id<MTLDevice> device, const char* resources, const char* image) {
    Renderer renderer;
    if (!renderer.init(device,format,resources)) return 4;
    Frame f; f.camera={{0,5,9},0,-.29f,0,.94f};
    id<MTLTexture> canvas=target(device,960,540);
    std::array<std::vector<uint8_t>,3> images;
    for (int mode=0;mode<3;++mode) {
        renderer.upload(illuminationFixture(mode));
        auto cmd=renderer.draw(canvas,f); complete(cmd);
        images[mode].resize(960*540*4);
        [canvas getBytes:images[mode].data() bytesPerRow:960*4 fromRegion:MTLRegionMake2D(0,0,960,540) mipmapLevel:0];
        if (mode==1 && image) save(canvas,image);
        std::printf("illumination mode=%d gpu_ms=%.2f\n",mode,1000*(cmd.GPUEndTime-cmd.GPUStartTime));
    }
    unsigned cutoutChanges=0,solidChanges=0,shapeDifferences=0;
    for(size_t i=0;i<960*540;++i){
        int a=0,b=0,c=0;
        for(int k=0;k<3;++k){a+=abs(int(images[1][i*4+k])-int(images[0][i*4+k]));
                              b+=abs(int(images[2][i*4+k])-int(images[0][i*4+k]));
                              c+=abs(int(images[1][i*4+k])-int(images[2][i*4+k]));}
        cutoutChanges+=a>18;solidChanges+=b>18;shapeDifferences+=c>18;
    }
    std::printf("canopy changed_pixels cutout=%u solid=%u cutout_vs_solid=%u\n",cutoutChanges,solidChanges,shapeDifferences);
    if(cutoutChanges<100 || solidChanges<100 || shapeDifferences<100) return 5;
    // Point down from below the canopy: differences are cast light/occlusion,
    // rather than the visible leaves themselves.
    f.camera={{0,1.3f,3},0,-.48f,0,.8f};
    for (int mode=0;mode<3;++mode) {
        renderer.upload(illuminationFixture(mode));
        complete(renderer.draw(canvas,f));
        [canvas getBytes:images[mode].data() bytesPerRow:960*4 fromRegion:MTLRegionMake2D(0,0,960,540) mipmapLevel:0];
    }
    unsigned shadowCutout=0,shadowSolid=0,shadowShape=0;
    for(size_t i=0;i<960*540;++i) {
        int a=0,b=0,c=0;
        for(int k=0;k<3;++k){a+=abs(int(images[1][i*4+k])-int(images[0][i*4+k]));
                              b+=abs(int(images[2][i*4+k])-int(images[0][i*4+k]));
                              c+=abs(int(images[1][i*4+k])-int(images[2][i*4+k]));}
        shadowCutout+=a>12;shadowSolid+=b>12;shadowShape+=c>12;
    }
    std::printf("ground changed_pixels cutout=%u solid=%u cutout_vs_solid=%u\n",shadowCutout,shadowSolid,shadowShape);
    if(shadowCutout<30 || shadowSolid<30 || shadowShape<30) return 6;
    return 0;
}
Scene mirrorFixture(int canopy) {
    Scene scene;
    auto add=[&](Mesh mesh, Color colour){auto meshId=scene.add(std::move(mesh));scene.objects.push_back({meshId,{},0,{1,1,1},colour});};
    add(quad(Water,{-12,-1.5f,-30},{12,-1.5f,-30},{12,-1.5f,4},{-12,-1.5f,4},{0,1,0},0,1,0,1),{.03f,.45f,.51f});
    add(quad(Stucco,{-8,7,-14},{8,7,-14},{8,-1.5f,-14},{-8,-1.5f,-14},{0,0,1},0,8,0,4),{.85f,.76f,.63f});
    if(canopy) {
        float u0=canopy==1 ? 2.005f : .005f, u1=canopy==1 ? 2.495f : .495f;
        add(quad(Leaves,{-3,5,-8},{3,5,-8},{3,-1,-8},{-3,-1,-8},{0,0,1},u0,u1,.005f,.495f),{.96f,.96f,.96f});
    }
    return scene;
}
int mirrorProbe(id<MTLDevice> device, const char* resources, const char* image) {
    Renderer renderer;
    if (!renderer.init(device,format,resources)) return 4;
    Frame f; f.camera={{0,1.5f,7},0,-.12f,0,.94f};
    id<MTLTexture> canvas=target(device,960,540);
    std::array<std::vector<uint8_t>,2> images;
    for(int mode=1;mode<=2;++mode) {
        renderer.upload(mirrorFixture(mode));complete(renderer.draw(canvas,f));
        images[mode-1].resize(960*540*4);
        [canvas getBytes:images[mode-1].data() bytesPerRow:960*4 fromRegion:MTLRegionMake2D(0,0,960,540) mipmapLevel:0];
        if(mode==1 && image)save(canvas,image);
    }
    unsigned changed=0;
    for(size_t i=960*300;i<960*540;++i){int d=0;for(int c=0;c<3;++c)d+=abs(int(images[0][i*4+c])-int(images[1][i*4+c]));changed+=d>12;}
    std::printf("water lower-frame cutout_vs_solid=%u\n",changed);
    return changed>100 ? 0 : 8;
}
int signProbe(id<MTLDevice> device, const char* resources, const char* image) {
    Renderer renderer;
    if (!renderer.init(device,format,resources)) return 4;
    Scene scene;
    auto meshId=scene.add(quad(Sign,{-1,1,-2},{1,1,-2},{1,-1,-2},{-1,-1,-2},{0,0,1},2,3,0,1));
    scene.objects.push_back({meshId,{},0,{1,1,1},{1,1,1}});
    renderer.upload(scene);
    Frame f; f.camera={{0,0,2},0,0,0,1.05f};
    id<MTLTexture> canvas=target(device,640,360);
    complete(renderer.draw(canvas,f));
    if(image)save(canvas,image);
    Pixel top=pixel(canvas,320,130),bottom=pixel(canvas,320,230);
    std::printf("sign top RGB %u %u %u bottom RGB %u %u %u\n",top[2],top[1],top[0],bottom[2],bottom[1],bottom[0]);
    return top[2]>top[0]+40 && bottom[0]>bottom[2]+40 ? 0 : 7;
}
int fieldProbe(id<MTLDevice> device, const char* withField, const char* noField, const char* image) {
    std::array<std::vector<uint8_t>,2> images;
    for(int i=0;i<2;++i) {
        Renderer renderer;
        if (!renderer.init(device,format,i==0 ? withField : noField)) return 4;
        renderer.upload(illuminationFixture(0));
        Frame f; f.camera={{0,5,9},0,-.29f,0,.94f};
        id<MTLTexture> canvas=target(device,320,180);
        complete(renderer.draw(canvas,f));
        images[i].resize(320*180*4);
        [canvas getBytes:images[i].data() bytesPerRow:320*4 fromRegion:MTLRegionMake2D(0,0,320,180) mipmapLevel:0];
        if(i==0 && image)save(canvas,image);
    }
    unsigned changed=0; double difference=0;
    for(size_t i=0;i<320*180;++i){int d=0;for(int c=0;c<3;++c)d+=abs(int(images[0][i*4+c])-int(images[1][i*4+c]));changed+=d>=3;difference+=d;}
    std::printf("street field changed_pixels=%u mean_rgb_delta=%.3f\n",changed,difference/(320*180*3));
    return changed>30 ? 0 : 9;
}
int fallbackProbe(id<MTLDevice> device, const char* resources, const char* image) {
    Renderer renderer;
    if (!renderer.init(device,format,resources)) return 4;
    renderer.upload(illuminationFixture(1));
    Frame f; f.camera={{0,5,9},0,-.29f,0,.94f};
    id<MTLTexture> canvas=target(device,320,180);
    complete(renderer.draw(canvas,f));
    if (image) save(canvas,image);
    Pixel centre=pixel(canvas,160,90);
    std::printf("no-asset fixture centre RGB %u %u %u\n",centre[2],centre[1],centre[0]);
    return 0;
}
int skyProbe(id<MTLDevice> device, const char* resources, const char* image) {
    Renderer renderer;
    if (!renderer.init(device,format,resources)) return 4;
    Frame f; f.camera={{0,1,0},2.261f,.49f,0,1.05f};
    id<MTLTexture> canvas=target(device,640,360);
    complete(renderer.draw(canvas,f));
    if(image)save(canvas,image);
    Pixel centre=pixel(canvas,320,180);
    std::printf("sky RGB %u %u %u\n",centre[2],centre[1],centre[0]);
    return 0;
}
} // namespace

int main(int argc, char** argv) {
    @autoreleasepool {
        if (argc<2) return 2;
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        if (!device) return 3;
        if (argc>=4 && std::string(argv[2])=="--field-test")
            return fieldProbe(device,argv[1],argv[3],argc>=5 ? argv[4] : nullptr);
        if (argc>=3 && std::string(argv[2])=="--mirror-test")
            return mirrorProbe(device,argv[1],argc>=4 ? argv[3] : nullptr);
        if (argc>=3 && std::string(argv[2])=="--sign-test")
            return signProbe(device,argv[1],argc>=4 ? argv[3] : nullptr);
        if (argc>=3 && std::string(argv[2])=="--fallback")
            return fallbackProbe(device,argv[1],argc>=4 ? argv[3] : nullptr);
        if (argc>=3 && std::string(argv[2])=="--sky")
            return skyProbe(device,argv[1],argc>=4 ? argv[3] : nullptr);
        if (argc>=3 && std::string(argv[2])=="--illumination")
            return illumination(device,argv[1],argc>=4 ? argv[3] : nullptr);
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
