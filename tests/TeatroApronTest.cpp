// Corso Venezia garage apron at Teatro Palazzo 4 (docs/TeatroApron.md): built surfaces, returns, paint, clearance,
// footprint, budgets and the fallback on absent, shifted or incomplete sites. Portable C++26, Linux lane test.
#include "Roads.hpp"
#include "Geo.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <iterator>
#include <string_view>
#include <unordered_map>
#include <vector>
using namespace pearl;

namespace {
int errors = 0;
void require(bool ok, const char* why) { if (!ok) { ++errors; std::printf("FAIL %s\n", why); } }

constexpr int64_t kRoad = 256498987, kBuilding = 912649427, kWalk = 1035349233;
// Site box (apron, returns, wedge, arrow and edge tails).
bool site(Vec3 p) { return p.x > -652 && p.x < -630 && p.z > -645 && p.z < -610; }
// Road centre line of 256498987 and the lead's wall.
float centreX(float z) { return -637.15f + (z + 590.89f) * (-1.44f / -65.62f); }
float wallX(float z) { return -644.55f + (z + 634.45f) * (1.43f / 41.71f); }
const Vec3 tS = [] { float dx = 1.44f, dz = 65.62f, l = std::hypot(dx, dz); return Vec3{dx / l, 0, dz / l}; }();  // south
const Vec3 nW{-tS.z, 0, tS.x};  // west unit normal (right of southbound travel)
// Point on the west edge (d = 0) at the station whose centre-line point has z, then d metres west.
Vec3 edgeAt(float z, float d) { Vec3 c{centreX(z), 0, z}; return c + nW * (3.1f + d); }
float wallD(float z);
float sideEdgeZ(float zWall) { float z = zWall; for (int i = 0; i < 6; i++) { Vec3 E = edgeAt(z, 0); float D = wallD(z); z += zWall - (E.z + nW.z * D) ; } return z; }
float wallD(float z) {  // edge-to-wall distance along nW at edge station z
  Vec3 E = edgeAt(z, 0); float den = nW.x - nW.z * (1.43f / 41.71f);
  return (-644.55f + (E.z + 634.45f) * (1.43f / 41.71f) - E.x) / den;
}

struct Tri { Vec3 a, b, c, n; uint32_t mat; Color col; };
struct Built {
  RoadsStats stats; size_t barriers = 0;
  uint64_t outside = 0; size_t outsideTris = 0;
  std::vector<std::pair<uint64_t, Vec3>> outList;
  std::unordered_map<uint64_t, std::array<Vec3, 3>> outTri;
  std::vector<Tri> near, marks;  // near band: detail surfaces; marks: RoadMark/Metal decals
  std::unordered_map<int, std::vector<int>> grid;
  static int key(float x, float z) { return int(std::floor(x)) * 4096 + int(std::floor(z)); }
  explicit Built(const MapData& map) {
    Scene scene; stats = buildRoadsStats(scene, map); barriers = scene.barriers.size();
    for (const auto& obj : scene.objects) {
      const Mesh& mesh = scene.meshes[obj.mesh];
      geo_detail::Rot rot(obj.yaw, obj.pitch, obj.roll);
      for (size_t i = 0; i + 2 < mesh.i.size(); i += 3) {
        Vertex v[3];
        for (int j = 0; j < 3; j++) { v[j] = mesh.v[mesh.i[i + j]]; Vec3 p = v[j].p; v[j].p = obj.p + rot({p.x * obj.scale.x, p.y * obj.scale.y, p.z * obj.scale.z}); }
        if (!(site(v[0].p) || site(v[1].p) || site(v[2].p))) {
          // chunk rebasing can move the last float bit when a chunk gains geometry: compare at 1 mm
          uint64_t hsh = 0;
          for (const Vertex& q : v) for (float f : {q.p.x, q.p.y, q.p.z, q.n.x, q.n.y, q.n.z, q.u, q.v, q.c.x, q.c.y, q.c.z})
            hsh = hsh * 1099511628211ull ^ uint64_t(int64_t(std::llround(double(f) * 1000.0)));
          outside += hsh * 0x9E3779B97F4A7C15ull + v[0].mat; outsideTris++;
          outList.push_back({hsh * 0x9E3779B97F4A7C15ull + v[0].mat, (v[0].p + v[1].p + v[2].p) / 3.f});
          outTri[outList.back().first] = {v[0].p, v[1].p, v[2].p};
          continue;
        }
        if (obj.nearD > 1.f) continue;  // far band
        Tri t{v[0].p, v[1].p, v[2].p, v[0].n, v[0].mat, v[0].c};
        if (t.mat == RoadMark || (t.mat == Metal && std::abs(t.n.y) > 0.9f && obj.farD < 400)) { marks.push_back(t); continue; }
        int id = int(near.size()); near.push_back(t);
        float x0 = std::min({t.a.x, t.b.x, t.c.x}), x1 = std::max({t.a.x, t.b.x, t.c.x}), z0 = std::min({t.a.z, t.b.z, t.c.z}), z1 = std::max({t.a.z, t.b.z, t.c.z});
        for (int x = int(std::floor(x0)); x <= int(std::floor(x1)); x++) for (int z = int(std::floor(z0)); z <= int(std::floor(z1)); z++) grid[x * 4096 + z].push_back(id);
      }
    }
  }
  static bool inside(const Tri& t, float x, float z, float& y) {
    float d = (t.b.z - t.c.z) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.z - t.c.z);
    if (std::abs(d) < 1e-9f) return false;
    float l1 = ((t.b.z - t.c.z) * (x - t.c.x) + (t.c.x - t.b.x) * (z - t.c.z)) / d;
    float l2 = ((t.c.z - t.a.z) * (x - t.c.x) + (t.a.x - t.c.x) * (z - t.c.z)) / d, l3 = 1 - l1 - l2;
    if (l1 < -1e-5f || l2 < -1e-5f || l3 < -1e-5f) return false;
    y = l1 * t.a.y + l2 * t.b.y + l3 * t.c.y; return true;
  }
  struct Hit { float y = -100; uint32_t mat = Count; };
  std::vector<Hit> probe(float x, float z) const {
    std::vector<Hit> out; auto it = grid.find(key(x, z)); if (it == grid.end()) return out;
    for (int id : it->second) { float y; if (inside(near[id], x, z, y)) out.push_back({y, near[id].mat}); }
    std::sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.y > b.y; });
    return out;
  }
  // Topmost surface; count of distinct coplanar surfaces within 2 mm of it (z fighting).
  bool top(float x, float z, Hit& h, int* layers = nullptr) const {
    auto hs = probe(x, z); if (hs.empty()) return false;
    h = hs[0]; if (layers) { *layers = 0; for (auto& q : hs) if (std::abs(q.y - h.y) < 0.002f) ++*layers; }
    return true;
  }
  bool markAt(float x, float z) const {
    for (const auto& t : marks) { float y; if (t.mat == RoadMark && inside(t, x, z, y)) return true; }
    return false;
  }
};

