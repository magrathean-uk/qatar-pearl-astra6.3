#include "AppAudio.hpp"
#include "AppBlend.hpp"
#include "AppCommands.hpp"
#include "AppPlaces.hpp"
#include "AppSettings.hpp"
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
#include "WorldBuild.hpp"
#import <AVFoundation/AVFoundation.h>
#import <Cocoa/Cocoa.h>
#import <GameController/GameController.h>
#import <ImageIO/ImageIO.h>
#import <MetalKit/MetalKit.h>
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <exception>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
using namespace pearl;
namespace {
constexpr float pearlPi = 3.14159265358979323846f, dt = 1.f / 120.f;
constexpr float kRearYaw = 2.98f; // rad: from the driver's seat through the middle of the rear window
constexpr float kAcross = 15;     // m: how much nearer a lane must be to turn the car for it
constexpr float kJourney = 5;     // m: a shorter trip is not worth going back to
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
  Scene scene; // empty again once init has handed it to the renderer
  Fleet fleet;
  MapData map;
  appplaces::Index places;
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
  bool settling = false;    // P ended a drive: brake to a stop, unless the player drives
  bool settleIsola = false, settleRegis = false; // and whose lane it keeps meanwhile
  float lookBack = 0;       // 1 while X or the right stick button looks behind
  int district = -1;        // the last numbered start, -1 for the start of the launch
  // Where the player's own journey was when a drive or a start took the car away.
  Pose previous;
  bool hasPrevious = false;
  // The live view blends the last two steps. blendable is false after a placement.
  Pose shownFrom;
  std::vector<TrafficCar> trafficFrom, trafficShown;
  bool blendable = false;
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
    places.build(map);
    if (!isola.load(map) && o.causeway) {
      fprintf(stderr, "Missing or disconnected Ras Saihan route\n");
      return false;
    }
    if (!regisDrive.load(map) && o.arrival) {
      fprintf(stderr, "Missing or disconnected St Regis route\n");
      return false;
    }
    const WorldBuild world = buildWorld(scene, map);
    fprintf(stderr, "City built, ms:");
    for (const WorldStep &step : world.steps)
      fprintf(stderr, " %s %.0f", step.name, step.ms);
    fprintf(stderr, "\n");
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
    motion.setRoadSurface([roads = world.roads](Vec3 p) { return roads.onCarriageway(p.x, p.z, p.y); });
    const size_t walls = motion.setRoadBarriers(scene.barriers);
    fprintf(stderr, "Road wall faces %zu\n", walls);
    const size_t fixtures = applyWorldFixtures(motion, map, scene, world.signs);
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
    scene = {}; // the renderer and Motion hold their own copies
    failure.clear();
    return true;
  }
  // Whole steps, for the start of a launch with --time.
  void advance(float seconds) {
    for (int i = 0; i < int(seconds * 120); ++i)
      step();
    updateSound();
  }
  void centreView() {
    lookYaw = lookPitch = orbitYaw = orbitPitch = stickYaw = stickPitch = lookBack = 0;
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
  // After every placement of the car: nothing carries over from the last place.
  void placed() {
    reverser = {};
    settling = false;
    blendable = false;
  }
  // Before the car leaves for another place. A scripted drive is not the player's own journey.
  bool remember() {
    const bool scripted = opt.demo && (opt.tour || opt.causeway || opt.arrival || driveStart);
    if (scripted || motion.telemetry().odometer < kJourney)
      return false;
    previous = motion.player();
    return hasPrevious = true;
  }
  bool returnToPrevious() {
    if (!hasPrevious)
      return false;
    endTour();
    opt.demo = false;
    motion.reset(previous.p, previous.yaw);
    placed();
    holdAtStart = true;
    centreView();
    return true;
  }
  // Delete: the nearest lane, facing the same way if one is near, and held there.
  // Stops a scripted tour, preserves an explicitly selected plain drive.
  void recover() {
    const Pose here = motion.player();
    Pose lane = motion.spawnNear(here.p, here.yaw);
    // A car that stands across the road belongs on this road, not on a side street.
    for (float side : {-.5f * pearlPi, .5f * pearlPi}) {
      const Pose other = motion.spawnNear(here.p, here.yaw + side);
      if (motion.onRoad(other.p) && length(other.p - here.p) + kAcross < length(lane.p - here.p))
        lane = other;
    }
    if (!motion.onRoad(lane.p)) {
      restart();
      return;
    }
    if (remember())
      previous = lane;
    endTour();
    motion.reset(lane.p, lane.yaw);
    placed();
    holdAtStart = true;
    centreView();
  }
  // Shift-Delete: the last numbered start, or the start of the launch.
  void restart() {
    if (district >= 0) {
      jump(district);
      return;
    }
    remember();
    endTour();
    reset();
    holdAtStart = true;
    centreView();
  }
  // T: the full tour from spawn 1, hands-free, camera centred, seamless (no HUD).
  void startTour() {
    remember();
    opt.causeway = opt.arrival = false;
    driveStart = 0;
    if (!locations.empty() && !locations[0].empty)
      motion.reset(locations[0].p, locations[0].yaw);
    else
      motion.reset({tour::startX, 0, tour::startZ}, tour::startYawDeg * pearlPi / 180);
    placed();
    centreView();
    opt.demo = opt.tour = true;
    director.start();
  }
  // I: start or restart on the eastbound approach to the Ras Saihan bridge.
  void startCauseway() {
    if (!isola.ready())
      return;
    remember();
    isola.start(motion);
    placed();
    endTour();
    centreView();
    opt.demo = opt.causeway = true;
  }
  // J: from Hayr Umm Al Shawaheen to the St Regis drop-off.
  void startArrival() {
    if (!regisDrive.ready())
      return;
    remember();
    regisDrive.start(motion);
    placed();
    endTour();
    centreView();
    opt.demo = opt.arrival = true;
    regisLook.enabled = true;
  }
  // V, G, E, F and K: the measured start of "--pose x z yaw --demo" (docs/DriveStarts.md).
  // Ends any other drive, centres the view and arms the plain P autopilot.
  // Light, camera choice and audio stay.
  void startDrive(const drivestarts::Start &s) {
    const Pose at = capture::startPose(s);
    remember();
    endTour();
    motion.reset(at.p, at.yaw);
    placed();
    centreView();
    opt.demo = true;
    driveStart = s.id;
  }
  // P: simple hands-free drive on/off; ends any tour script. Off brings the car
  // to rest in its lane.
  void toggleDemo() {
    bool enable = !opt.demo;
    settleIsola = opt.causeway;
    settleRegis = opt.arrival;
    endTour();
    opt.demo = enable;
    settling = !enable;
  }
  void reset() {
    placed();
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
    orbitYaw = orbitPitch = stickYaw = stickPitch = lookBack = 0;
    district = -1;
    hasPrevious = false;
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
      remember();
      endTour();
      motion.reset(locations[n].p, locations[n].yaw);
      placed();
      district = n;
      holdAtStart = true;
      centreView();
    }
  }
  // The numbered start before (-1) or after (1) the last one.
  void changeStart(int by) {
    const int count = int(locations.size());
    for (int i = 0, n = std::max(district, 0); i < count; ++i) {
      n = (n + by + count) % count;
      if (!locations[n].empty) {
        jump(n);
        return;
      }
    }
  }
  // Moving under the player's own control: a stray key must not take the car away.
  bool underway() const {
    return !opt.demo && std::fabs(motion.player().speed) >= reverseinput::kStill;
  }
  void setCamera(int n) {
    camera = n;
    centreView();
  }
  // Selects daylight even after dark.
  void setLight(int slot) {
    night = false;
    sunSlot = slot;
  }
  // Every command except the sound, which belongs to the view.
  void perform(appinput::Command c) {
    using appinput::Command;
    if (const auto *start = appinput::driveStart(c)) {
      startDrive(*start);
      return;
    }
    if (c >= Command::Start1 && c <= Command::Start10) {
      jump(int(c) - int(Command::Start1));
      return;
    }
    switch (c) {
    case Command::Camera: setCamera((camera + 1) % 3); break;
    case Command::HandsFree: toggleDemo(); break;
    case Command::Light: setLight((sunSlot + 1) % film::sunPresets); break;
    case Command::Night: night = !night; break; // a second press restores the last daylight setting
    case Command::Haze: haze = !haze; break;
    case Command::BlueSky: blueSky = !blueSky; break;
    case Command::Recover: recover(); break;
    case Command::Restart: restart(); break;
    case Command::Previous: returnToPrevious(); break;
    case Command::Tour: startTour(); break;
    case Command::Isola: startCauseway(); break;
    case Command::StRegis: startArrival(); break;
    case Command::StartBefore: changeStart(-1); break;
    case Command::StartAfter: changeStart(1); break;
    default: break;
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
    if (tour::takeover(manual))
      settling = false;
    if (opt.takeOver(manual)) {
      director.cancel();
      driveStart = 0;
    }
  }
  // P switched off: the lane of the drive that ended, down to a stop.
  Controls settle(bool &park) {
    const Controls pilot = settleRegis   ? regisDrive.step(motion, dt)
                           : settleIsola ? isola.step(motion, dt)
                                         : motion.autopilot();
    const Controls c = reverseinput::settle(pilot, motion.player().speed, park);
    settling = !park;
    return c;
  }
  void step(GCExtendedGamepad *g = nil) {
    Controls manual = keyboard();
    const bool back = keys[1] || keys[125]; // S or Down; the left trigger stays a pure brake
    float pad = 0, lookX = 0, lookY = 0;    // pad: left trigger, kept apart so it vetoes S reverse
    bool behind = keys[appinput::kLookBack];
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
      behind |= bool(g.rightThumbstickButton.pressed);
      lookX = g.rightThumbstick.xAxis.value;
      lookY = g.rightThumbstick.yAxis.value;
      tour::deadZone(lookX, lookY, .18f);
    }
    takeOver(manual);
    // Right stick: a held look that springs back to centre on release.
    stickYaw = tour::spring(stickYaw, lookX * std::abs(lookX) * 1.75f, 9.f, dt);
    stickPitch =
        tour::spring(stickPitch, lookY * std::abs(lookY) * .55f, 9.f, dt);
    lookBack = tour::spring(lookBack, behind ? 1.f : 0.f, 8.f, dt);
    if (!behind && lookBack < .001f)
      lookBack = 0;
    if (regisLook.enabled || regisLook.yaw || regisLook.pitch)
      regisLook.step(motion.player().p, opt.arrival && !camera && !lookYaw && !lookPitch &&
                     !lookX && !lookY, dt);
    bool park = false;
    if (opt.demo || settling)
      reverser = {};
    Controls pilot = opt.arrival ? regisDrive.step(motion, dt)
                     : opt.causeway ? isola.step(motion, dt)
                     : opt.demo ? motion.autopilot()
                     : settling ? settle(park)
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
    // Letting go after a stop or a reverse parks the same way, so no idle creep follows.
    if (park) holdAtStart = true;
    if (opt.demo || c.throttle > 0 || c.reverse) holdAtStart = false;
    if (holdAtStart) c.handbrake = true;
    motion.step(dt, c);
    time += dt;
    ++soundUpdate;
    updateSound();
  }
  // One step of the live view, which then draws between this step and the last one.
  void stepLive(GCExtendedGamepad *g) {
    shownFrom = motion.player();
    trafficFrom = motion.traffic();
    blendable = true;
    step(g);
  }
  // part: how far the display is from the last step but one (0) to the last step (1).
  Frame liveFrame(float part) {
    const Pose now = motion.player();
    if (!blendable || appblend::cut(shownFrom, now))
      return frame();
    appblend::between(trafficFrom, motion.traffic(), part, trafficShown);
    return frame(appblend::between(shownFrom, now, part), trafficShown, time - (1 - part) * dt);
  }
  Frame frame() { return frame(motion.player(), motion.traffic(), time); }
  Frame frame(const Pose &p, const std::vector<TrafficCar> &cars, float at) {
    Frame f;
    f.time = at;
    auto basis = render::rotation(p.yaw, p.pitch, p.roll);
    Vec3 offset = camera == 0   ? Vec3{-.365f, 1.635f, .08f}
                  : camera == 1 ? Vec3{0, 3.4f, 8.f}
                                : Vec3{0, 1.55f, -2.5f};
    float headYaw = stickYaw + director.yaw(),
          headPitch = stickPitch + director.pitch();
    float turned = lookYaw, raised = lookPitch, level = 1;
    if (camera == 0) {
      headYaw += regisLook.yaw;
      headPitch += regisLook.pitch;
    }
    if (lookBack > 0) {
      // Looking behind takes over from every other look and gives it back on release.
      const float ahead = 1 - lookBack, rear = camera == 0 ? kRearYaw : pearlPi;
      headYaw = ahead * headYaw + lookBack * rear;
      headPitch *= ahead;
      turned *= ahead;
      raised *= ahead;
      level = std::cos(lookBack * rear); // nose up is tail down
    }
    if (camera == 0) {
      // A small lean as the seated driver turns to the side. The horizon
      // stays level and the independent measurement camera is unaffected.
      float turn = std::sin(std::clamp(headYaw + turned, -1.57f, 1.57f));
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
      if (lookBack > 0)
        spin += lookBack * (std::copysign(pearlPi, spin) - spin);
      basis = render::rotation(p.yaw + spin, p.pitch * level, p.roll * level);
      offset = {0, reach * std::sin(lift), reach * std::cos(lift)};
      headYaw = spin;
      headPitch = base - lift;
    }
    if (camera == 2 && lookBack > 0) {
      // Round the outside of the car to the tail, just clear of the bodywork.
      const float spin = lookBack * pearlPi, reach = 2.5f + .2f * lookBack;
      offset = {reach * std::sin(spin), offset.y, -reach * std::cos(spin)};
    }
    f.camera.p = p.p + basis * offset;
    f.camera.yaw = p.yaw + turned + headYaw;
    f.camera.pitch =
        p.pitch * level + raised + headPitch + (camera == 1 ? -.12f : 0);
    f.camera.roll = p.roll * level;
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
      vehicles::drawVehicles(f, fleet, p, cars, false, vehicles::groundOf(motion));
    else if (opt.eye || filmed) {
      // Request the fleet with an out-of-sight player while retaining traffic.
      Pose hidden = p;
      hidden.p = {1e8f, 1e8f, 1e8f};
      vehicles::drawVehicles(f, fleet, hidden, cars, false, vehicles::groundOf(motion));
    } else
      // Wheels sit on Motion's ground for this draw only (docs/TyreGap.md).
      vehicles::drawVehicles(f, fleet, p, cars, camera == 0, vehicles::groundOf(motion));
    animateStreetLife(f, f.camera, at);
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
id<MTLTexture> stillTarget(id<MTLDevice> device, NSUInteger width, NSUInteger height) {
  MTLTextureDescriptor *td = [MTLTextureDescriptor
      texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB
                                   width:width
                                  height:height
                               mipmapped:NO];
  td.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
  td.storageMode = MTLStorageModeShared;
  return [device newTextureWithDescriptor:td];
}
// Resolve a still at one frozen simulation state; each output starts with
// independent history, including equal-time and reordered manifest entries.
id<MTLCommandBuffer>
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
// A new, empty file for a picture. O_EXCL takes only a name that is free, also when
// two copies of the game save in the same second.
NSURL *newPicture(NSURL *folder, const appplaces::Place &place) {
  char stamp[32] = "";
  const time_t now = time(nullptr);
  struct tm local {};
  localtime_r(&now, &local);
  strftime(stamp, sizeof stamp, "%Y-%m-%d %H.%M.%S", &local);
  for (int copy = 1; copy < 1000; ++copy) {
    NSURL *file = [folder URLByAppendingPathComponent:@(appplaces::pictureName(place, stamp, copy).c_str())];
    const int made = open(file.fileSystemRepresentation, O_CREAT | O_EXCL | O_WRONLY, 0644);
    if (made >= 0) {
      close(made);
      return file;
    }
    if (errno != EEXIST)
      break;
  }
  return nil;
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
  appinput::Presses buttons; // gamepad
  NSMutableArray<id<MTLCommandBuffer>> *recent; // submitted frames, oldest first
  int failedFrames;                             // in a row
  NSString *frameError;
  BOOL stopped; // too many failed frames; the game only waits to quit
  NSUserDefaults *store;       // nil: this launch remembers nothing
  int renderHeight;            // src/AppSettings.hpp, 0 for every pixel
  CFTimeInterval titleDue;     // when the title bar next needs a look
  CFTimeInterval noticeEnd;    // and until when it shows a message instead
}
- (void)setGameActive:(BOOL)value;
- (void)perform:(appinput::Command)command;
- (appsettings::Settings)settings;
- (void)choose:(NSString *)name value:(int)value;
- (void)fitDrawable;
- (void)drawOnce;
- (void)announce:(NSString *)text;
- (NSURL *)savePictureIn:(NSURL *)folder;
+ (NSString *)labelForKey:(unsigned short)code;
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
    buttons.release();
    engine->blendable = false;
    last = 0;
    accumulated = 0;
    noticeEnd = 0;
  }
  [sound setActive:value];
  [self showPlace];
}
// The street and the district in the title bar. The driving view itself shows no text.
- (void)showPlace {
  const CFTimeInterval now = CACurrentMediaTime();
  if (!engine || now < noticeEnd)
    return;
  const Pose p = engine->motion.player();
  NSString *text = @(appplaces::title(engine->places.at(p.p, p.yaw)).c_str());
  if (!active)
    text = [text stringByAppendingString:@" (Paused)"];
  if (![text isEqualToString:self.window.title])
    self.window.title = text;
  titleDue = now + 1;
}
// A short message in the title bar, in place of the street for a moment.
- (void)announce:(NSString *)text {
  self.window.title = text;
  noticeEnd = CACurrentMediaTime() + 4;
}
// MTKView would take every pixel of the display. The layer scales a smaller picture up.
// The view's own conversion to pixels follows the drawable size set here, so the
// size of the display comes from the window. Otherwise a lower limit could never be lifted.
- (void)fitDrawable {
  if (!engine)
    return;
  const CGFloat scale = self.window ? self.window.backingScaleFactor : NSScreen.mainScreen.backingScaleFactor;
  const auto size = appsettings::drawn(self.bounds.size.width * scale, self.bounds.size.height * scale, renderHeight);
  self.autoResizeDrawable = NO;
  self.drawableSize = CGSizeMake(size.width, size.height);
}
- (void)setFrameSize:(NSSize)size {
  [super setFrameSize:size];
  [self fitDrawable];
}
- (void)viewDidMoveToWindow {
  [super viewDidMoveToWindow];
  [self fitDrawable];
}
- (void)viewDidChangeBackingProperties {
  [super viewDidChangeBackingProperties];
  [self fitDrawable];
}
// The character on a key in the player's own layout: Z for the W position on a
// French keyboard. For menus and help that name a driving key.
+ (NSString *)labelForKey:(unsigned short)code {
  CGEventRef key = CGEventCreateKeyboardEvent(nullptr, code, true);
  if (!key)
    return @"";
  CGEventSetFlags(key, CGEventFlags(0));
  NSString *label = [NSEvent eventWithCGEvent:key].charactersIgnoringModifiers.uppercaseString;
  CFRelease(key);
  return label ?: @"";
}
// The one way in for a key, a gamepad button or a menu item.
- (void)perform:(appinput::Command)command {
  const auto before = [self settings];
  if (command == appinput::Command::Sound) {
    sound->muted = !sound->muted;
    [sound setActive:active];
  } else
    engine->perform(command);
  [self remember:before];
}
- (appsettings::Settings)settings {
  appsettings::Settings s;
  s.camera = engine->camera;
  s.light = engine->sunSlot;
  s.night = engine->night;
  s.haze = engine->haze;
  s.blueSky = engine->blueSky;
  s.muted = sound && sound->muted;
  s.rate = engine->opt.liveFps;
  s.angle = int(std::lround(engine->opt.vfov));
  s.height = renderHeight;
  return s;
}
// Stores only what the player has just changed, so an option of this launch does not
// become the setting of the next one.
- (void)remember:(const appsettings::Settings &)before {
  const auto now = [self settings];
  for (const auto &f : appsettings::fields)
    if (now.*f.value != before.*f.value)
      [store setInteger:now.*f.value forKey:@(f.name)];
}
// A value that no key sets directly, chosen in the View menu by its stored name.
- (void)choose:(NSString *)name value:(int)value {
  const auto before = [self settings];
  if ([name isEqualToString:@"camera"])
    engine->setCamera(value);
  else if ([name isEqualToString:@"light"])
    engine->setLight(value);
  else if ([name isEqualToString:@"fieldOfView"])
    engine->opt.vfov = float(value);
  else if ([name isEqualToString:@"frameRate"]) {
    engine->opt.liveFps = value;
    [self updateCadence:NSProcessInfo.processInfo.thermalState];
  } else if ([name isEqualToString:@"renderHeight"]) {
    renderHeight = value;
    [self fitDrawable];
  }
  [self remember:before];
}
- (void)keyDown:(NSEvent *)e {
  // Ignore repeats even after focus returns. Only a fresh press may latch a key.
  if (!active || e.isARepeat || (e.modifierFlags & NSEventModifierFlagCommand))
    return;
  unsigned k = e.keyCode;
  if (k < 256)
    engine->keys[k] = true;
  engine->takeOver(engine->keyboard()); // also catch taps between physics ticks
  NSString *text = e.charactersIgnoringModifiers;
  const bool shift = (e.modifierFlags & NSEventModifierFlagShift) != 0;
  const auto command = appinput::command(k, text.length ? [text characterAtIndex:0] : 0, shift);
  // The drives lie next to the pedals, so a journey ends only with Shift.
  if (appinput::leaves(command) && !shift && engine->underway())
    return;
  [self perform:command];
}
- (void)readButtons:(GCExtendedGamepad *)g {
  if (!g) {
    buttons.release();
    return;
  }
  unsigned held = 0;
  auto read = [&](appinput::Button b, GCControllerButtonInput *input) {
    if (input.pressed)
      held |= 1u << b;
  };
  read(appinput::Y, g.buttonY);
  read(appinput::X, g.buttonX);
  read(appinput::LeftShoulder, g.leftShoulder);
  read(appinput::RightShoulder, g.rightShoulder);
  read(appinput::Up, g.dpad.up);
  read(appinput::Down, g.dpad.down);
  read(appinput::Left, g.dpad.left);
  read(appinput::Menu, g.buttonMenu);
  const unsigned pressed = buttons.update(held);
  for (unsigned b = 0; b < appinput::Buttons; ++b) {
    if (!(pressed & (1u << b)))
      continue;
    const auto command = appinput::command(appinput::Button(b));
    if (!appinput::leaves(command) || !engine->underway())
      [self perform:command];
  }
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
// The first frame, so that the city stands behind a sheet or another window.
- (void)drawOnce {
  active = YES;
  [self draw];
  active = NO;
}
// The view as it stands, at 3840 x 2160. Returns the new file, or nil.
- (NSURL *)savePictureIn:(NSURL *)folder {
  if (stopped)
    return nil;
  NSURL *file = nil;
  @autoreleasepool {
    const Frame shown = engine->liveFrame(float(accumulated / dt));
    const Pose p = engine->motion.player();
    id<MTLTexture> large = stillTarget(self.device, 3840, 2160);
    if (large && renderStill(engine->renderer, large, shown))
      file = newPicture(folder, engine->places.at(p.p, p.yaw));
    if (file && !savePNG(large, file.fileSystemRepresentation)) {
      unlink(file.fileSystemRepresentation);
      file = nil;
    }
    // The renderer has one temporal history and it now holds the large picture. Settle the
    // same view again at the size of the window, so that the drive goes on without a flicker.
    const CGSize size = self.drawableSize;
    id<MTLTexture> live = stillTarget(self.device, std::max(1., size.width), std::max(1., size.height));
    if (!live || !renderStill(engine->renderer, live, shown))
      engine->renderer.resetTemporalHistory();
  }
  last = 0; // no game time has passed
  return file;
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
  [self readButtons:pad];
  while (accumulated >= dt) {
    engine->stepLive(pad);
    accumulated -= dt;
  }
  id<CAMetalDrawable> d = view.currentDrawable;
  if (d) {
    id<MTLCommandBuffer> frame = engine->renderer.draw(
        d.texture, engine->liveFrame(float(accumulated / dt)), d);
    if (!recent)
      recent = [NSMutableArray new];
    if (frame)
      [recent addObject:frame];
    else
      [self frameFailed:@"the frame could not be prepared"];
  }
  if (now >= titleDue)
    [self showPlace];
}
@end
// Keys and what they do, for the sheet of the first launch and the Help menu.
static NSAlert *guideAlert() {
  NSString *pedals = [@[ [PearlView labelForKey:13], [PearlView labelForKey:0], [PearlView labelForKey:1],
                         [PearlView labelForKey:2] ] componentsJoinedByString:@" "];
  NSArray<NSArray<NSString *> *> *rows = @[
    @[ [pedals stringByAppendingString:@" or arrows"], @"Accelerate, steer, brake. The brake backs up from a stop" ],
    @[ @"Space", @"Handbrake" ],
    @[ @"T", @"Let the car show you the canals. Any driving key takes over" ],
    @[ @"P", @"Hands-free driving on or off" ],
    @[ @"C", @"Change the view. Drag to look around" ],
    @[ @"N and L", @"Night, and the next daylight" ],
    @[ @"Delete", @"Put the car back on the nearest lane" ],
  ];
  NSMutableArray<NSArray<NSView *> *> *cells = [NSMutableArray new];
  for (NSArray<NSString *> *row in rows) {
    NSTextField *key = [NSTextField labelWithString:row[0]], *action = [NSTextField labelWithString:row[1]];
    key.font = [NSFont boldSystemFontOfSize:NSFont.systemFontSize];
    [cells addObject:@[ key, action ]];
  }
  NSGridView *grid = [NSGridView gridViewWithViews:cells];
  grid.rowSpacing = 6;
  grid.columnSpacing = 16;
  const NSSize size = grid.fittingSize;
  grid.frame = NSMakeRect(0, 0, size.width, size.height);
  NSAlert *alert = [NSAlert new];
  alert.messageText = @"Drive The Pearl";
  alert.informativeText = @"The Drive and View menus list every drive, view and light with its key.";
  alert.accessoryView = grid;
  [alert addButtonWithTitle:@"Start Driving"];
  [alert addButtonWithTitle:@"Open Driving Map"];
  // Command-Q also works while the sheet is up.
  alert.window.preventsApplicationTerminationWhenModal = NO;
  return alert;
}
@interface AppDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate, NSMenuItemValidation> {
  BOOL menuOpen;
}
@property(nonatomic, strong) PearlView *view; // nil until the city is built
@property(nonatomic, strong) NSWindow *window;
@property(nonatomic, strong) NSUserDefaults *store; // nil: this launch remembers nothing
@property(nonatomic, strong) NSURL *drivingMap;
@property(nonatomic, strong) NSURL *credits;
@property(nonatomic, strong) NSMenu *starts; // filled from spawns.txt
@end
@implementation AppDelegate
- (void)openFile:(NSURL *)url {
  if (!url.isFileURL || ![NSWorkspace.sharedWorkspace openURL:url])
    NSBeep();
}
- (void)openDrivingGuide:(id)sender { [self openFile:self.drivingMap]; }
- (void)openCredits:(id)sender { [self openFile:self.credits]; }
- (void)showAbout:(id)sender {
  NSString *text = [NSString stringWithContentsOfURL:self.credits encoding:NSUTF8StringEncoding error:nil];
  NSMutableDictionary<NSAboutPanelOptionKey, id> *options = [NSMutableDictionary new];
  if (text)
    options[NSAboutPanelOptionCredits] = [[NSAttributedString alloc]
        initWithString:text
            attributes:@{
              NSFontAttributeName : [NSFont systemFontOfSize:NSFont.smallSystemFontSize],
              NSForegroundColorAttributeName : NSColor.labelColor
            }];
  [NSApp orderFrontStandardAboutPanelWithOptions:options];
}
// The sheet takes the keyboard, so the game waits behind it like behind any other window.
- (void)showGuide:(id)sender {
  if (!self.window || self.window.attachedSheet)
    return;
  [guideAlert() beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse answer) {
    [self.store setBool:YES forKey:@"guideShown"];
    if (answer == NSAlertSecondButtonReturn)
      [self openDrivingGuide:nil];
  }];
}
- (void)gameCommand:(NSMenuItem *)sender {
  // Chosen on purpose, so a drive or a start needs no Shift here.
  [self.view perform:appinput::Command(sender.tag)];
}
- (void)chooseSetting:(NSMenuItem *)sender {
  [self.view choose:sender.representedObject value:int(sender.tag)];
}
- (void)savePicture:(id)sender {
  NSEvent *event = NSApp.currentEvent;
  if (event.type == NSEventTypeKeyDown && event.isARepeat)
    return; // Command-S held down is one picture
  NSURL *folder = [NSFileManager.defaultManager URLForDirectory:NSPicturesDirectory
                                                       inDomain:NSUserDomainMask
                                              appropriateForURL:nil
                                                         create:YES
                                                          error:nil];
  NSURL *file = folder ? [self.view savePictureIn:folder] : nil;
  if (file) {
    [self.view announce:[@"Saved in Pictures: " stringByAppendingString:file.lastPathComponent]];
    return;
  }
  NSAlert *alert = [NSAlert new];
  alert.messageText = @"The picture could not be saved.";
  alert.informativeText = @"Check that there is free space and that the Pictures folder can be changed.";
  [alert beginSheetModalForWindow:self.window completionHandler:nil];
}
- (BOOL)validateMenuItem:(NSMenuItem *)item {
  const SEL action = item.action;
  if (action == @selector(showGuide:))
    return self.window && !self.window.attachedSheet;
  const bool setting = action == @selector(chooseSetting:), command = action == @selector(gameCommand:);
  if (!setting && !command && action != @selector(savePicture:))
    return YES;
  PearlView *view = self.view;
  if (!view || view->stopped || self.window.attachedSheet)
    return NO;
  const auto now = [view settings];
  bool on = false;
  if (setting) {
    for (const auto &f : appsettings::fields)
      if ([item.representedObject isEqualToString:@(f.name)])
        on = now.*f.value == item.tag;
    // At night no daylight is in use, although the last one comes back with N.
    if (now.night && [item.representedObject isEqualToString:@"light"])
      on = false;
  } else if (command) {
    using appinput::Command;
    switch (Command(item.tag)) {
    case Command::HandsFree: on = view->engine->opt.demo; break;
    case Command::Night: on = now.night; break;
    case Command::Haze: on = now.haze; break;
    case Command::BlueSky: on = now.blueSky; break;
    case Command::Sound: on = now.muted; break;
    case Command::Previous: return view->engine->hasPrevious;
    default: break;
    }
  }
  item.state = on ? NSControlStateValueOn : NSControlStateValueOff;
  return YES;
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)app {
  (void)app;
  return YES;
}
- (void)refreshActivity {
  NSWindow *w = self.view.window;
  BOOL visible = (w.occlusionState & NSWindowOcclusionStateVisible) != 0;
  [self.view setGameActive:NSApp.isActive && w.isKeyWindow && visible && !w.miniaturized && !menuOpen];
}
// An open menu swallows the key-up of a held pedal, so the game waits until it closes.
- (void)menuOpened:(NSNotification *)n {
  menuOpen = YES;
  [self.view setGameActive:NO];
}
- (void)menuClosed:(NSNotification *)n {
  menuOpen = NO;
  [self refreshActivity];
}
- (void)applicationDidBecomeActive:(NSNotification *)n { [self refreshActivity]; }
- (void)applicationWillResignActive:(NSNotification *)n { [self.view setGameActive:NO]; }
- (void)applicationWillTerminate:(NSNotification *)n {
  if (self.view) {
    [self.view setGameActive:NO];
    return;
  }
  // The builders still run on their own thread. The exit handlers would take their
  // tables away, so leave without them. There is nothing to save but the settings.
  [self.store synchronize];
  _exit(0);
}
- (void)windowDidBecomeKey:(NSNotification *)n { [self refreshActivity]; }
- (void)windowDidResignKey:(NSNotification *)n { [self.view setGameActive:NO]; }
- (void)windowWillMiniaturize:(NSNotification *)n { [self.view setGameActive:NO]; }
- (void)windowDidDeminiaturize:(NSNotification *)n { [self refreshActivity]; }
- (void)windowDidChangeOcclusionState:(NSNotification *)n { [self refreshActivity]; }
// The window keeps 16:9. A full screen has its own shape; setting increments lifts the ratio.
- (void)windowWillEnterFullScreen:(NSNotification *)n {
  [n.object setContentResizeIncrements:NSMakeSize(1, 1)];
}
- (void)windowDidExitFullScreen:(NSNotification *)n { [n.object setContentAspectRatio:NSMakeSize(16, 9)]; }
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
// Removes the unfinished movie on every early return; no effect once it is complete.
struct UnfinishedVideo {
  AVAssetWriter *writer = nil;
  ~UnfinishedVideo() { [writer cancelWriting]; }
};
static int offline(Engine &e, id<MTLDevice> device, const Options &o) {
  id<MTLTexture> texture = stillTarget(device, o.width, o.height);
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
  id<MTLTexture> target = stillTarget(device, base.width, base.height);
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
static NSMenu *submenu(NSMenu *menu, NSString *title) {
  NSMenuItem *item = [menu addItemWithTitle:title action:nil keyEquivalent:@""];
  item.submenu = [[NSMenu alloc] initWithTitle:title];
  return item.submenu;
}
// The game's own keys stand in the title. As key equivalents without Command they
// would act before keyDown sees them: again on every repeat, and without the Shift
// that protects a journey.
static void addCommand(NSMenu *menu, AppDelegate *delegate, NSString *title, appinput::Command command) {
  if (const char key = appinput::letter(command))
    title = [title stringByAppendingFormat:@" (%c)", key];
  NSMenuItem *item = [menu addItemWithTitle:title action:@selector(gameCommand:) keyEquivalent:@""];
  item.target = delegate;
  item.tag = NSInteger(command);
}
static void addSetting(NSMenu *menu, AppDelegate *delegate, NSString *title, NSString *name, int value) {
  NSMenuItem *item = [menu addItemWithTitle:title action:@selector(chooseSetting:) keyEquivalent:@""];
  item.target = delegate;
  item.representedObject = name;
  item.tag = value;
}
static void addStarts(AppDelegate *delegate, const std::vector<Spawn> &locations) {
  [delegate.starts removeAllItems];
  for (int i = 0; i < std::min(int(locations.size()), int(std::size(appinput::numbers))); ++i) {
    if (locations[i].empty)
      continue;
    NSString *name = [@(locations[i].label.c_str())
        stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
    addCommand(delegate.starts, delegate, [NSString stringWithFormat:@"%@ (%d)", name ?: @"Start", (i + 1) % 10],
               appinput::Command(int(appinput::Command::Start1) + i));
  }
}
static NSMenu *applicationMenu(AppDelegate *delegate, NSString *resources) {
  using appinput::Command;
  NSMenu *bar = [NSMenu new];
  delegate.drivingMap = [NSURL fileURLWithPath:[resources stringByAppendingPathComponent:@"guide/Map.pdf"]];
  delegate.credits = [NSURL fileURLWithPath:[resources stringByAppendingPathComponent:@"guide/Credits.txt"]];

  NSMenu *app = submenu(bar, @"The Pearl Qatar");
  [app addItemWithTitle:@"About The Pearl Qatar" action:@selector(showAbout:) keyEquivalent:@""].target = delegate;
  [app addItem:NSMenuItem.separatorItem];
  [app addItemWithTitle:@"Hide The Pearl Qatar" action:@selector(hide:) keyEquivalent:@"h"];
  [app addItemWithTitle:@"Hide Others" action:@selector(hideOtherApplications:) keyEquivalent:@"h"]
      .keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagOption;
  [app addItemWithTitle:@"Show All" action:@selector(unhideAllApplications:) keyEquivalent:@""];
  [app addItem:NSMenuItem.separatorItem];
  [app addItemWithTitle:@"Quit The Pearl Qatar" action:@selector(terminate:) keyEquivalent:@"q"];

  NSMenu *file = submenu(bar, @"File");
  [file addItemWithTitle:@"Save Picture" action:@selector(savePicture:) keyEquivalent:@"s"].target = delegate;
  [file addItem:NSMenuItem.separatorItem];
  [file addItemWithTitle:@"Close Window" action:@selector(performClose:) keyEquivalent:@"w"];

  NSMenu *drive = submenu(bar, @"Drive");
  addCommand(drive, delegate, @"Hands-Free Driving", Command::HandsFree);
  [drive addItem:NSMenuItem.separatorItem];
  addCommand(drive, delegate, @"Canal Tour", Command::Tour);
  addCommand(drive, delegate, @"Isola Dana", Command::Isola);
  addCommand(drive, delegate, @"St Regis Arrival", Command::StRegis);
  addCommand(drive, delegate, @"Corso Venezia", Command::Venezia);
  addCommand(drive, delegate, @"Porto Gateway", Command::Gateway);
  addCommand(drive, delegate, @"Viva Bahriya", Command::Eastbound);
  addCommand(drive, delegate, @"Floresta Gardens", Command::Floresta);
  addCommand(drive, delegate, @"Al Safliya Kiosks", Command::Safliya);
  [drive addItem:NSMenuItem.separatorItem];
  delegate.starts = submenu(drive, @"Start From");
  addCommand(drive, delegate, @"Return to Where I Was", Command::Previous);
  addCommand(drive, delegate, @"Return to the Last Start (Shift-Delete)", Command::Restart);
  addCommand(drive, delegate, @"Put Back on the Nearest Lane (Delete)", Command::Recover);

  NSMenu *view = submenu(bar, @"View");
  addCommand(view, delegate, @"Next View", Command::Camera);
  addSetting(view, delegate, @"Cockpit", @"camera", 0);
  addSetting(view, delegate, @"Chase", @"camera", 1);
  addSetting(view, delegate, @"Bonnet", @"camera", 2);
  [view addItem:NSMenuItem.separatorItem];
  addCommand(view, delegate, @"Next Daylight", Command::Light);
  addSetting(view, delegate, @"Morning", @"light", 0);
  addSetting(view, delegate, @"Dawn", @"light", 1);
  addSetting(view, delegate, @"Evening", @"light", 2);
  addSetting(view, delegate, @"Boulevard Afternoon", @"light", 3);
  [view addItem:NSMenuItem.separatorItem];
  addCommand(view, delegate, @"Night", Command::Night);
  addCommand(view, delegate, @"Marine Haze", Command::Haze);
  addCommand(view, delegate, @"Blue Sky", Command::BlueSky);
  [view addItem:NSMenuItem.separatorItem];
  NSMenu *angle = submenu(view, @"Field of View");
  addSetting(angle, delegate, @"Narrow", @"fieldOfView", 45);
  addSetting(angle, delegate, @"Normal", @"fieldOfView", 50);
  addSetting(angle, delegate, @"Wide", @"fieldOfView", 55);
  addSetting(angle, delegate, @"Very Wide", @"fieldOfView", 60);
  NSMenu *rate = submenu(view, @"Frame Rate");
  addSetting(rate, delegate, @"60 Frames a Second", @"frameRate", 60);
  addSetting(rate, delegate, @"30 Frames a Second, Lower Power", @"frameRate", 30);
  NSMenu *size = submenu(view, @"Resolution");
  addSetting(size, delegate, @"Up to 1920 \u00d7 1080, Faster", @"renderHeight", 1080);
  addSetting(size, delegate, @"Up to 2560 \u00d7 1440", @"renderHeight", 1440);
  addSetting(size, delegate, @"Full Resolution", @"renderHeight", 0);
  [view addItem:NSMenuItem.separatorItem];
  [view addItemWithTitle:@"Enter Full Screen" action:@selector(toggleFullScreen:) keyEquivalent:@"f"]
      .keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagControl;

  addCommand(submenu(bar, @"Sound"), delegate, @"Mute", Command::Sound);

  NSMenu *window = submenu(bar, @"Window");
  [window addItemWithTitle:@"Minimise" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
  [window addItemWithTitle:@"Zoom" action:@selector(performZoom:) keyEquivalent:@""];
  NSApp.windowsMenu = window;

  NSMenu *help = submenu(bar, @"Help");
  [help addItemWithTitle:@"How to Drive" action:@selector(showGuide:) keyEquivalent:@""].target = delegate;
  [help addItemWithTitle:@"Driving Map and Controls" action:@selector(openDrivingGuide:) keyEquivalent:@"/"].target =
      delegate;
  [help addItemWithTitle:@"Credits" action:@selector(openCredits:) keyEquivalent:@""].target = delegate;
  NSApp.helpMenu = help;
  return bar;
}

// Stands in the window until the city is built.
static NSView *loadingView() {
  NSProgressIndicator *wheel = [NSProgressIndicator new];
  wheel.style = NSProgressIndicatorStyleSpinning;
  [wheel startAnimation:nil];
  NSTextField *text = [NSTextField labelWithString:@"Building the island"];
  text.textColor = NSColor.secondaryLabelColor;
  NSStackView *stack = [NSStackView stackViewWithViews:@[ wheel, text ]];
  stack.orientation = NSUserInterfaceLayoutOrientationVertical;
  stack.translatesAutoresizingMaskIntoConstraints = NO;
  NSView *view = [NSView new];
  [view addSubview:stack];
  [NSLayoutConstraint activateConstraints:@[
    [stack.centerXAnchor constraintEqualToAnchor:view.centerXAnchor],
    [stack.centerYAnchor constraintEqualToAnchor:view.centerYAnchor]
  ]];
  return view;
}
static NSWindow *gameWindow(const Options &o, AppDelegate *delegate) {
  NSWindow *window = [[NSWindow alloc]
      initWithContentRect:NSMakeRect(0, 0, o.width, o.height)
                styleMask:NSWindowStyleMaskTitled |
                          NSWindowStyleMaskClosable |
                          NSWindowStyleMaskResizable |
                          NSWindowStyleMaskMiniaturizable
                  backing:NSBackingStoreBuffered
                    defer:NO];
  window.releasedWhenClosed = NO;
  window.tabbingMode = NSWindowTabbingModeDisallowed;
  window.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
  window.title = @"The Pearl Qatar";
  window.contentAspectRatio = NSMakeSize(16, 9);
  window.contentView = loadingView();
  window.delegate = delegate;
  delegate.window = window;
  return window;
}
// The game takes the place of the loading view, paused. Only for an engine whose init is done.
static PearlView *showGame(NSWindow *window, Engine &e, id<MTLDevice> device, AppDelegate *delegate,
                           SoundOutput *output, const appsettings::Settings &settings, NSUserDefaults *store) {
  e.holdAtStart = true;
  PearlView *view = [[PearlView alloc] initWithFrame:window.contentView.bounds
                                              device:device];
  view.paused = YES;
  view.colorPixelFormat = MTLPixelFormatBGRA8Unorm_sRGB;
  view.framebufferOnly = YES;
  view->engine = &e;
  view->sound = output;
  view->renderHeight = settings.height;
  view->store = store;
  view.delegate = view;
  [view updateCadence:NSProcessInfo.processInfo.thermalState];
  delegate.view = view;
  addStarts(delegate, e.locations);
  window.contentView = view;
  [view fitDrawable];
  [window makeFirstResponder:view];
  return view;
}

static bool offscreen(const Options &o) {
  return !o.shot.empty() || !o.shots.empty() || !o.video.empty() || o.frames;
}
// A launch from Finder has no terminal, so say why there. Captures never open a dialogue.
static int startFailed(const Options &o, const std::string &reason) {
  if (!offscreen(o)) {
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
static appsettings::Settings storedSettings(NSUserDefaults *store) {
  appsettings::Settings s;
  for (const auto &f : appsettings::fields) {
    id value = [store objectForKey:@(f.name)];
    if ([value isKindOfClass:NSNumber.class] && appsettings::allowed(f, [value intValue]))
      s.*f.value = [value intValue];
  }
  return s;
}
// The city is built and the sound, the view and the clock can start. Main thread only.
static void beginGame(Engine &e, id<MTLDevice> device, AppDelegate *delegate,
                      const appsettings::Settings &settings) {
  SoundOutput *output = [[SoundOutput alloc] initWithParameters:&e.sound];
  output->muted = settings.muted;
  PearlView *view = showGame(delegate.window, e, device, delegate, output, settings, delegate.store);
  // Both observers stay for the life of the app.
  NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
  [center addObserverForName:NSProcessInfoThermalStateDidChangeNotification
                      object:nil queue:NSOperationQueue.mainQueue
                  usingBlock:^(NSNotification *) {
    [view updateCadence:NSProcessInfo.processInfo.thermalState];
  }];
  // An output change stops the audio engine. Start it again unless paused or muted.
  [center addObserverForName:AVAudioEngineConfigurationChangeNotification
                      object:output->audio queue:NSOperationQueue.mainQueue
                  usingBlock:^(NSNotification *) {
    [output setActive:view->active];
  }];
  [view drawOnce];
  [delegate refreshActivity];
}
// A launch into a window. The window opens at once and the city is built on another
// thread. Until that is done nothing on the main thread may touch the engine: the
// delegate has no view, and the menu items of the game are disabled.
static int play(Engine &e, id<MTLDevice> device, const std::string &resources, Options o, bool finder) {
  [NSApplication sharedApplication];
  __attribute__((objc_precise_lifetime)) AppDelegate *delegate = [AppDelegate new];
  delegate.store = NSUserDefaults.standardUserDefaults;
  const auto settings = appsettings::apply(storedSettings(delegate.store), o);
  e.sunSlot = settings.light;
  NSApp.delegate = delegate;
  [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
  NSApp.mainMenu = applicationMenu(delegate, @(resources.c_str()));
  NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
  [center addObserver:delegate selector:@selector(menuOpened:)
                 name:NSMenuDidBeginTrackingNotification object:NSApp.mainMenu];
  [center addObserver:delegate selector:@selector(menuClosed:)
                 name:NSMenuDidEndTrackingNotification object:NSApp.mainMenu];
  NSWindow *window = gameWindow(o, delegate);
  // --size asks for this size today. Neither use nor replace the remembered frame then.
  if (o.sizeGiven || ![window setFrameUsingName:@"Game"])
    [window center];
  if (!o.sizeGiven)
    [window setFrameAutosaveName:@"Game"];
  [window makeKeyAndOrderFront:nil];
  [NSApp activateIgnoringOtherApps:YES];
  if (finder && ![delegate.store boolForKey:@"guideShown"])
    dispatch_async(dispatch_get_main_queue(), ^{ [delegate showGuide:nil]; });

  Engine *engine = &e;
  const Options launch = o;
  const std::string folder = resources;
  NSThread *builder = [[NSThread alloc] initWithBlock:^{
    @autoreleasepool {
      const bool ready = engine->init(device, folder, launch);
      if (ready)
        engine->advance(launch.timeOffset);
      dispatch_async(dispatch_get_main_queue(), ^{
        if (!ready)
          std::exit(startFailed(launch, engine->failure));
        beginGame(*engine, device, delegate, settings);
      });
    }
  }];
  builder.name = @"City";
  builder.stackSize = 16 << 20; // the main thread has 8 MB, a new one only 512 KB
  builder.qualityOfService = NSQualityOfServiceUserInitiated;
  [builder start];
  [NSApp run]; // Quit ends the process from inside this call
  return 0;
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
    // Finder and the Dock start the app from launchd and pass nothing.
    if (!offscreen(o))
      return play(e, device, resources, o, arguments.empty() && getppid() == 1);
    if (!e.init(device, resources, o))
      return startFailed(o, e.failure);
    if (!shots.empty())
      return captureShots(e, device, shots);
    e.advance(o.timeOffset);
    e.stats();
    return offline(e, device, o);
  }
}
