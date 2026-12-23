#include "AppAudio.hpp"
#include "ArrivalDrive.hpp"
#include "CaptureOptions.hpp"
#include "Causeway.hpp"
#include "DriveStarts.hpp"
#include "MedinaCycle.hpp"
#include "MedinaHeads.hpp"
#include "Motion.hpp"
#include "WorldObstacles.hpp"
#include "Pearl.hpp"
#include "RenderScene.hpp"
#include "ReverseInput.hpp"
#include "Renderer.hpp"
#include "Tour.hpp"
#include "Vehicles.hpp"
#include "World.hpp"
#import <AVFoundation/AVFoundation.h>
#import <Cocoa/Cocoa.h>
#import <GameController/GameController.h>
#import <ImageIO/ImageIO.h>
#import <MetalKit/MetalKit.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>
using namespace pearl;
namespace {
constexpr float pearlPi = 3.14159265358979323846f, dt = 1.f / 120.f;
struct Spawn {
  Vec3 p;
  float yaw;
  std::string label;
  bool empty = false; // unreadable row: keeps its number key, never used
};
using capture::Options;
std::vector<Spawn> spawns(const std::string &path) {
  std::ifstream f(path);
  std::vector<Spawn> out;
  std::string line;
  if (!f)
    fprintf(stderr, "Cannot open the list of starts: %s\n", path.c_str());
  for (int lineNo = 1; std::getline(f, line); ++lineNo) {
    auto hash = line.find('#');
    if (hash != std::string::npos)
      line.resize(hash);
    if (line.find_first_not_of(" \t\r") == std::string::npos)
      continue;
    std::istringstream s(line);
    Spawn p{};
    float degrees;
    if (s >> p.p.x >> p.p.z >> degrees) {
      p.yaw = degrees * pearlPi / 180;
      std::getline(s, p.label);
    } else {
      fprintf(stderr, "%s:%d: expected x z yaw-degrees name; this start is left empty\n",
              path.c_str(), lineNo);
      p.empty = true;
    }
    out.push_back(p);
  }
  return out;
}
struct Engine {
  Scene scene;
  Fleet fleet;
  MapData map;
  Motion motion;
  Renderer renderer;
  std::vector<Spawn> locations;
  std::string failure; // why init returned false, in words for the player
  Options opt;
  float time = 0, lookYaw = 0, lookPitch = 0;
  // Film camera (--track): sampled at absolute film time, not the physics tick.
  film::Track track;
  double filmTime = 0;
  int sunSlot = 0; // interactive L cycle, src/CameraTrack.hpp
  bool night = false;
  bool haze = false; // interactive H, independent of L; --haze starts with it on
  bool blueSky = false; // interactive B, kept through H, N, L and restarts; --blue-sky starts with it on
  // Interactive chase orbit (mouse drag) and controller right-stick look; both centre on reset.
  float orbitYaw = 0, orbitPitch = 0, stickYaw = 0, stickPitch = 0;
  int camera = 0;
  bool keys[256]{};
  tour::Director director;
  causeway::Drive isola;
  arrival::Drive regisDrive;
  arrival::Glance regisLook;
  size_t meshCount = 0, instanceCount = 0, vertexCount = 0, indexCount = 0;
  Controls controls{};
  bool holdAtStart = false;
  // S or Down backs up from rest (src/ReverseInput.hpp); cleared by every reset.
  reverseinput::State reverser;
  bool reverseStop = false; // plain P braking a rolling reverse down to a true stop
  // Interactive V, G, E, F or K drive in progress (src/DriveStarts.hpp id), 0 for none.
  // The command-line --venezia, --gateway, --eastbound, --floresta and --safliya are plain --pose --demo runs.
  int driveStart = 0;
  SoundParameters sound;
  SoundScene soundScene;
  int soundUpdate = 0;
  // Street 181 crossroads heads (docs/MedinaHeads.md): meshes built once, lenses from the Motion signal clock.
  medinaheads::Meshes medinaHeads;
  bool medinaCycle = false;
  // Once per simulation step: engine, rolling surface, bridge decks, spans overhead and nearby traffic for the cabin
  // acoustics (src/AppAudio.hpp, docs/Audio.md). Live audio and offline WAV read the same State.
  void updateSound() { sound.store(soundScene.update(motion)); }
  void stats() {
    fprintf(stderr,
            "scene meshes=%zu instances=%zu vertices=%zu indices=%zu "
            "mesh_bytes=%zu\n",
            meshCount, instanceCount, vertexCount, indexCount,
            vertexCount * sizeof(Vertex) + indexCount * sizeof(uint32_t));
    Pose p = motion.player();
    fprintf(stderr,
            "player x=%.3f y=%.3f z=%.3f yaw_deg=%.3f speed=%.3f time=%.3f\n",
            p.p.x, p.p.y, p.p.z, p.yaw * 180 / pearlPi, p.speed, time);
    const auto &telemetry = motion.telemetry();
    fprintf(stderr, "telemetry hits=%d metres=%.3f speed_kph=%.3f\n",
            telemetry.hits, telemetry.odometer, telemetry.speedKph);
    Camera c = frame().camera;
    fprintf(stderr,
            "camera x=%.3f y=%.3f z=%.3f yaw_deg=%.3f pitch_deg=%.3f "
            "vfov_deg=%.3f\n",
            c.p.x, c.p.y, c.p.z, c.yaw * 180 / pearlPi, c.pitch * 180 / pearlPi,
            c.fov * 180 / pearlPi);
    if (tracked())
      fprintf(stderr, "track time=%.4f\n", filmTime);
  }
  bool tracked() const { return !opt.track.empty() && !track.empty(); }
  bool init(id<MTLDevice> device, const std::string &res, Options o) {
    opt = o;
    haze = o.haze;
    blueSky = o.blueSky;
    night = o.night;
    failure = "The game could not start because its map file is missing or damaged. Download it again.";
    try {
      map = loadMap(res + "/pearl.map");
    } catch (const std::exception &error) {
      fprintf(stderr, "%s\n", error.what());
      return false;
    }
    if (map.ways.empty()) {
      fprintf(stderr, "Cannot load map: %s/pearl.map\n", res.c_str());
      return false;
    }
    if (!isola.load(map) && o.causeway) {
      fprintf(stderr, "Missing or disconnected Ras Saihan route\n");
      return false;
    }
    if (!regisDrive.load(map) && o.arrival) {
      fprintf(stderr, "Missing or disconnected St Regis route\n");
      return false;
    }
    buildTerrain(scene, map);
    buildRoads(scene, map);
    buildDistricts(scene, map);
    buildLandmarks(scene, map);
    buildLandscape(scene, map);
    buildStreetLife(scene, map);
    medinaHeads = medinaheads::build(scene, map);
    medinaCycle = medinacycle::present(map);
    buildVehicles(scene, fleet);
    soundScene.build(map);
    camera = o.camera;
    lookYaw = o.lookYaw;
    lookPitch = o.lookPitch;
    filmTime = o.timeOffset;
    if (o.tour)
      director.start();
    motion.init(map);
    const size_t walls = motion.setRoadBarriers(scene.barriers);
    fprintf(stderr, "Road wall faces %zu\n", walls);
    const size_t fixtures = applyWorldFixtures(motion, map);
    fprintf(stderr, "Roadside fixtures %zu\n", fixtures);
    buildParked(scene, fleet, motion.parked());
    locations = spawns(res + "/spawns.txt");
    reset();
    if (!renderer.init(device, MTLPixelFormatBGRA8Unorm_sRGB, res)) {
      fprintf(stderr, "Renderer initialisation failed\n");
      failure = "The game could not start because its graphics files are missing or damaged, or this Mac cannot run them. Download it again.";
      return false;
    }
    meshCount = scene.meshes.size();
    instanceCount = scene.objects.size();
    for (const auto &mesh : scene.meshes) {
      vertexCount += mesh.v.size();
      indexCount += mesh.i.size();
    }
    if (!renderer.upload(scene)) {
      fprintf(stderr, "Geometry upload failed\n");
      failure = "The game could not start because the island did not fit into graphics memory. Close other apps and try again.";
      return false;
    }
    failure.clear();
    return true;
  }
  void centreView() {
    lookYaw = lookPitch = orbitYaw = orbitPitch = stickYaw = stickPitch = 0;
    director.centre();
    regisLook = {};
  }
  void endTour() {
    if (opt.tour || opt.causeway || opt.arrival || driveStart)
      opt.demo = false;
    director.cancel();
    opt.tour = opt.causeway = opt.arrival = false;
    driveStart = 0;
  }
  // Delete: stop a scripted tour, preserve an explicitly selected plain drive.
  void resetInteractive() {
    endTour();
    reset();
    holdAtStart = true;
    centreView();
  }
  // T: the full tour from spawn 1, hands-free, camera centred, seamless (no HUD).
  void startTour() {
    opt.causeway = opt.arrival = false;
    driveStart = 0;
    if (!locations.empty() && !locations[0].empty)
      motion.reset(locations[0].p, locations[0].yaw);
    else
      motion.reset({tour::startX, 0, tour::startZ}, tour::startYawDeg * pearlPi / 180);
    centreView();
    opt.demo = opt.tour = true;
    director.start();
  }
  // I: start or restart on the eastbound approach to the Ras Saihan bridge.
  void startCauseway() {
    if (!isola.start(motion))
      return;
    endTour();
    centreView();
    opt.demo = opt.causeway = true;
  }
  // J: from Hayr Umm Al Shawaheen to the St Regis drop-off.
  void startArrival() {
    if (!regisDrive.start(motion))
      return;
    endTour();
    centreView();
    opt.demo = opt.arrival = true;
    regisLook.enabled = true;
  }
  // V, G, E, F and K: the measured start of "--pose x z yaw --demo" (docs/DriveStarts.md).
  // Ends any other drive, centres the view and arms the plain P autopilot.
  // Light, camera choice and audio stay; Delete returns to the launch start.
  void startDrive(const drivestarts::Start &s) {
    const Pose at = capture::startPose(s);
    endTour();
    motion.reset(at.p, at.yaw);
    centreView();
    opt.demo = true;
    driveStart = s.id;
  }
  // P: simple hands-free drive on/off; ends any tour script.
  void toggleDemo() {
    bool enable = !opt.demo;
    endTour();
    opt.demo = enable;
  }
  void reset() {
    reverser = {};
    regisLook = {opt.arrival};
    const auto first = std::find_if(locations.begin(), locations.end(),
                                    [](const Spawn &s) { return !s.empty; });
    if (opt.arrival)
      regisDrive.start(motion);
    else if (opt.causeway)
      isola.start(motion);
    else if (opt.pose)
      motion.reset(opt.start.p, opt.start.yaw);
    else if (first != locations.end())
      motion.reset(first->p, first->yaw);
    else {
      auto p = motion.spawnNear({0, 0, 0}, 0);
      motion.reset(p.p, p.yaw);
    }
  }
  void prepare(const Options &o) {
    opt = o;
    haze = o.haze;
    blueSky = o.blueSky;
    night = o.night;
    camera = o.camera;
    lookYaw = o.lookYaw;
    lookPitch = o.lookPitch;
    time = 0;
    filmTime = o.timeOffset;
    orbitYaw = orbitPitch = stickYaw = stickPitch = 0;
    director = {};
    if (o.tour)
      director.start();
    soundUpdate = 0;
    driveStart = 0;
    controls = {};
    std::fill(std::begin(keys), std::end(keys), false);
    reset();
  }
  void jump(int n) {
    if (n >= 0 && n < (int)locations.size() && !locations[n].empty) {
      endTour();
      motion.reset(locations[n].p, locations[n].yaw);
      reverser = {};
      holdAtStart = true;
      centreView();
    }
  }
  Controls keyboard() const {
    Controls manual{};
    manual.throttle = keys[13] || keys[126];
    manual.brake = keys[1] || keys[125];
    manual.turn = float(keys[2] || keys[124]) - float(keys[0] || keys[123]);
    manual.handbrake = keys[49];
    manual.reverse = keys[15];
    return manual;
  }
  void takeOver(const Controls &manual) {
    if (opt.takeOver(manual)) {
      director.cancel();
      driveStart = 0;
    }
  }
  void step(GCExtendedGamepad *g = nil) {
    Controls manual = keyboard();
    const bool back = keys[1] || keys[125]; // S or Down; the left trigger stays a pure brake
    float pad = 0, lookX = 0, lookY = 0;    // pad: left trigger, kept apart so it vetoes S reverse
    if (g) {
      // Dead zones remove resting stick and trigger drift.
      manual.turn = std::clamp(
          manual.turn + tour::deadZone(g.leftThumbstick.xAxis.value, .12f),
          -1.f, 1.f);
      manual.throttle = std::max(manual.throttle,
                                 tour::deadZone(g.rightTrigger.value, .06f));
      pad = tour::deadZone(g.leftTrigger.value, .06f);
      manual.brake = std::max(manual.brake, pad);
      manual.handbrake |= g.buttonA.pressed;
      manual.reverse |= g.buttonB.pressed;
      lookX = g.rightThumbstick.xAxis.value;
      lookY = g.rightThumbstick.yAxis.value;
      tour::deadZone(lookX, lookY, .18f);
    }
    takeOver(manual);
    // Right stick: a held look that springs back to centre on release.
    stickYaw = tour::spring(stickYaw, lookX * std::abs(lookX) * 1.75f, 9.f, dt);
    stickPitch =
        tour::spring(stickPitch, lookY * std::abs(lookY) * .55f, 9.f, dt);
    if (regisLook.enabled || regisLook.yaw || regisLook.pitch)
      regisLook.step(motion.player().p, opt.arrival && !camera && !lookYaw && !lookPitch &&
                     !lookX && !lookY, dt);
    bool park = false;
    if (opt.demo)
      reverser = {};
    Controls pilot = opt.arrival ? regisDrive.step(motion, dt)
                     : opt.causeway ? isola.step(motion, dt)
                     : opt.demo ? motion.autopilot()
                                : reverseinput::drive(reverser, manual, back, pad, motion.player().speed,
                                                      motion.telemetry().gear, dt, park);
    Controls c = director.step(motion.player(), pilot, dt);
    // Plain P taking over a car still rolling backwards (S, Down or R + W) brakes
    // it with no thrust down to a true stop (signed speed exactly 0) first; the
    // gearbox would otherwise keep reverse below -1.5 m/s and the forward pilot
    // throttle would drive it backwards. The T tour and scripted drives keep
    // their own pedals; plain P from rest or moving forwards never engages it.
    const float signedSpeed = motion.player().speed;
    if (!opt.demo || opt.tour || opt.arrival || opt.causeway || signedSpeed >= 0)
      reverseStop = false;
    else if (signedSpeed < -reverseinput::kStill)
      reverseStop = true;
    if (reverseStop) {
      c = {};
      c.brake = 1;
    }
    controls = c;
    // Wait for the driver without pausing traffic or changing film playback.
    // Letting go after reversing parks the same way, so no idle creep follows.
    if (park) holdAtStart = true;
    if (opt.demo || c.throttle > 0 || c.reverse) holdAtStart = false;
    if (holdAtStart) c.handbrake = true;
    motion.step(dt, c);
    time += dt;
    ++soundUpdate;
    updateSound();
  }
  Frame frame() {
    auto p = motion.player();
    Frame f;
    f.time = time;
    auto basis = render::rotation(p.yaw, p.pitch, p.roll);
    Vec3 offset = camera == 0   ? Vec3{-.365f, 1.635f, .08f}
                  : camera == 1 ? Vec3{0, 3.4f, 8.f}
                                : Vec3{0, 1.55f, -2.5f};
    float headYaw = stickYaw + director.yaw(),
          headPitch = stickPitch + director.pitch();
    if (camera == 0) {
      headYaw += regisLook.yaw;
      headPitch += regisLook.pitch;
      // A small lean as the seated driver turns to the side. The horizon
      // stays level and the independent measurement camera is unaffected.
      float turn = std::sin(std::clamp(headYaw + lookYaw, -1.57f, 1.57f));
      offset.x += .088f * turn;
      offset.y += .053f * turn * turn;
      offset.z -= .045f * turn * turn;
      headPitch -= .0135f;
    }
    if (camera == 1) {
      // Chase: mouse drag and right stick orbit the car at a fixed distance.
      float spin = orbitYaw + stickYaw, base = std::atan2(3.4f, 8.f),
            reach = std::hypot(3.4f, 8.f);
      float lift = std::clamp(base + orbitPitch - stickPitch, .05f, 1.3f);
      basis = render::rotation(p.yaw + spin, p.pitch, p.roll);
      offset = {0, reach * std::sin(lift), reach * std::cos(lift)};
      headYaw = spin;
      headPitch = base - lift;
    }
    f.camera.p = p.p + basis * offset;
    f.camera.yaw = p.yaw + lookYaw + headYaw;
    f.camera.pitch =
        p.pitch + lookPitch + headPitch + (camera == 1 ? -.12f : 0);
    f.camera.roll = p.roll;
    f.camera.fov = opt.vfov * pearlPi / 180.f;
    if (opt.eye) {
      f.camera = opt.freeCamera;
      f.camera.yaw += lookYaw;
      f.camera.pitch += lookPitch;
      f.camera.fov = opt.vfov * pearlPi / 180.f;
    }
    // The track replaces the camera after physics and before vehicle and
    // street-life culling; never the cockpit view, so no dashboard.
    const bool filmed = tracked();
    if (filmed)
      f.camera = track.sample(filmTime);
    if (sunSlot)
      f.sun = film::sunPreset(sunSlot);
    else if (opt.sunSet)
      f.sun = opt.sun;
    f.haze = haze;
    f.blueSky = blueSky;
    f.night = night;
    vehicles::setPlayerBraking(controls.brake > .05f || controls.handbrake);
    if ((opt.eye || filmed) && opt.showCar)
      // Frame the real player at its pose from the independent eye.
      vehicles::drawVehicles(f, fleet, p, motion.traffic(), false, vehicles::groundOf(motion));
    else if (opt.eye || filmed) {
      // Request the fleet with an out-of-sight player while retaining traffic.
      Pose hidden = p;
      hidden.p = {1e8f, 1e8f, 1e8f};
      vehicles::drawVehicles(f, fleet, hidden, motion.traffic(), false, vehicles::groundOf(motion));
    } else
      // Wheels sit on Motion's ground for this draw only (docs/TyreGap.md).
      vehicles::drawVehicles(f, fleet, p, motion.traffic(), camera == 0, vehicles::groundOf(motion));
    animateStreetLife(f, f.camera, time);
    if (medinaHeads.ready) {
      // One clock for play and capture; dark heads if the controller is not registered on this map.
      const float t = motion.medinaSignalTime();
      auto aspect = [&](bool boulevard) {
        if (!medinaCycle) return medinaheads::Aspect::Dark;
        const medinacycle::Lamp l = medinacycle::lamp(boulevard, t);
        return l == medinacycle::Lamp::Red     ? medinaheads::Aspect::Red
               : l == medinacycle::Lamp::Amber ? medinaheads::Aspect::Amber
                                               : medinaheads::Aspect::Green;
      };
      medinaheads::draw(f.dynamic, medinaHeads, aspect(true), aspect(false));
    }
    return f;
  }
};
bool savePNG(id<MTLTexture> tex, const std::string &path) {
  NSUInteger w = tex.width, h = tex.height;
  std::vector<uint8_t> bytes(w * h * 4);
  [tex getBytes:bytes.data()
      bytesPerRow:w * 4
       fromRegion:MTLRegionMake2D(0, 0, w, h)
      mipmapLevel:0];
  CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  CGContextRef ctx =
      CGBitmapContextCreate(bytes.data(), w, h, 8, w * 4, cs,
                            CGBitmapInfo(kCGBitmapByteOrder32Little) |
                                CGBitmapInfo(kCGImageAlphaPremultipliedFirst));
  CGImageRef image = ctx ? CGBitmapContextCreateImage(ctx) : nullptr;
  NSURL *url =
      [NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]];
  CGImageDestinationRef dest = CGImageDestinationCreateWithURL(
      (__bridge CFURLRef)url, CFSTR("public.png"), 1, nullptr);
  bool ok = dest && image;
  if (ok) {
    CGImageDestinationAddImage(dest, image, nullptr);
    ok = CGImageDestinationFinalize(dest);
  }
  if (dest)
    CFRelease(dest);
  if (image)
    CGImageRelease(image);
  if (ctx)
    CGContextRelease(ctx);
  CGColorSpaceRelease(cs);
  return ok;
}
} // namespace
@interface SoundOutput : NSObject {
@public
  AVAudioEngine *audio;
  AVAudioSourceNode *source;
  SoundGenerator generator;
  SoundParameters *parameters;
  BOOL muted;
}
- (instancetype)initWithParameters:(SoundParameters *)p;
- (void)setActive:(BOOL)active;
@end
@implementation SoundOutput
- (instancetype)initWithParameters:(SoundParameters *)p {
  if ((self = [super init])) {
    parameters = p;
    audio = [AVAudioEngine new];
    SoundGenerator *synth = &generator;
    SoundParameters *state = p;
    AVAudioFormat *format =
        [[AVAudioFormat alloc] initStandardFormatWithSampleRate:48000
                                                       channels:2];
    source = [[AVAudioSourceNode alloc]
        initWithFormat:format
           renderBlock:^OSStatus(BOOL *silence, const AudioTimeStamp *timestamp,
                                 AVAudioFrameCount count,
                                 AudioBufferList *buffers) {
             (void)silence;
             (void)timestamp;
             // Lock and allocation free: one relaxed snapshot per callback.
             float *left = (float *)buffers->mBuffers[0].mData,
                   *right = buffers->mNumberBuffers > 1
                                ? (float *)buffers->mBuffers[1].mData
                                : nullptr;
             if (!right) {
               float scratch[512];
               for (AVAudioFrameCount done = 0; done < count;) {
                 AVAudioFrameCount n = std::min<AVAudioFrameCount>(
                     count - done, 512);
                 synth->render(state->snapshot(), left + done, scratch, n);
                 for (AVAudioFrameCount i = 0; i < n; ++i)
                   left[done + i] = .5f * (left[done + i] + scratch[i]);
                 done += n;
               }
               return noErr;
             }
             synth->render(state->snapshot(), left, right, count);
             return noErr;
           }];
    [audio attachNode:source];
#if defined(__MAC_27_0) && __MAC_OS_X_VERSION_MAX_ALLOWED >= __MAC_27_0
    if (@available(macOS 27.0, *)) {
      NSError *error = nil;
      if (![audio connect:source
                       to:audio.mainMixerNode
                   format:format
                    error:&error]) {
        fprintf(stderr, "Audio connection unavailable: %s\n",
                error ? error.localizedDescription.UTF8String
                      : "unknown error");
        audio = nil;
      }
    } else
#endif
    {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
      [audio connect:source to:audio.mainMixerNode format:format];
#pragma clang diagnostic pop
    }
  }
  return self;
}
- (void)setActive:(BOOL)active {
  if (!audio)
    return;
  if (active && !muted && !audio.running) {
    NSError *error = nil;
    if (![audio startAndReturnError:&error])
      fprintf(stderr, "Audio unavailable: %s\n",
              error.localizedDescription.UTF8String);
  } else if ((!active || muted) && audio.running)
    [audio stop];
}
@end
@interface PearlView : MTKView <MTKViewDelegate> {
@public
  Engine *engine;
  SoundOutput *sound;
  double accumulated;
  CFTimeInterval last;
  BOOL active;
  NSMutableArray<id<MTLCommandBuffer>> *recent; // submitted frames, oldest first
  int failedFrames;                             // in a row
  NSString *frameError;
  BOOL stopped; // too many failed frames; the game only waits to quit
}
- (void)setGameActive:(BOOL)value;
- (void)updateCadence:(NSProcessInfoThermalState)state;
@end
@implementation PearlView
- (BOOL)acceptsFirstResponder {
  return YES;
}
- (BOOL)acceptsFirstMouse:(NSEvent *)event {
  return YES;
}
- (void)mouseDown:(NSEvent *)event {
  [self.window makeFirstResponder:self];
}
- (void)releaseKeys {
  std::fill(std::begin(engine->keys), std::end(engine->keys), false);
  engine->reverser.release();
}
- (BOOL)resignFirstResponder {
  [self releaseKeys];
  return [super resignFirstResponder];
}
- (void)flagsChanged:(NSEvent *)e {
  // Command shortcuts can consume the corresponding key-up.
  if (e.modifierFlags & NSEventModifierFlagCommand)
    [self releaseKeys];
}
- (void)updateCadence:(NSProcessInfoThermalState)state {
  self.preferredFramesPerSecond =
      state >= NSProcessInfoThermalStateSerious ? 30 : engine->opt.liveFps;
}
- (void)setGameActive:(BOOL)value {
  value = value && !stopped;
  active = value;
  self.paused = !value;
  if (!value) {
    [self releaseKeys];
    last = 0;
    accumulated = 0;
  }
  [sound setActive:value];
}
- (void)keyDown:(NSEvent *)e {
  // Ignore repeats even after focus returns. Only a fresh press may latch a key.
  if (!active || e.isARepeat || (e.modifierFlags & NSEventModifierFlagCommand))
    return;
  unsigned k = e.keyCode;
  if (k < 256)
    engine->keys[k] = true;
  engine->takeOver(engine->keyboard()); // also catch taps between physics ticks
  if (k == 8) {
    engine->camera = (engine->camera + 1) % 3;
    engine->centreView();
  }
  if (k == 35)
    engine->toggleDemo();
  if (k == 17)
    engine->startTour();
  if (k == 34)
    engine->startCauseway();
  if (k == 38)
    engine->startArrival();
  if (const auto *start = drivestarts::byKey(k)) // V (9) Venezia, G (5) Gateway, E (14) Eastbound, F (3) Floresta, K (40) Al Safliya
    engine->startDrive(*start);
  if (k == 45) // N restores the last daylight setting on a second press
    engine->night = !engine->night;
  if (k == 37) { // L selects daylight even after dark
    engine->night = false;
    engine->sunSlot = (engine->sunSlot + 1) % film::sunPresets;
  }
  if (k == 4) // H: marine haze on/off; light only, Command-H never reaches here
    engine->haze = !engine->haze;
  if (k == 11) // B: cloudless blue sky on/off; light only, Command-B never reaches here
    engine->blueSky = !engine->blueSky;
  if (k == 46) {
    sound->muted = !sound->muted;
    [sound setActive:active];
  }
  if (k == 51 || k == 117)
    engine->resetInteractive();
  const unsigned jumps[] = {18, 19, 20, 21, 23, 22, 26, 28, 25, 29};
  for (int i = 0; i < int(std::size(jumps)); ++i)
    if (k == jumps[i])
      engine->jump(i);
}
- (void)keyUp:(NSEvent *)e {
  if (e.keyCode < 256)
    engine->keys[e.keyCode] = false;
}
- (void)mouseDragged:(NSEvent *)e {
  if (!active)
    return;
  if (engine->camera == 1) {
    engine->orbitYaw =
        std::remainder(engine->orbitYaw + float(e.deltaX) * .006f, 2 * pearlPi);
    engine->orbitPitch =
        std::clamp(engine->orbitPitch + float(e.deltaY) * .004f, -.35f, .9f);
    return;
  }
  engine->lookYaw += e.deltaX * .004f;
  engine->lookPitch =
      std::clamp(engine->lookPitch - float(e.deltaY) * .004f, -1.3f, 1.3f);
}
- (void)rightMouseDown:(NSEvent *)e {
  [self.window makeFirstResponder:self];
  if (active)
    engine->centreView();
}
- (void)mtkView:(MTKView *)view drawableSizeWillChange:(CGSize)size {
  (void)view;
  (void)size;
}
- (void)frameFailed:(NSString *)reason {
  frameError = reason;
  if (++failedFrames < 30 || stopped)
    return;
  fprintf(stderr, "Drawing stopped after %d failed frames: %s\n", failedFrames,
          reason.UTF8String);
  [self setGameActive:NO];
  stopped = YES;
  // Leave the draw callback before the alert starts its own event loop.
  [self performSelector:@selector(reportStopped) withObject:nil afterDelay:0];
}
- (void)reportStopped {
  NSAlert *alert = [NSAlert new];
  alert.alertStyle = NSAlertStyleCritical;
  alert.messageText = @"The game has to close because it can no longer draw.";
  alert.informativeText = [NSString stringWithFormat:@"The last error was: %@", frameError];
  [alert addButtonWithTitle:@"Quit"];
  [alert runModal];
  [NSApp terminate:nil];
}
// Reads only frames that have already finished, so it never waits for the GPU.
- (void)checkFrames {
  while (recent.count && recent[0].status >= MTLCommandBufferStatusCompleted) {
    id<MTLCommandBuffer> frame = recent[0];
    [recent removeObjectAtIndex:0];
    if (frame.status == MTLCommandBufferStatusError)
      [self frameFailed:frame.error.localizedDescription ?: @"unknown graphics error"];
    else
      failedFrames = 0;
  }
}
- (void)drawInMTKView:(MTKView *)view {
  if (!active)
    return;
  [self checkFrames];
  if (stopped)
    return;
  CFTimeInterval now = CACurrentMediaTime();
  if (last == 0)
    last = now;
  accumulated += std::min(now - last, .1);
  last = now;
  GCExtendedGamepad *pad = GCController.controllers.firstObject.extendedGamepad;
  while (accumulated >= dt) {
    engine->step(pad);
    accumulated -= dt;
  }
  id<CAMetalDrawable> d = view.currentDrawable;
  if (d) {
    id<MTLCommandBuffer> frame = engine->renderer.draw(d.texture, engine->frame(), d);
    if (!recent)
      recent = [NSMutableArray new];
    if (frame)
      [recent addObject:frame];
    else
      [self frameFailed:@"the frame could not be prepared"];
  }
}
@end
@interface AppDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate>
@property(nonatomic, strong) PearlView *view;
@end
@implementation AppDelegate
- (void)openDrivingGuide:(NSMenuItem *)sender {
  NSURL *url = sender.representedObject;
  if (!url.isFileURL || ![NSWorkspace.sharedWorkspace openURL:url])
    NSBeep();
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)app {
  (void)app;
  return YES;
}
- (void)refreshActivity {
  NSWindow *w = self.view.window;
  BOOL visible = (w.occlusionState & NSWindowOcclusionStateVisible) != 0;
  [self.view setGameActive:NSApp.isActive && w.isKeyWindow && visible && !w.miniaturized];
}
- (void)applicationDidBecomeActive:(NSNotification *)n { [self refreshActivity]; }
- (void)applicationWillResignActive:(NSNotification *)n { [self.view setGameActive:NO]; }
- (void)applicationWillTerminate:(NSNotification *)n { [self.view setGameActive:NO]; }
- (void)windowDidBecomeKey:(NSNotification *)n { [self refreshActivity]; }
- (void)windowDidResignKey:(NSNotification *)n { [self.view setGameActive:NO]; }
- (void)windowWillMiniaturize:(NSNotification *)n { [self.view setGameActive:NO]; }
- (void)windowDidDeminiaturize:(NSNotification *)n { [self refreshActivity]; }
- (void)windowDidChangeOcclusionState:(NSNotification *)n { [self refreshActivity]; }
- (void)windowWillClose:(NSNotification *)n {
  [self.view setGameActive:NO];
  self.view.delegate = nil;
}
@end
class WavFile {
  FILE *file = nullptr;
  uint32_t frames = 0;
  SoundGenerator synth;
  void u16(uint16_t v) {
    fputc(v & 255, file);
    fputc((v >> 8) & 255, file);
  }
  void u32(uint32_t v) {
    u16(v & 65535);
    u16(v >> 16);
  }
  void header() {
    fwrite("RIFF", 1, 4, file);
    u32(36 + frames * 4);
    fwrite("WAVEfmt ", 1, 8, file);
    u32(16);
    u16(1);
    u16(2);
    u32(48000);
    u32(192000);
    u16(4);
    u16(16);
    fwrite("data", 1, 4, file);
    u32(frames * 4);
  }

public:
  bool open(const std::string &path) {
    file = fopen(path.c_str(), "wbx");
    if (!file)
      return false;
    header();
    return !ferror(file);
  }
  bool generate(Engine &e, uint64_t &sample, uint64_t end) {
    while (sample < end) {
      if (sample % 400 == 0)
        e.step();
      uint64_t count = std::min<uint64_t>(end - sample, 400 - sample % 400);
      // One simulation step per 400 samples (120 Hz at 48 kHz), in lockstep.
      float l[400], r[400];
      synth.render(e.sound.snapshot(), l, r, size_t(count));
      for (uint64_t i = 0; i < count; i++) {
        u16(uint16_t(int16_t(std::lrint(std::clamp(l[i], -1.f, 1.f) * 32767))));
        u16(uint16_t(int16_t(std::lrint(std::clamp(r[i], -1.f, 1.f) * 32767))));
      }
      sample += count;
      frames += uint32_t(count);
    }
    return !ferror(file);
  }
  bool close() {
    if (!file)
      return true;
    bool ok = !ferror(file) && fseek(file, 0, SEEK_SET) == 0;
    if (ok) {
      header();
      ok = !ferror(file);
    }
    ok = fclose(file) == 0 && ok;
    file = nullptr;
    return ok;
  }
  ~WavFile() {
    if (file)
      fclose(file);
  }
};
// Resolve a still at one frozen simulation state; each output starts with
// independent history, including equal-time and reordered manifest entries.
static id<MTLCommandBuffer>
renderStill(Renderer &renderer, id<MTLTexture> target, const Frame &frame) {
  renderer.resetTemporalHistory();
  id<MTLCommandBuffer> last = nil;
  for (unsigned i = 0; i < renderer.temporalWarmupFrames(); ++i) {
    last = renderer.draw(target, frame);
    if (!last)
      return nil;
    [last waitUntilCompleted];
    if (last.status != MTLCommandBufferStatusCompleted)
      return nil;
  }
  return last;
}
// Removes the unfinished movie on every early return; no effect once it is complete.
struct UnfinishedVideo {
  AVAssetWriter *writer = nil;
  ~UnfinishedVideo() { [writer cancelWriting]; }
};
static int offline(Engine &e, id<MTLDevice> device, const Options &o) {
  MTLTextureDescriptor *td = [MTLTextureDescriptor
      texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB
                                   width:o.width
                                  height:o.height
                               mipmapped:NO];
  td.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
  td.storageMode = MTLStorageModeShared;
  id<MTLTexture> texture = [device newTextureWithDescriptor:td];
  if (!texture) {
    fprintf(stderr, "Cannot create capture texture\n");
    return 1;
  }
  AVAssetWriter *writer = nil;
  AVAssetWriterInput *input = nil;
  AVAssetWriterInputPixelBufferAdaptor *adaptor = nil;
  UnfinishedVideo unfinished;
  WavFile wav;
  NSError *error = nil;
  if (!o.video.empty()) {
    NSURL *url =
        [NSURL fileURLWithPath:[NSString stringWithUTF8String:o.video.c_str()]];
    writer = [[AVAssetWriter alloc] initWithURL:url
                                       fileType:AVFileTypeMPEG4
                                          error:&error];
    if (!writer) {
      fprintf(stderr, "Video writer: %s\n",
              error.localizedDescription.UTF8String);
      return 1;
    }
    // Busy waterfronts and fine railings need more detail than a default movie preset.
    int64_t bits = std::clamp<int64_t>(int64_t(o.width) * o.height * o.fps / 3, 500000, 125000000);
    writer.shouldOptimizeForNetworkUse = YES;
    NSDictionary *settings = @{
      AVVideoCodecKey : AVVideoCodecTypeH264,
      AVVideoCompressionPropertiesKey : @{
        AVVideoAverageBitRateKey : @(bits),
        AVVideoExpectedSourceFrameRateKey : @(o.fps),
        AVVideoMaxKeyFrameIntervalKey : @(o.fps * 2),
        AVVideoProfileLevelKey : AVVideoProfileLevelH264HighAutoLevel
      },
      AVVideoColorPropertiesKey : @{
        AVVideoColorPrimariesKey : AVVideoColorPrimaries_ITU_R_709_2,
        AVVideoTransferFunctionKey : AVVideoTransferFunction_ITU_R_709_2,
        AVVideoYCbCrMatrixKey : AVVideoYCbCrMatrix_ITU_R_709_2
      },
      AVVideoWidthKey : @(o.width),
      AVVideoHeightKey : @(o.height)
    };
    input = [AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo
                                               outputSettings:settings];
    input.expectsMediaDataInRealTime = NO;
    adaptor = [AVAssetWriterInputPixelBufferAdaptor
        assetWriterInputPixelBufferAdaptorWithAssetWriterInput:input
                                   sourcePixelBufferAttributes:@{
                                     (__bridge NSString *)
                                     kCVPixelBufferPixelFormatTypeKey :
                                         @(kCVPixelFormatType_32BGRA),
                                     (__bridge NSString *)
                                     kCVPixelBufferWidthKey : @(o.width),
                                     (__bridge NSString *)
                                     kCVPixelBufferHeightKey : @(o.height)
                                   }];
    if (![writer canAddInput:input]) {
      fprintf(stderr, "Cannot configure video encoder\n");
      return 1;
    }
    [writer addInput:input];
    if (!o.audio.empty() && !wav.open(o.audio)) {
      fprintf(stderr, "Cannot create audio file: %s\n", o.audio.c_str());
      return 1;
    }
    if (![writer startWriting]) {
      fprintf(stderr, "Cannot start video encoder: %s\n",
              writer.error ? writer.error.localizedDescription.UTF8String
                           : "unknown error");
      return 1;
    }
    unfinished.writer = writer;
    [writer startSessionAtSourceTime:kCMTimeZero];
  }
  uint64_t samples = 0;
  int ticks = 0;
  int total = writer ? o.seconds * o.fps : (o.frames ? o.frames : 1);
  std::vector<double> cpuMs, gpuMs, stepMs;
  auto begin = std::chrono::steady_clock::now();
  for (int i = 0; i < total; i++) {
    @autoreleasepool {
      if (o.audio.empty()) {
        int target = (i * 120 + o.fps - 1) / o.fps;
        const bool steps = ticks < target;
        auto t = std::chrono::steady_clock::now();
        while (ticks < target) {
          e.step();
          ++ticks;
        }
        if (o.frames && steps)
          stepMs.push_back(std::chrono::duration<double, std::milli>(
                               std::chrono::steady_clock::now() - t)
                               .count());
      }
      auto t = std::chrono::steady_clock::now();
      e.filmTime = film::frameTime(o.timeOffset, i, o.fps);
      Frame current = e.frame();
      id<MTLCommandBuffer> cb = ((writer || !o.shot.empty()) && i == 0)
                                    ? renderStill(e.renderer, texture, current)
                                    : e.renderer.draw(texture, current);
      if (!cb) {
        fprintf(stderr, "Render failed\n");
        return 1;
      }
      auto submitted = std::chrono::steady_clock::now();
      [cb waitUntilCompleted];
      if (o.frames) {
        cpuMs.push_back(
            std::chrono::duration<double, std::milli>(submitted - t).count());
        if (cb.GPUEndTime > cb.GPUStartTime)
          gpuMs.push_back(1000 * (cb.GPUEndTime - cb.GPUStartTime));
      }
      if (cb.status == MTLCommandBufferStatusError) {
        fprintf(stderr, "GPU render failed\n");
        return 1;
      }
      if (!o.shot.empty() && i == 0 && !savePNG(texture, o.shot)) {
        fprintf(stderr, "Cannot write screenshot\n");
        return 1;
      }
      if (writer) {
        while (!input.readyForMoreMediaData &&
               writer.status == AVAssetWriterStatusWriting)
          [NSThread sleepForTimeInterval:.002];
        if (writer.status != AVAssetWriterStatusWriting) {
          fprintf(stderr, "Video encoder failed\n");
          return 1;
        }
        CVPixelBufferRef pb = nullptr;
        if (CVPixelBufferPoolCreatePixelBuffer(kCFAllocatorDefault,
                                               adaptor.pixelBufferPool,
                                               &pb) != kCVReturnSuccess) {
          fprintf(stderr, "Cannot allocate video frame\n");
          return 1;
        }
        CVPixelBufferLockBaseAddress(pb, 0);
        [texture getBytes:CVPixelBufferGetBaseAddress(pb)
              bytesPerRow:CVPixelBufferGetBytesPerRow(pb)
               fromRegion:MTLRegionMake2D(0, 0, o.width, o.height)
              mipmapLevel:0];
        CVPixelBufferUnlockBaseAddress(pb, 0);
        BOOL ok = [adaptor appendPixelBuffer:pb
                        withPresentationTime:CMTimeMake(i, o.fps)];
        CVPixelBufferRelease(pb);
        if (!ok) {
          fprintf(stderr, "Cannot encode frame\n");
          return 1;
        }
      }
      if (o.frames)
        fprintf(stderr, "frame %d %.3f ms\n", i,
                std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - t)
                    .count());
      if (!o.audio.empty() &&
          !wav.generate(e, samples, uint64_t(i + 1) * 48000 / o.fps)) {
        fprintf(stderr, "Cannot write audio\n");
        return 1;
      }
    }
  }
  if (!wav.close()) {
    fprintf(stderr, "Cannot finish audio\n");
    return 1;
  }
  if (writer) {
    [input markAsFinished];
    dispatch_semaphore_t done = dispatch_semaphore_create(0);
    [writer finishWritingWithCompletionHandler:^{
      dispatch_semaphore_signal(done);
    }];
    dispatch_semaphore_wait(done, DISPATCH_TIME_FOREVER);
    if (writer.status != AVAssetWriterStatusCompleted) {
      fprintf(stderr, "Video finalisation failed: %s\n",
              writer.error.localizedDescription.UTF8String);
      return 1;
    }
  }
  if (o.frames) {
    auto percentile = [](const std::vector<double> &v, double p) {
      return v[std::max(size_t(1), size_t(std::ceil(p * v.size()))) - 1];
    };
    auto report = [&](const char *name, std::vector<double> &v) {
      if (v.empty()) {
        fprintf(stderr, "%s timing unavailable\n", name);
        return;
      }
      std::sort(v.begin(), v.end());
      fprintf(stderr, "%s p50=%.3f ms p95=%.3f ms samples=%zu\n", name,
              percentile(v, .50), percentile(v, .95), v.size());
    };
    report("cpu_submit", cpuMs);
    report("gpu", gpuMs);
    std::sort(stepMs.begin(), stepMs.end());
    if (stepMs.empty())
      fprintf(stderr, "simulation timing unavailable\n");
    else
      fprintf(stderr, "simulation p50=%.3f p95=%.3f max=%.3f ms\n",
              percentile(stepMs, .50), percentile(stepMs, .95), stepMs.back());
    fprintf(
        stderr, "total %.3f seconds\n",
        std::chrono::duration<double>(std::chrono::steady_clock::now() - begin)
            .count());
  }
  return 0;
}
static int captureShots(Engine &e, id<MTLDevice> device,
                        const std::vector<Options> &shots) {
  const auto &base = shots.front();
  MTLTextureDescriptor *td = [MTLTextureDescriptor
      texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB
                                   width:base.width
                                  height:base.height
                               mipmapped:NO];
  td.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
  td.storageMode = MTLStorageModeShared;
  id<MTLTexture> target = [device newTextureWithDescriptor:td];
  if (!target) {
    fprintf(stderr, "Cannot create capture texture\n");
    return 1;
  }
  for (const auto &shot : shots) {
    @autoreleasepool {
      e.prepare(shot);
      for (int i = 0; i < int(shot.timeOffset * 120); ++i)
        e.step();
      e.updateSound();
      fprintf(stderr, "shot %s\n", shot.shot.c_str());
      e.stats();
      Frame current = e.frame();
      id<MTLCommandBuffer> cb = renderStill(e.renderer, target, current);
      if (!cb) {
        fprintf(stderr, "Render failed: %s\n", shot.shot.c_str());
        return 1;
      }
      [cb waitUntilCompleted];
      if (cb.status != MTLCommandBufferStatusCompleted ||
          !savePNG(target, shot.shot)) {
        fprintf(stderr, "Cannot render or write: %s\n", shot.shot.c_str());
        return 1;
      }
    }
  }
  return 0;
}
static NSMenu *applicationMenu(AppDelegate *delegate, NSString *resources) {
  NSMenu *menubar = [NSMenu new];
  NSMenuItem *appItem = [NSMenuItem new];
  [menubar addItem:appItem];
  NSMenu *appMenu = [NSMenu new];
  [appMenu addItemWithTitle:@"Quit The Pearl Qatar"
                     action:@selector(terminate:)
              keyEquivalent:@"q"];
  appItem.submenu = appMenu;
  NSMenuItem *help = [menubar addItemWithTitle:@"Help" action:nil keyEquivalent:@""];
  help.submenu = [[NSMenu alloc] initWithTitle:@"Help"];
  NSMenuItem *guide = [help.submenu addItemWithTitle:@"Driving Map and Controls"
                                              action:@selector(openDrivingGuide:)
                                       keyEquivalent:@"/"];
  guide.target = delegate;
  guide.representedObject = [NSURL fileURLWithPath:
      [resources stringByAppendingPathComponent:@"guide/Map.pdf"]];
  return menubar;
}