// Expected apron level (lead interface: 0.17 m threshold at the wall, road edge at the street plane).
float apronY(float z, float d, float edgeY) { float D = wallD(z); return edgeY + (0.17f - edgeY) * std::clamp(d / D, 0.f, 1.f); }

void surfaces(const Built& g, const Built& a) {
  int holes = 0, wrong = 0, off = 0, fights = 0, samples = 0, dips = 0;
  float worst = 0;
  // Apron body between the side lines, jittered off the grid vertices.
  for (float z = -633.83f; z < -621.4f; z += 0.217f) {
    float prev = -1;
    float D = wallD(z);
    for (float d = 0.031f; d < D - 0.03f; d += 0.193f) {
      Vec3 p = edgeAt(z, d); Built::Hit h; int layers = 0; samples++;
      if (!a.top(p.x, p.z, h, &layers)) { holes++; continue; }
      if (h.mat != Asphalt) { wrong++; continue; }
      Built::Hit e; float ey = 0; { Vec3 q = edgeAt(z, -0.4f); if (a.top(q.x, q.z, e)) ey = e.y; }
      float err = std::abs(h.y - apronY(z, d, ey)); worst = std::max(worst, err); if (err > 0.006f) off++;
      if (layers > 1) fights++;
      if (h.y < prev - 0.002f) dips++;
      prev = h.y;
    }
  }
  std::printf("apron: %d samples, %d holes, %d not asphalt, %d off grade (worst %.4f m), %d double, %d dips\n", samples, holes, wrong, off, worst, fights, dips);
  require(samples > 600 && holes == 0 && wrong == 0 && off == 0 && fights == 0 && dips == 0, "apron surface graded, single, continuous");
  // Thresholds: the apron meets both mouths at 0.17 m across the clear apertures.
  int thr = 0, thrOk = 0;
  for (float z : {-633.3f, -631.0f, -628.5f, -627.7f, -625.3f, -622.9f}) {
    Vec3 p = edgeAt(z, wallD(z) - 0.02f); Built::Hit h; thr++;
    if (a.top(p.x, p.z, h) && h.mat == Asphalt && std::abs(h.y - 0.17f) < 0.006f) thrOk++;
  }
  require(thr == thrOk, "apron reaches 0.17 m at both mouths");
  // Nothing built past the wall (no lane inside the building).
  int inside = 0;
  for (const auto& t : a.near) {
    Vec3 c = (t.a + t.b + t.c) / 3.f;
    if (c.z > -634.0f && c.z < -621.2f && c.x < wallX(c.z) - 0.01f && c.x > wallX(c.z) - 6.f) inside++;
  }
  std::printf("triangles past the wall face: %d\n", inside);
  require(inside == 0, "no apron surface inside the building");
  // Road edge seam: carriageway and apron meet with no step.
  int seam = 0, seamOk = 0;
  const float zSeam0 = sideEdgeZ(-634.0f) - 1.0f, zSeam1 = sideEdgeZ(-621.2f) + 1.0f;
  for (float z = zSeam0; z < zSeam1; z += 0.31f) {
    Built::Hit r, q; Vec3 pr = edgeAt(z, -0.02f), pq = edgeAt(z, 0.02f); seam++;
    if (a.top(pr.x, pr.z, r) && a.top(pq.x, pq.z, q) && r.mat == Asphalt && q.mat == Asphalt && std::abs(r.y - q.y) < 0.004f) seamOk++;
  }
  std::printf("edge seam: %d/%d level asphalt\n", seamOk, seam);
  for (float z = zSeam0; z < zSeam1; z += 0.31f) { Built::Hit r, q; Vec3 pr = edgeAt(z, -0.02f), pq = edgeAt(z, 0.02f); a.top(pr.x, pr.z, r); a.top(pq.x, pq.z, q);
    if (!(r.mat == Asphalt && q.mat == Asphalt && std::abs(r.y - q.y) < 0.004f)) std::printf("  seam z %.2f: road %u %.3f apron %u %.3f\n", z, r.mat, r.y, q.mat, q.y); }
  require(seam == seamOk, "carriageway edge to apron without kerb or step");
  // Footway both ends, generic profile beyond the returns and continuous paving across each tangent.
  for (float z : {-638.0f, -636.2f, -635.65f, -635.55f, -619.55f, -619.45f, -618.0f}) {
    for (float d : {0.5f, 1.2f, 1.6f, 1.9f}) {
      Vec3 p = edgeAt(z, d); Built::Hit h, hg; int layers = 0, gl = 0;
      bool ok = a.top(p.x, p.z, h, &layers) && (h.mat == Pavers || h.mat == Concrete);
      bool gok = g.top(p.x, p.z, hg, &gl) && hg.mat == h.mat && gl == layers;
      if (!ok || !gok || std::abs(h.y - hg.y) > 0.003f) { std::printf("  footway z %.2f d %.1f: %s y %.3f generic %.3f layers %d generic %d\n", z, d, ok ? "ok" : "missing", h.y, hg.y, layers, gl); require(false, "footway kept at both ends"); }
    }
  }
  // Return paving: inside each fillet, on the kerb back, at the generic level.
  int pav = 0, pavOk = 0;
  for (int end = 0; end < 2; end++) for (float th = 0.1f; th < 1.5f; th += 0.2f) for (float r : {0.3f, 0.7f, 1.0f}) {
    float zc = end ? sideEdgeZ(-621.2f) + 1.6f : sideEdgeZ(-634.0f) - 1.6f;
    float zz = zc + (end ? -1.f : 1.f) * r * std::sin(th), d = 1.6f - r * std::cos(th);
    Vec3 p = edgeAt(zz, d); Built::Hit h; pav++;
    if (a.top(p.x, p.z, h) && h.mat == Pavers && std::abs(h.y - (0.124f + 0.015f * (d - 0.24f))) < 0.01f) pavOk++;
  }
  std::printf("return paving %d/%d\n", pavOk, pav);
  int util = 0, utilOk = 0;
  for (int end = 0; end < 2; end++) for (float th = 0.05f; th < 1.55f; th += 0.15f) {
    float zc = end ? sideEdgeZ(-621.2f) + 1.6f : sideEdgeZ(-634.0f) - 1.6f, sgz = end ? -1.f : 1.f, r = 1.6f - 0.39f;
    Vec3 p = edgeAt(zc + sgz * r * std::sin(th), 1.6f - r * std::cos(th)); Built::Hit h; util++;
    if (a.top(p.x, p.z, h) && h.mat == Concrete) utilOk++;
  }
  std::printf("return utility strip %d/%d\n", utilOk, util);
  require(util == utilOk, "utility strip follows both returns");
  require(pav == pavOk, "return paving at footway level inside both returns");
  // Kerb along each return arc: stone top near 0.12 m, apron outside it.
  int kerb = 0, kerbOk = 0;
  for (int end = 0; end < 2; end++) for (float th = 0.08f; th < 1.5f; th += 0.12f) {
    float zc = end ? sideEdgeZ(-621.2f) + 1.6f : sideEdgeZ(-634.0f) - 1.6f, sgz = end ? -1.f : 1.f;
    float r = 1.6f - 0.12f, zz = zc + sgz * r * std::sin(th), d = 1.6f - r * std::cos(th);
    Vec3 p = edgeAt(zz, d); Built::Hit h; kerb++;
    if (a.top(p.x, p.z, h) && h.mat == Stone && h.y > 0.115f && h.y < 0.15f) kerbOk++;
    else std::printf("  kerb end %d th %.2f: mat %u y %.3f\n", end, th, h.mat, h.y);
  }
  std::printf("return kerb tops %d/%d\n", kerbOk, kerb);
  require(kerb == kerbOk, "kerb follows both returns");
  // Seats of the bollard by the garage and the hump warning (docs/TeatroPosts.md) stay on the paving.
  for (auto [x, z] : {std::pair{-642.896f, -634.85f}, std::pair{-642.580f, -620.46f}}) {
    for (float dx : {-0.12f, 0.f, 0.12f}) for (float dz : {-0.12f, 0.f, 0.12f}) {
      Built::Hit h; bool ok = a.top(x + dx, z + dz, h) && h.mat == Pavers;
      Built::Hit hg; bool gok = g.top(x + dx, z + dz, hg) && hg.mat == Pavers;
      if (!ok || !gok || std::abs(h.y - hg.y) > 0.006f) { std::printf("  seat %.2f %.2f: %.3f vs %.3f\n", x + dx, z + dz, h.y, hg.y); require(false, "post seats keep paving at the generic level"); }
    }
  }
}

