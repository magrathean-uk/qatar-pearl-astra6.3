// Landscape placement: turns the map into plant, lamp and bench instances. See docs/Landscape.md.
#include "Landscape.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <unordered_map>
#include <unordered_set>
namespace pearl {
namespace {
using namespace landscape;
constexpr float PI = 3.14159265358979f;
struct V2 { float x = 0, z = 0; };
inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.z + b.z}; }
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.z - b.z}; }
inline V2 operator*(V2 a, float s) { return {a.x * s, a.z * s}; }
inline float dot2(V2 a, V2 b) { return a.x * b.x + a.z * b.z; }
inline float len2(V2 a) { return std::sqrt(dot2(a, a)); }
inline V2 norm2(V2 a) { float l = len2(a); return l > 1e-9f ? a * (1 / l) : V2{1, 0}; }
inline V2 xz(Vec3 p) { return {p.x, p.z}; }
inline V2 rightOf(V2 d) { return {-d.z, d.x}; }           // right of travel (x east, z south, yaw clockwise)
inline float yawOf(V2 d) { return std::atan2(d.x, -d.z); }
float distSeg(V2 p, V2 a, V2 b, V2* cl = nullptr) {
  V2 ab = b - a; float l2 = dot2(ab, ab);
  float t = l2 > 1e-12f ? std::clamp(dot2(p - a, ab) / l2, 0.f, 1.f) : 0.f;
  V2 c = a + ab * t; if (cl) *cl = c; return len2(p - c);
}
uint32_t hash32(uint64_t a, uint64_t b = 0) {
  uint64_t z = a * 0x9E3779B97F4A7C15ull ^ (b + 0x7F4A7C15ull) * 0xBF58476D1CE4E5B9ull;
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return uint32_t((z ^ (z >> 31)) >> 16);
}
inline uint64_t uq(float v) { return uint64_t(int64_t(std::llround(v))); }
float hf(uint64_t a, uint64_t b = 0) { return float(hash32(a, b) & 0xFFFF) / 65536.f; }

struct Grid {
  float cs = 32; std::unordered_map<int64_t, std::vector<int>> m;
  explicit Grid(float c = 32) : cs(c) {}
  int64_t key(int ix, int iz) const { return (int64_t(ix) + 100000) * 400009 + (int64_t(iz) + 100000); }
  void addBox(int id, float x0, float z0, float x1, float z1) {
    for (int ix = int(std::floor(x0 / cs)); ix <= int(std::floor(x1 / cs)); ix++)
      for (int iz = int(std::floor(z0 / cs)); iz <= int(std::floor(z1 / cs)); iz++) m[key(ix, iz)].push_back(id);
  }
  template <class F> void query(V2 p, float r, F f) const {
    for (int ix = int(std::floor((p.x - r) / cs)); ix <= int(std::floor((p.x + r) / cs)); ix++)
      for (int iz = int(std::floor((p.z - r) / cs)); iz <= int(std::floor((p.z + r) / cs)); iz++) {
        auto it = m.find(key(ix, iz)); if (it == m.end()) continue; for (int id : it->second) f(id);
      }
  }
};

struct Poly { std::vector<V2> p; float x0, z0, x1, z1; int64_t id = 0; int tag = 0; float area = 0; };
bool inRing(const std::vector<V2>& r, V2 q) {
  bool in = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if (((r[i].z > q.z) != (r[j].z > q.z)) && (q.x < (r[j].x - r[i].x) * (q.z - r[i].z) / (r[j].z - r[i].z) + r[i].x)) in = !in;
  return in;
}
struct PolyIndex {
  std::vector<Poly> polys; Grid grid{48};
  void add(const Way& w, int tag = 0) {
    if (w.pts.size() < 3) return;
    Poly q; q.id = w.id; q.tag = tag; q.x0 = q.z0 = 1e30f; q.x1 = q.z1 = -1e30f;
    for (Vec3 v : w.pts) { q.p.push_back(xz(v)); q.x0 = std::min(q.x0, v.x); q.x1 = std::max(q.x1, v.x); q.z0 = std::min(q.z0, v.z); q.z1 = std::max(q.z1, v.z); }
    double a = 0; for (size_t i = 0, j = q.p.size() - 1; i < q.p.size(); j = i++) a += double(q.p[j].x) * q.p[i].z - double(q.p[i].x) * q.p[j].z;
    q.area = float(std::fabs(a) * 0.5); polys.push_back(std::move(q));
  }
  void build() { for (size_t i = 0; i < polys.size(); i++) grid.addBox(int(i), polys[i].x0, polys[i].z0, polys[i].x1, polys[i].z1); }
  int containing(V2 q) const {
    int hit = -1;
    grid.query(q, 0, [&](int i) { const Poly& p = polys[size_t(i)]; if (hit < 0 && q.x >= p.x0 && q.x <= p.x1 && q.z >= p.z0 && q.z <= p.z1 && inRing(p.p, q)) hit = i; });
    return hit;
  }
  float edgeDist(V2 q, float r) const {
    float best = r;
    grid.query(q, r, [&](int i) {
      const Poly& p = polys[size_t(i)];
      if (q.x < p.x0 - r || q.x > p.x1 + r || q.z < p.z0 - r || q.z > p.z1 + r) return;
      for (size_t a = 0, b = p.p.size() - 1; a < p.p.size(); b = a++) best = std::min(best, distSeg(q, p.p[b], p.p[a]));
    });
    return best;
  }
  float clear(V2 q, float r) const { float d = edgeDist(q, r); return containing(q) >= 0 ? -d : d; }   // negative inside
};

struct Seg { V2 a, b; float half; int way; uint8_t flags; };   // flags 1 bridge 2 oneway
struct Idx {
  const MapData& map;
  std::vector<Seg> roads, paths; Grid roadGrid{32}, pathGrid{32};
  PolyIndex land, water, buildings, parking;
  std::vector<V2> crossings; Grid crossGrid{16};
  std::vector<int> roadWays;
  explicit Idx(const MapData& m) : map(m) {}
  float roadClear(V2 p, int exclWay, float r = 22.f) const {
    float best = r;
    roadGrid.query(p, r, [&](int i) { const Seg& s = roads[size_t(i)]; if (s.way == exclWay) return; best = std::min(best, distSeg(p, s.a, s.b) - s.half); });
    return best;
  }
  float roadClearAny(V2 p, float r = 22.f) const { return roadClear(p, -1, r); }
  // sidewalks (footways hugging a carriageway) are the implicit verge footway: lamps and trunks may stand on them, hedges and beds may not
  float pathClear(V2 p, float r = 8.f, bool sidewalkOk = false) const {
    float best = r;
    pathGrid.query(p, r, [&](int i) { const Seg& s = paths[size_t(i)]; if (sidewalkOk && (s.flags & 4)) return; best = std::min(best, distSeg(p, s.a, s.b) - s.half); });
    return best;
  }
  float crossDist(V2 p, float r = 12.f) const {
    float best = r;
    crossGrid.query(p, r, [&](int i) { best = std::min(best, len2(p - crossings[size_t(i)])); });
    return best;
  }
  bool onLand(V2 p) const { return land.containing(p) >= 0; }
  bool inWater(V2 p) const { return water.containing(p) >= 0; }
};

std::vector<Vec3> g_avoid;   // parked car centres supplied by landscapeAvoid
struct Taken { V2 p; float r; uint8_t kind; };   // 0 tree 1 palm 2 lamp 3 bench 4 shrub-ish (low)

enum Kind : uint8_t { KTree, KPalm, KHedge, KShrub, KBed, KTuft, KLamp, KBench };
struct Plc { Kind kind; uint8_t variant; Vec3 p; float yaw; Vec3 scale; Color tint; };

