// Start placement on synthetic roads (docs/SpawnRoad.md). Portable C++26, lane test (Linux); build: tests/check-placecar.sh.
// spawnNear must give a start the ordinary autopilot can drive away from, facing within 90 deg of the bearing asked
// for, near the point asked for; a lone short dead end (sparse map) still gets the plain nearest-lane start.
#include "../src/Motion.hpp"
#include <cmath>
#include <cstdio>
using namespace pearl;
static int fails = 0, checks = 0;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { fails++; std::printf("FAIL %s:%d %s | ", __FILE__, __LINE__, #cond); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static int64_t nid = 1;
static Vec3 P(float x, float z) { return {x, 0, z}; }
static Way road(std::vector<Vec3> pts, bool closed = false) {
  Way w; w.id = nid++; w.pts = std::move(pts); w.closed = closed; w.tags["highway"] = "residential"; return w;
}
static const float kPi = 3.14159265f, kDeg = kPi / 180.0f;
static float off(float a, float b) { return std::fabs(std::remainder(a - b, 2 * kPi)); }
// A 400 x 200 m one-block ring (a through network), a 120 m dead-end street north from the middle of its south side,
// and a 56 m dead-end stub east from the middle of its west side.
static MapData town() {
  MapData m;
  m.ways.push_back(road({P(-200, 0), P(0, 0), P(200, 0), P(200, 200), P(-200, 200), P(-200, 100), P(-200, 0)}));
  m.ways.push_back(road({P(0, 0), P(0, -60), P(0, -120)}));
  m.ways.push_back(road({P(-200, 100), P(-144, 100)}));
  return m;
}
struct Run { Pose start; float metres, along; int hits; };
// ordinary autopilot for secs from spawnNear(q, bearing); along = furthest progress along the bearing from the start
static Run drive(const MapData& map, Vec3 q, float bearing, float secs) {
  Motion mo; mo.init(map); mo.setTrafficDensity(0.0f);
  Run r; r.start = mo.spawnNear(q, bearing); mo.reset(r.start.p, r.start.yaw); r.along = 0;
  for (int i = 0; i < int(secs * 60); i++) {
    mo.step(1.0f / 60, mo.autopilot());
    Vec3 p = mo.player().p;
    r.along = std::max(r.along, (p.x - r.start.p.x) * std::sin(bearing) - (p.z - r.start.p.z) * std::cos(bearing));
  }
  r.metres = mo.telemetry().odometer; r.hits = mo.telemetry().hits;
  return r;
}
static void report(const char* what, Vec3 q, float b, const Run& r) {
  std::printf("%-34s query (%.0f, %.0f) bearing %3.0f: start (%.1f, %.1f) yaw %.1f, %.0f m from query, drove %.0f m, %.0f m along, %d hits\n", what, q.x,
              q.z, b / kDeg, r.start.p.x, r.start.p.z, r.start.yaw / kDeg, std::hypot(r.start.p.x - q.x, r.start.p.z - q.z), r.metres, r.along, r.hits);
}
int main() {
  MapData map = town();
  {  // 1. the tip of a dead end, facing into it: back down the same street to where 40 m of road remain, not stuck at the end
    Vec3 q = P(2, -118); float b = 0;
    Run r = drive(map, q, b, 20); report("dead-end tip, facing in", q, b, r);
    CHECK(off(r.start.yaw, b) < 45 * kDeg, "start turned %.0f deg from the bearing", off(r.start.yaw, b) / kDeg);
    CHECK(std::fabs(r.start.p.x) < 4 && r.start.p.z < -40 && r.start.p.z > -90, "start left the dead-end street: (%.1f, %.1f)", r.start.p.x, r.start.p.z);
    CHECK(r.metres > 25 && r.along > 25 && r.hits == 0, "no progress from the dead-end tip: %.0f m, %.0f m along", r.metres, r.along);
  }
  {  // 2. near the entrance of the dead end facing in: a real start in that street, near the query
    Vec3 q = P(3, -15); float b = 0;
    Run r = drive(map, q, b, 20); report("dead-end entrance, facing in", q, b, r);
    CHECK(off(r.start.yaw, b) < 10 * kDeg && std::fabs(r.start.p.x) < 4 && std::hypot(r.start.p.x - q.x, r.start.p.z - q.z) < 8,
          "entrance start moved: (%.1f, %.1f) yaw %.0f", r.start.p.x, r.start.p.z, r.start.yaw / kDeg);
    CHECK(r.along > 60 && r.hits == 0, "no progress into the dead-end street: %.0f m along", r.along);
  }
  {  // 3. leaving the dead end facing out: the outbound lane, onto the ring
    Vec3 q = P(-3, -100); float b = kPi;
    Run r = drive(map, q, b, 30); report("dead end, facing out", q, b, r);
    CHECK(off(r.start.yaw, b) < 10 * kDeg && std::hypot(r.start.p.x - q.x, r.start.p.z - q.z) < 8, "outbound start moved: (%.1f, %.1f)", r.start.p.x, r.start.p.z);
    CHECK(r.metres > 150 && r.along > 90 && r.hits == 0, "outbound start did not get out: %.0f m, %.0f m along", r.metres, r.along);
  }
  // 4. between a perpendicular dead-end stub (near) and an aligned through road 60-70 m away, both ways along the road:
  //    the aligned road, driving off in the facing asked for, not the stub end or a 90 deg turn
  for (float b : {0.0f, kPi}) {
    Vec3 q = P(-134, 102);
    Run r = drive(map, q, b, 30); report(b == 0 ? "beside a stub, north" : "beside a stub, south", q, b, r);
    CHECK(off(r.start.yaw, b) < 45 * kDeg, "start turned %.0f deg from the bearing", off(r.start.yaw, b) / kDeg);
    CHECK(std::hypot(r.start.p.x - q.x, r.start.p.z - q.z) < 120, "start %.0f m away", std::hypot(r.start.p.x - q.x, r.start.p.z - q.z));
    CHECK(r.metres > 150 && r.along > 60 && r.hits == 0, "no progress along the bearing: %.0f m, %.0f m along", r.metres, r.along);
  }
  {  // 5. on the ring, both facings: right lane, facing kept, never spun 180 deg
    for (float b : {90 * kDeg, -90 * kDeg}) {
      Motion mo; mo.init(map); Pose s = mo.spawnNear(P(50, 1), b);
      CHECK(off(s.yaw, b) < 10 * kDeg && std::fabs(s.p.x - 50) < 3 && std::fabs(s.p.z) < 4 && mo.onRoad(s.p), "ring start (%.1f, %.1f) yaw %.0f", s.p.x, s.p.z, s.yaw / kDeg);
    }
  }
  {  // 6. sparse map: a lone 30 m dead end (no lane has 40 m ahead) keeps the plain nearest-lane start on it
    MapData lone; lone.ways.push_back(road({P(0, 0), P(0, -30)}));
    Motion mo; mo.init(lone);
    for (float b : {0.0f, kPi}) {
      Pose s = mo.spawnNear(P(1, -12), b);
      std::printf("lone dead end bearing %3.0f: start (%.1f, %.1f) yaw %.1f\n", b / kDeg, s.p.x, s.p.z, s.yaw / kDeg);
      CHECK(mo.onRoad(s.p) && std::fabs(s.p.x) < 4 && std::fabs(s.p.z + 12) < 3 && off(s.yaw, b) < 10 * kDeg, "lone dead end start (%.1f, %.1f) yaw %.0f", s.p.x, s.p.z, s.yaw / kDeg);
    }
  }
  std::printf("placecar: %d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
