// Corso Venezia canal bridge rail and paint (docs/VeneziaRail.md). Portable C++20, real map plus a control build
// with the two way ids renamed (original behaviour everywhere).
#include "Roads.hpp"
#include "Geo.hpp"
#include "VeneziaRail.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace pearl;
namespace vr = pearl::veneziarail;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL: " __VA_ARGS__); std::printf("\n"); fails++; } } while (0)

struct Tri { Vec3 a, b, c; };
static bool covers(const std::vector<Tri>& ts, float x, float z) {
  for (const Tri& t : ts) {
    float d = (t.b.z - t.c.z) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.z - t.c.z); if (std::fabs(d) < 1e-9f) continue;
    float l1 = ((t.b.z - t.c.z) * (x - t.c.x) + (t.c.x - t.b.x) * (z - t.c.z)) / d;
    float l2 = ((t.c.z - t.a.z) * (x - t.c.x) + (t.a.x - t.c.x) * (z - t.c.z)) / d;
    if (l1 >= -1e-4f && l2 >= -1e-4f && 1 - l1 - l2 >= -1e-4f) return true;
  }
  return false;
}
static Vec3 xf(const Instance& in, Vec3 v) {
  return geo_detail::Rot(in.yaw, in.pitch, in.roll)(Vec3{v.x * in.scale.x, v.y * in.scale.y, v.z * in.scale.z}) + in.p;
}
// Centre line of the two ways at z (x drifts 1.6 m over the bridge), and the unit right of southbound travel (west).
static Vec3 wayAt(float z) {
  const Vec3 n{-636.98f, 0, -700.66f}, m{-638.59f, 0, -656.51f}, s{-637.15f, 0, -590.89f};
  Vec3 a = z < m.z ? n : m, b = z < m.z ? m : s; float t = (z - a.z) / (b.z - a.z);
  return a + (b - a) * t;
}
static Vec3 eastOf(float z) { Vec3 a = wayAt(z - 1), b = wayAt(z + 1); Vec3 t = unit(b - a); return Vec3{-t.z, 0, t.x} * -1.f; }

struct Build {
  Scene scene; RoadsStats st; double ms = 0;
  std::vector<Tri> paint;      // RoadMark triangles around the site, world
  std::vector<Instance> piers, bays;
  int ironCorso = 0;
};
static Build build(const MapData& map) {
  Build b; auto t0 = std::chrono::steady_clock::now();
  b.st = buildRoadsStats(b.scene, map);
  b.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  const Vec3 site{-637.8f, 0, -650.f};
  for (const Instance& in : b.scene.objects) {
    const Mesh& m = b.scene.meshes[in.mesh];
    bool pier = !m.v.empty() && m.v.size() < 400 && m.v[0].mat == Stucco && in.yaw != 0 && std::fabs(m.v[0].c.x - vr::ivory().x) < 1e-4f;
    bool bay = in.scale.z != 1 || (in.yaw != 0 && !m.v.empty() && m.v.size() < 4000 && m.v[0].mat == Stucco && std::fabs(m.v[0].c.x - vr::coping().x) < 1e-4f && std::fabs(m.v[0].c.z - vr::coping().z) < 1e-4f);
    if (pier) { b.piers.push_back(in); continue; }
    if (bay) { b.bays.push_back(in); continue; }
    if (in.yaw != 0 || in.pitch != 0) continue;
    if (std::hypot(in.p.x - site.x, in.p.z - site.z) < 260) {
      for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
        const Vertex &A = m.v[m.i[k]], &B = m.v[m.i[k + 1]], &C = m.v[m.i[k + 2]];
        if (A.mat != RoadMark) continue;
        Tri t{A.p + in.p, B.p + in.p, C.p + in.p};
        if (std::fabs(t.a.x - site.x) < 12 && t.a.z > -715 && t.a.z < -585) b.paint.push_back(t);
      }
    }
    if (std::hypot(in.p.x + 471.9f, in.p.z + 1020.1f) < 200)
      for (const Vertex& v : m.v) { Vec3 w = v.p + in.p; if (v.mat == Metal && std::hypot(w.x + 471.9f, w.z + 1020.1f) < 15 && std::fabs(v.c.x - 0.045f) < 1e-3f) b.ironCorso++; }
  }
  return b;
}
// Covered at z or 1 cm either side: a sample landing exactly on a strip seam (z -650.50, deck joint) is not a gap.
static bool hit(const Build& b, float z, float off) {
  for (float dz : {0.f, -0.01f, 0.01f}) { Vec3 p = wayAt(z + dz) + eastOf(z + dz) * off; if (covers(b.paint, p.x, p.z)) return true; }
  return false;
}

