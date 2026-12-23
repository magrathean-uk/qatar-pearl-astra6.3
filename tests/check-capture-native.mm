// Link only into the capture integration test: a tiny world and renderer let
// the real application, motion clock and capture paths run without the city.
#include "Renderer.hpp"
#include "World.hpp"
#include "Vehicles.hpp"
#include "WorldObstacles.hpp"
#include "WorldBuild.hpp"
#import <Metal/Metal.h>
#include <cassert>
#include <memory>
namespace pearl {
const std::vector<LandscapeSolid>& landscapeSolids() {
  static const std::vector<LandscapeSolid> objects = {{{8,0,20},0.15f,LandscapeSolidKind::Lamp}};
  return objects;
}
namespace signs {
std::vector<Placement> planSigns(const MapData &, const RoadFootprint *) { return {}; }
Stats buildSignsStats(Scene &, const std::vector<Placement> &) { return {}; }
std::vector<Obstacle> obstacles(const std::vector<Placement>&) { return {}; }
} // namespace signs
namespace vehicles {
void setPlayerBraking(bool) {}
} // namespace vehicles
MapData loadMap(const std::string &) {
  Way road;
  road.tags["highway"] = "residential";
  road.pts = {{0, 0, 100}, {0, 0, -1000}};
  MapData m;
  m.ways.push_back(road);
  return m;
}
// The app builds through src/WorldBuild.hpp. This road has no drawn carriageway, so the mapped lanes decide.
struct RoadFootprint::Impl {};
RoadFootprint::RoadFootprint(const MapData &) {}
RoadFootprint::~RoadFootprint() = default;
bool RoadFootprint::onCarriageway(float, float, float) const { return false; }
namespace streetlife {
Stats buildLayer(Scene &, const MapData &, const RoadFootprint &) { return {}; }
} // namespace streetlife
void buildTerrainOn(Scene &s, const MapData &, const RoadFootprint &) {
  Mesh m;
  m.v.push_back({});
  m.i = {0, 0, 0};
  auto id = s.add(std::move(m));
  s.objects.push_back({id});
}
void buildRoads(Scene &, const MapData &) {}
void buildDistricts(Scene &, const MapData &) {}
void buildLandmarks(Scene &, const MapData &) {}
void buildLandscape(Scene &, const MapData &) {}
void buildVehicles(Scene &, Fleet &) {}
void buildParked(Scene &, const Fleet &, const std::vector<TrafficCar> &) {}
void vehicles::drawVehicles(Frame &, const Fleet &, const Pose &,
                            const std::vector<TrafficCar> &, bool, const vehicles::WheelGround &ground) {
  assert(ground.height && ground.ctx);
}
void animateStreetLife(Frame &, const Camera &, float) {}
struct Renderer::Impl {
  id<MTLCommandQueue> queue;
  unsigned draws = 0;
};
Renderer::Renderer() = default;
Renderer::~Renderer() = default;
bool Renderer::init(id<MTLDevice> d, MTLPixelFormat, const std::string &) {
  impl = std::make_unique<Impl>();
  impl->queue = [d newCommandQueue];
  return impl->queue != nil;
}
bool Renderer::upload(const Scene &) { return true; }
void Renderer::resetTemporalHistory() { impl->draws = 0; }
unsigned Renderer::temporalWarmupFrames() const { return 3; }
id<MTLCommandBuffer> Renderer::draw(id<MTLTexture> target, const Frame &f,
                                    id<CAMetalDrawable>) {
  ++impl->draws;
  std::fprintf(stderr, "mock temporal draw %u\n", impl->draws);
  auto cmd = [impl->queue commandBuffer];
  auto pass = [MTLRenderPassDescriptor renderPassDescriptor];
  pass.colorAttachments[0].texture = target;
  pass.colorAttachments[0].loadAction = MTLLoadActionClear;
  pass.colorAttachments[0].storeAction = MTLStoreActionStore;
  pass.colorAttachments[0].clearColor = MTLClearColorMake(
      f.camera.fov / 2.f, std::fmod(std::abs(f.camera.p.z) * .01f, 1.f),
      std::fmod(f.time * .1f, 1.f), 1);
  auto enc = [cmd renderCommandEncoderWithDescriptor:pass];
  [enc endEncoding];
  [cmd commit];
  return cmd;
}
} // namespace pearl
