// Clear-day material response tone17e (src/DayMaterials.metal.h,
// docs/DayMaterials.md) on the GPU: matches the selected prototype across
// materials, sun heights, dust and shadow; bit-exact passthrough at dust 1,
// below sun.y .04 and on every other material; the documented share in real
// haze and under each sun preset; bounded gains; continuous in sun height; and
// the canopy keeps a plausible lit-to-shade separation. Built and run by
// tests/native-daymaterials.sh.
#include "CameraTrack.hpp"
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

namespace {
struct F4 { float x, y, z, w; };
struct U4 { unsigned x, y, z, w; };
struct Case { F4 albedo, direct, indirect, k0, k1; U4 mat; };
struct Result { F4 albedo, direct, indirect, pAlbedo, pDirect, pIndirect; };
// Shared G-buffer ids (src/Pearl.metal enum Material).
enum : unsigned { Stucco, Asphalt, Pavers, Concrete, Stone, Sand, Grass, Wood, Tile, Metal,
    Glass, Water, Leaves, Bark, Paint, RoadMark, Tyre, Chrome, Lamp, Interior, Sign, Cloth, Facade, Count };
int failures = 0;
void check(bool ok, const char* why) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", why);
    if (!ok) ++failures;
}
float smooth(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
float lowSunAt(float sunY) { return 1.f - smooth(.04f, .33f, sunY); }
bool same(const F4& a, const F4& b) { return std::memcmp(&a, &b, 12) == 0; }
float rel(const F4& a, const F4& b) {
    float e = 0;
    for (int i = 0; i < 3; ++i) { float x = (&a.x)[i], y = (&b.x)[i]; e = std::max(e, std::fabs(x - y) / std::max(1.f, std::fabs(y))); }
    return e;
}
bool finite(const F4& a) { return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z); }
float luma(const F4& a) { return .2126f * a.x + .7152f * a.y + .0722f * a.z; }
F4 diffuse(const F4& a, const F4& d, const F4& k) { return {a.x * (k.x + d.x), a.y * (k.y + d.y), a.z * (k.z + d.z), 0}; }

struct Gpu {
    id<MTLDevice> device; id<MTLCommandQueue> queue; id<MTLComputePipelineState> pipe;
    std::vector<Result> run(const std::vector<Case>& cases) {
        id<MTLBuffer> in = [device newBufferWithBytes:cases.data() length:cases.size() * sizeof(Case) options:MTLResourceStorageModeShared];
        id<MTLBuffer> out = [device newBufferWithLength:cases.size() * sizeof(Result) options:MTLResourceStorageModeShared];
        id<MTLCommandBuffer> cb = [queue commandBuffer];
        id<MTLComputeCommandEncoder> e = [cb computeCommandEncoder];
        [e setComputePipelineState:pipe];
        [e setBuffer:in offset:0 atIndex:0];
        [e setBuffer:out offset:0 atIndex:1];
        [e dispatchThreads:MTLSizeMake(cases.size(), 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
        [e endEncoding];
        [cb commit];
        [cb waitUntilCompleted];
        auto* r = static_cast<const Result*>(out.contents);
        return {r, r + cases.size()};
    }
};
Case make(unsigned m, F4 albedo, F4 direct, F4 indirect, float upY, float shadow, float nl, float sunY, float dust, float lowSun) {
    return {albedo, direct, indirect, {upY, shadow, nl, sunY}, {dust, lowSun, 0, 0}, {m, 0, 0, 0}};
}
} // namespace

int main(int argc, char** argv) {
    @autoreleasepool {
        if (argc < 2) { std::fprintf(stderr, "usage: native-daymaterials <probe.metallib>\n"); return 2; }
        Gpu g;
        g.device = MTLCreateSystemDefaultDevice();
        NSError* error = nil;
        id<MTLLibrary> lib = [g.device newLibraryWithURL:[NSURL fileURLWithPath:@(argv[1])] error:&error];
        if (!lib) { NSLog(@"%@", error); return 1; }
        g.pipe = [g.device newComputePipelineStateWithFunction:[lib newFunctionWithName:@"probe"] error:&error];
        if (!g.pipe) { NSLog(@"%@", error); return 1; }
        g.queue = [g.device newCommandQueue];

        // 1. Prototype agreement over a random sweep of every input.
        std::mt19937 rng(17);
        auto u = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); };
        std::vector<Case> sweep;
        for (int i = 0; i < 60000; ++i) {
            unsigned m = i % Count;
            if (i % 3 == 0) m = std::array<unsigned, 6>{Leaves, Asphalt, Stucco, Stone, Concrete, Pavers}[i / 3 % 6];
            float sunY = u(-.1f, 1.f), dust = i % 4 == 0 ? 0.f : i % 4 == 1 ? 1.f : u(0, 1);
            sweep.push_back(make(m, {u(0, 1), u(0, 1), u(0, 1), 0}, {u(0, 3), u(0, 3), u(0, 3), 0}, {u(0, 1.5f), u(0, 1.5f), u(0, 1.5f), 0},
                                 u(-1, 1), u(0, 1), u(-1, 1), sunY, dust, lowSunAt(sunY)));
        }
        auto r = g.run(sweep);
        float worst = 0; bool fin = true;
        for (auto& x : r) {
            worst = std::max({worst, rel(x.albedo, x.pAlbedo), rel(x.direct, x.pDirect), rel(x.indirect, x.pIndirect)});
            fin = fin && finite(x.albedo) && finite(x.direct) && finite(x.indirect);
        }
        std::printf("     prototype max relative difference %.3g over %zu cases\n", worst, r.size());
        check(worst < 2e-6f, "helper matches tone17e prototype (rounding only)");
        check(fin, "all outputs finite");

