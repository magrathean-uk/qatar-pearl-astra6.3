// Native film camera check: the production App.mm (Engine, capture loop and
// Cocoa responder) with a tiny logging world and renderer. Not shipped.
#define main pearlApplicationMain
#include "../src/App.mm"
#undef main
#include <memory>

namespace pearl {
const std::vector<LandscapeSolid> &landscapeSolids() {
  static const std::vector<LandscapeSolid> none;
  return none;
}
namespace signs {
std::vector<Placement> planSigns(const MapData &) { return {}; }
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
void buildTerrain(Scene &s, const MapData &) {
  Mesh m;
  m.v.push_back({});
  m.i = {0, 0, 0};
  s.objects.push_back({s.add(std::move(m))});
}
void buildRoads(Scene &, const MapData &) {}
void buildDistricts(Scene &, const MapData &) {}
void buildLandmarks(Scene &, const MapData &) {}
void buildLandscape(Scene &, const MapData &) {}
void buildSigns(Scene &, const MapData &) {}
void buildStreetLife(Scene &, const MapData &) {}
void buildVehicles(Scene &, Fleet &) {}
void buildParked(Scene &, const Fleet &, const std::vector<TrafficCar> &) {}
void drawVehicles(Frame &, const Fleet &, const Pose &player,
                  const std::vector<TrafficCar> &, bool cockpit) {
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
void Renderer::upload(const Scene &) {}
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

// L on the live responder: light only. Camera, car, controls, demo and other
// keys are untouched; repeats are ignored; the cycle returns to the start.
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
    const Vec3 expect[] = {film::sunPreset(1), film::sunPreset(2), start,
                           film::sunPreset(1)};
    for (int i = 0; i < 4; ++i) {
      [view keyDown:key(37, @"l", NSEventTypeKeyDown)];
      [view keyDown:key(37, @"l", NSEventTypeKeyDown, true)]; // auto-repeat
      [view keyUp:key(37, @"l", NSEventTypeKeyUp)];
      Frame f = e.frame();
      check(same(f.sun, expect[i]), "L cycle sun");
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
