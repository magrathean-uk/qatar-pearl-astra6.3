// Landscape placement: turns the map into plant, lamp and bench instances. See docs/Landscape.md.
#include "Landscape.hpp"
#include "LandscapeKit.hpp"
#include "LandscapePack.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "Street110.hpp"
#include "MarsaForecourt.hpp"
#include "World.hpp"
#include "AbrajLandscape.hpp"
#include "GatewayPoles.hpp"
#include "IsolaGarden.hpp"
#include "MalazLanterns.hpp"
#include "VergeTrees.hpp"
#include "ParkGrade.hpp"
#include "VeneziaPosts.hpp"
#include "VeneziaGatehouses.hpp"
#include "WestGarden.hpp"
#include "RegisDrive.hpp"
#include "VergeClear.hpp"
#include "MedinaBowls.hpp"
#include "DriveLamp.hpp"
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
  // Clearance from every stretch of one way: the far side of a bend, a hairpin or a loop that passes its own start.
  float ownClear(V2 p, int way, float r = 12.f) const {
    float best = r;
    roadGrid.query(p, r, [&](int i) { const Seg& s = roads[size_t(i)]; if (s.way == way) best = std::min(best, distSeg(p, s.a, s.b) - s.half); });
    return best;
  }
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
vergeclear::Stats g_vc;      // lane clearance counters (VergeClear.hpp)
struct Taken { V2 p; float r; uint8_t kind; };   // 0 tree 1 palm 2 lamp 3 bench 4 shrub-ish (low)

enum Kind : uint8_t { KTree, KPalm, KHedge, KShrub, KBed, KTuft, KLamp, KBench, KAbraj };
struct Plc {
  Kind kind; uint8_t variant; Vec3 p; float yaw; Vec3 scale; Color tint; float roll = 0;
  float detail = 1; // scale the two crown LOD transitions, keeping the far chunk handover
};

struct Kit {
  static constexpr int kTreeV = 14, kPalmV = 7, kHedgeV = 6, kShrubV = 8, kBedV = 4, kTuftV = 5, kLampV = 5;
  static constexpr int kMalazLamp = kLampV;  // private surveyed variant, added only on the causeway map
  static constexpr int kSlipStandard = kLampV + 1;  // Pearl Boulevard slip standard (BoulevardStandard.hpp), every map
  uint32_t tree[kTreeV][3], palm[kPalmV][3], hedge[kHedgeV][2], shrub[kShrubV][2], bed[kBedV][2], tuft[kTuftV], lamp[kLampV + 2][2], bench[2];
  TreeSpec treeSpec[kTreeV]; PalmSpec palmSpec[kPalmV];
  float hedgeH[kHedgeV] = {0.75f, 0.75f, 1.1f, 1.1f, 1.5f, 1.5f};
  // Abraj entrance (AbrajLandscape.hpp): 0,1 waist-high box hedge, 2,3 cone topiary, 4..6 flower ribbon, 7 dressed lamp, 8 low island hedge,
  // 9..12 measured gateway poles (GatewayPoles.hpp kinds 0..3)
  static constexpr int firstPole = 9, kAbV = 13;
  uint32_t ab[kAbV][2];
};
TreeSpec familySpec(int v) {
  TreeSpec s; s.seed = 100 + uint64_t(v) * 77;
  if (v < 4) { s.trunkH = 2.9f + 0.25f * v; s.trunkR = 0.27f; s.crownR = 5.1f + 0.3f * float(v % 2); s.crownH = 4.5f; s.lean = 0.2f; s.asym = 0.55f; s.cards = 470; s.cardSize = 2.0f; s.leaf = Leaf::Ficus; s.tintR = 0.80f; s.tintG = 0.93f; s.tintB = 0.64f; }
  else if (v < 7) { s.trunkH = 2.0f + 0.2f * float(v - 4); s.trunkR = 0.23f; s.crownR = 3.5f + 0.2f * float(v - 4); s.crownH = 3.9f; s.lean = 0.18f; s.asym = 0.28f; s.cards = 390; s.cardSize = 1.7f; s.leaf = Leaf::Ficus; s.tintR = 0.66f; s.tintG = 0.84f; s.tintB = 0.52f; }
  else if (v < 9) { s.trunkH = 1.8f + 0.3f * float(v - 7); s.trunkR = 0.19f; s.crownR = 3.1f + 0.3f * float(v - 7); s.crownH = 3.3f; s.lean = 0.45f; s.asym = 0.5f; s.cards = 360; s.cardSize = 1.6f; s.leaf = Leaf::Sidra; s.tintR = 0.88f; s.tintG = 0.93f; s.tintB = 0.74f; }
  else if (v == 11) { s.trunkH = 2.4f; s.trunkR = 0.13f; s.crownR = 2.3f; s.crownH = 4.0f; s.lean = 0.12f; s.asym = 0.55f; s.cards = 230; s.cardSize = 1.2f; s.leaf = Leaf::Ficus; s.tiers = 2; s.tintR = 0.70f; s.tintG = 0.86f; s.tintB = 0.50f; }   // pruned small park tree, crown lifted on a clear trunk (Q_0870)
  else if (v == 12) { s.trunkH = 2.7f; s.trunkR = 0.17f; s.crownR = 3.0f; s.crownH = 4.7f; s.lean = 0.16f; s.asym = 0.7f; s.cards = 270; s.cardSize = 1.4f; s.leaf = Leaf::Sidra; s.tiers = 2; s.tintR = 0.74f; s.tintG = 0.88f; s.tintB = 0.56f; }   // medium irregular, two levels on a clear trunk
  else if (v == 13) { s.trunkH = 2.3f; s.trunkR = 0.15f; s.crownR = 2.6f; s.crownH = 3.9f; s.lean = 0.07f; s.asym = 0.22f; s.cards = 300; s.cardSize = 1.45f; s.leaf = Leaf::Ficus; s.tiers = 2; s.tintR = 0.70f; s.tintG = 0.86f; s.tintB = 0.55f; }   // slender street tree in a pavement pit (Corso Venezia)
  else { s.trunkH = 3.9f + 0.4f * float(v - 9); s.trunkR = 0.33f; s.crownR = 6.2f + 0.5f * float(v - 9); s.crownH = 5.4f; s.lean = 0.28f; s.asym = 0.62f; s.cards = 540; s.cardSize = 2.1f; s.leaf = Leaf::Ficus; s.tintR = 0.78f; s.tintG = 0.92f; s.tintB = 0.60f; }
  return s;
}
PalmSpec palmSpecOf(int v) {
  if (v == 6) {   // Street 201 third stem: fan stock with its own crown draw and bend; buildKit limewashes the foot (VergeTrees.hpp)
    PalmSpec s; s.height = 9.6f; s.baseR = 0.21f + 0.012f * 9.6f; s.bend = 0.55f; s.fronds = 34; s.frondLen = 3.3f + 0.045f * 9.6f; s.seed = 688;
    return s;
  }
  static const float H[6] = {5.2f, 7.4f, 9.6f, 11.6f, 8.4f, 6.4f};
  PalmSpec s; s.height = H[v]; s.baseR = 0.21f + 0.012f * H[v]; s.bend = 0.25f + 0.07f * float(v % 4) * H[v] * 0.15f; s.fronds = 34; s.frondLen = 3.3f + 0.045f * H[v]; s.seed = 500 + uint64_t(v) * 31;
  return s;
}

struct Ctx {
  Idx w; Kit kit; std::vector<Plc> out; std::vector<Taken> taken; Grid takenGrid{12};
  std::vector<LandscapeSolid> solids; LandscapeStats st;
  std::vector<V2> portalA;   // portal sightline capsule (Landmarks owns the towers and cable bridge)
  std::vector<std::pair<V2, V2>> gewan, crest201;   // Gewan deck and ramps (arches, cables); Street 201 crest centrelines
  bool gwPalm = false;       // true while the gateway palm groups beside the towers are placed
  bool abrajOwn = false;     // true while placeAbraj sites the raised entrance planting on its measured sections
  std::vector<Seg> bedSegs;  // centrelines of the raised Abraj carriageways (generic placement keeps out)
  bool abrajZone(V2 p) const {
    if (abrajOwn || p.x < abrajscape::x0 || p.x > abrajscape::x1) return false;
    for (const Seg& s : bedSegs) if (distSeg(p, s.a, s.b) < s.half + 6.5f) return true;
    return false;
  }
  // Key 2 gateway approach (Al Safliya, Street 100, Pearl Boulevard west of the towers): open, low, formal planting only
  static bool gateway(V2 p) { return p.x > -2260 && p.x < -1620 && p.z > -440 && p.z < -110; }
  float gewanDist(V2 p) const { float b = 1e9f; for (const auto& s : gewan) b = std::min(b, distSeg(p, s.first, s.second)); return b; }
  // arrival and departure views to both tower bases stay open (video 03 e3188..e3208)
  static bool inSightline(V2 p) {
    static const V2 cam[3] = {{-2050, -309}, {-1992.8f, -272.5f}, {-2140, -330}}, tw[2] = {{-1686, -302}, {-1701, -149}};
    for (V2 a : cam) for (V2 b : tw) if (distSeg(p, a, b) < 10.f) return true;
    return false;
  }
  // right of Street 201 beside private gate 9476461845: reserved for the guardhouses
  static bool gateReserve(V2 p) { V2 G{-280.66f, -967.92f}, d{0.607f, -0.795f}; float s = dot2(p - G, d), lat = dot2(p - G, rightOf(d)); return s > -18 && s < 5 && lat > 1.2f && lat < 15; }
  static bool nearHydrant(V2 p) { return len2(p - V2{-377.8f, -810.7f}) < 3.2f || len2(p - V2{-318.6f, -917.f}) < 3.2f; }
  // Street 201 over the Qanat: pavement follows the surveyed crest; the west verge is a parapet wall while raised (Roads)
  float crestLift(V2 p, bool* wall = nullptr) const {
    if (wall) *wall = false;
    if (p.z > -793.f || p.z < -921.f || crest201.empty()) return 0;
    float best = 1e9f; V2 cl{}, dir{};
    for (const auto& s : crest201) { V2 c; float d = distSeg(p, s.first, s.second, &c); if (d < best) { best = d; cl = c; dir = norm2(s.second - s.first); } }
    float h = qanatCrest(p.z);
    if (best > 5.8f || h < 0.02f) return 0;
    if (wall && h > 0.12f && p.x < cl.x - 0.3f) *wall = true;
    (void)dir; return h;
  }
  struct Frame1 { std::vector<V2> pts; std::vector<float> arc; float sCam = 0; bool ok = false; } k1;
  const bool lions, hasMalaz, regisOn;
  int replacedLamps = 0;
  explicit Ctx(const MapData& m) : w(m), lions(venezia::present(m)), hasMalaz(malazlamps::present(m)), regisOn(regis::matches(m)) {}
  // The raised St Regis drive is one surface with flares wider than the mapped lanes (RegisDrive.hpp).
  bool onRegis(V2 p, float margin) const { return regisOn && regis::contains({p.x, 0, p.z}, margin); }
  // Generic placement offsets from one segment; refuse a point that lands in another stretch of the same way.
  bool ownOk(V2 p, int way, float m) const { if (way < 0 || w.ownClear(p, way) >= m) return true; ++g_vc.ownWay; return false; }
  // Low canopy of each LOD0 template: farthest horizontal reach per bearing bin and height band, local metres.
  struct Reach { static constexpr int A = 32, B = 12; static constexpr float band = 0.5f; float r[A][B] = {}; };
  std::vector<Reach> treeReach, palmReach;
  bool canopyClear(const Reach& R, V2 p, float yaw, float sxz, float sy) const {
    float cy = std::cos(yaw), sn = std::sin(yaw);
    for (int a = 0; a < Reach::A; a++) {
      float rr = 0;
      for (int b = 0; b < Reach::B; b++) if (float(b) * Reach::band * sy < vergeclear::kLowCanopy) rr = std::max(rr, R.r[a][b]);
      if (rr <= 0) continue;
      for (float e : {0.f, 1.f}) {
        float th = 2 * PI * (float(a) + e) / Reach::A, lx = std::cos(th) * rr * sxz, lz = std::sin(th) * rr * sxz;
        V2 q = p + V2{lx * cy - lz * sn, lx * sn + lz * cy};   // contract rigid yaw
        if (w.roadClearAny(q, 1.f) < 0.f || onRegis(q, 0.f)) return false;
      }
    }
    return true;
  }
  // Keep low foliage and trunks out of every carriageway: turn the template first (lean and crown asymmetry),
  // then use a crown-lifted street family for trees, then trim the size a little. False when nothing fits.
  bool fitCanopy(bool tree, int& v, V2 p, float& yaw, float& sc, float& sy) const {
    const auto& tab = tree ? treeReach : palmReach;
    if (tab.empty()) return true;
    auto turn = [&](int f, float s, float syy) {
      for (int k = 0; k < 8; k++) { float yw = yaw + float(k) * PI / 4; if (canopyClear(tab[size_t(f)], p, yw, s, syy)) { yaw = yw; return k; } }
      return -1;
    };
    int k = turn(v, sc, sy);
    if (k >= 0) { if (k > 0) ++g_vc.turned; return true; }
    if (tree) for (int f : {13, 11, 12}) if (f != v && turn(f, sc, sy) >= 0) { v = f; ++g_vc.swapped; return true; }
    for (float m : {0.85f, 0.7f}) if (turn(v, sc * m, sy * m) >= 0) { sc *= m; sy *= m; ++g_vc.trimmed; return true; }
    ++g_vc.canopy; return false;
  }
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

