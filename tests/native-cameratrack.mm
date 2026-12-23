// Native film camera check: the production App.mm (Engine, capture loop and
// Cocoa responder) with a tiny logging world and renderer. Not shipped.
#define main pearlApplicationMain
#include "../src/App.mm"
#undef main
#include <cassert>
#include <memory>

namespace pearl {
const std::vector<LandscapeSolid> &landscapeSolids() {
  static const std::vector<LandscapeSolid> none;
  return none;
}
namespace signs {
std::vector<Placement> planSigns(const MapData &, const RoadFootprint *) { return {}; }
Stats buildSignsStats(Scene &, const std::vector<Placement> &) { return {}; }
std::vector<Obstacle> obstacles(const std::vector<Placement> &) { return {}; }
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
  s.objects.push_back({s.add(std::move(m))});
}
void buildRoads(Scene &, const MapData &) {}
void buildDistricts(Scene &, const MapData &) {}
void buildLandmarks(Scene &, const MapData &) {}
void buildLandscape(Scene &, const MapData &) {}
void buildVehicles(Scene &, Fleet &) {}
void buildParked(Scene &, const Fleet &, const std::vector<TrafficCar> &) {}
void vehicles::drawVehicles(Frame &, const Fleet &, const Pose &player,
                            const std::vector<TrafficCar> &, bool cockpit, const vehicles::WheelGround &ground) {
  assert(ground.height && ground.ctx);
  std::fprintf(stderr, "mock vehicles hidden=%d cockpit=%d\n",
               player.p.x > 1e7f ? 1 : 0, cockpit ? 1 : 0);
}
void animateStreetLife(Frame &, const Camera &c, float) {
  std::fprintf(stderr, "mock streetlife x=%.4f z=%.4f\n", c.p.x, c.p.z);
}
struct Renderer::Impl {
  id<MTLCommandQueue> queue;
};
Renderer::Renderer() = default;
Renderer::~Renderer() = default;
bool Renderer::init(id<MTLDevice> d, MTLPixelFormat, const std::string &) {
  impl = std::make_unique<Impl>();
  impl->queue = [d newCommandQueue];
  return impl->queue != nil;
}
bool Renderer::upload(const Scene &) { return true; }
void Renderer::resetTemporalHistory() { std::fprintf(stderr, "mock reset\n"); }
unsigned Renderer::temporalWarmupFrames() const { return 3; }
id<MTLCommandBuffer> Renderer::draw(id<MTLTexture> target, const Frame &f,
                                    id<CAMetalDrawable>) {
  const Camera &c = f.camera;
  std::fprintf(stderr,
               "mock film draw x=%.4f y=%.4f z=%.4f yaw=%.4f pitch=%.4f "
               "roll=%.4f fov=%.4f sun=%.4f,%.4f,%.4f\n",
               c.p.x, c.p.y, c.p.z, c.yaw, c.pitch, c.roll, c.fov, f.sun.x,
               f.sun.y, f.sun.z);
  auto cmd = [impl->queue commandBuffer];
  auto pass = [MTLRenderPassDescriptor renderPassDescriptor];
  pass.colorAttachments[0].texture = target;
  pass.colorAttachments[0].loadAction = MTLLoadActionClear;
  pass.colorAttachments[0].storeAction = MTLStoreActionStore;
  pass.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 1);
  auto enc = [cmd renderCommandEncoderWithDescriptor:pass];
  [enc endEncoding];
  [cmd commit];
  return cmd;
}
} // namespace pearl

static int failures;
static void check(bool ok, const char *label) {
  if (!ok) {
    std::fprintf(stderr, "FAIL %s\n", label);
    ++failures;
  }
}
static bool same(Vec3 a, Vec3 b) { return length(a - b) < 1e-6f; }
static bool same(const Camera &a, const Camera &b) {
  return same(a.p, b.p) && a.yaw == b.yaw && a.pitch == b.pitch &&
         a.roll == b.roll && a.fov == b.fov;
}
static NSEvent *key(unsigned short code, NSString *text, NSEventType type,
                    bool repeat = false) {
  return [NSEvent keyEventWithType:type location:NSZeroPoint modifierFlags:0
                         timestamp:CACurrentMediaTime() windowNumber:0
                           context:nil characters:text
       charactersIgnoringModifiers:text isARepeat:repeat keyCode:code];
}

