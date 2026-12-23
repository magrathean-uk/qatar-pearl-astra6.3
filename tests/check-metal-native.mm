// Standalone Metal smoke check. Arguments: resourceDir [road.png [water.png]],
// or resourceDir and one of the modes in main. tests/native-metal.sh runs all
// of them, each with its own resource folder.
// Link with Renderer.mm, the frameworks in Renderer.hpp and -Isrc.
// This deliberately has no dependency on the Cocoa app or world generator.
#include "Renderer.hpp"
#include "Probes.hpp"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>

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

// One colour everywhere: nothing was drawn.
bool blank(id<MTLTexture> t) {
    std::vector<Pixel> pixels(t.width*t.height);
    [t getBytes:pixels.data() bytesPerRow:4*t.width fromRegion:MTLRegionMake2D(0,0,t.width,t.height) mipmapLevel:0];
    return std::all_of(pixels.begin(),pixels.end(),[&](Pixel p) { return p==pixels[0]; });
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
    return blank(canvas) ? 19 : 0;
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
    return blank(canvas) ? 19 : 0;
}
// A complete, deliberately artificial 5-probe field with the current sun.
// All output is written to the caller's isolated build directory.
bool makeProbeFixture(const std::string& root, const std::string& library, int variant) {
    namespace fs=std::filesystem;
    std::error_code ec;
    fs::create_directories(root+"/sky",ec);if(ec)return false;
    fs::copy_file(library,root+"/Pearl.metallib",fs::copy_options::overwrite_existing,ec);if(ec)return false;
    if(variant==0)return true; // Missing: ordinary fallback.
    std::ofstream f(root+"/sky/probes.prb",std::ios::binary);
    if(!f)return false;
    if(variant==3){f.write("bad",3);return bool(f);}
    ProbeHeader h{};std::memcpy(h.magic,"PEARLPRB",8);
    h.version=2;h.count=5;h.columns=32;h.rows=1;h.tileWidth=130;h.tileHeight=66;h.width=4160;h.height=66;
    Vec3 sun=unit(Frame{}.sun);h.sun[0]=sun.x;h.sun[1]=sun.y;h.sun[2]=sun.z;
    h.range=4;h.layers=variant==2?126:127;h.flags=variant==2?1:0;
    const ProbePoint points[]={{-20,1.65f,0},{-10,1.65f,0},{0,1.65f,0},{10,1.65f,0},{20,1.65f,0}};
    std::vector<uint8_t> pixels(size_t(h.width)*h.height*4);
    const uint8_t colours[5][4]={{62,2,2,255},{2,55,2,255},{48,4,48,255},{2,2,60,255},{2,55,55,255}};
    for(unsigned y=0;y<h.height;++y)for(unsigned tile=0;tile<5;++tile)for(unsigned x=0;x<h.tileWidth;++x)
        std::memcpy(&pixels[(size_t(y)*h.width+tile*h.tileWidth+x)*4],colours[tile],4);
    f.write(reinterpret_cast<const char*>(&h),sizeof(h));f.write(reinterpret_cast<const char*>(points),sizeof(points));
    f.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());return bool(f);
}
// A sign sheet with red above blue in its own resource directory.
bool makeSignFixture(const std::string& root, const std::string& library) {
    std::error_code ec;
    std::filesystem::create_directories(root+"/textures",ec);
    if (ec || !makeProbeFixture(root,library,0)) return false;
    constexpr size_t side = 1024;
    CGColorSpaceRef rgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef c = CGBitmapContextCreate(nullptr,side,side,8,4*side,rgb,uint32_t(kCGImageAlphaNoneSkipLast));
    CGColorSpaceRelease(rgb);
    if (!c) return false;
    // The CoreGraphics origin is at the bottom left.
    CGContextSetRGBFillColor(c,.1,.1,.9,1);
    CGContextFillRect(c,CGRectMake(0,0,side,side/2));
    CGContextSetRGBFillColor(c,.9,.1,.1,1);
    CGContextFillRect(c,CGRectMake(0,side/2,side,side/2));
    CGImageRef image = CGBitmapContextCreateImage(c);
    CGContextRelease(c);
    if (!image) return false;
    NSURL* url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:(root+"/textures/Sign.png").c_str()]];
    CGImageDestinationRef file = CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    bool saved = false;
    if (file) {
        CGImageDestinationAddImage(file,image,nullptr);
        saved = CGImageDestinationFinalize(file);
        CFRelease(file);
    }
    CGImageRelease(image);
    return saved;
}
int signProbe(id<MTLDevice> device, const char* resources, const std::string& root, const char* image) {
    if (!makeSignFixture(root,std::string(resources)+"/Pearl.metallib")) return 10;
    Renderer renderer;
    if (!renderer.init(device,format,root)) return 4;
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
Scene probeScene(Material material,float z,float cameraX,float cameraY=1.65f) {
    Scene scene; auto mesh=scene.add(cube(material));
    float scale=std::abs(z)/5.f;
    scene.objects.push_back({mesh,{cameraX,cameraY,z},0,{2.4f*scale,2.4f*scale,.12f}, {.45f,.45f,.45f}});
    return scene;
}
Scene reflectedMovingFixture() {
    Scene scene;
    Vec3 centre{0,1.65f,-5}, u{.92388f,0,-.38268f}, v{0,1,0};
    auto pane=scene.add(quad(Chrome,centre-u*2+v*2,centre+u*2+v*2,
                             centre+u*2-v*2,centre-u*2-v*2,{.38268f,0,.92388f},0,1,0,1));
    scene.objects.push_back({pane});
    scene.add(cube(Paint)); // dynamic instance, not in the baked field
    return scene;
}
int reflectionProbe(id<MTLDevice> device,const char* resources,const char* output) {
    namespace fs=std::filesystem;
    std::string root=output;
    const std::string library=std::string(resources)+"/Pearl.metallib";
    const char* names[]={"missing","valid","partial","invalid"};
    for(int i=0;i<4;++i)if(!makeProbeFixture(root+"/"+names[i],library,i))return 10;
    constexpr int cases=9;
    std::array<std::array<Pixel,cases>,4> samples{};
    for(int variant=0;variant<4;++variant) {
        Renderer renderer;
        if(!renderer.init(device,format,root+"/"+names[variant]))return 11;
        id<MTLTexture> canvas=target(device,320,180);
        for(int c=0;c<cases;++c) {
            Material material=c==1?Paint:c==2?Glass:(c==3||c==6)?Facade:c==4?Asphalt:c==5?Water:Chrome;
            float z=c==6?-60.f:-5.f;
            float y=c==8?20.f:1.65f;
            renderer.upload(probeScene(material,z,0,y));
            Frame f;f.camera={{0,y,0},0,0,0,.94f};
            if(c==7)f.sun=-f.sun;
            complete(renderer.draw(canvas,f));samples[variant][c]=pixel(canvas,160,90);
            if(c==0 && (variant==0||variant==1))save(canvas,(root+"/"+names[variant]+".png").c_str());
        }
        if(variant<2) {
            renderer.upload(probeScene(Chrome,-5,0));Frame f;f.camera={{0,1.65f,0},0,0,0,.94f};
            double gpu=0;
            for(int j=0;j<4;++j){auto cb=renderer.draw(canvas,f);complete(cb);if(j)gpu+=cb.GPUEndTime-cb.GPUStartTime;}
            std::printf("probe %s 320x180 GPU mean %.3f ms (three frames)\n",names[variant],gpu*1000/3);
        }
    }
    auto diff=[](Pixel a,Pixel b){int d=0;for(int k=0;k<3;++k)d+=std::abs(int(a[k])-int(b[k]));return d;};
    for(int c=0;c<cases;++c) {
        int change=diff(samples[0][c],samples[1][c]);
        std::printf("probe case=%d change=%d partial=%d invalid=%d\n",c,change,
                    diff(samples[0][c],samples[2][c]),diff(samples[0][c],samples[3][c]));
        if(diff(samples[0][c],samples[2][c])||diff(samples[0][c],samples[3][c]))return 12;
        if(c<4 && change<2)return 13;
        if(c>=4 && change!=0)return 14;
    }
    // Across an equal-distance fourth/fifth handover, move the panel with the
    // camera to keep projected geometry fixed and isolate the selection change.
    Renderer renderer;if(!renderer.init(device,format,root+"/valid"))return 15;
    id<MTLTexture> canvas=target(device,320,180);
    Pixel previous{};int maxStep=0;
    for(int i=-10;i<=10;++i){
        float x=i*.01f;renderer.upload(probeScene(Chrome,-5,x));
        Frame f;f.camera={{x,1.65f,0},0,0,0,.94f};complete(renderer.draw(canvas,f));
        Pixel current=pixel(canvas,160,90);if(i!=-10)maxStep=std::max(maxStep,diff(previous,current));previous=current;
    }
    std::printf("probe handover max RGB step=%d\n",maxStep);
    if(maxStep>6)return 16;
    std::array<std::array<Pixel,2>,2> moving{};
    std::array<std::array<std::vector<uint8_t>,2>,2> movingImages;
    for(int variant=0;variant<2;++variant) {
        Renderer r;if(!r.init(device,format,root+"/"+names[variant]))return 17;
        r.upload(reflectedMovingFixture());id<MTLTexture> t=target(device,320,180);
        for(int state=0;state<2;++state) {
            Frame f;f.camera={{0,1.65f,0},0,0,0,.94f};
            f.dynamic.push_back({1,{state ? -1.5f : 1.5f,1.65f,-3.5f},0,{.65f,.65f,.65f},{.03f,.95f,.03f}});
            complete(r.draw(t,f));moving[variant][state]=pixel(t,160,90);
            auto& image=movingImages[variant][state];image.resize(320*180*4);
            [t getBytes:image.data() bytesPerRow:320*4 fromRegion:MTLRegionMake2D(0,0,320,180) mipmapLevel:0];
        }
    }
    for(int variant=0;variant<2;++variant) {
        unsigned changed=0;int maximum=0;
        for(int y=60;y<120;++y)for(int x=140;x<180;++x) {
            size_t i=(size_t(y)*320+x)*4;int delta=0;
            for(int c=0;c<3;++c)delta+=std::abs(int(movingImages[variant][0][i+c])-int(movingImages[variant][1][i+c]));
            changed+=delta>6;maximum=std::max(maximum,delta);
        }
        std::printf("moving panel %s changed=%u max_rgb_delta=%d\n",names[variant],changed,maximum);
    }
    std::printf("moving reflection RGB delta missing=%d valid=%d\n",diff(moving[0][0],moving[0][1]),diff(moving[1][0],moving[1][1]));
    if(diff(moving[0][0],moving[0][1])<3 || diff(moving[1][0],moving[1][1])<3)return 18;
    return 0;
}
} // namespace