struct Kit {
  static constexpr int kTreeV = 11, kPalmV = 6, kHedgeV = 6, kShrubV = 8, kBedV = 4, kTuftV = 5;
  uint32_t tree[kTreeV][3], palm[kPalmV][3], hedge[kHedgeV][2], shrub[kShrubV][2], bed[kBedV][2], tuft[kTuftV], lamp[3][2], bench[2];
  TreeSpec treeSpec[kTreeV]; PalmSpec palmSpec[kPalmV];
  float hedgeH[kHedgeV] = {0.75f, 0.75f, 1.1f, 1.1f, 1.5f, 1.5f};
};
TreeSpec familySpec(int v) {
  TreeSpec s; s.seed = 100 + uint64_t(v) * 77;
  if (v < 4) { s.trunkH = 2.9f + 0.25f * v; s.trunkR = 0.27f; s.crownR = 5.1f + 0.3f * float(v % 2); s.crownH = 4.5f; s.lean = 0.2f; s.asym = 0.55f; s.cards = 470; s.cardSize = 2.0f; s.leaf = Leaf::Ficus; s.tintR = 0.80f; s.tintG = 0.93f; s.tintB = 0.64f; }
  else if (v < 7) { s.trunkH = 2.0f + 0.2f * float(v - 4); s.trunkR = 0.23f; s.crownR = 3.5f + 0.2f * float(v - 4); s.crownH = 3.9f; s.lean = 0.18f; s.asym = 0.28f; s.cards = 390; s.cardSize = 1.7f; s.leaf = Leaf::Ficus; s.tintR = 0.66f; s.tintG = 0.84f; s.tintB = 0.52f; }
  else if (v < 9) { s.trunkH = 1.8f + 0.3f * float(v - 7); s.trunkR = 0.19f; s.crownR = 3.1f + 0.3f * float(v - 7); s.crownH = 3.3f; s.lean = 0.45f; s.asym = 0.5f; s.cards = 360; s.cardSize = 1.6f; s.leaf = Leaf::Sidra; s.tintR = 0.88f; s.tintG = 0.93f; s.tintB = 0.74f; }
  else { s.trunkH = 3.9f + 0.4f * float(v - 9); s.trunkR = 0.33f; s.crownR = 6.2f + 0.5f * float(v - 9); s.crownH = 5.4f; s.lean = 0.28f; s.asym = 0.62f; s.cards = 540; s.cardSize = 2.1f; s.leaf = Leaf::Ficus; s.tintR = 0.78f; s.tintG = 0.92f; s.tintB = 0.60f; }
  return s;
}
PalmSpec palmSpecOf(int v) {
  static const float H[6] = {5.2f, 7.4f, 9.6f, 11.6f, 8.4f, 6.4f};
  PalmSpec s; s.height = H[v]; s.baseR = 0.21f + 0.012f * H[v]; s.bend = 0.25f + 0.07f * float(v % 4) * H[v] * 0.15f; s.fronds = 34; s.frondLen = 3.3f + 0.045f * H[v]; s.seed = 500 + uint64_t(v) * 31;
  return s;
}

struct Ctx {
  Idx w; Kit kit; std::vector<Plc> out; std::vector<Taken> taken; Grid takenGrid{12};
  std::vector<LandscapeSolid> solids; LandscapeStats st;
  std::vector<V2> portalA;   // portal sightline capsule (Landmarks owns the towers and cable bridge)
  struct Frame1 { std::vector<V2> pts; std::vector<float> arc; float sCam = 0; bool ok = false; } k1;
  explicit Ctx(const MapData& m) : w(m) {}
  void loadAvoid() { for (Vec3 v : g_avoid) take(xz(v), 0.f, 5); }
  bool carNear(V2 p) const { bool hit = false; takenGrid.query(p, 3.f, [&](int i) { const Taken& t = taken[size_t(i)]; if (t.kind == 5 && len2(p - t.p) < 2.2f) hit = true; }); return hit; }

  bool inPortalZone(V2 p) const {
    if (portalA.size() < 2) return false;
    return distSeg(p, portalA[0], portalA[1]) < 48.f;
  }
  void k1At(float s, V2& pt, V2& dir) const {
    float a = std::clamp(k1.sCam + s, 0.f, k1.arc.back());
    for (size_t i = 1; i < k1.pts.size(); i++) if (a <= k1.arc[i] || i + 1 == k1.pts.size()) {
      float l = k1.arc[i] - k1.arc[i - 1]; float t = l > 1e-6f ? (a - k1.arc[i - 1]) / l : 0;
      pt = k1.pts[i - 1] + (k1.pts[i] - k1.pts[i - 1]) * t; dir = norm2(k1.pts[i] - k1.pts[i - 1]); return;
    }
  }
  // (s relative to the camera, lateral +right) of a point against the Street 201 chain; false when far away
  bool k1Local(V2 p, float& s, float& lat) const {
    if (!k1.ok) return false;
    float best = 1e9f; size_t bi = 0; V2 cl{};
    for (size_t i = 1; i < k1.pts.size(); i++) { V2 c; float d = distSeg(p, k1.pts[i - 1], k1.pts[i], &c); if (d < best) { best = d; bi = i; cl = c; } }
    if (best > 60) return false;
    V2 d = norm2(k1.pts[bi] - k1.pts[bi - 1]);
    s = k1.arc[bi - 1] + len2(cl - k1.pts[bi - 1]) - k1.sCam;
    lat = dot2(p - cl, rightOf(d));
    return true;
  }

  bool spacingOk(V2 p, float r, uint8_t kind) const {
    bool ok = true;
    takenGrid.query(p, 9, [&](int i) {
      const Taken& t = taken[size_t(i)];
      if (t.kind == 5) { if (len2(p - t.p) < 2.0f) ok = false; return; }
      float need = (t.kind == 2 || kind == 2) ? (r + t.r) * 0.9f + 0.6f : (t.kind == 4 || kind == 4) ? (r + t.r) * 0.5f : (r + t.r) * 0.62f;
      if (len2(p - t.p) < need) ok = false;
    });
    return ok;
  }
  void take(V2 p, float r, uint8_t kind) { taken.push_back({p, r, kind}); takenGrid.addBox(int(taken.size() - 1), p.x - 0.1f, p.z - 0.1f, p.x + 0.1f, p.z + 0.1f); }

  // generic ground validity for anything standing on the ground
  bool groundOk(V2 p, float roadM, int exclWay, float bldM, float pathM, bool sidewalkOk = false) const {
    if (!w.onLand(p) || w.inWater(p)) return false;
    if (w.parking.containing(p) >= 0) return false;
    if (w.roadClear(p, exclWay) < roadM) return false;
    if (w.buildings.clear(p, bldM + 1) < bldM) return false;
    if (w.pathClear(p, 8.f, sidewalkOk) < pathM) return false;
    return true;
  }
  float groundY(V2 p, float dflt) const { return w.land.edgeDist(p, 1.5f) < 0.6f ? dflt - 0.04f : dflt; }

  void add(Kind k, uint8_t var, V2 p, float y, float yaw, Vec3 sc, Color tint) { out.push_back({k, var, {p.x, y, p.z}, yaw, sc, tint}); }