        // 2. Exact passthrough: dust 1, sun.y <= .04, untouched materials, steep asphalt.
        size_t moved = 0, n = 0;
        auto untouched = [&](const Case& c, const Result& x) { ++n; moved += !(same(x.albedo, c.albedo) && same(x.direct, c.direct) && same(x.indirect, c.indirect)); };
        for (size_t i = 0; i < sweep.size(); ++i) {
            const Case& c = sweep[i];
            unsigned m = c.mat.x;
            bool target = m == Leaves || m == Stucco || m == Stone || m == Concrete || m == Pavers || (m == Asphalt && c.k0.x > .6f);
            if (c.k1.x == 1.f || !target) untouched(c, r[i]);
        }
        std::vector<Case> low;
        for (int i = 0; i < 4000; ++i) {
            float sunY = u(-.2f, .04f);
            unsigned m = std::array<unsigned, 6>{Leaves, Asphalt, Stucco, Stone, Concrete, Pavers}[i % 6];
            low.push_back(make(m, {u(0, 1), u(0, 1), u(0, 1), 0}, {u(0, 3), u(0, 3), u(0, 3), 0}, {u(0, 1.5f), u(0, 1.5f), u(0, 1.5f), 0},
                               1.f, u(0, 1), u(-1, 1), sunY, u(0, 1), 1.f));
        }
        auto rl = g.run(low);
        for (size_t i = 0; i < low.size(); ++i) untouched(low[i], rl[i]);
        std::printf("     passthrough cases %zu, changed %zu\n", n, moved);
        check(n > 40000 && moved == 0, "bit-exact passthrough for dust 1, lowSun 1, other materials and walls of asphalt");

