// Ras Bu Al Rubbi villas (docs/Rubbi.md): plots, barriers and meshes on the real map. Lane: test (Linux).
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include "RubbiVillas.hpp"
#include "Terrain.hpp"
#include "World.hpp"
#include <cstdio>
#include <set>
#include <stdexcept>
#include <string>

using namespace pearl;
using namespace pearl::rubbi;
static int fails = 0;
static void check(bool ok, const std::string& what) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str()); if (!ok) ++fails; }

static float cross2(P2 a, P2 b, P2 c) { return (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x); }
static float area(const std::vector<P2>& r) { double s = 0; for (size_t k = 0; k < r.size(); ++k) { P2 a = r[k], b = r[(k + 1) % r.size()]; s += a.x * b.z - b.x * a.z; } return float(s / 2); }
// Sutherland-Hodgman clip of convex subject by convex clip ring (same orientation): overlap area.
static float overlap(std::vector<P2> s, const std::vector<P2>& c) {
  float sg = area(c) > 0 ? 1.f : -1.f;
  for (size_t k = 0; k < c.size() && !s.empty(); ++k) {
    P2 a = c[k], b = c[(k + 1) % c.size()]; std::vector<P2> o;
    for (size_t j = 0; j < s.size(); ++j) {
      P2 p = s[j], q = s[(j + 1) % s.size()]; float dp = sg * cross2(a, b, p), dq = sg * cross2(a, b, q);
      if (dp >= 0) o.push_back(p);
      if ((dp >= 0) != (dq >= 0)) { float t = dp / (dp - dq); o.push_back({p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t}); }
    }
    s = o;
  }
  return s.size() < 3 ? 0.f : std::fabs(area(s));
}
static float segDist(P2 p, P2 a, P2 b) {
  float ex = b.x - a.x, ez = b.z - a.z, l2 = ex * ex + ez * ez;
  float t = l2 > 0 ? std::clamp(((p.x - a.x) * ex + (p.z - a.z) * ez) / l2, 0.f, 1.f) : 0;
  return std::hypot(p.x - a.x - ex * t, p.z - a.z - ez * t);
}
static float ringDist(P2 p, const std::vector<P2>& r) { float d = 1e9f; for (size_t k = 0; k < r.size(); ++k) d = std::min(d, segDist(p, r[k], r[(k + 1) % r.size()])); return d; }
static bool inRing(P2 p, const std::vector<P2>& r, float margin) {   // convex, grown by margin
  float sg = area(r) > 0 ? 1.f : -1.f;
  for (size_t k = 0; k < r.size(); ++k) { P2 a = r[k], b = r[(k + 1) % r.size()]; float l = std::hypot(b.x - a.x, b.z - a.z);
    if (l > 1e-4f && sg * cross2(a, b, p) / l < -margin) return false; }
  return true;
}
static Vec3 xform(const Instance& in, Vec3 p) { float c = std::cos(in.yaw), s = std::sin(in.yaw); return {in.p.x + p.x * c - p.z * s, in.p.y + p.y, in.p.z + p.x * s + p.z * c}; }