  void add(Kind k, uint8_t var, V2 p, float y, float yaw, Vec3 sc, Color tint) { out.push_back({k, var, {p.x, y + crestLift(p), p.z}, yaw, sc, tint}); }
  bool zoneBlocked(V2 p) const {
    bool wall = false; crestLift(p, &wall);
    if (onRegis(p, 0.6f)) { ++g_vc.regisDeck; return true; }
    return wall || gateReserve(p) || nearHydrant(p) || abrajZone(p);
  }
  // Q_0935..0945: keep the near leaf and the open apron in front free
  // of trunks, their fallback palms and the orange roadside shrub.
  bool nearVeneziaLeaf(V2 p) const {
    return lions && distSeg(p, xz(venezia::posts[0]), xz(venezia::lowPiers[0])) < 5.f;
  }

  // ---- trees and palms ----
  // Street 100 past the towers (Q_12856..Q_12864): the forecourt lawns either side carry date palms, not round shade trees
  static bool palmLawn(V2 p) { return p.x > -1620 && p.x < -1480 && p.z > -275 && p.z < -140; }
  bool tryTree(V2 p, float y, int fam, float scale, uint64_t id, bool force, int exclWay, bool key1 = false) {
    if (palmLawn(p)) return tryPalm(p, y, 2 + int(hash32(id, 41) % 3), 0.9f + 0.2f * hf(id, 42), id, force, exclWay, key1);
    int v = fam; const TreeSpec* sp = &kit.treeSpec[v];
    float crown = sp->crownR * scale;
    if (gateway(p) || gewanDist(p) < 22.f || zoneBlocked(p)) return false;   // no screen trees on the gateway approach, none through arches or cables
    float bc = force ? 1e9f : w.buildings.clear(p, crown + 2.0f);
    if (!force) {
      if (!groundOk(p, 4.6f, exclWay, 1.4f, 0.55f, true) || !ownOk(p, exclWay, 1.2f)) return false;
      if (w.crossDist(p) < 7.5f) return false;
      if (inPortalZone(p)) return false;
      if (w.water.clear(p, 7.f) < 5.5f) return false;
      float s, lat; if (!key1 && k1Local(p, s, lat) && lat < 0 && s > -8 && s < 100) return false;   // keep the blue palazzo clear
    } else if (!w.onLand(p) || w.inWater(p) || w.buildings.containing(p) >= 0 || w.roadClear(p, -1) < 0.3f || inPortalZone(p)) return false;
    if (bc < crown + 0.5f) { float lim = (bc - 0.5f) / sp->crownR; if (lim < 0.55f) return false; scale = std::min(scale, lim); crown = sp->crownR * scale; }
    float yaw = 2 * PI * hf(id, 1), sy = scale * (0.92f + 0.16f * hf(id, 3));
    if (!fitCanopy(true, v, p, yaw, scale, sy)) return false;
    sp = &kit.treeSpec[v]; crown = sp->crownR * scale;
    if (!spacingOk(p, std::min(crown, 3.4f), 0)) { st.rejected++; return false; }
    Color tint{0.93f + 0.12f * hf(id, 5), 0.95f + 0.08f * hf(id, 6), 0.9f + 0.12f * hf(id, 7)};
    add(KTree, uint8_t(v), p, y, yaw, {scale, sy, scale}, tint);
    take(p, std::min(crown, 3.4f), 0);
    solids.push_back({{p.x, y, p.z}, sp->trunkR * 1.1f * scale, LandscapeSolidKind::Trunk});
    st.trees++; return true;
  }
  bool tryPalm(V2 p, float y, int var, float scale, uint64_t id, bool force, int exclWay, bool key1 = false) {
    float crown = 2.4f * scale;
    if ((gateway(p) && !abrajOwn && (!gwPalm || inSightline(p))) || gewanDist(p) < 16.f || zoneBlocked(p)) return false;
    if (!force) {
      if (!groundOk(p, 3.2f, exclWay, 1.0f, 0.5f, true) || !ownOk(p, exclWay, 1.2f)) return false;
      if (w.crossDist(p) < 6.f) return false;
      if (inPortalZone(p)) return false;
      if (w.water.clear(p, 5.f) < 2.5f) return false;
      float bc = w.buildings.clear(p, 4.f); if (bc < 2.2f) return false;
      float s, lat; if (!key1 && k1Local(p, s, lat) && lat < 0 && s > -8 && s < 100) return false;
    } else if (!w.onLand(p) || w.inWater(p) || w.buildings.containing(p) >= 0 || w.roadClear(p, -1) < 0.3f || inPortalZone(p)) return false;
    float yaw = 2 * PI * hf(id, 1), sy = scale * (0.95f + 0.1f * hf(id, 2));
    if (!fitCanopy(false, var, p, yaw, scale, sy)) return false;
    crown = 2.4f * scale;
    if (!spacingOk(p, crown, 1)) { st.rejected++; return false; }
    Color tint{0.95f + 0.1f * hf(id, 5), 0.95f + 0.08f * hf(id, 6), 0.93f + 0.1f * hf(id, 7)};
    add(KPalm, uint8_t(var), p, y, yaw, {scale, sy, scale}, tint);
    take(p, crown, 1);
    solids.push_back({{p.x, y, p.z}, 0.2f * scale, LandscapeSolidKind::PalmTrunk});
    st.palms++; return true;
  }
  bool tryLamp(V2 p, float y, int kind, float yaw, uint64_t id, int exclWay, bool key1 = false) {
    (void)id; float crossM = key1 ? 1.4f : 3.2f;
    if (zoneBlocked(p) || (gateway(p) && kind == 1)) return false;
    // Only the measured seats have a verified road deck above the sea.
    const bool surveyed = kind == Kit::kMalazLamp;
    if (!surveyed && (!w.onLand(p) || w.inWater(p))) return false;
    if (w.parking.containing(p) >= 0) return false;
    if (w.roadClear(p, exclWay) < 0.9f || !ownOk(p, exclWay, 0.5f)) return false;
    if (w.buildings.clear(p, 2.f) < 0.5f) return false;
    if (w.pathClear(p, 8.f, true) < 0.3f) return false;
    if (w.crossDist(p) < crossM) return false;
    if (hasMalaz && !surveyed && malazlamps::corridor({p.x, 0, p.z})) { ++replacedLamps; return false; }
    if (!spacingOk(p, 0.2f, 2)) { st.rejected++; return false; }
    add(KLamp, uint8_t(kind), p, y, yaw, {1, 1, 1}, {1, 1, 1});
    take(p, 0.25f, 2);
    solids.push_back({{p.x, y, p.z}, surveyed ? malazlamps::foot : .22f, LandscapeSolidKind::Lamp});
    st.lamps++; return true;
  }
  bool tryBench(V2 p, float y, float yaw, uint64_t id, int kind) {
    if (abrajZone(p) || !groundOk(p, 1.0f, -1, 0.6f, 0.6f)) return false;
    if (!spacingOk(p, 0.6f, 3)) return false;
    (void)id;
    add(KBench, uint8_t(kind), p, y, yaw, {1, 1, 1}, {1, 1, 1});
    take(p, 0.7f, 3);
    solids.push_back({{p.x, y, p.z}, 0.75f, LandscapeSolidKind::Bench});
    st.benches++; return true;
  }
  bool tryShrub(V2 p, float y, int var, uint64_t id, float scale, int exclWay) {
    if (nearVeneziaLeaf(p) || !groundOk(p, 1.2f, exclWay, 0.5f, 0.6f, true) || !ownOk(p, exclWay, 0.9f)) return false;
    if (w.crossDist(p) < 5.5f || zoneBlocked(p) || (gateway(p) && var != 4 && var != 5)) return false;   // gateway: sparse clipped cones only
    if (!spacingOk(p, 0.8f * scale, 4)) return false;
    add(KShrub, uint8_t(var), p, y, 2 * PI * hf(id, 1), {scale, scale * (0.9f + 0.2f * hf(id, 2)), scale}, {0.93f + 0.12f * hf(id, 5), 0.95f + 0.08f * hf(id, 6), 0.93f + 0.1f * hf(id, 7)});
    take(p, 0.8f * scale, 4); st.shrubs++; return true;
  }
  bool tryBed(V2 p, float y, float yaw, int col, uint64_t id) {
    if (!groundOk(p, 1.0f, -1, 0.4f, 0.6f)) return false;
    if (w.crossDist(p) < 5.5f || zoneBlocked(p)) return false;
    if (!spacingOk(p, 1.0f, 4)) return false;
    add(KBed, uint8_t(col & 3), p, y, yaw, {1, 1, 1}, {1, 1, 1}); take(p, 1.0f, 4); st.beds++; (void)id; return true;
  }
  void tryTuft(V2 p, float y, int kind, uint64_t id, int exclWay) {
    if (lions && len2(p - V2{-293.3f, -960.1f}) < 1.5f) return;   // paved splitter beside the arrow
    if (!groundOk(p, 0.8f, exclWay, 0.3f, 0.4f) || !ownOk(p, exclWay, 0.5f)) return;
    if (w.crossDist(p) < 4.5f || gateway(p) || zoneBlocked(p)) return;
    uint8_t v = uint8_t((kind == 1 ? 3 : 0) + int(hf(id, 9) * 2));
    float s = 0.8f + 0.5f * hf(id, 2);
    add(KTuft, v, p, y, 2 * PI * hf(id, 1), {s, s * (0.85f + 0.4f * hf(id, 4)), s}, {0.95f + 0.1f * hf(id, 5), 0.95f + 0.1f * hf(id, 6), 0.9f + 0.1f * hf(id, 7)});
    st.tufts++;
  }
  // clipped hedge along a polyline; stops at crossings, junction mouths, buildings, parking bays and paths
  void hedgeLine(const std::vector<V2>& pts, int hv, float width, uint64_t id, int exclWay, float ys = 1.f) {
    float acc = 0, carry = 0;
    for (size_t i = 0; i + 1 < pts.size(); i++) {
      V2 d = pts[i + 1] - pts[i]; float L = len2(d); if (L < 0.2f) continue; d = d * (1 / L);
      float s = carry;
      while (s + 1.0f <= L) {
        V2 c = pts[i] + d * (s + 1.0f);
        bool ok = !carNear(c) && !zoneBlocked(c) && w.onLand(c) && !w.inWater(c) && w.parking.containing(c) < 0 && w.roadClear(c, exclWay) > width * 0.5f + 1.6f && ownOk(c, exclWay, width * 0.5f + 0.6f) && w.buildings.clear(c, 2.f) > 0.45f && w.pathClear(c) > width * 0.5f + 0.1f && w.crossDist(c) > 6.5f;
        if (ok) {
          int v = (hv & ~1) + int(hash32(id, uint64_t(acc * 3)) & 1);
          float sy = ys;
          if (gateway(c)) { v &= 1; sy = std::min(sy, 0.7f); }   // gateway: low clipped hedging only
          add(KHedge, uint8_t(v), c, 0.10f, std::atan2(d.z, d.x), {1, sy, 1}, {0.95f + 0.1f * hf(id, uint64_t(acc)), 0.95f + 0.1f * hf(id, uint64_t(acc) + 1), 0.92f + 0.12f * hf(id, uint64_t(acc) + 2)});
          st.hedgeRuns++;
        }
        s += 1.9f; acc += 1.9f;
      }
      carry = s - L;
    }
  }
};


