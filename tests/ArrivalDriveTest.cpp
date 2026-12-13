// Same fixed ticks, route, barriers, world fixtures and fleet as J and --arrival.
#include "AppAudio.hpp"
#include "ArrivalDrive.hpp"
#include "CaptureOptions.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace pearl;
namespace {
constexpr float dt = 1.f / 120, hl = 2.475f, hw = .99f;
void check(bool ok, const char *label, int tick = 0) {
  if (!ok) {
    std::fprintf(stderr, "Arrival failure %.3f s: %s\n", tick * dt, label);
    std::exit(1);
  }
}

void inputs() {
  using capture::Options;
  Options plain, tour, isola, shot, movie, benchmark, line;
  check(parse({}, plain) && !plain.arrival && !plain.demo && !plain.camera, "free drive defaults");
  check(parse({"--tour"}, tour) && tour.tour && !tour.arrival, "Qanat tour");
  check(parse({"--causeway"}, isola) && isola.causeway && !isola.arrival, "Isola drive");
  check(parse({"--arrival", "--shot", "gate.png", "--time", "31"}, shot) &&
        shot.arrival && shot.demo && !shot.camera && !shot.pose && !shot.tour &&
        !shot.causeway && shot.timeOffset == 31, "still from cockpit");
  check(parse({"--video", "regis.mp4", "--audio", "regis.wav", "--arrival",
               "--seconds", "150", "--fps", "30"}, movie) && movie.arrival &&
        movie.seconds == 150 && movie.fps == 30, "movie with sound");
  check(parse({"--arrival", "--benchmark", "120", "--time", "60"}, benchmark) &&
        benchmark.arrival && benchmark.frames == 120, "benchmark");
  check(parse({"--arrival", "--shots", "batch.txt"}, line) &&
        parse({"--time", "85", "--camera", "chase"}, line, true) && line.arrival &&
        line.camera == 1 && !parse({"--pose", "1", "2", "3"}, line, true), "manifest inherits start");
  Options local;
  check(!parse({"--arrival"}, local, true), "top-level option only");
  for (const auto &args : std::vector<std::vector<std::string>>{
           {"--arrival", "--tour"}, {"--causeway", "--arrival"}, {"--arrival", "--audio", "a"},
           {"--pose", "1", "2", "3", "--arrival"}, {"--arrival", "--time", "-1"}}) {
    Options bad;
    check(!parse(args, bad), "invalid arrival options");
  }
  check(!shot.takeOver({.throttle = .03f, .turn = .08f}) && shot.arrival, "resting controller");
  for (Controls input : {Controls{.throttle = 1}, Controls{.brake = .2f}, Controls{.turn = -.2f},
                         Controls{.turn = 1}, Controls{.handbrake = true}, Controls{.reverse = true}}) {
    auto active = shot;
    check(active.takeOver(input) && !active.arrival && !active.demo && !active.takeOver({}),
          "first driving input cancels guidance");
  }
  arrival::Glance look{true};
  Vec3 q{-619.4f, 12.45f, 67.05f};
  for (int i = 0; i < 120; ++i) look.step(q, true, dt);
  check(look.yaw < -.12f && look.yaw >= -.16f, "bounded look through the turn");
  check(look.pitch > .069f && look.pitch <= .12f, "falcon remains above the bonnet");
  auto parkedLook = look;
  for (int i = 0; i < 480; ++i) parkedLook.step({-599.375f, 12.45f, 65.014f}, true, dt);
  check(parkedLook.enabled && !parkedLook.pitch && !parkedLook.yaw, "rest at the final bay");
  look.step(q, false, dt);
  for (int i = 0; i < 480; ++i) look.step(q, true, dt);
  check(!look.enabled && !look.yaw && !look.pitch, "manual look or driving cancels the cue until restart");
}

Way &way(MapData &map, int64_t id) {
  for (auto &w : map.ways)
    if (w.id == id && w.get("pearl") == "road") return w;
  std::abort();
}

void site(MapData &map) {
  arrival::Drive route;
  check(!route.load({}) && !route.ready(), "missing map");
  check(route.load(map) && route.ready(), "initial route");
  for (auto id : {135192352, 135192319, 211254571, 150117967, 489870262, 618658227,
                  1043268024, 1043268025, 770048373, 1115136740, 1043268022, 1115136741, 876258916}) {
    const char *kind = id == 489870262 || id == 876258916 ? "building" : "road";
    auto w = std::find_if(map.ways.begin(), map.ways.end(), [&](const Way &w) {
      return w.id == id && w.get("pearl") == kind;
    });
    check(w != map.ways.end(), "site record");
    auto original = w->pts;
    for (auto &p : w->pts) p.x += 25;
    check(!route.load(map) && !route.ready(), "misplaced road or building");
    w->pts = original;
  }
  auto &bridge = way(map, marsa_span::inbound);
  std::swap(bridge.pts.front(), bridge.pts.back());
  check(!route.load(map), "wrong bridge direction");
  std::swap(bridge.pts.front(), bridge.pts.back());
  auto &portal = way(map, 211254571);
  Vec3 middle = portal.pts.at(1);
  portal.pts.front().x += 1;
  check(!route.load(map), "disconnected arch");
  portal.pts.front().x -= 1;
  portal.pts[1] = portal.pts[0];
  check(!route.load(map), "duplicate approach node");
  portal.pts[1] = middle;
}

// Conservative clearance, measured on the separating axes of both bodies.
float separation(const Pose &p, const TrafficCar &car, CarDims body = {2 * hl, 2 * hw}) {
  Vec3 f = forward(p.yaw), r = right(p.yaw), a = forward(car.pose.yaw), b = right(car.pose.yaw);
  CarDims dims = carDims(car.style);
  float result = -1e6f;
  for (auto n : {f, r, a, b}) {
    float width = .5f * (body.length * std::abs(dot(f, n)) + body.width * std::abs(dot(r, n))) +
        .5f * (dims.length * std::abs(dot(a, n)) + dims.width * std::abs(dot(b, n)));
    result = std::max(result, std::abs(dot(car.pose.p - p.p, n)) - width);
  }
  return result;
}

float distance(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }

// Consecutive checks in map metres. Some camera fixes are deliberately
// off the simulated lane, particularly Q5258 and the outside drop-off.
struct Mark {
  const char *name;
  Vec3 ref;
  float tolerance;
  float miss = 1e6f, time = 0;
  Pose car{};
};

struct Margins {
  float street = 100, portal = 100, left = 100, right = 100;
  float kerb = 100, opposing = 100, fountain = 100, eagle = 100, drop = 100;
  float car = 100, parked = 100, fixture = 100;
  float meeting = 100, passing = 100, exit = 100;
};

struct Survey {
  std::vector<Vec3> east, reverse;
  std::vector<Fixture> fixtures;
  std::vector<TrafficCar> parked;
  float halfExit;