  // ---- trees and palms ----
  bool tryTree(V2 p, float y, int fam, float scale, uint64_t id, bool force, int exclWay, bool key1 = false) {
    int v = fam; const TreeSpec& sp = kit.treeSpec[v];
    float crown = sp.crownR * scale;
    float bc = force ? 1e9f : w.buildings.clear(p, crown + 2.0f);
    if (!force) {
      if (!groundOk(p, 4.6f, exclWay, 1.4f, 0.55f, true)) return false;
      if (w.crossDist(p) < 7.5f) return false;
      if (inPortalZone(p)) return false;
      if (w.water.clear(p, 7.f) < 5.5f) return false;
      float s, lat; if (!key1 && k1Local(p, s, lat) && lat < 0 && s > -8 && s < 100) return false;   // keep the blue palazzo clear
    } else if (!w.onLand(p) || w.inWater(p) || w.buildings.containing(p) >= 0 || w.roadClear(p, -1) < 0.3f || inPortalZone(p)) return false;
    if (bc < crown + 0.5f) { float lim = (bc - 0.5f) / sp.crownR; if (lim < 0.55f) return false; scale = std::min(scale, lim); crown = sp.crownR * scale; }
    if (!spacingOk(p, std::min(crown, 3.4f), 0)) { st.rejected++; return false; }
    float sy = scale * (0.92f + 0.16f * hf(id, 3));
    Color tint{0.93f + 0.12f * hf(id, 5), 0.95f + 0.08f * hf(id, 6), 0.9f + 0.12f * hf(id, 7)};
    add(KTree, uint8_t(v), p, y, 2 * PI * hf(id, 1), {scale, sy, scale}, tint);
    take(p, std::min(crown, 3.4f), 0);
    solids.push_back({{p.x, y, p.z}, sp.trunkR * 1.1f * scale, LandscapeSolidKind::Trunk});
    st.trees++; return true;
  }
  bool tryPalm(V2 p, float y, int var, float scale, uint64_t id, bool force, int exclWay, bool key1 = false) {
    float crown = 2.4f * scale;
    if (!force) {
      if (!groundOk(p, 3.2f, exclWay, 1.0f, 0.5f, true)) return false;
      if (w.crossDist(p) < 6.f) return false;
      if (inPortalZone(p)) return false;
      if (w.water.clear(p, 5.f) < 2.5f) return false;
      float bc = w.buildings.clear(p, 4.f); if (bc < 2.2f) return false;
      float s, lat; if (!key1 && k1Local(p, s, lat) && lat < 0 && s > -8 && s < 100) return false;
    } else if (!w.onLand(p) || w.inWater(p) || w.buildings.containing(p) >= 0 || w.roadClear(p, -1) < 0.3f || inPortalZone(p)) return false;
    if (!spacingOk(p, crown, 1)) { st.rejected++; return false; }
    Color tint{0.95f + 0.1f * hf(id, 5), 0.95f + 0.08f * hf(id, 6), 0.93f + 0.1f * hf(id, 7)};
    add(KPalm, uint8_t(var), p, y, 2 * PI * hf(id, 1), {scale, scale * (0.95f + 0.1f * hf(id, 2)), scale}, tint);
    take(p, crown, 1);
    solids.push_back({{p.x, y, p.z}, 0.2f * scale, LandscapeSolidKind::PalmTrunk});
    st.palms++; return true;
  }
  bool tryLamp(V2 p, float y, int kind, float yaw, uint64_t id, int exclWay, bool key1 = false) {
    (void)id; float crossM = key1 ? 1.4f : 3.2f;
    if (!w.onLand(p) || w.inWater(p) || w.parking.containing(p) >= 0) return false;
    if (w.roadClear(p, exclWay) < 0.9f) return false;
    if (w.buildings.clear(p, 2.f) < 0.5f) return false;
    if (w.pathClear(p, 8.f, true) < 0.3f) return false;
    if (w.crossDist(p) < crossM) return false;
    if (!spacingOk(p, 0.2f, 2)) { st.rejected++; return false; }
    (void)key1;
    add(KLamp, uint8_t(kind), p, y, yaw, {1, 1, 1}, {1, 1, 1});
    take(p, 0.25f, 2);
    solids.push_back({{p.x, y, p.z}, 0.22f, LandscapeSolidKind::Lamp});
    st.lamps++; return true;
  }
  bool tryBench(V2 p, float y, float yaw, uint64_t id, int kind) {
    if (!groundOk(p, 1.0f, -1, 0.6f, 0.6f)) return false;
    if (!spacingOk(p, 0.6f, 3)) return false;
    (void)id;
    add(KBench, uint8_t(kind), p, y, yaw, {1, 1, 1}, {1, 1, 1});
    take(p, 0.7f, 3);
    solids.push_back({{p.x, y, p.z}, 0.75f, LandscapeSolidKind::Bench});
    st.benches++; return true;
  }
  bool tryShrub(V2 p, float y, int var, uint64_t id, float scale, int exclWay) {
    if (!groundOk(p, 1.2f, exclWay, 0.5f, 0.6f, true)) return false;
    if (w.crossDist(p) < 5.5f) return false;
    if (!spacingOk(p, 0.8f * scale, 4)) return false;
    add(KShrub, uint8_t(var), p, y, 2 * PI * hf(id, 1), {scale, scale * (0.9f + 0.2f * hf(id, 2)), scale}, {0.93f + 0.12f * hf(id, 5), 0.95f + 0.08f * hf(id, 6), 0.93f + 0.1f * hf(id, 7)});
    take(p, 0.8f * scale, 4); st.shrubs++; return true;
  }
  bool tryBed(V2 p, float y, float yaw, int col, uint64_t id) {
    if (!groundOk(p, 1.0f, -1, 0.4f, 0.6f)) return false;
    if (w.crossDist(p) < 5.5f) return false;
    if (!spacingOk(p, 1.0f, 4)) return false;
    add(KBed, uint8_t(col & 3), p, y, yaw, {1, 1, 1}, {1, 1, 1}); take(p, 1.0f, 4); st.beds++; (void)id; return true;
  }
  void tryTuft(V2 p, float y, int kind, uint64_t id, int exclWay) {
    if (!groundOk(p, 0.8f, exclWay, 0.3f, 0.4f)) return;
    if (w.crossDist(p) < 4.5f) return;
    uint8_t v = uint8_t((kind == 1 ? 3 : 0) + int(hf(id, 9) * 2));
    float s = 0.8f + 0.5f * hf(id, 2);
    add(KTuft, v, p, y, 2 * PI * hf(id, 1), {s, s * (0.85f + 0.4f * hf(id, 4)), s}, {0.95f + 0.1f * hf(id, 5), 0.95f + 0.1f * hf(id, 6), 0.9f + 0.1f * hf(id, 7)});
    st.tufts++;
  }
  // clipped hedge along a polyline; stops at crossings, junction mouths, buildings, parking bays and paths
  void hedgeLine(const std::vector<V2>& pts, int hv, float width, uint64_t id, int exclWay, float maxHeightNearJunction = 9.f) {
    float acc = 0, carry = 0; (void)maxHeightNearJunction;
    for (size_t i = 0; i + 1 < pts.size(); i++) {
      V2 d = pts[i + 1] - pts[i]; float L = len2(d); if (L < 0.2f) continue; d = d * (1 / L);
      float s = carry;
      while (s + 1.0f <= L) {
        V2 c = pts[i] + d * (s + 1.0f);
        bool ok = !carNear(c) && w.onLand(c) && !w.inWater(c) && w.parking.containing(c) < 0 && w.roadClear(c, exclWay) > width * 0.5f + 1.6f && w.buildings.clear(c, 2.f) > 0.45f && w.pathClear(c) > width * 0.5f + 0.1f && w.crossDist(c) > 6.5f;
        if (ok) {
          int v = (hv & ~1) + int(hash32(id, uint64_t(acc * 3)) & 1);
          float y = 0.10f; (void)y;
          add(KHedge, uint8_t(v), c, 0.10f, std::atan2(d.z, d.x), {1, 1, 1}, {0.95f + 0.1f * hf(id, uint64_t(acc)), 0.95f + 0.1f * hf(id, uint64_t(acc) + 1), 0.92f + 0.12f * hf(id, uint64_t(acc) + 2)});
          st.hedgeRuns++;
        }
        s += 1.9f; acc += 1.9f;
      }
      carry = s - L;
    }
  }
};