// ---------------------------------------------------------------- world indexing
// A tunnel way is surfaced and open to the sky wherever its road stays above the cut-and-cover roof datum: the ramps
// at grade and the walled trench. Index those pieces as carriageway (flag 8) so no trunk, pole or planting stands in
// them. The covered box keeps its ground on top for planting as before. Heights are the shared wayHeight profile.
void indexTunnelApproach(Idx& w, const Way& way, int wi) {
  size_t n = way.pts.size(); bool ring = way.closed && n > 2;
  std::vector<float> arc{0};
  for (size_t i = 1; i < n + (ring ? 1 : 0); i++) arc.push_back(arc.back() + len2(xz(way.pts[i % n]) - xz(way.pts[i - 1])));
  float L = arc.back(), half = roadHalfWidth(way) + 0.25f;
  uint8_t fl = uint8_t(8 | (isOneway(way) ? 2 : 0));
  for (size_t i = 1; i < arc.size(); i++) {
    V2 a = xz(way.pts[i - 1]), b = xz(way.pts[i % n]); float l = arc[i] - arc[i - 1];
    int m = std::max(1, int(std::ceil(l / 4.f)));
    for (int j = 0; j < m; j++) {
      float t0 = float(j) / float(m), t1 = float(j + 1) / float(m);
      float y0 = wayHeight(way, arc[i - 1] + l * t0, L), y1 = wayHeight(way, arc[i - 1] + l * t1, L);
      if (std::max(y0, y1) <= vergeclear::kCoverY) continue;
      w.roads.push_back({a + (b - a) * t0, a + (b - a) * t1, half, wi, fl}); ++g_vc.tunnelSegs;
    }
  }
}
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
    } else if (k == "road" && isDrivable(way) && way.pts.size() >= 2) {
      indexTunnelApproach(w, way, int(wi));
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
  for (const Way& way : map.ways)
    if (way.get("pearl") == "road" && (abraj::onBed(way.id) || way.id == abraj::slipStart))
      for (size_t i = 0; i + 1 < way.pts.size(); i++) c.bedSegs.push_back({xz(way.pts[i]), xz(way.pts[i + 1]), roadHalfWidth(way), 0, 0});
  // gateway towers (Landmarks): keep tall plants out of the portal and cable-bridge sightline
  c.portalA = {{-1686.f, -302.f}, {-1701.f, -149.f}};
  for (const Way& way : map.ways) {
    if (way.get("pearl") != "road" || way.pts.size() < 2) continue;
    auto* dst = (way.id == kGewanDeck || isGewanRamp(way)) ? &c.gewan : isQanatCrest(way) ? &c.crest201 : nullptr;
    if (dst) for (size_t i = 0; i + 1 < way.pts.size(); i++) dst->push_back({xz(way.pts[i]), xz(way.pts[i + 1])});
  }
}

// ---------------------------------------------------------------- Street 201 key 1, hand placed
void placeKey1(Ctx& c) {
  if (!c.k1.ok) return;
  const Way* road = nullptr; for (const Way& wy : c.w.map.ways) if (wy.id == 256499053) road = &wy;
  float hw = road ? roadHalfWidth(*road) + 0.25f : 3.35f;
  auto pos = [&](float s, float lat, V2& p, V2& d) { V2 pt, dir; c.k1At(s, pt, dir); d = dir; p = pt + rightOf(dir) * lat; };
  size_t before = c.out.size() + c.solids.size();
  uint64_t id = 201000;
  int wi201 = -1; for (size_t i = 0; i < c.w.map.ways.size(); i++) if (c.w.map.ways[i].id == 256499053) wi201 = int(i);
  // own carriageway excluded from the 4.6 m junction-mouth rule: the park trees stand just behind the pavement (q290)
  auto tree = [&](float s, float lat, int fam, float sc) {
    for (float ds : {0.f, 5.f, -5.f, 10.f, -9.f}) { V2 p, d; pos(s + ds, lat, p, d); if (c.tryTree(p, 0.04f, fam, sc, id++, false, lat > 0 ? wi201 : -1, true)) return; }
  };
  auto lamp = [&](float s, float lat) { for (float ds : {0.f, 2.5f, -2.5f, 5.f}) { V2 p, d; pos(s + ds, lat, p, d); if (c.tryLamp(p, 0.10f, 1, yawOf(d), id++, -1, true)) return; } };
  struct PA { float s, lat; int var; float sc; };
  // right: open park lawn (docs/VergeTrees.md). The four measured fan palm stems stand on the verge between kerb and walk,
  // a staked sapling before them, the surveyed street and path lanterns; shade trees beyond walk 771916787 and along the
  // far border, the large spreading one close to the approach. No verge row of small trees, beds or tufts (Q_0870..Q_0894).
  auto palmTop = [&](int v) { Mesh m = makePalm(palmSpecOf(v), 0); float t = 0; for (const Vertex& q : m.v) t = std::max(t, q.p.y); return t; };
  for (const verge::Stem& m : verge::kStems) {
    V2 p{m.x, m.z};
    if (c.carNear(p)) continue;   // supplied parked cars win (none park on this verge)
    // foot on the raised verge or pavement top, graded with the Qanat crest like the Roads pavement (VergeSurvey fitted feet 0.15..1.08 m)
    float y = verge::kKerbTop + qanatCrest(p.z) - 0.03f, sy = m.top / palmTop(m.var), sx = sy * m.widen; uint64_t pid = id++;
    Color tint{0.95f + 0.08f * hf(pid, 5), 0.96f + 0.06f * hf(pid, 6), 0.94f + 0.08f * hf(pid, 7)};
    c.out.push_back({KPalm, uint8_t(m.var), {p.x, y, p.z}, 2 * PI * hf(pid, 1), {sx, sy, sx}, tint});
    c.take(p, 2.4f * sx, 1);
    c.solids.push_back({{p.x, y - c.crestLift(p), p.z}, 0.2f * sx, LandscapeSolidKind::PalmTrunk});   // emit-time lift restores y
    c.st.palms++;
  }
  c.tryTree({verge::kSapling[0], verge::kSapling[1]}, 0.06f, 13, 0.62f, id++, true, -1, true);
  auto fixedLamp = [&](V2 p, int kind, float y) {
    if (c.carNear(p)) return;
    float s, lat; V2 q, d{0, -1}; if (c.k1Local(p, s, lat)) pos(s, lat, q, d);
    c.add(KLamp, uint8_t(kind), p, y, yawOf(d), {1, 1, 1}, {1, 1, 1}); c.take(p, 0.25f, 2);
    c.solids.push_back({{p.x, y, p.z}, 0.22f, LandscapeSolidKind::Lamp}); c.st.lamps++;
  };
  {
    V2 sl{verge::kStreetLantern[0], verge::kStreetLantern[1]};
    fixedLamp(sl, 1, 0.10f);
    fixedLamp({verge::kPathLantern[0], verge::kPathLantern[1]}, 0, -0.01f);
    float s0, lat0;   // the street lantern rhythm continues from the surveyed one
    if (c.k1Local(sl, s0, lat0)) for (int k = 1; k <= 3; k++) lamp(s0 + verge::kLanternStep * float(k), lat0);
  }
  tree(9, hw + 11.5f, 9, 1.16f);   // large deep spreading tree near the approach, top right of the opening view
  for (PA a : {PA{30, hw + 12.5f, 12, 1.33f}, PA{52, hw + 12.8f, 2, 1.57f}, PA{68, hw + 12.2f, 11, 1.46f}, PA{-4, hw + 12.5f, 12, 0.95f}})
    tree(a.s, a.lat, a.var, a.sc);   // medium trees beyond the walk
  for (PA a : {PA{4, hw + 19.f, 9, 0.95f}, PA{50, hw + 19.5f, 10, 0.92f}, PA{-6, hw + 20.f, 6, 1.0f}, PA{30, hw + 21.f, 2, 0.95f}, PA{76, hw + 18.f, 12, 1.1f},
                PA{17, hw + 19.f, 0, 0.9f}, PA{40, hw + 18.5f, 12, 1.0f}, PA{62, hw + 19.f, 3, 0.95f}})
    tree(a.s, a.lat, a.var, a.sc);   // trees lining the far border
  for (int i = 0; i < 7; i++) { V2 p, d; pos(-2.f + 12.f * float(i) + 3.f * hf(id, uint64_t(i) + 700), hw + 12.2f + 0.6f * hf(id, uint64_t(i) + 800), p, d); float sc = 0.85f + 0.3f * hf(id, uint64_t(i) + 950); int sv = hf(id, uint64_t(i) + 900) < 0.35f ? 7 : int(hash32(id, uint64_t(i)) & 1); c.tryShrub(p, -0.04f, sv, id++, sc, -1); }
  for (float s : {14.f, 40.f}) { V2 p, d; pos(s, hw + 11.5f, p, d); c.tryBench(p, -0.04f, yawOf(rightOf(d) * -1.f), id++, 0); }
  // left: apartment side, lanterns on the pavement edge, clipped hedges, two small trees behind the camera only
  for (float s : {5.f, 23.f, 41.f, 59.f, 77.f}) lamp(s, -(hw + 1.2f));
  {
    // low, sparse, neatly trimmed pieces along the parking: cars and pedestrians stay visible over and between them
    for (float s = -22.8f; s <= 78; s += 7.6f) { std::vector<V2> hl; for (float t = 0; t <= 6.01f; t += 2) { V2 p, d; pos(s + t, -(hw + 4.5f), p, d); hl.push_back(p); } c.hedgeLine(hl, 0, 0.55f, 2011 + uint64_t(s + 40), -1, 0.52f); }
    std::vector<V2> hr; for (float s = -24; s <= 84; s += 2) { V2 p, d; pos(s, hw + 13.5f, p, d); hr.push_back(p); }
    c.hedgeLine(hr, 2, 0.7f, 2012, -1);
  }
  tree(-6, -(hw + 6.0f), 4, 1.0f); tree(-14, -(hw + 6.5f), 7, 0.95f);
  for (float s : {-12.f, 30.f, 52.f}) { V2 p, d; pos(s, -(hw + 5.2f), p, d); c.tryShrub(p, 0.0f, 3, id++, 1.0f, -1); }
  for (int i = 0; i < 10; i++) { V2 p, d; pos(-2 + i * 7.3f, hw + 12.6f + 0.4f * hf(id, uint64_t(i)), p, d); c.tryTuft(p, -0.03f, 0, id++, -1); }   // grasses at the hedge foot
  // keep the lawn between kerb and walk open: later generic stages (areas, roads, mapped nodes) see these discs as taken
  for (float s = -6; s <= 66; s += 6) { V2 p, d; pos(s, 8.5f, p, d); c.take(p, 6.0f, 6); }
  for (float s : {-8.f, 2.f, 12.f}) { V2 p, d; pos(s, 18.f, p, d); c.take(p, 4.0f, 6); }   // no generic tall palm behind the big tree
  c.st.key1Items = c.out.size() + c.solids.size() - before;
}

// ---------------------------------------------------------------- Marsa Malaz bridge and western approach
void placeMalaz(Ctx& c, Scene& scene) {
  if (!c.hasMalaz) return;
  using namespace malazlamps;
  for (int l = 0; l < 2; ++l) c.kit.lamp[Kit::kMalazLamp][l] = scene.add(lantern(l != 0));
  for (auto [t, d] : seats) {
    V2 p = xz(east + axis * t + lateral * d);
    c.tryLamp(p, seatY(t,d), Kit::kMalazLamp, yawOf(xz(axis)), 0, -1);
  }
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
    if (s.way == selfWay || !(s.flags & 2) || (s.flags & 1) || (s.flags & 8)) return;
    V2 sd = norm2(s.b - s.a); if (dot2(sd, dir) > -0.85f) return;
    V2 cl; float d = distSeg(p, s.a, s.b, &cl); V2 v = cl - p;
    if (d < 1.0f || dot2(v, left) < 0.8f * d) return;
    if (d < best) { best = d; q = cl; gap = d - s.half; otherId = c.w.map.ways[size_t(s.way)].id; found = true; }
  });
  (void)myHalf;
  return found;
}
bool inKey1Window(const Ctx& c, V2 p) { float s, lat; return c.k1Local(p, s, lat) && s > -45 && s < 105 && std::fabs(lat) < 45; }
int pickTreeFamily(float r) {
  if (r < 0.28f) return std::clamp(int(r / 0.28f * 4), 0, 3);
  if (r < 0.52f) return 4 + std::clamp(int((r - 0.28f) / 0.24f * 3), 0, 2);
  if (r < 0.70f) return 7 + int(r >= 0.61f);
  if (r < 0.88f) return 11 + int(r >= 0.79f);
  return 13;
}
const std::unordered_set<int64_t> kCorso = {256498978, 475918706, 256498994, 1029062026};   // Corso Venezia (video 02, 1041..1097)