  Survey(MapData &map, const Motion &m) {
    for (int id : {135192352, 211254571, 150117967}) {
      const auto &pts = way(map, id).pts;
      east.insert(east.end(), pts.begin() + (east.empty() ? 0 : 1), pts.end());
    }
    reverse = way(map, regis::drive).pts;
    halfExit = roadHalfWidth(way(map, regis::east));
    auto near = [](Vec3 q) { return q.x > -1150 && q.x < -580 && q.z > -106 && q.z < 105; };
    for (auto &f : m.fixtures())
      if (near(f.p)) fixtures.push_back(f);
    for (auto &car : m.parked())
      if (near(car.pose.p)) parked.push_back(car);
  }

  // Signed plan distance, positive on the right of the mapped direction.
  static float offset(Vec3 p, const std::vector<Vec3> &line) {
    p.y = 0;
    float best = 1e6f;
    for (size_t i = 1; i < line.size(); ++i) {
      Vec3 a = line[i-1], b = line[i];
      a.y = b.y = 0;
      Vec3 d = b - a, from = p - a;
      float t = std::clamp(dot(from, d) / dot(d, d), 0.f, 1.f);
      float gap = length(from - d * t);
      if (gap < std::abs(best)) best = std::copysign(gap, d.x * from.z - d.z * from.x);
    }
    return best;
  }