// ---------------------------------------------------------------- world indexing
void indexWorld(Ctx& c, const MapData& map) {
  Idx& w = c.w;
  for (size_t wi = 0; wi < map.ways.size(); wi++) {
    const Way& way = map.ways[wi];
    std::string k = way.get("pearl");
    if (k == "land" && way.closed) w.land.add(way);
    else if (k == "water" && way.closed) w.water.add(way);
    else if (k == "area" && way.closed) {
      if (way.get("leisure") == "marina") w.water.add(way, 1);
      else if (way.get("amenity") == "parking") w.parking.add(way);
    } else if ((k == "building" || k == "buildingpart") && way.closed) {
      if (tagFloat(way, "pearl:min_height", 0) > 2.5f) continue;
      w.buildings.add(way);
    } else if (k == "road" && isDrivable(way) && !isTunnel(way)) {
      float half = roadHalfWidth(way) + 0.25f;
      uint8_t fl = uint8_t((isBridge(way) ? 1 : 0) | (isOneway(way) ? 2 : 0));
      for (size_t i = 0; i + 1 < way.pts.size(); i++) w.roads.push_back({xz(way.pts[i]), xz(way.pts[i + 1]), half, int(wi), fl});
      if (way.closed && way.pts.size() > 2) w.roads.push_back({xz(way.pts.back()), xz(way.pts.front()), half, int(wi), fl});
      w.roadWays.push_back(int(wi));
    } else if (k == "path") {
      std::string hw = way.get("highway"), fw = way.get("footway");
      if (hw == "steps" || hw == "corridor") continue;
      if (fw == "crossing") {
        for (size_t i = 0; i + 1 < way.pts.size(); i++) {
          V2 a = xz(way.pts[i]), b = xz(way.pts[i + 1]); float l = len2(b - a);
          for (float s = 0; s <= l + 0.01f; s += 3.f) w.crossings.push_back(a + (b - a) * (l > 0 ? s / l : 0));
        }
        continue;
      }
      float half = std::max(0.9f, tagFloat(way, "pearl:width", 2.0f) * 0.5f);
      for (size_t i = 0; i + 1 < way.pts.size(); i++) w.paths.push_back({xz(way.pts[i]), xz(way.pts[i + 1]), half, int(wi), 0});
    } else if (k == "point" && way.get("highway") == "crossing" && !way.pts.empty()) w.crossings.push_back(xz(way.pts[0]));
  }
  w.land.build(); w.water.build(); w.buildings.build(); w.parking.build();
  for (size_t i = 0; i < w.roads.size(); i++) { const Seg& s = w.roads[i]; float m = s.half + 1; w.roadGrid.addBox(int(i), std::min(s.a.x, s.b.x) - m, std::min(s.a.z, s.b.z) - m, std::max(s.a.x, s.b.x) + m, std::max(s.a.z, s.b.z) + m); }
  for (size_t i = 0; i < w.paths.size(); i++) { const Seg& s = w.paths[i]; float m = s.half + 1; w.pathGrid.addBox(int(i), std::min(s.a.x, s.b.x) - m, std::min(s.a.z, s.b.z) - m, std::max(s.a.x, s.b.x) + m, std::max(s.a.z, s.b.z) + m); }
  for (Seg& s : w.paths) { V2 m = (s.a + s.b) * 0.5f; if (w.roadClear(m, -1, 8.f) < 4.6f) s.flags |= 4; }
  for (size_t i = 0; i < w.crossings.size(); i++) w.crossGrid.addBox(int(i), w.crossings[i].x - 0.1f, w.crossings[i].z - 0.1f, w.crossings[i].x + 0.1f, w.crossings[i].z + 0.1f);
  // Street 201 chain, northbound (reverse of the way), anchored at the key 1 camera
  for (const Way& way : map.ways) if (way.id == 256499053 && way.pts.size() > 2) {
    for (size_t i = way.pts.size(); i-- > 0;) c.k1.pts.push_back(xz(way.pts[i]));
    c.k1.arc.push_back(0); for (size_t i = 1; i < c.k1.pts.size(); i++) c.k1.arc.push_back(c.k1.arc.back() + len2(c.k1.pts[i] - c.k1.pts[i - 1]));
    float best = 1e9f; V2 cam{-382.65f, -770.0f};
    for (size_t i = 1; i < c.k1.pts.size(); i++) { V2 cl; float d = distSeg(cam, c.k1.pts[i - 1], c.k1.pts[i], &cl); if (d < best) { best = d; c.k1.sCam = c.k1.arc[i - 1] + len2(cl - c.k1.pts[i - 1]); } }
    c.k1.ok = best < 12;
  }
  // gateway towers (Landmarks): keep tall plants out of the portal and cable-bridge sightline
  c.portalA = {{-1686.f, -302.f}, {-1701.f, -149.f}};
}

// ---------------------------------------------------------------- Street 201 key 1, hand placed
void placeKey1(Ctx& c) {
  if (!c.k1.ok) return;
  const Way* road = nullptr; for (const Way& wy : c.w.map.ways) if (wy.id == 256499053) road = &wy;
  float hw = road ? roadHalfWidth(*road) + 0.25f : 3.35f;
  auto pos = [&](float s, float lat, V2& p, V2& d) { V2 pt, dir; c.k1At(s, pt, dir); d = dir; p = pt + rightOf(dir) * lat; };
  size_t before = c.out.size() + c.solids.size();
  uint64_t id = 201000;
  auto tree = [&](float s, float lat, int fam, float sc) {
    for (float ds : {0.f, 5.f, -5.f, 10.f, -9.f}) { V2 p, d; pos(s + ds, lat, p, d); if (c.tryTree(p, 0.04f, fam, sc, id++, false, -1, true)) return; }
  };
  auto palm = [&](float s, float lat, int var, float sc) {
    for (float ds : {0.f, 2.5f, -2.5f}) { V2 p, d; pos(s + ds, lat, p, d); if (c.tryPalm(p, 0.04f, var, sc, id++, false, -1, true)) return; }
  };
  // right: park lawn, row of date palms, spreading shade trees, black lanterns 18 m apart
  struct PA { float s, lat; int var; float sc; };
  for (PA a : {PA{18, hw + 5.4f, 3, 1.0f}, PA{22.5f, hw + 6.8f, 2, 0.95f}, PA{27, hw + 5.1f, 4, 1.05f}, PA{31.5f, hw + 7.2f, 1, 1.0f}, PA{36, hw + 5.8f, 2, 1.08f}, PA{-9, hw + 7.0f, 3, 0.95f}, PA{58, hw + 5.2f, 3, 1.0f}, PA{63, hw + 6.5f, 2, 0.92f}})
    palm(a.s, a.lat, a.var, a.sc);
  for (PA a : {PA{3, hw + 9.8f, 9, 1.0f}, PA{47, hw + 9.8f, 10, 1.0f}, PA{70, hw + 8.5f, 1, 0.95f}, PA{-20, hw + 9.5f, 0, 1.0f}, PA{12, hw + 17.f, 5, 1.0f}, PA{33, hw + 15.5f, 7, 1.0f}, PA{56, hw + 16.f, 3, 1.0f}, PA{-4, hw + 18.f, 6, 1.05f}, PA{82, hw + 11.f, 2, 0.95f}})
    tree(a.s, a.lat, a.var, a.sc);
  auto lamp = [&](float s, float lat) { for (float ds : {0.f, 2.5f, -2.5f, 5.f}) { V2 p, d; pos(s + ds, lat, p, d); if (c.tryLamp(p, 0.10f, 1, yawOf(d), id++, -1, true)) return; } };
  for (float s : {10.f, 28.f, 46.f, 64.f, 82.f}) lamp(s, hw + 1.6f);
  for (float s : {14.f, 40.f}) { V2 p, d; pos(s, hw + 11.5f, p, d); c.tryBench(p, -0.04f, yawOf(rightOf(d) * -1.f), id++, 0); }
  // left: apartment side, lanterns on the pavement edge, clipped hedges, two small trees behind the camera only
  for (float s : {5.f, 23.f, 41.f, 59.f, 77.f}) lamp(s, -(hw + 1.2f));
  {
    std::vector<V2> hl; for (float s = -26; s <= 78; s += 2) { V2 p, d; pos(s, -(hw + 3.9f), p, d); hl.push_back(p); }
    c.hedgeLine(hl, 0, 0.62f, 2011, -1);
    std::vector<V2> hr; for (float s = -24; s <= 84; s += 2) { V2 p, d; pos(s, hw + 13.5f, p, d); hr.push_back(p); }
    c.hedgeLine(hr, 2, 0.7f, 2012, -1);
  }
  tree(-6, -(hw + 6.0f), 4, 1.0f); tree(-14, -(hw + 6.5f), 7, 0.95f);
  for (float s : {-12.f, 30.f, 52.f}) { V2 p, d; pos(s, -(hw + 5.2f), p, d); c.tryShrub(p, 0.0f, 3, id++, 1.0f, -1); }
  for (int i = 0; i < 14; i++) { V2 p, d; pos(16 + i * 2.4f, hw + 3.6f + 0.5f * hf(id, uint64_t(i)), p, d); c.tryTuft(p, -0.03f, 0, id++, -1); }
  for (int i = 0; i < 5; i++) { V2 p, d; pos(20 + i * 7.f, hw + 2.9f, p, d); c.tryBed(p, -0.02f, yawOf(d), i, id++); }
  c.st.key1Items = c.out.size() + c.solids.size() - before;
}