// Q_0935 and Q_0939: short dark beds behind the folded leaves, a black
// single lantern beside each lower pier. All distances in the surveyed frame.
// Return whether the driveway lawns replace the clipped runs north of the crossing.
bool placeVenezia(Ctx& c, const Way* driveA, const Way* driveB, const Way* garden, const Way* zebra) {
  V2 axis = norm2(xz(venezia::posts[1] - venezia::posts[0])), face = rightOf(axis);
  auto bed = [&](V2 mid, V2 dir, float half, float grade, float height, float width, const Way* lawn = nullptr) {
    // Check both halves together. The box hedge extends 5% past each
    // nominal end at both detail levels. The base sinks into the grade.
    for (float x : {-1.05f, 0.f, 1.05f}) for (float z : {-.55f, .55f}) {
      V2 p = mid + dir * (x * half) + rightOf(dir) * (z * width);
      if (lawn && !pointInRing(lawn->pts, p.x, p.z)) return;
      if (!c.groundOk(p, 1.f, -1, .2f, .2f) || c.carNear(p) || c.w.crossDist(p) < 6.5f) return;
    }
    for (int j : {0, 1}) {
      V2 p = mid + dir * (half * (j - .5f));
      c.add(KAbraj, uint8_t(j), p, grade, std::atan2(dir.z, dir.x),
            {half * .5f, height, width / abrajscape::hedgeW}, {.70f, .77f, .85f});
      c.st.hedgeRuns++;
    }
  };
  for (int k : {0, 1}) {
    V2 out = axis * (k ? 1.f : -1.f), post = xz(venezia::posts[k]);
    float grade = venezia::posts[k].y;
    bed(post + out * 2.7f - face * 1.85f, out, 2.f, grade, 1.05f, 1.f);
    c.tryLamp(xz(venezia::lowPiers[k]) - out * .90f + face * 1.f, grade, 1, yawOf(face), 0, -1);
  }
  if (!driveA || !driveB || !garden || !zebra || zebra->pts.size() != 1 ||
      driveA->pts.size() < 2 || driveB->pts.size() < 2 || !garden->closed || garden->get("leisure") != "garden" ||
      len2(xz(driveA->pts.front()) - V2{-303.33f, -938.84f}) > .5f ||
      len2(xz(driveB->pts.front()) - V2{-295.71f, -948.48f}) > .5f) return false;
  V2 origin = xz(driveA->pts.front()), along = norm2(xz(driveB->pts.front()) - origin);
  // Leave a low continuous shoulder between each drive mouth and the walk.
  // Beyond the second drive the available lawn narrows into the lodge reserve.
  bed(origin - along * 8.4f + rightOf(along) * 7.65f, along, 2.5f, -.055f, .64f, 1.05f, garden);
  bed(origin + along * 6.85f + rightOf(along) * 7.50f, along, 1.55f, -.055f, .64f, 1.05f, garden);
  return true;
}

// ---------------------------------------------------------------- Street 201 beyond the bridge to private gate 9476461845
// q310..q330 and the reverse view: dense trees framing the gate, tall clipped hedges interrupting the run before it, trees on
// the right of the hidden service lanes and along the private continuation; guardhouse side of the gate kept free.
void placeGate(Ctx& c) {
  auto wayById = [&](int64_t id) -> const Way* { for (const Way& w : c.w.map.ways) if (w.id == id) return &w; return nullptr; };
  std::vector<V2> pts;   // northbound chain: 256499042 reversed, then 256499031 to the gate
  if (const Way* a = wayById(256499042)) for (size_t i = a->pts.size(); i-- > 0;) pts.push_back(xz(a->pts[i]));
  if (const Way* b = wayById(256499031)) for (size_t i = 1; i < b->pts.size(); i++) pts.push_back(xz(b->pts[i]));
  if (pts.size() < 3) return;
  std::vector<float> arc{0}; for (size_t i = 1; i < pts.size(); i++) arc.push_back(arc.back() + len2(pts[i] - pts[i - 1]));
  auto at = [&](float s, V2& p, V2& d) {
    s = std::clamp(s, 0.f, arc.back()); size_t i = 1; while (i + 1 < arc.size() && arc[i] < s) i++;
    float l = arc[i] - arc[i - 1], t = l > 1e-6f ? (s - arc[i - 1]) / l : 0; p = pts[i - 1] + (pts[i] - pts[i - 1]) * t; d = norm2(pts[i] - pts[i - 1]);
  };
  float hw = 3.35f, L = arc.back(); uint64_t id = 9476000;
  for (float s = 34.f; s < L + 26.f; s += 5.5f) {
    for (int side = -1; side <= 1; side += 2) {
      V2 p, d; at(std::min(s, L), p, d); if (s > L) p = p + d * (s - L);
      V2 n = rightOf(d) * float(side);
      for (float lat : {hw + 4.2f, hw + 9.5f, hw + 15.f}) {
        uint64_t q = id++; float r = hf(q, 1);
        int fam = r < 0.3f ? int(hash32(q, 2) % 4) : r < 0.55f ? 4 + int(hash32(q, 3) % 3) : r < 0.85f ? 11 + int(hash32(q, 4) % 2) : 9;
        V2 tp = p + n * (lat + 1.5f * hf(q, 5)) + d * (2.f * hf(q, 6) - 1.f);
        // A second gate tree (or a fallback palm) would otherwise take the
        // vacated spot on the iron leaf during the next spacing trial.
        if (side < 0 && c.nearVeneziaLeaf(tp)) continue;
        if (hf(q, 7) < 0.82f && !c.tryTree(tp, -0.04f, fam, 0.85f + 0.3f * hf(q, 8), q, false, -1) && hf(q, 9) < 0.4f) c.tryPalm(tp, -0.04f, int(hash32(q) % 6), 0.9f + 0.2f * hf(q, 10), q, false, -1);
      }
    }
  }
  const Way* zebra = wayById(7213686202);
  bool lawns = c.lions && placeVenezia(c, wayById(772666893), wayById(772666894), wayById(1035999942), zebra);
  // tall clipped hedge runs on the right before the gate, broken every 10 m (wall rhythm of q326)
  for (float s = 40.f; s < L - 20.f; s += 13.f) {
    std::vector<V2> hl; for (float t = 0; t <= 10.01f; t += 2) { V2 p, d; at(s + t, p, d); hl.push_back(p + rightOf(d) * (hw + 3.0f)); }
    // The two driveways clip the old 10 m runs into isolated tall slices.
    if (lawns && dot2(hl.back() - xz(zebra->pts.front()), hl.back() - hl.front()) > 0) break;
    c.hedgeLine(hl, 4, 0.8f, 9476100 + uint64_t(s), -1, 1.3f);
  }
  // right of the hidden service lanes and the private continuation beyond the arm
  for (int64_t wid : {772666893ll, 772666894ll, 1028118275ll, 771916858ll, 256499033ll}) {
    const Way* w = wayById(wid); if (!w) continue;
    Walker wk(*w); float h = roadHalfWidth(*w) + 0.25f; bool drive = wid == 772666893ll || wid == 772666894ll;
    for (float s = 3.f; s < wk.L; s += 7.f) {
      V2 p, d; wk.at(s, p, d); uint64_t q = uint64_t(wid) * 13 + uint64_t(s);
      for (int side = (drive ? 1 : -1); side <= 1; side += 2)
        c.tryTree(p + rightOf(d) * (float(side) * (h + 3.4f + 1.2f * hf(q, uint64_t(side + 3)))), -0.04f, hf(q, 1) < 0.5f ? 12 : 5, 0.9f + 0.25f * hf(q, 2), q + uint64_t(side + 1), false, -1);
      if (drive) c.hedgeLine({p + rightOf(d) * (h + 1.6f) - d * 2.f, p + rightOf(d) * (h + 1.6f) + d * 2.f}, 2, 0.7f, q, -1);
    }
  }
}

// ---------------------------------------------------------------- key 2 gateway: palm groups stationed close to the towers
void placeGateway(Ctx& c) {
  const V2 tw[2] = {{-1686, -302}, {-1701, -149}};
  c.gwPalm = true; int groups = 0;
  for (int t = 0; t < 2; t++) for (int k = 0; k < 12 && groups < 8; k++) {
    float a = 2 * PI * float(k) / 12 + 0.2f * float(t), R = 52.f + 8.f * hf(uint64_t(t * 31 + k), 1);
    V2 g = tw[t] + V2{std::cos(a), std::sin(a)} * R;
    if (!Ctx::gateway(g) || c.gewanDist(g) < 18.f || Ctx::inSightline(g)) continue;
    int got = 0;
    for (int i = 0; i < 3; i++) {
      float b = a + 2.1f * float(i); uint64_t q = uint64_t(t * 1000 + k * 10 + i) + 7700;
      if (c.tryPalm(g + V2{std::cos(b), std::sin(b)} * 3.1f, 0.06f, 2 + int(hash32(q) % 2), 0.95f + 0.15f * hf(q, 2), q, false, -1)) got++;
    }
    groups += got > 0;
  }
  c.gwPalm = false;
}

