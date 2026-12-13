// GPU probe of the cast iron cover shader (docs/RoadIron.md); see native-roadiron.sh.
#include "Renderer.hpp"
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>
#import <Metal/Metal.h>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using uint = unsigned;
static inline float smoothstep(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
static inline float mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float fract(float x) { return x - std::floor(x); }
static inline float clamp(float x, float a, float b) { return std::clamp(x, a, b); }
using std::abs; using std::max; using std::min; using std::sqrt; using std::floor;
#define PEARL_ROADIRON_PORTABLE 1
#include "RoadIron.metal.h"
struct Case { float q[4]; };
struct Result { float p[4]; uint32_t tag[4]; };
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("roadiron: FAIL "); std::printf(__VA_ARGS__); std::printf("\n"); fails++; } } while (0)

// ---- rendered road: tagged covers on the left, the same geometry as ordinary
// Metal (the old look) on the right, at equal distances. ----
using namespace pearl;
constexpr int W = 960, H = 540;
static void saveImage(const std::vector<uint8_t>& data, const std::string& path) {
  auto space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  auto provider = CGDataProviderCreateWithData(nullptr, data.data(), data.size(), nullptr);
  auto image = CGImageCreate(W, H, 8, 32, W * 4, space, uint32_t(kCGBitmapByteOrder32Little) | uint32_t(kCGImageAlphaPremultipliedFirst), provider, nullptr, false, kCGRenderingIntentDefault);
  auto dst = CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(path.c_str())], CFSTR("public.png"), 1, nullptr);
  CGImageDestinationAddImage(dst, image, nullptr); CGImageDestinationFinalize(dst);
  CFRelease(dst); CGImageRelease(image); CGDataProviderRelease(provider); CGColorSpaceRelease(space);
}
struct Cover { float x, z; uint cls; bool tagged; };
static void cover(Mesh& m, const Cover& c) {
  std::vector<std::array<float, 2>> pts;
  if (c.cls == 1) pts = {{-.21f, -.45f}, {.21f, -.45f}, {.21f, .45f}, {-.21f, .45f}};
  else if (c.cls == 3) pts = {{-.3f, -.3f}, {.3f, -.3f}, {.3f, .3f}, {-.3f, .3f}};
  else for (int k = 0; k < 14; k++) { float a = k * 2 * 3.14159265f / 14; pts.push_back({.33f * std::cos(a), .33f * std::sin(a)}); }
  Color tint = c.cls == 1 ? Color{.10f, .10f, .105f} : c.cls == 2 ? Color{.17f, .165f, .16f} : Color{.52f, .52f, .5f};
  uint32_t b = uint32_t(m.v.size());
  for (auto& q : pts) {
    Vec3 p{c.x + q[0], .005f, c.z - q[1]};  // forward is -z
    float u = c.tagged ? PEARL_ROADIRON_U + q[0] : p.x, v = c.tagged ? PEARL_ROADIRON_V - PEARL_ROADIRON_STEP * float(c.cls) + q[1] : p.z;
    m.v.push_back({p, {0, 1, 0}, u, v, tint, uint32_t(Metal)});
  }
  for (uint32_t k = 1; k + 1 < pts.size(); k++) { m.i.push_back(b); m.i.push_back(b + k); m.i.push_back(b + k + 1); }
}
static void renderChecks(id<MTLDevice> dev, const char* dir) {
  const float dists[3] = {5.5f, 7.5f, 10.5f};
  std::vector<Cover> covers;
  for (uint c = 1; c <= 3; c++) { covers.push_back({-1.1f, -dists[c - 1], c, true}); covers.push_back({1.1f, -dists[c - 1], c, false}); }
  Scene scene; Mesh road, iron;
  float s = 60;
  for (Vec3 p : {Vec3{-s, 0, s}, Vec3{s, 0, s}, Vec3{s, 0, -s}, Vec3{-s, 0, -s}}) road.v.push_back({p, {0, 1, 0}, p.x * .25f, p.z * .25f, {.36f, .36f, .37f}, uint32_t(Asphalt)});
  road.i = {0, 1, 2, 0, 2, 3};
  for (auto& c : covers) cover(iron, c);
  scene.objects.push_back({scene.add(std::move(road))});
  scene.objects.push_back({scene.add(std::move(iron))});
  setenv("PEARL_TAA", "0", 1);
  Renderer r; CHECK(r.init(dev, MTLPixelFormatBGRA8Unorm_sRGB, dir), "renderer init"); if (fails) return;
  r.upload(scene);
  auto td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB width:W height:H mipmapped:NO];
  td.storageMode = MTLStorageModeShared; td.usage = MTLTextureUsageRenderTarget;
  id<MTLTexture> t = [dev newTextureWithDescriptor:td];
  struct Light { const char* name; Vec3 sun; bool night, haze, blue; };
  const Light lights[] = {{"day", unit(Vec3{.3f, .8f, .5f}), false, false, true}, {"grazing", unit(Vec3{.05f, .16f, -1.f}), false, false, true},
                          {"haze", unit(Vec3{.3f, .6f, -.6f}), false, true, false}, {"night", unit(Vec3{.3f, -.4f, .5f}), true, false, false}};
  for (const Light& L : lights) {
    Frame f; f.time = 1; f.camera.p = {0, 1.635f, 0}; f.camera.fov = 2 * std::atan(.5f); f.sun = L.sun; f.night = L.night; f.haze = L.haze; f.blueSky = L.blue;
    std::vector<uint8_t> img(W * H * 4);
    for (int k = 0; k < 2; k++) { @autoreleasepool { auto cb = r.draw(t, f); [cb waitUntilCompleted]; CHECK(cb.status == MTLCommandBufferStatusCompleted, "GPU draw"); } }
    [t getBytes:img.data() bytesPerRow:W * 4 fromRegion:MTLRegionMake2D(0, 0, W, H) mipmapLevel:0];
    saveImage(img, std::string(dir) + "/roadiron-" + L.name + ".png");
    double newMax = 0, oldMax = 0;
    for (uint c = 1; c <= 3; c++) {
      double lum[2] = {}, blue[2] = {};
      for (int side = 0; side < 2; side++) {
        const Cover& cv = covers[(c - 1) * 2 + side];
        float z = -cv.z, fpx = float(H);
        int cx = int(W / 2 + fpx * cv.x / z), cy = int(H / 2 + fpx * 1.63f / z);
        int hx = std::max(2, int(fpx * .12f / z)), hy = std::max(1, int(fpx * .12f * 1.63f / (z * z)));
        double R = 0, G = 0, B = 0; int n = 0;
        for (int y = cy - hy; y <= cy + hy; y++) for (int x = cx - hx; x <= cx + hx; x++) { size_t i = (size_t(y) * W + x) * 4; B += img[i]; G += img[i + 1]; R += img[i + 2]; n++; }
        R /= n; G /= n; B /= n; lum[side] = .2126 * R + .7152 * G + .0722 * B; blue[side] = B / std::max(1.0, R);
      }
      newMax = std::max(newMax, lum[0]); oldMax = std::max(oldMax, lum[1]);
      double road = 0, roadBlue = 0; { float z = -covers[(c - 1) * 2].z; int cy = int(H / 2 + float(H) * 1.63f / z); int n = 0;
        for (int y = cy - 1; y <= cy + 1; y++) for (int x = W / 2 - 8; x <= W / 2 + 8; x++) { size_t i = (size_t(y) * W + x) * 4; road += .2126 * img[i + 2] + .7152 * img[i + 1] + .0722 * img[i]; roadBlue += double(img[i]) / std::max(1, int(img[i + 2])); n++; }
        road /= n; roadBlue /= n; }
      std::printf("%-7s class %u  iron lum %5.1f b/r %.2f | old Metal lum %5.1f b/r %.2f | asphalt %5.1f b/r %.2f\n", L.name, c, lum[0], blue[0], lum[1], blue[1], road, roadBlue);
      // Asphalt alone adds a cool sky-dome term, so under a low gold sun the
      // dark casting sits slightly warmer than the road beside it.
      if (!L.night) {
        CHECK(blue[0] < 1.1 && std::fabs(blue[0] - roadBlue) < .2, "%s class %u iron hue (b/r %.2f, asphalt %.2f): not sky blue, not rust", L.name, c, blue[0], roadBlue);
        CHECK(lum[0] < .9 * road, "%s class %u iron (%.1f) not darker than the asphalt (%.1f)", L.name, c, lum[0], road);
      } else CHECK(lum[0] < 40 && (lum[0] < 20 || blue[0] < 1.2), "night class %u iron glints (%.1f, b/r %.2f)", c, lum[0], blue[0]);
    }
  }
}
int main(int argc, char** argv) {
  @autoreleasepool {
    if (argc < 2) return 2;
    id<MTLDevice> dev = MTLCreateSystemDefaultDevice();
    NSError* err = nil;
    id<MTLLibrary> lib = [dev newLibraryWithURL:[NSURL fileURLWithPath:@(argv[1])] error:&err];
    if (!lib) { std::printf("roadiron: FAIL library %s\n", err.localizedDescription.UTF8String); return 1; }
    id<MTLComputePipelineState> probe = [dev newComputePipelineStateWithFunction:[lib newFunctionWithName:@"probe"] error:&err];
    id<MTLComputePipelineState> band = [dev newComputePipelineStateWithFunction:[lib newFunctionWithName:@"band"] error:&err];
    std::vector<Case> cases;
    const float fws[] = {.0006f, .004f, .015f, .05f, .12f};
    for (uint c = 1; c <= 3; c++) for (float fw : fws) for (float y = -.44f; y <= .44f; y += .0137f) for (float x = -.3f; x <= .3f; x += .0113f)
      cases.push_back({{x, y, float(c), fw}});
    const NSUInteger n = cases.size();
    id<MTLBuffer> in = [dev newBufferWithBytes:cases.data() length:n * sizeof(Case) options:MTLResourceStorageModeShared];
    id<MTLBuffer> outB = [dev newBufferWithLength:n * sizeof(Result) options:MTLResourceStorageModeShared];
    id<MTLBuffer> bandB = [dev newBufferWithLength:n * 4 options:MTLResourceStorageModeShared];
    MTLTextureDescriptor* td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGB10A2Unorm width:4096 height:1 mipmapped:NO];
    td.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite; td.storageMode = MTLStorageModePrivate;
    id<MTLTexture> store = [dev newTextureWithDescriptor:td];
    id<MTLCommandQueue> q = [dev newCommandQueue];
    id<MTLCommandBuffer> cb = [q commandBuffer];
    id<MTLComputeCommandEncoder> e = [cb computeCommandEncoder];
    [e setComputePipelineState:probe]; [e setBuffer:in offset:0 atIndex:0]; [e setBuffer:outB offset:0 atIndex:1]; [e setTexture:store atIndex:0];
    [e dispatchThreads:MTLSizeMake(n, 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
    [e memoryBarrierWithScope:MTLBarrierScopeTextures];
    [e setComputePipelineState:band]; [e setTexture:store atIndex:0]; [e setBuffer:bandB offset:0 atIndex:0];
    [e dispatchThreads:MTLSizeMake(n, 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
    [e endEncoding]; [cb commit]; [cb waitUntilCompleted];
    const Result* r = (const Result*)outB.contents; const uint32_t* b = (const uint32_t*)bandB.contents;
    float worst = 0; size_t badTag = 0, falseTag = 0, badBand = 0;
    for (NSUInteger i = 0; i < n; i++) {
      const Case& c = cases[i];
      RoadIronPattern p = roadIronPattern(c.q[0], c.q[1], uint(c.q[2]), c.q[3]);
      worst = std::max({worst, std::fabs(p.height - r[i].p[0]) * 30.f, std::fabs(p.tone - r[i].p[1]), std::fabs(p.recess - r[i].p[2]), std::fabs(p.raised - r[i].p[3])});
      if (r[i].tag[0] != uint32_t(c.q[2])) badTag++;
      if (r[i].tag[1] != 0) falseTag++;
      if (b[i] != ((i & 3u) == 0 ? 1u : 0u)) badBand++;
    }
    std::printf("probe %lu samples: GPU vs CPU pattern worst %.5f, tag misses %zu, false tags %zu, band misses %zu\n", (unsigned long)n, worst, badTag, falseTag, badBand);
    CHECK(worst < .002f, "GPU pattern differs from the portable arithmetic (%.5f)", worst);
    CHECK(badTag == 0, "%zu tagged UVs decoded to the wrong class", badTag);
    CHECK(falseTag == 0, "%zu bronze or ordinary UVs read as iron", falseTag);
    CHECK(badBand == 0, "%zu roughness band misreads through RGB10A2 (iron 1, Metal .36/.565/.99)", badBand);
  }
  if (argc > 2) @autoreleasepool { renderChecks(MTLCreateSystemDefaultDevice(), argv[2]); }
  if (fails) return 1;
  std::printf("roadiron native: ok\n");
  return 0;
}
