// GPU probe of the date palm trunk relief (docs/DateTrunk.md); see native-datetrunk.sh.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using uint = unsigned;
static inline float smoothstep(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
static inline float mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float fract(float x) { return x - std::floor(x); }
static inline float clamp(float x, float a, float b) { return std::clamp(x, a, b); }
using std::abs; using std::max; using std::min; using std::sqrt; using std::floor; using std::sin; using std::cos;
#define PEARL_DATETRUNK_PORTABLE 1
#include "DateTrunk.metal.h"
struct Case { float q[4]; };
struct Result { float r[4], s[4], uv[4]; };
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("datetrunk: FAIL "); std::printf(__VA_ARGS__); std::printf("\n"); fails++; } } while (0)

int main(int argc, char** argv) {
  if (argc < 2) { std::printf("usage: native-datetrunk probe.metallib\n"); return 2; }
  @autoreleasepool {
    id<MTLDevice> dev = MTLCreateSystemDefaultDevice();
    NSError* err = nil;
    id<MTLLibrary> lib = [dev newLibraryWithURL:[NSURL fileURLWithPath:@(argv[1])] error:&err];
    if (!lib) { std::printf("datetrunk: FAIL library %s\n", err.localizedDescription.UTF8String); return 1; }
    id<MTLComputePipelineState> pso = [dev newComputePipelineStateWithFunction:[lib newFunctionWithName:@"probe"] error:&err];
    if (!pso) { std::printf("datetrunk: FAIL pipeline %s\n", err.localizedDescription.UTF8String); return 1; }
    std::vector<Case> cases;
    for (int s = 0; s < 16; s++) for (int i = 0; i < 64; i++) for (int k = 0; k < 24; k++) {
      float fw = k % 4 == 0 ? .004f : k % 4 == 1 ? .05f : k % 4 == 2 ? .2f : .6f;
      cases.push_back({{(float(i) + .31f) / 64.f, .05f + .29f * float(k), float(s), fw}});
    }
    for (int s = 0; s < 16; s++) for (float h : {.4f, 3.3f}) { cases.push_back({{0.f, h, float(s), .01f}}); cases.push_back({{.9999999f, h, float(s), .01f}}); }
    size_t n = cases.size();
    id<MTLBuffer> in = [dev newBufferWithBytes:cases.data() length:n * sizeof(Case) options:MTLResourceStorageModeShared];
    id<MTLBuffer> res = [dev newBufferWithLength:n * sizeof(Result) options:MTLResourceStorageModeShared];
    id<MTLCommandQueue> q = [dev newCommandQueue];
    id<MTLCommandBuffer> cb = [q commandBuffer];
    id<MTLComputeCommandEncoder> e = [cb computeCommandEncoder];
    [e setComputePipelineState:pso]; [e setBuffer:in offset:0 atIndex:0]; [e setBuffer:res offset:0 atIndex:1];
    [e dispatchThreads:MTLSizeMake(n, 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
    [e endEncoding]; [cb commit]; [cb waitUntilCompleted];
    const Result* r = (const Result*)res.contents;
    float worstH = 0, worstS = 0, worstSlope = 0, worstR = 0, worstU = 0; size_t mism = 0, tags = 0, leaks = 0;
    for (size_t i = 0; i < n; i++) {
      const float* c = cases[i].q;
      DateTrunkRelief cpu = dateTrunkRelief(c[0], c[1], uint(c[2]), c[3], 6.f);
      float dh = std::fabs(cpu.height - r[i].r[0]), ds = std::fabs(cpu.shade - r[i].r[1]);
      float dsl = std::max(std::fabs(cpu.sx - r[i].r[2]), std::fabs(cpu.sy - r[i].r[3])) / (1.f + std::fabs(cpu.sx) + std::fabs(cpu.sy));
      float dr = std::max({std::fabs(cpu.warm - r[i].s[0]), std::fabs(cpu.rough - r[i].s[1]), std::fabs(cpu.keep - r[i].s[2])});
      // fast-math strand sines may differ; count rare outliers (winner ties) separately
      if (dh > 2e-4f || ds > .02f || dsl > .05f || dr > .01f) mism++;
      else { worstH = std::max(worstH, dh); worstS = std::max(worstS, ds); worstSlope = std::max(worstSlope, dsl); worstR = std::max(worstR, dr); }
      if (uint(r[i].s[3]) != uint(c[2])) tags++;
      worstU = std::max({worstU, std::fabs(r[i].uv[0] - 2.f * c[0]), std::fabs(r[i].uv[1] - c[1])});
      if (r[i].uv[2] != 1.f || r[i].uv[3] != 0.f) leaks++;
    }
    std::printf("gpu vs cpu over %zu cases: height %.1e m, shade %.1e, slope %.1e, warm/rough/keep %.1e, outliers %zu; plain U error %.1e\n",
                n, worstH, worstS, worstSlope, worstR, mism, worstU);
    CHECK(mism * 200 <= n, "%zu of %zu GPU results differ from the CPU arithmetic", mism, n);
    CHECK(tags == 0, "%zu slots decoded wrongly", tags);
    CHECK(worstU < 2e-5f, "plain U off by %.2e", worstU);
    CHECK(leaks == 0, "%zu tag tests wrong (tagged missed or plain, bronze or Washingtonia bark read as trunk)", leaks);
    // seam on the GPU: a = 0 and a -> 1 agree
    float seam = 0;
    for (size_t i = n - 64; i < n; i += 2) seam = std::max(seam, std::fabs(r[i].r[1] - r[i + 1].r[1]) + std::fabs(r[i].r[0] - r[i + 1].r[0]));
    std::printf("gpu seam step %.1e\n", seam);
    CHECK(seam < 2e-3f, "GPU seam step %.2e", seam);
  }
  std::printf("datetrunk native: %s\n", fails ? "FAIL" : "ok");
  return fails ? 1 : 0;
}