int main(int argc, char** argv) {
  const char* path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData map = loadMap(path), control = map;
  int found = 0;
  for (Way& w : control.ways) if (vr::paintWay(w.id)) { w.id += 900000000000LL; found++; }
  CHECK(found == 2, "both Corso Venezia ways in the map (%d)", found);

  // ---- meshes ----
  Mesh pm = vr::pierMesh(), bm = vr::bayMesh();
  size_t meshBytes = (pm.v.size() + bm.v.size()) * sizeof(Vertex) + (pm.i.size() + bm.i.size()) * 4;
  float pierTop = -1, railTop = -1, copeTop = -1; int badN = 0;
  for (const Vertex& v : pm.v) { pierTop = std::max(pierTop, v.p.y); badN += std::fabs(length(v.n) - 1) > 1e-3f; }
  for (const Vertex& v : bm.v) { badN += std::fabs(length(v.n) - 1) > 1e-3f;
    if (v.mat == Metal) railTop = std::max(railTop, v.p.y); else copeTop = std::max(copeTop, v.p.y); }
  CHECK(std::fabs(pierTop - vr::kPierH) < 1e-3f && std::fabs(railTop - vr::kRailHi) < 1e-3f && std::fabs(copeTop - vr::kPlinthH - vr::kCopeH) < 1e-3f,
        "pier %.3f rail %.3f coping %.3f", pierTop, railTop, copeTop);
  CHECK(badN == 0, "%d non-unit normals in the kit", badN);
  // daylight: dark iron, ivory piers, cream coping, no emissive material in the kit
  int lamp = 0; for (const Mesh* m : {&pm, &bm}) for (const Vertex& v : m->v) lamp += v.mat == Lamp || v.mat == Glass;
  CHECK(lamp == 0 && vr::iron().x < 0.06f && vr::ivory().y > 0.88f && vr::coping().x > 0.88f, "kit materials");

  Build cur = build(map), ctl = build(control);
  std::printf("roads %.3f MB (control %.3f MB), %.0f ms / %.0f ms; kit meshes %zu bytes; %zu piers, %zu bays\n",
              cur.st.bytes / 1048576.0, ctl.st.bytes / 1048576.0, cur.ms, ctl.ms, meshBytes, cur.piers.size(), cur.bays.size());
  long net = long(cur.st.bytes) - long(ctl.st.bytes);
  std::printf("net geometry %+ld bytes (%.3f MB), cap 0.30 MB; road total cap 98 MiB\n", net, net / 1048576.0);
  CHECK(net < long(0.30 * 1048576), "net addition %ld bytes over 0.30 MB", net);
  CHECK(cur.st.bytes < 98u * 1048576u, "geometry %.2f MB over 98 MB", cur.st.bytes / 1048576.0);
  size_t sum = 0; for (const Mesh& m : cur.scene.meshes) sum += m.v.size() * sizeof(Vertex) + m.i.size() * 4;
  CHECK(sum == cur.st.bytes, "byte accounting %zu vs %zu", sum, cur.st.bytes);

  // ---- fallback: no kit and identical Corso Venezia lattice without the ways ----
  CHECK(ctl.piers.empty() && ctl.bays.empty(), "control build still has the rail (%zu piers)", ctl.piers.size());
  CHECK(cur.ironCorso == ctl.ironCorso && cur.ironCorso > 200, "kCorsoBridge lattice changed %d vs %d", cur.ironCorso, ctl.ironCorso);
  CHECK(cur.scene.barriers.size() > ctl.scene.barriers.size(), "barrier faces");

  // ---- rail registration on the span ----
  int west = 0, east = 0, outside = 0; float worstGap = 0, worstPitch = 0, minStep = 1e9f, maxStep = 0, worstY = 0;
  std::vector<Instance> ps = cur.piers;
  for (const Instance& p : ps) {
    bool span = p.p.z > -701.f && p.p.z < -649.5f;  // deck rows end at z -650.4 (area 772099162 to -652.1)
    Vec3 w = wayAt(p.p.z); float lat = dot(p.p - w, eastOf(p.p.z));
    if (!span || std::fabs(lat) < 3.1f || std::fabs(lat) > 8.f) { outside++; std::printf("pier off span %.2f %.2f %.2f lat %.2f\n", p.p.x, p.p.y, p.p.z, lat); }
    (lat > 0 ? east : west)++;
  }
  for (int sd = -1; sd <= 1; sd += 2) {
    std::vector<Instance> side; for (const Instance& p : ps) if ((dot(p.p - wayAt(p.p.z), eastOf(p.p.z)) > 0) == (sd > 0)) side.push_back(p);
    std::sort(side.begin(), side.end(), [](const Instance& a, const Instance& b) { return a.p.z < b.p.z; });
    for (size_t k = 1; k < side.size(); k++) { float d = std::hypot(side[k].p.x - side[k - 1].p.x, side[k].p.z - side[k - 1].p.z); minStep = std::min(minStep, d); maxStep = std::max(maxStep, d); }
  }
  // each bay ends at a pier face, on the pier's footing height (pitch sign and scale)
  for (const Instance& b : cur.bays) {
    for (int e = -1; e <= 1; e += 2) {
      Vec3 end = xf(b, {0, 0, e * vr::kBay * 0.5f});
      float best = 1e9f, dy = 0;
      for (const Instance& p : ps) { float d = std::hypot(end.x - p.p.x, end.z - p.p.z); if (d < best) { best = d; dy = end.y - p.p.y; } }
      worstGap = std::max(worstGap, std::fabs(best - vr::kPierW * 0.5f)); worstY = std::max(worstY, std::fabs(dy));
    }
    worstPitch = std::max(worstPitch, std::fabs(b.pitch));
  }
  std::printf("rail: %d west and %d east piers, pitch %.2f..%.2f m, bay end gap %.3f m, end height %.3f m, slope %.3f rad\n",
              west, east, minStep, maxStep, worstGap, worstY, worstPitch);
  CHECK(west >= 13 && east >= 13 && outside == 0, "piers west %d east %d, %d off the span", west, east, outside);
  CHECK(minStep > 2.7f && maxStep < 3.3f, "pier pitch %.2f..%.2f", minStep, maxStep);
  CHECK(worstGap < 0.02f && worstY < 0.02f, "bays off the piers by %.3f m, %.3f m in height", worstGap, worstY);
  CHECK(cur.bays.size() + 2 == cur.piers.size(), "bays %zu piers %zu", cur.bays.size(), cur.piers.size());

  // old 0.92 m cream wall gone on the span, kept as a plinth; physics face keeps 0.92 m
  {
    float wallTop = 0; int high = 0;
    for (const Instance& in : cur.scene.objects) {
      if (in.yaw != 0 || in.nearD > 0 || std::hypot(in.p.x + 637.8f, in.p.z + 678.f) > 200) continue;  // detail band
      for (const Vertex& v : cur.scene.meshes[in.mesh].v) {
        Vec3 w = v.p + in.p; if (v.mat != Stucco || w.z < -699.f || w.z > -658.f || std::fabs(w.x + 637.8f) > 9) continue;
        float best = 1e9f, base = 0; for (const Instance& p : ps) { float d = std::hypot(w.x - p.p.x, w.z - p.p.z); if (d < best) { best = d; base = p.p.y; } }
        if (best > 2.f) continue;
        wallTop = std::max(wallTop, w.y - base); if (w.y - base > vr::kPlinthH + 0.03f && high++ < 12) std::printf("high stucco %.2f %.2f %.2f (+%.2f)\n", w.x, w.y, w.z, w.y - base);
      }
    }
    std::printf("plinth top %.3f m above the footway, %d higher stucco vertices\n", wallTop, high);
    CHECK(high == 0 && wallTop > vr::kPlinthH - 0.05f, "plinth %.3f, %d vertices above it", wallTop, high);
    // every control parapet face on the span keeps its top edge (physics unchanged)
    int walls = 0, kept = 0;
    for (const RoadBarrier& c : ctl.scene.barriers) {
      if (c.a.z < -699.f || c.a.z > -653.f || std::fabs(c.a.x + 637.8f) > 9 || c.a.y - c.lowA < 0.8f) continue;
      walls++;
      for (const RoadBarrier& r : cur.scene.barriers)
        if (std::hypot(r.a.x - c.a.x, r.a.z - c.a.z) < 0.05f && std::fabs(r.a.y - c.a.y) < 0.01f) { kept++; break; }
    }
    std::printf("barrier: %d of %d span parapet faces keep their 0.92 m top\n", kept, walls);
    CHECK(walls > 10 && kept == walls, "barrier tops kept %d of %d", kept, walls);
  }

  // ---- paint ----
  // The 024/983 joint pad (z -700.7..-694.9) carries no line paint in either build.
  const float kPadSouthZ = -694.5f;
  int dblOk = 0, dblN = 0, gapClear = 0, westOk = 0, eastOk = 0, eastN = 0, eastBreak = 0, breakN = 0;
  for (float z = kPadSouthZ; z < vr::kPaintSouthZ - 1.f; z += 0.5f) {
    dblN++; dblOk += hit(cur, z, -vr::kCentreOff) && hit(cur, z, vr::kCentreOff);
    if (!(hit(cur, z, -vr::kCentreOff) && hit(cur, z, vr::kCentreOff) && hit(cur, z, -(3.1f - vr::kEdgeInset)))) std::printf("paint miss z %.2f: %d %d west %d\n", z, hit(cur, z, -vr::kCentreOff), hit(cur, z, vr::kCentreOff), hit(cur, z, -(3.1f - vr::kEdgeInset)));
    gapClear += !hit(cur, z, 0.f);
    westOk += hit(cur, z, -(3.1f - vr::kEdgeInset));
    bool gap = false; for (auto g : vr::kEastGaps) gap |= z > g.z0 - 0.3f && z < g.z1 + 0.3f;
    bool inGap = false; for (auto g : vr::kEastGaps) inGap |= z > g.z0 + 0.3f && z < g.z1 - 0.3f;
    if (!gap) { eastN++; eastOk += hit(cur, z, 3.1f - vr::kEdgeInset); }
    if (inGap) { breakN++; eastBreak += !hit(cur, z, 3.1f - vr::kEdgeInset); }
  }
  std::printf("paint: double centre %d/%d, centre gap clear %d, west edge %d, east edge %d/%d, east breaks %d/%d\n",
              dblOk, dblN, gapClear, westOk, eastOk, eastN, eastBreak, breakN);
  CHECK(dblOk >= dblN - 2 && gapClear >= dblN - 2, "double centre line %d/%d gap %d", dblOk, dblN, gapClear);
  CHECK(westOk >= dblN - 2 && eastOk >= eastN - 2 && eastBreak == breakN && breakN > 6, "edges west %d east %d/%d breaks %d/%d", westOk, eastOk, eastN, eastBreak, breakN);
  // The bridge pair opens into the Teatro turning wedge. Check both flanks
  // at quarter-metre stations, including the tie-in. Probing +/-0.09 inside
  // the wedge instead would count diagonal hatching as a second centre line.
  // The 100 mm stripes stop 60 mm either side of the centre. At 0.45:4
  // that puts their square ends 0.533 m before the theoretical point.
  constexpr float stripeEndZ = -623.f - .060f * 4.f / .45f;
  for (float z = vr::kPaintSouthZ; z < stripeEndZ; z += 0.25f) {
    const float d = z < -633.1f ? 0.09f + (z - vr::kPaintSouthZ) * (0.36f / 3.5f)
                                : (z <= -627.f ? 0.45f : (-623.f - z) * (0.45f / 4.f));
    CHECK(hit(cur, z, -d) && hit(cur, z, d), "gap on bridge to Teatro wedge at z %.2f", z);
  }
  // Single centre dashes resume south of the wedge. The control stays generic.
  int dashOn = 0, dashN = 0, dblBeyond = 0, ctlDbl = 0;
  for (float z = -623.f; z < -600.f; z += 0.25f) { dashN++; dashOn += hit(cur, z, 0.f); dblBeyond += hit(cur, z, -0.09f) && hit(cur, z, 0.09f) && !hit(cur, z, 0.f); }
  for (float z = kPadSouthZ; z < vr::kPaintSouthZ - 1.f; z += 0.5f) ctlDbl += hit(ctl, z, -vr::kCentreOff) && hit(ctl, z, vr::kCentreOff) && !hit(ctl, z, 0.f);
  std::printf("beyond: dashed centre on %d/%d samples, double %d; control double on stretch %d\n", dashOn, dashN, dblBeyond, ctlDbl);
  CHECK(dashOn > 10 && dashOn < dashN - 10 && dblBeyond == 0 && ctlDbl == 0, "transition beyond the link");
  // paint everywhere north of the span is the control's
  size_t pn = 0, pc = 0; for (const Tri& t : cur.paint) pn += t.a.z < -702.f; for (const Tri& t : ctl.paint) pc += t.a.z < -702.f;
  CHECK(pn == pc, "paint north of the span changed %zu vs %zu", pn, pc);
  std::printf(fails ? "veneziarail: %d failures\n" : "veneziarail: ok\n", fails);
  return fails ? 1 : 0;
}
