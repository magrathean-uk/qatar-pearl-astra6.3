// Real-Metal check for distant static night pane history. Part one runs the
// production scenePixel through a compute probe for the class matrix; part two
// renders small synthetic scenes with the current and baseline shaders.
#include "Renderer.hpp"
#include "RenderTypes.h"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
using namespace pearl;
namespace {
int failures = 0;
void check(bool ok, const char *what) {
  if (!ok) {
    std::fprintf(stderr, "pane history FAILED: %s\n", what);
    ++failures;
  }
}
constexpr auto format = MTLPixelFormatBGRA8Unorm_sRGB;
constexpr unsigned W = 320, H = 180;
constexpr uint32_t nightBit = 1u << 10;

// ---- Part one: vertex class probe -----------------------------------------
struct Case {
  const char *name;
  Material mat;
  float z, u, v, bank; // bank is ObjectData tint.w: <.5 dynamic, >=2 shop
  unsigned nightClass; // expected class at night with TAA jitter
};
std::vector<std::array<float, 4>> classify(id<MTLDevice> d, const std::string &lib,
                                           const std::vector<Case> &cases,
                                           bool night, bool jitter, bool stationary) {
  NSError *e = nil;
  id<MTLLibrary> l = [d newLibraryWithURL:[NSURL fileURLWithPath:@(lib.c_str())] error:&e];
  id<MTLFunction> f = [l newFunctionWithName:@"paneClass"];
  id<MTLComputePipelineState> pso = f ? [d newComputePipelineStateWithFunction:f error:&e] : nil;
  if (!pso) {
    NSLog(@"probe pipeline: %@", e);
    std::exit(20);
  }
  size_t n = cases.size();
  std::vector<Vertex> vs(n);
  std::vector<render::ObjectData> os(n);
  std::vector<render::ViewData> views(n);
  for (size_t i = 0; i < n; ++i) {
    const Case &c = cases[i];
    vs[i] = {{1.5f, .7f, -c.z}, {0, 0, 1}, c.u, c.v, {.7f, .6f, .5f}, uint32_t(c.mat)};
    os[i] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {1, 1, 1, c.bank}};
    render::ViewData &v = views[i];
    v = {};
    v.right = {1, 0, 0, .5f};
    v.up = {0, 1, 0, .28f};
    v.forward = {0, 0, -1, .05f};
    v.viewport = {float(W), float(H), 1.f / W, 1.f / H};
    v.jitter = jitter ? render::RenderRow{.3f, -.2f, 3, 0} : render::RenderRow{0, 0, 0, 0};
    v.pad0 = night ? nightBit : 0u;
    v.pad1 = stationary ? 3u : 1u; // history valid, plus bit 2 for a fixed view
  }
  id<MTLBuffer> bv = [d newBufferWithBytes:vs.data() length:n * sizeof(Vertex) options:0];
  id<MTLBuffer> bo = [d newBufferWithBytes:os.data() length:n * sizeof(os[0]) options:0];
  id<MTLBuffer> bw = [d newBufferWithBytes:views.data() length:n * sizeof(views[0]) options:0];
  id<MTLBuffer> br = [d newBufferWithLength:n * 16 options:MTLResourceStorageModeShared];
  id<MTLCommandQueue> q = [d newCommandQueue];
  id<MTLCommandBuffer> cb = [q commandBuffer];
  id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
  [enc setComputePipelineState:pso];
  [enc setBuffer:bv offset:0 atIndex:0];
  [enc setBuffer:bo offset:0 atIndex:1];
  [enc setBuffer:bw offset:0 atIndex:2];
  [enc setBuffer:br offset:0 atIndex:3];
  [enc dispatchThreads:MTLSizeMake(n, 1, 1) threadsPerThreadgroup:MTLSizeMake(n, 1, 1)];
  [enc endEncoding];
  [cb commit];
  [cb waitUntilCompleted];
  if (cb.status != MTLCommandBufferStatusCompleted)
    std::exit(21);
  std::vector<std::array<float, 4>> r(n);
  std::memcpy(r.data(), br.contents, n * 16);
  return r;
}
void classMatrix(id<MTLDevice> d, const std::string &cur, const std::string &base) {
  const std::vector<Case> cases = {
      {"Facade 40 m", Facade, 40, .3f, .7f, 1, 0},
      {"Glass 40 m", Glass, 40, .3f, .7f, 1, 0},
      {"Facade 19 m", Facade, 19, .3f, .7f, 1, 0},
      {"Facade 17 m", Facade, 17, .3f, .7f, 1, 2},
      {"cabin-tag Glass 40 m", Glass, 40, 1024.5f, .5f, 1, 2},
      {"shop-room Facade 40 m", Facade, 40, .25f, .75f, 2, 2},
      {"dynamic Facade 40 m", Facade, 40, .3f, .7f, 0, 1},
      {"dynamic Glass 40 m", Glass, 40, .3f, .7f, 0, 1},
      {"Sign 40 m", Sign, 40, .3f, .7f, 1, 1},
      {"Water 40 m", Water, 40, .3f, .7f, 1, 2},
      {"Paint 40 m", Paint, 40, .3f, .7f, 1, 2},
      {"Metal 40 m", Metal, 40, .3f, .7f, 1, 2},
      {"Chrome 40 m", Chrome, 40, .3f, .7f, 1, 2},
      {"Stucco 40 m", Stucco, 40, .3f, .7f, 1, 0},
      {"Facade 160 m", Facade, 160, .3f, .7f, 1, 0},
      {"Glass 300 m", Glass, 300, .3f, .7f, 1, 0},
  };
  // Moving (pad1 bit 2 clear) and stationary views of every configuration.
  auto cn = classify(d, cur, cases, true, true, false), cs = classify(d, cur, cases, true, true, true),
       cz = classify(d, cur, cases, true, false, false), cd = classify(d, cur, cases, false, true, false),
       cds = classify(d, cur, cases, false, true, true);
  auto bn = classify(d, base, cases, true, true, false), bs = classify(d, base, cases, true, true, true),
       bz = classify(d, base, cases, true, false, false), bd = classify(d, base, cases, false, true, false),
       bds = classify(d, base, cases, false, true, true);
  int eligible = 0;
  for (size_t i = 0; i < cases.size(); ++i) {
    const Case &c = cases[i];
    unsigned got = unsigned(cn[i][0]);
    float unit = .3f * 2 / W * c.z; // clip x offset of the full 0.3 px jitter
    std::printf("class %-22s night+TAA=%u (base %u) night,no TAA=%u day=%u room=%d jitter moving=%.3f stationary=%.3f\n",
                c.name, got, unsigned(bn[i][0]), unsigned(cz[i][0]), unsigned(cd[i][0]), int(cn[i][3]),
                (cn[i][1] - cz[i][1]) / unit, (cs[i][1] - cz[i][1]) / unit);
    check(got == c.nightClass && unsigned(cs[i][0]) == c.nightClass, c.name);
    // Disabled TAA and daytime must match the baseline exactly, position too.
    check(cz[i] == bz[i], "night without TAA differs from baseline");
    check(cd[i] == bd[i] && cds[i] == bds[i], "daytime differs from baseline");
    bool changed = c.nightClass == 0 && unsigned(bn[i][0]) == 2;
    eligible += changed;
    if (!changed)
      check(cn[i] == bn[i] && cs[i] == bs[i], "non-eligible vertex differs from baseline at night");
    // Jitter: class 0 moves by jitter*2/viewport*w in clip space, others never.
    // A stationary view takes the full jitter. Moving, eligible panes take
    // 0.22*smoothstep(95,225,z) of it: none at 19 and 40 m, 0.11 at 160 m.
    for (bool fixed : {false, true}) {
      float t = std::clamp((c.z - 95) / 130, 0.f, 1.f), scale = c.nightClass == 0 ? 1.f : 0.f;
      if (changed && !fixed)
        scale = .22f * t * t * (3 - 2 * t);
      const auto &p = fixed ? cs[i] : cn[i];
      check(std::abs(p[1] - cz[i][1] - scale * unit) < 1e-4f &&
                std::abs(p[2] - cz[i][2] - scale * -.2f * -2 / H * c.z) < 1e-4f,
            fixed ? "unexpected stationary vertex jitter offset" : "unexpected moving vertex jitter offset");
    }
  }
  check(eligible == 5, "expected five newly eligible pane cases");
  check(cn[5][3] == 1, "shop-room probe did not produce a room");
}