int main(int argc, char** argv) {
    @autoreleasepool {
        if (argc<2) return 2;
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        if (!device) return 3;
        if (argc>=4 && std::string(argv[2])=="--probe-field-test")
            return reflectionProbe(device,argv[1],argv[3]);
        if (argc>=4 && std::string(argv[2])=="--field-test")
            return fieldProbe(device,argv[1],argv[3],argc>=5 ? argv[4] : nullptr);
        if (argc>=3 && std::string(argv[2])=="--mirror-test")
            return mirrorProbe(device,argv[1],argc>=4 ? argv[3] : nullptr);
        if (argc>=4 && std::string(argv[2])=="--sign-test")
            return signProbe(device,argv[1],argv[3],argc>=5 ? argv[4] : nullptr);
        if (argc>=3 && std::string(argv[2])=="--fallback")
            return fallbackProbe(device,argv[1],argc>=4 ? argv[3] : nullptr);
        if (argc>=3 && std::string(argv[2])=="--sky")
            return skyProbe(device,argv[1],argc>=4 ? argv[3] : nullptr);
        if (argc>=3 && std::string(argv[2])=="--illumination")
            return illumination(device,argv[1],argc>=4 ? argv[3] : nullptr);
        if (argc>=3 && std::string(argv[2]).starts_with("--")) return 2; // unknown, or an argument is missing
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
