// Ras Saihan turning circle at Isola Dana (docs/TurningCircle.md): map guard, footprint queries, watertight pad and ring,
// material order, LOD and budget on the real map, and no effect on unrelated maps. Lane: test (tests/check-turncircle.sh).
#include "Geo.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include "TurningCircle.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>
using namespace pearl;
namespace tc = pearl::turning;

static int fails = 0, checks = 0;
static void check(bool ok, const std::string& what) { checks++; if (!ok) { fails++; if (fails < 40) std::printf("FAIL %s\n", what.c_str()); } }

struct Tri { Vec3 a, b, c, n; uint32_t mat; int lod; };  // lod 0 detail surface, 1 markings, 2 decals, 3 far
static tc::Axis A;
static Vec3 W(float a, float l, float y = 0) { return {A.cx + A.tx * a + A.rx * l, y, A.cz + A.tz * a + A.rz * l}; }
static void loc(Vec3 p, float& a, float& l) { tc::local(p.x, p.z, a, l); }

struct Grid {
  std::map<std::pair<int, int>, std::vector<int>> cells; std::vector<Tri> tris;
  static std::pair<int, int> key(float x, float z) { return {int(std::floor(x / 2)), int(std::floor(z / 2))}; }
  void add(const Tri& t) {
    int id = int(tris.size()); tris.push_back(t);
    float x0 = std::min({t.a.x, t.b.x, t.c.x}), x1 = std::max({t.a.x, t.b.x, t.c.x}), z0 = std::min({t.a.z, t.b.z, t.c.z}), z1 = std::max({t.a.z, t.b.z, t.c.z});
    for (int x = key(x0, 0).first; x <= key(x1, 0).first; x++) for (int z = key(0, z0).second; z <= key(0, z1).second; z++) cells[{x, z}].push_back(id);
  }
  // vertical ray hits: (y, triangle id)
  std::vector<std::pair<float, int>> hits(float x, float z) const {
    std::vector<std::pair<float, int>> out; auto it = cells.find(key(x, z)); if (it == cells.end()) return out;
    for (int id : it->second) {
      const Tri& t = tris[id];
      float d = (t.b.x - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (t.b.z - t.a.z); if (std::fabs(d) < 1e-9f) continue;
      float u = ((x - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (z - t.a.z)) / d, v = ((t.b.x - t.a.x) * (z - t.a.z) - (x - t.a.x) * (t.b.z - t.a.z)) / d;
      if (u < 0 || v < 0 || u + v > 1) continue;
      out.push_back({t.a.y + (t.b.y - t.a.y) * u + (t.c.y - t.a.y) * v, id});
    }
    std::sort(out.begin(), out.end(), [](auto& p, auto& q) { return p.first > q.first; });
    return out;
  }
};

static bool inRing(const std::vector<Vec3>& r, float x, float z) {
  bool in = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) in = !in;
  return in;
}
static float edgeDist(const std::vector<Vec3>& r, float x, float z) {
  float best = 1e9f;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    float ex = r[i].x - r[j].x, ez = r[i].z - r[j].z, L2 = ex * ex + ez * ez;
    float t = L2 > 0 ? std::clamp(((x - r[j].x) * ex + (z - r[j].z) * ez) / L2, 0.f, 1.f) : 0;
    best = std::min(best, std::hypot(x - r[j].x - ex * t, z - r[j].z - ez * t));
  }
  return best;
}