int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  check(matches(map), "real map has Street 151 (way 770034967) with both surveyed ends");
  { Scene s; check(build(s, MapData{}) == 0 && s.meshes.empty() && s.objects.empty(), "no street, no villas (clipped)"); }
  { MapData m; for (const Way& w : map.ways) if (w.id != kWay) m.ways.push_back(w); Scene s; check(build(s, m) == 0 && s.objects.empty(), "map without Street 151 builds nothing"); }

  // ---- plots: convex closed rings, sizes, no overlap
  std::vector<std::vector<P2>> rings;
  for (int i = 0; i < kPlots; ++i) rings.push_back(compound(i));
  bool convex = true, ccw = true; float amin = 1e9f, amax = 0;
  for (auto& r : rings) {
    float sg = area(r) > 0 ? 1.f : -1.f; if (sg < 0) ccw = false;
    for (size_t k = 0; k < r.size(); ++k) if (sg * cross2(r[k], r[(k + 1) % r.size()], r[(k + 2) % r.size()]) / std::hypot(r[(k + 1) % r.size()].x - r[k].x, r[(k + 1) % r.size()].z - r[k].z) < -5e-3f) convex = false;
    amin = std::min(amin, std::fabs(area(r))); amax = std::max(amax, std::fabs(area(r)));
  }
  check(convex, "every compound ring is convex (gate jambs collinear on the front edge)");
  std::printf("     compound area %.0f..%.0f m2, ring orientation %s\n", amin, amax, ccw ? "positive shoelace" : "mixed");
  float worst = 0, depth = 0;
  for (int i = 0; i < kPlots; ++i) for (int j = 0; j < kPlots; ++j) if (i != j) {
    if (j > i) worst = std::max(worst, overlap(rings[size_t(i)], rings[size_t(j)]));
    for (P2 c : rings[size_t(j)]) if (inRing(c, rings[size_t(i)], 0)) depth = std::max(depth, ringDist(c, rings[size_t(i)]));
  }
  check(depth < .02f && worst < .5f, "compounds do not overlap: party walls share one line (max vertex depth " + std::to_string(depth) + " m, sliver " + std::to_string(worst) + " m2 from cm rounding)");
  float housePad = 1e9f;
  for (int i = 0; i < kPlots; ++i) for (auto& h : house(i)) for (P2 c : h) { housePad = std::min(housePad, inRing(c, rings[size_t(i)], 0) ? ringDist(c, rings[size_t(i)]) : -1.f); }
  check(housePad >= 1.45f, "every house corner inside its compound by >= 1.45 m (min " + std::to_string(housePad) + ")");

  // ---- roads, pavement, sea, beach, verge solids
  RoadFootprint roads(map); TerrainField field(map);
  float roadMin = 1e9f; int paved = 0, wet = 0, beach = 0; float hLo = 9, hHi = -9;
  for (const Way& w : map.ways) {
    if (w.get("pearl") != "road") continue;
    for (int i = 0; i < kPlots; ++i) for (size_t k = 0; k + 1 < w.pts.size(); ++k)
      for (P2 c : rings[size_t(i)]) roadMin = std::min(roadMin, segDist(c, {w.pts[k].x, w.pts[k].z}, {w.pts[k + 1].x, w.pts[k + 1].z}));
  }
  for (int i = 0; i < kPlots; ++i) {
    auto& r = rings[size_t(i)]; float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    for (P2 c : r) { x0 = std::min(x0, c.x); x1 = std::max(x1, c.x); z0 = std::min(z0, c.z); z1 = std::max(z1, c.z); }
    for (float z = z0 - 1; z <= z1 + 1; z += .5f) for (float x = x0 - 1; x <= x1 + 1; x += .5f) {
      if (!inRing({x, z}, r, .5f)) continue;
      if (roads.onPaved(x, z, 1.f)) ++paved;
      if (field.water(x, z)) ++wet;
      if (field.kind(x, z) == Ground::Beach) ++beach;
      float h = field.height(x, z); hLo = std::min(hLo, h); hHi = std::max(hHi, h);
    }
  }
  check(roadMin >= 7.9f, "compound corners >= 7.9 m from any mapped road centreline (min " + std::to_string(roadMin) + ")");
  check(paved == 0, "no compound point (grown 0.5 m) within 1.0 m of carriageway, kerb or pavement (" + std::to_string(paved) + ")");
  { float m = 9; for (auto& r : rings) for (size_t k = 0; k < r.size(); ++k) { P2 a = r[k], b = r[(k + 1) % r.size()]; float l = std::hypot(b.x - a.x, b.z - a.z);
      for (float t = 0; t <= l; t += .25f) { float x = a.x + (b.x - a.x) * t / l, z = a.z + (b.z - a.z) * t / l; float lo = 0, hi = 9; if (roads.onPaved(x, z, 0)) { m = 0; continue; }
        for (int it = 0; it < 14; ++it) { float mid = (lo + hi) / 2; if (roads.onPaved(x, z, mid)) hi = mid; else lo = mid; } m = std::min(m, lo); } }
    std::printf("     perimeter clearance to mapped carriageway, kerb or pavement: %.2f m\n", m); }
  check(wet == 0 && beach == 0, "compounds on dry land, off the sea and beach");
  check(hLo > kBase + .05f && hHi < .02f, "terrain under the lots between footing and paving (" + std::to_string(hLo) + ".." + std::to_string(hHi) + ")");
  { Scene ls; buildLandscape(ls, map); float clr = 1e9f; int inside = 0;
    for (const LandscapeSolid& s : landscapeSolids()) for (int i = 0; i < kPlots; ++i) {
      P2 p{s.p.x, s.p.z}; if (inRing(p, rings[size_t(i)], s.radius)) ++inside; else clr = std::min(clr, ringDist(p, rings[size_t(i)]) - s.radius); }
    check(inside == 0 && clr >= .5f, "verge trunks and lamps clear of every compound (min " + std::to_string(clr) + " m)"); }

  // ---- barriers: closed perimeter per plot, gates on the front edge, heights
  auto segs = barriers(); int gates = 0, walls = 0, houses = 0; float gap = 0;
  for (auto& s : segs) { gates += s.part == Part::Gate; walls += s.part == Part::Wall; houses += s.part == Part::House; }
  for (int i = 0; i < kPlots; ++i) { std::vector<Segment> one; barriers(i, one); for (size_t k = 0; k < rings[size_t(i)].size(); ++k) { P2 e = one[k].b, n = one[(k + 1) % rings[size_t(i)].size()].a; gap = std::max(gap, std::hypot(e.x - n.x, e.z - n.z)); } }
  check(gates == 2 * kPlots && walls == 6 * kPlots && houses >= 4 * kPlots && gap < 1e-4f, "each perimeter closed: 6 wall and 2 gate segments chained (" + std::to_string(segs.size()) + " segments)");
  check(insideCompound(rubbi::kData[4].roof.x, rubbi::kData[4].roof.z) == 4 && insideCompound(2060, 1430) < 0, "insideCompound finds plot 5 and leaves the street open");

  // ---- meshes: same positions as the barriers, LOD bounds, validity, budget
  Scene scene; scene.add({}); size_t before = scene.objects.size(); buildLandmarks(scene, map);
  Scene own; build(own, map);
  check(own.objects.size() > 0 && scene.objects.size() - before >= own.objects.size(), "buildLandmarks places the group (" + std::to_string(own.objects.size()) + " instances)");
  size_t bytes = 0, trisNear = 0; bool valid = true, leafOk = true, colOk = true, noFacade = true, dup = false;
  for (auto& m : own.meshes) {
    bytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4; if (!Geo::validate(m).empty()) { valid = false; std::printf("     %s\n", Geo::validate(m).c_str()); }
    std::set<std::array<float, 9>> faces;
    for (size_t k = 0; k < m.i.size(); k += 3) { std::array<float, 9> f; for (int j = 0; j < 3; ++j) { Vec3 p = m.v[m.i[k + j]].p; f[size_t(j * 3)] = p.x; f[size_t(j * 3 + 1)] = p.y; f[size_t(j * 3 + 2)] = p.z; }
      if (!faces.insert(f).second) dup = true; }
    for (auto& v : m.v) { if (v.mat == Facade) noFacade = false; if (v.mat == Leaves && v.u < 4) leafOk = false;
      if (std::min({v.c.x, v.c.y, v.c.z}) < 0 || std::max({v.c.x, v.c.y, v.c.z}) > 1) colOk = false; }
  }
  check(valid && !dup && leafOk && colOk && noFacade, "meshes valid, no repeated faces, leaves u >= 4, tints in range");
  float onLine = 0, outside = 0, centreErr = 0; int corners = 0;
  for (int i = 0; i < kPlots; ++i) {
    Vec3 lo3[3], hi3[3];
    for (int b = 0; b < 3; ++b) {
      const Instance& in = own.objects[size_t(i * 3 + b)]; const Mesh& m = own.meshes[in.mesh];
      Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
      for (auto& v : m.v) { Vec3 w = xform(in, v.p); lo = {std::min(lo.x, w.x), std::min(lo.y, w.y), std::min(lo.z, w.z)}; hi = {std::max(hi.x, w.x), std::max(hi.y, w.y), std::max(hi.z, w.z)};
        if (!inRing({w.x, w.z}, rings[size_t(i)], .01f)) outside = std::max(outside, ringDist({w.x, w.z}, rings[size_t(i)])); }
      lo3[b] = lo; hi3[b] = hi;
      if (b == 0) for (P2 c : rings[size_t(i)]) { float best = 1e9f; for (auto& v : m.v) { Vec3 w = xform(in, v.p); if (std::fabs(w.y - kBase) < 1e-3f) best = std::min(best, std::hypot(w.x - c.x, w.z - c.z)); } onLine = std::max(onLine, best); ++corners; }
      auto hs = house(i); std::vector<P2> mr(hs[0].begin(), hs[0].end());
      if (b == 0) for (size_t r = 0; r < hs.size(); ++r) for (P2 c : hs[r]) { if (r > 0 && inRing(c, mr, .01f)) continue; float best = 1e9f; for (auto& v : m.v) { Vec3 w = xform(in, v.p); if (std::fabs(w.y - .55f) < 1e-3f) best = std::min(best, std::hypot(w.x - c.x, w.z - c.z)); } onLine = std::max(onLine, best); ++corners; }
    }
    for (int b = 1; b < 3; ++b) if (length((lo3[b] + hi3[b]) * .5f - (lo3[0] + hi3[0]) * .5f) > 1e-3f) std::printf("     plot %d band %d bounds %.3f %.3f %.3f / %.3f %.3f %.3f vs %.3f %.3f %.3f / %.3f %.3f %.3f\n", i, b, lo3[b].x, lo3[b].y, lo3[b].z, hi3[b].x, hi3[b].y, hi3[b].z, lo3[0].x, lo3[0].y, lo3[0].z, hi3[0].x, hi3[0].y, hi3[0].z);
    for (int b = 1; b < 3; ++b) centreErr = std::max(centreErr, length((lo3[b] + hi3[b]) * .5f - (lo3[0] + hi3[0]) * .5f) + length((hi3[b] - lo3[b]) - (hi3[0] - lo3[0])));
  }
  check(onLine < .01f, "wall feet hit every perimeter vertex and house walls every footprint corner within 1 cm (" + std::to_string(corners) + " points, max " + std::to_string(onLine) + ")");
  check(outside < .01f, "no plot mesh vertex outside its compound (max " + std::to_string(outside) + " m)");
  check(centreErr < 1e-3f, "near, mid and far bands share one bounds box");
  bool bands = true; for (int i = 0; i < kPlots; ++i) { auto& a = own.objects[size_t(i * 3)]; auto& b = own.objects[size_t(i * 3 + 1)]; auto& c = own.objects[size_t(i * 3 + 2)];
    bands = bands && a.nearD == 0 && a.farD == b.nearD && b.farD == c.nearD && c.farD == kFar; }
  check(bands, "bands chained 0-140-450-2500 m");
  for (size_t k = 0; k < own.objects.size(); ++k) if (own.objects[k].farD <= kNear) { auto& in = own.objects[k]; trisNear += own.meshes[in.mesh].i.size() / 3; }
  std::printf("     %zu meshes, %zu instances, %.2f MB, near band %zu triangles incl. windows\n", own.meshes.size(), own.objects.size(), bytes / 1e6, trisNear);
  check(bytes < 3000000, "group mesh memory under 3 MB");
  struct View { const char* name; Vec3 eye; };
  const View views[] = {{"north row from the road end", {2040, 1.6f, 1347}}, {"loop tip", {2074, 1.6f, 1414}},
                        {"south row from the curve", {2030, 1.6f, 1429}}, {"approach on Street 151", {1969, 1.6f, 1380}},
                        {"aerial cap", {2090, 565, 1267}}, {"Isola approach", {2131, 1.6f, 1238}}};
  for (auto& v : views) {
    size_t tri = 0, inst = 0; std::set<uint32_t> meshes;
    for (auto& in : own.objects) { const Mesh& m = own.meshes[in.mesh]; Vec3 lo, hi; Geo::bounds(m, lo, hi); Vec3 c = xform(in, (lo + hi) * .5f);
      float d = length(c - v.eye); if (d >= in.nearD && d < in.farD) { tri += m.i.size() / 3; ++inst; meshes.insert(in.mesh); } }
    std::printf("     view %-28s %7zu triangles %4zu instances %3zu batches\n", v.name, tri, inst, meshes.size());
    if (tri > 400000 || meshes.size() > 45) { check(false, std::string("view budget ") + v.name); }
  }
  std::printf("%s\n", fails ? "RUBBI CHECK FAILED" : "rubbi: all checks passed");
  return fails ? 1 : 0;
}
