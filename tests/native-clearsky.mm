// Clear-day cirrus wisps (src/ClearSky.metal.h, docs/ClearSky.md) on the GPU
// with the real golden layer: matches the selected skyFit20 prototype away
// from the zenith, one zenith value from every azimuth, no longitude seam,
// continuous in roughness and altitude, exact passthrough at zero weight, and
// no ghost of the photographed sun. Built and run by tests/native-clearsky.sh.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "GoldenHourMetal.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

namespace {
struct F4 { float x, y, z, w; };
struct Case { F4 ray, sun, skyL, knobs; };
struct Result { F4 helper, prototype, info; };
int failures = 0;
void check(bool ok, const char* why) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", why);
    if (!ok) ++failures;
}
F4 dir(float azimuth, float altitude) {
    return {std::cos(altitude) * std::cos(azimuth), std::sin(altitude), std::cos(altitude) * std::sin(azimuth), 0};
}
float diff(const F4& a, const F4& b) { return std::max({std::fabs(a.x - b.x), std::fabs(a.y - b.y), std::fabs(a.z - b.z)}); }
// Clear daytime sky radiance before the wisps, shaped like sceneSky's skyL.
F4 skyAt(const F4& ray) {
    float h = std::exp(-std::max(0.f, ray.y) * 7.1f);
    return {.34f + 1.8f * h, .52f + 1.6f * h, 1.05f + 1.0f * h, 0};
}
struct Gpu {
    id<MTLDevice> device; id<MTLCommandQueue> queue; id<MTLComputePipelineState> pipe; id<MTLTexture> golden;
    std::vector<Result> run(const std::vector<Case>& cases) {
        id<MTLBuffer> in = [device newBufferWithBytes:cases.data() length:cases.size() * sizeof(Case) options:MTLResourceStorageModeShared];
        id<MTLBuffer> out = [device newBufferWithLength:cases.size() * sizeof(Result) options:MTLResourceStorageModeShared];
        id<MTLCommandBuffer> cb = [queue commandBuffer];
        id<MTLComputeCommandEncoder> e = [cb computeCommandEncoder];
        [e setComputePipelineState:pipe];
        [e setBuffer:in offset:0 atIndex:0];
        [e setBuffer:out offset:0 atIndex:1];
        [e setTexture:golden atIndex:0];
        [e dispatchThreads:MTLSizeMake(cases.size(), 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
        [e endEncoding];
        [cb commit];
        [cb waitUntilCompleted];
        auto* r = static_cast<const Result*>(out.contents);
        return {r, r + cases.size()};
    }
};
Case make(F4 ray, F4 sun, float rough, float clearDay) { return {ray, sun, skyAt(ray), {rough, clearDay, 0, 0}}; }
} // namespace

int main(int argc, char** argv) {
    @autoreleasepool {
        if (argc < 3) { std::fprintf(stderr, "usage: native-clearsky <assets> <probe.metallib>\n"); return 2; }
        Gpu g;
        g.device = MTLCreateSystemDefaultDevice();
        NSError* error = nil;
        id<MTLLibrary> lib = [g.device newLibraryWithURL:[NSURL fileURLWithPath:@(argv[2])] error:&error];
        if (!lib) { std::fprintf(stderr, "probe library: %s\n", error.description.UTF8String); return 1; }
        g.pipe = [g.device newComputePipelineStateWithFunction:[lib newFunctionWithName:@"probe"] error:&error];
        g.queue = [g.device newCommandQueue];
        g.golden = pearl::golden::load(g.device, argv[1]);
        if (!g.pipe || !g.golden) { std::fprintf(stderr, "pipeline or golden layer missing\n"); return 1; }
        { id<MTLCommandBuffer> cb = [g.queue commandBuffer]; id<MTLBlitCommandEncoder> b = [cb blitCommandEncoder];
          [b generateMipmapsForTexture:g.golden]; [b endEncoding]; [cb commit]; [cb waitUntilCompleted]; }
        const float halfPi = 1.5707963f;
        std::mt19937 rng(17);
        std::uniform_real_distribution<float> U(0.f, 1.f);
        auto sunAt = [](float azimuth, float y) { return dir(azimuth, std::asin(y)); };

        // 1. The prototype, case for case, below 81.9 degrees (the zenith ease starts there).
        std::vector<Case> cases;
        for (int i = 0; i < 40000; ++i) {
            float alt = std::asin(U(rng) * .985f);
            float rough = U(rng) < .5f ? 0.f : U(rng) * .5f;
            float clearDay = U(rng) < .3f ? 1.f : U(rng);
            cases.push_back(make(dir(U(rng) * 6.2831853f - 3.1415927f, alt), sunAt(U(rng) * 6.2831853f - 3.1415927f, .19f + U(rng) * .78f), rough, clearDay));
        }
        auto r = g.run(cases);
        float worst = 0; int active = 0, nonFinite = 0; double moved = 0;
        for (size_t i = 0; i < r.size(); ++i) {
            worst = std::max(worst, diff(r[i].helper, r[i].prototype));
            if (r[i].info.x > 0) { ++active; moved += diff(r[i].helper, cases[i].skyL); }
            if (!std::isfinite(r[i].helper.x + r[i].helper.y + r[i].helper.z)) ++nonFinite;
        }
        std::printf("     prototype match: %d active of %zu, max |helper-prototype| %.2e, mean wisp change %.3f\n",
                    active, r.size(), worst, moved / std::max(1, active));
        check(worst < 2e-3f, "matches skyFit20 below 81.9 degrees (max abs difference < 2e-3)");
        check(nonFinite == 0, "finite everywhere");
        check(active > 10000 && moved / active > .02, "wisps actually change the clear-day sky");

        // 2. Zenith: one value from every azimuth (prototype pinches the top row).
        F4 sun = sunAt(.7f, .62f);
        cases.clear();
        for (int k = 0; k < 360; ++k) cases.push_back(make(dir(k * .017453293f, halfPi - .0005f), sun, 0, 1));
        cases.push_back(make({0, 1, 0, 0}, sun, 0, 1));
        r = g.run(cases);
        float spread = 0, protoSpread = 0;
        for (size_t i = 0; i < r.size(); ++i) {
            spread = std::max(spread, diff(r[i].helper, r.back().helper));
            protoSpread = std::max(protoSpread, diff(r[i].prototype, r.back().prototype));
        }
        std::printf("     zenith spread over azimuth: helper %.2e, prototype %.2e\n", spread, protoSpread);
        check(spread < 1e-4f && std::isfinite(r.back().helper.x), "zenith has one finite value from every azimuth");

        // 3. Meridians into the zenith: no step larger than the wisps' own texture steps.
        cases.clear();
        const int steps = 600;
        for (int m = 0; m < 16; ++m)
            for (int s = 0; s <= steps; ++s) cases.push_back(make(dir(m * .3927f, .9f + (halfPi - .9f) * s / steps), sun, 0, 1));
        r = g.run(cases);
        // Sharp wisps step by up to ~0.2 per sample at mirror roughness; that is
        // texture, not a seam. The eased band must stay well inside it.
        float stepMax = 0, stepPole = 0;
        for (int m = 0; m < 16; ++m)
            for (int s = 1; s <= steps; ++s) {
                float d = diff(r[m * (steps + 1) + s].helper, r[m * (steps + 1) + s - 1].helper);
                if (.9f + (halfPi - .9f) * s / steps > 1.43f) stepPole = std::max(stepPole, d);
                else stepMax = std::max(stepMax, d);
            }
        std::printf("     meridian steps (0.064 deg): below 82 deg %.4f, above 82 deg %.4f\n", stepMax, stepPole);
        check(stepPole < .5f * stepMax, "zenith ease is smooth (steps under half of ordinary wisp steps)");

        // 4. Longitude seam: lon integer where (azimuth - sun azimuth)/2pi = 1 - offset.
        sun = sunAt(0.f, .55f);
        const float seam = (1.f - .56047023f) * 6.2831853f;
        cases.clear();
        for (float alt : {.1f, .3f, .6f, 1.f})
            for (float d : {-2e-4f, 2e-4f, 1.f - 2e-4f, 1.f + 2e-4f}) cases.push_back(make(dir(seam + d, alt), sun, 0, 1));
        r = g.run(cases);
        float acrossSeam = 0, control = 0;
        for (int a = 0; a < 4; ++a) {
            acrossSeam = std::max(acrossSeam, diff(r[a * 4].helper, r[a * 4 + 1].helper));
            control = std::max(control, diff(r[a * 4 + 2].helper, r[a * 4 + 3].helper));
        }
        std::printf("     seam step %.2e, same step 1 rad away %.2e\n", acrossSeam, control);
        check(acrossSeam < .01f, "no longitude seam");

        // 5. Roughness and altitude sweeps: continuous, exact passthrough at zero weight.
        cases.clear();
        sun = sunAt(-1.2f, .5f);
        for (int s = 0; s <= 500; ++s) cases.push_back(make(dir(-.9f, .5f), sun, s * .001f, 1));
        for (int s = 0; s <= 500; ++s) cases.push_back(make(dir(-.9f, s * .0006f), sun, 0, 1));
        r = g.run(cases);
        // No new steps over the prototype, and none at the weight cut-offs
        // (measured on the wisp change itself, without the base sky gradient).
        auto change = [&](int k) { const F4& h = r[k].helper; const F4& b = cases[k].skyL; return F4{h.x - b.x, h.y - b.y, h.z - b.z, 0}; };
        float roughStep = 0, altStep = 0, protoStep = 0, edgeStep = 0; bool exact = true;
        for (int s = 1; s <= 500; ++s) {
            roughStep = std::max(roughStep, diff(r[s].helper, r[s - 1].helper));
            altStep = std::max(altStep, diff(r[501 + s].helper, r[501 + s - 1].helper));
            protoStep = std::max({protoStep, diff(r[s].prototype, r[s - 1].prototype), diff(r[501 + s].prototype, r[501 + s - 1].prototype)});
            if (s * .001f > .37f && s * .001f < .39f) edgeStep = std::max(edgeStep, diff(change(s), change(s - 1)));
            if (cases[501 + s].ray.y > .02f && cases[501 + s].ray.y < .032f) edgeStep = std::max(edgeStep, diff(change(501 + s), change(501 + s - 1)));
        }
        for (int s = 0; s <= 500; ++s) {
            const Case& c = cases[s];
            if (r[s].info.x == 0 && diff(r[s].helper, c.skyL) != 0) exact = false;
            if (c.knobs.x >= .38f && r[s].info.x != 0) exact = false;
            if (std::asin(cases[501 + s].ray.y) <= .026f && (r[501 + s].info.x != 0 || diff(r[501 + s].helper, cases[501 + s].skyL) != 0)) exact = false;
        }
        std::printf("     roughness step (0.001) max %.4f, altitude step (0.03 deg) max %.4f, prototype %.4f, at cut-offs %.2e\n",
                    roughStep, altStep, protoStep, edgeStep);
        check(std::max(roughStep, altStep) <= protoStep + 2e-3f && edgeStep < 1e-3f, "continuous in roughness and altitude, no step at the cut-offs");
        check(exact, "zero weight (rough >= .38, alt <= .026) returns the sky untouched");
        cases.clear();
        for (int i = 0; i < 64; ++i) cases.push_back(make(dir(i * .1f, .4f), sunAt(.3f, .17f + U(rng) * .0199f), 0, 0));
        r = g.run(cases);
        exact = true;
        for (size_t i = 0; i < r.size(); ++i) if (r[i].info.x != 0 || diff(r[i].helper, cases[i].skyL) != 0) exact = false;
        check(exact, "clearDay 0 (dusk, dust) returns the sky untouched");

        // 6. Ghost sun: the photographed sun maps to azimuth sun+0.906, altitude 7.49 degrees.
        // Its layer must not stand out from the ring around it more than ordinary wisps do.
        auto contrast = [&](float azimuth, float altitude, float rough, F4 s) {
            std::vector<Case> c{make(dir(azimuth, altitude), s, rough, 1)};
            for (int k = 0; k < 16; ++k) {
                float t = k * .3927f, rad = .052f;
                c.push_back(make(dir(azimuth + rad * std::cos(t) / std::cos(altitude), altitude + rad * std::sin(t)), s, rough, 1));
            }
            auto q = g.run(c);
            float ring = 0;
            for (int k = 1; k <= 16; ++k) ring += q[k].info.y;
            return q[0].info.y - ring / 16;
        };
        const float ghostAlt = std::asin(.13042696f);
        for (float rough : {0.f, .3f}) {
            sun = sunAt(-2.f, .6f);
            float ghost = contrast(-2.f + .906f, ghostAlt, rough, sun);
            std::vector<float> ordinary;
            for (int i = 0; i < 200; ++i) ordinary.push_back(std::fabs(contrast(U(rng) * 6.2831853f, .06f + U(rng) * .25f, rough, sun)));
            std::sort(ordinary.begin(), ordinary.end());
            std::printf("     rough %.1f: ghost layer contrast %+.3f, ordinary median %.3f, p90 %.3f\n", rough, ghost, ordinary[100], ordinary[180]);
            check(std::fabs(ghost) <= ordinary[180], rough == 0 ? "no ghost sun disc (mirror)" : "no ghost sun disc (rough .3)");
        }
        std::printf("%s\n", failures ? "native-clearsky FAILED" : "native-clearsky passed");
        return failures ? 1 : 0;
    }
}
