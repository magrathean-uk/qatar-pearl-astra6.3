// Roadside fixtures -> Land Cruiser contact on the real map (docs/Fixtures.md). Portable; lane test (Linux).
//   fixtures-test [seconds=75] [compare]   seconds: autopilot run per start; compare: also run every start without fixtures
#include "Landscape.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "Tour.hpp"
#include "VeneziaPosts.hpp"
#include "World.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
using namespace pearl;
namespace {
constexpr float dt = 1.f / 120.f, rad = 3.14159265f / 180.f, HL = 2.475f, HW = 0.99f;
int failures = 0;
void check(bool ok, const char* what) { if (!ok) { std::printf("FAIL: %s\n", what); ++failures; } }
const char* kindName(FixtureKind k) {
  static const char* n[] = {"trunk", "palm", "lamp", "bench", "post", "pole", "gantry", "shelter", "booth", "gate"};
  return n[int(k)];
}
// Depth of a fixture inside the published body footprint (negative = clear).
float penetration(const Pose& p, const Fixture& f) {
  Vec3 d = f.p - p.p; float lx = d.x * std::sin(p.yaw) - d.z * std::cos(p.yaw), lz = d.x * std::cos(p.yaw) + d.z * std::sin(p.yaw);
  float qx = std::clamp(lx, -HL, HL), qz = std::clamp(lz, -HW, HW), g = std::hypot(lx - qx, lz - qz);
  return g > 0 ? f.radius - g : f.radius + std::min(HL - std::fabs(lx), HW - std::fabs(lz));
}
struct Ram { bool clean = false; int fixHits = 0; float impact = 0, vAfter = 0, yawTurn = 0, maxPen = -1, ahead = 0, away = 0; };
// Deliberate kerb excursion: start 6 m short of the fixture on the given bearing (lateral offset to the right), floor it
// to about 20 km/h and hold the wheel straight for 3 s. Clean when nothing but this fixture was hit.
Ram ram(Motion& m, const Fixture& f, float bearing, float lateral) {
  Ram r; Vec3 fw = forward(bearing), rt = right(bearing);
  Vec3 s = f.p - fw * (HL + f.radius + 6.f) - rt * lateral; s.y = f.p.y;
  m.reset(s, bearing);
  if (std::fabs(m.player().p.y - f.p.y) > 0.3f) return r;
  for (int i = 0; i < 3 * 120; i++) {
    Controls c; c.throttle = m.player().speed < 5.5f ? 0.5f : 0.f; m.step(dt, c);
    r.maxPen = std::max(r.maxPen, penetration(m.player(), f)); r.impact = std::max(r.impact, m.telemetry().impact);
  }
  const Pose p = m.player(); r.fixHits = int(m.fixtureStats().hits); r.vAfter = p.speed;
  r.yawTurn = std::fabs(std::remainder(p.yaw - bearing, 2 * 3.14159265f)) / rad;
  r.ahead = (f.p.x - p.p.x) * fw.x + (f.p.z - p.p.z) * fw.z;
  r.away = -((p.p.x - s.x) * rt.x + (p.p.z - s.z) * rt.z);  // sideways shift away from a post on the right
  r.clean = m.telemetry().hits == r.fixHits && r.fixHits > 0;
  return r;
}
struct Drive { float metres = 0, longest = 0; int hits = 0; uint64_t contacts = 0, passes = 0, pairs = 0; uint32_t maxPairs = 0; double us = 0; };
Drive autopilot(Motion& m, Vec3 at, float yaw, float seconds) {
  Drive d; m.reset(at, yaw); int held = 0, longest = 0;
  auto t0 = std::chrono::steady_clock::now();
  for (int i = 0; i < int(seconds * 120); i++) { m.step(dt, m.autopilot()); held = std::fabs(m.player().speed) < .3f ? held + 1 : 0; longest = std::max(longest, held); }
  d.us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / (seconds * 120);
  const auto& fs = m.fixtureStats();
  d.metres = m.telemetry().odometer; d.hits = m.telemetry().hits; d.longest = longest / 120.f;
  d.contacts = fs.contacts; d.passes = fs.passes; d.pairs = fs.pairTests; d.maxPairs = fs.maxPairs;
  return d;
}
}  // namespace