// ---- Part two: rendered scenes ---------------------------------------------
id<MTLTexture> target(id<MTLDevice> device, unsigned w, unsigned h) {
  auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:w height:h mipmapped:NO];
  d.storageMode = MTLStorageModeShared;
  d.usage = MTLTextureUsageRenderTarget;
  return [device newTextureWithDescriptor:d];
}
using Image = std::vector<uint8_t>;
Image draw(Renderer &r, id<MTLTexture> t, const Frame &f) {
  id<MTLCommandBuffer> cb = r.draw(t, f);
  if (!cb)
    std::exit(30);
  [cb waitUntilCompleted];
  if (cb.status != MTLCommandBufferStatusCompleted) {
    NSLog(@"%@", cb.error);
    std::exit(31);
  }
  Image p(t.width * t.height * 4);
  [t getBytes:p.data() bytesPerRow:t.width * 4 fromRegion:MTLRegionMake2D(0, 0, t.width, t.height) mipmapLevel:0];
  return p;
}
void save(const Image &p, unsigned w, unsigned h, const std::string &path) {
  auto cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  auto ctx = CGBitmapContextCreate((void *)p.data(), w, h, 8, w * 4, cs,
                                   uint32_t(kCGBitmapByteOrder32Little) | uint32_t(kCGImageAlphaPremultipliedFirst));
  auto image = CGBitmapContextCreateImage(ctx);
  auto dst = CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(path.c_str())],
                                             CFSTR("public.png"), 1, nullptr);
  if (dst && image) {
    CGImageDestinationAddImage(dst, image, nullptr);
    CGImageDestinationFinalize(dst);
  }
  if (dst)
    CFRelease(dst);
  CGImageRelease(image);
  CGContextRelease(ctx);
  CGColorSpaceRelease(cs);
}
void quad(Mesh &m, float x0, float y0, float x1, float y1, float z0, float z1, Color c, Material mat,
          float u0 = 0, float u1 = 1, float v0 = .6f, float v1 = .9f, bool farFirst = false) {
  // A quad from (x0,y0,z0) to (x1,y1,z1); z varies with x for receding walls.
  uint32_t i = uint32_t(m.v.size());
  Vec3 n = z0 == z1 ? Vec3{0, 0, 1} : Vec3{1, 0, 0};
  m.v.push_back({{x0, y0, z0}, n, u0, v1, c, mat});
  m.v.push_back({{x1, y0, z1}, n, u1, v1, c, mat});
  m.v.push_back({{x1, y1, z1}, n, u1, v0, c, mat});
  m.v.push_back({{x0, y1, z0}, n, u0, v0, c, mat});
  // Metal's provoking vertex is the first index of each triangle.
  const uint32_t nearOrder[6] = {0, 1, 2, 0, 2, 3}, farOrder[6] = {1, 2, 3, 1, 3, 0};
  for (uint32_t k : farFirst ? farOrder : nearOrder)
    m.i.push_back(i + k);
}
// Night glass needs a mid green tint for its lit-room pattern (Night.metal.h).
Color barColour(Material mat) { return mat == Glass ? Color{.3f, .36f, .33f} : Color{.92f, .86f, .7f}; }
// Thin bright bars and rails: sub-pixel detail that aliases without history.
void bars(Mesh &m, float z, float span, Material mat, float u0 = 0, float u1 = 1) {
  float pitch = .1f * z / 40, width = .035f * z / 40;
  for (float x = -span; x < span; x += pitch)
    quad(m, x, -span * .4f, x + width, span * .5f, -z, -z, barColour(mat), mat, u0, u1);
  for (float y = -span * .4f; y < span * .5f; y += pitch * 2.3f)
    quad(m, -span, y, span, y + width, -z + .01f, -z + .01f, barColour(mat), mat, u0, u1);
}
Scene backdrop() {
  Scene s;
  Mesh back;
  quad(back, -80, -40, 80, 60, -70, -70, {.1f, .11f, .12f}, Stucco);
  s.objects.push_back({s.add(std::move(back))});
  return s;
}
Scene barScene(float z, Material mat, float u0 = 0, float u1 = 1) {
  Scene s = backdrop();
  Mesh m;
  bars(m, z, z * .7f, mat, u0, u1);
  s.objects.push_back({s.add(std::move(m))});
  return s;
}
// Bars in front of a darker solid wall of the same material, so every
// measured pixel belongs to the control class.
Mesh controlMesh(float z, Material mat, float u0 = 0, float u1 = 1) {
  Mesh m;
  quad(m, -z * 2, -z, z * 2, z, -z - .5f, -z - .5f, {.3f, .28f, .24f}, mat, u0, u1);
  bars(m, z, z * .7f, mat, u0, u1);
  return m;
}
Scene controlScene(float z, Material mat, float u0 = 0, float u1 = 1) {
  Scene s;
  s.objects.push_back({s.add(controlMesh(z, mat, u0, u1))});
  return s;
}
// Continuous sequence of 9 frames (jitter indices 0..8; index 8 repeats 0).
Image sequence(Renderer &r, id<MTLTexture> t, Frame f, float step, int frames = 9) {
  r.resetTemporalHistory();
  Image last;
  float x = f.camera.p.x;
  for (int i = 0; i < frames; ++i) {
    f.time = i / 30.f;
    f.camera.p.x = x + i * step;
    last = draw(r, t, f);
  }
  return last;
}
Frame finalFrame(Frame f, float step, int frames = 9) {
  f.time = (frames - 1) / 30.f;
  f.camera.p.x += (frames - 1) * step;
  return f;
}
Image fresh(Renderer &r, id<MTLTexture> t, const Frame &f) {
  r.resetTemporalHistory();
  return draw(r, t, f);
}
struct Box {
  int x0, y0, x1, y1;
};
constexpr Box centre{70, 40, 250, 140};
double meanDiff(const Image &a, const Image &b, Box r = centre) {
  double s = 0;
  size_t n = 0;
  for (int y = r.y0; y < r.y1; ++y)
    for (int x = r.x0; x < r.x1; ++x)
      for (int c = 0; c < 3; ++c, ++n)
        s += std::abs(int(a[(y * W + x) * 4 + c]) - int(b[(y * W + x) * 4 + c]));
  return s / n;
}
int maxDiff(const Image &a, const Image &b, Box r = {0, 0, int(W), int(H)}) {
  int m = 0;
  for (int y = r.y0; y < r.y1; ++y)
    for (int x = r.x0; x < r.x1; ++x)
      for (int c = 0; c < 3; ++c)
        m = std::max(m, std::abs(int(a[(y * W + x) * 4 + c]) - int(b[(y * W + x) * 4 + c])));
  return m;
}
float srgb(float x) { return x <= .04045f ? x / 12.92f : std::pow((x + .055f) / 1.055f, 2.4f); }
float toSrgb(float x) { return x <= .0031308f ? 12.92f * x : 1.055f * std::pow(x, 1 / 2.4f) - .055f; }
double referenceError(const Image &img, const Image &big, Box r = centre) {
  double e = 0;
  size_t n = 0;
  for (int y = r.y0; y < r.y1; ++y)
    for (int x = r.x0; x < r.x1; ++x)
      for (int c = 0; c < 3; ++c, ++n) {
        float sum = 0;
        for (int yy = 0; yy < 4; ++yy)
          for (int xx = 0; xx < 4; ++xx)
            sum += srgb(big[((y * 4 + yy) * W * 4 + x * 4 + xx) * 4 + c] / 255.f);
        e += std::abs(img[(y * W + x) * 4 + c] - toSrgb(sum / 16) * 255);
      }
  return e / n;
}
double mean(const Image &a, Box r = centre) {
  double s = 0;
  size_t n = 0;
  for (int y = r.y0; y < r.y1; ++y)
    for (int x = r.x0; x < r.x1; ++x)
      for (int c = 0; c < 3; ++c, ++n)
        s += a[(y * W + x) * 4 + c];
  return s / n;
}
// Mean RGB change between successive frames over the last cycle of 24.
double flicker(Renderer &r, id<MTLTexture> t, Frame f, float step, Box box) {
  r.resetTemporalHistory();
  Image prior;
  double sum = 0;
  int n = 0;
  float x = f.camera.p.x;
  for (int i = 0; i < 24; ++i) {
    f.time = i / 30.f;
    f.camera.p.x = x + i * step;
    Image cur = draw(r, t, f);
    if (i >= 16) {
      sum += meanDiff(cur, prior, box);
      ++n;
    }
    prior = std::move(cur);
  }
  return sum / n;
}
// Mean tracked luma change: frame k against frame k-1 read shift pixels to the
// right (the camera moves +x, so the flat wall moves left), last 16 of 24.
double tracked(Renderer &r, id<MTLTexture> t, Frame f, float step, float shift, Box box) {
  r.resetTemporalHistory();
  auto luma = [](const Image &p, int x, int y) {
    const uint8_t *q = &p[(y * W + x) * 4];
    return .0722 * q[0] + .7152 * q[1] + .2126 * q[2]; // BGRA
  };
  Image prior;
  double sum = 0;
  size_t n = 0;
  float x0 = f.camera.p.x;
  int whole = int(std::floor(shift));
  double frac = shift - whole;
  for (int i = 0; i < 24; ++i) {
    f.time = i / 30.f;
    f.camera.p.x = x0 + i * step;
    Image cur = draw(r, t, f);
    if (i >= 8)
      for (int y = box.y0; y < box.y1; ++y)
        for (int x = box.x0; x < box.x1 - whole - 1; ++x, ++n)
          sum += std::abs(luma(cur, x, y) - ((1 - frac) * luma(prior, x + whole, y) + frac * luma(prior, x + whole + 1, y)));
    prior = std::move(cur);
  }
  return sum / n;
}
} // namespace

