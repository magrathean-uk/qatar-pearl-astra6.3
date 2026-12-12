// Real-map, fixed-step check of the controls used by both I and --causeway.
#include "AppAudio.hpp"
#include "CaptureOptions.hpp"
#include "Causeway.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace pearl;
namespace {
constexpr float dt = 1.f / 120, halfLength = 2.475f, halfWidth = .99f;
void check(bool ok, const char *what, int tick = 0) {
  if (!ok) {
    std::fprintf(stderr, "Causeway failure at %.3f s: %s\n", tick * dt, what);
    std::exit(1);
  }
}

void inputs() {
  capture::Options normal, tourOpt, plain, isola, shots, film, bench, bad;
  check(capture::parse({}, normal) && !normal.demo && !normal.causeway && !normal.camera,
        "opening cockpit");
  check(capture::parse({"--demo"}, plain) && plain.demo && !plain.tour && !plain.causeway,
        "ordinary hands-free drive");
  check(capture::parse({"--tour"}, tourOpt) && tourOpt.tour && tourOpt.demo && !tourOpt.causeway,
        "Qanat tour");
  check(capture::parse({"--causeway", "--time", "12", "--shot", "bridge.png"}, isola) &&
        isola.demo && isola.causeway && !isola.tour && !isola.pose && isola.timeOffset == 12,
        "Isola still");
  check(capture::parse({"--causeway", "--shots", "list.txt"}, shots) &&
        capture::parse({"--time", "280"}, shots, true) && shots.causeway,
        "Isola manifest inheritance");
  check(capture::parse({"--causeway", "--video", "drive.mp4", "--audio", "drive.wav",
                        "--seconds", "320"}, film) && film.causeway && film.seconds == 320,
        "Isola film with sound");
  check(capture::parse({"--benchmark", "30", "--causeway"}, bench) && bench.causeway,
        "Isola benchmark");
  check(!capture::parse({"--tour", "--causeway"}, bad), "conflicting tours");
  bad = {};
  check(!capture::parse({"--causeway", "--pose", "1", "2", "3"}, bad) &&
        !capture::parse({"--pose", "1", "2", "3"}, shots, true), "conflicting placement");
  check(!isola.takeOver({.throttle = .01f, .turn = -.05f}) && isola.causeway, "resting controller");
  for (auto c : {Controls{.throttle = 1}, Controls{.brake = .7f}, Controls{.turn = -.4f},
                 Controls{.turn = 1}, Controls{.handbrake = true}, Controls{.reverse = true}})
    for (auto mode : {isola, tourOpt, plain})
      check(mode.takeOver(c) && !mode.demo && !mode.causeway && !mode.tour && !mode.takeOver({}),
            "manual takeover must latch without waiting for a physics tick");
}

const Way &find(const MapData &map, int64_t id) {
  for (const auto &w : map.ways)
    if (w.id == id && w.get("pearl") == "road")
      return w;
  std::fprintf(stderr, "Missing road %lld\n", (long long)id);
  std::exit(1);
}

// Measure directly against the original road centreline. Positive s starts
// at the west abutment, positive lateral is to the right of outbound traffic.
struct Survey {
  struct Reading { float s = 0, lateral = 0, distance = 1e9f; };
  struct Span { Vec3 a, dir; float start, len; };
  std::vector<Span> road;
  float end = 0;
  explicit Survey(const MapData &map) {
    const auto &west = find(map, 251205918), &bridge = find(map, 251205915), &ras = find(map, 151514601);
    check(std::abs(wayLength(bridge) - 118) < .2f && std::abs(wayLength(ras) - 1926.8f) < .2f,
          "complete bridge and causeway");
    end = -length(west.pts.at(1) - west.pts.front());
    for (const Way *w : {&west, &bridge, &ras}) {
      for (size_t i = w == &west ? 1 : w->pts.size() - 1; i > 0; --i) {
        Vec3 d = w->pts[i - 1] - w->pts[i];
        road.push_back({w->pts[i], unit(d), end, length(d)});
        end += length(d);
      }
    }
  }
  Reading measure(Vec3 p) const {
    Reading best;
    p.y = 0;
    for (const auto &seg : road) {
      Vec3 d = p - seg.a;
      float s = std::clamp(dot(d, seg.dir), 0.f, seg.len);
      float dist = length(d - seg.dir * s);
      if (dist < best.distance)
        best = {seg.start + s, seg.dir.x * d.z - seg.dir.z * d.x, dist};
    }
    return best;
  }
};

// A separating axis gives a conservative lower bound on body clearance.
float gap(const Pose &p, const TrafficCar &other) {
  Vec3 f = forward(p.yaw), r = right(p.yaw), q = forward(other.pose.yaw), w = right(other.pose.yaw);
  auto dims = carDims(other.style);
  float best = -1e9f;
  for (Vec3 axis : {f, r, q, w}) {
    float span = halfLength * std::abs(dot(axis, f)) + halfWidth * std::abs(dot(axis, r)) +
        .5f * (dims.length * std::abs(dot(axis, q)) + dims.width * std::abs(dot(axis, w)));
    best = std::max(best, std::abs(dot(other.pose.p - p.p, axis)) - span);
  }
  return best;
}

void run(Motion &m, causeway::Drive &drive, const Survey &survey, const RoadFootprint &roads,
         SoundScene &sound, bool standard) {
  check(drive.start(m), "start");
  Pose start = m.player();
  auto initial = survey.measure(start.p);
  check(!drive.holding() && !m.player().speed && initial.s < -15 && initial.s > -22 &&
        std::abs(initial.lateral - 1.55f) < .01f &&
        dot(forward(start.yaw), Vec3{.993f, 0, -.121f}) > .999f, "eastbound approach");
  check(!m.traffic().empty() && !m.parked().empty(), "normal fleet missing");
  // The private road may have no posts along its verge. Measure the nearest
  // real solid anyway. Keep twice the maximum centreline-to-body reach in
  // reserve for the lane offset, the corners and the last few metres.
  float closest = 1e9f;
  for (const auto &f : m.fixtures())
    closest = std::min(closest, survey.measure(f.p).distance - f.radius);
  std::vector<Fixture> nearby;
  for (const auto &f : m.fixtures())
    if (survey.measure(f.p).distance - f.radius <= closest + 12.f)
      nearby.push_back(f);
  check(!nearby.empty(), "no fixture clearance samples");
  std::vector<TrafficCar> roadside;
  for (const auto &car : m.parked())
    if (survey.measure(car.pose.p).distance < 12.f)
      roadside.push_back(car);
  float maxError = 0, high = 0, minCorner = 1e9f, minCar = 1e9f, minFixture = 1e9f;
  float peakBrake = 0, finalBrake = 0, peakLat = 0, lastS = initial.s, maxStep = 0;
  int stopped = 0, deckTicks = 0;
  Pose parked{}, bridge{};
  for (int i = 1; i <= 350 * 120; ++i) {
    Pose before = m.player();
    Controls c = drive.step(m, dt);
    check(c.throttle >= 0 && c.throttle <= 1 && c.brake >= 0 && c.brake <= 1 &&
          c.throttle * c.brake == 0 && std::abs(c.turn) <= 1 && !c.reverse && !c.handbrake,
          "invalid pedal or steering command", i);
    m.step(dt, c);
    Pose p = m.player();
    const auto &t = m.telemetry();
    auto state = sound.update(m);
    deckTicks += state.deck > .5f;
    check(state.speed == p.speed && !state.hits, "sound diverged from drive", i);
    check(!t.hits && !t.collided && !t.impact && !m.fixtureStats().contacts, "impact or contact", i);
    auto pos = survey.measure(p.p);
    check(t.onRoad && m.onRoad(p.p) && roads.onCarriageway(p.p.x, p.p.z, p.p.y),
          "left carriageway", i);
    check(pos.s >= lastS - .02f && p.speed >= 0 && p.speed < 9, "backwards or overspeed", i);
    lastS = pos.s;
    maxStep = std::max(maxStep, length(p.p - before.p));
    maxError = std::max(maxError, std::abs(pos.lateral - 1.55f));
    peakBrake = std::max(peakBrake, -t.longG);
    if (survey.end - pos.s < 25)
      finalBrake = std::max(finalBrake, -t.longG);
    peakLat = std::max(peakLat, std::abs(t.latG));
    if (pos.s >= 0 && pos.s <= 118)
      high = std::max(high, p.p.y);
    if (i == 12 * 120) {
      check(pos.s > 0 && pos.s < 118 && state.deck > .5f, "12 s bridge capture", i);
      bridge = p;
    }
    if (pos.s > 125)
      check(std::abs(p.p.y) < .15f, "left island ground level", i);
    Vec3 f = forward(p.yaw), r = right(p.yaw);
    for (float a : {-halfLength, halfLength}) for (float b : {-halfWidth, halfWidth}) {
      Vec3 corner = p.p + f * a + r * b;
      check(roads.onCarriageway(corner.x, corner.z, corner.y), "corner off asphalt", i);
      float side = survey.measure(corner).lateral;
      minCorner = std::min({minCorner, side, 3.1f - side});
    }
    for (const auto &car : m.traffic())
      minCar = std::min(minCar, gap(p, car));
    for (const auto &car : roadside)
      minCar = std::min(minCar, gap(p, car));
    for (const auto &fixture : nearby) {
      Vec3 d = fixture.p - p.p;
      float x = std::max(0.f, std::abs(dot(d, r)) - halfWidth);
      float z = std::max(0.f, std::abs(dot(d, f)) - halfLength);
      minFixture = std::min(minFixture, std::hypot(x, z) - fixture.radius);
    }
    if (drive.holding() && !stopped) {
      stopped = i;
      parked = p;
    }
    if (stopped) {
      check(drive.holding() && c.brake > .05f && !p.speed && length(p.p - parked.p) < .001f &&
            std::abs(p.yaw - parked.yaw) < .001f, "stop crept or released", i);
      if (i - stopped == 15 * 120)
        break;
    }
  }
  std::printf("%s: held at %.2f s (%.2f, %.2f), %.1f m driven, %.2f m short, crest %.2f m, "
              "lane error %.3f m, corner margin %.3f m, car gap %.3f m, fixture gap %.3f m, "
              "tick %.3f m, brake %.3f g (final %.3f g), lateral %.3f g, hits %d\n",
              standard ? "default" : "alternate", stopped * dt, parked.p.x, parked.p.z,
              m.telemetry().odometer, survey.end - lastS, high, maxError, minCorner, minCar,
              minFixture, maxStep, peakBrake, finalBrake, peakLat, m.telemetry().hits);
  check(stopped && stopped <= 335 * 120, "no timely arrival and 15 s hold");
  check(finalBrake > .04f && finalBrake < .22f, "turning circle deceleration");
  check(high > 2.7f && high < 3.1f && deckTicks > 6 * 120, "bridge height or deck sound");
  check(maxStep < .08f && maxError < .35f && minCorner > .12f && peakLat < .1f,
        "step, lateral tracking or lane clearance");
  check(minCar > .2f && minCar < 2 && minFixture > .15f && m.fixtureStats().passes > 0,
        "traffic or fixture clearance");
  check(survey.end - lastS > 3 && survey.end - lastS < 4.3f &&
        m.telemetry().odometer > 2060 && m.telemetry().odometer < 2065 &&
        std::abs(parked.p.x - 3266.38f) < .6f && std::abs(parked.p.z + 413.22f) < .6f &&
        dot(forward(parked.yaw), survey.road.back().dir) > .999f, "in-lane turning circle stop");
  if (standard) {
    check(peakBrake < .28f && stopped <= 305 * 120, "default braking or recording time");
    // R alone cancels. R + W then drives the physical car backwards from the hold.
    capture::Options opt;
    check(capture::parse({"--causeway"}, opt) && opt.takeOver({.reverse = true}), "reverse tap");
    for (int i = 0; i < 120; ++i)
      m.step(dt, {.throttle = .4f, .reverse = true});
    check(m.player().speed < -.5f && m.telemetry().gear == -1, "manual reverse after stop");
    // I after a completed drive must clear the brake latch and reset the fleet.
    check(drive.start(m), "restart");
    for (int i = 0; i < 12 * 120; ++i)
      m.step(dt, drive.step(m, dt));
    check(!drive.holding() && length(m.player().p - bridge.p) < .001f && !m.telemetry().hits,
          "restart did not reproduce bridge crossing");
  }
}
} // namespace

