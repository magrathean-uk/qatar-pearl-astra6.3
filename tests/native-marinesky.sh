#!/bin/bash
# Clear-day marine sky tone rolloff (docs/MarineSky.md). Lane: native-test (Mac).
# Compiles the full shader library, then three probe libraries built from the
# real src/Pearl.metal: as shipped, with the src/MarineSky.metal.h call removed
# (baseline) and with the lead's verbatim blueRim20g trial in its place
# (test/data/marinesky/blueRim20g.inc). One compute kernel calls the real
# sceneSky on the real sky and golden layers. No app launch.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-marinesky-test.XXXXXX")
printf 'Marine sky fixture output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"

calls=$(grep -c '^[^#]*pearlMarineSky' "$root/src/Pearl.metal" || true)
if [ "$calls" != 2 ]; then echo "FAIL expected 2 pearlMarineSky call lines in sceneSky, found $calls"; exit 1; fi
cat > "$out/kernel.inc" <<'EOF'
struct MarineCase { float4 ray; float4 sun; float rough; uint flags; float pad0, pad1; };
kernel void marineScene(device const MarineCase* cases [[buffer(0)]], device float4* result [[buffer(1)]],
                        texture2d<float> sky [[texture(0)]], texture2d<float> golden [[texture(1)]],
                        uint i [[thread_position_in_grid]]) {
    MarineCase c = cases[i];
    result[i] = float4(sceneSky(sky, golden, c.ray.xyz, c.sun.xyz, c.flags, c.rough), 0);
}
// The helper alone on a smooth sky. geo: alt, cosS, sun.y, weight.
struct MarineHelperCase { float4 skyL; float4 geo; };
kernel void marineHelper(device const MarineHelperCase* cases [[buffer(0)]], device float4* result [[buffer(1)]],
                         uint i [[thread_position_in_grid]]) {
    MarineHelperCase c = cases[i];
    result[i] = float4(pearlMarineSky(c.skyL.xyz, c.geo.x, c.geo.y, c.geo.z, c.geo.w), 0);
}
EOF
# Shipped, baseline (call removed), trial (verbatim fixture in place of the call).
cp "$root/src/Pearl.metal" "$out/ship.metal"
grep -v '^[^#]*pearlMarineSky' "$root/src/Pearl.metal" > "$out/base.metal"
awk -v inc="$root/test/data/marinesky/blueRim20g.inc" '
  /^[^#]*pearlMarineSky/ { if (!done) { while ((getline l < inc) > 0) print l; done = 1 } next }
  { print }' "$root/src/Pearl.metal" > "$out/trial.metal"
for v in ship base trial; do
  cat "$out/kernel.inc" >> "$out/$v.metal"
  xcrun -sdk macosx metal -I"$root/src" -c "$out/$v.metal" -o "$out/$v.air"
  xcrun -sdk macosx metallib "$out/$v.air" -o "$out/$v.metallib"
done

cat > "$out/probe.mm" <<'EOF'
// Marine sky probe: equivalence to the trial, exact passthrough, continuity.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "GoldenHourMetal.hpp"
#include "Sky.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <random>
#include <vector>

namespace {
struct F4 { float x, y, z, w; };
struct Case { F4 ray, sun; float rough; uint32_t flags; float pad0 = 0, pad1 = 0; };
constexpr uint32_t imageFlag = 1u, goldenFlag = 1u << 8, hazeFlag = 1u << 9, nightFlag = 1u << 10;
constexpr uint32_t clearFlags = imageFlag | goldenFlag;
int failures = 0;
void check(bool ok, const char* why) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", why);
    if (!ok) ++failures;
}
F4 dir(float azimuth, float altitude) {
    return {std::cos(altitude) * std::cos(azimuth), std::sin(altitude), std::cos(altitude) * std::sin(azimuth), 0};
}
F4 sunAt(float azimuth, float y) { return dir(azimuth, std::asin(y)); }
float diff(const F4& a, const F4& b) { return std::max({std::fabs(a.x - b.x), std::fabs(a.y - b.y), std::fabs(a.z - b.z)}); }
float rel(const F4& a, const F4& b) { return diff(a, b) / std::max(1.f, std::max({std::fabs(a.x), std::fabs(a.y), std::fabs(a.z)})); }
bool same(const F4& a, const F4& b) { return std::memcmp(&a, &b, 12) == 0; }
bool finite(const F4& a) { return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z); }
F4 sub(const F4& a, const F4& b) { return {a.x - b.x, a.y - b.y, a.z - b.z, 0}; }