int main(int argc, char** argv) {
  float seconds = argc > 1 ? float(std::atof(argv[1])) : 75.f;
  bool compare = argc > 2 && !std::strcmp(argv[2], "compare");
  MapData map = loadMap("assets/pearl.map");
  if (map.ways.empty()) { std::printf("FAIL: assets/pearl.map\n"); return 2; }
  Motion m; m.init(map);
  { Scene sc; buildLandscape(sc, map); }
  auto t0 = std::chrono::steady_clock::now();
  std::vector<Fixture> all = worldFixtures(map);
  size_t kept = m.setFixtures(all);
  const FixtureStats st = m.fixtureStats();
  check(venezia::present(map), "missing Corso Venezia posts");
  for (const auto& pair : {venezia::posts, venezia::lowPiers}) {
    for (Vec3 p : pair) {
      int count = 0;
      for (const auto& f : m.fixtures())
        if (f.kind == FixtureKind::Gate && length(f.p - p) < .005f) ++count;
      check(count == 1, "Venezia pier missing from driving scene");
    }
  }
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  int byKind[10][2] = {};
  for (const Fixture& f : all) byKind[int(f.kind)][0]++;
  for (const Fixture& f : m.fixtures()) byKind[int(f.kind)][1]++;
  std::printf("Fixtures offered %zu, kept %zu, phantoms in lanes %zu, invalid %zu (adapter %.0f ms)\n", st.offered, kept, st.inLane, st.invalid, ms);
  for (int k = 0; k < 10; k++) if (byKind[k][0]) std::printf("  %-8s %5d kept of %5d\n", kindName(FixtureKind(k)), byKind[k][1], byKind[k][0]);
  if (std::getenv("PEARL_FIXTURE_PHANTOMS")) {
    Motion probe; probe.init(map);
    for (const Fixture& f : all) if (probe.setFixtures({f}) == 0) std::printf("  phantom %-7s %8.1f %8.1f y %.2f r %.2f\n", kindName(f.kind), f.p.x, f.p.z, f.p.y, f.radius);
  }
  check(kept > 1000 && st.inLane * 20 < st.offered, "adapter kept too few fixtures or dropped over 5% as phantoms");

  // 1. Direct hits on actual fixtures off the carriageway: head-on stops the car, a corner clip deflects it.
  m.setTrafficDensity(0);
  const FixtureKind want[] = {FixtureKind::Trunk, FixtureKind::Palm, FixtureKind::Lamp, FixtureKind::Post, FixtureKind::Bench};
  for (FixtureKind k : want) {
    bool done = false; int tried = 0;
    for (size_t i = 0; i < m.fixtures().size() && !done && tried < 60; i++) {
      Fixture f = m.fixtures()[i];
      if (f.kind != k || m.onRoad(f.p)) continue;
      for (int b = 0; b < 16 && !done; b++) {
        float bearing = b * 22.5f * rad; Vec3 s = f.p - forward(bearing) * (HL + f.radius + 6.f);
        if (!m.onRoad(s)) continue;  // a kerb excursion starts on the road
        ++tried;
        Ram head = ram(m, f, bearing, 0.f);
        if (!head.clean) continue;
        Ram clip = ram(m, f, bearing, HW + f.radius - 0.3f);
        std::printf("Hit %-6s at %7.1f %7.1f y %.2f r %.2f from bearing %5.1f: head-on %.1f m/s impact, %.2f m/s after, %.2f m short, depth max %.3f; corner clip %d hit, turned %.1f deg, pushed %.2f m aside, %.1f m/s after, depth max %.3f\n",
                    kindName(k), f.p.x, f.p.z, f.p.y, f.radius, bearing / rad, head.impact, head.vAfter, head.ahead, head.maxPen, clip.fixHits, clip.yawTurn, clip.away, clip.vAfter, clip.maxPen);
        check(std::fabs(head.vAfter) < 1.0f && head.ahead > 0 && head.maxPen < 0.08f, "head-on fixture hit did not stop the car in front of it");
        check(!clip.clean || ((clip.yawTurn > 1.f || clip.away > 0.1f) && clip.maxPen < 0.08f), "corner clip did not deflect the car");
        done = true;
      }
    }
    if (!done) { std::printf("FAIL: no clean kerb excursion into a %s found\n", kindName(k)); ++failures; }
  }

  // 2. Grade: the Street 201 crest (deck above 2 m) over a ground-level post, and a post on the graded ramp at deck height.
  {
    Pose s = m.spawnNear({-358.f, 0, -831.f}, 25.6f * rad);
    std::vector<Pose> path; m.reset(s.p, s.yaw);
    for (int i = 0; i < 12 * 120; i++) { m.step(dt, m.autopilot()); path.push_back(m.player()); }
    Pose crest = path[0], ramp = path[0];
    for (const Pose& p : path) { if (p.p.y > crest.p.y) crest = p; if (ramp.p.y < 1.4f && p.p.y >= 1.4f && p.p.y < 2.0f) ramp = p; }
    auto run = [&](Vec3 at, bool real) {
      std::vector<Fixture> f = real ? all : std::vector<Fixture>{};
      f.push_back({at, 0.3f, 2.6f, FixtureKind::Post}); m.setFixtures(f, !real);
      m.reset(s.p, s.yaw); uint64_t c = 0;
      for (int i = 0; i < 12 * 120; i++) { m.step(dt, m.autopilot()); }
      c = m.fixtureStats().contacts; return std::pair<uint64_t, int>{c, m.telemetry().hits};
    };
    auto under = run({crest.p.x, 0.f, crest.p.z}, false), onDeck = run(crest.p, false);
    auto below = run({ramp.p.x, 0.f, ramp.p.z}, false), onRamp = run(ramp.p, false);
    std::printf("Grade: crest y %.2f, post on the ground below %llu contacts, on the deck %llu (%d hits); ramp y %.2f, post below %llu, at deck %llu\n",
                crest.p.y, (unsigned long long)under.first, (unsigned long long)onDeck.first, onDeck.second, ramp.p.y,
                (unsigned long long)below.first, (unsigned long long)onRamp.first);
    check(crest.p.y > 2.f && under.first == 0 && onDeck.first > 0, "crest: post on another deck hit, or the same-deck post missed");
    check(ramp.p.y >= 1.4f && below.first == 0 && onRamp.first > 0, "ramp: grade-aware contact wrong");
    m.setFixtures(all);
    m.reset(s.p, s.yaw); for (int i = 0; i < 12 * 120; i++) m.step(dt, m.autopilot());
    std::printf("Grade: Street 201 over the Qanat with every world fixture, %d hits, %llu fixture contacts\n", m.telemetry().hits, (unsigned long long)m.fixtureStats().contacts);
    check(m.telemetry().hits == 0 && m.fixtureStats().contacts == 0, "Street 201 crest not clear with the world fixtures");
  }
  // Parked cars beside a raised deck no longer catch the car driving over them.
  {
    int under = 0;
    for (const TrafficCar& c : m.parked()) if (m.groundHeight(c.pose.p, 8.f) > 1.3f + c.pose.p.y) ++under;
    std::printf("Parked cars beside or below a deck over 1.3 m up: %d\n", under);
  }

  // 3. All ten starts, default traffic, autopilot, fixtures applied through the adapter; then the tour once.
  m.setTrafficDensity(1);
  std::ifstream sp("assets/spawns.txt"); int n = 0; double us = 0; uint64_t passes = 0, pairs = 0; uint32_t maxPairs = 0; float worstHold = 0;
  Motion bare; if (compare) bare.init(map);
  for (std::string line; std::getline(sp, line);) {
    if (line.empty() || line[0] == '#') continue;
    float x, z, y; if (!(std::istringstream(line) >> x >> z >> y)) continue;
    ++n; Drive d = autopilot(m, {x, 0, z}, y * rad, seconds);
    us += d.us; passes += d.passes; pairs += d.pairs; maxPairs = std::max(maxPairs, d.maxPairs); worstHold = std::max(worstHold, d.longest);
    std::printf("Key %d %3.0f s: %7.1f m, %d hits, %llu fixture contacts, longest standstill %.1f s, %.1f us/step, pairs/pass %.2f max %u",
                n % 10, seconds, d.metres, d.hits, (unsigned long long)d.contacts, d.longest, d.us, d.passes ? double(d.pairs) / d.passes : 0., d.maxPairs);
    if (compare) { Drive b = autopilot(bare, {x, 0, z}, y * rad, seconds); std::printf("  | bare %7.1f m, %d hits, standstill %.1f s, %.1f us/step", b.metres, b.hits, b.longest, b.us); }
    std::printf("\n");
    check(d.hits == 0 && d.contacts == 0, "autopilot touched a fixture or hit something");
  }
  check(n == 10, "expected ten starts in assets/spawns.txt");
  std::printf("Ten starts: worst standstill %.1f s, %.1f us/step, %llu collide passes, mean %.2f fixture pairs per pass, max %u\n",
              worstHold, us / std::max(n, 1), (unsigned long long)passes, passes ? double(pairs) / passes : 0., maxPairs);
  check(maxPairs <= 48, "fixture pair count per collide pass above 48");
  {
    std::ifstream f("assets/spawns.txt"); Pose s; s.p = {tour::startX, 0, tour::startZ}; s.yaw = tour::startYawDeg * rad;
    for (std::string line; std::getline(f, line);) { if (line.empty() || line[0] == '#') continue; float x, z, y; if (std::istringstream(line) >> x >> z >> y) { s.p = {x, 0, z}; s.yaw = y * rad; break; } }
    m.reset(s.p, s.yaw); tour::Director d; d.centre(); d.start();
    for (int i = 0; i < 75 * 120; i++) { Controls c = d.step(m.player(), m.autopilot(), dt); m.step(dt, c); }
    std::printf("Tour 75 s: %.1f m, %d hits, %llu fixture contacts\n", m.telemetry().odometer, m.telemetry().hits, (unsigned long long)m.fixtureStats().contacts);
    check(m.telemetry().hits == 0 && m.fixtureStats().contacts == 0, "tour touched a fixture or hit something");
  }
  std::printf(failures ? "fixtures: %d failures\n" : "fixtures: ok\n", failures);
  return failures ? 1 : 0;
}