// ---------------------------------------------------------------- mapped nodes, barriers
void placeMapped(Ctx& c) {
  uint64_t n = 0;
  for (const Way& way : c.w.map.ways) {
    std::string k = way.get("pearl");
    if (k == "tree" && way.pts.size() == 1) {
      V2 p = xz(way.pts[0]); uint64_t id = uint64_t(way.id) * 7 + 1;
      if (way.get("genus") == "palm" || way.get("leaf_type") == "palm" || way.get("species") == "palm") c.tryPalm(p, 0.06f, int(hash32(id) % 6), 0.9f + 0.35f * hf(id, 2), id, true, -1);
      else c.tryTree(p, 0.04f, int(hash32(id) % 9), 0.85f + 0.3f * hf(id, 2), id, true, -1);
    } else if (k == "lamp" && way.pts.size() == 1) { c.tryLamp(xz(way.pts[0]), 0.08f, 0, 0.f, ++n, -1); }
    else if (k == "point" && way.get("amenity") == "bench" && way.pts.size() == 1) c.tryBench(xz(way.pts[0]), 0.0f, 2 * PI * hf(way.id, 3), uint64_t(way.id), int(hash32(uint64_t(way.id)) & 1));
    else if (k == "barrier" && way.get("barrier") == "hedge" && way.pts.size() >= 2) {
      std::vector<V2> pl; for (Vec3 v : way.pts) pl.push_back(xz(v));
      c.hedgeLine(pl, 2, 0.75f, uint64_t(way.id), -1);
    }
  }
}

// ---------------------------------------------------------------- road geometry helpers
struct Walker {
  const Way& way; std::vector<float> arc; float L = 0;
  explicit Walker(const Way& w) : way(w) {
    arc.push_back(0);
    for (size_t i = 1; i < w.pts.size(); i++) arc.push_back(arc.back() + len2(xz(w.pts[i]) - xz(w.pts[i - 1])));
    L = arc.back();
  }
  void at(float s, V2& p, V2& d) const {
    s = std::clamp(s, 0.f, L);
    size_t i = 1; while (i + 1 < arc.size() && arc[i] < s) i++;
    V2 a = xz(way.pts[i - 1]), b = xz(way.pts[i]); float l = arc[i] - arc[i - 1];
    float t = l > 1e-6f ? (s - arc[i - 1]) / l : 0; p = a + (b - a) * t; d = norm2(b - a);
  }
};
// nearest antiparallel one-way carriageway on the left of travel: closest point and the clear gap between the two edges
bool oppositeCarriageway(const Ctx& c, V2 p, V2 dir, int selfWay, V2& q, float& gap, int64_t& otherId) {
  float best = 1e9f; bool found = false; V2 left{dir.z, -dir.x};
  float myHalf = 0;
  for (const Seg& s : c.w.roads) { (void)s; break; }
  c.w.roadGrid.query(p, 38.f, [&](int i) {
    const Seg& s = c.w.roads[size_t(i)];
    if (s.way == selfWay || !(s.flags & 2) || (s.flags & 1)) return;
    V2 sd = norm2(s.b - s.a); if (dot2(sd, dir) > -0.85f) return;
    V2 cl; float d = distSeg(p, s.a, s.b, &cl); V2 v = cl - p;
    if (d < 1.0f || dot2(v, left) < 0.8f * d) return;
    if (d < best) { best = d; q = cl; gap = d - s.half; otherId = c.w.map.ways[size_t(s.way)].id; found = true; }
  });
  (void)myHalf;
  return found;
}
bool inKey1Window(const Ctx& c, V2 p) { float s, lat; return c.k1Local(p, s, lat) && s > -45 && s < 105 && std::fabs(lat) < 45; }
int pickTreeFamily(float r) { int fam; if (r < 0.34f) fam = int(r / 0.34f * 4); else if (r < 0.68f) fam = 4 + int((r - 0.34f) / 0.34f * 3); else fam = 7 + int((r - 0.68f) / 0.32f * 2); return std::clamp(fam, 0, 8); }