// ---------------------------------------------------------------- Abraj entrance, video 03 (docs/AbrajLandscape.md)
// The raised bed between Al Safliya / Street 100 and the main route carries a waist-high clipped box hedge with a thin
// flower ribbon in front, one double swan-neck per 32 m bay near the kerb, conical topiary between them (no median palms)
// (Q_12784..Q_12864). Under and after the Gewan span the median poles carry an orange banner and a vertical Qatar flag. Every
// base sits on the Roads cross-section: abraj::medianEdge / lineAt heights plus the measured kerb rise.
AbrajLandscapeStats g_abraj;
gatewaypoles::Stats g_gate;
// Seat a measured gateway pole: arm (local -x) towards the road direction toward, collision solid, reservation.
void putGatewayPole(Ctx& c, size_t k, V2 p, float y, V2 toward) {
  const gatewaypoles::Pole& pole = gatewaypoles::poles[k];
  float yaw = std::atan2(-toward.z, -toward.x);
  c.out.push_back({KAbraj, uint8_t(Kit::firstPole + pole.kind), {p.x, y, p.z}, yaw, {1, 1, 1}, {1, 1, 1}});
  c.take(p, 0.25f, 2);
  c.solids.push_back({{p.x, y, p.z}, pole.kind == gatewaypoles::Promenade ? 0.30f : 0.24f, LandscapeSolidKind::Lamp});
  c.st.lamps++;
  g_gate.placed++; g_gate.base[k] = {p.x, y, p.z}; g_gate.yaw[k] = yaw; g_gate.top[k] = y + gatewayPoleTop(pole.kind);
  switch (pole.kind) { case gatewaypoles::Promenade: g_gate.promenade++; break; case gatewaypoles::Median: g_gate.median++; break; case gatewaypoles::Flag: g_gate.flag++; break; default: g_gate.pennant++; }
}
void placeAbraj(Ctx& c) {
  using namespace abrajscape;
  g_abraj = {}; g_gate = gatewaypoles::Stats();
  const Way *slip = nullptr, *street = nullptr, *mainW = nullptr, *tun = nullptr, *outW = nullptr, *westCut = nullptr;
  for (const Way& w : c.w.map.ways) {
    if (w.get("pearl") != "road") continue;
    if (w.id == abraj::slip) slip = &w; else if (w.id == abraj::street100) street = &w; else if (w.id == abraj::inbound) mainW = &w;
    else if (w.id == abraj::eastTrench) tun = &w; else if (w.id == abraj::outbound) outW = &w; else if (w.id == abraj::westTrench) westCut = &w;
  }
  if (!slip || !street || !mainW || !tun) return;
  c.abrajOwn = true;
  const V2 towers[2] = {{-1686, -302}, {-1701, -149}};
  // tower bases stay readable between the crowns: no trunk within 4.5 m of the e3188/e3196 lines to either base
  auto towerLine = [&](V2 p) { static const V2 cam[2] = {{-2124.9f, -314.6f}, {-1991.9f, -275.5f}}; for (V2 a : cam) for (V2 t : towers) if (distSeg(p, a, t) < 4.5f) return true; return false; };
  auto mainAt = [&](float x) -> const Way& { return x < mainW->pts.back().x ? *mainW : *tun; };
  auto kerbAt = [&](float x, float d) { return abraj::medianEdge(*slip, *street, x, d); };
  // width from the kerb line to the main-route edge of the grass, and the grass height at distance d
  auto section = [&](float x, float d, float* width) {
    const Way& m = mainAt(x);
    Vec3 l = abraj::lineAt(m, x, roadHalfWidth(m) + 1.57f), r = kerbAt(x, .38f);
    float W = .38f + std::hypot(l.x - r.x, l.z - r.z);
    if (width) *width = W;
    float f = std::clamp((d - .38f) / std::max(W - .38f, .1f), 0.f, 1.f);
    return (r.y + kerbStreet) * (1 - f) + (l.y + kerbMain) * f;
  };
  // arc-length table of the kerb line
  std::vector<float> xs, arc;
  for (float x = -2040.f; x <= -1599.f; x += .25f) {
    Vec3 p = kerbAt(x, 0);
    arc.push_back(xs.empty() ? 0.f : arc.back() + std::hypot(p.x - kerbAt(xs.back(), 0).x, p.z - kerbAt(xs.back(), 0).z));
    xs.push_back(x);
  }
  auto xAt = [&](float s) {
    size_t i = size_t(std::lower_bound(arc.begin(), arc.end(), s) - arc.begin());
    if (i == 0) return xs.front();
    if (i >= arc.size()) return xs.back();
    float t = (s - arc[i - 1]) / std::max(arc[i] - arc[i - 1], 1e-5f); return xs[i - 1] + (xs[i] - xs[i - 1]) * t;
  };
  struct Site { V2 p; V2 dir; float y, W, x; };
  auto site = [&](float s, float d) {
    float x = xAt(s), W = 0; Vec3 p = kerbAt(x, d), a = kerbAt(x - .5f, d), b = kerbAt(x + .5f, d);
    float y = section(x, d, &W);
    return Site{xz(p), norm2(xz(b) - xz(a)), y, W, x};
  };
  auto put = [&](uint8_t v, V2 p, float y, float yaw, Vec3 sc, Color tint) { c.out.push_back({KAbraj, v, {p.x, y, p.z}, yaw, sc, tint}); };
  auto lampAt = [&](V2 p, float y, float yaw, bool dressed, uint64_t id) {
    if (c.gewanDist(p) < 9.f || !c.spacingOk(p, 0.2f, 2)) return false;
    if (dressed) { put(7, p, y, yaw, {1, 1, 1}, {1, 1, 1}); c.take(p, 0.25f, 2); c.solids.push_back({{p.x, y, p.z}, 0.22f, LandscapeSolidKind::Lamp}); c.st.lamps++; g_abraj.dressed++; }
    else {   // sited on the measured kerb line: the OSM half-width test of tryLamp does not apply here
      (void)id; c.add(KLamp, 4, p, y, yaw, {1, 1, 1}, {1, 1, 1}); c.take(p, 0.25f, 2); c.solids.push_back({{p.x, y, p.z}, 0.22f, LandscapeSolidKind::Lamp}); c.st.lamps++;
    }
    return true;
  };
  const float total = arc.back();
  // 0. the measured foreground pole (Q_12772): a single swan-neck with a vertical flag stands where the bay rhythm put a
  //    double lamp. Find its arc position and kerb distance on the same section; the bay lamp nearest to it gives way.
  size_t medK = gatewaypoles::count; float medS = -1, medD = 0;
  for (size_t k = 0; k < gatewaypoles::count; k++) if (gatewaypoles::poles[k].kind == gatewaypoles::Median) medK = k;
  if (medK < gatewaypoles::count) {
    const auto& mp = gatewaypoles::poles[medK];
    Vec3 p0 = kerbAt(mp.x, 0), p1 = kerbAt(mp.x, 1);
    medD = (mp.z - p0.z) / (p1.z - p0.z);
    size_t i = size_t(std::lower_bound(xs.begin(), xs.end(), mp.x) - xs.begin());
    if (i > 0 && i < xs.size() && medD > .5f && !c.carNear(V2{mp.x, mp.z})) {
      medS = arc[i - 1] + (arc[i] - arc[i - 1]) * (mp.x - xs[i - 1]) / (xs[i] - xs[i - 1]);
    }
  }
  // 1. lamps, one per bay, nudged off the Gewan deck footprint
  std::vector<float> lampS, coneS;   // lamp bases (ribbon gaps) and bay anchors for the cones
  if (medS >= 0) lampS.push_back(medS);
  for (float s = 6.f; s < total - 3.f; s += lampBay) {
    if (medS >= 0 && std::fabs(s - medS) < lampBay * .5f) {   // the measured pole stands in for this bay's lamp; cones keep the bay rhythm
      for (float ds : {0.f, 4.f, -4.f, 8.f, -8.f, 12.f}) {
        Site q = site(s + ds, lampD);
        if (q.W < 2.4f) break;
        if (c.gewanDist(q.p) >= 9.f) { coneS.push_back(s + ds); break; }
      }
      g_gate.replaced++; continue;
    }
    for (float ds : {0.f, 4.f, -4.f, 8.f, -8.f, 12.f}) {
      Site q = site(s + ds, lampD);
      if (q.W < 2.4f) break;
      bool dressed = q.x > dressedFrom;
      if (lampAt(q.p, q.y, yawOf(q.dir), dressed, 0xAB0000 + uint64_t(s))) { lampS.push_back(s + ds); coneS.push_back(s + ds); g_abraj.lamps++; break; }
    }
  }
  auto nearLamp = [&](float s, float r) { for (float l : lampS) if (std::fabs(s - l) < r) return true; return false; };
  // 2. continuous hedge, 2 m clipped segments every 1.9 m
  for (float s = 1.f; s < total - 1.f; s += 1.9f) {
    Site q = site(s, hedgeD);
    if (q.W < hedgeD + hedgeW * .5f + .1f || c.w.crossDist(q.p) < 3.f) continue;
    uint64_t id = 0xAB1000 + uint64_t(s * 4);
    float tone = 0.94f + 0.1f * hf(id, 1);
    put(uint8_t(hash32(id) & 1), q.p, q.y - .04f, std::atan2(q.dir.z, q.dir.x), {1, 0.96f + 0.08f * hf(id, 2), 1}, {tone, tone + 0.02f, tone - 0.02f});
    g_abraj.hedges++; g_abraj.hedgeRun += 1.9f; c.st.hedgeRuns++;
  }
  // 3. flower ribbon at the hedge foot, paved gap round each lamp base
  for (float s = 1.f; s < total - 1.f; s += 2.f) {
    if (nearLamp(s, 1.3f)) continue;
    Site q = site(s, ribbonD);
    if (q.W < 2.6f || c.w.crossDist(q.p) < 3.f) continue;
    uint64_t id = 0xAB2000 + uint64_t(s * 2); float r = hf(id, 1);
    put(uint8_t(4 + (r < .45f ? 0 : r < .8f ? 1 : 2)), q.p, q.y - .01f, std::atan2(q.dir.z, q.dir.x), {1.0f, 1, 1}, {1, 1, 1});
    g_abraj.ribbons++; c.st.beds++;
  }
  // 4. conical topiary rising out of the hedge, three per bay. No palms on this median: the film from e3188 to e3216
  //    (Q_12752..Q_12864) shows hedge, cones and lamps alone there; the palms in those views stand on the centre island
  //    and past the towers. Median trunks also lined up with the carriageway ahead as the bed curves left
  //    (tests/BoulevardTest.cpp projects every trunk into the nine registered stations).
  std::sort(coneS.begin(), coneS.end());
  for (size_t li = 0; li < coneS.size(); li++) {
    float s0 = coneS[li];
    for (int k = 0; k < 3; k++) {
      float s = s0 + lampBay * (1.f + 2.f * float(k)) / 6.f;
      Site q = site(s, hedgeD + .15f);
      uint64_t id = 0xAB4000 + uint64_t(s * 3);
      if (q.W < 2.7f || !c.spacingOk(q.p, 0.6f, 4)) continue;
      float sc = 0.92f + 0.16f * hf(id, 1);
      put(uint8_t(k == 1 ? 3 : 2), q.p, q.y - .03f, 2 * PI * hf(id, 2), {sc, sc, sc}, {0.95f + 0.08f * hf(id, 3), 1, 0.95f});
      c.take(q.p, 0.6f, 4); g_abraj.cones++; c.st.shrubs++;
    }
  }
  // 4b. the measured median pole, seated after the cones so the bay keeps its topiary (the nearest cone stands 1.1 m off)
  if (medS >= 0) {
    const auto& mp = gatewaypoles::poles[medK];
    Vec3 p0 = kerbAt(mp.x, 0), p1 = kerbAt(mp.x, 1);
    putGatewayPole(c, medK, V2{mp.x, mp.z}, section(mp.x, medD, nullptr), norm2(xz(p0) - xz(p1)));
  }
  // 5. centre island between the two main carriageways, carried across the crest (Roads band -2086..-1552)
  if (outW && westCut) {
    Way opposite;
    for (const Way* r : {outW, westCut}) opposite.pts.insert(opposite.pts.end(), r->pts.rbegin(), r->pts.rend());
    const float ohw = roadHalfWidth(*outW);
    auto edges = [&](float x, Vec3& l, Vec3& r) { const Way& m = mainAt(x); l = abraj::lineAt(opposite, x, ohw + 1.62f); r = abraj::lineAt(m, x, -roadHalfWidth(m) - 1.62f); };
    float nextLamp = -2060.f, nextPalm = -2060.f + 17.f;
    for (float x = -2078.f; x < -1556.f; x += 1.0f) {
      Vec3 l, r; edges(x, l, r); Vec3 l2, r2; edges(x + 1.f, l2, r2);
      float W = std::hypot(l.x - r.x, l.z - r.z);
      if (W < 1.2f || r.z < l.z) continue;
      V2 mid = (xz(l) + xz(r)) * .5f, dir = norm2((xz(l2) + xz(r2)) * .5f - mid);
      float y = (l.y + r.y) * .5f + kerbCentre;
      if (x >= nextLamp && W >= 1.6f) { if (lampAt(mid, y, yawOf(dir), false, 0xAB5000 + uint64_t(-x))) { g_abraj.islandLamps++; nextLamp = x + 33.f; } else nextLamp = x + 3.f; }
      if (x >= nextPalm && W >= 3.0f && !towerLine(mid)) { uint64_t id = 0xAB6000 + uint64_t(-x); if (c.tryPalm(mid, y, hf(id, 1) < .5f ? 2 : 4, 0.95f + 0.15f * hf(id, 2), id, true, -1)) { g_abraj.islandPalms++; nextPalm = x + 16.5f; } else nextPalm = x + 3.f; }
      if (W >= 2.0f && int(x) % 2 == 0 && c.w.crossDist(mid) > 3.f) {
        bool atPole = false; c.takenGrid.query(mid, 2.f, [&](int i) { const Taken& t = c.taken[size_t(i)]; if ((t.kind == 1 || t.kind == 2) && len2(t.p - mid) < 0.9f) atPole = true; });
        if (!atPole) { put(8, mid, y - .04f, std::atan2(dir.z, dir.x), {1, 1, std::min(1.f, (W - .9f) / .9f)}, {0.96f, 0.98f, 0.94f}); g_abraj.islandHedges++; c.st.hedgeRuns++; }
      }
    }
  }
  // 6. Street 100 seaward side: no poles or planting at the kerb. Q_12832..Q_12864 show the iron railing, the
  //    promenade and the UDC forecourt there; the forecourt lawns and mouths stay with the generic layer and Roads.
  c.abrajOwn = false;
}

