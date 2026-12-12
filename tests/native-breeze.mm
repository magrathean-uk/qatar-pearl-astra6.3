// Breeze probe on Metal and CPU (docs/Breeze.md). Compiles src/Breeze.metal.h both
// as C++ (with a small float2/float3 shim) and on the GPU, then checks agreement,
// presence, bounds, anchoring, at-rest cases, temporal smoothness, frame-rate and
// pause consistency, determinism and the disable switch. Also checks that the
// compiled Pearl.metallib still exports every vertex path the renderer loads.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

namespace cpu {
using uint = unsigned;
struct float2 { float x, y; float2(float a, float b) : x(a), y(b) {} };
struct float3 {
  float x, y, z;
  explicit float3(float a = 0) : x(a), y(a), z(a) {}
  float3(float a, float b, float c) : x(a), y(b), z(c) {}
};
inline float3 operator+(float3 a, float3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline float3 operator*(float3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(float3 a, float3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float length(float3 a) { return std::sqrt(dot(a, a)); }
inline float fract(float x) { return x - std::floor(x); }
inline float saturate(float x) { return std::fmin(std::fmax(x, 0.f), 1.f); }
inline float smoothstep(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
using std::sin; using std::sqrt; using std::fabs;
#include "Breeze.metal.h"
}

static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { failures++; std::printf("FAIL line %d: ", __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct Probe { float rx, ry, rz, t; float ex, ey, ez, mat; float ax, ay, az, pad; float u, v, pad1, pad2; };
struct D { float x, y, z, len; };
static float dist(D a, D b) { return std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z)); }

static const char* kKernel = R"(
struct Probe { float4 relTime; float4 eyeMat; float4 anchor; float4 uv; };
kernel void probe(device const Probe* in [[buffer(0)]], device float4* out [[buffer(1)]], uint i [[thread_position_in_grid]]) {
  Probe p = in[i];
  float3 d = pearlBreeze(p.relTime.xyz, p.eyeMat.xyz, p.anchor.xyz, p.uv.xy, uint(p.eyeMat.w), p.relTime.w);
  out[i] = float4(d, length(d));
}
)";

struct Gpu {
  id<MTLDevice> device; id<MTLCommandQueue> queue; id<MTLComputePipelineState> state;
  bool make(id<MTLDevice> dev, NSString* header) {
    device = dev; queue = [dev newCommandQueue];
    NSString* src = [@"#include <metal_stdlib>\nusing namespace metal;\n" stringByAppendingString:
                     [header stringByAppendingString:[NSString stringWithUTF8String:kKernel]]];
    NSError* e = nil;
    id<MTLLibrary> lib = [dev newLibraryWithSource:src options:nil error:&e];
    if (!lib) { std::printf("compile: %s\n", e.localizedDescription.UTF8String); return false; }
    state = [dev newComputePipelineStateWithFunction:[lib newFunctionWithName:@"probe"] error:&e];
    return state != nil;
  }
  std::vector<D> run(const std::vector<Probe>& in) {
    id<MTLBuffer> a = [device newBufferWithBytes:in.data() length:in.size() * sizeof(Probe) options:MTLResourceStorageModeShared];
    id<MTLBuffer> b = [device newBufferWithLength:in.size() * sizeof(D) options:MTLResourceStorageModeShared];
    id<MTLCommandBuffer> cmd = [queue commandBuffer];
    id<MTLComputeCommandEncoder> enc = [cmd computeCommandEncoder];
    [enc setComputePipelineState:state];
    [enc setBuffer:a offset:0 atIndex:0]; [enc setBuffer:b offset:0 atIndex:1];
    [enc dispatchThreads:MTLSizeMake(in.size(), 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
    [enc endEncoding]; [cmd commit]; [cmd waitUntilCompleted];
    const D* o = (const D*)b.contents;
    return std::vector<D>(o, o + in.size());
  }
};

// A vertex at absolute world position w, on a plant anchored at base, seen from eye.
static Probe at(float wx, float wy, float wz, float t, float u, float v, uint32_t mat = 12,
                float bx = 0, float bz = 0, float ex = 400, float ey = 1.6f, float ez = -300) {
  return {wx - ex, wy - ey, wz - ez, t, ex, ey, ez, float(mat), bx - ex, -ey, bz - ez, 0, u, v, 0, 0};
}
// Branch atlas UVs: quadrant 0 frond, 1 ficus, 2 sidra, 3 hedge; along 0 root .. 1 tip; c 0..1 across.
static void atlasUV(int q, float along, float c, float& u, float& v) {
  float u0 = 2.006f + ((q & 1) ? .5f : 0.f), v0 = .006f + ((q & 2) ? .5f : 0.f);
  u = u0 + .488f * c; v = v0 + .488f * (1 - along);
}

int main(int argc, char** argv) {
  @autoreleasepool {
    if (argc < 3) { std::fprintf(stderr, "usage: native-breeze <repo> <metallib>\n"); return 2; }
    std::string root = argv[1];
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    if (!device) { std::printf("no Metal device\n"); return 1; }

    // Renderer vertex paths still exported with the breeze compiled in.
    NSError* e = nil;
    id<MTLLibrary> pearl = [device newLibraryWithURL:[NSURL fileURLWithPath:[NSString stringWithUTF8String:argv[2]]] error:&e];
    CHECK(pearl != nil, "Pearl.metallib did not load");
    for (NSString* n in @[@"sceneVertex", @"sunVertex", @"topVertex", @"mirrorVertex"]) {
      id<MTLFunction> f = [pearl newFunctionWithName:n];
      CHECK(f && f.functionType == MTLFunctionTypeVertex, "%s missing or not a vertex function", n.UTF8String);
    }

    NSString* header = [NSString stringWithContentsOfFile:[NSString stringWithUTF8String:(root + "/src/Breeze.metal.h").c_str()]
                                                 encoding:NSUTF8StringEncoding error:nil];
    CHECK([header hasPrefix:@"#define PEARL_BREEZE 1\n"], "first line is not the enabled switch");
    Gpu gpu, off;
    if (!gpu.make(device, header)) { std::printf("breeze native checks FAILED\n"); return 1; }
    NSString* disabled = [@"#define PEARL_BREEZE 0\n" stringByAppendingString:[header substringFromIndex:[@"#define PEARL_BREEZE 1\n" length]]];
    CHECK(off.make(device, disabled), "disabled variant did not compile");

    // 1. Tall date palm frond tip, 9 m up, 25 m from the eye: presence and cap over a minute at 240 Hz.
    const float bx = 410, bz = -290;
    float u, v; atlasUV(0, 1.f, 1.f, u, v);
    std::vector<Probe> series;
    const int hz = 240, seconds = 60;
    for (int i = 0; i <= hz * seconds; i++) series.push_back(at(bx + 1.8f, 9.f, bz + .7f, 37.f + float(i) / hz, u, v, 12, bx, bz));
    auto s = gpu.run(series);
    float peak = 0, mean = 0, maxStep60 = 0, maxStep24 = 0, maxAcc = 0, maxCpu = 0;
    for (size_t i = 0; i < s.size(); i++) {
      peak = std::fmax(peak, s[i].len); mean += s[i].len;
      const Probe& p = series[i];
      auto c = cpu::pearlBreeze({p.rx, p.ry, p.rz}, {p.ex, p.ey, p.ez}, {p.ax, p.ay, p.az}, {p.u, p.v}, 12u, p.t);
      maxCpu = std::fmax(maxCpu, dist(s[i], D{c.x, c.y, c.z, 0}));
      if (i >= 4) maxStep60 = std::fmax(maxStep60, dist(s[i], s[i - 4]));
      if (i >= 10) maxStep24 = std::fmax(maxStep24, dist(s[i], s[i - 10]));
      if (i >= 2) {
        D a{s[i].x - 2 * s[i-1].x + s[i-2].x, s[i].y - 2 * s[i-1].y + s[i-2].y, s[i].z - 2 * s[i-1].z + s[i-2].z, 0};
        maxAcc = std::fmax(maxAcc, std::sqrt(a.x*a.x + a.y*a.y + a.z*a.z) * hz * hz);
      }
    }
    mean /= float(s.size());
    std::printf("frond tip 9 m: peak %.1f mm, mean %.1f mm, step 60fps %.2f mm, 24fps %.2f mm, accel %.2f m/s2, cpu-gpu %.3f mm\n",
                peak * 1e3f, mean * 1e3f, maxStep60 * 1e3f, maxStep24 * 1e3f, maxAcc, maxCpu * 1e3f);
    CHECK(peak > .045f && peak <= .08f + 1e-6f, "frond tip peak %.4f m outside 45-80 mm", peak);
    CHECK(mean > .012f, "frond tip barely moves (mean %.4f m)", mean);
    CHECK(maxStep60 < .004f, "60 fps step %.4f m too large", maxStep60);
    CHECK(maxStep24 < .009f, "24 fps step %.4f m too large", maxStep24);
    // Smooth flutter peaks near 2.5 m/s2; a 1 mm jump between 240 Hz samples would read about 58 m/s2.
    CHECK(maxAcc < 4.f, "acceleration %.3f m/s2 too large (popping)", maxAcc);
    CHECK(maxCpu < 5e-4f, "CPU and GPU differ by %.5f m", maxCpu);

    // 2. Deterministic bounds: 40,000 leaf vertices over the island, all kinds, heights, times.
    std::vector<Probe> sweep;
    uint32_t h = 0x9e3779b9u;
    auto rnd = [&]() { h ^= h << 13; h ^= h >> 17; h ^= h << 5; return float(h & 0xffffff) / float(0xffffff); };
    for (int i = 0; i < 40000; i++) {
      float ex = -3000 + 6000 * rnd(), ez = -3000 + 6000 * rnd(), uu, vv;
      if (i % 4 == 3) { uu = rnd(); vv = rnd(); } else atlasUV(i % 4, rnd(), rnd(), uu, vv);
      Probe p = at(ex + 200 * (rnd() - .5f), 30 * rnd(), ez + 200 * (rnd() - .5f), 7200 * rnd(), uu, vv, 12, ex, ez, ex, 1.6f, ez);
      sweep.push_back(p);
    }
    auto sw = gpu.run(sweep), sw2 = gpu.run(sweep);
    float swPeak = 0; bool same = true, finite = true;
    for (size_t i = 0; i < sw.size(); i++) {
      swPeak = std::fmax(swPeak, sw[i].len);
      same = same && !std::memcmp(&sw[i], &sw2[i], sizeof(D));
      finite = finite && std::isfinite(sw[i].x) && std::isfinite(sw[i].y) && std::isfinite(sw[i].z);
    }
    CHECK(swPeak <= .08f + 1e-6f, "sweep peak %.4f m above the 80 mm cap", swPeak);
    CHECK(same, "two dispatches differ (non-deterministic)");
    CHECK(finite, "non-finite displacement");

    // 3. At rest and anchoring.
    std::vector<Probe> rest; std::vector<const char*> why;
    auto add = [&](Probe p, const char* w) { rest.push_back(p); why.push_back(w); };
    for (int k = 0; k < 200; k++) {
      float t = .37f * k;
      atlasUV(0, 0.f, .5f, u, v); add(at(bx, 9, bz, t, u, v, 12, bx, bz), "frond root");
      atlasUV(0, 1.f, 1.f, u, v);
      add(at(bx, 9, bz, t, u, v, 13, bx, bz), "Bark (trunk)");
      add(at(bx, 9, bz, t, u, v, 0, bx, bz), "Stucco (building)");
      add(at(bx, 9, bz, t, u, v, 20, bx, bz), "Sign");
      add(at(bx, .15f, bz, t, u, v, 12, bx, bz), "ground-level leaf");
      add(at(bx + 250, 9, bz, t, u, v, 12, bx, bz), "beyond 200 m");
      add(at(bx, 1.2f, bz, t, .5f, .5f, 12, bx, bz), "clipped hedge (solid)");
      add(at(bx, 2.5f, bz, t, .5f, .95f, 12, bx, bz), "solid shrub top below 3 m");
      add(at(bx, 9, bz, t, 4.5f, .5f, 12, bx, bz), "solid Leaves u>=4");
      add(at(bx, 9, bz, t, u, v, 12, bx, bz), "PEARL_BREEZE 0");
    }
    auto r = gpu.run(rest), r0 = off.run(rest);
    for (size_t i = 0; i < r.size(); i++) {
      bool disabledCase = !std::strcmp(why[i], "PEARL_BREEZE 0");
      float len = disabledCase ? r0[i].len : r[i].len;
      CHECK(len == 0.f, "%s moved %.5f m", why[i], len);
      if (len != 0.f) break;
    }

    // 4. Masks across plant forms: tip amplitude by kind and height; fan blade petiole anchored.
    auto peakOf = [&](int q, float along, float c, float y, bool solid = false) {
      std::vector<Probe> ps;
      for (int i = 0; i < 600; i++) {
        float uu, vv; if (solid) { uu = c; vv = along; } else atlasUV(q, along, c, uu, vv);
        ps.push_back(at(bx + 1, y, bz, 11.f + .1f * i, uu, vv, 12, bx, bz));
      }
      float m = 0; for (D d : gpu.run(ps)) m = std::fmax(m, d.len); return m;
    };
    float frond = peakOf(0, 1, 1, 9), frondMid = peakOf(0, .5f, .5f, 9), ficus = peakOf(1, 1, 1, 9),
          hedge = peakOf(3, 1, 1, 1.f), shrub = peakOf(2, 1, 1, 1.f), fanTip = peakOf(0, .95f, .95f, 12, true),
          fanRoot = peakOf(0, .05f, .5f, 12, true), lowFrond = peakOf(0, 1, 1, 2.5f);
    std::printf("peaks mm: frond tip 9 m %.1f, mid-frond %.1f, ficus %.1f, sidra 1 m %.1f, hedge sprig 1 m %.1f, fan blade tip 12 m %.1f, fan petiole %.2f, frond tip 2.5 m %.1f\n",
                frond * 1e3f, frondMid * 1e3f, ficus * 1e3f, shrub * 1e3f, hedge * 1e3f, fanTip * 1e3f, fanRoot * 1e3f, lowFrond * 1e3f);
    CHECK(frondMid < .45f * frond, "mid-frond %.4f not well below tip %.4f", frondMid, frond);
    CHECK(ficus < frond && ficus > .5f * frond, "ficus %.4f vs frond %.4f", ficus, frond);
    CHECK(shrub < .015f && hedge < .007f, "low plants move too much: sidra %.4f hedge %.4f", shrub, hedge);
    CHECK(fanTip > .02f && fanTip <= .08f, "fan blade tip %.4f", fanTip);
    CHECK(fanRoot < .001f, "fan blade petiole end moves %.5f m", fanRoot);
    CHECK(lowFrond < .5f * frond, "frond at 2.5 m %.4f not well below 9 m %.4f", lowFrond, frond);

    // 5. Coherence: vertices 5 cm apart on one leaf move together (no shimmer, no tearing).
    std::vector<Probe> pair;
    for (int i = 0; i < 2000; i++) {
      float t = 3.f + .05f * i;
      atlasUV(0, .9f, .8f, u, v); pair.push_back(at(bx + 1.8f, 9, bz, t, u, v, 12, bx, bz));
      atlasUV(0, .91f, .8f, u, v); pair.push_back(at(bx + 1.85f, 9, bz, t, u, v, 12, bx, bz));
    }
    auto pr = gpu.run(pair);
    float tear = 0; for (size_t i = 0; i < pr.size(); i += 2) tear = std::fmax(tear, dist(pr[i], pr[i + 1]));
    CHECK(tear < .004f, "neighbouring vertices separate by %.4f m", tear);

    // 6. Gusts vary in space: two palms 70 m apart along the wind do not move in lockstep.
    std::vector<Probe> two;
    atlasUV(0, 1, .5f, u, v);
    for (int i = 0; i < 1200; i++) {
      float t = .25f * i;
      two.push_back(at(bx, 9, bz, t, u, v, 12, bx, bz));
      two.push_back(at(bx - 46, 9, bz + 53, t, u, v, 12, bx - 46, bz + 53));
    }
    auto tw = gpu.run(two);
    float apart = 0; for (size_t i = 0; i < tw.size(); i += 2) apart = std::fmax(apart, dist(tw[i], tw[i + 1]));
    CHECK(apart > .015f, "distant palms move in lockstep (max difference %.4f m)", apart);

    // 7. Frame rate and pause: the same scene time gives the same pose whichever
    // sequence reached it (24/30/60 fps and a paused repeat of one frame).
    std::vector<Probe> rates;
    for (int k = 0; k <= 120; k++) {
      float t24 = float(k) / 24.f, t30 = float(k) / 30.f, t60 = float(k) / 60.f;
      rates.push_back(at(bx + 1.8f, 9, bz, t24, u, v, 12, bx, bz));
      rates.push_back(at(bx + 1.8f, 9, bz, t30, u, v, 12, bx, bz));
      rates.push_back(at(bx + 1.8f, 9, bz, t60, u, v, 12, bx, bz));
    }
    auto rr = gpu.run(rates), rr2 = gpu.run(rates);
    // k/24 == (k*5/2)/60 when k is even and k*5/2 <= 120: compare shared instants.
    int sharedOk = 0, shared = 0;
    for (int k = 0; k <= 48; k += 2) {
      int j = k * 5 / 2; shared++;
      if (!std::memcmp(&rr[size_t(k) * 3], &rr[size_t(j) * 3 + 2], sizeof(D)) || dist(rr[size_t(k) * 3], rr[size_t(j) * 3 + 2]) < 1e-6f) sharedOk++;
    }
    CHECK(sharedOk == shared, "24 and 60 fps disagree at shared instants (%d/%d)", sharedOk, shared);
    CHECK(!std::memcmp(rr.data(), rr2.data(), rr.size() * sizeof(D)), "paused repeat differs");

    // 8. Same world vertex seen from a different eye (main vs rear view vs mirror pass) agrees.
    std::vector<Probe> eyes;
    for (int i = 0; i < 400; i++) {
      float t = 5.f + .13f * i;
      eyes.push_back(at(bx + 1.8f, 9, bz, t, u, v, 12, bx, bz, 400, 1.6f, -300));
      eyes.push_back(at(bx + 1.8f, 9, bz, t, u, v, 12, bx, bz, 398.7f, 1.55f, -296.2f));
    }
    auto ey = gpu.run(eyes);
    float eyeDiff = 0; for (size_t i = 0; i < ey.size(); i += 2) eyeDiff = std::fmax(eyeDiff, dist(ey[i], ey[i + 1]));
    CHECK(eyeDiff < 2e-4f, "displacement depends on the eye by %.5f m", eyeDiff);

    std::printf("coherence %.2f mm, distant palms differ up to %.1f mm, eye dependence %.3f mm, sweep peak %.1f mm\n",
                tear * 1e3f, apart * 1e3f, eyeDiff * 1e3f, swPeak * 1e3f);
    std::printf(failures ? "breeze native checks FAILED (%d)\n" : "breeze native checks passed\n", failures);
    return failures ? 1 : 0;
  }
}