void placeMedians(Ctx& c) {
  for (int wi : c.w.roadWays) {
    const Way& way = c.w.map.ways[size_t(wi)];
    if (!isOneway(way) || isBridge(way) || isRoundabout(way) || way.pts.size() < 2 || roadRank(way) > 5) continue;
    std::string hwy = way.get("highway"); if (hwy.size() > 5 && hwy.substr(hwy.size() - 5) == "_link") continue;
    Walker wk(way); if (wk.L < 18) continue;
    float nextPalm = 4 + 6 * hf(way.id, 1), nextLamp = 8 + 12 * hf(way.id, 2), nextTree = 6, nextShrub = 5;
    for (float s = 2; s < wk.L - 2; s += 2.f) {
      V2 p, d; wk.at(s, p, d);
      V2 q; float gap; int64_t oid;
      if (!oppositeCarriageway(c, p, d, wi, q, gap, oid)) continue;
      if (way.id > oid || gap < 1.7f || gap > 26.f) continue;
      if (inKey1Window(c, p)) continue;
      V2 M = (p + q) * 0.5f;
      uint64_t id = uint64_t(way.id) * 131 + uint64_t(s);
      float wdt = std::min(0.8f, gap - 0.9f);
      if (gap <= 12.f && wdt >= 0.6f) {   // clipped hedge down the middle, chained 2 m segments
        std::vector<V2> pl{M - d * 1.0f, M + d * 1.0f};
        int hv = gap < 3.0f ? 0 : 2 + int(hash32(id) % 3 == 0 ? 2 : 0);
        c.hedgeLine(pl, hv, wdt, id, -1);
      }
      if (gap >= 2.4f && s >= nextPalm) { if (c.tryPalm(M, 0.10f, int(hash32(id, 4) % 6), 0.9f + 0.3f * hf(id, 4), id, false, -1)) nextPalm = s + 9.f + 4.f * hf(id, 5); else nextPalm = s + 3.f; }
      if (gap >= 1.6f && s >= nextLamp) { if (c.tryLamp(M, 0.10f, 2, yawOf(d), id, -1)) nextLamp = s + 28.f + 6.f * hf(id, 6); else nextLamp = s + 4.f; }
      if (gap >= 7.f && s >= nextTree) { if (c.tryTree(M, 0.06f, 4 + int(hash32(id, 7) % 3), 0.9f + 0.2f * hf(id, 8), id, false, -1)) nextTree = s + 13.f; else nextTree = s + 3.f; }
      if (gap >= 3.2f && s >= nextShrub) { V2 off = M + rightOf(d) * (0.3f * hf(id, 9) - 0.15f); c.tryShrub(off, 0.10f, hash32(id, 3) % 3 == 0 ? 3 : 0, id, 0.8f + 0.4f * hf(id, 2), -1); nextShrub = s + 6.f + 5.f * hf(id, 11); }
      if (gap >= 2.2f && hf(id, 12) < 0.18f) c.tryTuft(M + rightOf(d) * (0.4f * hf(id, 13) - 0.2f), 0.10f, 0, id, -1);
    }
  }
}

void placeRoundabouts(Ctx& c) {
  for (int wi : c.w.roadWays) {
    const Way& way = c.w.map.ways[size_t(wi)];
    if (!isRoundabout(way) || !way.closed || way.pts.size() < 6 || isBridge(way)) continue;
    V2 ctr{0, 0}; for (Vec3 v : way.pts) ctr = ctr + xz(v); ctr = ctr * (1.f / float(way.pts.size()));
    float R = 0; for (Vec3 v : way.pts) R += len2(xz(v) - ctr); R /= float(way.pts.size());
    float ri = R - roadHalfWidth(way) - 0.6f; if (ri < 2.6f) continue;
    uint64_t id = uint64_t(way.id) * 17;
    int np = int(std::min(9.f, std::floor(2 * PI * ri * 0.55f / 6.5f)));
    for (int i = 0; i < np && ri >= 4.f; i++) { float a = 2 * PI * (float(i) + 0.3f * hf(id, uint64_t(i))) / float(np); c.tryPalm(ctr + V2{std::cos(a), std::sin(a)} * (ri * 0.6f), 0.10f, int(hash32(id, uint64_t(i)) % 6), 0.85f + 0.3f * hf(id, uint64_t(i) + 40), id + uint64_t(i), false, -1); }
    int ns = int(std::min(12.f, std::floor(2 * PI * ri * 0.88f / 3.2f)));
    for (int i = 0; i < ns; i++) { float a = 2 * PI * float(i) / float(ns) + 0.2f; V2 p = ctr + V2{std::cos(a), std::sin(a)} * (ri * 0.88f); if (i % 3 == 0) c.tryShrub(p, 0.10f, 1 + int(i % 2), id + uint64_t(i), 0.9f, -1); else c.tryTuft(p, 0.10f, 0, id + uint64_t(i), -1); }
    if (ri >= 7.f) c.tryTree(ctr, 0.06f, 4 + int(hash32(id) % 3), 1.0f, id, false, -1);
  }
}

void placeRoadside(Ctx& c) {
  for (int wi : c.w.roadWays) {
    const Way& way = c.w.map.ways[size_t(wi)];
    int rank = roadRank(way);
    if (rank < 2 || rank > 7 || isBridge(way) || isTunnel(way) || isRoundabout(way) || way.pts.size() < 2) continue;
    if (rank == 7 && (roadWidth(way) < 5.5f || way.get("service") == "alley")) continue;   // wide service streets (Qanat lanes) get lanterns and a few trees
    std::string hwy = way.get("highway"); if (hwy.size() > 5 && hwy.substr(hwy.size() - 5) == "_link") continue;
    if (way.get("access") == "private" || way.get("service") == "parking_aisle" || way.get("service") == "driveway") continue;
    Walker wk(way); if (wk.L < 16) continue;
    float hw = roadHalfWidth(way) + 0.25f;
    bool one = isOneway(way);
    bool blvd = rank <= 3;
    for (int side = -1; side <= 1; side += 2) {
      float lampStep = blvd ? 27.f : rank == 6 ? 30.f : 24.f;
      float s = (side > 0 ? 6.f : 6.f + lampStep * 0.5f) + 8.f * hf(way.id, uint64_t(side + 5));
      while (s < wk.L - 5) {
        V2 p, d; wk.at(s, p, d);
        V2 q; float gap; int64_t oid; V2 left{d.z, -d.x};
        bool median = side < 0 && one && oppositeCarriageway(c, p, d, wi, q, gap, oid) && gap < 26.f;
        V2 n = (side > 0 ? rightOf(d) : left);
        uint64_t id = uint64_t(way.id) * 977 + uint64_t(s * 3) + uint64_t(side + 2);
        if (!median && !inKey1Window(c, p)) c.tryLamp(p + n * (hw + 0.95f), 0.10f, 1, yawOf(d), id, wi);
        s += lampStep * (0.92f + 0.16f * hf(id, 1));
      }
      float step = blvd ? 10.5f : rank >= 6 ? 15.f : 13.f;
      s = 4.f + step * hf(way.id, uint64_t(side + 9));
      while (s < wk.L - 4) {
        V2 p, d; wk.at(s, p, d);
        V2 q; float gap; int64_t oid; V2 left{d.z, -d.x};
        bool median = side < 0 && one && oppositeCarriageway(c, p, d, wi, q, gap, oid) && gap < 26.f;
        V2 n = (side > 0 ? rightOf(d) : left);
        uint64_t id = uint64_t(way.id) * 1013 + uint64_t(s * 3) + uint64_t(side + 2);
        float r = hf(id, 2);
        if (!median && !inKey1Window(c, p)) {
          float off = hw + (blvd ? 3.4f : 2.7f) + 0.8f * hf(id, 3);
          V2 tp = p + n * off;
          if (blvd) { if (r < 0.78f) c.tryPalm(tp, 0.10f, int(hash32(id, 4) % 6), 0.9f + 0.3f * hf(id, 5), id, false, wi); }
          else if (r < (rank == 7 ? 0.34f : 0.62f)) c.tryTree(tp, 0.10f, pickTreeFamily(hf(id, 6)), 0.85f + 0.3f * hf(id, 7), id, false, wi);
          else if (r < 0.74f) c.tryPalm(tp, 0.10f, int(hash32(id, 4) % 6), 0.9f + 0.3f * hf(id, 5), id, false, wi);
          else if (r < 0.84f) c.tryShrub(p + n * (hw + 1.9f), 0.10f, hash32(id, 8) % 3 == 0 ? 3 : 0, id, 0.9f + 0.3f * hf(id, 9), wi);
          if (hf(id, 10) < 0.22f) c.tryTuft(p + n * (hw + 1.5f + hf(id, 11)), 0.10f, 0, id, wi);
        }
        s += step * (0.75f + 0.5f * hf(id, 12));
      }
    }
  }
}