        // 3. The four sun presets, clear and in haze, with the shader's own dust.
        // Neither look reaches the passthrough above. Hold the share it does get
        // to the table in docs/DayMaterials.md: a new gate, preset or dust level
        // changes approved pictures and has to be a decision.
        struct Look { float midday, clear, hazeMidday, hazeClear; };
        const Look documented[pearl::film::sunPresets] = {
            {.150f, 1.f, .047f, .310f}, {0, .259f, 0, .144f}, {0, .148f, 0, .088f}, {.242f, 1.f, .075f, .310f}};
        id<MTLBuffer> suns = [g.device newBufferWithLength:sizeof(F4) * 2 * pearl::film::sunPresets options:MTLResourceStorageModeShared];
        id<MTLBuffer> looks = [g.device newBufferWithLength:suns.length options:MTLResourceStorageModeShared];
        for (int i = 0; i < 2 * pearl::film::sunPresets; ++i) {
            auto s = pearl::unit(pearl::film::sunPreset(i / 2));
            static_cast<F4*>(suns.contents)[i] = {s.x, s.y, s.z, float(i % 2)};
        }
        id<MTLComputePipelineState> look = [g.device newComputePipelineStateWithFunction:[lib newFunctionWithName:@"looks"] error:&error];
        if (!look) { NSLog(@"%@", error); return 1; }
        id<MTLCommandBuffer> lookCommand = [g.queue commandBuffer];
        id<MTLComputeCommandEncoder> lookEncoder = [lookCommand computeCommandEncoder];
        [lookEncoder setComputePipelineState:look];
        [lookEncoder setBuffer:suns offset:0 atIndex:0];
        [lookEncoder setBuffer:looks offset:0 atIndex:1];
        [lookEncoder dispatchThreads:MTLSizeMake(2 * pearl::film::sunPresets, 1, 1) threadsPerThreadgroup:MTLSizeMake(1, 1, 1)];
        [lookEncoder endEncoding];
        [lookCommand commit];
        [lookCommand waitUntilCompleted];
        bool held = lookCommand.status == MTLCommandBufferStatusCompleted;
        for (int i = 0; i < pearl::film::sunPresets; ++i) {
            const F4 *w = static_cast<const F4*>(looks.contents) + 2 * i;
            const Look& d = documented[i];
            std::printf("     preset %d midday %.4f clear %.4f; haze (dust %.3f) %.4f %.4f; golden %.2f\n",
                        i, w[0].x, w[0].y, w[1].z, w[1].x, w[1].y, w[0].w);
            auto close = [](float a, float b) { return std::fabs(a - b) < .001f; };
            held = held && w[0].z == 0 && w[1].z > 0 && w[1].z < .6901f && close(w[0].x, d.midday) && close(w[0].y, d.clear)
                   && close(w[1].x, d.hazeMidday) && close(w[1].y, d.hazeClear) && (w[0].w == 1.f) == (i == 1 || i == 2);
        }
        check(held, "haze and low-sun presets get the documented share of the response");

        // 4. Normal range at a clear midday (sun.y .9, no dust) on unit inputs.
        const F4 one{1, 1, 1, 0}, zero{0, 0, 0, 0};
        std::vector<Case> unit;
        for (unsigned m : {Leaves, Asphalt, Stucco, Pavers}) {
            unit.push_back(make(m, one, one, one, 1, 1, 1, .9f, 0, 0));   // lit, full wrap
            unit.push_back(make(m, one, one, one, 1, 0, 0, .9f, 0, 0));   // shaded
            unit.push_back(make(m, one, zero, zero, 1, 0, 0, .9f, 0, 0)); // black light
        }
        auto ru = g.run(unit);
        auto near = [](const F4& a, float x, float y, float z) { return std::fabs(a.x - x) < 1e-5f && std::fabs(a.y - y) < 1e-5f && std::fabs(a.z - z) < 1e-5f; };
        float leafDirect = (1 + 1.06f) * 1.21f;
        check(near(ru[0].albedo, 1.23f, 1.12f, 1.38f) && near(ru[0].direct, leafDirect + .968f, leafDirect + .998f, leafDirect + .405f)
              && near(ru[0].indirect, .93f + .044f, .93f + .041f, .93f + .056f), "leaf midday gains (albedo, direct + wrap, indirect + floor)");
        check(near(ru[1].direct, leafDirect, leafDirect, leafDirect), "no leaf wrap in shadow");
        check(near(ru[2].direct, 0, 0, 0) && near(ru[2].indirect, .044f, .041f, .056f), "unlit leaf gets only the small cool floor");
        check(near(ru[3].albedo, 1.154f, 1.201f, 1.164f) && near(ru[3].direct, 1.279f, 1.279f, 1.279f) && near(ru[3].indirect, .965f, .965f, .965f), "sunlit asphalt gains");
        check(near(ru[6].direct, 1.14f, 1.14f, 1.14f) && near(ru[6].indirect, .753f, .753f, .753f) && near(ru[6].albedo, 1, 1, 1), "plaster and stone gains");
        check(near(ru[9].albedo, 1, 1, 1) && near(ru[9].direct, 1, 1, 1), "grey pavers unchanged by desaturation");
        bool bounded = true;
        for (size_t i = 0; i < sweep.size(); ++i) {
            const auto& c = sweep[i]; const auto& x = r[i];
            for (int k = 0; k < 3; ++k) {
                float a = (&x.albedo.x)[k] / std::max(1e-6f, (&c.albedo.x)[k]);
                float ia = (&x.indirect.x)[k], ic = (&c.indirect.x)[k];
                float dd = (&x.direct.x)[k] - (&c.direct.x)[k] * 1.f;
                bounded = bounded && (&x.albedo.x)[k] >= 0 && (&x.albedo.x)[k] <= 1.38f * 1.0001f
                          && (&x.direct.x)[k] >= (&c.direct.x)[k] && (&x.direct.x)[k] <= (&c.direct.x)[k] * 2.4927f + 1.f
                          && ia >= ic * .752f && ia <= ic + .057f && dd >= 0;
                (void)a;
            }
        }
        check(bounded, "albedo in [0,1.38], direct never darkened (at most x2.49 + 1), indirect in [x0.75, +0.057]");

