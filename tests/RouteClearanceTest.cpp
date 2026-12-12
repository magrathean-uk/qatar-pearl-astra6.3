// Route clearance check (docs/RouteClearance.md). Two parts:
//  1. src/RouteClearance.hpp: the steering-reserve speed against the Land Cruiser's steering limit.
//  2. Quiet-road hands-free drives from all ten starts (density 0, default seed): no static collisions, and every
//     instant the car centre is outside Motion::onRoad (way capsule + 0.25 m) is classified against the surface the
//     Roads layer actually builds (RoadFootprint): carriageway incl. junction corner fillets (onRoad's capsules do not
//     cover the fillets), kerb or pavement band, or bare ground.
// Usage: route-clearance-test [seconds per start, default 300]. Exit 0 when part 1 holds, no drive hits a static body
// and no drive puts its centre on bare ground or its body corners outside the paved surface.
#include "Motion.hpp"
#include "Roads.hpp"
#include "RouteClearance.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace pearl;

static int fails = 0;
static void expect(bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n", what); fails++; } }

int main(int argc, char** argv) {
  namespace rc = clearance;
  // 1. Steering reserve: the bend never needs more than kSteerShare of the limit at the planned speed, unless the
  //    bend is tighter than the reserve allows at any speed (then crawl).
  for (float R : {4.f, 6.f, 8.f, 10.f, 15.f, 25.f, 60.f, 200.f}) {
    float k = 1 / R, v = rc::steerSpeed(k), need = std::atan(rc::kWheelbase * k);
    bool reserve = need <= rc::kSteerShare * rc::steerLimit(v) + 1e-4f;
    bool crawl = std::fabs(v - rc::kCrawl) < 1e-4f && need > rc::kSteerShare * rc::steerLimit(rc::kCrawl) - 1e-4f;
    std::printf("bend R=%5.0f m: %.1f km/h, steer %.0f%% of limit\n", R, v * 3.6f, 100 * need / rc::steerLimit(v));
    expect(reserve || crawl, "steering reserve at planned speed");
  }
  expect(rc::steerSpeed(1 / 8.f) * 3.6f < 15.8f, "8 m loop slower than the lateral-grip speed that ran wide");
  expect(rc::steerSpeed(0) > 1e8f, "straight road unlimited");
  expect(rc::approachSpeed(1 / 8.f, 20, 2.2f) > rc::approachSpeed(1 / 8.f, 5, 2.2f), "braking distance raises the approach speed");
  expect(std::fabs(rc::turnBetween(0, -1, 1, 0) - 1.5707963f) < 1e-4f, "turnBetween right angle");

  // 2. Hands-free drives on quiet roads.
  int seconds = argc > 1 ? std::atoi(argv[1]) : 300;
  if (seconds < 1 || seconds > 3600) return 2;
  MapData map = loadMap("assets/pearl.map");
  RoadFootprint foot(map);
  Motion m; m.init(map); m.setTrafficDensity(0);
  std::ifstream starts("assets/spawns.txt");
  std::vector<std::array<float, 3>> rows;
  for (std::string line; std::getline(starts, line);) {
    if (line.empty() || line.front() == '#') continue;
    std::array<float, 3> r{}; if (std::istringstream(line) >> r[0] >> r[1] >> r[2]) rows.push_back(r);
  }
  if (rows.size() < 10) { std::printf("FAIL spawns\n"); return 2; }
  constexpr float deg = 3.14159265358979f / 180.f, HLc = 2.475f, HWc = 0.99f;
  int totalHits = 0; double tBare = 0, tCorner = 0;
  for (int key : {1, 2, 3, 4, 5, 6, 7, 8, 9, 0}) {
    const auto& r = rows[key ? key - 1 : 9];
    m.reset({r[0], 0, r[1]}, r[2] * deg);
    int capsule = 0, fillet = 0, kerb = 0, bare = 0, corner = 0;
    for (int i = 0; i < 120 * seconds; i++) {
      m.step(1.f / 120, m.autopilot());
      Pose p = m.player();
      if (!m.onRoad(p.p)) {
        capsule++;
        if (foot.onCarriageway(p.p.x, p.p.z, p.p.y)) fillet++;
        else if (foot.onPaved(p.p.x, p.p.z)) kerb++;
        else { bare++; if (bare == 1) std::printf("  key %d bare ground at %.1f,%.1f t=%.1f\n", key, p.p.x, p.p.z, i / 120.f); }
      }
      // full chassis: every body corner over paved surface (carriageway at the car's own deck, kerb or pavement)
      Vec3 f = forward(p.yaw), rg = right(p.yaw); bool out = false;
      for (float a : {-1.f, 1.f}) for (float b : {-1.f, 1.f}) {
        Vec3 c = p.p + f * (a * HLc) + rg * (b * HWc);
        out |= !foot.onCarriageway(c.x, c.z, p.p.y) && !foot.onPaved(c.x, c.z);
      }
      if (out) { corner++; if (corner == 1) std::printf("  key %d corner off paving at %.1f,%.1f t=%.1f\n", key, p.p.x, p.p.z, i / 120.f); }
    }
    const auto& t = m.telemetry();
    std::printf("key %d %ds %.0fm hits %d outside-onRoad %.2fs = fillet %.2fs + kerb/pavement %.2fs + bare %.2fs; corner off paving %.2fs\n",
                key, seconds, t.odometer, t.hits, capsule / 120.f, fillet / 120.f, kerb / 120.f, bare / 120.f, corner / 120.f);
    totalHits += t.hits; tBare += bare / 120.0; tCorner += corner / 120.0;
  }
  expect(totalHits == 0, "no static collisions on quiet roads");
  expect(tBare == 0, "car centre never on bare ground");
  expect(tCorner == 0, "body corners always over paved surface");
  std::printf("total hits %d, centre on bare ground %.2fs, body corner off paving %.2fs\n", totalHits, tBare, tCorner);
  std::printf(fails ? "route-clearance: %d failures\n" : "route-clearance: ok\n", fails);
  return fails ? 1 : 0;
}