  void corner(Vec3 q, Margins &g) const {
    float s = marsa_span::station(q);
    if (s < -.4f) {
      float &gap = q.x < -967.9f ? g.street : g.portal;
      gap = std::min(gap, 1.55f - std::abs(offset(q, east)));
    } else if (s >= 0 && s < marsa_span::end) {
      float side = marsa_span::lateral(q);
      g.left = std::min(g.left, side - marsa_span::divider);
      g.right = std::min(g.right, marsa_span::edge - side);
    } else if (s >= marsa_span::end) {
      for (auto &edge : regis::edges())
        g.kerb = std::min(g.kerb, std::abs(offset(q, edge)) - regis::kerb);
      if (q.x > -696 && q.x < -624) g.opposing = std::min(g.opposing, offset(q, reverse));
      if (q.x > regis::upper.x)
        g.drop = std::min(g.drop, regis::outerUpper - distance(q, regis::upper));
    }
  }

  void obstacles(const Motion &m, Margins &g, bool stopped) const {
    auto p = m.player();
    Vec3 f = forward(p.yaw), r = right(p.yaw);
    // The closest point of an island can be halfway along a door.
    auto gap = [&](Vec3 centre, float radius) {
      Vec3 d = centre - p.p;
      float x = std::max(0.f, std::abs(dot(f, d)) - hl);
      float z = std::max(0.f, std::abs(dot(r, d)) - hw);
      return std::hypot(x, z) - radius;
    };
    g.fountain = std::min(g.fountain, gap(regis::lower, regis::innerLower));
    g.eagle = std::min(g.eagle, gap(regis::upper, regis::innerUpper));
    g.exit = std::min(g.exit, gap(regis::courtNode(11), halfExit));
    for (auto &car : m.traffic()) {
      float clear = separation(p, car);
      g.car = std::min(g.car, clear);
      Vec3 d = car.pose.p - p.p;
      if (dot(d, d) > 36 || std::abs(dot(d, f)) > 2 || car.pose.speed < .5f) continue;
      if (p.p.x > -706 && p.p.x < -620 && dot(f, forward(car.pose.yaw)) < -.7f)
        g.meeting = std::min(g.meeting, clear);
      if (stopped && dot(d, r) > 0) g.passing = std::min(g.passing, clear);
    }
    for (auto &car : parked)
      g.parked = std::min(g.parked, separation(p, car));
    for (auto &fx : fixtures) {
      Vec3 d = fx.p - p.p;
      if (std::abs(d.x) > 12 || std::abs(d.z) > 12) continue;
      if (std::abs(d.y - dot(d, f) * std::tan(p.pitch)) > 1.3f) continue;
      g.fixture = std::min(g.fixture, gap(fx.p, fx.radius));
    }
  }
};

// Witness the actual crossing. A change in earlier traffic can otherwise
// make a stuck drive pass simply by missing the encounter altogether.
struct Crossing {
  float from;
  uint32_t id = 0;
  float gap = 100;
  bool cleared = false;

