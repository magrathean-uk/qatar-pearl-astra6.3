// Real map/world, real cockpit and traffic, offscreen only. No app is launched.
#include "Map.hpp"
#include "Motion.hpp"
#include "RenderScene.hpp"
#include "Renderer.hpp"
#include "Vehicles.hpp"
#include "World.hpp"
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace pearl;
using namespace pearl::render;
static std::vector<uint8_t> pixels(id<MTLTexture> t) {
  std::vector<uint8_t> p(t.width * t.height * 4);
  [t getBytes:p.data()
      bytesPerRow:t.width * 4
       fromRegion:MTLRegionMake2D(0, 0, t.width, t.height)
      mipmapLevel:0];
  return p;
}
// Same per-pixel threshold as native-rearview.mm.
static bool differs(const std::vector<uint8_t> &a,
                    const std::vector<uint8_t> &b, size_t pixel) {
  int delta = 0;
  for (size_t c = 0; c < 3; ++c)
    delta += std::abs(int(a[pixel * 4 + c]) - int(b[pixel * 4 + c]));
  return delta > 12;
}
static double brightness(const std::vector<uint8_t> &p) {
  double sum = 0;
  for (size_t k = 0; k < p.size(); k += 4)
    sum += .0722 * p[k] + .7152 * p[k + 1] + .2126 * p[k + 2];
  return sum / double(p.size() / 4);
}
static void save(id<MTLTexture> t, const std::string &path) {
  auto p = pixels(t);
  auto cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  auto ctx =
      CGBitmapContextCreate(p.data(), t.width, t.height, 8, t.width * 4, cs,
                            uint32_t(kCGBitmapByteOrder32Little) |
                                uint32_t(kCGImageAlphaPremultipliedFirst));
  auto im = CGBitmapContextCreateImage(ctx);
  NSURL *url =
      [NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]];
  auto dst = CGImageDestinationCreateWithURL((__bridge CFURLRef)url,
                                             CFSTR("public.png"), 1, nullptr);
  if (!im || !dst)
    std::exit(4);
  CGImageDestinationAddImage(dst, im, nullptr);
  if (!CGImageDestinationFinalize(dst))
    std::exit(5);
  CFRelease(dst);
  CGImageRelease(im);
  CGContextRelease(ctx);
  CGColorSpaceRelease(cs);
}
int main(int argc, char **argv) {
  @autoreleasepool {
    if (argc != 4)
      return 2;
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    if (!device)
      return 3;
    MapData map = loadMap(argv[2]);
    if (map.ways.empty())
      return 4;
    Scene scene;
    Fleet fleet;
    buildTerrain(scene, map);
    buildRoads(scene, map);
    const size_t firstBuilding = scene.objects.size();
    buildDistricts(scene, map);
    buildLandmarks(scene, map);
    const size_t lastBuilding = scene.objects.size();
    buildLandscape(scene, map);
    buildSigns(scene, map);
    buildStreetLife(scene, map);
    buildVehicles(scene, fleet);
    Motion motion;
    motion.init(map);
    motion.setRoadBarriers(scene.barriers);
    motion.reset({-389, 0, -744}, 11.5f * 3.14159265f / 180.f);
    buildParked(scene, fleet, motion.parked());
    size_t nv = 0, ni = 0;
    for (const auto &m : scene.meshes) {
      nv += m.v.size();
      ni += m.i.size();
    }
    std::printf(
        "city meshes=%zu instances=%zu vertices=%zu indices=%zu traffic=%zu\n",
        scene.meshes.size(), scene.objects.size(), nv, ni,
        motion.traffic().size());
    Pose player = motion.player();
    Basis basis = rotation(player.yaw, player.pitch, player.roll);
    auto mirrors = mirrorGeometry(scene.meshes[fleet.cabin]);
    if (!mirrors[0].present)
      return 5;
    Frame f;
    f.camera.p = player.p + basis * Vec3{-.365f, 1.635f, .08f};
    Vec3 target = player.p + basis * mirrors[0].centre;
    Vec3 direction = target - f.camera.p;
    f.camera.yaw = std::atan2(direction.x, -direction.z);
    f.camera.pitch =
        std::atan2(direction.y, std::hypot(direction.x, direction.z));
    f.camera.fov = .94f;
    auto traffic = motion.traffic();
    TrafficCar car;
    car.id = 0x7fffffff;
    car.style = 1;
    car.pose = player;
    car.pose.p -= forward(player.yaw) * 12.f;
    traffic.push_back(car);
    vehicles::drawVehicles(f, fleet, player, traffic, true,
                           vehicles::groundOf(motion));
    animateStreetLife(f, f.camera, 0);
    auto td = [MTLTextureDescriptor
        texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB
                                     width:1280
                                    height:720
                                 mipmapped:NO];
    td.storageMode = MTLStorageModeShared;
    td.usage = MTLTextureUsageRenderTarget;
    id<MTLTexture> image = [device newTextureWithDescriptor:td];
    if (!image)
      return 6;
    setenv("PEARL_TAA", "0", 1);
    unsetenv("PEARL_MIRRORS");
    Renderer renderer;
    if (!renderer.init(device, MTLPixelFormatBGRA8Unorm_sRGB, argv[1]))
      return 7;
    renderer.upload(scene);
    auto sample = [&](bool enabled) {
      if (enabled)
        unsetenv("PEARL_MIRRORS");
      else
        setenv("PEARL_MIRRORS", "0", 1);
      auto begin = std::chrono::steady_clock::now();
      auto cb = renderer.draw(image, f);
      double cpu = std::chrono::duration<double, std::milli>(
                       std::chrono::steady_clock::now() - begin)
                       .count();
      if (!cb)
        std::exit(8);
      [cb waitUntilCompleted];
      if (cb.status != MTLCommandBufferStatusCompleted) {
        NSLog(@"%@", cb.error);
        std::exit(9);
      }
      return std::pair<double, double>{1000 * (cb.GPUEndTime - cb.GPUStartTime),
                                       cpu};
    };
    for (int i = 0; i < 4; ++i) {
      sample(false);
      sample(true);
    }
    std::vector<double> on, off, onCPU, offCPU, gpuDelta, cpuDelta;
    for (int i = 0; i < 20; ++i) {
      f.time = i / 30.f;
      if (i % 2) {
        auto a = sample(true), b = sample(false);
        on.push_back(a.first);
        onCPU.push_back(a.second);
        off.push_back(b.first);
        offCPU.push_back(b.second);
      } else {
        auto a = sample(false), b = sample(true);
        off.push_back(a.first);
        offCPU.push_back(a.second);
        on.push_back(b.first);
        onCPU.push_back(b.second);
      }
      gpuDelta.push_back(on.back() - off.back());
      cpuDelta.push_back(onCPU.back() - offCPU.back());
    }
    sample(false);
    const auto chrome = pixels(image);
    save(image, std::string(argv[3]) + "/city-mirror-off.png");
    sample(true);
    const auto city = pixels(image);
    save(image, std::string(argv[3]) + "/city-mirror-on.png");
    // The same frame without the buildings must look different.
    scene.objects.erase(scene.objects.begin() + ptrdiff_t(firstBuilding),
                        scene.objects.begin() + ptrdiff_t(lastBuilding));
    renderer.upload(scene);
    sample(true);
    const auto cleared = pixels(image);
    // Screen boxes of the mirror faces, with room for filtering at the rim.
    std::vector<uint8_t> glass(1280 * 720);
    const View view(f, 1280, 720);
    for (const Instance &cabin : f.dynamic) {
      if (cabin.mesh != fleet.cabin)
        continue;
      const Basis pose = rotation(cabin.yaw, cabin.pitch, cabin.roll);
      for (const auto &mirror : mirrors) {
        float x0 = 1280, x1 = 0, y0 = 720, y1 = 0;
        for (Vec3 vertex : mirror.vertices) {
          const Vec3 q = cabin.p + pose * vertex - view.eye;
          const float depth = dot(q, view.front);
          if (depth <= nearPlane)
            continue;
          const float x = 640 * (1 + dot(q, view.rightAxis) /
                                         (depth * view.data.right.w));
          const float y =
              360 * (1 - dot(q, view.upAxis) / (depth * view.data.up.w));
          x0 = std::min(x0, x);
          x1 = std::max(x1, x);
          y0 = std::min(y0, y);
          y1 = std::max(y1, y);
        }
        for (int y = int(std::max(0.f, y0 - 40)); y < std::min(720.f, y1 + 40);
             ++y)
          for (int x = int(std::max(0.f, x0 - 40));
               x < std::min(1280.f, x1 + 40); ++x)
            glass[size_t(y) * 1280 + size_t(x)] = 1;
      }
    }
    unsigned inside = 0, outside = 0, buildings = 0;
    for (size_t i = 0; i < glass.size(); ++i) {
      if (differs(city, chrome, i))
        ++(glass[i] ? inside : outside);
      buildings += differs(city, cleared, i);
    }
    const double light[] = {brightness(chrome), brightness(city)};
    std::printf("city mirror changed_pixels inside=%u outside=%u, buildings "
                "changed_pixels=%u, brightness off=%.1f on=%.1f\n",
                inside, outside, buildings, light[0], light[1]);
    std::sort(on.begin(), on.end());
    std::sort(off.begin(), off.end());
    std::sort(onCPU.begin(), onCPU.end());
    std::sort(offCPU.begin(), offCPU.end());
    std::sort(gpuDelta.begin(), gpuDelta.end());
    std::sort(cpuDelta.begin(), cpuDelta.end());
    std::printf("city 1280x720 GPU p50 off=%.3f ms on=%.3f ms delta=%.3f ms\n",
                off[10], on[10], on[10] - off[10]);
    std::printf(
        "city 1280x720 GPU p95 off=%.3f ms on=%.3f ms (20 paired frames)\n",
        off[18], on[18]);
    std::printf("city CPU submit p50 off=%.3f ms on=%.3f ms delta=%.3f ms\n",
                offCPU[10], onCPU[10], onCPU[10] - offCPU[10]);
    std::printf("paired mirror-on minus off p50 GPU=%.3f ms CPU=%.3f ms\n",
                gpuDelta[10], cpuDelta[10]);
    if (inside < 1000) {
      std::puts("FAIL the mirror does not show the city");
      return 10;
    }
    if (outside > glass.size() / 1000) {
      std::puts("FAIL the mirror pass changed the rest of the picture");
      return 11;
    }
    for (double mean : light)
      if (!(mean > 20 && mean < 235)) {
        std::puts("FAIL implausible brightness");
        return 12;
      }
    if (buildings < 2000) {
      std::puts("FAIL no buildings in the picture");
      return 13;
    }
    return 0;
  }
}