// Swept paths into each mouth from both lanes: tyres stay on asphalt, nothing raised under them.
void clearance(const Built& a) {
  struct Mouth { float z0, z1; } mouths[2] = {{-633.44f, -628.36f}, {-627.84f, -622.76f}};
  int checks = 0, bad = 0;
  for (const Mouth& m : mouths) {
    float zc = 0.5f * (m.z0 + m.z1);
    for (int lane = 0; lane < 2; lane++) {   // 0 southbound turning right, 1 northbound turning left
      float Rc = lane ? 7.5f : 5.6f;          // centre-line radius of the turn
      float off = lane ? -1.55f : 1.55f;      // lane centre west of the road centre
      for (float ph = 0; ph <= 1.5708f; ph += 0.02f) {
        // centre (zc - sgn*Rc, edge d = Rc - 3.1 - off): heading along the lane, ends heading west at the mouth centre
        float sgn = lane ? -1.f : 1.f;
        float z = zc - sgn * Rc + sgn * Rc * std::sin(ph);
        float dd = (-3.1f + off) + Rc * (1 - std::cos(ph));   // d from the west edge (negative on the road)
        for (float side : {-1.f, 1.f}) for (float back : {0.f, 1.0f}) {
          // tyre track: 0.82 m either side; rear axle offset 2.85 m back along the heading cuts inside
          // heading in the (z, d) plane is (sgn cos, sin); tyres 0.82 m either side, rear axle 2.85 m back
          float hz = sgn * std::cos(ph), hd = std::sin(ph);
          float tz = z + side * 0.82f * (-hd) - back * 2.85f * hz;
          float td = dd + side * 0.82f * hz - back * 2.85f * hd;
          if (td < 0.05f) continue;                   // on the carriageway
          if (td > wallD(tz) - 0.05f) continue;        // at the mouth
          if (tz < m.z0 - 0.3f && td > wallD(tz) - 1.2f) continue;  // body already in the mouth line
          Vec3 p = edgeAt(tz, td); Built::Hit h; checks++;
          if (!a.top(p.x, p.z, h) || h.mat != Asphalt) { bad++; if (bad < 6) std::printf("  tyre on %u at z %.2f d %.2f (mouth %.2f lane %d)\n", h.mat, tz, td, zc, lane); }
        }
      }
    }
  }
  std::printf("swept tyre samples on the apron %d, on kerb or paving %d\n", checks, bad);
  require(checks > 100 && bad == 0, "no kerb in the wheel paths into either mouth");
}