// ---------------------------------------------------------------- Gateway poles, video 03 (GatewayPoles.hpp)
// The measured single-arm lamps on the seaward promenade, the Qatar flag pole on the grass between Al Safliya and the
// Gewan branch, and the two UDC pennant poles past it. Bases sit on the Roads cross-sections they stand on: the
// promenade pavers (kerb rise 0.124 m plus 1.5 % crossfall), the grass climbing to the ramp wall (Roads entranceEdges)
// and, past the abutment, the paved promenade. The median pole is placed by placeAbraj.
void placeGatewayPoles(Ctx& c) {
  const Way *saf = nullptr, *s100 = nullptr, *ramp = nullptr;
  for (const Way& w : c.w.map.ways) {
    if (w.id == abraj::safliya) saf = &w; else if (w.id == abraj::street100) s100 = &w; else if (w.id == kGewanEntry) ramp = &w;
  }
  if (!saf || !s100 || !ramp) return;
  // lateral offset of p from a way, measured like abraj::lineAt (common east coordinate), and the unit normal (+ seaward)
  auto offsetOf = [](const Way& w, V2 p, V2* nrm) {
    Vec3 a = abraj::lineAt(w, p.x, 0), b = abraj::lineAt(w, p.x, 1);
    if (nrm) { Vec3 e = abraj::lineAt(w, p.x + .5f, 0), f = abraj::lineAt(w, p.x - .5f, 0); V2 t = norm2(xz(e) - xz(f)); *nrm = V2{-t.z, t.x}; }
    return (p.z - a.z) / (b.z - a.z);
  };
  for (size_t k = 0; k < gatewaypoles::count; k++) {
    const gatewaypoles::Pole& pole = gatewaypoles::poles[k];
    if (pole.kind == gatewaypoles::Median || c.carNear(V2{pole.x + pole.dx, pole.z + pole.dz})) continue;
    V2 p{pole.x + pole.dx, pole.z + pole.dz}, n{};
    const Way& side = p.x < -1892.37f ? *saf : *s100;
    float o = offsetOf(side, p, &n), edge = abraj::seawardEdge(side.id, p.x), y = 0;
    if (pole.kind == gatewaypoles::Promenade) {   // fork promenade (Roads emitSplitter): pavers 0.157 m over the kerbside asphalt
      y = abraj::bed(p.x) + pole.bedRise;
    } else if (p.x >= -1886.f) {   // paved walk past the abutment
      y = abraj::lineAt(side, p.x, o).y + .124f + .015f * std::max(0.f, o - edge - .16f);
    } else {   // grass band from the through kerb to the ramp wall, rising across (Roads entranceEdges)
      Vec3 l = abraj::lineAt(side, p.x, edge + .34f) + Vec3{0, .11f, 0};
      Vec3 r = abraj::lineAt(*ramp, p.x, -splitter::wall(p.x) - .10f);
      r.y += .11f + std::max(0.f, r.z - l.z) * .074f;
      float t = std::clamp((p.z - l.z) / std::max(r.z - l.z, .1f), 0.f, 1.f);
      y = l.y + (r.y - l.y) * t;
    }
    putGatewayPole(c, k, p, y, V2{-n.x, -n.z});
  }
}

