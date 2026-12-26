#pragma once
// State and fixed-step simulation shared by the Metal and WebGPU players.
// Platform-specific input, graphics, resource upload and audio output stay at the boundary.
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
#include "Tour.hpp"
#include "Vehicles.hpp"
#include "World.hpp"
#include "Signs.hpp"
#include "Roads.hpp"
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

namespace pearl::sim {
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
inline std::vector<Spawn> spawns(const std::string &path) {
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
struct Simulation {
  Scene scene; // empty again once init has handed it to the renderer
  Fleet fleet;
  MapData map;
  appplaces::Index places;
  Motion motion;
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
  bool load(const std::string &res, const Options &o) {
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
    locations = spawns(res + "/spawns.txt");
    return true;
  }
  void finishWorld(const RoadFootprint &roads, const std::vector<signs::Placement> &plan) {
    const Options &o = opt;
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
    motion.setRoadSurface([roads](Vec3 p) { return roads.onCarriageway(p.x, p.z, p.y); });
    const size_t walls = motion.setRoadBarriers(scene.barriers);
    fprintf(stderr, "Road wall faces %zu\n", walls);
    const size_t fixtures = applyWorldFixtures(motion, map, scene, plan);
    fprintf(stderr, "Roadside fixtures %zu\n", fixtures);
    buildParked(scene, fleet, motion.parked());
    reset();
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
  void advance(Controls manual, bool back, float pad, float lookX, float lookY, bool behind = false) {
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
  // part: how far the display is from the last step but one (0) to the last step (1).
  Frame liveFrame(float part) {
    const Pose now = motion.player();
    if (!blendable || appblend::cut(shownFrom, now))
      return frame();
    appblend::between(trafficFrom, motion.traffic(), part, trafficShown);
    return frame(appblend::between(shownFrom, now, part), trafficShown, time - (1 - part) * dt);
  }
  Frame frame(std::vector<uint32_t> *parts = nullptr) { return frame(motion.player(), motion.traffic(), time, parts); }
  Frame frame(const Pose &p, const std::vector<TrafficCar> &cars, float at, std::vector<uint32_t> *parts = nullptr) {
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
    auto ground = vehicles::groundOf(motion);
    ground.motionParts = parts;
    vehicles::setPlayerBraking(controls.brake > .05f || controls.handbrake);
    if ((opt.eye || filmed) && opt.showCar)
      // Frame the real player at its pose from the independent eye.
      vehicles::drawVehicles(f, fleet, p, cars, false, ground);
    else if (opt.eye || filmed) {
      // Request the fleet with an out-of-sight player while retaining traffic.
      Pose hidden = p;
      hidden.p = {1e8f, 1e8f, 1e8f};
      vehicles::drawVehicles(f, fleet, hidden, cars, false, ground);
    } else
      // Wheels sit on Motion's ground for this draw only (docs/TyreGap.md).
      vehicles::drawVehicles(f, fleet, p, cars, camera == 0, ground);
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
} // namespace pearl::sim