void paint(const Built& g, const Built& a) {
  auto lat = [](Vec3 p) { float z = p.z; return (centreX(z) - p.x) * 0.f + dot(p - Vec3{centreX(z), 0, z}, nW); };
  // Wedge lines, hatching and no generic centre dashes or studs inside it.
  int lines = 0, linesOk = 0;
  for (float z = -632.6f; z < -627.4f; z += 0.5f) for (float sg : {-1.f, 1.f}) {
    Vec3 p = Vec3{centreX(z), 0, z} + nW * (sg * 0.45f); lines++; if (a.markAt(p.x, p.z)) linesOk++;
  }
  std::printf("wedge lines %d/%d\n", linesOk, lines);
  require(lines == linesOk, "hatched wedge outline");
  int central = 0, hatch = 0, studs = 0, studsG = 0;
  for (const auto& t : a.marks) {
    Vec3 c = (t.a + t.b + t.c) / 3.f;
    if (c.z < -636.0f || c.z > -624.0f) continue;
    if (t.mat == Metal) { if (std::abs(lat(c)) < 0.6f) studs++; continue; }
    float la = std::abs(lat(t.a)), lb = std::abs(lat(t.b)), lc = std::abs(lat(t.c));
    if (la < 0.07f && lb < 0.07f && lc < 0.07f) central++;
    if (std::abs(lat(c)) < 0.3f && std::max({la, lb, lc}) > 0.2f && std::min({la, lb, lc}) < 0.42f) hatch++;
  }
  for (const auto& t : g.marks) { Vec3 c = (t.a + t.b + t.c) / 3.f; if (c.z > -636.0f && c.z < -624.0f && t.mat == Metal && std::abs(lat(c)) < 0.6f) studsG++; }
  std::printf("wedge zone: central dash triangles %d, hatch triangles %d, studs %d (generic %d)\n", central, hatch, studs, studsG);
  require(central == 0 && hatch >= 12 && studs == 0, "hatched wedge replaces the centre dashes and studs");
  // VeneziaRail double line meets the wedge: paint continuous across z -636.6 at +-0.09.
  for (float sg : {-1.f, 1.f}) for (float z : {-636.8f, -636.6f, -636.45f, -636.3f}) {
    Vec3 p = Vec3{centreX(z), 0, z} + nW * (sg * (0.09f + (z + 636.6f) / 3.5f * 0.36f * (z > -636.6f)));
    if (!a.markAt(p.x, p.z)) { std::printf("  wedge tie-in gap at z %.2f side %.0f\n", z, sg); require(false, "wedge continues the VeneziaRail pair"); }
  }
  // Dashed centre resumes south of the wedge.
  int after = 0; for (float z = -622.0f; z < -612.0f; z += 0.1f) after += a.markAt(centreX(z), z);
  require(after > 10, "generic centre dashes resume south of the wedge");
  // Arrow in the southbound lane.
  int arrow = 0; for (float z = -637.9f; z < -634.0f; z += 0.25f) { Vec3 p = Vec3{centreX(z), 0, z} + nW * 1.55f; arrow += a.markAt(p.x, p.z); }
  Vec3 br = Vec3{centreX(-636.2f), 0, -636.2f} + nW * 2.3f;
  std::printf("arrow stem samples %d, branch %d\n", arrow, int(a.markAt(br.x, br.z)));
  require(arrow >= 12 && a.markAt(br.x, br.z), "through and right arrow");
  // Edge line round both returns and dashes across the mouth.
  int edge = 0, edgeOk = 0;
  for (int end = 0; end < 2; end++) for (float th = 0.05f; th < 1.55f; th += 0.15f) {
    float zc = end ? sideEdgeZ(-621.2f) + 1.6f : sideEdgeZ(-634.0f) - 1.6f, sgz = end ? -1.f : 1.f, r = 1.9f;
    Vec3 p = edgeAt(zc + sgz * r * std::sin(th), 1.6f - r * std::cos(th)); edge++; edgeOk += a.markAt(p.x, p.z);
  }
  int dashes = 0; for (float z = -633.5f; z < -621.5f; z += 0.1f) { Vec3 p = edgeAt(z, -0.3f); dashes += a.markAt(p.x, p.z); }
  std::printf("return edge lines %d/%d, mouth dash samples %d of 120\n", edgeOk, edge, dashes);
  require(edge == edgeOk && dashes > 40 && dashes < 80, "edge line round the returns, dashed across the mouth");
  // Nib on the central pier.
  float zp = sideEdgeZ(-628.10f); Vec3 nose = edgeAt(zp, wallD(zp) - 1.0f - 0.21f);
  Vec3 sideL = edgeAt(zp - 0.21f, wallD(zp) - 0.5f), mid = edgeAt(zp, wallD(zp) - 0.5f);
  std::printf("nib nose %d side %d middle %d\n", int(a.markAt(nose.x, nose.z)), int(a.markAt(sideL.x, sideL.z)), int(a.markAt(mid.x, mid.z)));
  require(a.markAt(sideL.x, sideL.z) && a.markAt(nose.x, nose.z) && !a.markAt(mid.x, mid.z), "outlined nib on the pier");
  // Every site paint triangle sits just above asphalt (drape) and no paint overlaps other paint.
  int seated = 0, unseated = 0;
  for (const auto& t : a.marks) {
    if (t.mat != RoadMark) continue;
    Vec3 c = (t.a + t.b + t.c) / 3.f; auto hs = a.probe(c.x, c.z);
    bool ok = false; for (auto& h : hs) if (h.mat == Asphalt && c.y - h.y > 0.003f && c.y - h.y < 0.03f) ok = true;
    if (hs.empty()) continue;
    (ok ? seated : unseated)++;
  }
  std::printf("site paint triangles seated %d, unseated %d\n", seated, unseated);
  require(unseated == 0, "site paint draped on asphalt");
}

