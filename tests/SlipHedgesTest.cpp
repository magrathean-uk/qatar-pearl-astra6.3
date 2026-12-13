// Clipped hedge on the right-hand lawn of slip 162348033 against Drive 23 (docs/SlipHedges.md). Measures the emitted
// hedge pieces in the built Landscape, independently of the node table, against anchors from docs/ref/SlipHedges.csv,
// the vertical plane sweep and the film. Lane: test (Linux), tests/check-sliphedges.sh.
#include "BoulevardGarden.hpp"
#include "Landscape.hpp"
#include "Terrain.hpp"
#include "Map.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
#include <tuple>
#include <vector>
using namespace pearl;
namespace bg = pearl::boulevardgarden;

static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { ++failures; std::printf("FAIL %s:%d: ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static Vec3 world(const Instance& o, Vec3 v) {
  const float c = std::cos(o.yaw), s = std::sin(o.yaw), x = v.x * o.scale.x, y = v.y * o.scale.y, z = v.z * o.scale.z;
  return {o.p.x + x * c - z * s, o.p.y + y, o.p.z + x * s + z * c};
}
static bool hasMat(const Mesh& m, uint32_t mat) { for (const Vertex& v : m.v) if (v.mat == mat) return true; return false; }
static bool clippedLeaves(const Mesh& m) { return std::any_of(m.v.begin(), m.v.end(), [](const Vertex& v) { return v.mat == Leaves && v.v == -65536.f; }); }
// Exact content identity: every vertex byte (Vertex is 48 packed bytes, Pearl.hpp) and every index.
static bool same(const Mesh& a, const Mesh& b) {
  return a.i == b.i && a.v.size() == b.v.size() && (a.v.empty() || std::memcmp(a.v.data(), b.v.data(), a.v.size() * sizeof(Vertex)) == 0);
}
using Key = std::tuple<uint32_t, long, long, long, long>;
static long q(float v) { return std::lround(v * 1000.f); }
static Key key(const Instance& o, uint32_t mesh) { return {mesh, q(o.p.x), q(o.p.y), q(o.p.z), q(o.yaw)}; }

// One emitted hedge piece, measured from its world vertices.
struct Seen { float s, front, back, top, foot, yawOff; const Instance* o; };

// Independent anchors. kind 0: measured face (CSV, medium/high); 1: plane sweep band; 2: film only.
// front: expected front-face offset; tol: allowed error; top: expected top above road (0 = not checked).
struct Anchor { float s0, s1, front, tol, top, topTol; int kind; const char* why; };
constexpr Anchor kAnchors[] = {
  {82.f, 88.f, 6.74f, .25f, 1.27f, .12f, 0, "CSV face 82-88, medium"},
  {130.f, 135.f, 6.70f, .40f, 1.45f, .12f, 0, "CSV face 130-135, medium, front 7.00 to 6.40"},
  {58.f, 66.f, 7.2f, .6f, 0, 0, 1, "sweep 0.85-1.65 m, d 7.0-7.7"},
  {90.f, 96.f, 6.6f, .6f, 0, 0, 1, "sweep 0.85-1.25 m, d 6.1-7.1"},
  {106.f, 112.f, 6.7f, .6f, 0, 0, 1, "sweep 1.25-1.65 m, d 6.2-7.1; anchors top 1.65-1.69"},
  {170.f, 190.f, 9.9f, .8f, 0, 0, 1, "sweep 0.85-1.25 m, d 9.3-10.2; Q_7979 and Q_7986 far back"},
  {206.f, 224.f, 9.7f, .8f, 0, 0, 1, "sweep 0.85-1.25 m, d 9.4-11.5"},
  {240.f, 250.f, 7.0f, .6f, 0, 0, 1, "sweep 0.85-1.25 m, d 6.6-7.6; 1.25-1.65 m, d 7.9-8.7"},
  {264.f, 276.f, 12.3f, .9f, 0, 0, 1, "sweep 0.85-1.25 m, d 11.3-13.3 behind the palms"},
  {294.f, 300.f, 6.6f, .5f, 0, 0, 1, "sweep 0.85-1.25 m, d 6.4-6.8 under the ficus"},
};

int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  CHECK(bg::present(map), "real map must match");
  MapData control = map; for (Way& w : control.ways) if (w.id == bg::kSlip) w.tags["maxspeed"] = "60";
  Scene A, C;
  buildLandscape(A, map); const std::vector<LandscapeSolid> solids = landscapeSolids(); const LandscapeStats stA = landscapeStats();
  buildLandscape(C, control); const LandscapeStats stC = landscapeStats();
  const TerrainField field(map);

#ifdef SLIPPROOF_PERTURB   // negative controls for tests/check-slipproof.sh; each must fail the checks below
  {
    auto& M = A.meshes; auto& O = A.objects;
    const uint32_t last = uint32_t(M.size() - 1);
    if (SLIPPROOF_PERTURB == 1) {   // one real low planting added on the open lawn, on an existing shared low mesh
      for (const Instance& o : C.objects) {
        const Mesh& m = C.meshes[o.mesh];
        if (o.nearD != 0 || hasMat(m, Bark) || clippedLeaves(m) || m.v.empty()) continue;
        for (uint32_t j = 0; j < M.size(); ++j) if (same(M[j], m)) {
          Instance n = o; n.mesh = j; n.p = bg::point(156.f, 10.f); n.p.y = field.height(n.p.x, n.p.z); O.push_back(n); break;
        }
        break;
      }
    }
    if (SLIPPROOF_PERTURB == 2) M[last].v[0].p.y += .01f;           // one shared vertex after the insert moved
    if (SLIPPROOF_PERTURB == 3) std::swap(M[last], M[last - 1]);    // shared meshes after the insert reordered
    if (SLIPPROOF_PERTURB == 4) M.push_back(bg::bedCap());          // a third private template
  }
#endif

  // boulevard_site::finish inserts two private bed templates (bg::bedBody, bg::bedCap) as one adjacent pair; later passes
  // append shared meshes after them, so a control mesh id i is A id i, or i + 2 from the insert on. Locate the pair by exact
  // content, prove every shared mesh keeps its content across the map (far skyline chunks over the site aside), and compare
  // placements in A's numbering. With no pair located every check still runs on the identity map and fails loudly.
  const size_t nA = A.meshes.size(), nC = C.meshes.size();
  const Mesh bodyRef = bg::bedBody(), capRef = bg::bedCap();
  std::vector<uint32_t> bodyIds, capIds;
  for (size_t i = 0; i < nA; ++i) {
    if (same(A.meshes[i], bodyRef)) bodyIds.push_back(uint32_t(i));
    if (same(A.meshes[i], capRef)) capIds.push_back(uint32_t(i));
  }
  size_t inControl = 0;
  for (const Mesh& m : C.meshes) if (same(m, bodyRef) || same(m, capRef)) ++inControl;
  CHECK(bodyIds.size() == 1 && capIds.size() == 1, "private templates: %zu bed bodies, %zu caps", bodyIds.size(), capIds.size());
  CHECK(inControl == 0, "control holds %zu bed templates", inControl);
  const bool located = bodyIds.size() == 1 && capIds.size() == 1 && capIds[0] == bodyIds[0] + 1 && nA == nC + 2;
  if (bodyIds.size() == 1 && capIds.size() == 1)
    CHECK(capIds[0] == bodyIds[0] + 1, "bed body %u and cap %u are not one adjacent pair", bodyIds[0], capIds[0]);
  const size_t at = located ? bodyIds[0] : nC;
  auto mapped = [&](uint32_t i) { return uint32_t(i < at ? i : (located ? i + 2 : i)); };
  {
    std::set<uint32_t> chunkA, chunkC;
    for (const auto& o : A.objects) if (o.nearD >= 640) chunkA.insert(o.mesh);
    for (const auto& o : C.objects) if (o.nearD >= 640) chunkC.insert(o.mesh);
    size_t changed = 0, moved = 0;
    for (uint32_t i = 0; i < nC; ++i) {
      const uint32_t j = mapped(i);
      if (j < nA && same(A.meshes[j], C.meshes[i])) { if (j != i) ++moved; continue; }
      ++changed;
      CHECK(j < nA && chunkA.count(j) && chunkC.count(i), "shared mesh %u (control %u) changed or moved", j, i);
    }
    CHECK(changed <= 8, "skyline chunks changed: %zu", changed);
    std::printf("mesh map: bed pair at %zu, %zu shared meshes shifted by 2 and byte-identical, %zu skyline chunks differ\n", at, moved, changed);
  }

  std::multiset<Key> kc; for (const auto& o : C.objects) kc.insert(key(o, mapped(o.mesh)));   // control ids in A's numbering
  std::vector<Seen> seen; size_t lawnOther = 0, lod1 = 0;
  for (const auto& o : A.objects) {
    if (o.nearD >= 640 || kc.count(key(o, o.mesh))) continue;
    const Mesh& m = A.meshes[o.mesh];
    const bg::Frame f = bg::frame(o.p);
    if (f.d < bg::kSlipHalf || f.s < bg::kLawnFrom - 1 || f.s > bg::slipLength()) continue;   // divider and elsewhere
    if (hasMat(m, Bark)) continue;   // palms and trees
    if (!clippedLeaves(m)) { if (o.nearD == 0) ++lawnOther; continue; }
    if (o.nearD > 0) { ++lod1; continue; }
    Seen s{f.s, 1e9f, -1e9f, -1e9f, 1e9f, 0, &o};
    for (const Vertex& v : m.v) {
      const Vec3 w = world(o, v.p); const bg::Frame g = bg::frame(w);
      s.front = std::min(s.front, g.d); s.back = std::max(s.back, g.d); s.top = std::max(s.top, w.y); s.foot = std::min(s.foot, w.y);
    }
    s.yawOff = std::fabs(std::remainder(o.yaw - bg::alongYaw(f.s), 3.14159265f));
    seen.push_back(s);
  }
  std::sort(seen.begin(), seen.end(), [](const Seen& a, const Seen& b) { return a.s < b.s; });

  // ---- coverage, budget and kind of planting
  float length = 0; for (const Seen& s : seen) length += s.o->scale.x * 2.f;
  CHECK(seen.size() >= 45 && length >= 170.f, "lawn hedge pieces %zu, length %.1f m", seen.size(), length);
  CHECK(lod1 == seen.size(), "every piece has its far band (%zu of %zu)", lod1, seen.size());
  CHECK(lawnOther == 0, "%zu ground beds or other low planting added on the open lawn", lawnOther);
  CHECK(A.meshes.size() == C.meshes.size() + 2, "no new meshes beyond the two bed templates (%zu vs %zu)", A.meshes.size(), C.meshes.size());
  CHECK(long(stA.meshBytes) - long(stC.meshBytes) < 100 * 1024, "mesh bytes +%ld", long(stA.meshBytes) - long(stC.meshBytes));

  // ---- signed positions: lawn side, off the kerb and walk, the open lawn kept, nothing in the tower gap or past it
  float minFront = 1e9f, maxBack = 0;
  for (const Seen& s : seen) {
    minFront = std::min(minFront, s.front); maxBack = std::max(maxBack, s.back);
    CHECK(s.front > 5.6f, "hedge front %.2f at s %.1f too close to the kerb", s.front, s.s);
    CHECK(!(s.s > 148.f && s.s < 164.f), "hedge in the open lawn at s %.1f", s.s);
    CHECK(s.s < 323.f, "hedge in the tower gap or by the walk at s %.1f", s.s);
    CHECK(s.back < 14.5f, "hedge beyond the lawn at s %.1f (back %.2f)", s.s, s.back);
  }
  // s 142..319 runs well back from the slip: the mean front there is beyond d 9.
  { float sum = 0; int n = 0; for (const Seen& s : seen) if (s.s > 160 && s.s < 320) { sum += s.front; ++n; }
    CHECK(n > 0 && sum / n > 9.f, "mean front s 160-320 %.2f over %d pieces", n ? sum / n : 0.f, n); }

  // ---- anchors
  for (const Anchor& a : kAnchors) {
    float sum = 0, topSum = 0; int n = 0;
    for (const Seen& s : seen) if (s.s >= a.s0 && s.s <= a.s1) { sum += s.front; topSum += s.top; ++n; }
    CHECK(n > 0, "no hedge at the %s anchor s %.0f-%.0f", a.why, a.s0, a.s1);
    if (!n) continue;
    const float front = sum / n, top = topSum / n;
    CHECK(std::fabs(front - a.front) <= a.tol, "s %.0f-%.0f front %.2f vs %.2f (%s)", a.s0, a.s1, front, a.front, a.why);
    if (a.top > 0) CHECK(std::fabs(top - a.top) <= a.topTol, "s %.0f-%.0f top %.2f vs %.2f (%s)", a.s0, a.s1, top, a.top, a.why);
    std::printf("anchor s %5.0f-%-5.0f kind %d: %d pieces, front %.2f (want %.2f +-%.2f), top %.2f%s\n", a.s0, a.s1, a.kind, n,
                front, a.front, a.tol, top, a.top > 0 ? "" : " (not anchored)");
  }

  // ---- shape: tops between the measured 1.2 and 1.7 m, wandering a little; bent runs; chamfered lower ends
  float topLo = 1e9f, topHi = 0, bend = 0, widest = 0; int lowerEnds = 0;
  for (const Seen& s : seen) widest = std::max(widest, s.o->scale.z);
  for (size_t i = 0; i < seen.size(); ++i) {
    const Seen& s = seen[i];
    topLo = std::min(topLo, s.top); topHi = std::max(topHi, s.top); bend = std::max(bend, s.yawOff);
    if (s.o->scale.z < .9f * widest) ++lowerEnds;
  }
  CHECK(topLo > 1.0f && topHi < 1.75f, "hedge tops %.2f..%.2f m above the road", topLo, topHi);
  { int wander = 0; for (size_t i = 1; i < seen.size(); ++i) if (std::fabs(seen[i].top - seen[i - 1].top) > .012f) ++wander;
    CHECK(wander * 3 > int(seen.size()), "clipped tops too uniform (%d steps)", wander); }
  CHECK(bend > .25f, "no bent run (max yaw off the slip %.2f rad)", bend);
  CHECK(lowerEnds >= 8, "chamfered ends %d", lowerEnds);

  // ---- ground: every foot on or just under Terrain's lawn, never floating, never on a carriageway
  // Float: the lowest hedge vertex above the ground anywhere under the piece. Sink: ground above the clipped body's seat.
  float worstFloat = -1e9f, worstSink = -1e9f, groundLo = 1e9f, groundHi = -1e9f;
  for (const Seen& s : seen) {
    const Instance& o = *s.o; const float c = std::cos(o.yaw), sn = std::sin(o.yaw);
    for (float fx : {-1.f, -.5f, 0.f, .5f, 1.f}) for (float fz : {-.45f, 0.f, .45f}) {
      const float lx = fx * o.scale.x, lz = fz * o.scale.z;
      const float x = o.p.x + lx * c - lz * sn, z = o.p.z + lx * sn + lz * c, g = field.height(x, z);
      groundLo = std::min(groundLo, g); groundHi = std::max(groundHi, g);
      worstFloat = std::max(worstFloat, s.foot - g); worstSink = std::max(worstSink, g - o.p.y);
      CHECK(field.kind(x, z) == Ground::Grass || field.kind(x, z) == Ground::Land, "hedge foot off the lawn at %.1f %.1f", x, z);
    }
  }
  CHECK(worstFloat <= .005f && worstSink < .12f, "foot float %.3f sink %.3f", worstFloat, worstSink);

  // ---- every trunk, palm and pole kept, and clear of the hedge
  float stemGap = 1e9f;
  for (const LandscapeSolid& t : solids) {
    const bg::Frame f = bg::frame(t.p);
    if (f.d < bg::kSlipHalf || f.d > 17 || f.s < bg::kLawnFrom || f.s > 330) continue;
    for (const Seen& s : seen) {
      const Instance& o = *s.o; const float c = std::cos(o.yaw), sn = std::sin(o.yaw);
      const float dx = t.p.x - o.p.x, dz = t.p.z - o.p.z, lx = dx * c + dz * sn, lz = -dx * sn + dz * c;
      const float hx = o.scale.x, hz = .45f * o.scale.z;   // template half length 1, half width .45
      const float ex = std::max(0.f, std::fabs(lx) - hx), ez = std::max(0.f, std::fabs(lz) - hz);
      stemGap = std::min(stemGap, std::hypot(ex, ez) - t.radius);
    }
  }
  CHECK(stemGap > .1f, "hedge within %.2f m of a trunk or pole", stemGap);

  std::printf("SlipHedges: %zu pieces, %.1f m, front %.2f..%.2f, back to %.2f, tops %.2f..%.2f, max bend %.2f rad, %d narrowed ends, "
              "foot float %.3f sink %.3f (ground %.3f..%.3f), trunk gap %.2f, hedge segs %zu->%zu, beds %zu->%zu, mesh %+ld bytes\n",
              seen.size(), length, minFront, seen.empty() ? 0.f : seen.front().front, maxBack, topLo, topHi, bend, lowerEnds, worstFloat, worstSink, groundLo, groundHi, stemGap,
              stC.hedgeRuns, stA.hedgeRuns, stC.beds, stA.beds, long(stA.meshBytes) - long(stC.meshBytes));
  if (failures) { std::printf("%d failure(s)\n", failures); return 1; }
  std::printf("PASS\n");
  return 0;
}