  void observe(const Motion &m) {
    float s = m.telemetry().odometer;
    if (cleared || s < from || s > from + 25) return;
    Pose p = m.player();
    Vec3 f = forward(p.yaw), r = right(p.yaw);
    for (const auto &car : m.traffic()) {
      Vec3 d = car.pose.p - p.p;
      float ahead = dot(d, f), side = dot(d, r);
      if (!id && ahead > 4 && ahead < 15 && side > -6 && side < -2 &&
          std::abs(d.y - ahead * std::tan(p.pitch)) < 1.3f && dot(forward(car.pose.yaw), r) > .5f)
        id = car.id;
      if (id != car.id) continue;
      gap = std::min(gap, separation(p, car));
      cleared = ahead > 0 && side > 4 && car.pose.speed > .5f;
      return;
    }
  }
};

// Identify the waiting car and the circulating car before the exit choice.
// Both must drive clear on their own arms, even though J is still downhill.
struct CourtExit {
  uint32_t inbound = 0, outbound = 0;
  float gap = 100;
  bool cleared = false;

  void observe(const Motion &m) {
    if (cleared) return;
    const TrafficCar *in = nullptr, *out = nullptr;
    for (const auto &car : m.traffic()) {
      const auto &p = car.pose;
      if (inbound) {
        if (car.id == inbound) in = &car;
        if (car.id == outbound) out = &car;
      } else {
        if (p.speed < .3f && distance(p.p, {-624.15f, 0, 58.83f}) < 1) in = &car;
        if (p.speed > 1 && distance(p.p, {-614.45f, 0, 59.05f}) < 1) out = &car;
      }
    }
    if (!inbound && in && out) {
      inbound = in->id;
      outbound = out->id;
    }
    if (!inbound) return;
    check(in && out, "court traffic disappeared during exit");
    gap = std::min(gap, separation(in->pose, *out, carDims(in->style)));
    cleared = out->pose.p.x < -628 && out->pose.speed > .5f &&
              in->pose.p.z > 67 && in->pose.speed > .5f;
  }
};

Margins run(Motion &m, arrival::Drive &driver, const Survey &survey, const RoadFootprint &roads,
            SoundScene &sound, int seed, Crossing *crossing = nullptr, CourtExit *exit = nullptr) {
  Mark marks[] = {
    {"Street 110", {-1060, 0, -68.3f}, 1}, {"plaza west", {-1013.83f, 0, -51.56f}, .5f},
    {"plaza east", {-972.67f, 0, -38.27f}, .5f}, {"arch", {-952, 0, -32.3f}, .6f},
    {"kiosks", marsa_span::point(17.8f, 3), .5f}, {"crest", marsa_span::point(91.05f, 3), .5f},
    {"landing", {-752.96f, 0, 32.1f}, 1}, {"fountain", {-728.45f, 1.24f, 49.44f}, 1},
    {"climb", {-703.43f, 3.9f, 64.68f}, 1}, {"bend", {-680.78f, 6.32f, 68.65f}, 1},
    {"Q5256", {-659.36f, 8.93f, 57.19f}, 3}, {"Q5268", {-640.57f, 11.02f, 50.86f}, 1},
    {"Q5288", {-624.06f, 12.45f, 60.25f}, 1}, {"Q5296", {-618.09f, 12.45f, 66.6f}, 2},
    {"canopy", {-607.39f, 12.45f, 81.75f}, 1}, {"Q5331", {-594.93f, 12.45f, 67.03f}, 3.8f}
  };
  if (seed) m.setSeed(seed);
  check(driver.start(m) && !driver.holding() && !m.traffic().empty() && !m.parked().empty(), "departure");
  Pose start = m.player(), hold{}, early{};
  check(!start.speed && distance(start.p, {-1134, 0, -93.919f}) < 1.1f &&
        std::abs(start.yaw / regis::radians - 107) < 2, "Q4962 lane and heading");
  Margins g;
  arrival::Glance glance{true};
  float fastest = 0, peakBrake = 0, finalBrake = 0, peakLat = 0, reverse = 0, maxStep = 0;
  int stopped = 0, deckTicks = 0;
  for (int i = 1; i <= 205 * 120; ++i) {
    Pose before = m.player();
    glance.step(before.p, true, dt);
    Controls c = driver.step(m, dt);
    check(c.throttle >= 0 && c.throttle <= 1 && c.brake >= 0 && c.brake <= 1 &&
          c.throttle * c.brake == 0 && std::abs(c.turn) <= 1 && !c.reverse && !c.handbrake,
          "invalid controls", i);
    m.step(dt, c);
    Pose p = m.player();
    if (i == 8 * 120) early = p;
    auto &t = m.telemetry();
    auto a = sound.update(m);
    deckTicks += a.deck > .5f;
    check(!t.hits && !t.collided && !t.impact && !m.fixtureStats().contacts, "contact", i);
    check(a.speed == p.speed && !a.hits, "audio diverged from car", i);
    check(t.onRoad && m.onRoad(p.p) && roads.onCarriageway(p.p.x, p.p.z, p.p.y), "off road", i);
    fastest = std::max(fastest, t.speedKph);
    peakBrake = std::max(peakBrake, -t.longG);
    if (p.p.x > -603 && p.p.z < 72) finalBrake = std::max(finalBrake, -t.longG);
    peakLat = std::max(peakLat, std::abs(t.latG));
    reverse = std::min(reverse, p.speed);
    maxStep = std::max(maxStep, length(p.p - before.p));
    Vec3 f = forward(p.yaw), r = right(p.yaw);
    for (float x : {-hl, hl}) for (float z : {-hw, hw}) {
      Vec3 q = p.p + f * x + r * z;
      check(roads.onCarriageway(q.x, q.z, q.y), "body corner outside paving", i);
      if (!stopped) survey.corner(q, g);
    }
    survey.obstacles(m, g, driver.holding());
    if (crossing) crossing->observe(m);
    if (exit) exit->observe(m);
    for (auto &mark : marks) {
      float miss = length(p.p - mark.ref);
      if (miss < mark.miss) {
        mark.miss = miss;
        mark.time = i * dt;
        mark.car = p;
      }
    }
    if (driver.holding() && !stopped) {
      hold = p;
      stopped = i;
    }
    if (stopped) {
      check(driver.holding() && c.brake > .05f && !p.speed &&
            length(p.p - hold.p) < .001f && std::abs(p.yaw - hold.yaw) < .001f, "brake hold", i);
      if (i - stopped == 30 * 120) break;
    }
  }
  std::printf("seed %d hold %.2fs at %.3f %.3f %.3f yaw %.2f, %.2fm, max %.2f km/h, "
              "brake %.3fg final %.3fg lateral %.3fg, min speed %.3f, max step %.3f, hits %d\n",
              seed ? seed : 12345, stopped * dt, hold.p.x, hold.p.y, hold.p.z, hold.yaw / regis::radians,
              m.telemetry().odometer, fastest, peakBrake, finalBrake, peakLat, reverse, maxStep, m.telemetry().hits);
  std::printf("  body margins (m) street %.3f portal %.3f divider %.3f walk %.3f kerbs %.3f "
              "opposing %.3f fountain %.3f eagle %.3f outer %.3f exit %.3f traffic %.3f parked %.3f fixtures %.3f\n",
              g.street, g.portal, g.left, g.right, g.kerb, g.opposing, g.fountain, g.eagle,
              g.drop, g.exit, g.car, g.parked, g.fixture);
  float last = 0;
  for (auto &mark : marks) {
    auto p = mark.car;
    if (!seed)
      std::printf("  %-12s %6.2fs %9.3f %6.3f %8.3f yaw %7.2f speed %5.2f km/h miss %.3fm\n",
                  mark.name, mark.time, p.p.x, p.p.y, p.p.z, p.yaw / regis::radians, p.speed * 3.6f, mark.miss);
    check(mark.miss < mark.tolerance && mark.time > last, mark.name);
    last = mark.time;
  }
  check(stopped && stopped < 175 * 120 && stopped * dt > last, "timely arrival and hold");
  check(distance(hold.p, {-599.4f, 0, 65.f}) < .6f && std::abs(hold.p.y - 12.45f) < .01f &&
        distance(hold.p, regis::courtNode(11)) > 7 && std::abs(hold.yaw + .37f) < .1f, "clear of exit");
  check(m.telemetry().odometer > 595 && m.telemetry().odometer < 601 && maxStep < .08f, "physical distance");
  check(g.exit > .5f, "front bumper obstructs exit mouth");
  check(reverse > -.05f && peakBrake < .5f && !glance.yaw && !glance.pitch, "rollback, braking or gaze");
  check(deckTicks > 5 * 120 && fastest >= 24 && fastest < 32 && peakLat < .2f &&
        finalBrake > .05f && finalBrake < .2f, "bridge sound, pace and comfort");
  check(std::min({g.street, g.portal, g.left, g.right, g.kerb, g.opposing, g.fountain, g.eagle,
                  g.drop, g.car, g.parked, g.fixture}) > .1f, "insufficient clearance");
  if (!seed) {
    capture::Options opt;
    check(parse({"--arrival"}, opt) && opt.takeOver({.reverse = true}), "R at rest");
    for (int i = 0; i < 120; ++i) m.step(dt, {.throttle = .35f, .reverse = true});
    check(m.player().speed < -.5f && m.telemetry().gear == -1 && !m.telemetry().hits, "manual reverse");
    check(driver.start(m) && !driver.holding(), "restart clears hold");
    for (int i = 0; i < 8 * 120; ++i) m.step(dt, driver.step(m, dt));
    check(length(m.player().p - early.p) < .001f && !m.telemetry().hits, "repeatable start");
    check(parse({"--arrival"}, opt) && opt.takeOver({.throttle = 1}), "accelerator at speed");
    m.step(dt, {.throttle = 1, .turn = .5f});
    check(m.player().steer > early.steer && m.telemetry().throttle > .14f, "manual pedal and steering");
  }
  return g;
}
} // namespace