void budgets(const Built& g, const Built& a) {
  long long db = (long long)a.stats.bytes - (long long)g.stats.bytes;
  std::printf("road bytes %zu -> %zu (%+lld); near site triangles %zu -> %zu, marks %zu -> %zu; barriers %zu -> %zu; arrows %zu -> %zu\n",
              g.stats.bytes, a.stats.bytes, db, g.near.size(), a.near.size(), g.marks.size(), a.marks.size(), g.barriers, a.barriers, g.stats.arrows, a.stats.arrows);
  require(db < 160000, "apron adds under 160 kB");
  require(a.stats.bytes < 98u * 1048576u, "road layer byte budget");
  require(a.barriers == g.barriers, "barrier faces unchanged");
  bool same = a.outside == g.outside && a.outsideTris == g.outsideTris;
  if (!same && a.outsideTris == g.outsideTris) {
    auto x = g.outList, y = a.outList; auto less = [](auto& p, auto& q) { return p.first < q.first; };
    std::sort(x.begin(), x.end(), less); std::sort(y.begin(), y.end(), less);
    std::vector<std::pair<uint64_t, Vec3>> gone, added;
    std::set_difference(x.begin(), x.end(), y.begin(), y.end(), std::back_inserter(gone), less);
    std::set_difference(y.begin(), y.end(), x.begin(), x.end(), std::back_inserter(added), less);
    std::printf("outside: %zu removed, %zu added\n", gone.size(), added.size());
    // Rebasing a chunk that gained the apron moves vertices by float rounding; a 1 mm grid splits a few. Pair them.
    size_t paired = 0;
    for (auto& q : gone) {
      const auto& A = g.outTri.at(q.first);
      for (auto& r : added) {
        const auto& Bt = a.outTri.at(r.first); bool ok = true;
        for (int k = 0; k < 3; k++) ok = ok && length(A[k] - Bt[k]) < 1e-3f;
        if (ok) { paired++; break; }
      }
    }
    std::printf("outside: %zu triangles differ on the 1 mm grid, %zu within 1 mm of their generic copy\n", gone.size(), paired);
    same = paired == gone.size() && gone.size() == added.size();
  }
  require(same, "geometry outside the site unchanged (1 mm)");
  int badN = 0; for (const auto& t : a.near) if (std::abs(length(t.n) - 1.f) > 1e-3f) badN++;
  require(badN == 0, "unit normals");
}