// L on the live responder: light only. Camera, car, controls, demo, haze, blue
// sky, night and other keys are untouched; repeats are ignored; the four
// slots (start, dawn, evening, Boulevard afternoon) wrap back to the start,
// which is --sun when given. B, N, G and Delete keep the selected slot.
static int sunCycle(bool override) {
  @autoreleasepool {
    [NSApplication sharedApplication];
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    if (!device)
      return 1;
    Options o;
    o.demo = true;
    if (override)
      check(capture::parse({"--demo", "--sun", "0", "1", "1"}, o), "parse sun");
    Engine e;
    if (!e.init(device, "/nonexistent", o))
      return 1;
    PearlView *view = [[PearlView alloc] initWithFrame:NSMakeRect(0, 0, 64, 36)
                                                device:device];
    view->engine = &e;
    [view setGameActive:YES];
    const Frame before = e.frame();
    const Pose pose = e.motion.player();
    const Vec3 start = override ? Vec3{0, .70710677f, .70710677f} : Frame{}.sun;
    check(same(before.sun, start), "initial sun");
    check(film::sunPresets == 4, "four L slots");
    auto slotSun = [&](int slot) { return slot ? film::sunPreset(slot) : start; };
    const bool haze0 = e.haze, blue0 = e.blueSky, night0 = e.night;
    // Two full turns and one more: 1 2 3 0 1 2 3 0 1.
    for (int i = 0; i < 2 * film::sunPresets + 1; ++i) {
      [view keyDown:key(37, @"l", NSEventTypeKeyDown)];
      [view keyDown:key(37, @"l", NSEventTypeKeyDown, true)]; // auto-repeat
      [view keyUp:key(37, @"l", NSEventTypeKeyUp)];
      Frame f = e.frame();
      const int slot = (i + 1) % film::sunPresets;
      check(e.sunSlot == slot, "L slot order");
      check(same(f.sun, slotSun(slot)), "L cycle sun");
      check(e.haze == haze0 && e.blueSky == blue0 && e.night == night0 &&
                f.haze == haze0 && f.blueSky == blue0 && f.night == night0,
            "L leaves haze, blue sky and night");
      check(same(f.camera, before.camera), "L leaves the camera");
      Controls k = e.keyboard();
      check(!k.throttle && !k.brake && !k.turn && !k.handbrake && !k.reverse,
            "L leaves the controls");
      check(e.opt.demo && !e.opt.tour && e.camera == 0, "L leaves demo and view");
      check(same(e.motion.player().p, pose.p), "L leaves the car");
    }
    // Other keys leave the light alone; 0 still jumps without touching it.
    [view keyDown:key(29, @"0", NSEventTypeKeyDown)];
    [view keyUp:key(29, @"0", NSEventTypeKeyUp)];
    check(same(e.frame().sun, film::sunPreset(1)), "0 key leaves the light");

    auto tap = [&](unsigned short code, NSString *text) {
      [view keyDown:key(code, text, NSEventTypeKeyDown)];
      [view keyUp:key(code, text, NSEventTypeKeyUp)];
    };
    const Vec3 boulevard = film::sunPreset(3);
    check(std::abs(boulevard.x + .610344f) < 2e-6f && std::abs(boulevard.y - .446198f) < 2e-6f &&
              std::abs(boulevard.z - .654514f) < 2e-6f,
          "slot 3 is the measured Boulevard sun");
    tap(37, @"l");
    tap(37, @"l");
    check(e.sunSlot == 3 && same(e.frame().sun, boulevard), "L reaches the Boulevard afternoon");
    // B: blue sky on and off without moving the sun; kept across the wrap.
    tap(11, @"b");
    check(e.blueSky != blue0 && e.frame().blueSky != blue0 && e.sunSlot == 3 &&
              same(e.frame().sun, boulevard),
          "B keeps the Boulevard sun");
    tap(37, @"l");
    check(e.sunSlot == 0 && same(e.frame().sun, start) && e.blueSky != blue0, "L wraps with B kept");
    for (int i = 1; i < film::sunPresets; ++i)
      tap(37, @"l");
    check(e.sunSlot == 3 && same(e.frame().sun, boulevard) && e.blueSky != blue0, "B kept round the cycle");
    tap(11, @"b");
    check(e.blueSky == blue0 && same(e.frame().sun, boulevard), "B restores without moving the sun");
    // N: night keeps slot 3; a second N restores it; L from night selects the
    // next daylight slot, here the wrap to the start (and --sun when given).
    tap(45, @"n");
    check(e.night != night0 && e.frame().night != night0 && e.sunSlot == 3, "N keeps slot 3");
    tap(45, @"n");
    check(e.night == night0 && e.sunSlot == 3 && same(e.frame().sun, boulevard), "second N restores slot 3");
    tap(45, @"n");
    tap(37, @"l");
    check(!e.night && !e.frame().night && e.sunSlot == 0 && same(e.frame().sun, start),
          "L after N wraps to the start light");
    for (int i = 1; i < film::sunPresets; ++i)
      tap(37, @"l");
    // G (Porto gateway drive) and Delete keep the selected light.
    tap(5, @"g");
    check(e.sunSlot == 3 && same(e.frame().sun, boulevard) && e.opt.demo, "G keeps slot 3");
    tap(51, @"\x7f");
    check(e.sunSlot == 3 && same(e.frame().sun, boulevard), "Delete keeps slot 3");
    check(e.haze == haze0 && e.blueSky == blue0 && e.night == night0, "light flags as found");
    tap(37, @"l");
    check(e.sunSlot == 0 && same(e.frame().sun, start), "final wrap restores the start light");
    std::fprintf(stderr, "sun cycle %s\n", failures ? "failed" : "passed");
    return failures ? 1 : 0;
  }
}

int main(int argc, const char **argv) {
  if (argc == 2 && std::string(argv[1]) == "--sun-cycle")
    return sunCycle(false);
  if (argc == 2 && std::string(argv[1]) == "--sun-cycle-override")
    return sunCycle(true);
  return pearlApplicationMain(argc, argv);
}
