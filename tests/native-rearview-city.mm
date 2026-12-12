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
static void save(id<MTLTexture> t, const std::string &path) {
  std::vector<uint8_t> p(t.width * t.height * 4);
  [t getBytes:p.data()
      bytesPerRow:t.width * 4
       fromRegion:MTLRegionMake2D(0, 0, t.width, t.height)
      mipmapLevel:0];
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
    buildDistricts(scene, map);
    buildLandmarks(scene, map);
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
    drawVehicles(f, fleet, player, traffic, true);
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
    save(image, std::string(argv[3]) + "/city-mirror-off.png");
    sample(true);
    save(image, std::string(argv[3]) + "/city-mirror-on.png");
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
    return 0;
  }
}
