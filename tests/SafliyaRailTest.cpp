// Seaward promenade rail past the Abraj booth kiosks on Al Safliya (docs/SafliyaRail.md). Builds the real road layer,
// finds the new run by its contact faces in frame F of way 618291767 and checks placement, clearance, height, the
// contact gap and that a map failing the registration gets no new geometry. Build: tests/check-safliyarail.sh.
#include "AbrajApron.hpp"
#include "AbrajRoad.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace pearl;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static float dist2d(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
static float segDist(Vec3 p, Vec3 a, Vec3 b) {
  float dx = b.x - a.x, dz = b.z - a.z, l = dx * dx + dz * dz, t = l > 0 ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / l, 0.f, 1.f) : 0;
  return std::hypot(p.x - a.x - t * dx, p.z - a.z - t * dz);
}
struct Run { std::vector<RoadBarrier> run, rest; size_t iron = 0; };
static Run build(const MapData& map, const abrajapron::Frame& F) {
  Scene sc; buildRoads(sc, map); Run r;
  for (const RoadBarrier& b : sc.barriers) {
    float sa, da, sb, db; F.local(b.a, sa, da); F.local(b.b, sb, db);
    bool mine = sa > -31 && sb < 20 && da > 5 && da < 9 && db > 5 && db < 9 && std::fabs(b.a.y - b.lowA - 1.04f) < .003f;
    (mine ? r.run : r.rest).push_back(b);
  }
  for (const Instance& in : sc.objects) for (const Vertex& v : sc.meshes[in.mesh].v) {   // iron in the new corridor
    float c = std::cos(in.yaw), s = std::sin(in.yaw), sl, dl;
    Vec3 p{v.p.x * c - v.p.z * s + in.p.x, v.p.y + in.p.y, v.p.x * s + v.p.z * c + in.p.z};
    F.local(p, sl, dl);
    if (v.mat == Metal && v.c.x < .06f && sl > -26 && sl < 1 && std::fabs(dl - 8.5f) < .25f) r.iron++;
  }
  return r;
}
int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  const abrajapron::Frame F = abrajapron::frame(map);
  CHECK(F.ok, "booth frame of way 618291767 not registered");
  if (!F.ok) return 1;
  Run real = build(map, F);
  CHECK(real.run.size() == 43, "%zu new contact spans, want 43 of about 1 m", real.run.size());
  if (real.run.empty()) return 1;
  float s0, d0, sE, dE, minClear = 1e9f, minGap = 1e9f, maxDy = 0, minBack = 1e9f;
  F.local(real.run.front().a, s0, d0); F.local(real.run.back().b, sE, dE);
  std::printf("run s %.2f..%.2f, d %.2f..%.2f, join (%.2f, %.3f, %.2f)\n", s0, sE, d0, dE, real.run.back().b.x, real.run.back().lowB, real.run.back().b.z);
  CHECK(std::fabs(real.run.back().b.x + 2132.f) < .01f, "run ends at x %.3f, not on the throat rail's first post", real.run.back().b.x);
  CHECK(std::fabs(s0 + 27.5f) < .01f, "run starts at s %.2f, not just before the board (s -25.1, r 1.25)", s0);
  CHECK(std::fabs(d0 - 8.5f) < .01f, "start d %.3f", d0);
  for (size_t i = 0; i < real.run.size(); ++i) {
    const RoadBarrier& b = real.run[i];
    if (i) CHECK(dist2d(real.run[i - 1].b, b.a) < 1e-4f, "span %zu is not joined to the last", i);
    for (float t = 0; t <= 1.001f; t += .125f) {
      Vec3 p = b.a + (b.b - b.a) * t; float low = b.lowA + (b.lowB - b.lowA) * t, s, d;
      F.local(p, s, d);
      maxDy = std::max(maxDy, std::fabs(low - abraj::bed(p.x) - .154f));
      if (s < 1.6f) minBack = std::min(minBack, d);
      for (int k : {0, 2, 4, 6}) {   // right booth, arch foot, approach post, board
        const auto& q = abrajapron::kSites[k];
        minClear = std::min(minClear, std::hypot(s - q.s, d - q.d) - q.r);
      }
      for (const RoadBarrier& o : real.rest) minGap = std::min(minGap, segDist(p, o.a, o.b));
    }
  }
  std::printf("held d >= %.3f to s 1.6, booth/arch/board clearance %.2f m, height error %.4f m, gap to other faces %.2f m, iron verts %zu\n",
              minBack, minClear, maxDy, minGap, real.iron);
  CHECK(minBack > 8.49f, "rail comes in to d %.3f beside the kiosk", minBack);
  CHECK(minClear > .55f, "rail within %.2f m of a measured fixture footprint", minClear);
  CHECK(maxDy < .002f, "foot leaves the pavement height by %.4f m", maxDy);
  CHECK(minGap > 1.f, "contact only %.2f m from another face", minGap);
  CHECK(real.iron > 400, "only %zu iron vertices along the held run", real.iron);
  RoadFootprint foot(map); int paved = 0;
  for (const RoadBarrier& b : real.run) paved += foot.onPaved(b.a.x, b.a.z, .5f);
  std::printf("rail feet on road-layer paving within 0.5 m: %d of %zu\n", paved, real.run.size());
  MapData moved = map;   // error control: a seventeenth tag fails the registration, the road layer is otherwise the same
  for (Way& w : moved.ways) if (w.id == abrajapron::kWay) w.tags["pearl:check"] = "1";
  CHECK(!abrajapron::frame(moved).ok, "control map still registers");
  Run ctl = build(moved, abrajapron::frame(map));
  CHECK(ctl.run.empty() && ctl.iron == 0, "control map has %zu spans and %zu iron verts", ctl.run.size(), ctl.iron);
  bool same = ctl.rest.size() == real.rest.size();
  for (size_t i = 0; same && i < ctl.rest.size(); ++i)
    same = dist2d(ctl.rest[i].a, real.rest[i].a) < 1e-5f && dist2d(ctl.rest[i].b, real.rest[i].b) < 1e-5f && ctl.rest[i].a.y == real.rest[i].a.y;
  CHECK(same, "other contact faces differ: %zu vs %zu", ctl.rest.size(), real.rest.size());
  std::printf("%d of %d checks failed\n", fails, checks);
  return fails ? 1 : 0;
}