int main() {
  inputs();
  auto map = loadMap("assets/pearl.map");
  site(map);
  arrival::Drive driver;
  check(driver.load(map), "St Regis unavailable");
  Motion m;
  m.init(map);
  RoadFootprint roads(map);
  {
    Scene scene;
    buildRoads(scene, map);
    buildLandmarks(scene, map);
    buildLandscape(scene, map);
    check(m.setRoadBarriers(scene.barriers) > 0, "barriers");
  }
  check(applyWorldFixtures(m, map) > 1000 && !landscapeSolids().empty(), "fixtures");
  Survey survey(map, m);
  SoundScene sound;
  sound.build(map);
#ifdef PEARL_ARRIVAL_QUEUE
  // Three crossings on Street 110 and a left turn across the uphill drive.
  struct Trial { int seed; float from; };
  for (Trial trial : {Trial{116351795, 40}, {608723301, 40}, {659870306, 40}, {600161220, 445}}) {
    Crossing crossing{trial.from};
    run(m, driver, survey, roads, sound, trial.seed, &crossing);
    std::printf("  crossing car %u, minimum gap %.3f m\n", crossing.id, crossing.gap);
    check(crossing.cleared && crossing.gap > .35f && crossing.gap < 6, "crossing did not clear safely");
  }
  CourtExit court;
  run(m, driver, survey, roads, sound, 144171462, nullptr, &court);
  std::printf("  court entry %u, exit %u, minimum gap %.3f m\n", court.inbound, court.outbound, court.gap);
  check(court.cleared && court.gap > .15f && court.gap < 2, "opposing court movements did not clear safely");
#else
  float meeting = 100, passing = 100;
  for (int seed : {0, 3, 6, 7, 17}) {
    auto g = run(m, driver, survey, roads, sound, seed);
    meeting = std::min(meeting, g.meeting);
    passing = std::min(passing, g.passing);
  }
  std::printf("Minimum gaps for oncoming traffic on the ramp %.3fm, circulating past the stop %.3fm\n",
              meeting, passing);
  check(meeting < 5 && passing < 5, "missing oncoming or passing coverage");
#endif
}