int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  A = tc::axis();
  const float aT = tc::aTangent(), aN = tc::aNode();
  const Vec3 C = W(0, 0);

  // ---- guard and survey tolerances
  check(tc::matches(map), "real map matches way 151514601 and node 1643270449");
  check(std::hypot(A.cx - tc::kFitX, A.cz - tc::kFitZ) < 0.05f, "centre within 5 cm of the CGIS ring fit");
  check(aN > 3.9f && aN < 4.1f, "OSM end node about 4 m past the centre on the approach line");
  { float a, l; tc::local(tc::kNodeX, tc::kNodeZ, a, l); check(std::fabs(l) < 0.01f, "end node on the head axis"); }
  std::printf("centre %.3f %.3f  tangent a %.2f (%.2f m before node)\n", A.cx, A.cz, aT, aN - aT);

  // ---- contains(): pad and flares only
  const float th = std::atan2(tc::kHalf + tc::kFillet, aT);
  for (int d = 0; d < 360; d += 2) {
    float t = float(d) * 3.14159265f / 180; if (t > 3.14159265f) t -= 2 * 3.14159265f;
    Vec3 in = W(19.2f * std::cos(t), 19.2f * std::sin(t)), out = W(19.45f * std::cos(t), 19.45f * std::sin(t));
    check(tc::contains(in.x, in.z), "pad inside r 19.2 at " + std::to_string(d));
    if (std::fabs(t) < th - 0.02f) check(!tc::contains(out.x, out.z), "no asphalt past r 19.45 at " + std::to_string(d));
  }
  for (float da : {0.5f, 2.f, 5.f}) {
    float lb = tc::kHalf + tc::kFillet - std::sqrt(tc::kFillet * tc::kFillet - da * da);
    for (float s : {-1.f, 1.f}) {
      Vec3 a = W(aT + da, s * (lb - 0.03f)), b = W(aT + da, s * (lb + 0.03f));
      check(tc::contains(a.x, a.z) && !tc::contains(b.x, b.z), "flare edge at " + std::to_string(da) + " m");
    }
  }
  { Vec3 p = W(aT - 0.3f, 0); check(!tc::contains(p.x, p.z), "plain approach is not part of the head"); }
  // stopping point 3.33 m before the node in the outbound lane (1.55 m right), LC300 body 2.0 x 4.95 m, and a full lock U-turn
  for (float fa : {-2.6f, 2.35f}) for (float fl : {-1.0f, 1.0f}) { Vec3 p = W(aN - 3.33f + fa, 1.55f + fl); check(tc::contains(p.x, p.z), "stopped car corner on the pad"); }
  for (int k = 0; k <= 36; k++) {
    float ang = float(k) / 36 * 3.14159265f; Vec3 cc = W(aN - 3.33f, 1.55f - 5.9f);
    for (float rr : {4.9f, 6.9f}) { float a, l; Vec3 p{cc.x + 0, 0, cc.z}; loc(p, a, l); a += rr * std::sin(ang); l += rr * std::cos(ang);
      Vec3 q = W(a, l); check(tc::contains(q.x, q.z), "U-turn swept path on the pad"); }
  }

  // ---- RoadFootprint on the real map
  RoadFootprint fp(map);
  int miss = 0, extra = 0, paveMiss = 0, paveExtra = 0;
  for (float a = aT - 8; a <= 33; a += 0.37f) for (float l = -33; l <= 33; l += 0.37f) {
    Vec3 p = W(a, l); bool on = fp.onCarriageway(p.x, p.z, 0), c = tc::contains(p.x, p.z);
    bool chainSeg = std::fabs(l) < tc::kHalf - 0.01f && a <= aN + 0.01f;
    // tolerance 2 cm at the kerb face: the cover polygon is a 0.5 m chord ring (sagitta under 2 mm)
    if (c && !on && tc::within(p.x, p.z, -0.02f)) miss++;
    if (on && !tc::within(p.x, p.z, 0.02f) && !chainSeg && !(std::fabs(l) < tc::kHalf + 0.01f && a <= aN + 0.02f)) { extra++; std::printf("extra at a %.2f l %.2f\n", a, l); }
    float r = std::hypot(a, l);
    if (a > 0 && r > 19.6f && r < 19.3f + tc::kPath - 0.05f && !fp.onPaved(p.x, p.z)) paveMiss++;
    if (a > 0 && r > 19.3f + tc::kPath + 0.05f && std::fabs(l) > 7 && fp.onPaved(p.x, p.z)) paveExtra++;
  }
  check(miss == 0, "onCarriageway covers the whole pad and flares (" + std::to_string(miss) + " misses)");
  check(extra == 0, "onCarriageway adds nothing past the pad (" + std::to_string(extra) + ")");
  check(paveMiss == 0, "onPaved covers the footway ring (" + std::to_string(paveMiss) + ")");
  check(paveExtra == 0, "onPaved stops at the outer pale band (" + std::to_string(paveExtra) + ")");
  { Vec3 p = W(25.5f, 0); check(!fp.onPaved(p.x, p.z) && fp.onPaved(p.x, p.z, 3.f), "onPaved margin widens the head"); }

  // ---- unrelated maps: shifted copy of the end, and a map without it
  {
    MapData m2; m2.ways.push_back(Way{1, false, {{0, 0, 0}, {0, 0, -200}}, {{"pearl", "road"}, {"highway", "residential"}}});
    check(!tc::matches(m2), "unrelated map does not match");
    MapData m3 = map; for (Way& w : m3.ways) if (w.id == tc::kWay) for (Vec3& p : w.pts) { p.x += 5; }
    check(!tc::matches(m3), "shifted Ras Saihan does not match");
    RoadFootprint f3(m3); Vec3 p = W(12, 0);
    check(!f3.onCarriageway(p.x, p.z, 0) && !f3.onPaved(p.x, p.z), "shifted map gets no head footprint");
    Scene s3; auto st3 = buildRoadsStats(s3, m3); bool note = false;
    for (auto& n : st3.notes) note |= n.rfind("turning circle 151514601: pad", 0) == 0;
    check(!note, "shifted map builds no head");
  }

  // ---- geometry on the real map
  Scene sc; RoadsStats st = buildRoadsStats(sc, map);
  bool built = false; for (auto& n : st.notes) if (n.find("turning circle") != std::string::npos) { std::printf("%s\n", n.c_str()); built |= n.rfind("turning circle 151514601: pad", 0) == 0; }
  check(built, "head built on the real map");
  Grid g; size_t headTris = 0; int bad = 0;
  for (const Instance& in : sc.objects) {
    const Mesh& m = sc.meshes[in.mesh]; bool near = false;
    int lod = in.nearD > 0 ? 3 : in.farD < 300 ? 2 : in.farD < 700 ? 1 : 0;
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      Vec3 a = m.v[m.i[k]].p + in.p, b = m.v[m.i[k + 1]].p + in.p, c = m.v[m.i[k + 2]].p + in.p, ctr = (a + b + c) / 3;
      if (std::hypot(ctr.x - C.x, ctr.z - C.z) > 40) continue;
      near = true; float aa, ll; loc(ctr, aa, ll); if (aa > aT - 0.01f) headTris++;
      g.add({a, b, c, m.v[m.i[k]].n, m.v[m.i[k]].mat, lod});
    }
    if (near) { std::string e = Geo::validate(m); if (!e.empty()) { bad++; std::printf("validate: %s\n", e.c_str()); } }
  }
  check(bad == 0, "meshes at the head pass Geo::validate");
  std::printf("head triangles %zu, roads %.2f MB (far %.2f MB)\n", headTris, st.bytes / 1048576.0, st.bytesFar / 1048576.0);
  check(headTris < 12000, "head stays small");
  check(st.bytes < size_t(98) * 1048576, "road layer under its 98 MB budget");

  // top surface of one LOD (0 detail, 3 far); decals and markings excluded
  auto top = [&](float x, float z, int lod, float& y, uint32_t& mat) {
    for (auto& [hy, id] : g.hits(x, z)) { const Tri& t = g.tris[id]; if (t.lod != lod || t.n.y < 0.5f) continue; y = hy; mat = t.mat; return true; }
    return false; };
  int padHole = 0, padCover = 0, seamHole = 0, ringBad = 0, doubled = 0, farHole = 0, n = 0;
  for (float a = aT - 4; a <= 30; a += 0.293f) for (float l = -30; l <= 30; l += 0.311f) {
    Vec3 p = W(a, l); float y; uint32_t mat; float r = std::hypot(a, l);
    if (tc::within(p.x, p.z, -0.05f)) {
      n++;
      if (!top(p.x, p.z, 0, y, mat) || std::fabs(y) > 0.012f) padHole++;
      else if (mat != Asphalt) padCover++;
      if (!top(p.x, p.z, 3, y, mat) || std::fabs(y) > 0.15f || mat != Asphalt) farHole++;
    }
    if (a < aT + 0.6f && std::fabs(l) < tc::kHalf - 0.05f && (!top(p.x, p.z, 0, y, mat) || mat != Asphalt || std::fabs(y) > 0.012f)) seamHole++;
    if (a > 0 && r > 19.3f + 0.3f && r < 19.3f + tc::kPath - 0.05f && (!top(p.x, p.z, 0, y, mat) || y < 0.12f || y > 0.25f || (mat != Stone && mat != Concrete && mat != Pavers))) ringBad++;
    // doubled-up surfaces: two upward detail faces within 2 cm of each other
    auto h = g.hits(p.x, p.z); std::vector<float> ys; for (auto& [hy, id] : h) if (g.tris[id].lod == 0 && g.tris[id].n.y > 0.5f) ys.push_back(hy);
    for (size_t k = 1; k < ys.size(); k++) if (ys[k - 1] - ys[k] < 0.02f) { doubled++; break; }
  }
  check(n > 5000 && padHole == 0, "pad has no holes (" + std::to_string(padHole) + " of " + std::to_string(n) + ")");
  check(padCover == 0, "nothing but asphalt on the pad: no footway or kerb ends in it (" + std::to_string(padCover) + ")");
  check(seamHole == 0, "seam with the approach carriageway is closed (" + std::to_string(seamHole) + ")");
  check(ringBad == 0, "kerb and footway ring on the far side (" + std::to_string(ringBad) + ")");
  check(doubled == 0, "no doubled-up surfaces (" + std::to_string(doubled) + ")");
  check(farHole == 0, "far LOD covers the pad at deck height (" + std::to_string(farHole) + ")");

  // material order outward on the round part, and planted verge inside the land edge
  std::vector<std::vector<Vec3>> land;
  for (const Way& w : map.ways) if (w.closed && w.get("pearl") == "land" && inRing(w.pts, C.x, C.z)) land.push_back(w.pts);
  check(!land.empty(), "land polygon round the head");
  int orderBad = 0; float minEdge = 1e9f;
  for (int d = -140; d <= 140; d += 5) {
    float t = float(d) * 3.14159265f / 180; std::vector<uint32_t> seq;
    for (float r = 18.f; r < 32.f; r += 0.04f) {
      Vec3 p = W(r * std::cos(t), r * std::sin(t)); float y; uint32_t mat;
      if (top(p.x, p.z, 0, y, mat) && (seq.empty() || seq.back() != mat)) seq.push_back(mat);
    }
    std::vector<uint32_t> want{Asphalt, Stone, Concrete, Pavers, Concrete, Grass};
    if (seq.size() < 5 || !std::equal(seq.begin(), seq.begin() + std::min(seq.size(), want.size()), want.begin())) {
      orderBad++; std::printf("order at %d:", d); for (auto m : seq) std::printf(" %u", m); std::printf("\n"); }
  }
  check(orderBad == 0, "asphalt, kerb, pale band, pavers, pale band, verge outward (" + std::to_string(orderBad) + ")");
  for (const Tri& t : g.tris) if (t.lod == 0 && t.mat == Grass && t.n.y > 0.5f) for (Vec3 v : {t.a, t.b, t.c}) {
    float a, l; loc(v, a, l); if (a < aT) continue;
    bool in = false; float e = 1e9f; for (auto& r : land) { in |= inRing(r, v.x, v.z); e = std::min(e, edgeDist(r, v.x, v.z)); }
    check(in, "verge on land"); minEdge = std::min(minEdge, e);
  }
  std::printf("verge clearance to the mapped land edge (armour top): %.2f m\n", minEdge);
  check(minEdge >= 0.25f, "verge stays inside the rock armour");
  // normals: horizontal surfaces face up, kerb fronts face the pad
  int up = 0, kerb = 0;
  for (const Tri& t : g.tris) {
    float a, l; Vec3 ctr = (t.a + t.b + t.c) / 3; loc(ctr, a, l); if (a < aT + 0.05f || t.lod != 0) continue;
    Vec3 fn = cross(t.b - t.a, t.c - t.a); if (dot(fn, t.n) < 0) up++;
    if (t.mat == Stone && std::fabs(t.n.y) < 0.3f && std::hypot(a, l) > 18 && a > 0 && dot(t.n, unit(Vec3{ctr.x - C.x, 0, ctr.z - C.z})) > -0.5f) kerb++;
  }
  check(up == 0, "winding agrees with normals (" + std::to_string(up) + ")");
  check(kerb == 0, "kerb fronts face the pad (" + std::to_string(kerb) + ")");
  // watertight kerb line: every open asphalt edge of the pad sits on the kerb foot or the seam
  {
    auto q = [](Vec3 p) { return std::make_tuple(std::lround(p.x * 500), std::lround(p.y * 500), std::lround(p.z * 500)); };
    std::map<std::pair<std::tuple<long, long, long>, std::tuple<long, long, long>>, int> edges; std::set<std::tuple<long, long, long>> foot;
    for (const Tri& t : g.tris) {
      if (t.lod != 0) continue;
      float a, l; loc((t.a + t.b + t.c) / 3, a, l); if (a < aT) continue;
      if (t.mat == Stone && std::fabs(t.n.y) < 0.3f) for (Vec3 v : {t.a, t.b, t.c}) if (std::fabs(v.y) < 0.002f) foot.insert(q(v));
      if (t.mat != Asphalt) continue;
      Vec3 vs[3] = {t.a, t.b, t.c};
      for (int k = 0; k < 3; k++) { auto e0 = q(vs[k]), e1 = q(vs[(k + 1) % 3]); if (e1 < e0) std::swap(e0, e1); edges[{e0, e1}]++; }
    }
    int open = 0, loose = 0;
    for (auto& [e, c] : edges) if (c == 1) {
      open++;
      Vec3 m{(std::get<0>(e.first) + std::get<0>(e.second)) / 1000.f, 0, (std::get<2>(e.first) + std::get<2>(e.second)) / 1000.f};
      float a, l; loc(m, a, l);
      bool seam = std::fabs(a - aT) < 0.02f;
      if (!seam && !(foot.count(e.first) && foot.count(e.second))) loose++;
    }
    std::printf("pad open edges %d, off the kerb foot %d\n", open, loose);
    check(open > 50 && loose == 0, "pad edge meets the kerb foot vertex for vertex");
  }
  // seam of the kerb, footway and verge with the approach edge row: every seam vertex on the head side has a twin on the
  // approach side (same position to 2 mm), so no crack or step where the ring takes over
  {
    auto q = [](Vec3 p) { return std::make_tuple(std::lround(p.x * 500), std::lround(p.y * 500), std::lround(p.z * 500)); };
    std::set<std::tuple<long, long, long>> before, after;
    for (const Tri& t : g.tris) {
      if (t.lod != 0) continue;
      float ca, cl; loc((t.a + t.b + t.c) / 3, ca, cl); if (std::fabs(ca - aT) > 2) continue;
      for (Vec3 v : {t.a, t.b, t.c}) { float a, l; loc(v, a, l); if (std::fabs(a - aT) < 0.003f && std::fabs(l) > tc::kHalf - 0.01f) (ca < aT ? before : after).insert(q(v)); }
    }
    int lone = 0;
    for (auto& k : after) if (!before.count(k)) {
      Vec3 v{std::get<0>(k) / 500.f, std::get<1>(k) / 500.f, std::get<2>(k) / 500.f}; float a, l; loc(v, a, l);
      if (v.y < -0.04f && v.y > -0.21f) continue;  // verge starts at zero width: nothing on the approach to meet
      lone++; std::printf("  unmatched head seam vertex l %.3f y %.3f\n", l, v.y);
    }
    for (auto& k : before) { Vec3 v{std::get<0>(k) / 500.f, std::get<1>(k) / 500.f, std::get<2>(k) / 500.f}; float a, l; loc(v, a, l); if (!after.count(k)) std::printf("  approach-only seam vertex l %.3f y %.3f\n", l, v.y); }
    std::printf("seam ring vertices: head %zu, approach %zu, unmatched %d\n", after.size(), before.size(), lone);
    check(after.size() >= 10 && lone == 0, "kerb and footway continue the approach edge row exactly");
  }
  std::printf("%s: %d checks, %d failures\n", fails ? "FAIL" : "ok", checks, fails);
  return fails ? 1 : 0;
}