void footprint(const MapData& map) {
  RoadFootprint fp(map);
  Vec3 mid = edgeAt(-628.0f, 1.5f), corner = edgeAt(-636.5f, 1.5f), south = edgeAt(-618.5f, 1.5f), bollard{-642.896f, 0, -634.85f};
  std::printf("footprint: apron %d, north walk %d, south walk %d, bollard %d\n", fp.onCarriageway(mid.x, mid.z, 0.1f), fp.onCarriageway(corner.x, corner.z, 0.1f),
              fp.onCarriageway(south.x, south.z, 0.1f), fp.onCarriageway(bollard.x, bollard.z, 0.15f));
  require(fp.onCarriageway(mid.x, mid.z, 0.1f) && !fp.onCarriageway(corner.x, corner.z, 0.1f) && !fp.onCarriageway(south.x, south.z, 0.1f) &&
          !fp.onCarriageway(bollard.x, bollard.z, 0.15f), "apron in the public footprint, footways and seats out of it");
}

// Fallback: absent, shifted and incomplete sites give the generic mesh.
void fallback(const MapData& map, const Built& g) {
  auto same = [&](const MapData& m, const char* why) {
    Built b(m);
    bool ok = b.stats.bytes == g.stats.bytes && b.near.size() == g.near.size() && b.marks.size() == g.marks.size() && b.outside == g.outside;
    std::printf("fallback %-28s %s\n", why, ok ? "generic" : "DIFFERENT");
    require(ok, why);
  };
  { MapData m = map; for (auto& w : m.ways) if (w.id == kWalk) w.id = -w.id; same(m, "walk renamed"); }
  { MapData m = map; for (auto& w : m.ways) if (w.id == kBuilding) w.pts.erase(w.pts.begin() + 3); same(m, "building corner removed"); }
  { MapData m = map; for (auto& w : m.ways) if (w.id == kBuilding) for (auto& p : w.pts) p.x -= 0.6f; same(m, "building shifted 0.6 m"); }
  { MapData m = map; for (auto& w : m.ways) if (w.id == kRoad) { w.tags["pearl:width"] = "7.2"; w.tags["pearl:lane_width"] = "3.6"; } Built b(m);
    int raised = 0; for (const auto& t : b.near) { Vec3 c = (t.a + t.b + t.c) / 3.f; if (t.mat == Asphalt && c.y > 0.05f && c.z > -634 && c.z < -621 && c.x < -641.5f) raised++; }
    std::printf("fallback road widened: %d raised apron triangles\n", raised); require(raised == 0, "widened road keeps the generic kerb"); }
  { MapData m = map; for (auto& w : m.ways) if (w.id == kRoad) w.pts[0].x += 0.4f; Built b(m);
    int raised = 0; for (const auto& t : b.near) { Vec3 c = (t.a + t.b + t.c) / 3.f; if (t.mat == Asphalt && c.y > 0.05f && c.z > -634 && c.z < -621 && c.x < -641.5f) raised++; }
    std::printf("fallback road shifted: %d raised apron triangles\n", raised); require(raised == 0, "shifted road keeps the generic kerb"); }
}
}  // namespace

int main(int argc, char** argv) {
  const char* path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData map = loadMap(path), generic = map;
  for (auto& w : generic.ways) if (w.id == kBuilding) w.id = -w.id;  // site absent
  Built g(generic), a(map);
  for (const auto& n : a.stats.notes) if (n.rfind("road paint", 0) == 0) std::printf("%s\n", n.c_str());
  budgets(g, a);
  surfaces(g, a);
  clearance(a);
  paint(g, a);
  footprint(map);
  fallback(map, g);
  std::printf("check-teatroapron: %s\n", errors ? "FAILED" : "ok");
  return errors ? 1 : 0;
}