static NSWindow *gameWindow(Engine &e, id<MTLDevice> device,
                            AppDelegate *delegate, SoundOutput *output) {
  NSWindow *window = [[NSWindow alloc]
      initWithContentRect:NSMakeRect(0, 0, e.opt.width, e.opt.height)
                styleMask:NSWindowStyleMaskTitled |
                          NSWindowStyleMaskClosable |
                          NSWindowStyleMaskResizable |
                          NSWindowStyleMaskMiniaturizable
                  backing:NSBackingStoreBuffered
                    defer:NO];
  window.releasedWhenClosed = NO;
  e.holdAtStart = true;
  window.title = @"The Pearl Qatar";
  window.contentAspectRatio = NSMakeSize(16, 9);
  PearlView *view = [[PearlView alloc] initWithFrame:window.contentView.bounds
                                              device:device];
  view.paused = YES;
  view.colorPixelFormat = MTLPixelFormatBGRA8Unorm_sRGB;
  view.framebufferOnly = YES;
  view->engine = &e;
  view->sound = output;
  view.delegate = view;
  [view updateCadence:NSProcessInfo.processInfo.thermalState];
  delegate.view = view;
  window.delegate = delegate;
  window.contentView = view;
  [window makeFirstResponder:view];
  return window;
}

// A launch from Finder has no terminal, so say why there. Captures never open a dialogue.
static int startFailed(const Options &o, const std::string &reason) {
  if (o.shot.empty() && o.shots.empty() && o.video.empty() && !o.frames) {
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    [NSApp activateIgnoringOtherApps:YES];
    NSAlert *alert = [NSAlert new];
    alert.alertStyle = NSAlertStyleCritical;
    alert.messageText = @"The Pearl Qatar";
    alert.informativeText = [NSString stringWithUTF8String:reason.c_str()];
    [alert addButtonWithTitle:@"Quit"];
    [alert runModal];
  }
  return 1;
}
// Video and audio never replace a file. Find that out before the city is built.
static bool outputReady(const char *kind, const std::string &path) {
  if (path.empty())
    return true;
  const auto slash = path.rfind('/');
  const std::string folder = slash == std::string::npos ? "." : path.substr(0, slash + 1);
  struct stat info;
  if (stat(folder.c_str(), &info) || !S_ISDIR(info.st_mode) ||
      access(folder.c_str(), W_OK | X_OK)) {
    fprintf(stderr, "Cannot write %s, its folder is missing or not writable: %s\n",
            kind, path.c_str());
    return false;
  }
  if (!lstat(path.c_str(), &info)) {
    fprintf(stderr, "Cannot write %s, the file already exists: %s\n", kind, path.c_str());
    return false;
  }
  return true;
}
int main(int argc, const char **argv) {
  @autoreleasepool {
    Options o;
    std::vector<std::string> arguments(argv + 1, argv + argc);
    if (!capture::parse(arguments, o)) {
      fprintf(stderr,
              "Usage: Pearl [--pose x z yaw-degrees] [--size W H] [--30fps | --60fps] "
              "[--shot file.png | --shots manifest] [--benchmark frames] "
              "[--demo | --tour | --causeway | --arrival | --venezia | --gateway | --eastbound | --floresta | --safliya] [--time seconds] "
              "[--vfov degrees] [--eye x y z yaw pitch [--show-car]] "
              "[--video file.mp4 [--audio file.wav] --seconds N --fps N] "
              "[--track file] [--sun x y z] [--haze] [--blue-sky] [--night]\n");
      return 2;
    }
    std::vector<Options> shots;
    if (!o.shots.empty()) {
      std::string error;
      if (!capture::manifest(o.shots, o, shots, error)) {
        fprintf(stderr, "%s\n", error.c_str());
        return 2;
      }
    }
    film::Track track;
    if (!o.track.empty()) {
      std::string error;
      if (!film::loadTrack(o.track, track, error)) {
        fprintf(stderr, "%s\n", error.c_str());
        return 2;
      }
    }
    if (!outputReady("video", o.video) || !outputReady("audio", o.audio))
      return 1;
    if (capture::sameOutput(o.video, o.audio)) {
      fprintf(stderr, "Video and audio name the same file: %s\n", o.audio.c_str());
      return 1;
    }
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    if (!device) {
      fprintf(stderr, "Metal unavailable\n");
      return startFailed(o, "The game could not start because this Mac has no graphics processor that it can use.");
    }
    std::string resources = NSBundle.mainBundle.resourcePath.UTF8String;
    Engine e;
    e.track = std::move(track);
    if (!e.init(device, resources, o))
      return startFailed(o, e.failure);
    if (!shots.empty())
      return captureShots(e, device, shots);
    for (int i = 0; i < int(o.timeOffset * 120); ++i)
      e.step();
    e.updateSound();
    if (!o.shot.empty() || !o.video.empty() || o.frames) {
      e.stats();
      return offline(e, device, o);
    }
    [NSApplication sharedApplication];
    __attribute__((objc_precise_lifetime)) AppDelegate *delegate =
        [AppDelegate new];
    NSApp.delegate = delegate;
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    NSApp.mainMenu = applicationMenu(delegate, NSBundle.mainBundle.resourcePath);
    SoundOutput *output = [[SoundOutput alloc] initWithParameters:&e.sound];
    __attribute__((objc_precise_lifetime)) NSWindow *window =
        gameWindow(e, device, delegate, output);
    NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
    id thermal = [center addObserverForName:NSProcessInfoThermalStateDidChangeNotification
                                     object:nil queue:NSOperationQueue.mainQueue
                                 usingBlock:^(NSNotification *) {
      [delegate.view updateCadence:NSProcessInfo.processInfo.thermalState];
    }];
    // An output change stops the audio engine. Start it again unless paused or muted.
    id rewired = [center addObserverForName:AVAudioEngineConfigurationChangeNotification
                                     object:output->audio queue:NSOperationQueue.mainQueue
                                 usingBlock:^(NSNotification *) {
      [output setActive:delegate.view->active];
    }];
    [window center];
    [window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
    [NSApp run];
    [center removeObserver:thermal];
    [center removeObserver:rewired];
    [delegate.view setGameActive:NO];
    return 0;
  }
}