int main(int argc, char **argv) {
  @autoreleasepool {
    if (argc != 4) {
      std::fprintf(stderr, "usage: native-panehistory currentDir baseDir outDir\n");
      return 1;
    }
    const std::string cur = argv[1], base = argv[2], out = argv[3];
    id<MTLDevice> d = MTLCreateSystemDefaultDevice();
    if (!d)
      return 2;
    classMatrix(d, cur + "/probe.metallib", base + "/probe.metallib");

    Renderer taaC, taaB, fxC, fxB;
    if (!taaC.init(d, format, cur) || !taaB.init(d, format, base))
      return 3;
    setenv("PEARL_TAA", "0", 1);
    if (!fxC.init(d, format, cur) || !fxB.init(d, format, base))
      return 4;
    unsetenv("PEARL_TAA");
    auto small = target(d, W, H), large = target(d, W * 4, H * 4);
    auto uploadAll = [&](const Scene &s) {
      for (Renderer *r : {&taaC, &taaB, &fxC, &fxB})
        r->upload(s);
    };
    Frame night;
    night.camera = {{0, 1.5f, 0}, 0, 0, 0, .94f};
    night.night = true;
    const float sub = .002f; // about 0.016 px a frame at 40 m: subpixel motion

    // 1. Eligible static night panes: flat lit curtain walls at 80 m, where a
    // 3.92 m room spans about 8.7 px, the PaneFilter range. They accumulate
    // history under subpixel camera motion, and tracked frame-to-frame luma
    // change falls at two lateral drift speeds.
    const Box towers{20, 8, 300, 84};
    struct Wall { Material mat; float d; };
    for (Wall w : {Wall{Glass, 80}, Wall{Facade, 80}, Wall{Glass, 400}, Wall{Facade, 400}}) {
      Material mat = w.mat;
      const std::string name = std::string(mat == Facade ? "Facade" : "Glass") + " " + std::to_string(int(w.d)) + " m";
      const float pixelAt80 = w.d * 2 * std::tan(.47f) / H;
      Scene s;
      Mesh wall;
      float scale = mat == Glass ? 1.f : .25f; // Facade atlas bays are uv*2
      float half = w.d * 1.6f, top = 1.5f + w.d * .55f;
      quad(wall, -half, 3.2f, half, top, -w.d, -w.d, barColour(mat), mat, 0, 2 * half * scale, (top - 3.2f) * scale, 0);
      s.objects.push_back({s.add(std::move(wall))});
      uploadAll(s);
      // History evidence compares a sequence's last frame with a fresh frame at
      // the same view and jitter index. Drifting 0.12 m a frame (0.27 px at
      // 80 m), both are moving views with the same reduced jitter, so the whole
      // difference is history. A stopped car takes the full jitter.
      for (float step : {.12f, 0.f}) {
        Frame last = finalFrame(night, step);
        Image c = sequence(taaC, small, night, step), b = sequence(taaB, small, night, step);
        Image cf = fresh(taaC, small, last), bf = fresh(taaB, small, last);
        double cHist = meanDiff(c, cf, towers), bHist = meanDiff(b, bf, towers);
        Image ref = draw(fxC, large, last);
        double cErr = referenceError(c, ref, towers), bErr = referenceError(b, ref, towers);
        const std::string tag = name.substr(0, name.find(' ')) + std::to_string(int(w.d)) + (step ? "-moving" : "");
        save(c, W, H, out + "/towers-" + tag + "-current.png");
        save(b, W, H, out + "/towers-" + tag + "-base.png");
        std::printf("night %s wall %s: mean %.1f, history effect current=%.3f base=%.3f, 4x reference MAE current=%.3f base=%.3f\n",
                    name.c_str(), step ? "drifting" : "stationary", mean(c, towers), cHist, bHist, cErr, bErr);
        check(mean(c, towers) > 3, "night tower scene too dark to measure");
        check(cHist > .2 && cHist > 5 * bHist, step ? "eligible night panes do not accumulate history while moving"
                                                     : "eligible night panes do not accumulate history when stationary");
        // Facade albedo is jitter-invariant, so stationary coverage nears the
        // 4x reference (0.87 against 1.63 at 80 m). Lit Glass rooms are not.
        if (!step && mat == Facade)
          check(cErr < bErr - .1, "stationary night Facade does not accumulate subpixel coverage");
      }
      double cs = flicker(taaC, small, night, 0, towers), bs = flicker(taaB, small, night, 0, towers);
      std::printf("night %s wall stationary mean frame change current=%.3f base=%.3f\n", name.c_str(), cs, bs);
      // A stopped car: the fixed-pixel stationary weight converges the jitter.
      check(cs < 1, "stationary night panes keep shimmering");
      for (float step : {.12f, .36f}) {
        float shift = step / pixelAt80;
        double ct = tracked(taaC, small, night, step, shift, towers), bt = tracked(taaB, small, night, step, shift, towers);
        std::printf("night %s wall drift %.2f px/frame tracked luma change current=%.3f base=%.3f (%+.1f%%)\n",
                    name.c_str(), shift, ct, bt, 100 * (ct / bt - 1));
        // No worse than the unaccumulated baseline, beyond numerical noise.
        check(ct <= bt * 1.01 + .005, "tracked night pane drift worse than baseline");
      }
    }
    // Thin geometric bars over a deeper backdrop: depth-edge rejection limits
    // history while moving. Stucco shows the same behaviour in both builds.
    for (Material mat : {Facade, Stucco}) {
      uploadAll(barScene(40, mat));
      double cm = flicker(taaC, small, night, sub, centre), bm = flicker(taaB, small, night, sub, centre);
      std::printf("night %s 0.6 px bars at 40 m, subpixel drift frame change current=%.3f base=%.3f\n",
                  mat == Facade ? "Facade" : "Stucco", cm, bm);
      // Full moving jitter flickered these bars by 94.5 against 6.9 levels.
      if (mat == Facade)
        check(cm <= bm * 1.05, "moving 40 m night Facade bars flicker more than the unjittered baseline");
    }

    // 2. Controls stay rejected: history must not change them (TAA output equals
    // a fresh reset frame at the same jitter index) and they match the baseline.
    struct Control {
      const char *name;
      std::function<Scene()> make;
      bool dynamic;
    };
    std::vector<Control> controls = {
        {"near Facade 10 m", [] { return controlScene(10, Facade); }, false},
        {"near Glass 10 m", [] { return controlScene(10, Glass); }, false},
        {"cabin-tag Glass 40 m", [] { return controlScene(40, Glass, 1024.2f, 1024.8f); }, false},
        {"Sign 40 m", [] { return controlScene(40, Sign); }, false},
        {"Water 40 m", [] { return controlScene(40, Water); }, false},
        {"Paint 40 m", [] { return controlScene(40, Paint); }, false},
        {"dynamic Facade 40 m", [] {
           Scene s;
           s.add(controlMesh(40, Facade));
           return s;
         }, true},
    };
    for (auto &k : controls) {
      uploadAll(k.make());
      Frame f = night;
      if (k.dynamic)
        f.dynamic = {{1, {0, 0, 0}}};
      Frame last = finalFrame(f, sub);
      Image c = sequence(taaC, small, f, sub), b = sequence(taaB, small, f, sub);
      Image cf = fresh(taaC, small, last);
      int hist = maxDiff(c, cf, centre), vsBase = maxDiff(c, b, centre);
      std::printf("control %-22s history max delta=%d, current vs base max delta=%d\n", k.name, hist, vsBase);
      check(hist <= 2, k.name);
      check(vsBase <= 2, k.name);
    }

    // 3. TAA disabled at night and all of daytime: whole images byte-identical.
    {
      uploadAll(barScene(40, Facade));
      Frame last = finalFrame(night, sub);
      int fx = maxDiff(draw(fxC, small, last), draw(fxB, small, last));
      Frame day = night;
      day.night = false;
      Image dc = sequence(taaC, small, day, sub), db = sequence(taaB, small, day, sub);
      int dayDiff = maxDiff(dc, db);
      uploadAll(barScene(10, Glass));
      int dayNear = maxDiff(sequence(taaC, small, day, sub), sequence(taaB, small, day, sub));
      std::printf("night FXAA-only max delta=%d, day TAA far Facade max delta=%d, near Glass %d\n", fx, dayDiff, dayNear);
      check(fx == 0, "night without TAA changed");
      check(dayDiff == 0 && dayNear == 0, "daytime changed");
    }

    // 4. A dynamic car moving off accumulated night panes leaves no ghost: the
    // 2x2 rejection still holds. Same jitter index as the fresh comparison.
    {
      Scene s = backdrop();
      Mesh wall;
      quad(wall, -30, -15, 30, 25, -40, -40, {.8f, .75f, .6f}, Facade);
      s.objects.push_back({s.add(std::move(wall))});
      Mesh red;
      quad(red, -.45f, -.45f, .45f, .45f, 0, 0, {.96f, .03f, .03f}, Paint);
      s.add(std::move(red));
      uploadAll(s);
      Frame f = night;
      f.dynamic = {{1, {-1, 1.5f, -8}}};
      taaC.resetTemporalHistory();
      for (int i = 0; i < 8; ++i) {
        f.time = i / 30.f;
        draw(taaC, small, f);
      }
      f.dynamic[0].p.x = 1;
      f.time += 1 / 30.f;
      Image moved = draw(taaC, small, f), expected = fresh(taaC, small, f);
      int ghost = maxDiff(moved, expected, {132, 86, 140, 94});
      std::printf("night dynamic disocclusion old-location max delta=%d\n", ghost);
      check(ghost <= 5, "night dynamic disocclusion ghost");
    }

    // 5. Quantify the per-vertex 18 m boundary on a receding wall from 8 to
    // 60 m. Stationary camera, last cycle mean frame change beyond 18 m.
    for (bool farFirst : {false, true}) {
      Scene s = backdrop();
      Mesh wall;
      // One lit Glass quad, uv in metres along the wall, crossing 18 m.
      quad(wall, -3, 3.2f, -3, 30, -8, -60, barColour(Glass), Glass, 0, 52, 26.8f, 0, farFirst);
      s.objects.push_back({s.add(std::move(wall))});
      uploadAll(s);
      // Screen columns of the wall between about 18 and 60 m.
      Box farPart{60, 10, 140, 88};
      double c = flicker(taaC, small, night, 0, farPart), b = flicker(taaB, small, night, 0, farPart);
      double cm = flicker(taaC, small, night, sub, farPart), bm = flicker(taaB, small, night, sub, farPart);
      save(draw(taaC, small, night), W, H, out + (farFirst ? "/wall-far-first.png" : "/wall-near-first.png"));
      std::printf("receding Glass wall 8-60 m, provoking vertex %s: frame change stationary current=%.3f base=%.3f, drift current=%.3f base=%.3f\n",
                  farFirst ? "far" : "near", c, b, cm, bm);
      // Per-vertex jitter with a provoking-vertex class left the jittered far
      // end of a near-provoked triangle unaccumulated (1.25 stationary).
      if (!farFirst)
        check(c <= b && cm <= bm, "a near-provoked pane triangle crossing 18 m flickers");
    }

    std::printf(failures ? "pane history: %d failure(s)\n" : "pane history: all checks passed\n", failures);
    return failures ? 10 : 0;
  }
}