struct Gpu {
    id<MTLDevice> device; id<MTLCommandQueue> queue; id<MTLTexture> sky, golden;
    id<MTLComputePipelineState> ship, base, trial, helper;
    id<MTLComputePipelineState> pipe(const char* path, NSString* name = @"marineScene") {
        NSError* error = nil;
        id<MTLLibrary> lib = [device newLibraryWithURL:[NSURL fileURLWithPath:@(path)] error:&error];
        if (!lib) { std::fprintf(stderr, "%s: %s\n", path, error.description.UTF8String); return nil; }
        return [device newComputePipelineStateWithFunction:[lib newFunctionWithName:name] error:&error];
    }
    template <class C> std::vector<F4> run(id<MTLComputePipelineState> p, const std::vector<C>& cases) {
        id<MTLBuffer> in = [device newBufferWithBytes:cases.data() length:cases.size() * sizeof(C) options:MTLResourceStorageModeShared];
        id<MTLBuffer> out = [device newBufferWithLength:cases.size() * sizeof(F4) options:MTLResourceStorageModeShared];
        id<MTLCommandBuffer> cb = [queue commandBuffer];
        id<MTLComputeCommandEncoder> e = [cb computeCommandEncoder];
        [e setComputePipelineState:p];
        [e setBuffer:in offset:0 atIndex:0];
        [e setBuffer:out offset:0 atIndex:1];
        [e setTexture:sky atIndex:0];
        [e setTexture:golden atIndex:1];
        [e dispatchThreads:MTLSizeMake(cases.size(), 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
        [e endEncoding];
        [cb commit];
        [cb waitUntilCompleted];
        auto* r = static_cast<const F4*>(out.contents);
        return {r, r + cases.size()};
    }
};
} // namespace

int main(int argc, char** argv) {
    @autoreleasepool {
        if (argc < 3) { std::fprintf(stderr, "usage: probe <assets> <outdir>\n"); return 2; }
        Gpu g;
        g.device = MTLCreateSystemDefaultDevice();
        g.queue = [g.device newCommandQueue];
        std::string dirOut = argv[2];
        g.ship = g.pipe((dirOut + "/ship.metallib").c_str());
        g.base = g.pipe((dirOut + "/base.metallib").c_str());
        g.trial = g.pipe((dirOut + "/trial.metallib").c_str());
        g.helper = g.pipe((dirOut + "/ship.metallib").c_str(), @"marineHelper");
        pearl::SkyTextures sky;
        if (!pearl::loadSky(g.device, argv[1], sky)) { std::fprintf(stderr, "sky layer missing\n"); return 1; }
        g.sky = sky.specular;
        g.golden = pearl::golden::load(g.device, argv[1]);
        if (!g.ship || !g.base || !g.trial || !g.helper || !g.golden) { std::fprintf(stderr, "pipeline or golden layer missing\n"); return 1; }
        { id<MTLCommandBuffer> cb = [g.queue commandBuffer]; id<MTLBlitCommandEncoder> b = [cb blitCommandEncoder];
          [b generateMipmapsForTexture:g.golden]; [b endEncoding]; [cb commit]; [cb waitUntilCompleted]; }
        std::mt19937 rng(20);
        std::uniform_real_distribution<float> U(0.f, 1.f);
        auto randomDir = [&] { float y = U(rng) * 2.f - 1.f; return dir(U(rng) * 6.2831853f, std::asin(y)); };

        // 1. The shipped helper is the lead's trial, case for case, over every path.
        std::vector<Case> cases;
        for (int i = 0; i < 60000; ++i) {
            float pick = U(rng);
            uint32_t flags = pick < .6f ? clearFlags : pick < .7f ? imageFlag : pick < .8f ? (clearFlags | hazeFlag)
                           : pick < .9f ? (clearFlags | nightFlag) : 0u;
            float rough = U(rng) < .4f ? 0.f : U(rng) < .3f ? .6f : U(rng);
            cases.push_back({randomDir(), sunAt(U(rng) * 6.2831853f, U(rng) * 1.2f - .2f), rough, flags});
        }
        auto ship = g.run(g.ship, cases), base = g.run(g.base, cases), trial = g.run(g.trial, cases);
        float worst = 0; int bitEqual = 0, nonFinite = 0;
        for (size_t i = 0; i < cases.size(); ++i) {
            worst = std::max(worst, rel(ship[i], trial[i]));
            bitEqual += same(ship[i], trial[i]);
            if (!finite(ship[i])) ++nonFinite;
        }
        std::printf("     trial match: %d of %zu bit-identical, max relative difference %.2e\n", bitEqual, cases.size(), worst);
        check(worst < 1e-5f, "matches blueRim20g trial on every path (relative difference < 1e-5)");
        check(nonFinite == 0, "finite everywhere");

        // 2. Passthrough: night, marine haze, no image sky, low sun, roughness from .89.
        struct Group { const char* name; std::function<bool(const Case&)> in; int n = 0, exact = 0; };
        std::vector<Group> groups = {
            {"night", [](const Case& c) { return (c.flags & nightFlag) != 0; }},
            {"marine haze", [](const Case& c) { return (c.flags & (nightFlag | hazeFlag)) == hazeFlag && (c.flags & imageFlag); }},
            {"procedural sky (no image)", [](const Case& c) { return !(c.flags & imageFlag); }},
            {"sun.y <= .19 (dusk, golden hour, night sun)", [](const Case& c) { return c.flags == clearFlags && c.sun.y <= .19f; }},
            {"roughness >= .89", [](const Case& c) { return c.flags == clearFlags && c.rough >= .89f; }},
        };
        int active = 0; double moved = 0, movedHaze = 0; int hazeTaps = 0;
        for (size_t i = 0; i < cases.size(); ++i) {
            for (auto& gr : groups) if (gr.in(cases[i])) { ++gr.n; gr.exact += same(ship[i], base[i]); }
            const Case& c = cases[i];
            if ((c.flags == clearFlags || c.flags == imageFlag) && c.sun.y > .36f && c.rough == 0) { ++active; moved += diff(ship[i], base[i]); }
            if ((c.flags == clearFlags || c.flags == imageFlag) && c.sun.y > .36f && c.rough == .6f) { ++hazeTaps; movedHaze += diff(ship[i], base[i]); }
        }
        for (auto& gr : groups) {
            std::printf("     %s: %d of %d bit-identical\n", gr.name, gr.exact, gr.n);
            char why[160]; std::snprintf(why, sizeof why, "%s sky untouched", gr.name);
            check(gr.n > 500 && gr.exact == gr.n, why);
        }
        std::printf("     clear day (sun.y > .36): mean max-channel change %.3f at mirror roughness, %.3f at the .6 haze taps\n",
                    moved / std::max(1, active), movedHaze / std::max(1, hazeTaps));
        check(active > 2000 && moved / active > .05, "clear day sky actually changes");

        // 3. Continuity. A continuous function halves its largest sample step when
        // the sampling is twice as fine; a seam keeps it. First the helper alone on
        // a smooth sky, over each input: it must halve.
        struct HCase { F4 skyL, geo; };
        auto smoothSky = [](float alt) { float h = std::exp(-alt * 11.8f); return F4{.27f + 1.91f * h, .47f + 1.7f * h, .835f + 1.9f * h, 0}; };
        auto helperSweep = [&](const char* name, std::function<HCase(float)> at) {
            float steps[2];
            for (int k = 0; k < 2; ++k) {
                int m = 8000 << k;
                std::vector<HCase> c;
                for (int s = 0; s <= m; ++s) c.push_back(at(float(s) / m));
                auto a = g.run(g.helper, c);
                float st = 0;
                for (int s = 1; s <= m; ++s) st = std::max(st, diff(a[s], a[s - 1]));
                steps[k] = st;
            }
            float ratio = steps[1] / std::max(1e-12f, steps[0]);
            std::printf("     %-38s step %.2e -> %.2e (ratio %.2f)\n", name, steps[0], steps[1], ratio);
            check(ratio < .62f, name);
        };
        helperSweep("helper continuous in altitude 0..1", [&](float t) { return HCase{smoothSky(t), {t, .3f, .7f, 1}}; });
        helperSweep("helper continuous in sun angle (cosS)", [&](float t) { return HCase{smoothSky(.2f), {.2f, 2.f * t - 1.f, .7f, 1}}; });
        helperSweep("helper continuous in sun height", [&](float t) { return HCase{smoothSky(.4f), {.4f, -.2f, t, 1}}; });
        helperSweep("helper continuous in weight", [&](float t) { return HCase{smoothSky(.15f), {.15f, .6f, .6f, t}}; });
        helperSweep("helper continuous in sky radiance", [&](float t) { F4 k = smoothSky(.1f); float f = .2f + 3.f * t; return HCase{{k.x * f, k.y * f, k.z * f, 0}, {.1f, .5f, .6f, 1}}; });
        // Then the change in the real sky (shipped minus baseline). The helper's
        // change moves at most as fast as its input sky (|d change/d skyL| <= 1 per
        // channel), so it either halves or stays within the baseline sky's own steps
        // (texture filtering and the existing cirrus cut at roughness .35).
        auto sweep = [&](const char* name, std::function<Case(float)> at, int n) {
            float steps[2], own = 0;
            for (int k = 0; k < 2; ++k) {
                int m = n << k;
                std::vector<Case> c;
                for (int s = 0; s <= m; ++s) c.push_back(at(float(s) / m));
                auto a = g.run(g.ship, c), b = g.run(g.base, c);
                float st = 0;
                for (int s = 1; s <= m; ++s) {
                    st = std::max(st, diff(sub(a[s], b[s]), sub(a[s - 1], b[s - 1])));
                    if (k) own = std::max(own, diff(b[s], b[s - 1]));
                }
                steps[k] = st;
            }
            float ratio = steps[1] / std::max(1e-12f, steps[0]);
            std::printf("     %-38s step %.2e -> %.2e (ratio %.2f), baseline sky step %.2e\n", name, steps[0], steps[1], ratio, own);
            check(ratio < .62f || steps[1] <= 1.05f * own + 1e-4f, name);
        };
        F4 sun = sunAt(.4f, .62f);
        sweep("continuous in roughness 0..1", [&](float t) { return Case{dir(-.6f, .35f), sun, t, clearFlags}; }, 4000);
        sweep("continuous in roughness, toward sun", [&](float t) { return Case{dir(.55f, .5f), sun, t, clearFlags}; }, 4000);
        sweep("continuous across the horizon", [&](float t) { return Case{dir(2.3f, -.08f + .16f * t), sun, 0, clearFlags}; }, 4000);
        sweep("continuous in elevation 0..90 deg", [&](float t) { return Case{dir(2.3f, 1.5707f * t), sun, 0, clearFlags}; }, 8000);
        sweep("continuous in sun height .12..1", [&](float t) { return Case{dir(-2.f, .4f), sunAt(.4f, .12f + .87f * t), .1f, clearFlags}; }, 8000);
        sweep("continuous in sun azimuth", [&](float t) { return Case{dir(0.f, .25f), sunAt(6.2831853f * t, .55f), 0, clearFlags}; }, 8000);
        sweep("continuous at the .6 haze tap", [&](float t) { return Case{dir(6.2831853f * t, .06f), sun, .6f, clearFlags}; }, 8000);
        // Normalised direction: random rays, nudged by a tiny rotation.
        {
            std::vector<F4> rays;
            for (int i = 0; i < 4000; ++i) rays.push_back(randomDir());
            std::vector<float> roughs;
            for (int i = 0; i < 4000; ++i) roughs.push_back(U(rng) < .5f ? 0.f : U(rng));
            float steps[2];
            for (int k = 0; k < 2; ++k) {
                float eps = k ? 2.5e-4f : 5e-4f;
                std::vector<Case> c;
                for (size_t i = 0; i < rays.size(); ++i) {
                    const F4& r = rays[i];
                    float az = std::atan2(r.z, r.x), el = std::asin(std::clamp(r.y, -1.f, 1.f));
                    c.push_back({dir(az, el), sun, roughs[i], clearFlags});
                    c.push_back({dir(az + eps / std::max(.05f, std::cos(el)), el + eps), sun, roughs[i], clearFlags});
                }
                auto a = g.run(g.ship, c), b = g.run(g.base, c);
                float st = 0;
                for (size_t i = 0; i < c.size(); i += 2) st = std::max(st, diff(sub(a[i], b[i]), sub(a[i + 1], b[i + 1])));
                steps[k] = st;
            }
            std::printf("     %-38s step %.2e -> %.2e (ratio %.2f)\n", "continuous over ray direction", steps[0], steps[1], steps[1] / steps[0]);
            check(steps[1] < .62f * steps[0], "continuous over ray direction");
        }
        std::printf("%s\n", failures ? "native-marinesky FAILED" : "native-marinesky passed");
        return failures ? 1 : 0;
    }
}
EOF
xcrun clang++ -std=c++20 -O2 -fobjc-arc -I"$root/src" "$out/probe.mm" \
  -framework Foundation -framework Metal -o "$out/native-marinesky"
"$out/native-marinesky" "$root/assets" "$out"