void placeMedians(Ctx& c) {
  for (int wi : c.w.roadWays) {
    const Way& way = c.w.map.ways[size_t(wi)];
    if (!isOneway(way) || isBridge(way) || isRoundabout(way) || way.pts.size() < 2 || roadRank(way) > 5) continue;
    if (c.regisOn && regis::graded(way.id)) continue;   // one raised surface, furnished by its own crews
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
      int lampKind = (roadRank(way) <= 3 || Ctx::gateway(M)) ? 4 : 2;   // boulevards: double swan-neck; others: twin lantern
      if (Ctx::gateway(M)) {   // Q_12784..Q_12816: low clipped median hedge, sparse clipped cones with flower edging, double swan-necks
        if (gap <= 12.f && wdt >= 0.5f) c.hedgeLine({M - d * 1.0f, M + d * 1.0f}, 0, std::min(wdt, 0.7f), id, -1, 0.7f);
        if (gap >= 2.4f && s >= nextTree) {
          if (c.tryShrub(M, 0.10f, 4 + int(hash32(id, 21) & 1), id, 1.25f + 0.2f * hf(id, 22), -1)) {
            if (gap >= 3.2f) for (float sg : {-1.f, 1.f}) c.tryBed(M + d * (sg * 2.0f), 0.08f, yawOf(d), hf(id, 23) < 0.5f ? 0 : 3, id + 7);
            nextTree = s + 38.f + 14.f * hf(id, 24);
          } else nextTree = s + 4.f;
        }
        if (gap >= 1.6f && s >= nextLamp) { if (c.tryLamp(M, 0.10f, lampKind, yawOf(d), id, -1)) nextLamp = s + 34.f + 4.f * hf(id, 6); else nextLamp = s + 4.f; }
        continue;
      }
      if (gap <= 12.f && wdt >= 0.6f) {   // clipped hedge down the middle, chained 2 m segments
        std::vector<V2> pl{M - d * 1.0f, M + d * 1.0f};
        int hv = gap < 3.0f ? 0 : 2 + int(hash32(id) % 3 == 0 ? 2 : 0);
        c.hedgeLine(pl, hv, wdt, id, -1);
      }
      if (gap >= 2.4f && s >= nextPalm) { if (c.tryPalm(M, 0.10f, int(hash32(id, 4) % 6), 0.9f + 0.3f * hf(id, 4), id, false, -1)) nextPalm = s + 9.f + 4.f * hf(id, 5); else nextPalm = s + 3.f; }
      if (gap >= 1.6f && s >= nextLamp) { if (c.tryLamp(M, 0.10f, lampKind, yawOf(d), id, -1)) nextLamp = s + (lampKind == 4 ? 33.f : 28.f) + 6.f * hf(id, 6); else nextLamp = s + 4.f; }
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
    if (c.regisOn && regis::graded(way.id)) { ++g_vc.regisRing; continue; }   // St Regis courtyard circles: eagle, fountain and planting belong to Landmarks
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
  const bool avenue=street110::present(c.w.map);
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
    bool corso = kCorso.count(way.id) > 0;
    bool graded = hasGradeProfile(way) && !isQanatCrest(way);   // Pearl Boulevard dive: lamps follow the grade, no planting in the trench
    for (int side = -1; side <= 1; side += 2) {
      V2 mid0, md0; wk.at(wk.L * 0.5f, mid0, md0);
      bool gw = Ctx::gateway(mid0);
      // lamp families: tall swan-necks on boulevards and the gateway, twin lanterns on Corso Venezia, single lanterns elsewhere
      int lk = (blvd || gw) ? 3 : corso ? 2 : 1;
      float lampStep = lk == 3 ? 34.f : corso ? 26.f : rank == 6 ? 30.f : 24.f;
      float s = (side > 0 ? 6.f : 6.f + lampStep * 0.5f) + 8.f * hf(way.id, uint64_t(side + 5));
      while (s < wk.L - 5) {
        V2 p, d; wk.at(s, p, d);
        V2 q; float gap; int64_t oid; V2 left{d.z, -d.x};
        bool median = side < 0 && one && oppositeCarriageway(c, p, d, wi, q, gap, oid) && gap < 26.f;
        V2 n = (side > 0 ? rightOf(d) : left);
        uint64_t id = uint64_t(way.id) * 977 + uint64_t(s * 3) + uint64_t(side + 2);
        float ly = 0.10f + (graded ? wayHeight(way, s, wk.L) : 0.f);
        // swan-neck arm reaches over the carriageway: local -x faces the road on the right verge
        int k = (lk == 1 && Ctx::gateway(p)) ? 3 : lk;
        // Relocate the last west-verge lamp to the near pedestrian pier.
        // On this bay it crosses the near lion between lc0 and lc1.
        bool atLeaf = c.lions && way.id == 256499042 && side > 0 && s < 16.f;
        if (c.regisOn && regis::graded(way.id)) { ++g_vc.regisLamps; s += lampStep; continue; }   // narrow lane offsets miss the flared ramp
        V2 base=p+n*(hw+(k==3 ? .7f : corso ? 1.1f : .95f));
        if (avenue && side>0 && street110::approach(way.id)) {
          float at=marsa_span::station({base.x,0,base.z});
          if (at>street110::full && at<-48) {
            // Keep the two lamps beside the flared mouth on the last
            // straight paving stones. The next pair sit on the crescent bays.
            if (at>-100 && at<-90) at=-100;
            bool east=way.id==street110::in;
            float outer=street110::section(at,east).outer;
            // Set the whole base on one surface, clear of the utility strip.
            float setback=at>-169 && at<-90 ? .84f : .55f;
            base=xz(marsa_span::point(at,outer+(east ? setback : -setback)));
            ly=at>-90 ? .20f : .12f;
          }
        }
        if (!atLeaf && !median && !inKey1Window(c, p)) {
          // The Diplomatic Club drive bend lamp stands at the back of its paving, off the apex (DriveLamp.hpp).
          // Any other seat, or a moved seat the usual checks refuse, keeps the generic base.
          const float yaw = yawOf(d) + (k == 3 && side < 0 ? PI : 0.f);
          drivelamp::Seat moved;
          if (!(drivelamp::seat(way, roadHalfWidth(way), {base.x, base.z}, moved) && c.tryLamp({moved.x, moved.z}, ly, k, yaw, id, wi)))
            c.tryLamp(base, ly, k, yaw, id, wi);
        }
        s += lampStep * (0.92f + 0.16f * hf(id, 1));
      }
      if (graded) continue;
      float step = corso ? 23.f : blvd ? 10.5f : rank >= 6 ? 15.f : 13.f;
      s = 4.f + step * hf(way.id, uint64_t(side + 9)) + (corso && side < 0 ? 11.f : 0.f);
      while (s < wk.L - 4) {
        V2 p, d; wk.at(s, p, d);
        if (corso || Ctx::gateway(p)) {   // street-tree pits on Corso Venezia (02 1049..1097); low formal edging on the gateway approach
          V2 n = side > 0 ? rightOf(d) : V2{d.z, -d.x};
          uint64_t id = uint64_t(way.id) * 977 + uint64_t(s * 3) + uint64_t(side + 2);
          if (corso) {
            if (!c.tryTree(p + n * (hw + 1.45f), 0.10f, hf(id, 31) < 0.7f ? 13 : 12, 0.9f + 0.2f * hf(id, 32), id, false, wi))
              c.tryShrub(p + n * (hw + 2.3f), 0.10f, hf(id, 33) < 0.3f ? 7 : 0, id, 0.8f + 0.25f * hf(id, 34), wi);
            c.hedgeLine({p + n * (hw + 2.75f) + d * 3.f, p + n * (hw + 2.75f) + d * 7.f}, 0, 0.5f, id, wi, 0.8f);   // foundation pieces, gaps for doors
          } else {
            if (hf(id, 35) < 0.5f) c.hedgeLine({p + n * (hw + 2.2f) - d * 3.f, p + n * (hw + 2.2f) + d * 3.f}, 0, 0.55f, id, wi, 0.7f);
            if (hf(id, 36) < 0.2f && c.tryShrub(p + n * (hw + 2.4f), 0.10f, 4 + int(hash32(id, 37) & 1), id, 1.3f, wi)) c.tryBed(p + n * (hw + 2.4f) + d * 1.7f, 0.08f, yawOf(d), 0, id + 3);
          }
          s += step * (0.8f + 0.4f * hf(id, 38));
          continue;
        }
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
void fillReach(Ctx& c, const Scene& sc) {
  using R = Ctx::Reach;
  auto fill = [&](uint32_t mesh, R& r) {
    for (const Vertex& v : sc.meshes[mesh].v) {
      if (v.p.y >= R::band * R::B) continue;
      float th = std::atan2(v.p.z, v.p.x); if (th < 0) th += 2 * PI;
      int a = std::min(R::A - 1, int(th / (2 * PI) * R::A)), b = std::clamp(int(v.p.y / R::band), 0, R::B - 1);
      r.r[a][b] = std::max(r.r[a][b], std::hypot(v.p.x, v.p.z));
    }
  };
  c.treeReach.assign(Kit::kTreeV, R{}); c.palmReach.assign(Kit::kPalmV, R{});
  for (int v = 0; v < Kit::kTreeV; v++) fill(c.kit.tree[v][0], c.treeReach[size_t(v)]);
  for (int v = 0; v < Kit::kPalmV; v++) fill(c.kit.palm[v][0], c.palmReach[size_t(v)]);
}
void buildKit(Scene& sc, Kit& k) {
  for (int v = 0; v < Kit::kTreeV; v++) { k.treeSpec[v] = familySpec(v); for (int l = 0; l < 3; l++) k.tree[v][l] = sc.add(makeTree(k.treeSpec[v], l)); }
  for (int v = 0; v < Kit::kPalmV; v++) {
    k.palmSpec[v] = palmSpecOf(v);
    for (int l = 0; l < 3; l++) { Mesh m = makePalm(k.palmSpec[v], l); if (v == 6) verge::whitewashFoot(m, verge::kWhitewashH); k.palm[v][l] = sc.add(std::move(m)); }
  }
  for (int v = 0; v < Kit::kHedgeV; v++) for (int l = 0; l < 2; l++) k.hedge[v][l] = sc.add(makeHedge(2.0f, k.hedgeH[v], 0.60f + 0.06f * float(v / 2) + 0.03f * float(v % 2), 900 + uint64_t(v), l));
  for (int v = 0; v < Kit::kShrubV; v++) for (int l = 0; l < 2; l++) k.shrub[v][l] = sc.add(makeShrub(v / 2, uint64_t(v % 2) + 1, l));
  for (int v = 0; v < Kit::kBedV; v++) for (int l = 0; l < 2; l++) k.bed[v][l] = sc.add(makeBed(v, 7 + uint64_t(v), l));
  k.tuft[0] = sc.add(makeTuft(0, 1)); k.tuft[1] = sc.add(makeTuft(2, 2)); k.tuft[2] = sc.add(makeTuft(0, 5)); k.tuft[3] = sc.add(makeTuft(1, 1)); k.tuft[4] = sc.add(makeTuft(1, 2));
  for (int kd = 0; kd < Kit::kLampV; kd++) for (int l = 0; l < 2; l++) k.lamp[kd][l] = sc.add(makeLantern(kd, l));
  for (int v = 0; v < 2; v++) k.bench[v] = sc.add(makeBench(v));
  using namespace abrajscape;
  for (int l = 0; l < 2; l++) {
    for (int v = 0; v < 2; v++) k.ab[v][l] = sc.add(makeAbrajHedge(2.0f, hedgeH, hedgeW, 940 + uint64_t(v), l));
    k.ab[2][l] = sc.add(makeAbrajCone(coneLoH, coneLoR, 31, l)); k.ab[3][l] = sc.add(makeAbrajCone(coneHiH, coneHiR, 32, l));
    for (int v = 0; v < 3; v++) k.ab[4 + v][l] = sc.add(makeAbrajRibbon(v, 60 + uint64_t(v), l));
    k.ab[7][l] = sc.add(makeDressedLamp(l));
    k.ab[8][l] = sc.add(makeAbrajHedge(2.0f, 0.75f, 0.9f, 950, l));
    for (int v = Kit::firstPole; v < Kit::kAbV; ++v) k.ab[v][l] = sc.add(makeGatewayPole(v - Kit::firstPole, l));
  }
  // After the shared kit on every map, so the slip's lamp controls keep identical mesh ids and bytes.
  for (int l = 0; l < 2; l++) k.lamp[Kit::kSlipStandard][l] = sc.add(makeLantern(Kit::kSlipStandard, l));
}

#include "PortoGarden.hpp"

void thin(Ctx& c) {
  // keep the instance budget: every placement costs 1..3 instances; shed the least important decoration first (deterministic)
  // Reserve a further 400 instances for the surveyed Pearl Boulevard
  // planting and standards added after this pass. Keep the same selection
  // on the main map and on the clock and boulevard control maps.
  const long cap = 61100;
  static const int mult[9] = {3, 3, 2, 2, 2, 1, 2, 1, 2};
  // Surveyed poles stand outside the decorative budget. Charge only the
  // generic lamps they replace so the bridge does not thin other districts.
  long total = mult[KLamp] * c.replacedLamps;
  for (const Plc& p : c.out) {
    if ((p.kind == KAbraj && p.variant >= 9) || (p.kind == KLamp && p.variant == Kit::kMalazLamp)) continue;
    total += mult[p.kind];
  }
  if (total <= cap) return;
  for (Kind kind : {KTuft, KHedge, KShrub, KBed}) {
    for (int pass = 0; pass < 3 && total > cap; pass++) {
      std::vector<Plc> keep; keep.reserve(c.out.size()); size_t seen = 0;
      for (const Plc& p : c.out) {
        if (p.kind == kind && ++seen > 400 && hash32(uint64_t(std::fabs(p.p.x) * 10) + 977 * uint64_t(std::fabs(p.p.z) * 10), pass) % 4 == 0 && total > cap &&
            // Leave the Porto approach to its site pass, including the
            // generic ground cover restored if the lagoon outline changes.
            !portogarden::conflicts(p.p)) {
          total -= mult[kind];
          if (kind == KTuft) --c.st.tufts;
          else if (kind == KHedge) --c.st.hedgeRuns;
          else if (kind == KShrub) --c.st.shrubs;
          else if (kind == KBed) --c.st.beds;
          continue;
        }
        keep.push_back(p);
      }
      c.out.swap(keep);
    }
  }
}

// Seat the existing placements on the graded triangles. Keep the surveyed
// palms and street lights on their original verge datum. The solids receive
// the same change of base before their normal crest lift.
void seatGarden(Ctx& c, const Scene& sc, const verge201::Grade& g) {
  if (!g.ok) return;
  for (Plc& p : c.out) {
    if (p.kind==KPalm || !g.garden(p.p)) continue;
    float y=g.surface(p.p);
    if (p.kind==KHedge) {
      Vec3 d=right(p.yaw);
      float a=g.surface(p.p-d), b=g.surface(p.p+d);
      p.roll=std::atan2(a-b,2.f);
      // Bury the bottom edge across the full thickness on sloping turf.
      for (float u : {-1.f,0.f,1.f}) for (float v : {-.34f,.34f})
        y=std::min(y,g.surface(p.p+d*u+forward(p.yaw)*v)+u*std::sin(p.roll));
      y+=.1f*p.scale.y-.015f;
    } else if (p.kind==KShrub || p.kind==KTuft) {
      Vec3 lo,hi;
      Geo::bounds(sc.meshes[p.kind==KShrub ? c.kit.shrub[p.variant][0] : c.kit.tuft[p.variant]],lo,hi);
      y-=lo.y*p.scale.y+.035f;
    } else if (p.kind==KLamp) y+=.015f;
    else if (p.kind==KBench) y-=.008f;
    else if (p.kind!=KTree) continue;
    p.p.y=y;
    if (p.kind==KTree || p.kind==KLamp || p.kind==KBench)
      for (auto& s : c.solids) if (s.p.x==p.p.x && s.p.z==p.p.z) s.p.y=y-c.crestLift(xz(s.p));
  }
}

#include "MarsaPalms.hpp"
#include "Garden201.hpp"
#include "AlhambraGarden.hpp"
#include "ClockGarden.hpp"

// Medina Centrale: the six open root bowls of the dry beds (MedinaBowls.hpp).
// Shared tree meshes only, no skyline chunk vertices. A bowl already holding
// another plant, pole, bench or parked car keeps it and gets no tree.
void placeMedinaBowls(Ctx& c, Scene& sc) {
  std::array<medina_bowls::Tree, 6> trees;
  if (!medina_bowls::bowls(c.w.map, trees)) return;
  for (const auto& t : trees) {
    V2 p = xz(t.foot);
    const TreeSpec& s = c.kit.treeSpec[t.variant];
    bool held = c.carNear(p);
    c.takenGrid.query(p, 4.f, [&](int i) {
      const Taken& o = c.taken[size_t(i)];
      if (o.kind != 5 && len2(p - o.p) < std::max(1.2f, o.kind <= 1 ? o.r : o.r + .5f)) held = true;
    });
    for (const LandscapeSolid& o : c.solids) if (len2(p - xz(o.p)) < 1.2f) held = true;
    if (held) continue;
    const uint32_t* ids = c.kit.tree[t.variant];
    sc.objects.push_back({ids[0], t.foot, t.yaw, t.scale, t.tint, 0, medina_bowls::lod0});
    sc.objects.push_back({ids[1], t.foot, t.yaw, t.scale, t.tint, medina_bowls::lod0 - 6, medina_bowls::lod1});
    sc.objects.push_back({ids[2], t.foot, t.yaw, t.scale, t.tint, medina_bowls::lod1 - 10, medina_bowls::end});
    c.take(p, s.crownR * t.scale.x, 0);
    c.solids.push_back({t.foot, s.trunkR * 1.1f * t.scale.x, LandscapeSolidKind::Trunk});
    c.st.trees++;
  }
}

}  // namespace
}  // namespace pearl
#include "NobiliGarden.hpp"
#define PEARL_BOULEVARDGARDEN_PLACE
#include "BoulevardGarden.hpp"   // Pearl Boulevard west slip: divider bed and lawn (docs/BoulevardGarden.md)
#define PEARL_BOULEVARDLAMPS_PLACE
#include "BoulevardLamps.hpp"   // the six swan-necks left of the same slip (docs/BoulevardLamps.md)
#define PEARL_CANALLAMPS_PLACE
#include "CanalLamps.hpp"   // Street 201 crest: measured west lanterns, garden path lantern (docs/CanalLamps.md)
#define PEARL_CANALVERGE_PLACE
#include "CanalVerge.hpp"   // Street 201 east of the Qanat bridge: hedge on the approach, understorey beyond the water (docs/CanalVerge.md)
#define PEARL_EASTDATES_PLACE
#include "EastDates.hpp"   // Pearl Boulevard east median: surveyed dates and dressed standards (docs/EastDates.md)
#define PEARL_SEVILLALAMP_PLACE
#include "SevillaLamp.hpp"   // the dressed standard at the Street 181 mouth (docs/SevillaLamp.md)
#define PEARL_VIVAPALMS_PLACE
#include "VivaPalms.hpp"   // Viva Bahriya roundabout island: the eight measured dates (docs/VivaPalms.md)
#define PEARL_PARKDATES_PLACE
#include "ParkDates.hpp"   // Street 100 park edge after the water garden: paving clearance, surveyed dates (docs/ParkDates.md)
#define PEARL_POOLCLEAR_PLACE
#include "PoolClear.hpp"   // park 1033522181 pool site: generic kit off the deck and out of the fence (docs/PoolClear.md)
#define PEARL_FASHTPALMS_PLACE
#include "FashtPalms.hpp"   // Floresta fountain: four drum dates, hedge collars, four topiary trees (docs/FashtPalms.md)
#define PEARL_SIGNVERGE_PLACE
#include "SignVerge.hpp"   // Floresta approach right verge: walk, lane and fringe clear of kit, standards kept (docs/SignVerge.md)
#define PEARL_ABRAJAPRON_PLACE
#include "AbrajApron.hpp"   // Al Safliya Street at the Abraj towers: kit off the measured booths, arch legs, board and kiosks
namespace pearl {
namespace {
#include "BoulevardMedian.hpp"
// Corso Venezia from the canal bridge to the split island (NobiliGarden.hpp). Runs after every other
// selection, so placements elsewhere keep their order, spacing and thinning. Generic trees, palms and
// lamps on both pavements and every lamp on the island give way to the surveyed fixtures; low plants
// are removed only where a new foot lands.
void placeNobili(Ctx& c, const Scene& sc) {
  namespace ng = nobiligarden;
  if (!ng::present(c.w.map)) return;
  auto underFoot = [](Vec3 p) {
    for (const auto& s : ng::kSite) if (len2(xz(p) - V2{s.foot.x, s.foot.z}) < 1.6f) return true;
    return false;
  };
  auto solidKind = [](Kind k) { return k == KTree ? LandscapeSolidKind::Trunk : k == KPalm ? LandscapeSolidKind::PalmTrunk : LandscapeSolidKind::Lamp; };
  std::erase_if(c.out, [&](const Plc& p) {
    bool gone = false;
    switch (p.kind) {
      case KTree: case KPalm: gone = ng::cleared(p.p) || underFoot(p.p); break;
      case KLamp: gone = ng::cleared(p.p) || ng::island(p.p) || underFoot(p.p); break;
      case KShrub: case KTuft: case KBed: case KHedge: gone = underFoot(p.p); break;
      default: break;
    }
    if (!gone) return false;
    switch (p.kind) {
      case KTree: --c.st.trees; break; case KPalm: --c.st.palms; break; case KLamp: --c.st.lamps; break;
      case KShrub: --c.st.shrubs; break; case KTuft: --c.st.tufts; break; case KBed: --c.st.beds; break;
      case KHedge: --c.st.hedgeRuns; break; default: break;
    }
    if (p.kind == KTree || p.kind == KPalm || p.kind == KLamp) {
      const LandscapeSolidKind sk = solidKind(p.kind);
      std::erase_if(c.solids, [&](const LandscapeSolid& s) { return s.kind == sk && s.p.x == p.p.x && s.p.z == p.p.z; });
    }
    return true;
  });
  for (const auto& s : ng::kSite) {
    const V2 p{s.foot.x, s.foot.z};
    if (s.what == ng::Fixture::Lamp) {
      c.add(KLamp, s.variant, p, s.y, ng::roadYaw() + s.yaw, {1, 1, 1}, {1, 1, 1});
      c.take(p, .25f, 2);
      c.solids.push_back({{p.x, s.y, p.z}, .22f, LandscapeSolidKind::Lamp});
      ++c.st.lamps;
    } else {
      const float yaw = ng::treeYaw(sc.meshes[c.kit.tree[s.variant][0]], s, c.w.map);
      const TreeSpec& t = c.kit.treeSpec[s.variant];
      c.add(KTree, s.variant, p, s.y, yaw, {s.scale, s.sy, s.scale}, {.97f, .98f, .95f});
      c.take(p, std::min(t.crownR * s.scale, 3.4f), 0);
      c.solids.push_back({{p.x, s.y, p.z}, t.trunkR * 1.1f * s.scale, LandscapeSolidKind::Trunk});
      ++c.st.trees;
    }
  }
}

void emit(Ctx& c, Scene& sc, bool westGarden) {
  // Keep reservations and thinning identical elsewhere on the island.
  if (westGarden) {
    size_t removed = std::erase_if(c.out, [](const Plc& p) {
      return p.kind == KHedge && p.variant < 2 && westgarden::replaced(p.p);
    });
    c.st.hedgeRuns -= removed;
    c.st.key1Items -= removed;
  }
  const Kit& k = c.kit;
  auto inst = [&](uint32_t mesh, const Plc& p, Vec3 scale, float nearD, float farD) {
    Instance i; i.mesh = mesh; i.p = p.p; i.yaw = p.yaw; i.roll = p.roll; i.scale = scale; i.tint = p.tint; i.nearD = nearD; i.farD = farD; sc.objects.push_back(i);
  };
  struct Cell { Mesh m; V2 centre; };
  std::unordered_map<int64_t, Cell> chunks; const float cs = 150.f;
  auto skyline = [&](Vec3 p) -> Cell& {
    int ix = int(std::floor(p.x / cs)), iz = int(std::floor(p.z / cs));
    Cell& cell = chunks[(int64_t(ix) + 10000) * 100003 + iz];
    cell.centre = {(float(ix) + 0.5f) * cs, (float(iz) + 0.5f) * cs};
    return cell;
  };
  const bool porto = portogarden::place(c, sc);
  for (const Plc& p : c.out) {
    if (porto && portogarden::omit(c, p)) {
      // A removed tree can be the first in its cell. Preserve insertion
      // order and hence unrelated mesh IDs without appending its crown.
      if (p.kind == KTree || p.kind == KPalm) skyline(p.p);
      continue;
    }
    switch (p.kind) {
      case KTree: {
        inst(k.tree[p.variant][0], p, p.scale, 0, 58 * p.detail);
        inst(k.tree[p.variant][1], p, p.scale, 52 * p.detail, 195 * p.detail);
        inst(k.tree[p.variant][2], p, p.scale, 185 * p.detail, 730);
        Cell& cell = skyline(p.p);
        const TreeSpec& s = k.treeSpec[p.variant];
        appendFarTree(cell.m, {p.p.x - cell.centre.x, p.p.y, p.p.z - cell.centre.z}, s.crownR * p.scale.x, s.crownH * p.scale.y, s.trunkH * p.scale.y, p.yaw, {p.tint.x * s.tintR, p.tint.y * s.tintG, p.tint.z * s.tintB}, s.leaf);
        break;
      }
      case KPalm: {
        inst(k.palm[p.variant][0], p, p.scale, 0, 52 * p.detail);
        inst(k.palm[p.variant][1], p, p.scale, 46 * p.detail, 175 * p.detail);
        inst(k.palm[p.variant][2], p, p.scale, 165 * p.detail, 680);
        Cell& cell = skyline(p.p);
        appendFarPalm(cell.m, {p.p.x - cell.centre.x, p.p.y, p.p.z - cell.centre.z}, k.palmSpec[p.variant].height * p.scale.y, p.yaw, p.tint);
        break;
      }
      case KHedge: inst(k.hedge[p.variant][0], p, p.scale, 0, 46); inst(k.hedge[p.variant][1], p, p.scale, 40, 420); break;
      case KShrub: inst(k.shrub[p.variant][0], p, p.scale, 0, 40); inst(k.shrub[p.variant][1], p, p.scale, 34, 280); break;
      case KBed: inst(k.bed[p.variant][0], p, p.scale, 0, 34); inst(k.bed[p.variant][1], p, p.scale, 30, 210); break;
      case KTuft: inst(k.tuft[p.variant], p, p.scale, 0, 85); break;
      case KLamp: if (p.variant >= 3) { inst(k.lamp[p.variant][0], p, p.scale, 0, 95); inst(k.lamp[p.variant][1], p, p.scale, 88, 560); } else { inst(k.lamp[p.variant][0], p, p.scale, 0, 72); inst(k.lamp[p.variant][1], p, p.scale, 66, 400); } break;
      case KBench: inst(k.bench[p.variant], p, p.scale, 0, 140); break;
      case KAbraj: {   // hedges, cones and flowers hand over at 60/150 m; lamps keep the swan-neck bands
        static const float nearF[Kit::kAbV] = {60, 60, 70, 70, 36, 36, 36, 95, 55, 95, 95, 95, 95}, farF[Kit::kAbV] = {480, 480, 520, 520, 190, 190, 190, 560, 420, 560, 600, 580, 580};
        inst(k.ab[p.variant][0], p, p.scale, 0, nearF[p.variant]); inst(k.ab[p.variant][1], p, p.scale, nearF[p.variant] - 6, farF[p.variant]); break;
      }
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
const AbrajLandscapeStats& abrajLandscapeStats() { return g_abraj; }
const gatewaypoles::Stats& gatewaypoles::stats() { return g_gate; }
const vergeclear::Stats& vergeclear::stats() { return g_vc; }

landscape::pack::Layer landscape::pack::populate(Scene& scene, const MapData& map) {
  auto ctx = std::make_unique<Ctx>(map);
  Ctx& c = *ctx;
  size_t m0 = scene.meshes.size(), o0 = scene.objects.size();
  g_vc = {};
  indexWorld(c, map);
  c.loadAvoid();
  buildKit(scene, c.kit);
  fillReach(c, scene);
  placeKey1(c);
  placeGate(c);
  placeGateway(c);
  placeAbraj(c);
  placeGatewayPoles(c);
  placeMalaz(c, scene);
  placeMapped(c);
  placeMedians(c);
  placeRoundabouts(c);
  placeRoadside(c);
  placeAreas(c);
  seatGarden(c,scene,verge201::Grade(map));
  bool westGarden = westgarden::present(map);
  thin(c);
  auto uprights = marsa_palms::place(c, scene);
  bool gardenFork = garden201::place(c, scene);
  canallamps_place::place(c);   // after Garden201, whose near west standard is head e
  canalverge_place::place(c, scene);   // after the crest lamps and Garden201 stems it keeps clear of
  // Resolve only the intersecting Corso trees, after all site selections.
  if (c.lions) {
    const Vec3 from = venezia::houses::frontPit(), to = venezia::houses::rearPit();
    auto conflicts = [&](const Plc& p) {
      return p.kind == KTree && venezia::houses::treeConflict(p.p, p.yaw, p.scale, scene.meshes[c.kit.tree[p.variant][0]]);
    };
    auto stem = [](const LandscapeSolid& s, Vec3 p) {
      return s.kind == LandscapeSolidKind::Trunk && s.p.x == p.x && s.p.z == p.z;
    };
    for (Plc& p : c.out) if (length(p.p - from) < .15f && conflicts(p) &&
        c.groundOk(xz(to), 4.6f, -1, 3.f, 1.5f) && c.spacingOk(xz(to), c.kit.treeSpec[p.variant].crownR * p.scale.x, 0)) {
      for (auto& s : c.solids) if (stem(s, p.p)) s.p = to;
      p.p = to;
    }
    c.st.trees -= std::erase_if(c.out, [&](const Plc& p) {
      if (!conflicts(p)) return false;
      std::erase_if(c.solids, [&](const LandscapeSolid& s) { return stem(s, p.p); });
      return true;
    });
  }
  clockgarden::place(c, scene);
  placeMedinaBowls(c, scene);
  placeNobili(c, scene);
  auto boulevardBeds = boulevard_site::place(c, scene);
  boulevard_lamps::place(c);
  emit(c, scene, westGarden);
  alhambra::build(c, scene, o0);
  isolagarden::build(scene, map, c.kit, c.solids);   // Isola Dana islets (x > 2300), appended after the older placement
  marsa_palms::finish(scene, uprights);
  marsa_forecourt::build(scene, map);
  venezia::houses::build(scene, map, c.lions);
  if (gardenFork) garden201::limb(scene);
  // The garden appends its private meshes after the shared kit and all other sites.
  if (westGarden)
    westgarden::build(scene, c.kit, c.solids, c.st, [&](Vec3 p) { return c.carNear(xz(p)); });
  boulevard_site::finish(scene, boulevardBeds);   // after every other mesh
  boulevard_median::place(c, scene);
  eastdates_place::place(c, scene, o0);   // last: replaces only the generic median kit on its measured stretch
  sevillalamp_place::place(c, scene, o0);   // then the one standard at the Street 181 mouth, on the same kit and dressing
  vivapalms_place::place(c, scene, o0);   // then the roundabout island: generic kit out, eight measured dates in
  parkdates_place::place(c, scene, o0);   // then the right park edge after the water garden: paving clear, dates in
  poolclear_place::place(c, scene, o0);   // then the pool site behind it: generic kit off the deck and the fence line
  fashtpalms_place::place(c, scene, o0);   // then the Floresta fountain island: generic kit out, drum dates and topiary in
  signverge_place::place(c, scene, o0);   // then the Floresta approach right verge: walk and lane clear, fringe palms out
  abrajapron_place::place(c, scene, o0);   // then Al Safliya Street at the Abraj towers: open walk round booths, arch, board, kiosks
  for (LandscapeSolid& s : c.solids) s.p.y += c.crestLift(xz(s.p));   // solids report the same graded base as their instances
  g_solids = std::move(c.solids); g_avoid.clear();
  Layer layer{m0, c.st, {}};
  layer.stats.meshes = scene.meshes.size() - m0;
  layer.stats.instances = scene.objects.size() - o0;
  for (int v = Kit::firstPole; v < Kit::kAbV; ++v)
    for (uint32_t id : c.kit.ab[v]) layer.poles.push_back(id);
  return layer;
}

void buildLandscape(Scene& scene, const MapData& map) {
  auto layer = landscape::pack::populate(scene, map);
  layer.pack(scene);
  LandscapeStats& st = layer.stats;
  for (size_t i = layer.firstMesh; i < scene.meshes.size(); ++i) {
    const Mesh& m = scene.meshes[i];
    st.vertices += m.v.size();
    st.triangles += m.i.size() / 3;
    st.meshBytes += m.v.size() * sizeof(Vertex) + m.i.size() * sizeof(uint32_t);
  }
  g_stats = st;
}
}  // namespace pearl
