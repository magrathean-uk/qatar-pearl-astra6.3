// Focused, low-resolution real-Metal temporal fixture. No app/world generation.
#include "Renderer.hpp"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace pearl;
namespace {
constexpr auto format = MTLPixelFormatBGRA8Unorm_sRGB;
id<MTLTexture> target(id<MTLDevice> device, unsigned w, unsigned h) {
  auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
                                                              width:w
                                                             height:h
                                                          mipmapped:NO];
  d.storageMode = MTLStorageModeShared;
  d.usage = MTLTextureUsageRenderTarget;
  return [device newTextureWithDescriptor:d];
}
void drawTestFrame(Renderer &r, id<MTLTexture> t, const Frame &f) {
  id<MTLCommandBuffer> cb = r.draw(t, f);
  if (!cb) {
    std::fprintf(stderr, "draw failed\n");
    std::exit(2);
  }
  [cb waitUntilCompleted];
  if (cb.status != MTLCommandBufferStatusCompleted) {
    NSLog(@"%@", cb.error);
    std::exit(3);
  }
}
std::vector<uint8_t> pixels(id<MTLTexture> t) {
  std::vector<uint8_t> p(t.width * t.height * 4);
  [t getBytes:p.data()
      bytesPerRow:t.width * 4
       fromRegion:MTLRegionMake2D(0, 0, t.width, t.height)
      mipmapLevel:0];
  return p;
}
void save(id<MTLTexture> t, const std::string &path) {
  auto p = pixels(t);
  auto cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  auto ctx =
      CGBitmapContextCreate(p.data(), t.width, t.height, 8, t.width * 4, cs,
                            uint32_t(kCGBitmapByteOrder32Little) |
                                uint32_t(kCGImageAlphaPremultipliedFirst));
  auto image = CGBitmapContextCreateImage(ctx);
  NSURL *url =
      [NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]];
  auto dst = CGImageDestinationCreateWithURL((__bridge CFURLRef)url,
                                             CFSTR("public.png"), 1, nullptr);
  if (!dst || !image)
    std::exit(4);
  CGImageDestinationAddImage(dst, image, nullptr);
  if (!CGImageDestinationFinalize(dst))
    std::exit(5);
  CFRelease(dst);
  CGImageRelease(image);
  CGContextRelease(ctx);
  CGColorSpaceRelease(cs);
}
void quad(Mesh &m, float x0, float y0, float x1, float y1, float z, Color c,
          Material mat) {
  uint32_t i = uint32_t(m.v.size());
  m.v.push_back({{x0, y0, z}, {0, 0, 1}, 0, 1, c, mat});
  m.v.push_back({{x1, y0, z}, {0, 0, 1}, 1, 1, c, mat});
  m.v.push_back({{x1, y1, z}, {0, 0, 1}, 1, 0, c, mat});
  m.v.push_back({{x0, y1, z}, {0, 0, 1}, 0, 0, c, mat});
  for (uint32_t k : {0, 1, 2, 0, 2, 3})
    m.i.push_back(i + k);
}
Scene fixture() {
  Scene s;
  Mesh background;
  quad(background, -12, -5, 12, 8, -30, {.11f, .12f, .13f}, Stucco);
  s.objects.push_back({s.add(std::move(background))});
  Mesh rails;
  for (int i = -30; i <= 30; ++i) {
    float x = i * .16f;
    quad(rails, x, 0, x + .047f, 3, -20, {.92f, .91f, .88f}, Stone);
  }
  for (int j = 0; j < 6; ++j) {
    float y = .3f + j * .46f;
    quad(rails, -5, y, 5, y + .045f, -20, {.9f, .86f, .8f}, Stone);
  }
  s.objects.push_back({s.add(std::move(rails))});
  Mesh moving;
  quad(moving, -.45f, -.45f, .45f, .45f, 0, {.96f, .03f, .03f}, Paint);
  s.add(std::move(moving));
  return s;
}
float srgb(float x) {
  return x <= .04045f ? x / 12.92f : std::pow((x + .055f) / 1.055f, 2.4f);
}
float toSrgb(float x) {
  return x <= .0031308f ? 12.92f * x : 1.055f * std::pow(x, 1 / 2.4f) - .055f;
}
int difference(const std::vector<uint8_t> &a, const std::vector<uint8_t> &b) {
  int max = 0;
  for (size_t i = 0; i < a.size(); ++i)
    max = std::max(max, std::abs(int(a[i]) - int(b[i])));
  return max;
}
} // namespace
int main(int argc, char **argv) {
  @autoreleasepool {
    if (argc != 3)
      return 1;
    id<MTLDevice> d = MTLCreateSystemDefaultDevice();
    if (!d)
      return 2;
    auto scene = fixture();
    Frame f;
    f.camera = {{0, 1.5f, 0}, 0, 0, 0, .94f};
    setenv("PEARL_TAA", "0", 1);
    Renderer fx;
    if (!fx.init(d, format, argv[1]))
      return 3;
    fx.upload(scene);
    unsetenv("PEARL_TAA");
    Renderer taa;
    if (!taa.init(d, format, argv[1]))
      return 4;
    taa.upload(scene);
    auto small = target(d, 320, 180), large = target(d, 1280, 720);
    if (!small || !large)
      return 5;
    for (int i = 0; i < 8; ++i) {
      f.time = i / 30.f;
      f.camera.p.x = i * .002f;
      drawTestFrame(taa, small, f);
    }
    auto t = pixels(small);
    save(small, std::string(argv[2]) + "/taa.png");
    drawTestFrame(fx, small, f);
    auto a = pixels(small);
    save(small, std::string(argv[2]) + "/fxaa.png");
    drawTestFrame(fx, large, f);
    auto reference = pixels(large);
    save(large, std::string(argv[2]) + "/reference.png");
    double te = 0, fe = 0;
    size_t count = 0;
    for (int y = 55; y < 150; ++y)
      for (int x = 55; x < 265; ++x)
        for (int c = 0; c < 3; ++c) {
          float sum = 0;
          for (int yy = 0; yy < 4; ++yy)
            for (int xx = 0; xx < 4; ++xx)
              sum +=
                  srgb(reference[((y * 4 + yy) * 1280 + x * 4 + xx) * 4 + c] /
                       255.f);
          float ref = toSrgb(sum / 16.f) * 255.f;
          size_t i = (size_t(y) * 320 + x) * 4 + c;
          te += std::abs(t[i] - ref);
          fe += std::abs(a[i] - ref);
          ++count;
        }
    std::printf("static moving-camera reference MAE taa=%.3f fxaa=%.3f\n",
                te / count, fe / count);
    // Measure stationary cycle variation after the first complete sequence.
    taa.resetTemporalHistory();
    Frame stationary = f;
    std::vector<uint8_t> prior;
    double stationaryDelta = 0;
    size_t stationarySamples = 0;
    for (int frame = 0; frame < 16; ++frame) {
      stationary.time = frame / 30.f;
      drawTestFrame(taa, small, stationary);
      auto current = pixels(small);
      if (frame >= 8 && !prior.empty())
        for (int y = 55; y < 150; ++y)
          for (int x = 55; x < 265; ++x)
            for (int c = 0; c < 3; ++c) {
              auto k = (size_t(y) * 320 + x) * 4 + c;
              stationaryDelta += std::abs(int(current[k]) - int(prior[k]));
              ++stationarySamples;
            }
      prior = std::move(current);
    }
    std::printf("stationary last-cycle mean RGB change=%.3f/255\n",
                stationaryDelta / stationarySamples);
    if (!stationarySamples || stationaryDelta / stationarySamples > 2.0)
      return 16;
    // Explicit reset and warm-up must produce identical stills after unrelated
    // history.
    Frame still = f;
    taa.resetTemporalHistory();
    for (int i = 0; i < 8; ++i)
      drawTestFrame(taa, small, still);
    auto first = pixels(small);
    Frame cut = still;
    cut.camera.p = {20, 1.5f, 0};
    cut.time += 1;
    drawTestFrame(taa, small, cut);
    taa.resetTemporalHistory();
    for (int i = 0; i < 8; ++i)
      drawTestFrame(taa, small, still);
    auto repeat = pixels(small);
    int repeatDiff = difference(first, repeat);
    std::printf("independent still max delta=%d\n", repeatDiff);
    if (repeatDiff)
      return 6;
    // Camera cuts must match the very first frame after an explicit history
    // reset.
    for (int i = 0; i < 8; ++i)
      drawTestFrame(taa, small, still);
    drawTestFrame(taa, small, cut);
    auto detected = pixels(small);
    taa.resetTemporalHistory();
    drawTestFrame(taa, small, cut);
    auto fresh = pixels(small);
    int cutDiff = difference(detected, fresh);
    std::printf("camera cut vs reset max delta=%d\n", cutDiff);
    if (cutDiff)
      return 7;
    // A short teleport at normal frame cadence is still a cut.
    taa.resetTemporalHistory();
    for (int i = 0; i < 8; ++i)
      drawTestFrame(taa, small, still);
    Frame shortCut = still;
    shortCut.camera.p.x += 2;
    shortCut.time += 1.f / 30.f;
    drawTestFrame(taa, small, shortCut);
    auto shortImage = pixels(small);
    taa.resetTemporalHistory();
    drawTestFrame(taa, small, shortCut);
    auto shortFresh = pixels(small);
    int shortDiff = difference(shortImage, shortFresh);
    std::printf("short teleport vs reset max delta=%d\n", shortDiff);
    if (shortDiff)
      return 14;
    // A rewind with an unchanged camera must also discard history.
    taa.resetTemporalHistory();
    Frame timed = still;
    timed.time = 5;
    for (int i = 0; i < 8; ++i) {
      timed.time += 1.f / 30.f;
      drawTestFrame(taa, small, timed);
    }
    timed.time = 1;
    drawTestFrame(taa, small, timed);
    auto rewind = pixels(small);
    taa.resetTemporalHistory();
    drawTestFrame(taa, small, timed);
    auto rewindFresh = pixels(small);
    int rewindDiff = difference(rewind, rewindFresh);
    std::printf("timeline rewind vs reset max delta=%d\n", rewindDiff);
    if (rewindDiff)
      return 10;
    // Resizing away and back must never reuse history at the old resolution.
    taa.resetTemporalHistory();
    for (int i = 0; i < 8; ++i)
      drawTestFrame(taa, small, still);
    auto other = target(d, 321, 181);
    drawTestFrame(taa, other, still);
    drawTestFrame(taa, small, still);
    auto resized = pixels(small);
    taa.resetTemporalHistory();
    drawTestFrame(taa, small, still);
    auto resizedFresh = pixels(small);
    int resizeDiff = difference(resized, resizedFresh);
    std::printf("resize vs reset max delta=%d\n", resizeDiff);
    if (resizeDiff)
      return 11;
    // The dynamic rectangle moves across a stationary backdrop. Interior pixels
    // at its old location must be exactly the current frame after disocclusion.
    Scene motionScene;
    Mesh wall;
    quad(wall, -12, -5, 12, 8, -30, {.15f, .15f, .15f}, Stucco);
    motionScene.objects.push_back({motionScene.add(std::move(wall))});
    Mesh red;
    quad(red, -.45f, -.45f, .45f, .45f, 0, {.96f, .03f, .03f}, Paint);
    motionScene.add(std::move(red));
    taa.upload(motionScene);
    taa.resetTemporalHistory();
    Frame motion = still;
    motion.dynamic = {{1, {-1, 1.5f, -8}}};
    for (int i = 0; i < 8; ++i) {
      motion.time = i / 30.f;
      drawTestFrame(taa, small, motion);
    }
    motion.dynamic[0].p.x = 1;
    motion.time += 1 / 30.f;
    drawTestFrame(taa, small, motion);
    auto moved = pixels(small);
    save(small, std::string(argv[2]) + "/moved.png");
    taa.resetTemporalHistory();
    drawTestFrame(taa, small, motion);
    auto expected = pixels(small);
    save(small, std::string(argv[2]) + "/expected.png");
    int ghost = 0;
    for (int y = 86; y < 94; ++y)
      for (int x = 132; x < 140; ++x)
        for (int c = 0; c < 3; ++c) {
          auto i = (y * 320 + x) * 4 + c;
          ghost = std::max(ghost, std::abs(int(moved[i]) - int(expected[i])));
        }
    std::printf("dynamic disocclusion old-location max delta=%d\n", ghost);
    if (ghost > 5)
      return 8;
    // A static sign has no temporal accumulation or projection jitter: its
    // interior must match the FXAA-only path at the same simulation state.
    Scene signScene;
    Mesh sign;
    quad(sign, -1, .5f, 1, 2.5f, -8, {.9f, .1f, .05f}, Sign);
    signScene.objects.push_back({signScene.add(std::move(sign))});
    taa.upload(signScene);
    fx.upload(signScene);
    Frame signFrame;
    signFrame.camera = {{0, 1.5f, 0}, 0, 0, 0, .94f};
    for (int i = 0; i < 8; ++i) {
      signFrame.time = i / 30.f;
      drawTestFrame(taa, small, signFrame);
    }
    auto signTemporal = pixels(small);
    drawTestFrame(fx, small, signFrame);
    auto signSpatial = pixels(small);
    int signDiff = 0;
    for (int y = 85; y < 95; ++y)
      for (int x = 155; x < 165; ++x)
        for (int c = 0; c < 3; ++c) {
          auto index = (y * 320 + x) * 4 + c;
          signDiff = std::max(signDiff, std::abs(int(signTemporal[index]) -
                                                 int(signSpatial[index])));
        }
    std::printf("sign interior TAA vs FXAA max delta=%d\n", signDiff);
    if (signDiff > 2)
      return 15;
    // Short gated synthetic 1080p timing; not a substitute for the city run.
    if (!std::getenv("PEARL_TEMPORAL_QUICK")) {
      taa.upload(scene);
      fx.upload(scene);
      auto full = target(d, 1920, 1080);
      Frame timing = still;
      timing.time = 0;
      auto timingSample = [&](Renderer &renderer) {
        auto cb = renderer.draw(full, timing);
        if (!cb)
          std::exit(12);
        [cb waitUntilCompleted];
        if (cb.status != MTLCommandBufferStatusCompleted)
          std::exit(13);
        return 1000 * (cb.GPUEndTime - cb.GPUStartTime);
      };
      for (int i = 0; i < 8; ++i) {
        timing.time += 1.f / 30.f;
        timing.camera.p.x += .002f;
        timingSample(fx);
        timingSample(taa);
      }
      std::vector<double> fTimes, tTimes;
      for (int i = 0; i < 20; ++i) {
        timing.time += 1.f / 30.f;
        timing.camera.p.x += .002f;
        if (i % 2) {
          tTimes.push_back(timingSample(taa));
          fTimes.push_back(timingSample(fx));
        } else {
          fTimes.push_back(timingSample(fx));
          tTimes.push_back(timingSample(taa));
        }
      }
      std::sort(fTimes.begin(), fTimes.end());
      std::sort(tTimes.begin(), tTimes.end());
      std::printf(
          "synthetic 1080p GPU median fxaa=%.3f ms taa=%.3f ms delta=%.3f ms\n",
          fTimes[10], tTimes[10], tTimes[10] - fTimes[10]);
      std::printf(
          "synthetic 1080p GPU p95 fxaa=%.3f ms taa=%.3f ms (20 frames)\n",
          fTimes[18], tTimes[18]);
    }
    if (!(te < fe)) {
      std::fprintf(stderr, "temporal reference error did not improve\n");
      return 9;
    }
    return 0;
  }
}