// ---------------------------------------------------------------- parks, gardens, lawns, woods, flower beds
void placeAreas(Ctx& c) {
  PolyIndex green;
  struct A { const Way* w; int type; };   // 0 park 1 garden 2 grass 3 wood 4 flowerbed 5 scrub
  std::vector<A> as;
  for (const Way& way : c.w.map.ways) {
    if (way.get("pearl") != "area" || !way.closed || way.pts.size() < 3) continue;
    std::string le = way.get("leisure"), lu = way.get("landuse"), na = way.get("natural");
    int t = le == "park" ? 0 : le == "garden" ? 1 : (lu == "grass" || lu == "recreation_ground" || lu == "village_green") ? 2 : na == "wood" ? 3 : lu == "flowerbed" ? 4 : na == "scrub" ? 5 : -1;
    if (t < 0) continue;
    as.push_back({&way, t}); green.add(way, t);
  }
  green.build();
  for (size_t ai = 0; ai < as.size(); ai++) {
    const Way& way = *as[ai].w; int type = as[ai].type; const Poly& poly = green.polys[ai];
    float area = poly.area; if (area < 25 || area > 90000) continue;
    uint64_t id = uint64_t(way.id);
    bool k1near = false; for (const V2& v : poly.p) if (inKey1Window(c, v)) { k1near = true; break; }
    if (type == 4) {
      for (float x = poly.x0 + 0.8f; x < poly.x1; x += 2.1f) for (float z = poly.z0 + 0.6f; z < poly.z1; z += 1.1f) {
        V2 p{x + 0.3f * (hf(id, uq(x * 7 + z)) - 0.5f), z}; if (inRing(poly.p, p) && green.edgeDist(p, 1.0f) > 0.5f) c.tryBed(p, -0.02f, 0.f, int(hash32(id) & 3), id + uq(x * 3 + z));
      }
      continue;
    }
    float sp = type == 0 ? 11.5f : type == 1 ? 9.f : type == 2 ? 15.f : type == 3 ? 6.2f : 4.0f;
    float prob = type == 0 ? 0.72f : type == 1 ? 0.55f : type == 2 ? 0.32f : type == 3 ? 0.85f : 0.8f;
    if (type == 5) { for (float x = poly.x0; x < poly.x1; x += 3.4f) for (float z = poly.z0; z < poly.z1; z += 3.4f) { V2 p{x + 1.6f * hf(id, uq(x * 13 + z)), z + 1.6f * hf(id, uq(x + z * 29))}; if (hf(id, uq(x * 5 + z * 3)) < 0.6f && inRing(poly.p, p)) c.tryShrub(p, -0.04f, 0, id + uq(x + z), 0.8f + 0.4f * hf(id, uq(x + 2 * z)), -1); } continue; }
    for (float x = poly.x0 + sp * 0.4f; x < poly.x1; x += sp) for (float z = poly.z0 + sp * 0.4f; z < poly.z1; z += sp) {
      uint64_t pid = id * 31 + uq(x * 0.37f) * 977 + uq(z * 0.37f);
      if (hf(pid, 1) > prob) continue;
      V2 p{x + (hf(pid, 2) - 0.5f) * sp * 0.8f, z + (hf(pid, 3) - 0.5f) * sp * 0.8f};
      if (!inRing(poly.p, p) || green.edgeDist(p, 1.4f) < 1.2f) continue;
      float r = hf(pid, 4);
      if (r < (type == 1 ? 0.34f : 0.28f)) c.tryPalm(p, -0.04f, int(hash32(pid) % 6), 0.9f + 0.3f * hf(pid, 5), pid, false, -1);
      else if (!k1near || true) c.tryTree(p, -0.04f, pickTreeFamily(hf(pid, 6)), 0.85f + 0.35f * hf(pid, 7), pid, false, -1);
      if (hf(pid, 8) < 0.35f) c.tryTuft(p + V2{1.4f, 0.8f}, -0.04f, 1, pid, -1);
    }
    // foundation planting and clipped edge hedges
    size_t n = poly.p.size();
    for (size_t i = 0; i < n; i++) {
      V2 a = poly.p[i], b = poly.p[(i + 1) % n]; float L = len2(b - a); if (L < 5.f) continue;
      V2 d = (b - a) * (1 / L), nrm = rightOf(d), mid = (a + b) * 0.5f;
      if (!inRing(poly.p, mid + nrm * 0.6f)) nrm = nrm * -1.f;
      if (!inRing(poly.p, mid + nrm * 0.6f)) continue;
      float rc = c.w.roadClear(mid, -1, 7.f), bc = c.w.buildings.clear(mid, 6.f);
      uint64_t eid = id * 53 + i;
      if (rc > 0.3f && rc < 5.5f && hf(id, 77) < 0.40f && type <= 1) c.hedgeLine({a + nrm * 0.6f, b + nrm * 0.6f}, hf(id, 78) < 0.5f ? 0 : 2, 0.62f, eid, -1);
      else if (bc > 0.f && bc < 4.f && type <= 1) for (float s = 2.f; s < L - 1.f; s += 4.5f + 3 * hf(eid, uint64_t(s))) { uint64_t sid = eid * 7 + uint64_t(s); c.tryShrub(a + d * s + nrm * 1.2f, -0.02f, hf(sid, 1) < 0.4f ? 3 : int(hash32(sid) % 3), sid, 0.9f + 0.3f * hf(sid, 2), -1); }
      else if (hf(eid, 5) < 0.25f) c.tryTuft(a + d * (L * 0.5f) + nrm * 0.8f, -0.03f, 0, eid, -1);
    }
  }
  // path furniture: lanterns and benches along paths that run through green areas or are pedestrian promenades
  for (const Way& way : c.w.map.ways) {
    if (way.get("pearl") != "path" || way.pts.size() < 2) continue;
    std::string hw = way.get("highway");
    if (hw != "pedestrian" && hw != "footway" && hw != "path" && hw != "cycleway") continue;
    if (way.get("footway") == "crossing" || way.get("bridge") == "yes") continue;
    Walker wk(way); if (wk.L < 24) continue;
    V2 mp, md; wk.at(wk.L * 0.5f, mp, md);
    bool in = green.containing(mp) >= 0 || hw == "pedestrian";
    if (!in) continue;
    float half = std::max(0.9f, tagFloat(way, "pearl:width", 2.0f) * 0.5f);
    float s = 6.f + 20.f * hf(way.id, 1); int side = 1;
    while (s < wk.L - 3) {
      V2 p, d; wk.at(s, p, d); uint64_t id = uint64_t(way.id) * 41 + uint64_t(s);
      if (!inKey1Window(c, p)) c.tryLamp(p + rightOf(d) * float(side) * (half + 0.9f), -0.01f, 0, yawOf(d), id, -1);
      side = -side; s += 26.f + 8.f * hf(id, 2);
    }
    s = 15.f + 30.f * hf(way.id, 3);
    while (s < wk.L - 3) {
      V2 p, d; wk.at(s, p, d); uint64_t id = uint64_t(way.id) * 43 + uint64_t(s);
      if (hf(id, 4) < 0.6f && !inKey1Window(c, p)) { int sd = hf(id, 5) < 0.5f ? 1 : -1; V2 bp = p + rightOf(d) * float(sd) * (half + 0.85f); c.tryBench(bp, -0.01f, yawOf(rightOf(d) * float(-sd)), id, int(hash32(id) % 5 == 0)); }
      s += 62.f + 20.f * hf(id, 6);
    }
  }
}