int main() {
  inputs();
  MapData map = loadMap("assets/pearl.map");
  causeway::Drive drive;
  check(!drive.load({}) && !drive.ready(), "missing map accepted");
  MapData route;
  for (const auto &w : map.ways)
    if (w.id == 251205918 || w.id == 251205915 || w.id == 151514601 || w.id == 1643270449)
      route.ways.push_back(w);
  check(drive.load(route), "missing route geometry");
  for (auto &w : route.ways)
    if (w.id == 251205915)
      w.pts.front().x += 1;
  check(!drive.load(route) && !drive.ready(), "disconnected bridge left an active route");
  check(drive.load(map) && drive.ready(), "Ras Saihan unavailable");
  Survey survey(map);
  RoadFootprint roads(map);
  Motion m;
  m.init(map);
  // At the turning head the car can leave the approach's 6.2 m corridor.
  // The front of the pad and both shoulders still use asphalt grip.
  for (Vec3 q : {Vec3{3250.f, 0, -414.f}, Vec3{3280.f, 0, -414.f}, Vec3{3265.f, 0, -430.f},
                 Vec3{3257.f, 0, -396.f}}) {
    check(roads.onCarriageway(q.x, q.z), "lost the surveyed turning head");
    check(m.onRoad(q), "drivetrain misses turning head asphalt");
  }
  for (Vec3 q : {Vec3{3286.f, 0, -414.f}, Vec3{3265.f, 0, -435.f}})
    check(!m.onRoad(q) && !roads.onCarriageway(q.x, q.z), "turning head spills onto the pavement");
  {
    Scene scene;
    buildRoads(scene, map);
    buildLandmarks(scene, map);
    buildLandscape(scene, map);
    m.setRoadBarriers(scene.barriers);
  }
  size_t kept = applyWorldFixtures(m, map);
  check(kept > 1000 && !landscapeSolids().empty(), "missing world fixtures");
  std::printf("Ras Saihan %.1f m from west abutment, %zu fixtures\n", survey.end, kept);
  SoundScene sound;
  sound.build(map);
  run(m, drive, survey, roads, sound, true);
  m.setSeed(2);
  run(m, drive, survey, roads, sound, false);
  // Leave the arrival point in either direction using only steering and throttle.
  // Check the whole car on the actual surfaced pad, including the outside corner.
  m.setTrafficDensity(0);
  for (float lock : {-1.f, 1.f}) {
    const Pose start{{3266.38f, 0, -413.22f}, .6024f};
    m.reset(start.p, start.yaw);
    bool facingBack = false;
    for (int i = 0; i < 18 * 120; ++i) {
      m.step(dt, {.throttle = m.player().speed < 2.8f ? .32f : 0.f, .turn = lock});
      const auto p = m.player();
      check(m.telemetry().onRoad && !m.telemetry().hits, "turn on real pad", i);
      Vec3 f = forward(p.yaw), r{-f.z, 0, f.x};
      for (float a : {-halfLength, halfLength}) for (float b : {-halfWidth, halfWidth}) {
        const auto corner = p.p + f * a + r * b;
        check(roads.onCarriageway(corner.x, corner.z), "corner crossed the kerb", i);
      }
      if (dot(f, forward(start.yaw)) < -.999f) {
        std::printf("Manual U-turn %s %.2f m in %.2f s\n",
                    lock < 0 ? "left" : "right", m.telemetry().odometer, (i + 1) * dt);
        facingBack = true;
        break;
      }
    }
    check(facingBack, "manual U-turn did not complete");
  }
}
