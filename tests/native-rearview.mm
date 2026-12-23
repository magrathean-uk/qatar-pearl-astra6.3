// Real cockpit mesh, small synthetic rear scene, real Metal renderer.
#include "RenderScene.hpp"
#include "Renderer.hpp"
#include "Vehicles.hpp"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace pearl;
using namespace pearl::render;
namespace {
constexpr auto format = MTLPixelFormatBGRA8Unorm_sRGB;
id<MTLTexture> target(id<MTLDevice> d) {
  auto td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
                                                               width:640
                                                              height:360
                                                           mipmapped:NO];
  td.storageMode = MTLStorageModeShared;
  td.usage = MTLTextureUsageRenderTarget;
  return [d newTextureWithDescriptor:td];
}
id<MTLCommandBuffer> draw(Renderer &r, id<MTLTexture> target, const Frame &f) {
  auto cb = r.draw(target, f);
  if (!cb)
    std::exit(2);
  [cb waitUntilCompleted];
  if (cb.status != MTLCommandBufferStatusCompleted) {
    NSLog(@"%@", cb.error);
    std::exit(3);
  }
  return cb;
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
Mesh panel(float x0, float x1, Color c) {
  Mesh m;
  m.v = {{{x0, -1, 11}, {0, 0, -1}, 0, 1, c, Stucco},
         {{x1, -1, 11}, {0, 0, -1}, 1, 1, c, Stucco},
         {{x1, 4, 11}, {0, 0, -1}, 1, 0, c, Stucco},
         {{x0, 4, 11}, {0, 0, -1}, 0, 0, c, Stucco}};
  m.i = {0, 1, 2, 0, 2, 3};
  return m;
}
Frame cameraFrame(const Fleet &fleet, const MirrorLocal &mirror, float carX) {
  Frame f;
  f.camera.p = {-.365f, 1.635f, .08f};
  Vec3 d = mirror.centre - f.camera.p;
  f.camera.yaw = std::atan2(d.x, -d.z);
  f.camera.pitch = std::atan2(d.y, std::hypot(d.x, d.z));
  f.camera.fov = .94f;
  Pose player;
  TrafficCar car;
  car.id = 8;
  car.style = 1;
  car.pose.p = {carX, 0, 7};
  car.pose.yaw = 3.14159265f;
  vehicles::drawVehicles(f, fleet, player, {car}, true,
                         vehicles::WheelGround{});
  return f;
}
} // namespace
int main(int argc, char **argv) {
  @autoreleasepool {
    if (argc != 3)
      return 1;
    auto d = MTLCreateSystemDefaultDevice();
    if (!d)
      return 2;
    Scene scene;
    Fleet fleet;
    buildVehicles(scene, fleet);
    auto red = scene.add(panel(-9, 0, {.8f, .03f, .03f}));
    auto blue = scene.add(panel(0, 9, {.03f, .03f, .8f}));
    scene.objects.push_back({red});
    scene.objects.push_back({blue});
    auto faces = mirrorGeometry(scene.meshes[fleet.cabin]);
    for (const auto &face : faces)
      if (!face.present)
        return 6;
    setenv("PEARL_TAA", "0", 1);
    unsetenv("PEARL_MIRRORS");
    Renderer enabled;
    if (!enabled.init(d, format, argv[1]))
      return 7;
    enabled.upload(scene);
    setenv("PEARL_MIRRORS", "0", 1);
    Renderer disabled;
    if (!disabled.init(d, format, argv[1]))
      return 8;
    disabled.upload(scene);
    unsetenv("PEARL_MIRRORS");
    unsetenv("PEARL_TAA");
    id<MTLTexture> image = target(d);
    std::vector<uint8_t> leftReference;
    for (int i = 0; i < 3; ++i) {
      auto f = cameraFrame(fleet, faces[i], 0);
      draw(enabled, image, f);
      auto active = pixels(image);
      save(image,
           std::string(argv[2]) + "/mirror-" + std::to_string(i) + ".png");
      draw(disabled, image, f);
      auto fallback = pixels(image);
      unsigned changed = 0;
      for (int y = 155; y < 205; ++y)
        for (int x = 275; x < 365; ++x) {
          size_t k = (size_t(y) * 640 + x) * 4;
          int delta = 0;
          for (int c = 0; c < 3; ++c)
            delta += std::abs(int(active[k + c]) - int(fallback[k + c]));
          changed += delta > 12;
        }
      std::printf("mirror %d active-vs-chrome changed_pixels=%u\n", i, changed);
      if (changed < 50)
        return 9;
      unsigned outside = 0;
      for (int y = 0; y < 360; ++y)
        for (int x = 0; x < 640; ++x) {
          if (x >= 220 && x < 420 && y >= 120 && y < 240)
            continue;
          size_t k = (size_t(y) * 640 + x) * 4;
          int delta = 0;
          for (int c = 0; c < 3; ++c)
            delta += std::abs(int(active[k + c]) - int(fallback[k + c]));
          outside += delta > 12;
        }
      std::printf("mirror %d outside-region changed_pixels=%u\n", i, outside);
      if (outside)
        return 16;
      double redX = 0, blueX = 0;
      unsigned reds = 0, blues = 0;
      for (int y = 155; y < 205; ++y)
        for (int x = 275; x < 365; ++x) {
          auto k = (size_t(y) * 640 + x) * 4;
          int b = active[k], r = active[k + 2];
          if (r > 100 && r > b * 1.5) {
            redX += x;
            ++reds;
          }
          if (b > 100 && b > r * 1.5) {
            blueX += x;
            ++blues;
          }
        }
      std::printf("mirror %d orientation red=%u blue=%u redX=%.1f blueX=%.1f\n",
                  i, reds, blues, reds ? redX / reds : 0,
                  blues ? blueX / blues : 0);
      if (reds < 5 || blues < 5 || redX / reds >= blueX / blues)
        return 11;
      if (i == 0)
        leftReference = std::move(active);
    }
    Frame straight;
    straight.camera.p = {-.365f, 1.635f, .08f};
    straight.camera.pitch = -.0135f;
    straight.camera.fov = .94f;
    Pose driver;
    vehicles::drawVehicles(straight, fleet, driver, {}, true,
                           vehicles::WheelGround{});
    std::vector<std::array<MirrorLocal, 3>> metadata(scene.meshes.size());
    metadata[fleet.cabin] = faces;
    std::vector<MirrorOcclusion> occlusion(scene.meshes.size());
    occlusion[fleet.cabin].build(scene.meshes[fleet.cabin]);
    View straightView(straight, 640, 360);
    auto defaultMask =
        findCabinMirrors(straight, straightView, metadata, occlusion);
    draw(enabled, image, straight);
    auto forwardActive = pixels(image);
    save(image, std::string(argv[2]) + "/forward.png");
    draw(disabled, image, straight);
    auto forwardFallback = pixels(image);
    unsigned forwardChanged = 0;
    for (size_t k = 0; k < forwardActive.size(); k += 4) {
      int delta = 0;
      for (int c = 0; c < 3; ++c)
        delta +=
            std::abs(int(forwardActive[k + c]) - int(forwardFallback[k + c]));
      forwardChanged += delta > 12;
    }
    std::printf("forward mask=%u changed_pixels=%u\n", defaultMask.visible,
                forwardChanged);
    if (!defaultMask.visible && forwardChanged)
      return 12;
    auto left = cameraFrame(fleet, faces[0], -2.0f);
    draw(enabled, image, left);
    auto moved = pixels(image);
    unsigned trafficChanged = 0;
    for (int y = 155; y < 205; ++y)
      for (int x = 275; x < 365; ++x) {
        size_t k = (size_t(y) * 640 + x) * 4;
        int delta = 0;
        for (int c = 0; c < 3; ++c)
          delta += std::abs(int(moved[k + c]) - int(leftReference[k + c]));
        trafficChanged += delta > 12;
      }
    std::printf("mirror moving traffic changed_pixels=%u\n", trafficChanged);
    if (trafficChanged < 10)
      return 10;
    // Chase mode has no cabin mesh, so the entire output remains identical.
    Frame chase;
    chase.camera.p = {0, 3, 8};
    chase.camera.fov = .94f;
    Pose chasePlayer;
    vehicles::drawVehicles(chase, fleet, chasePlayer, {}, false,
                           vehicles::WheelGround{});
    draw(enabled, image, chase);
    auto chaseOn = pixels(image);
    draw(disabled, image, chase);
    auto chaseOff = pixels(image);
    if (chaseOn != chaseOff)
      return 13;
    std::puts("chase active-vs-disabled identical");
    // Mirror pixels are explicitly non-temporal: changing traffic must not
    // leave history in the glass at a fixed camera.
    Renderer temporal;
    if (!temporal.init(d, format, argv[1]))
      return 14;
    temporal.upload(scene);
    Frame before = cameraFrame(fleet, faces[0], 0);
    for (int i = 0; i < 8; ++i) {
      before.time = i / 30.f;
      draw(temporal, image, before);
    }
    Frame after = cameraFrame(fleet, faces[0], -2);
    after.time = 8 / 30.f;
    draw(temporal, image, after);
    auto history = pixels(image);
    temporal.resetTemporalHistory();
    draw(temporal, image, after);
    auto fresh = pixels(image);
    int trail = 0;
    for (int y = 176; y < 184; ++y)
      for (int x = 316; x < 324; ++x)
        for (int c = 0; c < 3; ++c) {
          auto k = (size_t(y) * 640 + x) * 4 + c;
          trail = std::max(trail, std::abs(int(history[k]) - int(fresh[k])));
        }
    std::printf("mirror TAA traffic-change interior max delta=%d\n", trail);
    if (trail > 2)
      return 15;
    // Alternating tiny synthetic scene timing is only a smoke measurement.
    auto f = cameraFrame(fleet, faces[0], 0);
    std::vector<double> on, off;
    for (int i = 0; i < 12; ++i) {
      f.time = i / 30.f;
      auto a = draw(i % 2 ? enabled : disabled, image, f);
      auto b = draw(i % 2 ? disabled : enabled, image, f);
      if (i >= 2) {
        auto first = 1000 * (a.GPUEndTime - a.GPUStartTime),
             second = 1000 * (b.GPUEndTime - b.GPUStartTime);
        on.push_back(i % 2 ? first : second);
        off.push_back(i % 2 ? second : first);
      }
    }
    std::sort(on.begin(), on.end());
    std::sort(off.begin(), off.end());
    std::printf("synthetic 640x360 GPU median mirrors_on=%.3f ms off=%.3f ms "
                "delta=%.3f ms\n",
                on[on.size() / 2], off[off.size() / 2],
                on[on.size() / 2] - off[off.size() / 2]);
    return 0;
  }
}
