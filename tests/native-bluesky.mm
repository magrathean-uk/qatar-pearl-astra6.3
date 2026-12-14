// Optional cloudless Gulf daylight (src/BlueSky.metal.h, docs/BlueSky.md).
// GPU probe: the live sceneSky with ViewData.pad0 bit 12 equals the measured
// "breeze" sceneSky on the real sky and golden textures for every bearing,
// altitude and roughness, and equals the normal sky without the bit; the bit
// changes nothing in haze, at night, for a low sun or for the fallback sky.
// Production Renderer: Frame.blueSky reaches the sky and its water
// reflection, is hidden by haze, night, a low sun and missing sky resources,
// and an on-off toggle leaves no trace. Built and run by tests/native-bluesky.sh.
#include "Renderer.hpp"
#include "Sky.hpp"
#include "GoldenHourMetal.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

using namespace pearl;
namespace {
constexpr uint32_t imageSky = 1u, goldenSky = 1u << 8, haze = 1u << 9, nightFlag = 1u << 10, blue = 1u << 12;
int failures = 0;
void check(bool ok, const char* why) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", why);
    if (!ok) ++failures;
}
void fatal(bool ok, const char* why) { if (!ok) { std::fprintf(stderr, "bluesky fatal: %s\n", why); std::exit(1); } }
struct F4 { float x, y, z, w; };
struct Case { F4 ray, sun; uint32_t flags[4]; F4 knobs; };
struct Result { F4 live, breeze, basis; };
F4 dir(float azimuth, float altitude) {
    return {std::cos(altitude) * std::cos(azimuth), std::sin(altitude), std::cos(altitude) * std::sin(azimuth), 0};
}
float rel(const F4& a, const F4& b) {
    float s = std::max({1.f, std::fabs(b.x), std::fabs(b.y), std::fabs(b.z)});
    return std::max({std::fabs(a.x - b.x), std::fabs(a.y - b.y), std::fabs(a.z - b.z)}) / s;
}
bool same(const F4& a, const F4& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
Case make(F4 ray, F4 sun, uint32_t flags, float rough) { return {ray, sun, {flags, 0, 0, 0}, {rough, 0, 0, 0}}; }
struct Probe {
    id<MTLDevice> device; id<MTLCommandQueue> queue; id<MTLComputePipelineState> pipe;
    id<MTLTexture> sky, golden;
    std::vector<Result> run(const std::vector<Case>& cases) {
        id<MTLBuffer> in = [device newBufferWithBytes:cases.data() length:cases.size() * sizeof(Case) options:MTLResourceStorageModeShared];
        id<MTLBuffer> out = [device newBufferWithLength:cases.size() * sizeof(Result) options:MTLResourceStorageModeShared];
        id<MTLCommandBuffer> cb = [queue commandBuffer];
        id<MTLComputeCommandEncoder> e = [cb computeCommandEncoder];
        [e setComputePipelineState:pipe];
        [e setBuffer:in offset:0 atIndex:0];
        [e setBuffer:out offset:0 atIndex:1];
        [e setTexture:sky atIndex:0];
        [e setTexture:golden atIndex:1];
        [e dispatchThreads:MTLSizeMake(cases.size(), 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
        [e endEncoding];
        [cb commit];
        [cb waitUntilCompleted];
        fatal(cb.status == MTLCommandBufferStatusCompleted, "probe completion");
        auto* r = static_cast<const Result*>(out.contents);
        return {r, r + cases.size()};
    }
};

// Production renderer on a Gulf water plane under open sky.
constexpr int W = 640, H = 360;
using Image = std::vector<uint8_t>;
Scene water() {
    Scene s; Mesh m;
    const float r = 2500.f;
    Vec3 corners[4] = {{-r, -1.5f, -r}, {r, -1.5f, -r}, {r, -1.5f, r}, {-r, -1.5f, r}};
    for (auto c : corners) { Vertex v; v.p = c; v.n = {0, 1, 0}; v.u = c.x / 4; v.v = c.z / 4; v.c = {.35f, .55f, .55f}; v.mat = Water; m.v.push_back(v); }
    m.i = {0, 2, 1, 0, 3, 2};
    s.objects.push_back({s.add(std::move(m))});
    return s;
}
Frame shot(Vec3 sun, bool blueSky) {
    Frame f;
    sun = unit(sun);
    float yaw = std::atan2(-sun.x, sun.z); // look away from the sun, along the bright blue side
    f.camera = {{0, 2.f, 0}, yaw, .10f, 0, .9f};
    f.time = 5.f;
    f.sun = sun;
    f.blueSky = blueSky;
    return f;
}
struct Gpu {
    id<MTLDevice> device; id<MTLTexture> target;
    Image read() {
        Image data(size_t(W) * H * 4);
        [target getBytes:data.data() bytesPerRow:W * 4 fromRegion:MTLRegionMake2D(0, 0, W, H) mipmapLevel:0];
        return data;
    }
    Image frames(Renderer& r, const Frame& f) {
        for (unsigned i = 0; i < r.temporalWarmupFrames(); ++i) @autoreleasepool {
            auto cb = r.draw(target, f);
            fatal(cb != nil, "encoding");
            [cb waitUntilCompleted];
            fatal(cb.status == MTLCommandBufferStatusCompleted, "GPU completion");
        }
        return read();
    }
    Image fresh(const std::string& dir, const Frame& f) {
        Renderer r;
        fatal(r.init(device, MTLPixelFormatBGRA8Unorm_sRGB, dir), "renderer initialisation");
        r.upload(water());
        r.resetTemporalHistory();
        return frames(r, f);
    }
};
double mean(const Image& a, int c, int top, int bottom) { // BGRA: 0 blue, 2 red
    double s = 0; for (int y = top; y < bottom; ++y) for (int x = 0; x < W; ++x) s += a[(size_t(y) * W + x) * 4 + c];
    return s / (double(bottom - top) * W);
}
double meanDiff(const Image& a, const Image& b, int top, int bottom) {
    double s = 0; size_t n = 0;
    for (int y = top; y < bottom; ++y) for (int x = 0; x < W; ++x) for (int c = 0; c < 3; ++c) {
        size_t i = (size_t(y) * W + x) * 4 + c; s += std::abs(int(a[i]) - int(b[i])); ++n;
    }
    return s / n;
}
} // namespace

int main(int argc, char** argv) {
    @autoreleasepool {
    fatal(argc == 4, "usage: native-bluesky <assets> <probe.metallib> <fixture-dir>");
    const std::string assets = argv[1], root = argv[3];
    Probe p;
    p.device = MTLCreateSystemDefaultDevice();
    fatal(p.device != nil, "Metal device");
    NSError* error = nil;
    id<MTLLibrary> lib = [p.device newLibraryWithURL:[NSURL fileURLWithPath:@(argv[2])] error:&error];
    if (!lib) { std::fprintf(stderr, "probe library: %s\n", error.description.UTF8String); return 1; }
    p.pipe = [p.device newComputePipelineStateWithFunction:[lib newFunctionWithName:@"probe"] error:&error];
    p.queue = [p.device newCommandQueue];
    SkyTextures sky;
    fatal(p.pipe && loadSky(p.device, assets, sky), "probe pipeline or sky textures");
    p.sky = sky.specular;
    p.golden = golden::load(p.device, assets);
    fatal(p.golden != nil, "golden layer");
    { id<MTLCommandBuffer> cb = [p.queue commandBuffer]; id<MTLBlitCommandEncoder> b = [cb blitCommandEncoder];
      [b generateMipmapsForTexture:p.golden]; [b endEncoding]; [cb commit]; [cb waitUntilCompleted]; }

    std::mt19937 rng(23);
    std::uniform_real_distribution<float> U(0.f, 1.f);
    const float twoPi = 6.2831853f;
    auto sunAt = [&](float y) { return dir(U(rng) * twoPi - 3.1415927f, std::asin(y)); };
    auto rough = [&] { return U(rng) < .4f ? 0.f : U(rng); };
    const uint32_t dayFlags[4] = {imageSky | goldenSky, imageSky, imageSky | goldenSky | haze, imageSky | haze};

    // 1. The measured breeze sky, case for case, with existing sky textures:
    //    every bearing, ray altitude, sun altitude and roughness.
    std::vector<Case> cases;
    for (int i = 0; i < 60000; ++i) {
        F4 ray = dir(U(rng) * twoPi - 3.1415927f, std::asin(U(rng) * 1.3f - .3f));
        cases.push_back(make(ray, sunAt(.02f + U(rng) * .95f), dayFlags[i % 4] | (i & 4 ? blue : 0u), rough()));
    }
    auto r = p.run(cases);
    float worstOn = 0, worstOff = 0; int changed = 0, clear = 0;
    for (size_t i = 0; i < cases.size(); ++i) {
        if (cases[i].flags[0] & blue) {
            worstOn = std::max(worstOn, rel(r[i].live, r[i].breeze));
            bool clearDay = !(cases[i].flags[0] & haze) && cases[i].sun.y >= .36f;
            clear += clearDay;
            changed += clearDay && rel(r[i].breeze, r[i].basis) > .01f;
        } else {
            worstOff = std::max(worstOff, rel(r[i].live, r[i].basis));
        }
    }
    std::printf("breeze match: worst relative %.3g with B, %.3g without; %d of %d clear-day rays changed\n",
                worstOn, worstOff, changed, clear);
    check(worstOn < 2e-5f, "B gives the measured breeze radiance at every bearing and roughness");
    check(worstOff < 2e-5f, "without B the sky is the normal (basis) sky");
    check(clear > 5000 && changed > clear * 9 / 10, "B changes the clear-day sky");

    // 2. Isolation, bit for bit: haze (H), night (N), a sun below the clear-day
    //    gate (low L presets) and the fallback sky ignore the bit.
    std::vector<Case> pairs;
    auto pair = [&](F4 ray, F4 sun, uint32_t flags, float k) {
        pairs.push_back(make(ray, sun, flags, k));
        pairs.push_back(make(ray, sun, flags | blue, k));
    };
    for (int i = 0; i < 8000; ++i) {
        F4 ray = dir(U(rng) * twoPi - 3.1415927f, std::asin(U(rng) * 1.3f - .3f));
        float k = rough();
        pair(ray, sunAt(.02f + U(rng) * .95f), imageSky | goldenSky | haze, k);
        pair(ray, sunAt(.02f + U(rng) * .95f), imageSky | haze, k);
        pair(ray, sunAt(.02f + U(rng) * .95f), imageSky | goldenSky | nightFlag, k);
        pair(ray, sunAt(.02f + U(rng) * .95f), imageSky | goldenSky | nightFlag | haze, k);
        pair(ray, sunAt(.02f + U(rng) * .1699f), imageSky | goldenSky, k);
        pair(ray, sunAt(.02f + U(rng) * .1699f), imageSky, k);
        pair(ray, sunAt(.02f + U(rng) * .95f), 0u, k);
        pair(ray, sunAt(.02f + U(rng) * .95f), haze, k);
    }
    auto q = p.run(pairs);
    int leaks[8] = {};
    for (size_t i = 0; i < pairs.size(); i += 2) leaks[(i / 2) % 8] += !same(q[i].live, q[i + 1].live);
    check(!leaks[0] && !leaks[1], "H hides B (identical hazy sky)");
    check(!leaks[2] && !leaks[3], "N hides B (identical night sky)");
    check(!leaks[4] && !leaks[5], "a low sun (L dawn and dusk presets) hides B");
    check(!leaks[6] && !leaks[7], "the procedural fallback sky ignores B");

    // 3. At the survey test sun, the blue sky is bluer than the normal sky
    //    from 8 degrees up, on every bearing.
    F4 testSun;
    { Vec3 s = unit(Vec3{-.697f, .585f, .421f}); testSun = {s.x, s.y, s.z, 0}; }
    std::vector<Case> profile;
    const float alts[] = {2, 8, 15, 30, 45, 60, 75, 89};
    for (float a : alts) for (int b = 0; b < 16; ++b)
        profile.push_back(make(dir(b * twoPi / 16, a * .017453293f), testSun, imageSky | goldenSky | blue, 0));
    auto pr = p.run(profile);
    bool bluer = true;
    for (size_t i = 0; i < profile.size(); ++i) {
        float alt = alts[i / 16];
        auto ratio = [](F4 c) { return c.z / std::max(1e-4f, c.x); };
        if (alt >= 8) bluer = bluer && ratio(pr[i].live) > ratio(pr[i].basis);
        if (i % 16 == 8)
            std::printf("alt %4.0f deg: normal %.3f %.3f %.3f  blue %.3f %.3f %.3f\n", alt, pr[i].basis.x, pr[i].basis.y,
                        pr[i].basis.z, pr[i].live.x, pr[i].live.y, pr[i].live.z);
    }
    check(bluer, "blue sky has a higher blue/red ratio above 8 degrees on every bearing");

    // 4. Production renderer.
    Gpu g{p.device, nil};
    auto td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB width:W height:H mipmapped:NO];
    td.storageMode = MTLStorageModeShared; td.usage = MTLTextureUsageRenderTarget;
    g.target = [g.device newTextureWithDescriptor:td];
    fatal(g.target != nil, "target");
    const std::string full = root + "/full", none = root + "/none";
    const Vec3 day{-.697f, .585f, .421f};
    Frame normal = shot(day, false), blueSky = shot(day, true);
    Image a = g.fresh(full, normal), b = g.fresh(full, blueSky);
    const int skyBottom = H / 3, waterTop = H - H / 4;
    double skyDelta = meanDiff(a, b, 0, skyBottom), waterDelta = meanDiff(a, b, waterTop, H);
    double tintA = mean(a, 0, 0, skyBottom) - mean(a, 2, 0, skyBottom), tintB = mean(b, 0, 0, skyBottom) - mean(b, 2, 0, skyBottom);
    std::printf("renderer: sky mean |delta| %.2f, water %.2f; sky blue-red %.1f -> %.1f\n", skyDelta, waterDelta, tintA, tintB);
    check(skyDelta > 3 && tintB > tintA, "B renders a bluer sky");
    check(waterDelta > .5, "B reaches the water reflection through the same sceneSky");
    {
        Frame h0 = normal, h1 = blueSky; h0.haze = h1.haze = true;
        check(g.fresh(full, h0) == g.fresh(full, h1), "renderer: H hides B");
        Frame n0 = normal, n1 = blueSky; n0.night = n1.night = true;
        check(g.fresh(full, n0) == g.fresh(full, n1), "renderer: N hides B");
        Frame l0 = shot({.94f, .135f, -.274f}, false), l1 = shot({.94f, .135f, -.274f}, true);
        check(g.fresh(full, l0) == g.fresh(full, l1), "renderer: low L dawn preset hides B");
        check(g.fresh(none, normal) == g.fresh(none, blueSky), "renderer: no sky resources, no effect");
    }
    // One renderer toggled off, on, off: the switch drops temporal history,
    // so neither state keeps a trace of the other.
    {
        Renderer r;
        fatal(r.init(g.device, MTLPixelFormatBGRA8Unorm_sRGB, full), "renderer initialisation");
        r.upload(water());
        r.resetTemporalHistory();
        Image off1 = g.frames(r, normal), on = g.frames(r, blueSky), off2 = g.frames(r, normal), on2 = g.frames(r, blueSky);
        std::printf("toggle: off/off %.4f on/on %.4f off/fresh %.4f on/fresh %.4f\n", meanDiff(off1, off2, 0, H),
                    meanDiff(on, on2, 0, H), meanDiff(off1, a, 0, H), meanDiff(on, b, 0, H));
        check(off2 == off1 && on2 == on, "B off-on-off returns the identical frames");
        check(on == b && off1 == a, "toggled frames equal fresh renders");
    }
    std::printf("%s\n", failures ? "blue-sky checks FAILED" : "blue-sky checks passed");
    return failures ? 1 : 0;
    }
}