        // 5. Continuity in sun height: no step anywhere from horizon to zenith.
        std::vector<Case> ramp;
        for (unsigned m : {Leaves, Asphalt, Stucco, Pavers})
            for (int i = 0; i <= 2000; ++i) {
                float sunY = -.05f + 1.05f * i / 2000.f;
                ramp.push_back(make(m, {.3f, .5f, .2f, 0}, {2, 1.8f, 1.4f, 0}, {.6f, .65f, .7f, 0}, 1, .8f, .6f, sunY, 0, lowSunAt(sunY)));
            }
        auto rr = g.run(ramp);
        float jump = 0;
        for (size_t i = 1; i < rr.size(); ++i) if (i % 2001)
            jump = std::max({jump, rel(rr[i].albedo, rr[i - 1].albedo), rel(rr[i].direct, rr[i - 1].direct), rel(rr[i].indirect, rr[i - 1].indirect)});
        std::printf("     largest step per 0.000525 of sun.y: %.4f\n", jump);
        check(jump < .004f, "continuous in sun height");

        // 6. Canopy against its own shade and against dark ground at a midday
        // sun (sun.y .9): shader-shaped solar and a half-open canopy sky.
        const F4 leafAlb{.22f, .34f, .12f, 0}, solar{1.64f * 1.86f, 1.416f * 1.86f, 1.04f * 1.86f, 0};
        F4 lit{solar.x * .7f, solar.y * .7f, solar.z * .7f, 0}, shade{lit.x * .024f, lit.y * .024f, lit.z * .024f, 0};
        const F4 sky{.45f, .5f, .42f, 0}, deep{.12f, .13f, .11f, 0};
        std::vector<Case> canopy = {
            make(Leaves, leafAlb, lit, sky, 1, 1, .7f, .9f, 0, 0), make(Leaves, leafAlb, shade, sky, 1, 0, .7f, .9f, 0, 0),
            make(Leaves, leafAlb, shade, deep, 1, 0, -.3f, .9f, 0, 0),
            make(Bark, {.18f, .14f, .1f, 0}, shade, deep, 1, 0, .7f, .9f, 0, 0), make(Grass, {.06f, .08f, .04f, 0}, shade, deep, 1, 0, .7f, .9f, 0, 0)};
        auto rc = g.run(canopy);
        float litB = luma(diffuse(canopy[0].albedo, canopy[0].direct, canopy[0].indirect)), litA = luma(diffuse(rc[0].albedo, rc[0].direct, rc[0].indirect));
        float shB = luma(diffuse(canopy[1].albedo, canopy[1].direct, canopy[1].indirect)), shA = luma(diffuse(rc[1].albedo, rc[1].direct, rc[1].indirect));
        float dpB = luma(diffuse(canopy[2].albedo, canopy[2].direct, canopy[2].indirect)), dpA = luma(diffuse(rc[2].albedo, rc[2].direct, rc[2].indirect));
        std::printf("     leaf diffuse luma lit %.3f->%.3f, shade %.3f->%.3f, deep %.3f->%.3f; lit/shade %.2f->%.2f\n",
                    litB, litA, shB, shA, dpB, dpA, litB / shB, litA / shA);
        check(litA / shA > litB / shB && litA / shA > 4.f, "sunlit canopy separates further from canopy shade");
        check(shA < 2.f * shB && dpA < 2.f * dpB && dpA < shA && litA > 10.f * dpA,
              "canopy shade and deep interior stay dark (under x2, deep below shade, lit over 10x deep)");
        check(dpA > dpB, "deep interior keeps a small lift above black");
        check(same(rc[3].albedo, canopy[3].albedo) && same(rc[3].direct, canopy[3].direct) && same(rc[3].indirect, canopy[3].indirect)
              && same(rc[4].albedo, canopy[4].albedo) && same(rc[4].direct, canopy[4].direct) && same(rc[4].indirect, canopy[4].indirect),
              "dark bark and shaded turf untouched");
        std::printf("%s\n", failures ? "daymaterials: FAIL" : "daymaterials: ok");
        return failures ? 1 : 0;
    }
}