// ---------------------------------------------------------------- templates and instances
void buildKit(Scene& sc, Kit& k) {
  for (int v = 0; v < Kit::kTreeV; v++) { k.treeSpec[v] = familySpec(v); for (int l = 0; l < 3; l++) k.tree[v][l] = sc.add(makeTree(k.treeSpec[v], l)); }
  for (int v = 0; v < Kit::kPalmV; v++) { k.palmSpec[v] = palmSpecOf(v); for (int l = 0; l < 3; l++) k.palm[v][l] = sc.add(makePalm(k.palmSpec[v], l)); }
  for (int v = 0; v < Kit::kHedgeV; v++) for (int l = 0; l < 2; l++) k.hedge[v][l] = sc.add(makeHedge(2.0f, k.hedgeH[v], 0.60f + 0.06f * float(v / 2) + 0.03f * float(v % 2), 900 + uint64_t(v), l));
  for (int v = 0; v < Kit::kShrubV; v++) for (int l = 0; l < 2; l++) k.shrub[v][l] = sc.add(makeShrub(v / 2, uint64_t(v % 2) + 1, l));
  for (int v = 0; v < Kit::kBedV; v++) for (int l = 0; l < 2; l++) k.bed[v][l] = sc.add(makeBed(v, 7 + uint64_t(v), l));
  k.tuft[0] = sc.add(makeTuft(0, 1)); k.tuft[1] = sc.add(makeTuft(2, 2)); k.tuft[2] = sc.add(makeTuft(0, 5)); k.tuft[3] = sc.add(makeTuft(1, 1)); k.tuft[4] = sc.add(makeTuft(1, 2));
  for (int kd = 0; kd < 3; kd++) for (int l = 0; l < 2; l++) k.lamp[kd][l] = sc.add(makeLantern(kd, l));
  for (int v = 0; v < 2; v++) k.bench[v] = sc.add(makeBench(v));
}

void thin(Ctx& c) {
  // keep the instance budget: every placement costs 1..3 instances; shed the least important decoration first (deterministic)
  const long cap = 61500;
  static const int mult[8] = {3, 3, 2, 2, 2, 1, 2, 1};
  long total = 0; for (const Plc& p : c.out) total += mult[p.kind];
  if (total <= cap) return;
  for (Kind kind : {KTuft, KHedge, KShrub, KBed}) {
    for (int pass = 0; pass < 3 && total > cap; pass++) {
      std::vector<Plc> keep; keep.reserve(c.out.size()); size_t seen = 0;
      for (const Plc& p : c.out) {
        if (p.kind == kind && ++seen > 400 && hash32(uint64_t(std::fabs(p.p.x) * 10) + 977 * uint64_t(std::fabs(p.p.z) * 10), pass) % 4 == 0 && total > cap) { total -= mult[kind]; continue; }
        keep.push_back(p);
      }
      c.out.swap(keep);
    }
  }
}

void emit(Ctx& c, Scene& sc) {
  thin(c);
  const Kit& k = c.kit;
  auto inst = [&](uint32_t mesh, const Plc& p, Vec3 scale, float nearD, float farD) {
    Instance i; i.mesh = mesh; i.p = p.p; i.yaw = p.yaw; i.scale = scale; i.tint = p.tint; i.nearD = nearD; i.farD = farD; sc.objects.push_back(i);
  };
  struct Cell { Mesh m; V2 centre; };
  std::unordered_map<int64_t, Cell> chunks; const float cs = 150.f;
  for (const Plc& p : c.out) {
    switch (p.kind) {
      case KTree: {
        inst(k.tree[p.variant][0], p, p.scale, 0, 58); inst(k.tree[p.variant][1], p, p.scale, 52, 195); inst(k.tree[p.variant][2], p, p.scale, 185, 730);
        int ix = int(std::floor(p.p.x / cs)), iz = int(std::floor(p.p.z / cs)); int64_t key = (int64_t(ix) + 10000) * 100003 + iz;
        Cell& cell = chunks[key]; cell.centre = {(float(ix) + 0.5f) * cs, (float(iz) + 0.5f) * cs};
        const TreeSpec& s = k.treeSpec[p.variant];
        appendFarTree(cell.m, {p.p.x - cell.centre.x, p.p.y, p.p.z - cell.centre.z}, s.crownR * p.scale.x, s.crownH * p.scale.y, s.trunkH * p.scale.y, p.yaw, {p.tint.x * s.tintR, p.tint.y * s.tintG, p.tint.z * s.tintB}, s.leaf);
        break;
      }
      case KPalm: {
        inst(k.palm[p.variant][0], p, p.scale, 0, 52); inst(k.palm[p.variant][1], p, p.scale, 46, 175); inst(k.palm[p.variant][2], p, p.scale, 165, 680);
        int ix = int(std::floor(p.p.x / cs)), iz = int(std::floor(p.p.z / cs)); int64_t key = (int64_t(ix) + 10000) * 100003 + iz;
        Cell& cell = chunks[key]; cell.centre = {(float(ix) + 0.5f) * cs, (float(iz) + 0.5f) * cs};
        appendFarPalm(cell.m, {p.p.x - cell.centre.x, p.p.y, p.p.z - cell.centre.z}, k.palmSpec[p.variant].height * p.scale.y, p.yaw, p.tint);
        break;
      }
      case KHedge: inst(k.hedge[p.variant][0], p, p.scale, 0, 46); inst(k.hedge[p.variant][1], p, p.scale, 40, 420); break;
      case KShrub: inst(k.shrub[p.variant][0], p, p.scale, 0, 40); inst(k.shrub[p.variant][1], p, p.scale, 34, 280); break;
      case KBed: inst(k.bed[p.variant][0], p, p.scale, 0, 34); inst(k.bed[p.variant][1], p, p.scale, 30, 210); break;
      case KTuft: inst(k.tuft[p.variant], p, p.scale, 0, 85); break;
      case KLamp: inst(k.lamp[p.variant][0], p, p.scale, 0, 72); inst(k.lamp[p.variant][1], p, p.scale, 66, 400); break;
      case KBench: inst(k.bench[p.variant], p, p.scale, 0, 140); break;
    }
  }
  for (auto& kv : chunks) {
    Cell& cell = kv.second; if (cell.m.i.empty()) continue;
    uint32_t id = sc.add(std::move(cell.m)); Instance i; i.mesh = id; i.p = {cell.centre.x, 0, cell.centre.z}; i.nearD = 640; i.farD = 6500; sc.objects.push_back(i); c.st.chunkMeshes++;
  }
}

LandscapeStats g_stats;
std::vector<LandscapeSolid> g_solids;
}  // namespace

void landscapeAvoid(const std::vector<Vec3>& carCentres) { g_avoid = carCentres; }

const std::vector<LandscapeSolid>& landscapeSolids() { return g_solids; }
const LandscapeStats& landscapeStats() { return g_stats; }

void buildLandscape(Scene& scene, const MapData& map) {
  auto ctx = std::make_unique<Ctx>(map);
  Ctx& c = *ctx;
  size_t m0 = scene.meshes.size(), o0 = scene.objects.size();
  indexWorld(c, map);
  c.loadAvoid();
  buildKit(scene, c.kit);
  placeKey1(c);
  placeMapped(c);
  placeMedians(c);
  placeRoundabouts(c);
  placeRoadside(c);
  placeAreas(c);
  emit(c, scene);
  LandscapeStats st = c.st;
  st.meshes = scene.meshes.size() - m0; st.instances = scene.objects.size() - o0;
  for (size_t i = m0; i < scene.meshes.size(); i++) { st.vertices += scene.meshes[i].v.size(); st.triangles += scene.meshes[i].i.size() / 3; st.meshBytes += scene.meshes[i].v.size() * sizeof(Vertex) + scene.meshes[i].i.size() * 4; }
  g_stats = st; g_solids = std::move(c.solids); g_avoid.clear();
}
}  // namespace pearl
