// Drivable road surface layer: carriageways, junctions, kerbs, implicit pavement, markings, bridges and tunnels.
// Portable C++23. Widths, lanes and deck heights come from MotionRoad.hpp so the drawn road is the driven road.
// Design notes: docs/Roads.md.
#include "Roads.hpp"
#include "Geo.hpp"
#include "MotionRoad.hpp"
#include "CanalDeck.hpp"
#include "GewanSplitter.hpp"
#include "GewanWalls.hpp"
#include "RoadFaces.hpp"
#include "MalazBorder.hpp"
#include "MarsaSpan.hpp"
#include "Street110.hpp"
#include "RoadsUnderpass.hpp"
#include "TurningCircle.hpp"
#include "ParkGrade.hpp"
#include "DrivewayTurf.hpp"
#include "Street201Paint.hpp"
#include "RoadPaint.hpp"
#include "BoulevardGarden.hpp"  // recorded slip and main road traces
#include "VeneziaRail.hpp"
#include "RoadIron.hpp"
#include "AbrajApron.hpp"  // booth frame F of way 618291767 (docs/SafliyaRail.md)
#include <chrono>
#include <cstdio>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <functional>
#include <map>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

namespace pearl {
namespace roads_detail {

constexpr float kPi = 3.14159265f;
constexpr float kKerbH = 0.12f, kKerbW = 0.24f, kMarkY = 0.010f, kDecalY = 0.005f;
constexpr float kChunk = 120.f, kFarChunk = 240.f, kDetailFar = 1100.f, kMarkFar = 650.f, kDecalFar = 260.f;
const Vec3 kUp{0, 1, 0};
// Planted Marsa Malaz embankment (k7) and the Corso Venezia road bridge (02 1073).
constexpr int64_t kMarsaCauseway = 256498989, kCorsoBridge = 772666942;
// Ras Saihan bridge to Isola Dana: low causeway span with its own piers and abutments (docs/RoadSpan.md).
constexpr int64_t kRasSaihan = 251205915;
// Crossing layout along the chain from the crossing centre: plain zone (zebra, give-way line) then zigzag (Q_0882).
constexpr float kZZ0 = 3.0f, kZZ1 = 10.5f;

// ---------- deterministic noise ----------
inline uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
inline float hashf(int a, int b, int c = 0) { return float(hash32(uint32_t(a) * 73856093U ^ hash32(uint32_t(b) * 19349663U ^ uint32_t(c) * 83492791U)) & 0xffffff) / float(0xffffff); }
inline float vnoise(float x, float z) {
  int ix = int(std::floor(x)), iz = int(std::floor(z)); float fx = x - ix, fz = z - iz;
  fx = fx * fx * (3 - 2 * fx); fz = fz * fz * (3 - 2 * fz);
  float a = hashf(ix, iz), b = hashf(ix + 1, iz), c = hashf(ix, iz + 1), d = hashf(ix + 1, iz + 1);
  return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fz;
}
// Asphalt tint: dark aggregate with large faint tonal drift (old and new lay), sRGB 0-1.
inline Color asphaltTint(float x, float z, float k = 1, bool fans = false) {
  float n = 0.62f * vnoise(x / 37.f, z / 37.f) + 0.38f * vnoise(x / 9.f + 17, z / 9.f - 5);
  float l = (0.315f + 0.06f * (n - 0.5f)) * k;
  // AlhambraStone.metal.h reads this neutral sRGB pair on surveyed roads.
  // Keep a hint of the old variation so distinct vertices stay distinct
  // during chunk compaction. UVs and the Asphalt contact surface stay put.
  if (fans) return {.50f, .495f, .485f + .15f*(l-.315f)};
  return {l * 0.985f, l, l * 1.03f};
}
inline Vec3 lerp(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }
inline Vec3 flat(Vec3 a) { return {a.x, 0, a.z}; }
inline float dist2d(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
inline Vec3 perpR(Vec3 d) { return {-d.z, 0, d.x}; }  // right of travel (contract: right(yaw))
inline Vec3 unit2(Vec3 d) { float l = std::hypot(d.x, d.z); return l > 1e-9f ? Vec3{d.x / l, 0, d.z / l} : Vec3{0, 0, -1}; }

// ---------- chunked mesh sink ----------
struct Sink {
  float size; float nearD, farD;
  std::map<std::pair<int, int>, Mesh> chunks;
  Mesh& at(Vec3 p) { return chunks[{int(std::floor(p.x / size)), int(std::floor(p.z / size))}]; }
};
inline uint32_t V(Mesh& m, Vec3 p, Vec3 n, float u, float v, Color c, Material mt) {
  m.v.push_back(Vertex{p, n, u, v, c, uint32_t(mt)}); return uint32_t(m.v.size() - 1);
}
// Triangle wound to agree with the first vertex normal; degenerate ones dropped.
inline void T(Mesh& m, uint32_t a, uint32_t b, uint32_t c) {
  Vec3 fn = cross(m.v[b].p - m.v[a].p, m.v[c].p - m.v[a].p);
  if (dot(fn, fn) < 1e-6f) return;  // under 5 cm2: drop (sign unstable once moved to chunk-local coordinates)
  Vec3 ns = m.v[a].n + m.v[b].n + m.v[c].n;
  if (dot(fn, ns) < 0) { std::swap(b, c); fn = -fn; }
  // folded or twisted strip pieces (inside of very tight curves) would disagree with their normals: drop them
  if (dot(unit(fn), unit(ns)) <= 0.35f) return;
  m.i.push_back(a); m.i.push_back(b); m.i.push_back(c);
}
inline void Q(Mesh& m, uint32_t a, uint32_t b, uint32_t c, uint32_t d) { T(m, a, b, c); T(m, a, c, d); }
// Six wall columns, in pairs: street side upwards, coping, outer side downwards.
struct WallBand { RoadFaces faces; size_t first = 0; };
// Rows of equal length; quads between consecutive rows where link[j] joins column j and j+1. Chunk by row midpoint.
void strip(Sink& s, const std::vector<std::vector<Vertex>>& rows, const std::vector<char>& link, bool closed = false,
           WallBand wall = {}) {
  size_t M = rows.size(); if (M < 2) return;
  size_t N = rows[0].size();
  Mesh* last = nullptr; uint32_t base = 0;
  size_t segs = closed ? M : M - 1;
  for (size_t i = 0; i < segs; i++) {
    const auto& A = rows[i]; const auto& B = rows[(i + 1) % M];
    Vec3 mid = (A[0].p + B[N - 1].p) * 0.5f;
    Mesh& m = s.at(mid);
    uint32_t a0;
    if (&m == last) a0 = base; else { a0 = uint32_t(m.v.size()); for (auto& v : A) m.v.push_back(v); }
    uint32_t b0 = uint32_t(m.v.size()); for (auto& v : B) m.v.push_back(v);
    bool front = false;
    for (size_t j = 0; j + 1 < N; j++) if (link[j]) {
      size_t before = m.i.size();
      Q(m, a0 + j, a0 + j + 1, b0 + j + 1, b0 + j);
      // Keep only complete rendered quads. A collapsed crest must not
      // leave a freestanding outer fence where the walk meets the ground.
      if (!wall.faces.out || m.i.size()!=before+6) continue;
      if (j==wall.first)
        front = wall.faces.add(A[j+1].p,B[j+1].p,A[j].p.y,B[j].p.y);
      if (front && j==wall.first+4)
        wall.faces.add(A[j].p,B[j].p,A[j+1].p.y,B[j+1].p.y);
    }
    last = &m; base = b0;
    if (closed && i + 1 == segs) last = nullptr;
  }
}
inline Vertex VX(Vec3 p, Vec3 n, float u, float v, Color c, Material mt) { return Vertex{p, n, u, v, c, uint32_t(mt)}; }
void box(Mesh& m, Vec3 c, Vec3 X, Vec3 Z, Vec3 half, Color col, Material mt) {  // X,Z horizontal unit axes
  Vec3 ax[3] = {X, kUp, Z}; float h[3] = {half.x, half.y, half.z};
  for (int f = 0; f < 3; f++) for (int sgn = -1; sgn <= 1; sgn += 2) {
    Vec3 N = ax[f] * float(sgn); Vec3 A = ax[(f + 1) % 3], B = ax[(f + 2) % 3];
    float ha = h[(f + 1) % 3], hb = h[(f + 2) % 3]; Vec3 o = c + N * h[f];
    uint32_t i0 = V(m, o - A * ha - B * hb, N, 0, 0, col, mt), i1 = V(m, o + A * ha - B * hb, N, 2 * ha, 0, col, mt);
    uint32_t i2 = V(m, o + A * ha + B * hb, N, 2 * ha, 2 * hb, col, mt), i3 = V(m, o - A * ha + B * hb, N, 0, 2 * hb, col, mt);
    Q(m, i0, i1, i2, i3);
  }
}
// Flat decal triangle list in a local frame (P origin, R right, F forward), lifted by dy along the up normal.
void flatPoly(Mesh& m, const std::vector<Vec3>& ring, Vec3 n, Color col, Material mt, float uvScale = 1) {
  auto tr = Geo::triangulate(ring);
  uint32_t b = uint32_t(m.v.size());
  for (Vec3 p : ring) V(m, p, n, p.x * uvScale, p.z * uvScale, col, mt);
  for (size_t k = 0; k + 2 < tr.size(); k += 3) T(m, b + tr[k], b + tr[k + 1], b + tr[k + 2]);
}

// ---------- road model ----------
inline bool fanStone(const Way& w) {
  switch (w.id) {
    case 251387765: case 251387767: case 251387768: case 489627505:
    case 1027464934: case 1027464935: case 251387773: case 251387774: case 1027464936:
      return w.get("surface")=="paving_stones";
    default: return false;
  }
}
struct Road {
  const Way* w = nullptr; float hw = 3, lw = 3, L = 0; int lanes = 1, rank = 5; bool one = false, bridge = false, tunnel = false, round = false;
  float pave = 2.4f; bool paveL = true, paveR = true; bool service = false;
  bool fans = false;
  std::vector<float> cum;
};
inline bool malazProfile(const Road& r) {
  return r.w->id==kMarsaCauseway && r.w->pts.size()==2 && std::abs(r.L-145.69f)<.1f &&
         std::abs(r.hw-3.1f)<.01f && r.paveL && r.paveR && !r.bridge && !r.tunnel;
}
// The detailed underpass profile (RoadsUnderpass.hpp): Pearl Boulevard under the Abraj roundabout. Car park drives,
// service tunnels and the other mapped tunnels keep the plain wall; the road layer has about 0.4 MB of its 95 MB left.
inline bool heavyTunnel(const Road& r) { return isAbrajUnderpass(*r.w); }

// Project the surveyed paint onto the finished fork, including triangles
// between the trimmed arms. Nearest-centreline sampling alone loses the
// chevrons on the rising junction. Index only the short, low entrance band.
struct EntranceSurface {
  struct Face { Vec3 a, b, c; };
  std::map<int, std::vector<Face>> bins;
  explicit EntranceSurface(const Sink& surface) {
    for (const auto& [key, m] : surface.chunks) {
      float x0 = key.first*surface.size, z0 = key.second*surface.size;
      if (x0+surface.size < -2150 || x0 > -1430 || z0+surface.size < -340 || z0 > -140) continue;
      for (size_t k = 0; k < m.i.size(); k += 3) {
        const Vertex& v = m.v[m.i[k]];
        if (v.mat != Asphalt || v.p.y < -.1f || v.p.y > 3.f) continue;
        Vec3 a = v.p, b = m.v[m.i[k+1]].p, c = m.v[m.i[k+2]].p;
        for (int x = int(std::floor(std::min({a.x,b.x,c.x})/5)); x <= int(std::floor(std::max({a.x,b.x,c.x})/5)); ++x)
          bins[x].push_back({a,b,c});
      }
    }
  }
  Vec3 lift(Vec3 p, float h = kMarkY) const {
    float y = -1.e6f;
    auto it = bins.find(int(std::floor(p.x/5)));
    if (it != bins.end()) for (const auto& f : it->second) {
      Vec3 u = f.b-f.a, v = f.c-f.a, q = p-f.a;
      float det = u.x*v.z - u.z*v.x;
      if (std::fabs(det) < 1e-6f) continue;
      float b = (q.x*v.z-q.z*v.x)/det, c = (u.x*q.z-u.z*q.x)/det;
      if (b < -.0001f || c < -.0001f || b+c > 1.0001f) continue;
      float level = f.a.y + b*u.y + c*v.y;
      if (std::fabs(level-p.y) < .35f) y = std::max(y,level);
    }
    p.y = (y < -1e5f ? p.y : y) + h;
    return p;
  }
};
struct CV { Vec3 p; int r; float s; bool fwd; };       // chain vertex: position (y = deck), road, arc length on way, chain follows way?
struct Chain {
  std::vector<CV> v; std::vector<float> a; float len = 0; bool closed = false;
  int nodeA = -1, nodeB = -1; float trimA = 0, trimB = 0;
};
struct Crossing { int chain; float s; Vec3 p; bool zigzag; bool table; };  // zigzag: with the approach zigzags (kZZ0..kZZ1)
struct Frame { Vec3 p, t, r; float hw; int road; bool fwd; float g; };

inline uint64_t nodeKey(Vec3 p) { uint32_t a, b; float x = p.x + 0.f, z = p.z + 0.f; std::memcpy(&a, &x, 4); std::memcpy(&b, &z, 4); return (uint64_t(a) << 32) | b; }

Frame frameAt(const Chain& c, const std::vector<Road>& R, float s) {
  s = std::clamp(s, 0.f, c.len);
  size_t i = size_t(std::upper_bound(c.a.begin(), c.a.end(), s) - c.a.begin());
  if (i == 0) i = 1;
  if (i >= c.v.size()) i = c.v.size() - 1;
  const CV &A = c.v[i - 1], &B = c.v[i];
  float l = c.a[i] - c.a[i - 1]; float f = l > 1e-6f ? (s - c.a[i - 1]) / l : 0;
  Frame fr; fr.p = lerp(A.p, B.p, f); fr.t = unit2(B.p - A.p); fr.r = perpR(fr.t);
  fr.road = B.r; fr.fwd = B.fwd; fr.hw = R[B.r].hw; fr.g = l > 1e-6f ? (B.p.y - A.p.y) / l : 0;
  return fr;
}

// ---------- coverage grid (carriageways and junction patches) ----------
struct Cover {
  struct Seg { Vec3 a, b; float hw; int chain; int road = -1; bool fwd = true; };
  struct Poly { std::vector<Vec3> ring; float y, x0, x1, z0, z1; };
  float cell = 16;
  std::unordered_map<uint64_t, std::vector<int>> segGrid, polyGrid;
  std::vector<Seg> segs; std::vector<Poly> polys;
  static uint64_t ck(int x, int z) { return (uint64_t(uint32_t(x)) << 32) | uint32_t(z); }
  void addSeg(Vec3 a, Vec3 b, float hw, int chain, int road = -1, bool fwd = true) {
    int id = int(segs.size()); segs.push_back({a, b, hw, chain, road, fwd});
    float m = hw + 1;
    int x0 = int(std::floor((std::min(a.x, b.x) - m) / cell)), x1 = int(std::floor((std::max(a.x, b.x) + m) / cell));
    int z0 = int(std::floor((std::min(a.z, b.z) - m) / cell)), z1 = int(std::floor((std::max(a.z, b.z) + m) / cell));
    for (int x = x0; x <= x1; x++) for (int z = z0; z <= z1; z++) segGrid[ck(x, z)].push_back(id);
  }
  void addPoly(const std::vector<Vec3>& ring, float y) {
    Poly p{ring, y, 1e9f, -1e9f, 1e9f, -1e9f};
    for (Vec3 q : ring) { p.x0 = std::min(p.x0, q.x); p.x1 = std::max(p.x1, q.x); p.z0 = std::min(p.z0, q.z); p.z1 = std::max(p.z1, q.z); }
    int id = int(polys.size()); polys.push_back(std::move(p)); const Poly& P = polys.back();
    for (int x = int(std::floor(P.x0 / cell)); x <= int(std::floor(P.x1 / cell)); x++)
      for (int z = int(std::floor(P.z0 / cell)); z <= int(std::floor(P.z1 / cell)); z++) polyGrid[ck(x, z)].push_back(id);
  }
  static bool inRing(const std::vector<Vec3>& r, float x, float z) {
    bool in = false;
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
      if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) in = !in;
    return in;
  }
  // Which carriageway covers p (decks within 2 m of p.y): segment id, -2 for a junction patch, -1 for none. qy: its deck.
  int segAt(Vec3 p, int skipChain, float* qy = nullptr) const {
    int cx = int(std::floor(p.x / cell)), cz = int(std::floor(p.z / cell));
    auto it = segGrid.find(ck(cx, cz));
    if (it != segGrid.end()) for (int id : it->second) {
      const Seg& s = segs[id]; if (s.chain == skipChain) continue;
      Vec3 d = flat(s.b - s.a); float L2 = dot(d, d);
      float t = L2 > 1e-9f ? std::clamp(dot(flat(p - s.a), d) / L2, 0.f, 1.f) : 0;
      Vec3 q = s.a + (s.b - s.a) * t;
      if (std::fabs(q.y - p.y) > 2.0f || dist2d(p, q) >= s.hw) continue;
      if (qy) *qy = q.y;
      return id;
    }
    auto jt = polyGrid.find(ck(cx, cz));
    if (jt != polyGrid.end()) for (int id : jt->second) {
      const Poly& P = polys[id];
      if (std::fabs(P.y - p.y) > 2.0f || p.x < P.x0 || p.x > P.x1 || p.z < P.z0 || p.z > P.z1) continue;
      if (inRing(P.ring, p.x, p.z)) { if (qy) *qy = P.y; return -2; }
    }
    return -1;
  }
  // signed clearance: how far inside a carriageway (positive) the point is, ignoring deck levels more than 2 m away
  bool covered(Vec3 p, float inset = 0.05f, float extra = 0) const {
    // Segments are indexed 1 m past their edge. A longer reach can start in a neighbouring cell.
    const float more = std::max(0.f, extra - inset - 1);
    const int x1 = int(std::floor((p.x + more) / cell)), z1 = int(std::floor((p.z + more) / cell));
    for (int x = int(std::floor((p.x - more) / cell)); x <= x1; x++) for (int z = int(std::floor((p.z - more) / cell)); z <= z1; z++) {
      auto it = segGrid.find(ck(x, z));
      if (it != segGrid.end()) for (int id : it->second) {
        const Seg& s = segs[id];
        Vec3 d = flat(s.b - s.a); float L2 = dot(d, d);
        float t = L2 > 1e-9f ? std::clamp(dot(flat(p - s.a), d) / L2, 0.f, 1.f) : 0;
        Vec3 q = s.a + (s.b - s.a) * t;
        if (std::fabs(q.y - p.y) > 2.0f) continue;
        if (dist2d(p, q) < s.hw - inset + extra) return true;
      }
    }
    auto jt = polyGrid.find(ck(int(std::floor(p.x / cell)), int(std::floor(p.z / cell))));
    if (jt != polyGrid.end()) for (int id : jt->second) {
      const Poly& P = polys[id];
      if (std::fabs(P.y - p.y) > 2.0f || p.x < P.x0 || p.x > P.x1 || p.z < P.z0 || p.z > P.z1) continue;
      if (inRing(P.ring, p.x, p.z)) return true;
    }
    return false;
  }
};

// ---------- builder ----------
#include "MarsaPlaza.hpp"  // Street 110 throughabout at Porto Arabia (namespace marsa)
#include "MarsaPaving.hpp"
#include "QuartierKerb.hpp"
#include "AbrajSlip.hpp"
#include "SlipReturns.hpp"
#include "LaneFlare.hpp"
#include "HayrTaper.hpp"
#include "LaneJoins.hpp"
#include "BoulevardShoulder.hpp"
#include "SlipLawn.hpp"
#include "SlipParapet.hpp"
#include "CanalPiers.hpp"
#include "BoulevardMerge.hpp"
#include "SevillaIsland.hpp"  // Sevilla Street slip gore and splitter (docs/SevillaIsland.md)
#include "TeatroApron.hpp"
#include "MedinaBox.hpp"
#include "MedinaClear.hpp"
#include "MedinaBars.hpp"
#include "EastPaint.hpp"

struct Builder {
  const MapData& map;
  QuartierKerb quartier;
  AbrajSlip abrajSlip;
  SlipReturns slipReturns;
  LaneFlare laneFlare;
  HayrTaper hayrTaper;
  LaneJoins laneJoins;
  BoulevardMerge boulevardMerge;
  sevillaisland::Island sevillaIsland;
  SlipParapet slipParapet;
  CanalPiers canalPiers;
  TeatroApron teatroApron;  // Corso Venezia garage apron at Teatro Palazzo 4 (TeatroApron.hpp)
  eastpaint::Plan eastPaint;  // eastbound Pearl Boulevard borders and teeth (EastPaint.hpp)
  RoadFaces faces;
  marsa_span::Span span;
  marsa::passage::Opening gate;
  const bool regisDrive = regis::matches(map);
  const bool street110On = street110::present(map);
  marsa::Beds avenueBeds;
  // Use the same edge rows and chunk grid for both street ribbons.
  // Matching bounds let one LOD take over exactly where the other ends.
  Sink avenueNear{kChunk,0,kDetailFar,{}}, avenueFar{kChunk,kDetailFar,9000,{}};
  Sink avenueGround{kChunk,0,9000,{}}; // one continuous kerb and lawn through the handoff
  std::vector<Road> roads;
  std::vector<Chain> chains;
  std::unordered_map<uint64_t, int> nodeOf;
  std::vector<Vec3> nodeP; std::vector<int> nodeBranches;
  Cover cover;
  std::vector<Crossing> crossings;
  Sink detail{kChunk, 0, kDetailFar, {}}, marks{kChunk, 0, kMarkFar, {}}, decals{kChunk, 0, kDecalFar, {}}, far{kFarChunk, kDetailFar * 0.92f, 9000.f, {}};
  RoadsStats st;
  std::vector<malazborder::Bank> malazBanks;
  Sink malazKerbs{kChunk,0,malazborder::reach,{}};
  std::vector<std::vector<Vec3>> trenchRings;
  verge201::Park park = verge201::load(map);  // Street 201 park verge (Street201Verge.hpp)
  verge201::Grade grade{map};
  verge201::DrivewayTurf opening{map,grade};
  street201paint::Plan street201{map};  // Street 201 approach to the first zebra (Street201Paint.hpp)
  // Surveyed garden. Keep the exact back edges generated by the street,
  // junction and driveway, including the two transitions to dropped kerbs.
  struct Bank {
    std::vector<Vec3> street, corner, drive;
    Vec3 flat{}, toe{}, kerb{};
  } southBank, northBank;
  float lawnM = 0, dustM = 0, toeMax = 0;

  explicit Builder(const MapData& m) : map(m) {}

  void collectRoads() {
    for (const Way& w : map.ways) {
      if (w.get("pearl") != "road" || w.pts.size() < 2 || w.get("area") == "yes") continue;
      Road r; r.w = &w; r.hw = roadHalfWidth(w); r.lw = laneWidth(w); r.L = wayLength(w); r.lanes = lanesPerDirection(w);
      r.rank = roadRank(w); r.one = isOneway(w); r.bridge = isBridge(w); r.tunnel = isTunnel(w); r.round = isRoundabout(w);
      r.service = w.get("highway") == "service";
      r.fans = fanStone(w);
      const Pavement walk = pavementOf(w);
      r.pave = walk.width; r.paveL = walk.left; r.paveR = walk.right;
      if (street110On && street110::approach(w.id)) r.paveL=false;
      // Only the outside has room for a walk beside the northbound slip.
      if (w.id == lusail::northLocal) r.paveL = false;
      r.cum.assign(w.pts.size(), 0.f);
      for (size_t i = 1; i < w.pts.size(); i++) r.cum[i] = r.cum[i - 1] + dist2d(w.pts[i], w.pts[i - 1]);
      roads.push_back(std::move(r));
      st.km += roads.back().L / 1000.f;
      if (roads.back().bridge) st.bridgeWays++;
      if (roads.back().tunnel) st.tunnelWays++;
    }
    st.ways = roads.size();
  }
  int node(Vec3 p) {
    auto [it, ins] = nodeOf.try_emplace(nodeKey(p), int(nodeP.size()));
    if (ins) { nodeP.push_back({p.x, 0, p.z}); nodeBranches.push_back(0); }
    return it->second;
  }
  float heightOf(const Road& r, float s) const { return wayHeight(*r.w, s, r.L); }

  struct Piece { int r = 0; std::vector<int> idx; int n0 = -1, n1 = -1; bool closed = false; bool used = false; };
  void buildChains() {
    for (int ri = 0; ri < int(roads.size()); ri++) {
      const Way& w = *roads[ri].w; size_t n = w.pts.size();
      for (size_t i = 0; i < n; i++) { int nd = node(w.pts[i]); nodeBranches[nd] += ((i > 0 || w.closed) ? 1 : 0) + ((i + 1 < n || w.closed) ? 1 : 0); }
    }
    std::vector<Piece> pieces;
    for (int ri = 0; ri < int(roads.size()); ri++) {
      const Way& w = *roads[ri].w; int n = int(w.pts.size());
      auto isJ = [&](int i) { return nodeBranches[node(w.pts[i])] >= 3; };
      if (!w.closed) {
        Piece p; p.r = ri; p.idx.push_back(0);
        for (int i = 1; i < n; i++) {
          p.idx.push_back(i);
          if (isJ(i) && i + 1 < n) { pieces.push_back(p); p.idx = {i}; }
        }
        pieces.push_back(p);
      } else {
        int start = -1; for (int i = 0; i < n; i++) if (isJ(i)) { start = i; break; }
        if (start < 0) { Piece p; p.r = ri; p.closed = true; for (int i = 0; i < n; i++) p.idx.push_back(i); pieces.push_back(p); continue; }
        Piece p; p.r = ri; p.idx.push_back(start);
        for (int k = 1; k <= n; k++) {
          int i = (start + k) % n; p.idx.push_back(i);
          if (isJ(i)) { pieces.push_back(p); p.idx = {i}; }
        }
      }
    }
    for (auto& p : pieces) { const Way& w = *roads[p.r].w; p.n0 = node(w.pts[p.idx.front()]); p.n1 = node(w.pts[p.idx.back()]); }
    std::unordered_map<int, std::vector<std::pair<int, int>>> ends;  // node -> (piece, end)
    for (int pi = 0; pi < int(pieces.size()); pi++) if (!pieces[pi].closed) { ends[pieces[pi].n0].push_back({pi, 0}); ends[pieces[pi].n1].push_back({pi, 1}); }
    auto cont = [&](int nd) { return nodeBranches[nd] == 2 && ends[nd].size() == 2; };
    auto appendPiece = [&](std::vector<CV>& raw, const Piece& p, bool rev) {
      const Road& r = roads[p.r]; const Way& w = *r.w; int n = int(w.pts.size());
      if (r.bridge) span.note(w,int(chains.size()));
      std::vector<int> idx = p.idx; if (rev) std::reverse(idx.begin(), idx.end());
      for (size_t k = 0; k < idx.size(); k++) {
        int i = idx[k];
        float s = r.cum[i];
        if (w.closed && !rev && k + 1 == idx.size() && i == p.idx.front()) s = r.L;  // wrap end
        (void)n;
        raw.push_back({w.pts[i], p.r, s, !rev});
      }
    };
    auto finishChain = [&](std::vector<CV>& raw, bool closed, int nA, int nB) {
      Chain c; c.closed = closed; c.nodeA = nA; c.nodeB = nB;
      // Interpolate arc length within each way, including closed cuts.
      for (size_t k = 0; k + 1 < raw.size(); k++) {
        const CV &A = raw[k], &B = raw[k + 1];
        float d = dist2d(A.p, B.p); if (d < 1e-4f) continue;
        const Way& w = *roads[B.r].w;
        bool graded = roads[B.r].bridge || roads[B.r].tunnel || hasGradeProfile(w);
        bool fine = regis::graded(w.id) || w.id==marsa_span::inbound || w.id==marsa_span::outbound;
        // At April 4th Street the tightest vertical curve changes grade
        // by 0.42% per metre. The ordinary 6.5 m panels keep its chord
        // error below 23 mm, including both long straight expressway bores.
        int nseg = graded && !fine && !lusail::aprilInterchange(w.id) ?
                   canaldeck::panels(d) : std::max(1, int(std::ceil(d / (fine ? 2.f : 6.5f))));
        float sA = A.s; if (A.r != B.r) sA = B.fwd ? B.s - d : B.s + d;  // piece boundary
        for (int j = 0; j < nseg; j++) {
          float f = float(j) / nseg; CV q; q.p = lerp(A.p, B.p, f); q.r = B.r; q.fwd = B.fwd; q.s = sA + (B.s - sA) * f;
          // The cut spanning a ring's last and first nodes wraps through
          // station zero. Query the actual position, as Motion does.
          q.p.y = regis::graded(w.id) ? regis::height(q.p) : heightOf(roads[q.r], q.s);
          c.v.push_back(q);
        }
      }
      if (!closed) { CV q = raw.back(); q.p.y = heightOf(roads[q.r], q.s); c.v.push_back(q); }
      if (c.v.size() < 2) return;
      c.a.assign(c.v.size(), 0.f);
      for (size_t i = 1; i < c.v.size(); i++) c.a[i] = c.a[i - 1] + dist2d(c.v[i].p, c.v[i - 1].p);
      c.len = c.a.back() + (closed ? dist2d(c.v.back().p, c.v.front().p) : 0.f);
      if (closed) { c.v.push_back(c.v.front()); c.a.push_back(c.len); c.v.back().r = c.v[c.v.size() - 2].r; }
      chains.push_back(std::move(c));
    };
    for (int pi = 0; pi < int(pieces.size()); pi++) {
      if (pieces[pi].used) continue;
      if (pieces[pi].closed) { pieces[pi].used = true; std::vector<CV> raw; appendPiece(raw, pieces[pi], false); raw.push_back(raw.front()); raw.back().s = roads[pieces[pi].r].L; finishChain(raw, true, -1, -1); continue; }
      for (int e = 0; e < 2 && !pieces[pi].used; e++) {
        int nd = e == 0 ? pieces[pi].n0 : pieces[pi].n1;
        if (cont(nd)) continue;
        std::vector<CV> raw; int cur = pi; bool rev = e == 1; int nA = nd, nB = -1;
        while (true) {
          pieces[cur].used = true; appendPiece(raw, pieces[cur], rev);
          int far = rev ? pieces[cur].n0 : pieces[cur].n1;
          nB = far;
          if (!cont(far)) break;
          auto& lst = ends[far]; int nxt = -1, nend = 0;
          for (auto [q, qe] : lst) if (!(q == cur && qe == (rev ? 0 : 1))) { nxt = q; nend = qe; }
          if (nxt < 0 || pieces[nxt].used) break;
          cur = nxt; rev = nend == 1;
        }
        finishChain(raw, false, nodeBranches[nA] >= 3 ? nA : -1, nodeBranches[nB] >= 3 ? nB : -1);
      }
    }
    for (int pi = 0; pi < int(pieces.size()); pi++) {  // loops through continuation nodes only
      if (pieces[pi].used) continue;
      std::vector<CV> raw; int cur = pi; bool rev = false; int startNode = pieces[pi].n0;
      while (true) {
        pieces[cur].used = true; appendPiece(raw, pieces[cur], rev);
        int far = rev ? pieces[cur].n0 : pieces[cur].n1;
        if (far == startNode) break;
        auto& lst = ends[far]; int nxt = -1, nend = 0;
        for (auto [q, qe] : lst) if (!(q == cur && qe == (rev ? 0 : 1))) { nxt = q; nend = qe; }
        if (nxt < 0 || pieces[nxt].used) break;
        cur = nxt; rev = nend == 1;
      }
      bool closed = dist2d(raw.front().p, raw.back().p) < 1e-3f;
      if (closed) raw.pop_back(), raw.push_back(raw.front()), raw.back() = CV{raw.front().p, raw[raw.size() - 2].r, raw[raw.size() - 2].s, raw[raw.size() - 2].fwd};
      finishChain(raw, closed, -1, -1);
    }
    splitFolds();
    st.chains = chains.size();
  }
  // Two ways of different widths that double back on each other at a shared
  // point are two roads, usually cut there by the edge of the map. One ribbon
  // round the fold would turn its section sideways across the start of both.
  // The first keeps the chain number, the second goes to the end of the list.
  void splitFolds() {
    for (int ci = 0, n = int(chains.size()); ci < n; ci++) {
      if (chains[ci].closed || ci == span.in.chain || ci == span.back.chain) continue;
      for (size_t k = chains[ci].v.size() - 2; k > 0; k--) {
        Chain& c = chains[ci];
        const CV& last = c.v[k - 1];
        const Road &a = roads[last.r], &b = roads[c.v[k].r];
        if (&a == &b || !LaneJoins::differ(a, b) || dot(unit2(c.v[k].p - last.p), unit2(c.v[k + 1].p - c.v[k].p)) > -0.5f) continue;
        Chain rest;
        rest.v.assign(c.v.begin() + long(k), c.v.end());
        rest.a.assign(rest.v.size(), 0.f);
        for (size_t i = 1; i < rest.v.size(); i++) rest.a[i] = rest.a[i - 1] + dist2d(rest.v[i].p, rest.v[i - 1].p);
        rest.len = rest.a.back(); rest.nodeB = c.nodeB;
        CV end = c.v[k]; end.r = last.r; end.fwd = last.fwd;
        end.s = last.s + (last.fwd ? 1.f : -1.f) * dist2d(end.p, last.p);
        end.p.y = heightOf(roads[end.r], end.s);
        c.v.resize(k + 1); c.v.back() = end;
        c.a.resize(k + 1); c.len = c.a.back(); c.nodeB = -1;
        chains.push_back(std::move(rest));
      }
    }
  }

  // ---------- junctions ----------
  struct End { int chain; bool atStart; Vec3 d; float ang, hw, trim, maxTrim; int road; };
  struct Junction {
    int node; std::vector<End> ends; std::vector<Vec3> ring; std::vector<int> from; std::vector<Color> tint;
    float y = 0;
    const lusail::Fork* fork = nullptr;
    bool boxed() const { return fork && fork->stem == lusail::firstIn; }
  };
  std::vector<Junction> junctions;
  Vec3 endPoint(const Chain& c, bool atStart, float dist, Vec3* tangentOut = nullptr) const {
    float s = atStart ? dist : c.len - dist;
    Frame f = frameAt(c, roads, s);
    if (tangentOut) *tangentOut = atStart ? f.t : -f.t;
    return f.p;
  }
  // Keep all three routing arms and their original chain numbering.
  // One continuous surface covers the mouth of the fork.
  // Continue both street halves to the same cross-section. Trim the single
  // arm to the surveyed rail ends without restarting its grade chainage.
  int forkNode = -1, throat = 0;
  Vec3 forkTangent;
  bool trimSplitter(int nd, const std::vector<std::pair<int,bool>>& ends) {
    if (ends.size() != 3 || dist2d(nodeP[nd],splitter::junction) > .01f) return false;
    const Road *r = byId(kGewanEntry), *a = byId(abraj::safliya);
    if (!r || !a || dist2d(r->w->pts.front(),splitter::junction) > .01f) return false;
    const auto& street = a->w->pts;
    for (size_t k = 1; k+1 < street.size(); ++k)
      if (nodeKey(street[k]) == nodeKey(nodeP[nd])) forkTangent = unit2(street[k+1]-street[k-1]);
    if (forkTangent.x < .5f) return false;
    for (auto [ci,start] : ends) {
      Chain& c = chains[ci];
      if (roads[(start ? c.v.front() : c.v.back()).r].w->id != kGewanEntry) continue;
      for (size_t i = 1; i+1 < r->w->pts.size(); ++i) {
        if (dist2d(r->w->pts[i],splitter::origin) >= .01f) continue;
        (start ? c.trimA : c.trimB) = r->cum[i];
        forkNode = nd; throat = int(i);
        return true;
      }
    }
    return false;
  }
  static bool insidePlaza(const Chain& c) {
    float a=marsa_span::station(c.v.front().p), b=marsa_span::station(c.v.back().p);
    return std::min(a,b)>-89 && std::max(a,b)<-43;
  }
  void buildJunctions() {
    gate.locate(span, chains, roads);
    std::unordered_map<int, std::vector<std::pair<int, bool>>> at;
    for (int ci = 0; ci < int(chains.size()); ci++) {
      if (chains[ci].nodeA >= 0) at[chains[ci].nodeA].push_back({ci, true});
      if (chains[ci].nodeB >= 0) at[chains[ci].nodeB].push_back({ci, false});
    }
    std::vector<int> nodes; for (auto& [n, v] : at) nodes.push_back(n);
    std::sort(nodes.begin(), nodes.end());
    for (int nd : nodes) {
      auto& lst = at[nd]; if (lst.size() < 2 || trimSplitter(nd,lst)) continue;
      Junction J; J.node = nd; Vec3 P = nodeP[nd];
      float ysum = 0;
      for (auto [ci, st0] : lst) {
        const Chain& c = chains[ci];
        Vec3 q = endPoint(c, st0, std::min(5.f, c.len * 0.4f));
        End e; e.chain = ci; e.atStart = st0; e.d = unit2(q - P); e.ang = std::atan2(e.d.z, e.d.x);
        const CV& cv = st0 ? c.v.front() : c.v.back(); e.road = cv.r; e.hw = roads[cv.r].hw; e.trim = 0.5f;
        if (street110On && street110::approach(roads[cv.r].w->id)) {
          Vec3 centre=P, tangent=e.d;
          street110::fit(roads[cv.r].w->id,centre,tangent,e.hw);
        }
        bool otherJ = st0 ? c.nodeB >= 0 : c.nodeA >= 0;
        if (otherJ && c.nodeA == c.nodeB) otherJ = true;
        e.maxTrim = std::min(32.f, c.len * (otherJ ? 0.45f : 0.8f));
        ysum += cv.p.y; J.ends.push_back(e);
      }
      // The surveyed surface spans these junctions, including the bit
      // between the map lines and the filmed line south of the bend.
      if (regisDrive && std::any_of(J.ends.begin(),J.ends.end(),[&](const End& e) {
        int64_t id=roads[e.road].w->id;
        return id==regis::circle || id==regis::court || id==regis::drive;
      })) continue;
      J.y = ysum / float(lst.size());
      std::sort(J.ends.begin(), J.ends.end(), [](const End& a, const End& b) { return a.ang < b.ang; });
      size_t n = J.ends.size();
      for (size_t k = 0; k < n; k++) {
        End& A = J.ends[k]; End& B = J.ends[(k + 1) % n];
        float gap = B.ang - A.ang; if (gap <= 0) gap += 2 * kPi;
        if (n == 2 && k == 1) gap = 2 * kPi - (J.ends[1].ang - J.ends[0].ang);
        if (gap >= kPi * 0.97f) continue;
        Vec3 pa = perpR(A.d), pb = perpR(B.d);
        // A's +perp edge meets B's -perp edge: P + pa*hwa + da*x = P - pb*hwb + db*y
        Vec3 rhs = pb * (-B.hw) - pa * A.hw;
        float det = A.d.x * (-B.d.z) - A.d.z * (-B.d.x);
        float x = 1e3f, y = 1e3f;
        if (std::fabs(det) > 1e-4f) { x = (rhs.x * (-B.d.z) - rhs.z * (-B.d.x)) / det; y = (A.d.x * rhs.z - A.d.z * rhs.x) / det; }
        int rk = std::min(roads[A.road].rank, roads[B.road].rank);
        float R = roads[A.road].round || roads[B.road].round ? 5.f : rk <= 2 ? 9.f : rk <= 4 ? 7.f : rk <= 6 ? 4.5f : 3.f;
        // access throat (q290, q294): a service drive meets a street with a tight 1.8 m kerb return, not a street-sized bell mouth
        if (roads[A.road].service != roads[B.road].service && !roads[A.road].round && !roads[B.road].round) R = std::min(R, 1.8f);
        float tl = R / std::tan(std::max(gap, 0.05f) * 0.5f);
        A.trim = std::max(A.trim, std::max(x, 0.f) + tl); B.trim = std::max(B.trim, std::max(y, 0.f) + tl);
      }
      // These shallow forks are one paved cross-section until the two
      // arms have room for separate walls. A 32 m trim cuts through lanes.
      if (n == 3) for (const auto& fork : lusail::forks) {
        if (std::all_of(J.ends.begin(),J.ends.end(),[&](const End& e) {
          float cut = fork.cut(roads[e.road].w->id);
          return cut > 0 && cut < chains[e.chain].len*.8f;
        })) J.fork = &fork;
      }
      for (End& e : J.ends) {
        int64_t id = roads[e.road].w->id;
        if (street110On && id==marsa::kRing && chains[e.chain].len<9) {
          // Put the short transverse seam between the two new divider
          // faces. The original 45% cut landed in the incoming shoulder.
          float d=marsa_span::lateral(P);
          e.trim=e.maxTrim=std::abs(d-(d>0 ? .59f : -.08f)) /
                           std::abs(dot(e.d,marsa_span::across));
        }
        if (J.fork) e.trim = e.maxTrim = J.fork->cut(id);
        // Both short forecourt links start inside the broad Street 100
        // cross-section. A 45% trim cut through the outside lane and pointed
        // a kerb up the lane. Reserve enough of each link for its entire
        // cross-section to clear the kerb, leaving the rest to the far end.
        // Keep the St Regis roundabout fillet on land, clear of the last pier.
        if (id==regis::back && span.paired()) e.maxTrim=std::min(e.maxTrim,18.f);
        // Leave a short level approach before each grade starts.
        if (regisDrive && id==regis::south) e.maxTrim=std::min(e.maxTrim,3.f);
        if (regisDrive && (id==regis::east || id==regis::west)) e.maxTrim=std::min(e.maxTrim,11.f);
        if (id == 617706986 || id == 617706983) {
          const Chain& c = chains[e.chain];
          bool onStreet = std::any_of(J.ends.begin(),J.ends.end(),[&](const End& q) {
            return roads[q.road].w->id == abraj::street100;
          });
          float mouth = std::min(c.len*.82f,id == 617706986 ? 9.6f : 13.9f);
          if (onStreet) e.trim = e.maxTrim = mouth;
          else e.maxTrim = std::min(e.maxTrim,std::max(.1f,c.len-mouth-.5f));
        }
        // Keep the turning arcs over the April 4th Street boxes on their
        // original ribbons. A 32 m tangent return cuts across the inner
        // tyre track on both the Al Safliya slip and the single lane loop.
        if (id==1293825722) e.maxTrim=std::min(e.maxTrim,13.5f);
        if (id==615999332 && dist2d(P,roads[e.road].w->pts.front())<.1f)
          e.maxTrim=std::min(e.maxTrim,25.f);
        if (e.trim > e.maxTrim) { if (e.trim > e.maxTrim + 6) clampedEnds++; e.trim = e.maxTrim; }
        Chain& c = chains[e.chain]; (e.atStart ? c.trimA : c.trimB) = e.trim;
      }
      junctions.push_back(std::move(J));
    }
    // polygons after all trims are known (a chain end trim never changes later)
    for (Junction& J : junctions) {
      size_t n = J.ends.size(); Vec3 P = nodeP[J.node];
      std::vector<Vec3> plusC(n), minusC(n), tang(n);
      for (size_t k = 0; k < n; k++) {
        const End& e = J.ends[k]; const Chain& c = chains[e.chain];
        Vec3 T; Vec3 Pc = endPoint(c, e.atStart, e.trim, &T);
        float hw = roads[(e.atStart ? c.v.front() : c.v.back()).r].hw;
        Frame f = frameAt(c, roads, e.atStart ? e.trim : c.len - e.trim); hw = f.hw;
        if (street110On && street110::approach(roads[f.road].w->id))
          street110::fit(roads[f.road].w->id,Pc,T,hw);
        Vec3 pr = perpR(T);
        plusC[k] = Pc + pr * hw;
        minusC[k] = Pc - pr * hw;
        tang[k] = T;
        plusC[k].y = minusC[k].y = Pc.y;
        gate.mouth(e.chain, J.node, minusC[k], plusC[k], tang[k]);
      }
      std::vector<Vec3> ring; std::vector<char> kerbSide;  // kerbSide: segment from ring[i] to ring[i+1] is a kerbed corner
      std::vector<int> from;
      for (size_t k = 0; k < n; k++) {
        while (from.size() < ring.size()) from.push_back(int(k) - 1);
        size_t m = (k + 1) % n;
        // ribbon end: minus -> plus with the ribbon's own lateral columns
        const End& e = J.ends[k];
        for (int j = 0; j <= 6; j++) { float f = j / 6.f; ring.push_back(lerp(minusC[k], plusC[k], f)); kerbSide.push_back(0); }
        float gap = J.ends[m].ang - e.ang; if (gap <= 0) gap += 2 * kPi;
        Vec3 a = plusC[k], b = minusC[m];
        if (gate.openCorner(e.chain, J.ends[m].chain, a, b)) continue;
        if (J.fork) {
          // Directly join the two separated inner edges. The backwards
          // Bezier fillet at this angle otherwise doubles back into traffic.
          kerbSide.back() = 1;
          int panels = int(std::ceil(dist2d(a,b)/3.f));
          for (int j = 1; j < panels; ++j) {
            ring.push_back(lerp(a,b,float(j)/panels));
            kerbSide.push_back(1);
          }
          continue;
        }
        size_t cornerStart=ring.size()-1;
        // corner: quadratic Bezier with control at the meeting of both kerb lines
        Vec3 ta = -tang[k], tb = -tang[m];
        float det = ta.x * (-tb.z) - ta.z * (-tb.x); Vec3 d = b - a;
        bool curved = false; Vec3 ctl{};
        if (std::fabs(det) > 1e-3f && gap < kPi * 0.97f) {
          float u = (d.x * (-tb.z) - d.z * (-tb.x)) / det; float v = (ta.x * d.z - ta.z * d.x) / det;
          if (u > 0 && v > 0 && u < 60 && v < 60) { curved = true; ctl = a + ta * u; }
        }
        if (curved) {
          for (int j = 1; j < 8; j++) { float t = j / 8.f; Vec3 q = a * ((1 - t) * (1 - t)) + ctl * (2 * t * (1 - t)) + b * (t * t); q.y = a.y + (b.y - a.y) * t; ring.push_back(q); kerbSide.push_back(1); }
          kerbSide[kerbSide.size() - 8] = 1;
        } else if (gap > kPi * 1.05f) {
          float r0 = std::min(e.hw, J.ends[m].hw);
          int steps = int(gap / 0.5f);
          kerbSide.back() = 1;
          for (int j = 1; j < steps; j++) {
            float an = e.ang + gap * j / steps; Vec3 q = P + Vec3{std::cos(an), 0, std::sin(an)} * r0; q.y = J.y;
            Vec3 dq = q - P; float pa = dot(flat(a - P), unit2(dq)), pb = dot(flat(b - P), unit2(dq));
            if (pa > r0 || pb > r0) continue;
            ring.push_back(q); kerbSide.push_back(1);
          }
        } else kerbSide.back() = 1;
        if (street110On && marsa_span::station(P)>street110::west) {
          // A return facing a bed belongs to the bed, including the
          // unbroken median opposite a shop drive. Keep the outer returns.
          auto planted=[&](const End& arm,const End& other,Vec3 q) {
            if (!street110::approach(roads[arm.road].w->id) || gate.arm(arm.chain)) return false;
            auto id=roads[other.road].w->id;
            if (id==street110::crossStreet) return true;
            if (street110::approach(id)) return std::abs(marsa_span::lateral(q))<2;
            return id==marsa::kRing && (chains[other.chain].len<9 || insidePlaza(chains[arm.chain]));
          };
          if (planted(e,J.ends[m],a) || planted(J.ends[m],e,b)) {
            marsa::Poly edge(ring.begin()+cornerStart,ring.end());
            edge.push_back(b); avenueBeds.add(std::move(edge));
            std::fill(kerbSide.begin()+cornerStart,kerbSide.end(),0);
          }
        }
      }
      while (from.size() < ring.size()) from.push_back(int(n) - 1);
      J.from = from; J.ring = ring; cornerKerbs.push_back({&J - junctions.data(), kerbSide});
    }
    abrajSlip.fit(*this);
    slipReturns.fit(*this);
    laneFlare.fit(*this);
    hayrTaper.fit(*this);
    laneJoins.fit(*this);
    boulevardMerge.fit(*this);
    for (const Junction& J : junctions) cover.addPoly(J.ring, J.y);
    gate.addCover(cover);
    quartier.fit(*this);
    // Include the surveyed shoulders in the public footprint and in the
    // drive clipping probes. The original centrelines remain in the grid.
    if (street110On) for (const Chain& c:chains) {
      if (!street110::approach(roads[c.v.front().r].w->id)) continue;
      auto rows=trimmed(c);
      for (size_t k=1;k<rows.size();++k) {
        const auto& a=rows[k-1]; const auto& b=rows[k];
        cover.addPoly({a.p-a.r*a.hw,a.p+a.r*a.hw,b.p+b.r*b.hw,b.p-b.r*b.hw},0);
      }
    }
    teatroApron.fit(*this);  // after every other carriageway and pad is in the cover grid
    sevillaIsland.fit(*this);  // measures the gore against the finished cover
    if (!sevillaIsland.ok) st.notes.push_back("sevilla island anchors changed: " + sevillaIsland.why);
    st.junctions = junctions.size();
    if (clampedEnds) st.notes.push_back(std::to_string(clampedEnds) + " junction arms shorter than their corner radius (acute merges, short links); arms clamped to 45-80% of length");
  }
  std::vector<std::pair<long, std::vector<char>>> cornerKerbs;
  size_t clampedEnds = 0;

  void buildCover() {
    for (int ci = 0; ci < int(chains.size()); ci++) {
      const Chain& c = chains[ci];
      for (size_t i = 1; i < c.v.size(); i++) cover.addSeg(c.v[i - 1].p, c.v[i].p, std::min(roads[c.v[i - 1].r].hw, roads[c.v[i].r].hw), ci, c.v[i].r, c.v[i].fwd);
    }
  }
  // trimmed polyline with tapered half widths
  struct TV { Vec3 p, t, r; float hw, a; int road; bool fwd; float g; };
  std::vector<TV> trimmed(const Chain& c) const {
    std::vector<TV> out;
    float s0 = c.trimA, s1 = c.len - c.trimB; if (s1 - s0 < 0.3f) return out;
    std::vector<float> ss; ss.push_back(s0);
    for (size_t i = 0; i < c.a.size(); i++) if (c.a[i] > s0 + 0.05f && c.a[i] < s1 - 0.05f) ss.push_back(c.a[i]);
    ss.push_back(s1);
    for (float s : ss) { Frame f = frameAt(c, roads, s); out.push_back({f.p, f.t, f.r, f.hw, s, f.road, f.fwd, f.g}); }
    // vertex tangents: average neighbours
    for (size_t i = 0; i < out.size(); i++) {
      Vec3 a = out[i > 0 ? i - 1 : i].p, b = out[i + 1 < out.size() ? i + 1 : i].p;
      if (c.closed && c.trimA == 0 && c.trimB == 0 && out.size() > 2) { if (i == 0) a = out[out.size() - 2].p; if (i + 1 == out.size()) b = out[1].p; }
      out[i].t = unit2(b - a); out[i].r = perpR(out[i].t);
      out[i].g = (b.y - a.y) / std::max(0.01f, dist2d(a, b));
    }
    // half width taper over 12 m where the chain changes road width
    std::vector<float> hw(out.size());
    for (size_t i = 0; i < out.size(); i++) {
      float sum = 0, wsum = 0;
      for (size_t j = 0; j < out.size(); j++) { float d = std::fabs(out[j].a - out[i].a); if (d > 6) { if (out[j].a > out[i].a) break; continue; } sum += out[j].hw; wsum += 1; }
      hw[i] = wsum > 0 ? sum / wsum : out[i].hw;
      // Finish the two-to-three-lane flare before the new outside lanes
      // start. Centring the taper on the join leaves both outer tyres off.
      const Way& w = *roads[out[i].road].w;
      if (w.id == lusail::entry) hw[i] = out[i].hw;
      if (w.id == lusail::feeder) {
        float d = dist2d(out[i].p,w.pts.back());
        if (d < 24) if (const Road* next = byId(lusail::entry))
          hw[i] = out[i].hw + (next->hw-out[i].hw)*lusail::rise(24-d,24,8);
      }
      // The first bend after the tunnel fork turns through 23 degrees.
      // Flare the box through the bend for the outer front corner of
      // a vehicle turning off First Street. Keep the lane axes fixed.
      if (w.id == lusail::loop) {
        float s = out[i].fwd ? out[i].a : c.len-out[i].a;
        float d = s-lusail::boxForkLength;
        hw[i] += .9f*lusail::rise(d,6,2)*lusail::rise(33-d,20,7);
      }
    }
    for (size_t i = 0; i < out.size(); i++) out[i].hw = hw[i];
    // junction ends keep their exact widths so the ribbon meets the junction patch edge
    if (!out.empty()) { out.front().hw = frameAt(c, roads, s0).hw; out.back().hw = frameAt(c, roads, s1).hw; }
    if (street110On) for (TV& v:out) {
      int64_t id=roads[v.road].w->id;
      if (!street110::approach(id)) continue;
      street110::fit(id,v.p,v.t,v.hw);
      v.r=perpR(v.t);
    }
    if (throat && (c.nodeA == forkNode || c.nodeB == forkNode)) {
      TV& join = c.nodeA == forkNode ? out.front() : out.back();
      bool ramp = roads[join.road].w->id == kGewanEntry;
      if (ramp) {
        for (TV& v : out) if (roads[v.road].w->id == kGewanEntry) v.hw += splitter::shoulder(v.p.x);
        join.p = splitter::origin;
        join.p.y = heightOf(roads[join.road],roads[join.road].cum[throat]);
      }
      join.t = (ramp ? splitter::tangent : forkTangent) * (join.fwd ? 1.f : -1.f);
      join.r = perpR(join.t);
    }
    return out;
  }

  // ---------- crossings ----------
  int nearestChain(Vec3 p, float& sOut, float maxD) const {
    int cx = int(std::floor(p.x / cover.cell)), cz = int(std::floor(p.z / cover.cell));
    auto it = cover.segGrid.find(Cover::ck(cx, cz)); if (it == cover.segGrid.end()) return -1;
    int best = -1; float bd = maxD;
    for (int id : it->second) {
      const auto& s = cover.segs[id]; Vec3 d = flat(s.b - s.a); float L2 = dot(d, d);
      float t = L2 > 1e-9f ? std::clamp(dot(flat(p - s.a), d) / L2, 0.f, 1.f) : 0;
      Vec3 q = s.a + (s.b - s.a) * t; float dd = dist2d(p, q);
      if (dd < bd) { bd = dd; best = s.chain; const Chain& c = chains[s.chain];
        // arc length of q along the chain
        size_t k = 1; for (; k < c.v.size(); k++) if (c.v[k - 1].p.x == s.a.x && c.v[k - 1].p.z == s.a.z && c.v[k].p.x == s.b.x && c.v[k].p.z == s.b.z) break;
        sOut = k < c.v.size() ? c.a[k - 1] + t * (c.a[k] - c.a[k - 1]) : 0; }
    }
    return best;
  }
  void findCrossings() {
    auto add = [&](Vec3 p, bool zigzag, bool table) {
      float s = 0; int ci = nearestChain(p, s, 8.f); if (ci < 0) return false;
      const Chain& c = chains[ci];
      if (roads[frameAt(c, roads, s).road].rank <= 1) return false;
      for (const Crossing& x : crossings) if (x.chain == ci && std::fabs(x.s - s) < 5) return true;
      crossings.push_back({ci, s, p, zigzag, table}); return true;
    };
    std::vector<std::pair<Vec3, bool>> beyond;  // where a crossing path meets a road after its first one, and its table tag
    for (const Way& w : map.ways) {
      std::string cr = w.get("crossing"), mk = w.get("crossing:markings");
      bool marked = (cr == "marked" || cr == "zebra" || cr == "uncontrolled" || cr == "traffic_signals") || (!mk.empty() && mk != "no");
      if (cr == "unmarked" || mk == "no") marked = false;
      bool table = w.get("traffic_calming") == "table";
      if (w.get("pearl") == "point" && w.get("highway") == "crossing" && w.pts.size() == 1) {
        if (marked && !add(w.pts[0], true, table)) st.notes.push_back("crossing node " + std::to_string(w.id) + " not on a road");
      } else if (w.get("pearl") == "path" && w.get("footway") == "crossing" && marked) {
        // intersect the crossing path with road chains
        bool hit = false;
        int run = -1; bool kept = false; float off = 0;  // the road under the last sample, whether it is in beyond, its distance there
        for (size_t i = 1; i < w.pts.size(); i++) {
          Vec3 a = w.pts[i - 1], b = w.pts[i];
          for (int k = 0; k <= 8; k++) {
            Vec3 q = lerp(a, b, k / 8.f); float s = 0; int ci = nearestChain(q, s, 1.0f);
            const bool same = ci == run; run = ci;
            if (ci < 0) continue;
            if (!hit) { hit = add(q, true, table); kept = false; continue; }
            const Chain& c = chains[ci]; const Frame f = frameAt(c, roads, s);
            const float d = dist2d(q, f.p);
            if (same) {  // still on one carriageway: a shallow path keeps only the sample nearest to its centreline
              if (kept && d < off) { beyond.back().first = q; off = d; }
              continue;
            }
            // Not met: a road over or under the path, or an arm that only starts at a junction on the path.
            const Road& r = roads[f.road];
            bool arm = (c.nodeA >= 0 && s < 1.5f) || (c.nodeB >= 0 && s > c.len - 1.5f);
            kept = !arm && !r.bridge && !r.tunnel; off = d;
            if (kept) beyond.push_back({q, table});
          }
        }
      }
    }
    // The further carriageways of the same paths, once every mapped crossing node has its place: add() skips a carriageway
    // that already has this crossing. Zebra and give-way line only. The approach zigzags reach 10.5 m, across the signal
    // stop bars (MedinaBars.hpp) and into the next crossing on these short links.
    for (const auto& [q, table] : beyond) add(q, false, table);
    st.crossings = crossings.size();
  }

  // ---------- emission helpers ----------
  bool nearCrossing(int ci, float s, float range) const {
    for (const Crossing& x : crossings) if (x.chain == ci && std::fabs(x.s - s) < range) return true;
    return false;
  }
  void lineAlong(const Chain& c, float s0, float s1, float off, float width, Color col, Sink& sk, float lift = kMarkY) {
    if (s1 - s0 < 0.05f) return;
    std::vector<float> ss{s0}; for (float a : c.a) if (a > s0 && a < s1) ss.push_back(a); ss.push_back(s1);
    std::vector<std::vector<Vertex>> rows;
    for (float s : ss) {
      Frame f = frameAt(c, roads, s); Vec3 n = unit(cross(f.r, Vec3{f.t.x, f.g, f.t.z}));
      Vec3 a = f.p + f.r * (off - width * 0.5f) + n * lift, b = f.p + f.r * (off + width * 0.5f) + n * lift;
      rows.push_back({VX(a, n, 0, s, col, RoadMark), VX(b, n, 1, s, col, RoadMark)});
    }
    strip(sk, rows, {1});
  }
  // Metal road studs in the centre-line gaps (q294): 12 cm squares, near band only.
  void studs(const Chain& c, float s0, float s1, float dash, float gap) {
    float per = dash + gap;
    for (float s = std::ceil(s0 / per) * per + dash + gap * 0.5f; s < s1 - 0.2f; s += 2 * per) {
      Frame f = frameAt(c, roads, s);
      decalPoly(f, {{-0.06f, -0.06f}, {0.06f, -0.06f}, {0.06f, 0.06f}, {-0.06f, 0.06f}}, {0.74f, 0.74f, 0.71f}, Metal, decals, kDecalY + 0.002f);
    }
  }
  void dashed(const Chain& c, float s0, float s1, float off, float width, float dash, float gap, Color col, Sink& sk,
              float phase=INFINITY) {
    float per = dash + gap;
    float start = std::ceil(std::min(s0,phase) / per) * per;  // phase on chain arc length so dashes continue across ways
    for (float s = start; s < s1; s += per) lineAlong(c, std::max(s, s0), std::min(s + dash, s1), off, width, col, sk);
  }
  // Corso Venezia canal bridge approach: double solid centre line, solid west edge, east parking edge broken at the
  // two service openings (docs/VeneziaRail.md).
  void paintVenezia(const Chain& c, float v0, float v1, float hw, Color W) {
    using namespace veneziarail;
    lineAlong(c, v0, v1, -kCentreOff, kCentreW, W, marks); lineAlong(c, v0, v1, kCentreOff, kCentreW, W, marks);
    const Frame mid = frameAt(c, roads, 0.5f * (v0 + v1));
    for (int sd = -1; sd <= 1; sd += 2) {
      const float off = float(sd) * (hw - kEdgeInset);
      if (mid.r.x * float(sd) <= 0) { lineAlong(c, v0, v1, off, kEdgeW, W, marks); continue; }  // west
      float u0 = v0; bool open = !eastGap(frameAt(c, roads, v0).p.z);
      for (float s = v0 + 0.1f;; s += 0.1f) {
        float q = std::min(s, v1); bool now = !eastGap(frameAt(c, roads, q).p.z);
        if (now != open || q >= v1) { if (open) lineAlong(c, u0, q, off, kEdgeW, W, marks); u0 = q; open = now; }
        if (q >= v1) break;
      }
    }
  }
  // Open angular zigzag (Q_0882): vertices every ~2.2 m alternating off +- amp, 0.12 m line, ends overlapped at the knees.
  void zigzag(const Chain& c, float s0, float s1, float off, float amp, Sink& sk) {
    Color W{0.93f, 0.93f, 0.9f};
    float span = s1 - s0; if (span < 1.5f) return;
    int nseg = std::max(1, int(std::lround(span / 2.2f))); float step = span / float(nseg);
    for (int k = 0; k < nseg; k++) {
      float s = s0 + k * step; float o0 = off + ((k & 1) ? amp : -amp), o1 = off + ((k & 1) ? -amp : amp);
      Frame a = frameAt(c, roads, s), b = frameAt(c, roads, s + step);
      Vec3 A = a.p + a.r * o0, B = b.p + b.r * o1; Vec3 d = unit2(B - A); Vec3 pr = perpR(d) * 0.06f; Vec3 lift{0, kMarkY, 0};
      Vec3 dd = Vec3{B.x - A.x, B.y - A.y, B.z - A.z}; float dl = std::max(1e-3f, dist2d(A, B)); A = A - dd * (0.05f / dl); B = B + dd * (0.05f / dl);
      Mesh& m = sk.at(A);
      uint32_t i0 = V(m, A - pr + lift, kUp, 0, 0, W, RoadMark), i1 = V(m, A + pr + lift, kUp, 1, 0, W, RoadMark);
      uint32_t i2 = V(m, B + pr + lift, kUp, 1, 1, W, RoadMark), i3 = V(m, B - pr + lift, kUp, 0, 1, W, RoadMark);
      Q(m, i0, i1, i2, i3);
    }
    st.zigzags++;
  }
  // Local-frame decal from triangles/quads given as (lat, fwd) points.
  void decalPoly(const Frame& f, std::vector<std::array<float, 2>> pts, Color col, Material mt, Sink& sk, float lift = kMarkY, uint32_t iron = 0) {
    std::vector<Vec3> ring; Vec3 n = unit(cross(f.r, Vec3{f.t.x, f.g, f.t.z}));
    for (auto& q : pts) ring.push_back(f.p + f.r * q[0] + Vec3{f.t.x, f.g, f.t.z} * q[1] + n * lift);
    Mesh& m = sk.at(f.p); uint32_t first = uint32_t(m.v.size());
    flatPoly(m, ring, n, col, mt, 1.f);
    if (iron) roadiron::tag(m, first, f.r, Vec3{f.t.x, f.g, f.t.z}, iron);  // cast iron covers (docs/RoadIron.md)
  }
  void bar(const Frame& f, float x0, float y0, float x1, float y1, float w, Color col, Sink& sk) {
    float dx = x1 - x0, dy = y1 - y0, l = std::hypot(dx, dy); if (l < 1e-4f) return;
    float nx = -dy / l * w * 0.5f, ny = dx / l * w * 0.5f;
    decalPoly(f, {{x0 + nx, y0 + ny}, {x0 - nx, y0 - ny}, {x1 - nx, y1 - ny}, {x1 + nx, y1 + ny}}, col, RoadMark, sk);
  }
  void head(const Frame& f, float x, float y, float dx, float dy, Color col, Sink& sk) {
    float l = std::hypot(dx, dy); dx /= l; dy /= l; float nx = -dy, ny = dx;
    decalPoly(f, {{x + nx * 0.38f, y + ny * 0.38f}, {x - nx * 0.38f, y - ny * 0.38f}, {x + dx * 1.5f, y + dy * 1.5f}}, col, RoadMark, sk);
  }
  void arrow(const Frame& f, const std::string& spec, Color col, Sink& sk) {
    bool any = false;
    auto has = [&](const char* k) { size_t p = 0; std::string s = spec + ";";
      while ((p = s.find(';')) != std::string::npos) { std::string t = s.substr(0, p); s = s.substr(p + 1); if (t == k) return true; } return false; };
    float w = 0.16f;
    if (has("through")) { bar(f, 0, 0, 0, 3.4f, w, col, sk); head(f, 0, 3.4f, 0, 1, col, sk); any = true; }
    for (int side = -1; side <= 1; side += 2) {
      const char* turn = side < 0 ? "left" : "right"; const char* sl = side < 0 ? "slight_left" : "slight_right";
      const char* mg = side < 0 ? "merge_to_left" : "merge_to_right";
      if (has(turn)) {
        // The 2.25 m branch of the combined arrow ran past the kerb on
        // the outside lanes of Al Safliya. Keep its through stem centred.
        Frame branch=f;
        if (laneFlare.shortArrow(roads[f.road].w->id)) branch.r=branch.r*.6f;
        bar(f,0,0,0,2.6f,w,col,sk);
        bar(branch,-w*.5f*side,2.5f,.75f*side,2.5f,w*1.2f,col,sk);
        head(branch,.75f*side,2.5f,float(side),0,col,sk);
        any=true;
      }
      if (has(sl) || has(mg)) { bar(f, 0, 0, 0, 1.8f, w, col, sk); bar(f, 0, 1.75f, 0.55f * side, 3.0f, w, col, sk); head(f, 0.55f * side, 3.0f, 0.42f * side, 0.9f, col, sk); any = true; }
    }
    if (any) st.arrows++;
  }

  // Low ornate railing on a foot line (base, outward normals, arc length): optional cream plinth (plinthH) with cream pillars
  // every 3.2 m and black iron bars (01 08:10 Qanat bridges), or a black diamond lattice with no pillars (Corso Venezia).
  // splitCap (Al Safliya promenade rail only, docs/SafliyaRail.md): the top bar's flat cap is two coplanar halves meeting
  // on the longitudinal centreline at exactly base + kUp * (plinthH + h), so each span's contact line is a rendered edge.
  void ironFence(const std::vector<Vec3>& base, const std::vector<Vec3>& nn, const std::vector<float>& al, float plinthH, float h, bool diamond,
                 bool splitCap = false) {
    if (base.size() < 2) return;
    const Color iron{0.045f, 0.045f, 0.05f}, cream{0.93f, 0.90f, 0.82f};
    bool promenade = !diamond && plinthH == 0; // black rails rising straight out of the Abraj pavement
    auto profile = [&](float y0, float hh, float w, Color c, Material mt) {
      std::vector<std::vector<Vertex>> R;
      for (size_t k = 0; k < base.size(); k++) { Vec3 b = base[k] + kUp * y0, n = nn[k]; float a = al[k];
        R.push_back({VX(b - n * w, -n, a, 0, c, mt), VX(b - n * w + kUp * hh, -n, a, hh, c, mt), VX(b - n * w + kUp * hh, kUp, a, 0, c, mt),
                     VX(b + n * w + kUp * hh, kUp, a, 2 * w, c, mt), VX(b + n * w + kUp * hh, n, a, 0, c, mt), VX(b + n * w, n, a, hh, c, mt)}); }
      strip(detail, R, {1, 0, 1, 0, 1}, false, plinthH>0 ? WallBand{faces,0} : WallBand{});
    };
    // Same bar, cap tessellated in two halves: centre vertex mid-UV (v = w), same kUp normal, colour and material.
    auto splitProfile = [&](float capY, float hh, float w, Color c, Material mt) {
      std::vector<std::vector<Vertex>> R;
      for (size_t k = 0; k < base.size(); k++) { Vec3 m = base[k] + kUp * capY, n = nn[k]; float a = al[k];
        Vec3 l = m - n * w, r = m + n * w, d = kUp * hh;
        R.push_back({VX(l - d, -n, a, 0, c, mt), VX(l, -n, a, hh, c, mt), VX(l, kUp, a, 0, c, mt), VX(m, kUp, a, w, c, mt),
                     VX(r, kUp, a, 2 * w, c, mt), VX(r, n, a, 0, c, mt), VX(r - d, n, a, hh, c, mt)}); }
      strip(detail, R, {1, 0, 1, 1, 0, 1});
    };
    if (plinthH > 0) profile(-0.02f, plinthH, 0.16f, cream, Stucco);
    float y0 = plinthH, top = y0 + h;
    profile(y0 + 0.05f, 0.035f, 0.02f, iron, Metal);
    if (splitCap) splitProfile(top, 0.04f, 0.025f, iron, Metal);
    else profile(top - 0.04f, 0.04f, 0.025f, iron, Metal);
    auto barQ = [&](Mesh& m, Vec3 a, Vec3 b, Vec3 t, Vec3 n, float w) {  // thin bar, one face each side
      for (int sd = -1; sd <= 1; sd += 2) { Vec3 o = n * (0.009f * sd);
        uint32_t q0 = V(m, a - t * w + o, n * float(sd), 0, 0, iron, Metal), q1 = V(m, a + t * w + o, n * float(sd), 1, 0, iron, Metal);
        uint32_t q2 = V(m, b + t * w + o, n * float(sd), 1, 1, iron, Metal), q3 = V(m, b - t * w + o, n * float(sd), 0, 1, iron, Metal);
        Q(m, q0, q1, q2, q3); }
    };
    float nextPillar = al[0];
    for (size_t k = 0; k + 1 < base.size(); k++) {
      Vec3 A = base[k], Bp = base[k + 1]; float L = dist2d(A, Bp); if (L < 0.05f) continue;
      Vec3 t = unit2(Bp - A), n = unit2(nn[k] + nn[k + 1]); Mesh& m = detail.at(A);
      auto P = [&](float u, float y) { Vec3 p = lerp(A, Bp, u / L); return p + kUp * y; };
      if (!diamond) {
        for (float u = 0.06f; u < L; u += promenade ? .17f : .13f) {
          Vec3 bottom = P(u,y0+.08f), head = P(u,top-.04f);
          if (promenade) {
            Vec3 knee = lerp(bottom,head,.28f) + n*.10f;
            barQ(m,bottom,knee,t,n,.013f);
            barQ(m,knee,head,t,n,.013f);
          } else barQ(m,bottom,head,t,n,.011f);
        }
        while (nextPillar <= al[k + 1]) {
          float u = nextPillar - al[k]; Vec3 c = P(std::clamp(u, 0.f, L), 0);
          if (promenade) {
            box(m,c+kUp*(.5f*top),n,t,{.065f,.5f*top,.065f},iron,Metal);
            box(m,c+kUp*top,n,t,{.085f,.055f,.085f},iron,Metal);
          } else box(detail.at(c), c + kUp * (0.5f * (top + 0.08f)), n, t, {0.15f, 0.5f * (top + 0.08f), 0.15f}, cream, Stucco);
          nextPillar += 3.2f;
        }
      } else {
        float hh = h - 0.12f, yb = y0 + 0.07f;
        for (int sg = -1; sg <= 1; sg += 2) for (float x0 = -hh; x0 < L + hh; x0 += 0.3f) {
          float ta = 0, tb = 1;  // clip x0 + sg*t*hh to [0, L]
          float xa = x0, xb = x0 + sg * hh; if (std::max(xa, xb) <= 0 || std::min(xa, xb) >= L) continue;
          auto clipT = [&](float x) { return (x - x0) / (sg * hh); };
          if (sg > 0) { ta = std::max(ta, clipT(0)); tb = std::min(tb, clipT(L)); } else { ta = std::max(ta, clipT(L)); tb = std::min(tb, clipT(0)); }
          if (tb - ta < 0.05f) continue;
          barQ(m, P(x0 + sg * ta * hh, yb + ta * hh), P(x0 + sg * tb * hh, yb + tb * hh), t, n, 0.012f);
        }
      }
    }
  }
  // A cut can end well before the next junction on the same map way.
  static bool surfaceMerge(const Road& r, float y) {
    // A gore joins two surfaces on one grade. End it at the toe of the
    // flyover and resume it on the level trunk landing.
    if (r.w->id == lusail::flyApproach && y > 0) return false;
    if ((r.w->id == lusail::trunkIn || r.w->id == lusail::loop) && y < lusail::trunkHeight) return false;
    return r.one && r.rank <= 4 && !r.service && !r.bridge && !r.round &&
           (!r.tunnel || (lusail::approachCut(r.w->id) && y >= 0));
  }
  // Merge gore beside an edge (Q_12784): a parallel one-way carriageway travelling the same way within 4.5 m, or a junction
  // patch within 1.2 m. Returns the gap (0 when none); seg and deck height of the neighbour through the out parameters.
  float goreGap(int ci, const TV& v, Vec3 e, Vec3 n, const Road& r, int& seg, float& y) const {
    seg = -1; y = e.y;
    if (boulevardMerge.owns(ci, v.a, dot(n, v.r))) return 0;
    if (!surfaceMerge(r,e.y)) return 0;
    Vec3 tr = v.fwd ? v.t : -v.t;
    for (float w = 0.3f; w <= 4.5f; w += 0.25f) {
      float qy = e.y; int id = cover.segAt(e + n * w, ci, &qy);
      if (id == -1) continue;
      if (std::fabs(qy - e.y) > 0.3f) return 0;
      if (id == -2) { if (w > 1.2f) return 0; seg = -2; y = qy; return w; }
      const Cover::Seg& s = cover.segs[id]; const Road& o = roads[s.road];
      if (!surfaceMerge(o,qy)) return 0;
      Vec3 to = unit2(s.b - s.a) * (s.fwd ? 1.f : -1.f);
      if (dot(to, tr) < 0.8f) return 0;
      // only real merges and diverges: both ways meet at a way end (133985043 and 615999327 end together into 618658242);
      // parallel carriageways that never meet keep their kerbed, planted median
      const Way &wa = *r.w, &wb = *o.w;
      if (abraj::isMergePair(wa.id, wb.id) && e.x < -2048.f) return 0;
      bool meet = false;
      for (Vec3 pa : {wa.pts.front(), wa.pts.back()}) for (Vec3 pb : {wb.pts.front(), wb.pts.back()}) meet = meet || nodeKey(pa) == nodeKey(pb);
      if (!meet) return 0;
      seg = id; y = qy; return w;
    }
    return 0;
  }
  // Corner between junction ends f0 and f0+1 is the nose of a same-direction merge or diverge (no kerb, no give way).
  bool goreCorner(const Junction& J, int f0) const {
    size_t n = J.ends.size(); if (n < 2) return false;
    const End& A = J.ends[size_t(f0 + int(n)) % n]; const End& B = J.ends[size_t(f0 + 1 + int(n)) % n];
    float gap = B.ang - A.ang; if (gap <= 0) gap += 2 * kPi;
    if (gap > 0.5f) return false;
    auto ok = [&](const End& e, bool& tw) {
      const Road& r = roads[e.road]; const Chain& c = chains[e.chain]; const CV& cv = e.atStart ? c.v.front() : c.v.back();
      tw = e.atStart ? !cv.fwd : cv.fwd;
      return surfaceMerge(r,cv.p.y); };
    bool ta = false, tb = false; return ok(A, ta) && ok(B, tb) && ta == tb;
  }

  // Kerb, pavement, parapet or tunnel wall along an edge. side = +1 right edge, -1 left edge of the polyline direction.
  struct EdgeRow { Vec3 e; Vec3 n; float pave; bool kerb; int kind; float along; float hTop; bool boulevard = false;
                  float kScale = 1, gore = 0, goreY = 0, s = 0; int goreSeg = -1, road = -1, turn = -1;
                  int wear = -1, back = -1; float kerbW = kKerbW; };  // kind 0 ground 1 bridge 2 tunnel 3 island-side(no kerb)
  int openingSide(const EdgeRow& r) const {
    return r.road<0 ? r.turn : opening.side(roads[r.road].w->id,r.n.z<0);
  }
  // ---------- Street 201 park verge (Street201Verge.hpp, docs/Street201Verge.md) ----------
  bool driveEdge(const EdgeRow& r) const {
    if (!grade.ok || r.road < 0) return false;
    auto id = roads[r.road].w->id;
    return id == verge201::kDrive || id == verge201::kThroat;
  }
  bool parkCorner(const EdgeRow& r) const {
    if (!grade.ok || r.road >= 0) return false;
    float x = grade.u(r.e), t = std::abs(grade.s(r.e));
    return x > -7 && x < -3.5f && t > 2.5f && t < 5.3f;
  }
  bool parkSide(const EdgeRow& r) const {
    return grade.ok && r.road >= 0 && roads[r.road].w->id == verge201::kRoad && r.n.x > 0;
  }
  // A ground kerb row of Street 201 (or a corner off it) whose footway backs onto the park lawn 1035999941.
  bool vergeLawn(const EdgeRow& r) const {
    if (!park.ok || r.kind != 0 || !r.kerb || (r.road >= 0 && r.pave < 0.05f)) return false;  // corners taper to 0
    if (r.road >= 0 && roads[r.road].w->id != verge201::kRoad) return false;
    if (r.e.z < verge201::kNorthZ) return false;
    Vec3 q = r.e + r.n * (kKerbW + r.pave + 0.4f);
    return verge201::inside(park.ring, q.x, q.z);
  }
  // Clear distance from the kerb face outward: stops short of the mapped walk and of any carriageway.
  float vergeClear(const EdgeRow& r) const {
    const float lo = kKerbW + 0.5f, hi = kKerbW + r.pave + verge201::kFlatExtra + 6.f;
    for (float t = lo; t <= hi; t += 0.1f) {
      Vec3 p = r.e + r.n * t;
      if (verge201::walkDist(park, p.x, p.z) < verge201::kWalkHalf + verge201::kWalkClear || cover.covered(p, 0.0f)) return std::max(lo, t - 0.05f);
    }
    return hi;
  }
  // Turf level with the kerb top across the old footway and a little beyond, then a grass bank down under the park
  // lawn; one Grass surface per row pair, the dusty band where the cross path meets the kerb.
  void lawnStrip(const std::vector<EdgeRow>& rows, size_t k0, size_t k1) {
    using namespace verge201;
    const size_t M = k1 - k0 + 1; if (M < 2) return;
    std::vector<float> top(M), flat(M), toe(M), clear(M), minFlat(M);
    for (size_t q = 0; q < M; q++) {
      const EdgeRow& r = rows[k0 + q];
      top[q] = kKerbH * r.kScale + 0.004f + 0.015f * r.pave;
      clear[q] = vergeClear(r);
      // where the mapped walk swings in to the footway line (south end) the turf gives way to it instead of burying it
      minFlat[q] = std::min(kKerbW + r.pave, std::max(kKerbW + 0.5f, clear[q] - kBankMin));
      Profile p = profile(kKerbW, minFlat[q] - kKerbW, r.e.y + top[q] - kFoot, clear[q]); flat[q] = p.flat; toe[q] = p.toe;
    }
    for (int pass = 0; pass < 2; pass++) {  // no saw teeth where the clearance changes from row to row
      std::vector<float> f2 = flat, t2 = toe;
      for (size_t q = 1; q + 1 < M; q++) { f2[q] = 0.25f * (flat[q - 1] + 2 * flat[q] + flat[q + 1]); t2[q] = 0.25f * (toe[q - 1] + 2 * toe[q] + toe[q + 1]); }
      for (size_t q = 0; q < M; q++) {
        toe[q] = std::min(t2[q], std::max(clear[q], minFlat[q] + kBankMin));
        flat[q] = std::clamp(f2[q], minFlat[q], toe[q] - kBankMin);
      }
    }
    auto rowVerts = [&](size_t q, bool dust) {
      const EdgeRow& r = rows[k0 + q]; const Vec3 E = r.e, n = r.n; const float a = r.along, kh = kKerbH * r.kScale;
      Vec3 k2 = E + n * kKerbW + kUp * (kh + 0.004f), P = E + n * (kKerbW + r.pave) + kUp * top[q], F = E + n * flat[q] + kUp * top[q];
      Vec3 T0 = E + n * toe[q]; T0.y = kFoot;
      float drop = std::max(0.01f, F.y - kFoot), run = std::max(0.01f, toe[q] - flat[q]);
      Vec3 bn = unit(n * drop + kUp * run);
      auto col = [&](Vec3 p) {
        float v = vnoise(p.x / 5.f, p.z / 5.f), w = vnoise(p.x / 1.3f + 31, p.z / 1.3f);
        return dust ? kDust * (0.95f + 0.06f * v) : kLawn * (0.90f + 0.12f * v + 0.05f * w);
      };
      Material mt = dust ? Sand : Grass;  // crushed pale stone, not a paved footway
      float v0 = 0, v1 = r.pave, v2 = flat[q] - kKerbW, v3 = v2 + std::hypot(run, drop);
      toeMax = std::max(toeMax, toe[q]);
      // world-mapped UVs and position-only tint: where a junction corner run overlaps the arm's last row by a few
      // centimetres the two turf layers shade identically, so the seam cannot flicker
      (void)a; (void)v0; (void)v1; (void)v2; (void)v3;
      auto vx = [&](Vec3 p, Vec3 nn) {
        bool graded=parkSide(r) && grade.s(p)>grade.start;
        float uv=graded && dust ? .6f : .5f;
        return VX(p,nn,p.x*uv,p.z*uv,graded ? grade.tint(p,mt) : col(p),mt);
      };
      return std::vector<Vertex>{vx(k2, kUp), vx(P, kUp), vx(F, kUp), vx(F, bn), vx(T0, bn)};
    };
    for (size_t q = 0; q + 1 < M; q++) {
      const EdgeRow &A = rows[k0 + q], &B = rows[k0 + q + 1];
      Vec3 mid = (A.e + B.e) * 0.5f; bool beside = false;
      float off = crossOffset(park, mid.x, mid.z, &beside);
      bool dust = beside && std::fabs(off) < kCrossHalf;
      bool bank = parkSide(A) && std::max(grade.s(A.e),grade.s(B.e)) > grade.start;
      auto a = rowVerts(q,dust), b = rowVerts(q+1,dust);
      int panel=parkSide(A) ? opening.panel(mid) : -1;
      if (panel>=0) {
        // The three lawns share the exact kerb rows. Leave the whole width
        // to them, including the old bank and its end walls.
        for (const auto* r : {&a,&b}) {
          Vec3 stone=(*r)[0].p;
          opening.street[panel].push_back(stone);
          if (opening.panel(stone)<0)
            opening.seam[panel==2]={stone,(*r)[1].p,(*r)[2].p,(*r)[4].p};
        }
      } else if (bank) {
        // The graded garden starts at the old footway line. Preserve the
        // original flat and toe on the last row of the unaltered verge.
        if (grade.s(A.e)<grade.start || grade.s(B.e)<grade.start) {
          auto& last = grade.s(A.e)<grade.start ? a : b;
          southBank.flat = last[2].p; southBank.toe = last[4].p;
          if (opening.ok) southBank.toe=opening.foot(southBank.flat,southBank.toe);
        }
        strip(detail, {a,b}, {1,0,0,0});
      } else strip(detail, {a,b}, {1,1,0,1});
      float L = dist2d(A.e, B.e); (dust ? dustM : lawnM) += L;
    }
    // close the bank where the turf stops (throats, the footway beyond): grass end wall from the level top to the toe
    for (int endI = 0; endI < 2; endI++) {
      size_t q = endI ? M - 1 : 0, q2 = endI ? M - 2 : 1; const EdgeRow& r = rows[k0 + q];
      if (parkSide(r) && opening.panel(r.e)>=0) continue;
      if (parkSide(r) && grade.s(r.e) > grade.start) continue;
      Vec3 tn = unit2(r.e - rows[k0 + q2].e);
      Vec3 P = r.e + r.n * (kKerbW + r.pave) + kUp * top[q], F = r.e + r.n * flat[q] + kUp * top[q], T0 = r.e + r.n * toe[q], Pb = P;
      T0.y = Pb.y = kFoot;
      if (P.y < kFoot + 0.01f) continue;
      Mesh& m = detail.at(P); uint32_t b0 = uint32_t(m.v.size()); const Color c = kLawn * 0.8f;
      for (Vec3 p : {P, F, T0, Pb}) V(m, p, tn, dot(p, perpR(tn)), p.y, c, Grass);
      T(m, b0, b0 + 1, b0 + 2); T(m, b0, b0 + 2, b0 + 3);
    }
  }
  // Complete the two turf panels bounded by the actual street, curved
  // junction, driveway and Terrain rows. Interpolate *on* each edge segment
  // so intermediate knots never introduce a second estimate of its height.
  void gardenBank(Bank& bank, bool north) {
    using Row = std::vector<Vec3>;
    const auto& g=grade;
    const float join=north ? g.north : g.south;
    auto across = [&](Vec3 p) { return g.u(p); };
    auto along = [&](Vec3 p) { return g.s(p); };
    auto order = [](Row& v, auto coord) {
      std::sort(v.begin(),v.end(),[&](Vec3 a,Vec3 b) { return coord(a)<coord(b); });
      v.erase(std::unique(v.begin(),v.end(),[](Vec3 a,Vec3 b){ return length(a-b)<.001f; }),v.end());
    };
    auto on = [](const Row& v, auto coord, float t) {
      for (size_t i=1; i<v.size(); ++i) if (t<=coord(v[i])) {
        float a=coord(v[i-1]), b=coord(v[i]);
        return lerp(v[i-1],v[i],std::clamp((t-a)/(b-a),0.f,1.f));
      }
      return v.back();
    };
    order(bank.street,along); order(bank.corner,across); order(bank.drive,across);
    if (bank.street.size()<2 || bank.corner.size()<3 || bank.drive.size()<2) return;
    // Smooth the grass across each fan and keep the stone edge distinct.
    Mesh& m=detail.at(g.centre);
    const size_t first=m.v.size();
    std::map<std::array<float,4>,uint32_t> ids;
    auto vertex = [&](Vec3 p, Material mat, Vec3 normal) {
      auto [it,added]=ids.emplace(std::array{p.x,p.y,p.z,float(mat)},uint32_t(m.v.size()));
      if (added) {
        float uv=mat==Grass ? .5f : .6f;
        V(m,p,normal,p.x*uv,p.z*uv,g.tint(p,mat),mat);
      } else m.v[it->second].n=m.v[it->second].n+normal;
      return it->second;
    };
    auto face = [&](Vec3 a, Vec3 b, Vec3 c, Material mat=Grass) {
      Vec3 n=cross(b-a,c-a);
      if (std::abs(n.y)<.0001f) return;  // collapsed edge where the walk enters the paving
      if (n.y<0) n=-n;
      auto i=vertex(a,mat,n), j=vertex(b,mat,n), k=vertex(c,mat,n);
      T(m,i,j,k);
    };
    auto quad = [&](Vec3 a,Vec3 b,Vec3 c,Vec3 d,Material mat) {
      face(a,b,c,mat); face(a,c,d,mat);
    };
    Row seam;
    auto levels=g.stations(north);
    for (float t : levels) seam.push_back(g.row(t).front());
    if (north) {
      // Two mitres at the bend and two intersections with the crest paving.
      levels.push_back(g.s(g.bend));
      for (float side : {-1.f,1.f}) {
        levels.push_back(g.mitre(side));
        float a=join, b=12;
        for (int i=0; i<18; ++i) {
          float t=(a+b)*.5f;
          if (g.walk(t,side)>g.u(on(bank.street,along,t))) a=t; else b=t;
        }
        levels.push_back((a+b)*.5f);
      }
    }
    for (Vec3 p : bank.street) if (north ? g.s(p)>join : (g.s(p)<join && g.s(p)>g.start))
      levels.push_back(g.s(p));
    std::sort(levels.begin(),levels.end());
    Row prev, rim;
    for (float t : levels) {
      Vec3 l=on(bank.street,along,t), r=on(seam,along,t);
      Row v;
      if (north) {
        // Meet the last crest row at full height. Beyond it the bank falls
        // away against the existing fascia without moving the bridge.
        float run=t-g.s(bank.street.back());
        if (run>0) l=g.point(g.u(l),t,l.y-.32f*run);
        v.push_back(l);
        for (float side : {-1.f,1.f}) {
          float x=std::max(g.u(l),g.walk(t,side));
          Vec3 p=g.point(x,t,g.pathY(x,t));
          p.y=l.y+(p.y-l.y)*g.smooth((x-g.u(l))/1.25f);
          v.push_back(x==g.u(l) ? l : p);
        }
      } else {
        // Carry the level shoulder past the second palm before rolling down.
        Vec3 shoulder=lerp(l,r,.39f);
        shoulder.y=l.y+(r.y-l.y)*.12f;
        v={l,shoulder};
      }
      v.push_back(r);
      if (!prev.empty()) {
        float mid=(t+g.s(prev.back()))*.5f;
        for (size_t j=1; j<v.size(); ++j) {
          Material mat=Grass;
          if (north && j==2) mat=Pavers;
          if (!north && std::abs(mid-g.s(g.beacon))<verge201::kCrossHalf) mat=Sand;
          quad(prev[j-1],prev[j],v[j],v[j-1],mat);
        }
      } else if (!north) {
        // Stitch the unchanged, flat southern verge to the start of the slope.
        face(bank.street.front(),bank.flat,l);
        face(l,bank.flat,v[1]); face(v[1],bank.flat,r); face(r,bank.flat,bank.toe);
      }
      if (t==join) rim=v;
      prev=std::move(v);
    }
    if (north) {
      // Return the end of the bank to the island under the deck, clear of
      // the quay. The garden ring ends between the lawn and this toe.
      Vec3 lip=prev.front(), toe=g.point(g.u(lip),g.end+3.8f,-.105f);
      face(prev.back(),lip,toe);
      Vec3 under=g.point(g.u(lip)-3.5f,g.end,-.105f);
      face(lip,under,toe);
      face(lip,bank.street.back(),under);
    }
    Row garden=g.row(join);
    rim.insert(rim.end(),garden.begin()+1,garden.end());
    Vec3 pivot=north ? bank.street.front() : bank.street.back();
    bank.corner.front()=bank.kerb;
    bank.corner.back()=bank.drive.front();
    for (size_t i=1; i<bank.corner.size(); ++i) face(pivot,bank.corner[i-1],bank.corner[i]);
    Vec3 shoulder=on(bank.drive,across,-3.5f);
    face(pivot,bank.drive.front(),shoulder);
    face(pivot,shoulder,rim.front());

    // Merge the two sets of knots in three strips. Keep each side of the
    // angled walk exactly on its mapped line as it reaches the dropped kerb.
    std::vector<float> from{g.u(rim.front())}, to{g.u(shoulder)};
    for (float side : {-1.f,1.f}) {
      float x=g.walk(north ? 3.1f : -3.1f,side);
      for (int i=0; i<4; ++i) x=g.walk(g.s(on(bank.drive,across,x)),side);
      from.push_back(g.walk(join,side)); to.push_back(x);
    }
    from.push_back(g.back); to.push_back(g.back);
    for (size_t j=1; j<from.size(); ++j) {
      float a=from[j-1], b=to[j-1], da=from[j]-a, db=to[j]-b;
      auto part = [&](const Row& edge,float x,float width) {
        Row result{on(edge,across,x)};
        for (Vec3 p : edge) if (g.u(p)>x+.001f && g.u(p)<x+width-.001f) result.push_back(p);
        result.push_back(on(edge,across,x+width));
        return result;
      };
      auto x=part(rim,a,da), y=part(bank.drive,b,db);
      for (size_t i=0,k=0; i+1<x.size() || k+1<y.size();) {
        bool top=k+1==y.size() || (i+1<x.size() && (g.u(x[i+1])-a)/da < (g.u(y[k+1])-b)/db);
        face(x[i],y[k],top ? x[i+1] : y[k+1],j==2 ? Pavers : Grass);
        if (top) ++i; else ++k;
      }
    }
    Vec3 tip=bank.drive.back();
    quad(rim.back(),on(bank.drive,across,g.back),tip,g.point(g.u(tip),join,g.lawn),Grass);
    for (size_t i=first; i<m.v.size(); ++i) m.v[i].n=unit(m.v[i].n);
  }
  // The road chain continues onto both islands, in reverse map order.
  // Its sample labels change one row before the way boundary. Split at
  // the two actual shared nodes and leave both adjoining walks intact.
  bool malazWalk(const std::vector<EdgeRow>& rows,size_t i,size_t j,
                 const std::vector<std::vector<Vertex>>& R,const std::vector<char>& link) {
    size_t k=i;
    while (k<=j && (rows[k].road<0 || roads[rows[k].road].w->id!=kMarsaCauseway)) ++k;
    if (k>j) return false;
    const Road& road=roads[rows[k].road];
    const auto& pts=road.w->pts;
    if (!malazProfile(road)) return false;
    size_t west=j+1,east=j+1;
    for (k=i;k<=j;++k) {
      Vec3 centre=rows[k].e-rows[k].n*road.hw;
      if (dist2d(centre,pts.front())<.01f) west=k;
      if (dist2d(centre,pts.back())<.01f) east=k;
    }
    if (west>j || east>j) return false;
    size_t first=std::min(west,east),last=std::max(west,east);
    Vec3 axis=unit2(pts.back()-pts.front()), n=perpR(axis);
    if (dot(n,rows[first].n)<0) n=-n;
    malazborder::Bank bank{flat(pts.front()),axis,n,{}};
    for (k=first;k<=last;++k) {
      const auto& row=R[k-i];
      if (std::abs(rows[k].pave-2.f)>.01f || std::abs(rows[k].e.y)>.001f) return false;
      Vec3 centre=rows[k].e-rows[k].n*road.hw;
      float s=k==west ? 0.f : k==east ? road.L : dot(centre-bank.origin,axis);
      bank.rows.push_back({row[3].p,row[row.size()-3].p,s});
    }
    if (west>east) std::reverse(bank.rows.begin(),bank.rows.end());
    malazBanks.push_back(std::move(bank));
    // Keep the original kerbs at every distance, bridging the gap
    // between the far asphalt and the permanent walks.
    auto row=[&](size_t a) {return R.begin()+long(a-i);};
    if (i<first) strip(detail,{row(i),row(first+1)},link);
    std::vector<char> kerb(link.size(),0); kerb[0]=kerb[2]=1;
    strip(malazKerbs,{row(first),row(last+1)},kerb);
    if (last<j) strip(detail,{row(last),row(j+1)},link);
    return true;
  }
  void edgeStrip(const std::vector<EdgeRow>& rows, bool bwKerb, bool capAll = false) {
    if (rows.size() < 2) return;
    const Color stone{0.80f, 0.78f, 0.73f}, pavRes{0.80f, 0.62f, 0.52f}, cream{0.93f, 0.90f, 0.82f}, conc{0.70f, 0.69f, 0.66f};
    // split into runs of identical kind with kerbs present
    size_t i = 0;
    while (i + 1 < rows.size()) {
      if (!rows[i].kerb || rows[i].kind == 3) { i++; continue; }
      size_t j = i; while (j + 1 < rows.size() && rows[j + 1].kerb && rows[j + 1].kind == rows[i].kind) j++;
      if (j == i) { i++; continue; }
      int kind = rows[i].kind;
      if (kind == 2 && rows[i].road >= 0 && heavyTunnel(roads[rows[i].road])) { i = j; continue; }  // built by underpass::build
      // Street 201 crest (Q_0906, v02-1025): the parapet run takes the adjoining pavement row, so footway and wall continue
      // with no gap over open air; the low wall (0.70 m) tapers to the pavement at both ends
      const bool crest = kind == 1 && rows[i].road >= 0 && isQanatCrest(*roads[rows[i].road].w);
      if (crest && i > 0 && rows[i - 1].kerb && rows[i - 1].kind == 0) i--;
      if (crest && j + 1 < rows.size() && rows[j + 1].kerb && rows[j + 1].kind == 0) j++;
      // Carry the last retaining-wall panel and both walks to the deck row.
      const bool ramp = kind == 4 && throat && rows[i].road >= 0 && roads[rows[i].road].w->id == kGewanEntry;
      const bool joinDeck = ramp || (kind == 4 && rows[i].road >= 0 && lusail::graded(roads[rows[i].road].w->id));
      if (joinDeck && i > 0 && rows[i-1].kind == 1) --i;
      // The slip walk shares the first deck row. Keep the row indices
      // (and hence the stone wear) of the parapet and landing intact.
      const bool slipWalk = kind==0 && boulevardMerge.shoulder.chain>=0 && rows[j].road>=0 &&
                            roads[rows[j].road].w->id==BoulevardMerge::slipIn;
      if ((joinDeck || slipWalk) && j+1 < rows.size() && rows[j+1].kind == 1) ++j;
      // utility strip only on residential streets (Qanat); one column layout per run
      const bool utilRun = kind == 0 && rows[i].road >= 0 && roads[rows[i].road].rank == 5 && !roads[rows[i].road].service;
      const int lawnSide=kind==0 ? openingSide(rows[i]) : -1;
      const bool avenue=street110On && kind==0 && rows[i].road>=0 &&
                        street110::approach(roads[rows[i].road].w->id);
      // The two continuous verges between the shop drives (Q_4962, Q_4971).
      float s0=marsa_span::station(rows[i].e), s1=marsa_span::station(rows[j].e);
      const bool shop=avenue && std::min(s0,s1)<-190 && std::max(s0,s1)>-190;
      Sink& verge=avenue ? avenueGround : detail;
      std::vector<std::vector<Vertex>> R; std::vector<char> link;
      for (size_t k = i; k <= j; k++) {
        EdgeRow r = rows[k]; if (r.kind != kind) r.hTop = rows[k == i ? i + 1 : k - 1].hTop;  // crest end row: deck half width
        Vec3 n = r.n, out = -n; float a = r.along;
        Vec3 E = r.e; std::vector<Vertex> row;
        if (kind == 2) {  // tunnel wall
          Vec3 top = Vec3{E.x, r.hTop, E.z};
          float outerY = std::min(-.4f,r.hTop+.1f);
          row = {VX(E, out, a, E.y, conc, Concrete), VX(top, out, a, r.hTop, conc, Concrete),
                 VX(top, kUp, a, 0, conc, Concrete), VX(top + n * 0.35f, kUp, a, 0.35f, conc, Concrete),
                 VX(top + n * 0.35f, n, a, r.hTop, conc, Concrete), VX(Vec3{E.x, outerY, E.z} + n * 0.35f, n, a, outerY, conc, Concrete)};
          link = {1, 0, 1, 0, 1};
        } else {
          float kh = kKerbH * (kind == 0 ? r.kScale : 1.f);  // dropped to 3 cm at access throats
          Vec3 k0 = E, k1 = E + n * 0.015f + kUp * kh, k2 = E + n * r.kerbW + kUp * (kh + 0.004f);
          if (lawnSide>=0 && r.road>=0) k2.y=opening.backHeight(lawnSide,k2,E.y+kKerbH+.004f);
          Vec3 p1 = E + n * (r.kerbW + r.pave) + kUp * (kh + 0.004f + 0.015f * r.pave);
          if (r.back>=0) {
            p1=laneFlare.walk[r.back];
            r.pave=dot(p1-k2,n);
          }
          // pale worn unpainted kerb (q294): slow tonal drift per metre instead of one flat stone colour
          float wear = 0.94f + 0.09f * vnoise(a / 3.1f, float((r.wear<0 ? int(i) : r.wear) & 7) * 13.f);
          Color sc = (bwKerb || shop) ? Color{0.9f, 0.9f, 0.88f} : stone * wear; Material sm = (bwKerb || shop) ? Paint : Stone;
          const auto id = r.road >= 0 ? roads[r.road].w->id : 0;
          const bool entrance = id == abraj::safliya || id == abraj::street100 || id == abraj::slip;
          const Color pink{.64f,.56f,.54f};
          const Color pav = entrance ? pink : id == kGewanEntry ? lerp(pavRes,pink,splitter::shoulder(E.x))
                                                    : r.boulevard ? Color{0.74f, 0.72f, 0.68f} : pavRes;
          if (entrance && n.z > .7f) sc = {.23f,.22f,.22f};
          row = {VX(k0, out, a, 0, sc, sm), VX(k1, out, a, kh, sc, sm), VX(k1, kUp, a, 0, sc, sm), VX(k2, kUp, a, r.kerbW, sc, sm)};
          if (kh < .01f && (driveEdge(r) || parkSide(r) || lawnSide>=0)) row[0].n = row[1].n = kUp;
          if (kind == 0 && utilRun) {  // 0.3 m pale concrete utility strip behind the kerb where the pavement is wide enough
            float ut = r.pave > 0.8f ? 0.3f : 0.f;
            Vec3 u1 = E + n * (kKerbW + ut) + kUp * (kh + 0.004f + 0.015f * ut);
            const Color util{0.78f, 0.77f, 0.73f};
            for (Vertex v : {VX(k2, kUp, a, 0, util, Concrete), VX(u1, kUp, a, ut, util, Concrete), VX(u1, kUp, a * 0.5f, 0, pav, Pavers)}) row.push_back(v);
          } else row.push_back(VX(k2, kUp, a * 0.5f, 0, pav, Pavers));
          row.push_back(VX(p1, kUp, a * 0.5f, r.pave * 0.5f, pav, Pavers));
          if (kind == 1) {  // bridge: cream parapet wall, outer fascia, half soffit
            float wh = 0.92f;
            if (crest) { float t = std::clamp(std::min(a - rows[i].along, rows[j].along - a) / 3.f, 0.f, 1.f); wh = 0.70f * t * t * (3 - 2 * t); }
            if (r.road >= 0 && veneziarail::railWay(roads[r.road].w->id)) wh = veneziarail::kPlinthH;  // plinth under the iron bays
            Vec3 w0 = p1, w1 = p1 + kUp * wh, w2 = p1 + n * 0.32f + kUp * wh, w3 = Vec3{w2.x, E.y - 0.95f, w2.z};
            Vec3 c0 = r.e - n * r.hTop + Vec3{0, -0.95f, 0};  // hTop carries the half width here
            c0.y = E.y - 0.95f;
            for (Vertex v : std::initializer_list<Vertex>{VX(w0, out, a, 0, cream, Stucco), VX(w1, out, a, wh, cream, Stucco),
                 VX(w1, kUp, a, 0, cream, Stucco), VX(w2, kUp, a, 0.32f, cream, Stucco),
                 VX(w2, n, a, 0, cream, Stucco), VX(w3, n, a, w2.y - w3.y, cream, Stucco),
                 VX(w3, -kUp, a, 0, conc, Concrete), VX(c0, -kUp, a, dist2d(w3, c0), conc, Concrete)}) row.push_back(v);
            link = {1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1};
          } else if (kind == 4) {  // raised ramp (Gewan): cream retaining wall to ground, stucco coping meets the deck parapet
            float wh = 0.92f * (id == kGewanEntry ? 1.f : std::clamp(E.y / 0.6f, 0.f, 1.f));
            Vec3 w0 = p1, w1 = p1 + kUp * wh, w2 = p1 + n * 0.32f + kUp * wh, w3 = Vec3{w2.x, -0.25f, w2.z};
            const Color coping{0.93f, 0.89f, 0.79f};
            for (Vertex v : std::initializer_list<Vertex>{VX(w0, out, a, 0, cream, Stucco), VX(w1, out, a, wh, cream, Stucco),
                 VX(w1, kUp, a, 0, coping, Stucco), VX(w2, kUp, a, 0.32f, coping, Stucco),
                 VX(w2, n, a, 0, cream, Stucco), VX(w3, n, a, w2.y - w3.y, cream, Stucco)}) row.push_back(v);
            link = {1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1};
          } else {
            Vec3 d0 = p1, d1 = Vec3{p1.x, std::min(E.y, 0.f) - 0.25f, p1.z};  // raised grade: face down to ground, no air
            row.push_back(VX(d0, n, a * 0.5f, 0, pav, Pavers)); row.push_back(VX(d1, n, a * 0.5f, 0.3f, pav, Pavers));
            link = utilRun ? std::vector<char>{1, 0, 1, 0, 1, 0, 1, 0, 1} : std::vector<char>{1, 0, 1, 0, 1, 0, 1};
          }
        }
        R.push_back(std::move(row));
      }
      if (slipParapet.slip>=0 && kind==0 && rows[i].road==slipParapet.slip && rows[i].n.z<0)
        slipParapet.build(detail,marks,faces,rows,i,R);
      const bool apron = kind==0 && (driveEdge(rows[i]) || parkCorner(rows[i]));
      // Both approaches run eastwards. Only the south-facing normal
      // on the registered slip points into garden 1036003536.
      if (slipWalk && rows[i].n.z>0 && boulevardgarden::present(map)) {
        sliplawn::build(detail,avenueGround,rows,i,R,link);
      } else if (kind==0 && malazWalk(rows,i,j,R,link)) {
        // The walk, wall and shared planting are emitted together after finish().
      } else if (lawnSide>=0) {
        for (auto& row:R) {
          row.resize(4);
          opening.edge(lawnSide,row[3].p,rows[i].road<0);
        }
        // The garden edge is a 50 mm step above the compound paving.
        // Split the coping there and close the exposed stone cross section.
        for (size_t k=0;k<R.size();++k) {
          Vec3 p=R[k][3].p;
          if (std::abs(opening.garden(p))>.001f) continue;
          bool outsideFirst=opening.garden(R.front()[3].p)<0;
          auto lower=R[k];
          lower[3].p.y=opening.paving;
          Mesh& m=detail.at(p);
          uint32_t base=uint32_t(m.v.size());
          for (auto v:{R[k][2],R[k][3],lower[3]}) { v.n=-opening.inward; m.v.push_back(v); }
          T(m,base,base+1,base+2);
          R.insert(R.begin()+long(k+!outsideFirst),lower);
          break;
        }
        strip(detail,R,{1,0,1});
      } else if (apron) {
        // Only the stone kerb remains here. The matching garden surface
        // replaces both the rose-brick retaining face and corner end caps.
        strip(detail, R, {1,0,1,0,0,0,0});
        for (const auto& row : R) {
          Vec3 q=row[3].p;
          Bank& bank=grade.s(q)>0 ? northBank : southBank;
          (driveEdge(rows[i]) ? bank.drive : bank.corner).push_back(q);
        }
      } else if ((shop || bwKerb) && kind == 0) {
        if (shop) {
          // Turf replaces the walk up to the planted shop frontage. Match
          // the dropped paving at both ends so each driveway stays open.
          for (size_t k=0;k<R.size();++k) {
            auto& row=R[k];
            auto& edge=rows[i+k];
            float s=marsa_span::station(edge.e);
            float width=marsa_span::lateral(edge.e)>0 ? 5.40f : 3.75f;
            float t=std::clamp(std::min(std::abs(s-s0),std::abs(s-s1))/3.f,0.f,1.f);
            Vec3 back=lerp(row[row.size()-3].p,row[3].p+edge.n*width,t);
            Color lawn=Color{.39f,.52f,.235f}*(.92f+.12f*hashf(int(k),34));
            row.resize(4);
            for (Vec3 p:{row[3].p,back}) row.push_back(VX(p,kUp,p.x*.5f,p.z*.5f,lawn,Grass));
            row.push_back(VX(back,edge.n,edge.along,0,lawn*.8f,Grass));
            row.push_back(VX({back.x,-.25f,back.z},edge.n,edge.along,.35f,lawn*.8f,Grass));
          }
          link={1,0,1,0,1,0,1};
        }
        // black and white kerb blocks (1 m): emit kerb faces per block with hard colour change, pavement as usual
        std::vector<char> paveOnly(link.size(), 0); for (size_t q = 4; q + 1 < link.size(); q++) paveOnly[q] = link[q];
        strip(verge, R, paveOnly);
        for (size_t k = 0; k + 1 < R.size(); k++) {
          float a0 = rows[i + k].along, a1 = rows[i + k + 1].along;
          for (float a = std::floor(a0); a < a1; a += 1.0f) {
            float t0 = std::max(0.f, (a - a0) / (a1 - a0)), t1 = std::min(1.f, (a + 1 - a0) / (a1 - a0)); if (t1 <= t0) continue;
            Color c = (int(a) & 1) ? Color{0.07f, 0.07f, 0.075f} : Color{0.92f, 0.92f, 0.9f};
            if (shop) c=((int(a)&1) ? Color{.14f,.15f,.13f} : Color{.88f,.77f,.52f})*
                        (.95f+.08f*hashf(int(a),26));
            std::vector<std::vector<Vertex>> blk(2);
            for (int z = 0; z < 2; z++) { float t = z ? t1 : t0;
              for (int q = 0; q < 4; q++) { Vertex v = R[k][q]; v.p = lerp(R[k][q].p, R[k + 1][q].p, t); v.c = c; blk[z].push_back(v); } }
            strip(verge, blk, {1, 0, 1});
          }
        }
      } else if (kind == 0 && park.ok) {
        // Street 201 park verge: turf from the kerb in place of the footway, cross band at the beacon (Q_0882)
        std::vector<char> lawnRow(j - i + 1, 0); bool any = false;
        for (size_t k = i; k <= j; k++) {
          lawnRow[k - i] = vergeLawn(rows[k]); any |= lawnRow[k - i] != 0;
          if (parkSide(rows[k])) {
            Vec3 back=R[k-i][R[k-i].size()-3].p;
            float t=grade.s(back);
            if (t>=-34 && t<24) {
              Bank& bank=t>0 ? northBank : southBank;
              bank.street.push_back(back);
              if (std::abs(t)<5) bank.kerb=R[k-i][3].p;
            }
          }
        }
        // The turf meets the entire outer edge up to the bridge. There
        // must be no rose retaining panel through the walk at the landing.
        if (parkSide(rows[i]) && grade.s(rows[i].e)>0 && grade.s(rows[j].e)>0)
          link.back()=0;
        if (!any) strip(verge, R, link);
        else {
          std::vector<char> kerbOnly(link.size(), 0); kerbOnly[0] = kerbOnly[2] = 1;
          for (size_t a = 0, M = R.size(); a + 1 < M;) {
            const bool L = lawnRow[a] && lawnRow[a + 1]; size_t b = a + 1;
            while (b + 1 < M && bool(lawnRow[b] && lawnRow[b + 1]) == L) b++;
            std::vector<std::vector<Vertex>> sub(R.begin() + long(a), R.begin() + long(b) + 1);
            strip(detail, sub, L ? kerbOnly : link);
            if (L) lawnStrip(rows, i + a, i + b);
            a = b;
          }
        }
      } else if (ramp) {
        // Retain the original continuous contact planes and quad validation.
        // Only the kerb, walk and coping from this strip go to the renderer.
        Sink plan{kChunk,0,kDetailFar,{}};
        strip(plan,R,link,false,{faces,6});
        for (auto& row:R) {
          row[0].c=row[0].c*.74f;
          row[5].c=row[5].c*.89f;
          row[8].c=row[9].c=gewanwalls::coping;
        }
        strip(detail,R,{1,0,1,0,1,0,0,0,1,0,0});
        gewanwalls::build(detail,R);
      } else if (kind==1 || kind==4) strip(detail, R, link, false, {faces,6});
      else if (kind==2) strip(detail, R, link, false, {faces,0});
      else if (!laneFlare.sharedWalk(verge,rows,i,R,link)) strip(verge, R, link);
      if (kind == 0) {
        // end caps: no open kerb or pavement section (black walls) where a run stops at a throat or a gore
        for (int endI = 0; endI < 2; endI++) {
          const auto& rw = endI ? R.back() : R.front(); size_t k = endI ? j : i, k2 = endI ? j - 1 : i + 1;
          // The paving finishes slightly above the transverse nose kerb.
          const bool noseCap=slipWalk && endI && rows[k].s==boulevardMerge.nose;
          if (apron || lawnSide>=0 || (rows[k].kScale >= 1 && !capAll && !noseCap)) continue;
          Vec3 tn = unit2(rows[k].e - rows[k2].e), B{rw[0].p.x, rw.back().p.y, rw[0].p.z};
          Mesh& m = detail.at(rw[0].p); uint32_t b0 = uint32_t(m.v.size());
          for (Vec3 p : {B, rw[0].p, rw[1].p, rw[3].p, rw[rw.size() - 3].p, rw.back().p}) V(m, p, tn, dot(p, perpR(tn)), p.y, stone * 0.9f, Stone);
          for (uint32_t q = 1; q + 1 < 6; q++) T(m, b0, b0 + q, b0 + q + 1);
        }
        // concrete gutter band on the asphalt beside the kerb (decal band)
        std::vector<std::vector<Vertex>> gut; const Color gc{0.47f, 0.465f, 0.45f};
        const int grk = rows[i].road >= 0 ? roads[rows[i].road].rank : 9;
        for (size_t k = i; k <= j && !avenue && (grk == 4 || grk == 5); k++) { const EdgeRow& r = rows[k];
          gut.push_back({VX(r.e - r.n * 0.3f + kUp * kDecalY, kUp, r.along, 0, gc, Concrete), VX(r.e + kUp * kDecalY, kUp, r.along, 0.3f, gc, Concrete)}); }
        strip(decals, gut, {1});
      }
      // white rail on posts above bridge parapets (01_0302); black diamond lattice on the Corso Venezia bridge (02 1073)
      if (kind == 1 && rows[i].road >= 0 && roads[rows[i].road].w->id == kCorsoBridge) {
        std::vector<Vec3> base, nn; std::vector<float> al;
        for (size_t k = i; k <= j; k++) { const EdgeRow& r = rows[k]; base.push_back(r.e + r.n * (kKerbW + r.pave + 0.16f) + kUp * (kKerbH + 0.92f)); nn.push_back(r.n); al.push_back(r.along); }
        ironFence(base, nn, al, 0.f, 0.62f, true);
      }
      if (ramp) {
        // Close the exposed ends at the measured transverse section.
        for (const auto* rw : {&R.front(),&R.back()}) {
          if (std::abs(splitter::station((*rw)[6].p)) > .02f) continue;
          Mesh& m = detail.at((*rw)[6].p); uint32_t b = uint32_t(m.v.size());
          for (int q : {6,7,9,11}) {
            Vec3 p = (*rw)[q].p;
            if (q == 6) p.y = (*rw)[11].p.y;
            V(m,p,-splitter::tangent,dot(p-splitter::origin,splitter::normal),p.y,gewanwalls::putty,Stucco);
          }
          size_t before = m.i.size();
          Q(m,b,b+1,b+2,b+3);
          if (m.i.size()==before+6) faces.add(m.v[b+1].p,m.v[b+2].p,m.v[b].p.y,m.v[b+3].p.y);
        }
      }
      if (kind == 1) {
        const bool corso = rows[i].road >= 0 && roads[rows[i].road].w->id == kCorsoBridge;
        const bool venezia = rows[i].road >= 0 && veneziarail::railWay(roads[rows[i].road].w->id);
        // close both ends of the parapet wall
        for (int endI = 0; endI < 2 && !crest; endI++) {  // crest ends taper to the pavement instead
          size_t k = endI ? j : i, k2 = endI ? j - 1 : i + 1;
          Vec3 tn = unit2(rows[k].e - rows[k2].e);
          const auto& rw = R[k - i];  // columns 6..9 are the wall inner/top corners
          Vec3 a = rw[6].p, b = rw[7].p, c2 = rw[9].p, d = Vec3{rw[9].p.x, rw[6].p.y, rw[9].p.z};
          Mesh& m = detail.at(a);
          const Color cream{0.93f, 0.90f, 0.82f};
          uint32_t q0 = V(m, a, tn, 0, 0, cream, Stucco), q1 = V(m, b, tn, 0, 0.92f, cream, Stucco), q2 = V(m, c2, tn, 0.32f, 0.92f, cream, Stucco), q3 = V(m, d, tn, 0.32f, 0, cream, Stucco);
          size_t before = m.i.size();
          Q(m, q0, q1, q2, q3);
          if (m.i.size()==before+6) faces.add(b,c2,a.y,d.y);
          if (venezia) { const Vec3 up = kUp * (veneziarail::kOrigWallH - veneziarail::kPlinthH); faces.add(b + up, c2 + up, b.y, c2.y); }  // keep the 0.92 m end face
        }
        std::vector<std::vector<Vertex>> rail; Color white{0.95f, 0.95f, 0.93f};
        float lastPost = -1e9f;
        if (crest) {  // two round white tubes 0.87 and 1.02 m above the pavement on posts, panel joints every 3 m (Q_0906)
          CanalPiers::Cuts cuts;
          if (rows[i].n.x<0) cuts=canalPiers.build(detail,faces,byId(CanalPiers::bridge),R);
          for (float off : {0.17f, 0.32f}) {
            std::vector<std::vector<Vertex>> tube;
            for (size_t k = i; k <= j; k++) {
              const auto& rw = R[k - i]; float t = (rw[7].p.y - rw[6].p.y) / 0.70f; Vec3 n = rows[k].n;
              Vec3 c = (rw[7].p + rw[9].p) * 0.5f + kUp * (off * t); std::vector<Vertex> ring;
              for (int q = 0; q <= 6; q++) { float an = float(q) * kPi / 3; Vec3 d = n * std::cos(an) + kUp * std::sin(an);
                ring.push_back(VX(c + d * 0.024f, d, rows[k].along, float(q) / 6, white, Metal)); }
              tube.push_back(std::move(ring));
            }
            CanalPiers::tubes(detail,tube,cuts);
          }
          float lastJoint = rows[i].along;
          for (size_t k = i; k <= j; k++) {
            const auto& rw = R[k - i]; float wh = rw[7].p.y - rw[6].p.y; Vec3 n = rows[k].n, X = n, Z = perpR(n);
            if (wh < 0.69f || rows[k].along - lastJoint < 3.f) continue;
            lastJoint = rows[k].along; Vec3 top = (rw[7].p + rw[9].p) * 0.5f;
            if (std::any_of(cuts.begin(),cuts.end(),[&](auto g){return lastJoint>=g.start && lastJoint<=g.end;})) continue;
            box(detail.at(top), top + kUp * 0.17f, X, Z, {0.025f, 0.17f, 0.025f}, white, Metal);
            box(detail.at(top), lerp(rw[6].p, rw[7].p, 0.5f) - n * 0.004f, X, Z, {0.006f, wh * 0.5f - 0.01f, 0.007f}, cream * 0.86f, Stucco);
          }
        }
        for (size_t k = i; k <= j; k++) {
          if (corso || crest || venezia) break;
          const EdgeRow& r = rows[k]; Vec3 base = r.e + r.n * (kKerbW + r.pave + 0.16f) + kUp * (kKerbH + 0.92f);
          Vec3 t0 = base + kUp * 0.42f, n = r.n;
          rail.push_back({VX(t0 - n * 0.035f, -n, r.along, 0, white, Metal), VX(t0 - n * 0.035f + kUp * 0.05f, -n, r.along, 0.05f, white, Metal),
                          VX(t0 - n * 0.035f + kUp * 0.05f, kUp, r.along, 0, white, Metal), VX(t0 + n * 0.035f + kUp * 0.05f, kUp, r.along, 0.07f, white, Metal),
                          VX(t0 + n * 0.035f + kUp * 0.05f, n, r.along, 0, white, Metal), VX(t0 + n * 0.035f, n, r.along, 0.05f, white, Metal)});
          if (r.along - lastPost >= 2.4f) {
            lastPost = r.along; Vec3 X = n, Z = perpR(n);
            box(detail.at(base), base + kUp * 0.21f, X, Z, {0.035f, 0.21f, 0.035f}, white, Metal);
          }
        }
        strip(detail, rail, {1, 0, 1, 0, 1});
        if (venezia && R.size() == j - i + 1) {  // canal bridge footways (docs/VeneziaRail.md): piers and iron bays, instanced in finish()
          std::vector<Vec3> line;
          for (size_t k = i; k <= j; k++) line.push_back(R[k - i][6].p + rows[k].n * (veneziarail::kWallT * 0.5f));
          veneziarail::Layout lay = veneziarail::layout(line);
          venPiers.insert(venPiers.end(), lay.piers.begin(), lay.piers.end());
          venBays.insert(venBays.end(), lay.bays.begin(), lay.bays.end());
          // The barrier keeps the original 0.92 m parapet face above the lowered plinth.
          const float up = veneziarail::kOrigWallH - veneziarail::kPlinthH;
          for (size_t k = i; k < j; k++)
            for (int col : {7, 10}) { Vec3 a = R[k - i][col].p, b = R[k + 1 - i][col].p; faces.add(a + kUp * up, b + kUp * up, a.y, b.y); }
        }
      }
      i = j;
    }
  }


  // ---------- Ras Saihan turning circle (way 151514601, node 1643270449; TurningCircle.hpp, docs/TurningCircle.md) ----------
  // The plain carriageway is trimmed at the flare tangent cross-section; from there one asphalt pad (round head plus two
  // tangent flares), one kerb and footway ring continuing the approach profile, a dark planted verge clipped inside the
  // mapped land edge (rock armour starts there), and a cheap far version. Gated by turning::matches(map).
  struct Head { bool on = false; int chain = -1, road = -1; bool atStart = false; float y = 0, trim = 0; turning::Axis ax{};
                std::vector<std::vector<Vec3>> land; };
  Head tc;
  struct HS { float a, l, na, nl, s, w; };  // kerb-face sample: local position, outward normal, arc length, blend 0 approach..1 round
  Vec3 hp(float a, float l, float y) const { const auto& A = tc.ax; return {A.cx + A.tx * a + A.rx * l, y, A.cz + A.tz * a + A.rz * l}; }
  Vec3 hd(float a, float l) const { const auto& A = tc.ax; return {A.tx * a + A.rx * l, 0, A.tz * a + A.rz * l}; }
  // Kerb face from the left tangent point round the far side to the right tangent point (left/right of travel to the end).
  static std::vector<HS> headEdge(float step) {
    using namespace turning;
    const float aT = aTangent(), Fl = kHalf + kFillet;
    std::vector<HS> out; float s = 0;
    auto push = [&](float a, float l, float na, float nl, float w) {
      if (!out.empty()) { float d = std::hypot(a - out.back().a, l - out.back().l); if (d < 1e-3f) return; s += d; }
      out.push_back({a, l, na, nl, s, w}); };
    auto fillet = [&](float sg, bool fromSeam) {
      const float fa = aT, fl = sg * Fl;
      float p0 = std::atan2(-sg, 0.f), p1 = std::atan2(-fl, -fa), d = p1 - p0;
      if (d > kPi) d -= 2 * kPi;
      if (d < -kPi) d += 2 * kPi;
      int n = std::max(4, int(std::ceil(std::fabs(d) * kFillet / step)));
      for (int i = 0; i <= n; i++) {
        float f = float(fromSeam ? i : n - i) / float(n), ph = p0 + d * f, ca = std::cos(ph), sl = std::sin(ph);
        push(fa + kFillet * ca, fl + kFillet * sl, -ca, -sl, f * f * (3 - 2 * f));
      }
    };
    fillet(-1.f, true);
    const float th = std::atan2(Fl, aT);  // flare meets the circle at +-th from the far axis
    int n = int(std::ceil(2 * th * kR / step));
    for (int i = 1; i < n; i++) { float t = -th + 2 * th * float(i) / float(n); push(kR * std::cos(t), kR * std::sin(t), std::cos(t), std::sin(t), 1.f); }
    fillet(1.f, false);
    return out;
  }
  float landReach(Vec3 p, Vec3 n) const {  // distance along n from p to the mapped land edge round the head
    float best = 1e9f;
    for (const auto& r : tc.land) for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
      float ex = r[i].x - r[j].x, ez = r[i].z - r[j].z, ax = r[j].x - p.x, az = r[j].z - p.z, den = n.x * ez - n.z * ex;
      if (std::fabs(den) < 1e-9f) continue;
      float t = (ax * ez - az * ex) / den, u = (ax * n.z - az * n.x) / den;
      if (t > 0 && u >= 0 && u <= 1) best = std::min(best, t);
    }
    return best;
  }
  void headPrepare() {
    using namespace turning;
    if (!matches(map)) return;
    int ri = -1; for (int i = 0; i < int(roads.size()); i++) if (roads[i].w->id == kWay) ri = i;
    if (ri < 0) return;
    const Road& rd = roads[ri];
    auto skip = [&](const char* why) { st.notes.push_back(std::string("turning circle 151514601 not built: ") + why); };
    if (std::fabs(rd.hw - kHalf) > 0.01f || rd.bridge || rd.tunnel || rd.paveL != rd.paveR) return skip("approach profile changed");
    const Vec3 endP{kNodeX, 0, kNodeZ};
    for (int ci = 0; ci < int(chains.size()) && tc.chain < 0; ci++) {
      const Chain& c = chains[ci]; if (c.closed || c.v.size() < 2) continue;
      for (int e = 0; e < 2; e++) {
        const CV& v = e ? c.v.back() : c.v.front();
        if (v.r != ri || dist2d(v.p, endP) > 0.01f || (e ? c.trimB : c.trimA) > 0) continue;
        if (nodeBranches[node(v.p)] != 1) continue;
        tc.chain = ci; tc.atStart = e == 0; break;
      }
    }
    if (tc.chain < 0) return skip("no dead-end chain at the node");
    tc.ax = axis(); tc.trim = aNode() - aTangent();
    Chain& c = chains[tc.chain];
    for (const CV& v : c.v) {  // chain vertices inside the flare length must lie on the straight approach line
      float a, l; local(v.p.x, v.p.z, a, l);
      if (a > aTangent() - 2 && std::fabs(l) > 0.02f) return skip("approach bends inside the flare");
    }
    tc.y = frameAt(c, roads, tc.atStart ? tc.trim : c.len - tc.trim).p.y;
    if (std::fabs(tc.y) > 0.05f || std::fabs((tc.atStart ? c.v.front() : c.v.back()).p.y - tc.y) > 0.05f) return skip("deck not level");
    const Vec3 C = hp(0, 0, 0);
    for (int ci = 0; ci < int(chains.size()); ci++) if (ci != tc.chain)
      for (const CV& v : chains[ci].v) if (dist2d(v.p, C) < kR + kPlant + 6) return skip("another carriageway reaches the head");
    for (const Way& w : map.ways) if (w.closed && w.get("pearl") == "land" && w.pts.size() > 2 && Cover::inRing(w.pts, C.x, C.z)) tc.land.push_back(w.pts);
    (tc.atStart ? c.trimA : c.trimB) = tc.trim;
    tc.road = ri; tc.on = true;
    // carriageway cover for the pad: from 2 cm past the seam (the chain covers the rest) so approach kerb probes stay closed
    const float aT = aTangent(); std::vector<Vec3> ring{hp(aT + 0.02f, -kHalf, tc.y)};
    for (const HS& q : headEdge(0.5f)) if (q.a > aT + 0.02f) ring.push_back(hp(q.a, q.l, tc.y));
    ring.push_back(hp(aT + 0.02f, kHalf, tc.y));
    cover.addPoly(ring, tc.y);
  }
  void headEmit() {
    if (!tc.on) return;
    using namespace turning;
    const Road& rd = roads[tc.road];
    const float y = tc.y, aT = aTangent();
    // the approach edge row clips its pavement in 0.5 m probe steps (emitChain), so an open causeway keeps 2.0 of 2.4 m
    float pave = rd.paveL ? std::floor((rd.pave + 1e-3f) / 0.5f) * 0.5f : 0.f; if (pave < 0.9f) pave = 0.f;
    const float ut = rd.rank == 5 && !rd.service && pave > 0.8f ? 0.3f : 0.f;  // utility strip behind the approach kerb
    const Vec3 C = hp(0, 0, y);
    // offsets from the kerb face: inner pale band, pavers, outer pale band (path edge), planted verge
    struct Prof { float d1, d2, d3, d4, clear; };
    float minClear = 1e9f;
    auto prof = [&](const HS& q) {
      auto mix = [&](float a, float b) { return a + (b - a) * q.w; };
      Prof p{mix(kKerbW + ut, kInner), mix(kKerbW + pave, kPavers), mix(kKerbW + pave, kPath), 0, 0};
      p.clear = landReach(hp(q.a, q.l, y), hd(q.na, q.nl));
      p.d4 = std::clamp(std::min(mix(p.d3, kPlant), p.clear - 0.4f), p.d3, kPlant);
      return p;
    };
    const Color stone{0.80f, 0.78f, 0.73f}, util{0.78f, 0.77f, 0.73f}, pale{0.86f, 0.84f, 0.78f}, pavRes{0.80f, 0.62f, 0.52f}, pavRing{0.73f, 0.67f, 0.60f},
                plant{0.37f, 0.38f, 0.28f}, gc{0.47f, 0.465f, 0.45f};
    auto lerpC = [](Color a, Color b, float t) { return a + (b - a) * t; };
    const std::vector<HS> E = headEdge(0.8f);
    // kerb, footway and verge ring; the seam row equals the approach edge row (edgeStrip, kind 0) vertex for vertex
    std::vector<std::vector<Vertex>> rows, gut;
    for (const HS& q : E) {
      Prof p = prof(q); minClear = std::min(minClear, p.clear - p.d3);
      Vec3 P = hp(q.a, q.l, y), N = hd(q.na, q.nl), out = -N;
      auto Y = [&](float d) { return y + kKerbH + 0.004f + 0.015f * (d - kKerbW); };
      auto at = [&](float d, float yy) { Vec3 r = P + N * d; r.y = yy; return r; };
      float wear = 0.94f + 0.09f * vnoise(q.s / 3.1f, 7.f), s = q.s;
      Color sc = stone * wear, band = lerpC(util, pale, q.w), pv = lerpC(pavRes, pavRing, q.w);
      Vec3 k1 = P + N * 0.015f + kUp * kKerbH, k2 = at(kKerbW, Y(kKerbW)), q1 = at(p.d1, Y(p.d1)), q2 = at(p.d2, Y(p.d2)), q3 = at(p.d3, Y(p.d3));
      rows.push_back({VX(P, out, s, 0, sc, Stone), VX(k1, out, s, kKerbH, sc, Stone), VX(k1, kUp, s, 0, sc, Stone), VX(k2, kUp, s, kKerbW, sc, Stone),
                      VX(k2, kUp, s * 0.5f, 0, band, Concrete), VX(q1, kUp, s * 0.5f, p.d1 * 0.5f, band, Concrete),
                      VX(q1, kUp, s * 0.5f, p.d1 * 0.5f, pv, Pavers), VX(q2, kUp, s * 0.5f, p.d2 * 0.5f, pv, Pavers),
                      VX(q2, kUp, s * 0.5f, p.d2 * 0.5f, pale, Concrete), VX(q3, kUp, s * 0.5f, p.d3 * 0.5f, pale, Concrete),
                      VX(q3, N, s * 0.5f, 0, pv, Pavers), VX(at(p.d3, std::min(y, 0.f) - 0.25f), N, s * 0.5f, 0.3f, pv, Pavers),
                      VX(at(p.d3, y - 0.05f), kUp, s * 0.25f, p.d3 * 0.25f, plant, Grass), VX(at(p.d4, y - 0.05f), kUp, s * 0.25f, p.d4 * 0.25f, plant, Grass),
                      VX(at(p.d4, y - 0.05f), N, s * 0.25f, 0, plant * 0.8f, Grass), VX(at(p.d4, y - 0.2f), N, s * 0.25f, 0.15f, plant * 0.8f, Grass)});
      gut.push_back({VX(P - N * 0.3f + kUp * kDecalY, kUp, s, 0, gc, Concrete), VX(P + kUp * kDecalY, kUp, s, 0.3f, gc, Concrete)});
    }
    strip(detail, rows, {1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1});
    if (rd.rank == 4 || rd.rank == 5) strip(decals, gut, {1});
    // asphalt pad: star-shaped about the centre, so scaled rings never fold; the seam takes the chain's seven columns
    auto pad = [&](Mesh& m, const std::vector<HS>& edge, const std::vector<float>& seamL, const std::vector<float>& seamK,
                   const std::vector<float>& ringF, const std::vector<float>& ringK, float lift) {
      std::vector<std::array<float, 3>> loop;  // a, l, edge tint
      for (const HS& q : edge) loop.push_back({q.a, q.l, ringK[0]});
      for (size_t k = 0; k < seamL.size(); k++) loop.push_back({aT, seamL[k], seamK[k]});
      const uint32_t L = uint32_t(loop.size());
      std::vector<uint32_t> base;
      for (size_t r = 0; r < ringF.size(); r++) {
        base.push_back(uint32_t(m.v.size()));
        for (auto& q : loop) { Vec3 p = hp(q[0] * ringF[r], q[1] * ringF[r], y + lift); V(m, p, kUp, p.x * 0.25f, p.z * 0.25f, asphaltTint(p.x, p.z, r ? ringK[r] : q[2]), Asphalt); }
      }
      uint32_t c0 = V(m, C + kUp * lift, kUp, C.x * 0.25f, C.z * 0.25f, asphaltTint(C.x, C.z, 1.f), Asphalt);
      for (size_t r = 0; r + 1 < ringF.size(); r++) for (uint32_t k = 0; k < L; k++) { uint32_t k2 = (k + 1) % L; Q(m, base[r] + k, base[r] + k2, base[r + 1] + k2, base[r + 1] + k); }
      for (uint32_t k = 0; k < L; k++) T(m, base.back() + k, base.back() + (k + 1) % L, c0);
    };
    const float hw = kHalf;
    pad(detail.at(C), E, {hw - 0.35f, 0.55f * hw, 0, -0.55f * hw, -(hw - 0.35f)}, {1.02f, 0.93f, 1.f, 0.93f, 1.02f}, {1.f, 0.98f, 0.7f, 0.4f}, {1.07f, 1.02f, 0.97f, 1.f}, 0);
    // far version: pad matching the chain's three far columns, a flat pale footway and the verge; 3 cm under the detail
    const std::vector<HS> F = headEdge(1.5f);
    pad(far.at(C), F, {0}, {1.f}, {1.f, 0.5f}, {1.f, 1.f}, 0);
    std::vector<std::vector<Vertex>> fr;
    for (const HS& q : F) {
      Prof p = prof(q); Vec3 P = hp(q.a, q.l, y), N = hd(q.na, q.nl);
      Vec3 a = P + kUp * (kKerbH - 0.03f), b = P + N * p.d3 + kUp * (kKerbH - 0.03f + 0.015f * p.d3), c = P + N * p.d3, d = P + N * p.d4; c.y = d.y = y - 0.06f;
      Color pv = lerpC(pavRes, pavRing, q.w);
      fr.push_back({VX(a, kUp, q.s, 0, pv, Pavers), VX(b, kUp, q.s, p.d3, pv, Pavers), VX(c, kUp, q.s, 0, plant, Grass), VX(d, kUp, q.s, p.d4, plant, Grass)});
    }
    strip(far, fr, {1, 0, 1});
    char buf[200];
    std::snprintf(buf, sizeof buf, "turning circle 151514601: pad r %.1f m, flares %.0f m, seam %.2f m before node, verge clear of land edge %.2f m min",
                  kR, kFillet, tc.trim, minClear);
    st.notes.push_back(buf);
  }

  // ---------- Ras Saihan bridge (251205915) ----------
  // Low 118 m causeway bridge cresting at 2.95 m, under the 3.2 m generic pier cutoff. Survey (udc12 causeway-deck, view0):
  // solid deck, three paired outer piers at 1/4, 1/2, 3/4 showing as knuckles on both edges, ledges, pale abutments, water
  // between piers. Narrow tapered cream concrete pilasters stand on the fascia line (outside the parapet and the lanes),
  // a shallow crosshead under the soffit joins each pair, a cornice and drip band break up the fascia. docs/RoadSpan.md.
  static constexpr float kSea = -1.5f;
  // Tapered column: footprint half sizes (lateral, along) at y0 and y1, faces only (no bottom).
  static void taper(Mesh& m, Vec3 c, Vec3 X, Vec3 Z, float y0, float y1, float bx, float bz, float tx, float tz, Color col, Material mt) {
    Vec3 lo[4], hi[4]; const float sx[4] = {-1, 1, 1, -1}, sz[4] = {-1, -1, 1, 1};
    for (int k = 0; k < 4; k++) { lo[k] = Vec3{c.x, y0, c.z} + X * (sx[k] * bx) + Z * (sz[k] * bz); hi[k] = Vec3{c.x, y1, c.z} + X * (sx[k] * tx) + Z * (sz[k] * tz); }
    for (int k = 0; k < 4; k++) {
      int k2 = (k + 1) & 3; Vec3 n = unit(cross(hi[k] - lo[k], lo[k2] - lo[k])); if (dot(n, lo[k] - Vec3{c.x, y0, c.z}) < 0) n = -n;
      float w = length(lo[k2] - lo[k]);
      Q(m, V(m, lo[k], n, 0, 0, col, mt), V(m, lo[k2], n, w, 0, col, mt), V(m, hi[k2], n, w, y1 - y0, col, mt), V(m, hi[k], n, 0, y1 - y0, col, mt));
    }
    uint32_t b = uint32_t(m.v.size()); for (int k = 0; k < 4; k++) V(m, hi[k], kUp, hi[k].x, hi[k].z, col, mt);
    Q(m, b, b + 1, b + 2, b + 3);
  }
  struct SpanRow { float s; Vec3 p, r, t; float off[2], top[2]; };  // off: fascia face offset; top: parapet top y (0 left, 1 right of way)
  std::vector<SpanRow> spanRows(const std::vector<TV>& tv, int64_t id, float& L) const {
    std::vector<SpanRow> out;
    for (size_t i = 0; i < tv.size(); i++) {
      const TV& v = tv[i]; const Road& r = roads[v.road];
      if (r.w->id != id) continue;
      // arc length along the way itself (the chain is trimmed at junctions, so chain distance is offset)
      float best = 1e30f, s = 0, acc = 0; const auto& P = r.w->pts;
      for (size_t k = 1; k < P.size(); k++) {
        Vec3 a = flat(P[k - 1]), d = flat(P[k]) - a; float l = std::hypot(d.x, d.z); if (l < 1e-6f) continue;
        float f = std::clamp(dot(flat(v.p) - a, d) / (l * l), 0.f, 1.f), e = dist2d(v.p, a + d * f);
        if (e < best) { best = e; s = acc + f * l; }
        acc += l;
      }
      L = r.L; SpanRow q; q.s = s; q.p = v.p;
      q.r = v.fwd ? v.r : -v.r; q.t = v.fwd ? v.t : -v.t;  // way direction
      for (int k = 0; k < 2; k++) {
        bool right = k == 1; float pave = (right ? r.paveR : r.paveL) ? r.pave : 0.f;
        q.off[k] = v.hw + kKerbW + pave + 0.32f;
        q.top[k] = v.p.y + kKerbH + 0.004f + 0.015f * pave + 0.92f;
      }
      out.push_back(q);
    }
    std::sort(out.begin(), out.end(), [](const SpanRow& a, const SpanRow& b) { return a.s < b.s; });
    return out;
  }
  // Position, tangent and deck height from the way itself (chains are trimmed at junctions); widths and parapet height
  // from the nearest emitted deck rows.
  static SpanRow spanAt(const std::vector<SpanRow>& R, const Way& w, float L, float s) {
    size_t j = 1; while (j + 1 < R.size() && R[j].s < s) j++;
    const SpanRow &A = R[j - 1], &B = R[j]; float f = std::clamp((s - A.s) / std::max(1e-4f, B.s - A.s), 0.f, 1.f);
    SpanRow q = A; q.s = s;
    for (int k = 0; k < 2; k++) { q.off[k] = A.off[k] + (B.off[k] - A.off[k]) * f; q.top[k] = (A.top[k] - A.p.y) + (B.top[k] - A.top[k] - B.p.y + A.p.y) * f; }
    float acc = 0;
    for (size_t i = 1; i < w.pts.size(); i++) {
      Vec3 a = flat(w.pts[i - 1]), d = flat(w.pts[i]) - a; float l = std::hypot(d.x, d.z);
      if (l < 1e-6f) continue;
      if (s <= acc + l || i + 1 == w.pts.size()) { float g = std::clamp((s - acc) / l, 0.f, 1.f); q.p = a + d * g; q.t = unit2(d); break; }
      acc += l;
    }
    q.p.y = wayHeight(w, s, L); q.r = perpR(q.t);
    for (int k = 0; k < 2; k++) q.top[k] += q.p.y;
    return q;
  }
  std::vector<SpanRow> saihan; float saihanL = 0; const Way* saihanWay = nullptr;  // deck rows gathered from every chain that carries the bridge
  void rasSaihan() {
    std::sort(saihan.begin(), saihan.end(), [](const SpanRow& a, const SpanRow& b) { return a.s < b.s; });
    std::vector<SpanRow> R; for (const SpanRow& q : saihan) if (R.empty() || q.s > R.back().s + 0.05f) R.push_back(q);
    const float L = saihanL;
    if (R.size() < 2 || L < 40.f || !saihanWay) return;
    const Way& W = *saihanWay;
    auto spanAt = [&](const std::vector<SpanRow>& rows, float s) { return Builder::spanAt(rows, W, L, s); };
    const Color cream{0.90f, 0.87f, 0.79f}, pale{0.93f, 0.91f, 0.85f}, shade{0.74f, 0.72f, 0.67f};
    auto pier = [&](Sink& sk, const SpanRow& q, int k, bool detailed) {
      float sd = k ? 1.f : -1.f; Vec3 c = q.p + q.r * (sd * (q.off[k] + 0.10f));
      Mesh& m = sk.at(q.p);
      // tapered pilaster from below the waterline to just over the parapet top: 0.56 x 1.1 m at the sea, 0.8 x 1.7 m at the top
      taper(m, c, q.r, q.t, kSea - 1.2f, q.top[k] + 0.05f, 0.28f, 0.55f, 0.40f, 0.85f, cream, Concrete);
      if (!detailed) return;
      // ledge: thin cap slab over the knuckle, and a string ledge at deck level
      box(m, Vec3{c.x, q.top[k] + 0.09f, c.z}, q.r, q.t, {0.46f, 0.04f, 0.92f}, pale, Stucco);
      box(m, Vec3{c.x, q.p.y - 0.12f, c.z} + q.r * (sd * 0.06f), q.r, q.t, {0.44f, 0.06f, 0.95f}, pale, Stucco);
    };
    for (float f : {0.25f, 0.5f, 0.75f}) {
      SpanRow q = spanAt(R, L * f);
      for (int k = 0; k < 2; k++) { pier(detail, q, k, true); pier(far, q, k, false); }
      // crosshead under the soffit joining the pair, kept clear of the water
      float soffit = q.p.y - 0.95f, depth = std::min(0.45f, soffit - kSea - 1.2f);
      if (depth > 0.15f) {
        float half = 0.5f * (q.off[0] + q.off[1]), mid = 0.5f * (q.off[1] - q.off[0]);
        box(detail.at(q.p), Vec3{q.p.x, soffit - depth * 0.5f + 0.02f, q.p.z} + q.r * mid, q.r, q.t, {half, depth * 0.5f + 0.02f, 0.6f}, shade, Concrete);
      }
    }
    // pale abutments: a wall from the seabed to the deck at each end, wider than the deck, its top a low pale ledge
    for (int e = 0; e < 2; e++) {
      SpanRow q = spanAt(R, e ? L - 1.2f : 1.2f);
      float half = 0.5f * (q.off[0] + q.off[1]) + 0.55f, mid = 0.5f * (q.off[1] - q.off[0]);
      float y0 = kSea - 1.2f, y1 = q.p.y - 0.06f;  // top stays under the asphalt
      Vec3 c = Vec3{q.p.x, 0.5f * (y0 + y1), q.p.z} + q.r * mid;
      box(detail.at(q.p), c, q.r, q.t, {half, 0.5f * (y1 - y0), 1.2f}, pale, Stucco);
      box(far.at(q.p), c, q.r, q.t, {half, 0.5f * (y1 - y0), 1.2f}, pale, Stucco);
    }
    // fascia banding: cornice under the parapet and a darker drip band at the soffit edge, both sides
    for (int k = 0; k < 2; k++) {
      float sd = k ? 1.f : -1.f; std::vector<std::vector<Vertex>> band;
      for (const SpanRow& q : R) {
        Vec3 n = q.r * sd, f0 = q.p + n * q.off[k];
        Vec3 a = f0 + kUp * -0.04f, b = f0 + n * 0.07f + kUp * -0.04f, c = f0 + n * 0.07f + kUp * -0.24f, d = f0 + kUp * -0.30f;
        Vec3 e0 = f0 + n * 0.02f + kUp * -0.78f, e1 = f0 + n * 0.02f + kUp * -0.93f;
        band.push_back({VX(a, kUp, q.s, 0, cream, Stucco), VX(b, kUp, q.s, 0.07f, cream, Stucco),
                        VX(b, n, q.s, 0, cream * 0.97f, Stucco), VX(c, n, q.s, 0.2f, cream * 0.97f, Stucco),
                        VX(c, unit(n - kUp), q.s, 0, cream * 0.9f, Stucco), VX(d, unit(n - kUp), q.s, 0.09f, cream * 0.9f, Stucco),
                        VX(e0, n, q.s, 0, shade, Concrete), VX(e1, n, q.s, 0.15f, shade, Concrete)});
      }
      strip(detail, band, {1, 0, 1, 0, 1, 0, 1});
    }
  }

  // Preserve chain numbering and the ordinary junctions at street level.
  // Each raised arm starts or finishes at an existing graph cut. Split off
  // only its surveyed portion, including on the multi-way southern chain.
  bool keepOutsideDrive(int ci) {
    if (ci==span.in.chain || ci==span.back.chain) return true;
    Chain& c=chains[ci];
    auto inside=[&](const CV& v) { return regis::graded(roads[v.r].w->id) && regis::height(v.p)>.01f; };
    bool a=inside(c.v.front()), b=inside(c.v.back());
    if (!a && !b) return true;
    if (a && b) return false;
    int64_t id=roads[(a ? c.v.front() : c.v.back()).r].w->id;
    for (auto& tie:regis::detail::ties) if (tie.id==id || (id==regis::link && tie.id==regis::west)) {
      for (size_t i=1;i<c.v.size();++i) {
        Vec3 p=flat(c.v[i-1].p),q=flat(c.v[i].p);
        float along=dot(tie.p-p,unit2(q-p));
        if (along<-.001f || along>dist2d(p,q)+.001f || dist2d(p+unit2(q-p)*along,tie.p)>.002f) continue;
        float s=c.a[i-1]+along;
        (a ? c.trimA : c.trimB)=a ? s : c.len-s;
        return true;
      }
    }
    return false;
  }

  void emitRegis() {
    using namespace regis::detail;
    const auto& surface=deck();
    // Weld the inlaid courses by position for shading, by finish for UV
    // and colour. No raised paint or underlying duplicate asphalt.
    using Key=std::array<float,3>;
    auto key=[](Vec3 p) { return Key{p.x,p.y,p.z}; };
    std::map<Key,Vec3> normals;
    for (const auto& q:surface.panels) {
      Vec3 n=cross(q.b-q.a,q.c-q.a)+cross(q.c-q.a,q.d-q.a);
      for (Vec3 p:{q.a,q.b,q.c,q.d}) normals[key(p)]+=n;
    }
    for (auto& [k,v]:normals) v=unit(v);
    for (Sink* sk:{&detail,&far}) {
      std::map<std::tuple<Mesh*,Key,Finish>,uint32_t> index;
      for (const auto& q:surface.panels) {
        Mesh& m=sk->at((q.a+q.c)*.5f);
        auto vertex=[&](Vec3 p) {
          auto [it,inserted]=index.try_emplace({&m,key(p),q.finish},uint32_t(m.v.size()));
          if (inserted) {
            Material mat=Concrete;
            Color tint{.735f,.685f,.616f};
            switch (q.finish) {
              case Landing: mat=Asphalt; tint=marsa_span::asphalt; break;
              case Service: mat=Asphalt; tint={.47f,.458f,.438f}; break;
              case Course: mat=Stone; tint={.84f,.778f,.68f}; break;
              case Slate: mat=Pavers; tint={.355f,.374f,.37f}; break;
              case Limestone: mat=Stone; tint={.765f,.67f,.565f}; break;
              case Cream: break;
            }
            float uv=mat==Asphalt ? .25f : mat==Pavers ? .55f : .38f;
            tint=tint*(.972f+.046f*vnoise(p.x*.32f,p.z*.32f));
            V(m,p,normals.at(key(p)),p.x*uv,p.z*uv,tint,mat);
          }
          return it->second;
        };
        uint32_t a=vertex(q.a),b=vertex(q.b),c=vertex(q.c),d=vertex(q.d);
        Q(m,a,b,c,d);
      }
    }

    // Return the full mass of each embankment to below the ground layer.
    // The open forecourt has a flush outer edge for the separate stone fan.
    const Color stone{.865f,.795f,.68f}, wall{.73f,.653f,.55f};
    for (size_t i=1;i<surface.fascia.size();i+=2) {
      Vec3 a=surface.fascia[i-1],b=surface.fascia[i],n=rightOf(b-a);
      for (Sink* sk:{&detail,&far}) {
        Mesh& m=sk->at(a); uint32_t base=uint32_t(m.v.size());
        for (Vec3 p:{a,b}) {
          float u=dist2d(p,a)*.35f;
          V(m,p,n,u,p.y*.35f,wall,Concrete);
          V(m,{p.x,-.25f,p.z},n,u,-.0875f,wall*.77f,Concrete);
        }
        Q(m,base,base+1,base+3,base+2);
      }
    }
    for (size_t i=0;i<surface.tops.size();++i) {
      const auto& toe=surface.toes[i]; const auto& top=surface.tops[i];
      std::vector<std::vector<Vertex>> kerb,back,front;
      float s=0;
      for (size_t j=0;j<toe.size();++j) {
        if (j) s+=dist2d(toe[j-1],toe[j]);
        Vec3 a=toe[j],b=top[j],n=unit2(b-a),k=a+kUp*regis::lift;
        Vec3 base{b.x,-.25f,b.z};
        auto edge=[&](Vec3 p,Vec3 normal,float v,Color colour) {
          return VX(p,normal,s*.63f,v*.63f,colour,Stone);
        };
        std::vector<Vertex> row{edge(a,-n,0,stone*.84f),edge(k,-n,regis::lift,stone)};
        // At the short transverse courses the kerb has a dark scupper.
        // Split the front face itself, so no overlay can flicker or float.
        float ds=j ? dist2d(toe[j-1],a) : 0;
        if (ds>.075f && ds<.34f && a.y>2 && a.y<12.4f && a.z>40) {
          strip(detail,front,{1});
          auto slot=[](const std::vector<Vertex>& pair) {
            Vertex sill=pair[0], head=sill;
            head.p.y+=.074f;
            Vertex lintel=head;
            sill.c=head.c={.105f,.095f,.083f};
            sill.mat=head.mat=Metal;
            return std::vector<Vertex>{sill,head,lintel,pair[1]};
          };
          strip(detail,{slot(front.back()),slot(row)},{1,0,1});
          front.clear();
        }
        front.push_back(std::move(row));
        kerb.push_back({edge(k,kUp,0,stone),edge(b,kUp,regis::kerb,stone),
                        VX(b,n,s*.35f,b.y*.35f,wall,Concrete),VX(base,n,s*.35f,-.0875f,wall*.77f,Concrete)});
        back.push_back({VX(a,n,s*.35f,a.y*.35f,wall,Concrete),
                        VX({a.x,-.25f,a.z},n,s*.35f,-.0875f,wall*.77f,Concrete)});
      }
      strip(detail,front,{1});
      strip(detail,kerb,{1,0,1});
      strip(far,back,{1});
      if (dist2d(toe.front(),toe.back())>.001f) for (bool start:{true,false}) {
        size_t j=start ? 0 : toe.size()-1;
        Vec3 a=toe[j], b=top[j], n=perpR(unit2(b-a))*(start ? 1.f : -1.f);
        if (std::abs(marsa_span::station(a)-marsa_span::end)<.001f) {
          // Turn the wide bridge walks back into the flared apron.
          // The first row meets the original pavers exactly at station 188.6.
          Vec3 out=unit2(b-a);
          std::vector<std::vector<Vertex>> walk;
          for (int step=0;step<=7;++step) {
            Vec3 p=top[start ? step : top.size()-1-step];
            float w=(marsa_span::lip-marsa_span::edge-regis::kerb)*(1-smooth(step/7.f));
            Vec3 q=p+out*w;
            float u=dist2d(b,p)*.5f;
            walk.push_back({VX(p,kUp,u,0,marsa_span::walk,Pavers),VX(q,kUp,u,w*.5f,marsa_span::walk,Pavers),
                            VX(q,out,u,q.y,wall,Concrete),VX({q.x,-.25f,q.z},out,u,-.25f,wall*.77f,Concrete)});
          }
          strip(detail,walk,{1,0,1});
        } else {
          // Close the cheeks at each level handoff and the two exposed
          // wall ends beside the flush outer arc of the court.
          auto cap=[&](Vec3 p) {
            return std::vector<Vertex>{VX(p,n,dist2d(p,a),p.y,stone,Stone),
                       VX({p.x,-.25f,p.z},n,dist2d(p,a),-.25f,wall,Stone)};
          };
          strip(detail,{cap(a+kUp*regis::lift),cap(b)},{1});
        }
      }
      // Retaining faces are below driving level. No contact face across
      // an apron, and no second line of fixtures on the future rail.
      for (size_t j=1;j<top.size();++j)
        if (std::min(top[j-1].y,top[j].y)>.45f) faces.add(top[j-1],top[j],-.25f,-.25f);
    }
  }

  // ---------- chain emission ----------
  // On the first straight of the trunk road the shoulders must span
  // the open eastbound trench. Retaining walls resume on the far bank.
  bool deckAt(const TV& v) const {
    const Road& rd = roads[v.road];
    return rd.bridge || (rd.w->id == lusail::trunkOut && dist2d(v.p,rd.w->pts.front()) <= lusail::trunkSpan);
  }
  // The last part of the east portal still carries the skew surface
  // road over its right side. Use the same end row for walls and roof.
  bool coveredBox(const TV& v) const {
    auto id = roads[v.road].w->id;
    bool landing = (id == lusail::bore || id == lusail::mouth) && v.p.x > -2417.f;
    return v.p.y < (landing ? -4.5f : -4.6f);
  }
  void emitChain(int ci) {
    const Chain& c = chains[ci];
    std::vector<TV> tv = trimmed(c);
    span.trim(ci,tv);
    if (gate.arm(ci)) return; // trim still records the hotel's two ends
    if (tv.size() < 2) return;
    laneFlare.shape(ci,tv);
    hayrTaper.shape(ci,tv);
    laneJoins.shape(ci,tv);
    boulevardMerge.shape(*this,ci,tv);
    if (regisDrive) for (auto& tie:regis::detail::ties) {
      for (TV* v:{&tv.front(),&tv.back()}) if (dist2d(v->p,tie.p)<.002f) {
        // Centreline interpolation across a cut leaves a lip at the toe.
        v->p=tie.p;
        v->t=dot(v->t,tie.axis)>0 ? tie.axis : -tie.axis;
        v->r=perpR(v->t);
        v->hw=tie.half;
        v->g=0;
      }
    }
    const auto id=roads[tv.front().road].w->id;
    const bool court=quartier.active && (ci==quartier.drive[0] || ci==quartier.drive[1]);
    const int drive=ci==quartier.drive[1];
    const bool link=quartier.active && quartier.links.contains(ci);
    // Differencing two points only 15 cm apart rotates the short join
    // slightly. Reuse the junction's own cross-section at each cut.
    if (link || court) for (auto* row:{&tv.front(),&tv.back()}) {
      if (court && row==&tv.back()) continue;
      auto f=frameAt(c,roads,row->a);
      row->t=f.t; row->r=f.r;
    }
    const bool avenue=street110On && (street110::approach(id) || id==marsa::kRing || id==street110::crossStreet);
    bool loop = c.closed && c.trimA == 0 && c.trimB == 0;
    // road surface, 7 columns across: dusty edges, darker wheel paths
    static const float colX[7] = {-1.f, -0.88f, -0.55f, 0.f, 0.55f, 0.88f, 1.f};
    static const float colK[7] = {1.07f, 1.02f, 0.93f, 1.0f, 0.93f, 1.02f, 1.07f};
    std::vector<std::vector<Vertex>> rows, farRows, skirt[2];
    float lastFar = -1e9f, lastSkirt = -1e9f;
    for (size_t i = 0; i < tv.size(); i++) {
      const TV& v = tv[i]; Vec3 n = unit(cross(v.r, Vec3{v.t.x, v.g, v.t.z}));
      const Road& road = roads[v.road];
      const bool street = road.w->id == abraj::street100, arrival = road.w->id == abraj::safliya;
      const float sign = v.fwd ? 1.f : -1.f;
      std::vector<Vertex> row;
      for (int j = 0; j < 7; j++) {
        float off = colX[j] * v.hw; if (j == 1) off = -v.hw + 0.35f; if (j == 5) off = v.hw - 0.35f;
        float tint = colK[j];
        if (throat && road.w->id == kGewanEntry)
          tint = .79f + (tint-.79f)*splitter::smooth(splitter::station(v.p)/14.f);
        if (street || arrival) {
          // Distinct darker resurfacing outside the stud line, Q_12784 and
          // Q_12832. Keep the transition tight rather than tinting a whole lane.
          int k = v.fwd ? j : 6-j;
          float seam = street ? abraj::lane * .5f : 0.f;
          float edge = v.hw;
          float x[] = {-v.hw, -v.hw+.35f, (seam-v.hw)*.5f, seam-.04f, seam+.04f, edge-.35f, edge};
          constexpr float shade[] = {.96f,.92f,.88f,.91f,.71f,.74f,.82f};
          off = sign * x[k]; tint = shade[k];
        }
        Vec3 p = v.p + v.r * off;
        Color surface=asphaltTint(p.x, p.z, tint, road.fans);
        // Warm paved threshold, retaining one drivable section under paint.
        if (court && v.a<11) surface=Color{.56f,.405f,.33f}*(j==0 || j==6 ? .8f : .98f+vnoise(p.x,p.z)*.04f);
        row.push_back(VX(p, n, p.x * 0.25f, p.z * 0.25f, surface, Asphalt));
      }
      rows.push_back(row);
      // A 14 m chord cuts inside these bends. Retain the intervening rows
      // at distance without shifting later samples on the Abraj exit.
      bool elbow = (ci==abrajSlip.exitChain && i && v.a-tv.front().a<=14.f) || slipReturns.bend(ci);
      bool regular = i == 0 || i + 1 == tv.size() || v.a - lastFar > 14.f || std::fabs(v.g) > 0.01f ||
                     avenue || (court && std::abs(v.a-10.06f)<.05f) || (regisDrive && regis::graded(road.w->id));
      if (regular || elbow || laneFlare.keep(ci,v.a,6.5f) || hayrTaper.keep(ci,v.a) || laneJoins.keep(ci,v.a) || boulevardMerge.farRow(road.w->id) ||
          boulevardMerge.shoulder.contains(ci,v.a)) {
        farRows.push_back({row[0], row[3], row[6]});
        if (!court || v.a>=11) for (auto& q : farRows.back()) q.c = asphaltTint(q.p.x, q.p.z, 1.0f, road.fans);
        if (regular && !elbow) lastFar = v.a;
        // far bridge deck: footway, outer face with the parapet and soffit, so a distant deck is not a floating sheet.
        // Set 0.1 m inside the detail fascia and 3 cm under the detail footway where both LODs draw.
        if (deckAt(v) && (i == 0 || i + 1 == tv.size() || !deckAt(tv[i+1]) || v.a - lastSkirt > 7.f)) {
          lastSkirt = v.a;
          const Color cr{0.93f, 0.90f, 0.82f}, cc{0.70f, 0.69f, 0.66f};
          for (int k = 0; k < 2; k++) {
            bool right = (k == 1) == v.fwd; float sd = k ? 1.f : -1.f; Vec3 nn = v.r * sd;
            if (boulevardMerge.owns(ci, v.a, sd)) continue;
            float pave = (right ? road.paveR : road.paveL) ? road.pave : 0.f, w = v.hw;
            float off = w + kKerbW + pave + 0.22f;
            Vec3 a = v.p + nn * w + kUp * 0.004f, b = v.p + nn * off + kUp * (kKerbH - 0.03f), c = v.p + nn * off + kUp * (kKerbH + 0.92f), d = v.p + nn * off + kUp * -0.95f;
            Vec3 e = v.p + kUp * -0.95f;
            skirt[k].push_back({VX(a, kUp, v.a, 0, cr, Stucco), VX(b, kUp, v.a, 1, cr, Stucco), VX(c, nn, v.a, 0, cr, Stucco), VX(d, nn, v.a, 1.9f, cr, Stucco),
                                VX(d, -kUp, v.a, 0, cc, Concrete), VX(e, -kUp, v.a, off, cc, Concrete)});
          }
        } else if (!deckAt(v)) for (auto& sk : skirt) { strip(far, sk, {1, 0, 1, 0, 1}); sk.clear(); }
      }
    }
    for (auto& sk : skirt) strip(far, sk, {1, 0, 1, 0, 1});
    if (court) quartier.threshold(drive,rows);
    strip(avenue ? avenueNear : detail, rows, {1, 1, 1, 1, 1, 1}, false);
    strip(avenue ? avenueFar : far, farRows, {1, 1}, false);

    // edges: kerb + pavement, bridge parapet, tunnel wall
    for (int side = -1; side <= 1; side += 2) {
      if (abrajSlip.ownsEdge(ci,side) || slipReturns.ownsEdge(ci,side)) continue;
      if (link && side<0) continue;
      if (avenue) {
        bool inner=(side>0)!=tv.front().fwd;
        bool bed=street110::approach(id) && (inner || insidePlaza(c));
        if (id==marsa::kRing) bed=inner || (c.len<9 && ci!=gate.arc);
        if (bed || id==street110::crossStreet) {
          marsa::Poly edge;
          for (const auto& q:tv) edge.push_back(q.p+q.r*(side*q.hw));
          avenueBeds.add(std::move(edge));
          continue;
        }
      }
      std::vector<EdgeRow> er; float along = 0;
      for (size_t i = 0; i < tv.size(); i++) {
        const TV& v = tv[i]; const Road& r = roads[v.road];
        if (i) along += dist2d(tv[i].p, tv[i - 1].p);
        bool wayRight = (side > 0) == v.fwd;
        Vec3 n = v.r * float(side); Vec3 e = v.p + n * v.hw;
        float pave = (wayRight ? r.paveR : r.paveL) ? r.pave : 0.f;
        int kind = r.tunnel && v.p.y < -0.2f ? 2 : (deckAt(v) ? 1 : 0);
        bool kerb = true; int gseg = -1; float gy = 0, gap = 0;
        // Street 201 crest: cream wall on the west verge between the crossings; park side stays open (q294, q310)
        if (kind == 0 && isQanatCrest(*r.w) && v.p.y > 0.12f && n.x < 0) kind = 1;  // footway kept (Q_0882)
        if (r.round) { Vec3 cen = roundCentre(v.road); if (ci == gate.arc || dot(n, flat(cen - v.p)) > 0) kind = 3; }
        if (kind == 0) { gap = goreGap(ci, v, e, n, r, gseg, gy); if (gap > 0) { kerb = false; pave = 0; } }
        if (kind == 0 && kerb) {
          Vec3 probe = e + n * 0.12f + kUp * 0.0f;
          if (cover.covered(probe, 0.0f)) kerb = false;
          else if (pave > 0) {
            float ok = 0;
            for (float w = 0.5f; w <= pave + 1e-3f; w += 0.5f) { if (cover.covered(e + n * (kKerbW + w + 0.3f), 0.0f)) break; ok = w; }
            pave = ok >= 0.9f ? ok : 0.f;
          }
        }
        if (kind == 0 && (isGewanRamp(*r.w) || lusail::graded(r.w->id)) && v.p.y > .05f) kind = 4;
        if (throat && r.w->id == kGewanEntry) {
          kerb = true;
          pave = splitter::walk(v.p.x);
        }
        if (throat && wayRight && r.w->id == abraj::safliya && v.p.x > flareStart && v.p.x < flareEnd) {
          kind = 3; kerb = false;  // handled as one continuous fork below
        }
        if (kind == 0 && kerb && !wayRight && (r.w->id == abraj::street100 || r.w->id == abraj::slip))
          pave = v.p.x < -1600 ? .23f : .95f;
        if (kind == 0 && kerb && wayRight && (r.w->id == abraj::street100 || r.w->id == abraj::safliya)
            && ((v.p.x > -1981 && v.p.x < -1886) || (v.p.x > -1720 && v.p.x < -1565))) pave = .16f;
        float hTop = kind == 2 ? (coveredBox(v) ? lusail::soffit(r.w->id,v.p.y) : 0.9f) : (kind == 1 ? v.hw : 0.f);
        if (kind == 2) trenchPts.push_back(e);
        er.push_back({e, n, pave, kerb, kind, along, hTop, r.rank <= 3});
        er.back().gore = gap; er.back().goreY = gy; er.back().goreSeg = gseg; er.back().s = v.a; er.back().road = v.road;
      }
      // smooth pavement width (no saw teeth from the clip probe)
      for (size_t i = 1; i + 1 < er.size(); i++) er[i].pave = std::min(er[i].pave, std::max(er[i - 1].pave, er[i + 1].pave));
      laneFlare.edges(ci,side,er);
      hayrTaper.edges(ci,side,er);
      boulevardMerge.edges(ci,side,er);
      teatroApron.edges(ci,side,er);
      sevillaIsland.edges(er);
      // Keep turf beside the fourth trunk as the footway begins. Its inner
      // paving and the kerb still follow the unmodified crest.
      for (auto& row : er) if (parkSide(row) && grade.s(row.e)>0 && grade.s(row.e)<8.1f)
        row.pave = std::min(row.pave,1.5f);
      // accurately defined throats (q290, q294): kerb islands under 2.5 m between openings go; where a kerb run meets an
      // opening (another carriageway or a merge gore) the end is found to 2 % of the sample spacing, dropped to 3 cm there
      // and back to full height 1.2 m before
      for (size_t i = 0; i < er.size();) {
        if (!er[i].kerb || er[i].kind != 0) { i++; continue; }
        size_t j = i; while (j + 1 < er.size() && er[j + 1].kerb && er[j + 1].kind == 0) j++;
        if (i > 0 && j + 1 < er.size() && er[j].along - er[i].along < 2.5f) for (size_t k = i; k <= j; k++) er[k].kerb = false;
        i = j + 1;
      }
      auto mixRow = [&](const EdgeRow& A, const EdgeRow& B, float t) {
        EdgeRow q = A; q.e = lerp(A.e, B.e, t); q.n = unit2(lerp(A.n, B.n, t)); q.along = A.along + (B.along - A.along) * t;
        q.s = A.s + (B.s - A.s) * t; q.hTop = A.hTop + (B.hTop - A.hTop) * t; return q; };
      auto openAt = [&](const EdgeRow& q) {
        Frame f = frameAt(c, roads, q.s); TV tq{f.p, f.t, f.r, f.hw, q.s, f.road, f.fwd, f.g}; int sg; float yy;
        return cover.covered(q.e + q.n * 0.12f, 0.0f) || goreGap(ci, tq, q.e, q.n, roads[q.road], sg, yy) > 0; };
      std::vector<EdgeRow> er2;
      for (size_t i = 0; i < er.size(); i++) {
        if (i > 0) {
          const EdgeRow &A = er[i - 1], &B = er[i];
          bool aK = A.kerb && A.kind == 0, bK = B.kerb && B.kind == 0, fromA = aK;
          float seg = B.along - A.along;
          if (aK != bK && A.kind == B.kind && seg > 0.3f) {
            float lo = 0, hi = 1;  // distance fraction from the kerbed row: lo still kerbed, hi open
            for (int it = 0; it < 6; it++) { float mid = 0.5f * (lo + hi); if (openAt(mixRow(A, B, fromA ? mid : 1 - mid))) hi = mid; else lo = mid; }
            float back = std::min(1.2f, seg * lo * 0.9f) / seg, tEnd = fromA ? lo : 1 - lo;
            EdgeRow edge = mixRow(A, B, tEnd), full = mixRow(A, B, fromA ? tEnd - back : tEnd + back);
            edge.kerb = full.kerb = true; edge.kScale = 0.25f; edge.pave = full.pave = fromA ? A.pave : B.pave;
            edge.gore = full.gore = 0;
            if (fromA) { if (back > 0.02f) er2.push_back(full); er2.push_back(edge); }
            else { er2.push_back(edge); if (back > 0.02f) er2.push_back(full); }
          }
        }
        // Street 201 crest: densify where the parapet begins or ends so the wall taper is smooth (0.4 m rows)
        if (i > 0 && er[i - 1].kerb && er[i].kerb && (er[i - 1].kind == 1) != (er[i].kind == 1) && isQanatCrest(*roads[er[i].road].w)) {
          const EdgeRow &A = er[i - 1], &B = er[i], &W = A.kind == 1 ? A : B; int n = int((B.along - A.along) / 0.4f);
          for (int q = 1; q < n; q++) { EdgeRow m = mixRow(A, B, float(q) / float(n)); m.kind = 1; m.hTop = W.hTop; m.pave = W.pave; m.kScale = 1; er2.push_back(m); }
        }
        // Lower only the kerb at the two mapped pedestrian crossings. Insert
        // the flare ends in the existing edge segments, never in the asphalt.
        if (i && openingSide(er[i])>=0 && openingSide(er[i-1])==openingSide(er[i])) {
          // Cut the coping at both edges of the mapped walk, not at the
          // road centreline. Each leg has its own bearing through the drive.
          const auto &a=er[i-1], &b=er[i];
          const auto& side=opening.sides[openingSide(b)];
          Vec3 x=a.e+a.n*kKerbW, y=b.e+b.n*kKerbW;
          std::vector<float> ts;
          auto split=[&](float f,float h,float cut) {
            if ((f-cut)*(h-cut)<0) ts.push_back((cut-f)/(h-f));
          };
          for (float t:{-3.f,-1.f,1.f,3.f}) split(side.offset(x),side.offset(y),t);
          for (float t:{0.f,2.f}) split(opening.garden(x),opening.garden(y),t);
          std::sort(ts.begin(),ts.end());
          for (float t:ts) {
            auto row=mixRow(a,b,t);
            row.n=lerp(a.n,b.n,t);
            er2.push_back(row);
          }
        } else if (i && driveEdge(er[i]) && driveEdge(er[i-1])) {
          const auto &a=er[i-1], &b=er[i];
          auto offset = [&](const EdgeRow& r) { return grade.u(r.e)-grade.walk(grade.s(r.e)); };
          float x=offset(a), y=offset(b);
          std::vector<float> ts;
          for (float c : {-2.45f,-1.18f,1.18f,2.45f})
            if ((x-c)*(y-c)<0) ts.push_back((c-x)/(y-x));
          std::sort(ts.begin(),ts.end());
          for (float t : ts) er2.push_back(mixRow(a,b,t));
        } else if (i > 0 && park.hasCross && vergeLawn(er[i - 1]) && vergeLawn(er[i])) {
          const EdgeRow &A = er[i - 1], &B = er[i]; bool sa = false, sb = false;
          float fa = verge201::crossOffset(park, A.e.x, A.e.z, &sa), fb = verge201::crossOffset(park, B.e.x, B.e.z, &sb);
          std::vector<float> ts;
          if (sa || sb) for (float c : {-verge201::kCrossHalf, verge201::kCrossHalf}) if ((fa - c) * (fb - c) < 0) ts.push_back((c - fa) / (fb - fa));
          if (parkSide(A) && (sa || sb)) for (float c : {-2.15f,2.15f})
            if ((fa-c)*(fb-c)<0) ts.push_back((c-fa)/(fb-fa));
          std::sort(ts.begin(), ts.end());
          for (float t : ts) { EdgeRow m = mixRow(A, B, t); if (er2.empty() || m.along > er2.back().along + 0.02f) er2.push_back(m); }
        }
        er2.push_back(er[i]);
      }
      for (auto& row : er2) {
        if (int k=openingSide(row); k>=0)
          row.kScale=opening.scale(k,row.e+row.n*kKerbW);
        else if (driveEdge(row))
          row.kScale=verge201::Grade::smooth((std::abs(grade.u(row.e)-grade.walk(grade.s(row.e)))-1.18f)/1.27f);
        else if (parkSide(row) && std::abs(grade.s(row.e)-grade.s(grade.beacon))<2.3f) {
          float offset=std::abs(verge201::crossOffset(park,row.e.x,row.e.z));
          row.kScale=std::clamp((offset-verge201::kCrossHalf)/1.4f,0.f,1.f);
          // The kerb turns at the beacon. Follow the crossing bearing over
          // its width so the verge cannot pinch the south edge of the sand.
          if (offset<verge201::kCrossHalf+.001f) row.n=unit2(park.crossB-park.crossA);
        }
      }
      teatroApron.tangents(ci,side,er2);
      if (court) quartier.entrance(detail,2*drive+(side<0),er2);
      // black and white kerbs only on tertiary approaches to marked crossings; Qanat residential kerbs stay pale (q294)
      std::vector<EdgeRow> run; bool runBW = false;
      auto flush = [&]() { if (run.size() >= 2) edgeStrip(run, runBW); run.clear(); };
      for (size_t i = 0; i < er2.size(); i++) {
        bool bw = roads[er2[i].road].rank == 4 && er2[i].kind == 0 && nearCrossing(ci, er2[i].s, 16.f);
        if (!run.empty() && bw != runBW) { EdgeRow last = run.back(); flush(); run.push_back(last); }
        runBW = bw; run.push_back(er2[i]);
      }
      flush();
      // drainage grates at the kerb, service covers in the pavement
      for (size_t i = 1; i < er.size(); i++) {
        const TV& v = tv[i]; const Road& r = roads[v.road];
        if (er[i].kind != 0 || !er[i].kerb || r.rank > 6) continue;
        if (street110On && street110::approach(r.w->id)) continue;
        float a0 = er[i - 1].along, a1 = er[i].along;
        float spacing = r.rank <= 3 ? 30.f : 38.f;
        for (float g = std::ceil((a0 + side * 7) / spacing) * spacing - side * 7; g < a1; g += spacing) {
          if (teatroApron.open(ci, side, tv[i - 1].a + (g - a0), 1.f) || teatroApron.open(ci, side, tv[i - 1].a + (g + 6 - a0), 1.f)) continue;  // garage apron
          Frame f = frameAt(c, roads, tv[i - 1].a + (g - a0));
          f.r = f.r * float(side); f.t = f.t * float(side); f.g *= float(side);  // the grade is along f.t
          bool flare=laneFlare.keep(ci,tv.front().a+g) || hayrTaper.keep(ci,tv.front().a+g) ||
                     laneJoins.tapered(ci,tv.front().a+g);
          if (flare) f=laneFlare.kerbFrame(er,g,side);
          const auto& shoulder=boulevardMerge.shoulder;
          if (shoulder.contains(ci,tv.front().a+g)) {
            // A 42 cm grate cannot fit between the white line and this
            // kerb. Seat its outer edge 16 cm inboard of the stripe axis.
            f=laneFlare.kerbFrame(er,g,side);
            f.hw=-shoulder.inset(side,shoulder.amount(tv.front().a+g))-.10f;
          }
          decalPoly(f, {{f.hw - 0.48f, -0.45f}, {f.hw - 0.06f, -0.45f}, {f.hw - 0.06f, 0.45f}, {f.hw - 0.48f, 0.45f}}, {0.10f, 0.10f, 0.105f}, Metal, decals, kDecalY, roadiron::Grate);
          // service cover sits 6 m on: take the footway there, not at this row, so it never hangs past a narrowing or a junction
          float gc = g + 6, pc = gc + 0.4f <= er.back().along ? 1e9f : 0.f;
          for (size_t q = 1; q < er.size() && pc > 0; q++) if (er[q].along >= gc - 0.4f && er[q - 1].along <= gc + 0.4f)
            pc = (er[q].kerb && er[q - 1].kerb && er[q].kind == 0 && er[q - 1].kind == 0 && !vergeLawn(er[q]) && !vergeLawn(er[q - 1]))
                     ? std::min({pc, er[q].pave, er[q - 1].pave}) : 0.f;
          if (pc > 1.3f && pc < 1e8f && hashf(int(g), ci, side) < 0.5f) {
            float d=6;
            if (flare || laneFlare.keep(ci,tv.front().a+gc) || hayrTaper.keep(ci,tv.front().a+gc) ||
                laneJoins.tapered(ci,tv.front().a+gc) ||
                shoulder.contains(ci,tv.front().a+gc)) {
              f=laneFlare.kerbFrame(er,gc,side,pc); d=0;
            }
            float x = f.hw + kKerbW + pc * 0.55f, h = kKerbH + 0.004f + 0.015f * pc * 0.55f + 0.004f;
            decalPoly(f, {{x - 0.3f, -0.3f + d}, {x + 0.3f, -0.3f + d}, {x + 0.3f, 0.3f + d}, {x - 0.3f, 0.3f + d}}, {0.52f, 0.52f, 0.5f}, Metal, decals, h, roadiron::Hatch);
          }
        }
      }
    }
    // merge gores (Q_12784): continuous asphalt across the gap just under the deck, white border, long angled chevrons
    for (int side = -1; side <= 1; side += 2) {
      if (slipReturns.ownsEdge(ci,side)) continue;
      std::vector<EdgeRow> er;
      for (size_t i = 0; i < tv.size(); i++) {
        const TV& v = tv[i]; const Road& r = roads[v.road]; Vec3 n = v.r * float(side), e = v.p + n * v.hw;
        int sg = -1; float gy = 0, g = (r.tunnel && v.p.y < -0.2f) || r.bridge ? 0.f : goreGap(ci, v, e, n, r, sg, gy);
        er.push_back({e, n, 0, false, 0, v.a, 0}); er.back().gore = g; er.back().goreY = gy; er.back().goreSeg = sg; er.back().s = v.a;
      }
      const Color Wm{0.93f, 0.93f, 0.90f};
      for (size_t i = 0; i < er.size();) {
        if (er[i].gore <= 0) { i++; continue; }
        size_t j = i; while (j + 1 < er.size() && er[j + 1].gore > 0) j++;
        size_t i0 = i > 0 ? i - 1 : i, j0 = j + 1 < er.size() ? j + 1 : j;
        std::vector<std::vector<Vertex>> fill;
        for (size_t k = i0; k <= j0; k++) {
          const EdgeRow& r = er[k]; bool in = r.gore > 0;
          float g = in ? r.gore + 0.3f : 0.6f * er[k < i ? i : j].gore, yb = in ? r.goreY : r.e.y;
          Vec3 a = r.e - r.n * 0.05f, b = r.e + r.n * std::max(g, 0.06f); a.y = r.e.y - 0.004f; b.y = yb - 0.004f;
          fill.push_back({VX(a, kUp, a.x * 0.25f, a.z * 0.25f, asphaltTint(a.x, a.z, 1.04f), Asphalt), VX(b, kUp, b.x * 0.25f, b.z * 0.25f, asphaltTint(b.x, b.z, 1.06f), Asphalt)});
        }
        strip(detail, fill, {1});
        const Road& rd = roads[tv[i].road];
        bool surveyed = rd.w->id == abraj::slip || rd.w->id == abraj::safliya;
        if (!surveyed && rd.rank >= 4 && er[j].s - er[i].s > 1) lineAlong(c, er[i].s, er[j].s, side * (tv[i].hw - 0.12f), 0.15f, Wm, marks);
        int other = er[i].goreSeg >= 0 ? cover.segs[er[i].goreSeg].chain : -1;
        if (!surveyed && other > ci) for (float s = std::ceil(er[i].s / 6.f) * 6.f; s <= er[j].s; s += 6.f) {
          size_t k = i; while (k + 1 <= j && er[k + 1].s <= s) k++;
          float g = er[k].gore; if (g < 1.4f || std::fabs(er[k].goreY - er[k].e.y) > 0.06f) continue;
          Frame f = frameAt(c, roads, s); float x0 = side * (f.hw + 0.3f), x1 = side * (f.hw + g - 0.3f), tr = tv[k].fwd ? 1.f : -1.f;
          bar(f, x0, 0, x1, -tr * std::fabs(x1 - x0) * 1.3f, 0.4f, Wm, marks);
          st.chevrons++;
        }
        st.goreM += er[j].s - er[i].s;
        if (other >= 0) goreLog[{std::min(rd.w->id, roads[cover.segs[er[i].goreSeg].road].w->id), std::max(rd.w->id, roads[cover.segs[er[i].goreSeg].road].w->id)}] += er[j].s - er[i].s;
        i = j + 1;
      }
    }
    boulevardMerge.emit(*this, ci);
    teatroApron.emit(*this, ci);
    // bridges: piers under high decks
    // Gewan deck: one cream abutment where each ramp wall meets the deck, generic piers only off the pylon span (deck s
    // 70..185, pylons belong to Landmarks). gs: arc length along the deck way.
    float gRun = 0, gPrev = 0;
    for (size_t i = 0; i < tv.size(); i++) {
      const TV& v = tv[i]; const Road& rd = roads[v.road];
      bool gewan = rd.w->id == kGewanDeck, runA = i == 0 || tv[i - 1].road != v.road, runB = i + 1 == tv.size() || tv[i + 1].road != v.road;
      if (gewan) gRun = runA ? 0.f : gRun + dist2d(v.p, tv[i - 1].p);
      float gs = v.fwd ? gRun : rd.L - gRun, gp = gPrev; gPrev = gs;
      if (!rd.bridge || v.p.y < 3.2f) continue;
      if (gewan && (runA || runB)) {
        float hA = v.p.y - 0.95f + 2.0f;
        box(detail.at(v.p), Vec3{v.p.x, v.p.y - 0.95f - hA * 0.5f, v.p.z}, v.r, v.t, {v.hw + rd.pave + 0.32f, hA * 0.5f, 1.2f}, {0.93f, 0.90f, 0.82f}, Stucco);
        continue;
      }
      if (gewan) { if (runA || gs > 70.f || int(gs / 28.f) == int(gp / 28.f)) continue; }  // one pier each at s 28, 56
      else if (std::fmod(v.a, 28.f) > 3.6f) continue;
      float h = v.p.y - 0.95f + 2.0f; Vec3 c0 = Vec3{v.p.x, v.p.y - 0.95f - h * 0.5f, v.p.z};
      // never stand a pier on a road below: probe the footprint at ground level
      float pw = std::max(1.0f, v.hw * 0.55f) + 0.8f; bool blocked = false;
      for (float l = -pw; l <= pw + 1e-3f && !blocked; l += pw / 2) for (float f = -1.4f; f <= 1.4f && !blocked; f += 1.4f) {
        Vec3 q = v.p + v.r * l + v.t * f; q.y = 0; blocked = cover.covered(q, -0.6f);
        // The clipped flyover also passes over a raised dual carriageway
        // and the First Street box. Keep the foundations out of both.
        if (!blocked && rd.w->id == lusail::flyDeck) {
          for (float y : {lusail::trunkHeight,-3.f,-6.f})
            if (cover.covered({q.x,y,q.z},-.6f)) { blocked = true; break; }
        }
      }
      if (blocked) continue;
      box(detail.at(v.p), c0, v.r, v.t, {std::max(1.0f, v.hw * 0.55f), h * 0.5f, 0.6f}, {0.74f, 0.72f, 0.68f}, Concrete);
    }
    { float L = 0; auto R = spanRows(tv, kRasSaihan, L); if (!R.empty()) { saihan.insert(saihan.end(), R.begin(), R.end()); saihanL = L; for (const TV& v : tv) if (roads[v.road].w->id == kRasSaihan) saihanWay = roads[v.road].w; } }
    // large underpass: walls, ceiling, portals and fixtures from the centre samples (RoadsUnderpass.hpp)
    {
      std::vector<underpass::Sample> us; bool any = false;
      for (const TV& v : tv) {
        bool hv = heavyTunnel(roads[v.road]); any |= hv; underpass::Sample u{v.p, v.r, v.hw, v.a, hv};
        // a neighbouring carriageway just beyond the edge (merge or diverge): no wall on that side
        if (hv && v.p.y < underpass::kYOpen) for (int k = 0; k < 2; k++) for (float o : {0.03f, 0.15f, 0.45f, 0.9f}) u.open[k] = u.open[k] || cover.covered(v.p + v.r * ((k ? 1.f : -1.f) * (v.hw + o)), 0.0f);
        us.push_back(u);
      }
      if (any) for (const auto& run : underpass::runs(us))
        underpass::build(detail, marks, run, uint32_t(ci), faces,
                          ci==slipParapet.trench ? SlipParapet::replacesRail : nullptr);
    }
    // tunnel roof (cut and cover) and portal headwalls of the plain (car park and service) tunnels
    {
      bool inRoof = false;
      std::vector<std::vector<Vertex>> roof;
      auto closeRoof = [&]() { if (roof.size() >= 2) strip(detail, roof, {1, 0, 1}); roof.clear(); };
      for (size_t i = 0; i < tv.size(); i++) {
        const TV& sample = tv[i]; const Road& road = roads[sample.road];
        bool cov = road.tunnel && !heavyTunnel(road) && coveredBox(sample);
        bool lusailCut = lusail::graded(road.w->id);
        const TV& v = lusailCut && inRoof && !cov ? tv[i-1] : sample;
        Color conc{0.66f, 0.65f, 0.62f};
        if (cov != inRoof && !(i == 0 && lusailCut)) {
          // portal headwall facing the open trench
          Vec3 nrm = cov ? -v.t : v.t; float W = v.hw + 0.35f;
          Mesh& m = detail.at(v.p);
          uint32_t a = V(m, v.p - v.r * W + Vec3{0, -0.5f - v.p.y, 0}, nrm, 0, 0, conc, Concrete), b = V(m, v.p + v.r * W + Vec3{0, -0.5f - v.p.y, 0}, nrm, 2 * W, 0, conc, Concrete);
          uint32_t c2 = V(m, v.p + v.r * W + Vec3{0, 0.9f - v.p.y, 0}, nrm, 2 * W, 1.4f, conc, Concrete), d = V(m, v.p - v.r * W + Vec3{0, 0.9f - v.p.y, 0}, nrm, 0, 1.4f, conc, Concrete);
          Q(m, a, b, c2, d);
          if (!cov) closeRoof();
        }
        inRoof = cov;
        if (cov) {
          float W = v.hw + 0.35f;
          Vec3 L = v.p - v.r * W, Rr = v.p + v.r * W;
          L.y = Rr.y = lusail::soffit(road.w->id,v.p.y);
          Vec3 L2 = L, R2 = Rr; L2.y = R2.y = -0.02f;
          roof.push_back({VX(L, -kUp, L.x, L.z, conc * 0.8f, Concrete), VX(Rr, -kUp, Rr.x, Rr.z, conc * 0.8f, Concrete),
                          VX(L2, kUp, L2.x, L2.z, conc, Concrete), VX(R2, kUp, R2.x, R2.z, conc, Concrete)});
        }
      }
      closeRoof();
    }
    emitMarkings(ci, tv, loop);
  }
  std::vector<Vec3> trenchPts;
  std::vector<veneziarail::Place> venPiers, venBays;  // Corso Venezia canal bridge rail placements
  std::map<std::pair<int64_t, int64_t>, float> goreLog;

  // ---------- markings ----------
  void emitMarkings(int ci, const std::vector<TV>& tv, bool /*loop*/) {
    const Chain& c = chains[ci];
    Color W{0.93f, 0.93f, 0.90f};
    float s0 = tv.front().a + 0.8f, s1 = tv.back().a - 0.8f;
    if (s1 <= s0) return;
    laneFlare.paint(ci,tv,marks,W);
    laneJoins.paint(ci,tv,marks,W);
    boulevardMerge.shoulder.paint(ci,tv,boulevardMerge,marks);
    // runs of the same road
    size_t i = 0;
    while (i + 1 < tv.size()) {
      size_t j = i; while (j + 1 < tv.size() && tv[j + 1].road == tv[i].road) j++;
      if (j == i) j = i + 1;
      const Road& r = roads[tv[std::min(j, tv.size() - 1)].road];
      float a0 = std::max(s0, tv[i].a), a1 = std::min(s1, tv[j].a);
      const bool runFwd = tv[j].fwd;
      i = j;
      if (a1 - a0 < 0.5f || (r.service && r.lanes <= 1 && !r.one)) continue;
      float hw = r.hw, lw = r.lw; int n = r.lanes;
      // These lines continue across the trimmed fork and the merge patch.
      if (r.w->id == abraj::safliya || r.w->id == abraj::street100 || r.w->id == abraj::slip) continue;
      // zig-zag ranges around marked crossings on this run
      std::vector<std::pair<float, float>> zz;
      for (const Crossing& x : crossings) if (x.chain == ci && x.zigzag && x.s > a0 - 20 && x.s < a1 + 20 && r.rank >= 3) {
        zz.push_back({x.s - kZZ1, x.s - kZZ0}); zz.push_back({x.s + kZZ0, x.s + kZZ1});
      }
      auto inZZ = [&](float s) { for (auto& z : zz) if (s >= z.first && s <= z.second) return true; return false; };
      // Corso Venezia canal bridge approach (docs/VeneziaRail.md): measured paint replaces the generic lines here.
      float v0 = 0, v1 = -1;
      if (veneziarail::paintWay(r.w->id)) for (float s = a0; s <= a1 + 1e-3f; s += 0.1f) {
        float q = std::min(s, a1);
        if (veneziarail::inStretch(frameAt(c, roads, q).p.z)) { if (v1 < v0) v0 = q; v1 = q; }
      }
      // Teatro garage apron (TeatroApron.hpp): the hatched centre wedge replaces the dashes and studs here.
      float w0 = 0, w1 = -1;
      const bool wedge = r.w->id == TeatroApron::kRoad && teatroApron.centreCut(ci, v1 > v0 ? v1 : -1e9f, w0, w1);
      auto withGaps = [&](float b0, float b1, auto&& fn) {  // split [b0,b1] by zigzag and crossing ranges
        laneFlare.clip(ci,b0,b1);
        hayrTaper.clip(ci,b0,b1);
        laneJoins.clip(ci,b0,b1);
        if (b1<=b0) return;
        std::vector<float> cuts{b0, b1};
        if (v1 > v0) { cuts.push_back(v0); cuts.push_back(v1); }
        if (wedge) { cuts.push_back(w0); cuts.push_back(w1); }
        for (const Crossing& x : crossings) if (x.chain == ci) { cuts.push_back(x.s - kZZ0); cuts.push_back(x.s + kZZ0); if (r.rank >= 3 && x.zigzag) { cuts.push_back(x.s - kZZ1); cuts.push_back(x.s + kZZ1); } }
        std::sort(cuts.begin(), cuts.end());
        for (size_t k = 0; k + 1 < cuts.size(); k++) {
          float u0 = std::max(b0, cuts[k]), u1 = std::min(b1, cuts[k + 1]); if (u1 - u0 < 0.3f) continue;
          float mid = 0.5f * (u0 + u1); bool cross = false;
          for (const Crossing& x : crossings) if (x.chain == ci && std::fabs(mid - x.s) < kZZ0) cross = true;
          if (!cross && !(v1 > v0 && mid > v0 && mid < v1) && !(wedge && mid > w0 && mid < w1)) fn(u0, u1, inZZ(mid));
        }
      };
      bool minor = r.rank >= 7;
      if (!r.one && !minor) {
        bool dbl = r.rank <= 3 && n >= 2;
        withGaps(a0, a1, [&](float u0, float u1, bool z) {
          if (z) { zigzag(c, u0, u1, 0.f, 0.5f, marks); return; }
          if (dbl) { lineAlong(c, u0, u1, -0.12f, 0.12f, W, marks); lineAlong(c, u0, u1, 0.12f, 0.12f, W, marks); }
          else if (r.rank <= 4) { dashed(c, u0, u1, 0.f, 0.12f, 3.f, 6.f, W, marks); studs(c, u0, u1, 3.f, 6.f); }
          else street201.open(r.w->id, u0, u1, [&](float s) { return frameAt(c, roads, s).p; }, [&](float p0, float p1) {
            dashed(c, p0, p1, 0.f, 0.12f, 1.5f, 5.0f, W, marks, u0); if (!r.service) studs(c, p0, p1, 1.5f, 5.f); });
        });
        for (int k = 1; k < n; k++) for (int sd = -1; sd <= 1; sd += 2)
          withGaps(a0, a1, [&](float u0, float u1, bool) { dashed(c, u0, u1, sd * k * lw, 0.12f, 3.f, 9.f, W, marks); });
      } else if (r.one && n >= 2) {
        for (int k = 1; k < n; k++) {
          float off = (k - 0.5f * n) * lw;
          withGaps(a0, a1, [&](float u0, float u1, bool) {
            eastPaint.open(ci, u0, u1, [&](float p0, float p1) { dashed(c, p0, p1, off, 0.12f, 3.f, 9.f, W, marks); });
          });
        }
      }
      // edge lines on major roads; broken edge on the travel right of one-way carriageways (03_3200)
      if (r.rank <= 3 && !r.round) {
        for (int sd = -1; sd <= 1; sd += 2) {
          bool travelRight = r.one && ((sd > 0) == runFwd);
          withGaps(laneJoins.edgeStart(ci,a0), a1, [&](float u0, float u1, bool zz) {
            auto generic = [&](float x0, float x1) {
              if (travelRight) dashed(c, x0, x1, sd * (hw - 0.4f), 0.15f, 0.3f, 0.9f, W, marks,
                                      ci==laneFlare.abraj.chain ? a0 : u0);  // dotted, 03_3200
              else lineAlong(c, x0, x1, sd * (hw - 0.45f), 0.15f, W, marks);
            };
            auto line = [&](float x0, float x1) {  // measured eastbound borders (EastPaint.hpp)
              if (!eastPaint.edge(*this, c, ci, r.w->id, x0, x1, sd, travelRight, hw, zz, generic)) generic(x0, x1);
            };
            float m0 = u1, m1 = u1;  // the Pearl Boulevard slip paints its own taper lines (BoulevardMerge.hpp)
            if (boulevardMerge.edgeCut(ci, sd, u0, u1, m0, m1)) { if (m0 > u0) line(u0, m0); if (u1 > m1) line(m1, u1); }
            else line(u0, u1);
          });
        }
      }
      if (v1 > v0) paintVenezia(c, v0, v1, hw, W);
      if (r.w->id == TeatroApron::kRoad) teatroApron.paint(*this, ci, v1 > v0 ? v1 : -1e9f);
      // broken edge blocks along kerbs in zig-zag zones (residential, as on Street 201)
      for (auto& z : zz) {
        float u0 = std::max(a0, z.first), u1 = std::min(a1, z.second); if (u1 - u0 < 1) continue;
        for (int sd = -1; sd <= 1; sd += 2) zigzag(c, u0, u1, sd * (hw - 0.75f), 0.28f, marks);  // kerb-side approach zigzag (Q_0882)
      }
      // The rose pavers have transverse drain courses, no asphalt repairs.
      if (street110On && street110::approach(r.w->id)) continue;
      // patches and covers (decals, near band only)
      for (float s = std::ceil(a0 / 23.f) * 23.f; s < a1; s += 23.f) {
        float h = hashf(int(s), ci, 7);
        Frame f = frameAt(c, roads, s);
        if (h < 0.28f) {  // asphalt repair patch, darker or lighter
          float L = 1.2f + 2.8f * hashf(int(s), ci, 8), Wd = 0.9f + 1.6f * hashf(int(s), ci, 9);
          float x = (hashf(int(s), ci, 10) - 0.5f) * std::max(0.f, 2 * hw - Wd - 0.6f);
          float k = hashf(int(s), ci, 11) < 0.6f ? 0.84f : 1.12f;
          Vec3 n = unit(cross(f.r, Vec3{f.t.x, f.g, f.t.z}));
          std::vector<Vec3> ring;
          for (auto q : std::initializer_list<std::array<float, 2>>{{x - Wd / 2, -L / 2}, {x + Wd / 2, -L / 2}, {x + Wd / 2, L / 2}, {x - Wd / 2, L / 2}})
            ring.push_back(f.p + f.r * q[0] + Vec3{f.t.x, f.g, f.t.z} * q[1] + n * (kDecalY * 0.6f));
          Mesh& m = decals.at(f.p); uint32_t b = uint32_t(m.v.size());
          for (Vec3 p : ring) V(m, p, n, p.x * 0.25f, p.z * 0.25f, asphaltTint(p.x, p.z, k, r.fans), Asphalt);
          Q(m, b, b + 1, b + 2, b + 3);
        } else if (h < 0.52f && !r.bridge) {  // round manhole cover in a lane
          float x = (hashf(int(s), ci, 12) - 0.5f) * (2 * hw - 1.6f);
          std::vector<std::array<float, 2>> disc;
          for (int k = 0; k < 14; k++) { float an = k * 2 * kPi / 14; disc.push_back({x + 0.33f * std::cos(an), 0.33f * std::sin(an)}); }
          decalPoly(f, disc, {0.17f, 0.165f, 0.16f}, Metal, decals, kDecalY, roadiron::Manhole);
        }
      }
    }
    eastPaint.teeth(*this, ci);
    // zebra crossings
    for (const Crossing& x : crossings) if (x.chain == ci) {
      Frame f = frameAt(c, roads, x.s); float hw = f.hw;
      // thick zebra (Q_0882): 0.6 m bars on a 1.1 m pitch, 3.2 m long, centred across the carriageway
      int nb = std::max(1, int((2 * hw - 0.5f + 0.5f) / 1.1f)); float l0 = -0.5f * (nb * 1.1f - 0.5f);
      for (int b = 0; b < nb; b++) { float l = l0 + b * 1.1f; decalPoly(f, {{l, -1.6f}, {l + 0.6f, -1.6f}, {l + 0.6f, 1.6f}, {l, 1.6f}}, W, RoadMark, marks); }
      // broken give-way line 1 m ahead of the bars on each approach lane (right-hand traffic: +r half approaches from below)
      const Road& xr = roads[f.road];
      for (int sd = -1; sd <= 1; sd += 2) {
        if (xr.one && (sd > 0) != f.fwd) continue;
        float y = -sd * 2.6f, a0 = xr.one ? -hw + 0.3f : (sd > 0 ? 0.15f : -hw + 0.3f), a1 = xr.one ? hw - 0.3f : (sd > 0 ? hw - 0.3f : -0.15f);
        for (float l = a0; l + 0.45f <= a1 + 1e-3f; l += 0.75f) decalPoly(f, {{l, y - 0.1f}, {l + 0.45f, y - 0.1f}, {l + 0.45f, y + 0.1f}, {l, y + 0.1f}}, W, RoadMark, marks);
      }
      if (x.table) {  // flat table ramps marked with yellow triangles
        for (int sd = -1; sd <= 1; sd += 2) for (float l = -hw + 0.4f; l + 0.8f <= hw - 0.3f; l += 1.2f)
          decalPoly(f, {{l, sd * 2.4f}, {l + 0.8f, sd * 2.4f}, {l + 0.4f, sd * 3.3f}}, {0.95f, 0.78f, 0.12f}, RoadMark, marks);
      }
    }
  }

  // ---------- roundabout islands ----------
  std::unordered_map<int, Vec3> roundCentres;
  std::vector<std::vector<int>> roundGroups;
  void groupRoundabouts() {
    std::unordered_map<uint64_t, int> owner; std::vector<int> par;
    std::function<int(int)> find = [&](int x) { return par[x] == x ? x : par[x] = find(par[x]); };
    std::vector<int> ids;
    for (int ri = 0; ri < int(roads.size()); ri++) if (roads[ri].round) {
      int id = int(par.size()); par.push_back(id); ids.push_back(ri);
      for (Vec3 p : roads[ri].w->pts) { auto [it, ins] = owner.try_emplace(nodeKey(p), id); if (!ins) par[find(id)] = find(it->second); }
    }
    std::map<int, std::vector<int>> g;
    for (size_t k = 0; k < ids.size(); k++) g[find(int(k))].push_back(ids[k]);
    for (auto& [root, lst] : g) {
      Vec3 c{}; float n = 0;
      for (int ri : lst) for (Vec3 p : roads[ri].w->pts) { c += Vec3{p.x, 0, p.z}; n++; }
      c = c / n;
      for (int ri : lst) roundCentres[ri] = c;
      roundGroups.push_back(lst);
    }
  }
  Vec3 roundCentre(int ri) { auto it = roundCentres.find(ri); return it == roundCentres.end() ? Vec3{} : it->second; }
  marsa::Site marsaSite;
  // Surveyed rings that keep their real paint and a natural island kerb:
  // a solid white line .55 m off the kerb and 1.16 m skips at about 2 m
  // pitch on both lane lines. Each site fails closed on any map drift.
  struct PaintedRing { int64_t id; size_t nodes; Vec3 centre; float radius; uint32_t shape; Color kerb; };
  const PaintedRing* paintSurveyRing(const Road& r) {
    static constexpr PaintedRing kPaintedRings[] = {
      // Viva Bahriya, Q_8928..8988. Circle fit to the 25 road nodes; their uneven spacing biases the vertex mean by 1.6 m.
      {151530026, 25, {723.945f, 0, -215.842f}, 29.93f, 0x3cb8a544, {.84f, .78f, .69f}},
      // Floresta fountain, isolaBend32 Q_9219..9240: 42-node fit; pale cream kerb, a touch greyer than Viva's sandstone.
      {151530851, 42, {1205.977f, 0, 46.289f}, 29.397f, 0x2ec852cf, {.82f, .80f, .74f}},
    };
    const Way& w = *r.w;
    if (!w.closed || w.get("pearl") != "road" ||
        w.get("highway") != "secondary" || w.get("surface") != "asphalt" || !r.one || r.bridge || r.tunnel ||
        r.lanes != 3 || std::abs(r.lw - 3.4f) > .01f || std::abs(r.hw - 5.1f) > .01f) return nullptr;
    const PaintedRing* site = nullptr;
    for (const auto& s : kPaintedRings) if (s.id == w.id && s.nodes == w.pts.size()) site = &s;
    if (!site) return nullptr;
    const Vec3 centre = site->centre;
    const float radius = site->radius;
    uint32_t shape = 2166136261u;
    for (Vec3 p : w.pts) {
      if (p.y != 0 || !(std::abs(dist2d(p, centre) - radius) < .1f)) return nullptr;
      for (float u : {p.x, p.z}) shape = (shape ^ uint32_t(std::lround(u * 100))) * 16777619u;
    }
    if (shape != site->shape) return nullptr;  // ordered centimetres, same trace as EastLawn

    // The chain pass leaves short pieces of generic skips between junction pads.
    // Retire only white ribbon triangles wholly in either divider band, before draping.
    constexpr Color white{.93f, .93f, .90f};
    for (auto& [key, m] : marks.chunks) {
      Vec3 mid{(key.first + .5f) * marks.size, 0, (key.second + .5f) * marks.size};
      if (dist2d(mid, centre) > marks.size * .71f + 33) continue;
      auto oldSkip = [&](uint32_t id) {
        const Vertex& v = m.v[id];
        return v.mat == RoadMark && v.p.y == kMarkY && (v.u == 0 || v.u == 1) && length(v.c - white) < .001f &&
               std::abs(std::abs(dist2d(v.p, centre) - radius) - r.lw * .5f) < .4f;
      };
      size_t keep = 0;
      for (size_t j = 0; j < m.i.size(); j += 3) {
        if (oldSkip(m.i[j]) && oldSkip(m.i[j+1]) && oldSkip(m.i[j+2])) continue;
        for (int k = 0; k < 3; ++k) m.i[keep++] = m.i[j+k];
      }
      m.i.resize(keep);
    }

    // Q_8928..8988 and vivaBend26: short skips at roughly 2 m pitch through all four mouths.
    // Close each row on a whole number of repeats. U spans the paint, V is arc length in metres.
    auto arc = [&](float rad, float width, float start, float span, int steps, bool loop = false) {
      std::vector<std::vector<Vertex>> rows;
      for (int j = 0; j <= steps; ++j) {
        float s = start + span * j / steps;
        Vec3 n = right(loop && j == steps ? 0.f : -s / rad);
        Vec3 p = centre + n * rad + kUp * kMarkY, d = n * (width * .5f);
        rows.push_back({VX(p-d,kUp,0,s,white,RoadMark), VX(p+d,kUp,1,s,white,RoadMark)});
      }
      strip(marks, rows, {1});
    };
    float edge = radius - r.hw + .55f;
    arc(edge, .17f, 0, 2*kPi*edge, 240, true);
    for (float rad : {radius - r.lw*.5f, radius + r.lw*.5f}) {
      int count = int(std::lround(kPi * rad));
      float pitch = 2*kPi*rad / count;
      for (int j = 0; j < count; ++j) arc(rad, .14f, j*pitch, 1.16f, 2);
    }
    return site;
  }
  void buildIslands() {
    for (auto& lst : roundGroups) {
      if (regisDrive && regis::graded(roads[lst.front()].w->id)) { ++st.roundabouts; continue; }
      Vec3 c = roundCentres[lst[0]];
      std::vector<std::pair<float, float>> pr;  // angle, inner radius
      for (int ri : lst) {
        const Way& w = *roads[ri].w;
        for (size_t i = 0; i < w.pts.size(); i++) {
          Vec3 a = w.pts[i], b = w.pts[(i + 1) % w.pts.size()];
          if (i + 1 == w.pts.size() && !w.closed) b = a;
          int ns = std::max(1, int(dist2d(a, b) / 1.5f));
          for (int k = 0; k < ns; k++) { Vec3 p = lerp(a, b, float(k) / ns); pr.push_back({std::atan2(p.z - c.z, p.x - c.x), dist2d(p, c) - roads[ri].hw}); }
        }
      }
      std::sort(pr.begin(), pr.end());
      // need a full loop: angular coverage without big gaps
      float maxGap = 0; for (size_t k = 0; k < pr.size(); k++) { float g = (k + 1 < pr.size() ? pr[k + 1].first : pr[0].first + 2 * kPi) - pr[k].first; maxGap = std::max(maxGap, g); }
      float rmin = 1e9f; for (auto& q : pr) rmin = std::min(rmin, q.second);
      if (pr.size() < 6 || maxGap > 0.9f || rmin < 0.8f) continue;
      st.roundabouts++;
      std::vector<Vec3> ring; for (auto& q : pr) ring.push_back(c + Vec3{std::cos(q.first), 0, std::sin(q.first)} * q.second);
      std::vector<Vec3> dedup; for (Vec3 p : ring) if (dedup.empty() || dist2d(p, dedup.back()) > 0.6f) dedup.push_back(p);
      ring = dedup; if (ring.size() < 6) continue;
      // Marsa Arabia plaza: Street 110 runs straight through, so two crescents and a divider replace the disc
      if (std::any_of(lst.begin(), lst.end(), [&](int ri) { return roads[ri].w->id == marsa::kRing; })) {
        marsaSite = marsa::site(roads, c);
        if (marsaSite.ok && street110On) {
          marsaSite.avenue=true;
          marsa::drainage(avenueGround);
          marsa::IslandStats stats;
          for (const auto& p:avenueBeds.runs) {
            if (std::abs(marsa_span::lateral(p.front()))>4)
              marsa::island(avenueGround,p,.6f,true,stats);
            else marsa::divider(avenueGround,p);
          }
          continue;
        }
        if (marsaSite.ok) { marsa::islands(detail, marsaSite, ring); continue; }
      }
      Color grass{0.42f, 0.55f, 0.27f}, cobble{0.66f, 0.63f, 0.58f};
      if (rmin < 3.0f) {  // mini roundabout: domed white paint disc
        flatPoly(marks.at(c), [&] { std::vector<Vec3> r; for (Vec3 p : ring) r.push_back(Vec3{p.x, kMarkY, p.z}); return r; }(), kUp, {0.92f, 0.92f, 0.9f}, RoadMark);
        continue;
      }
      // Surveyed rings have an unpainted natural kerb and turf flush with the back of the apron.
      const PaintedRing* surveyed = lst.size() == 1 ? paintSurveyRing(roads[lst.front()]) : nullptr;
      const bool viva = surveyed != nullptr;
      const Material kerb = viva ? Stone : Paint;
      size_t N = ring.size();
      float along = 0;
      for (size_t k = 0; k < N; k++) {
        Vec3 a = ring[k], b = ring[(k + 1) % N]; float L = dist2d(a, b);
        Vec3 na = unit2(a - c), nb = unit2(b - c);
        for (float u = 0; u < L; u += 1.0f) {
          float t0 = u / L, t1 = std::min(1.f, (u + 1) / L);
          Vec3 p0 = lerp(a, b, t0), p1 = lerp(a, b, t1), n0 = unit2(lerp(na, nb, t0)), n1 = unit2(lerp(na, nb, t1));
          Color col = (int(along + u) & 1) ? Color{0.07f, 0.07f, 0.075f} : Color{0.92f, 0.92f, 0.9f};
          std::vector<std::vector<Vertex>> blk;
          for (int z = 0; z < 2; z++) { Vec3 p = z ? p1 : p0, nn = z ? n1 : n0;
            float s = viva ? along + (z ? t1 : t0) * L : 0;
            if (viva) col = surveyed->kerb * (.95f + .08f * vnoise(p.x/3, p.z/3));
            blk.push_back({VX(p, nn, s, 0, col, kerb), VX(p - nn * 0.015f + kUp * 0.15f, nn, s, 0.15f, col, kerb),
                           VX(p - nn * 0.015f + kUp * 0.15f, kUp, s, 0, col, kerb), VX(p - nn * 0.25f + kUp * 0.155f, kUp, s, 0.25f, col, kerb)}); }
          strip(detail, blk, {1, 0, 1});
        }
        along += L;
      }
      std::vector<Vec3> apron, top;
      for (Vec3 p : ring) { Vec3 n = unit2(p - c); float r = dist2d(p, c);
        apron.push_back(p - n * 0.25f + Vec3{0, 0.155f, 0}); top.push_back(c + n * std::max(0.5f, r - 1.6f) + Vec3{0, 0.17f, 0}); }
      std::vector<std::vector<Vertex>> ap;
      for (size_t k = 0; k < N; k++) ap.push_back({VX(apron[k], kUp, apron[k].x * 0.5f, apron[k].z * 0.5f, cobble, Pavers), VX(top[k], kUp, top[k].x * 0.5f, top[k].z * 0.5f, cobble, Pavers)});
      strip(detail, ap, {1}, true);
      std::vector<Vec3> g2; for (Vec3 p : top) g2.push_back(p + Vec3{0, viva ? 0.f : 0.03f, 0});
      Mesh& m = detail.at(c); uint32_t b = uint32_t(m.v.size());
      auto tr = Geo::triangulate(g2);
      for (Vec3 p : g2) V(m, p, kUp, p.x * 0.5f, p.z * 0.5f, grass, Grass);
      for (size_t k = 0; k + 2 < tr.size(); k += 3) T(m, b + tr[k], b + tr[k + 1], b + tr[k + 2]);
      // grass edge drop to apron
      if (viva) continue;
      std::vector<std::vector<Vertex>> lip;
      for (size_t k = 0; k < N; k++) { Vec3 n = unit2(top[k] - c); lip.push_back({VX(g2[k], n, 0, 0, grass, Grass), VX(top[k], n, 0, 0.03f, grass, Grass)}); }
      strip(detail, lip, {1}, true);
    }
  }

  // ---------- junction emission: surface patches, corner kerbs, give-way markings ----------
  // At the two sloping T junctions an ear from the lower driveway can
  // cut across the uphill lane. Fan from the through road's edge stripe
  // at the surveyed station, keeping the kerbs and all three cuts intact.
  bool canalFan(const Junction& j, Vec3& centre) const {
    if (j.ends.size()!=3) return false;
    for (int i=0; i<3; ++i) {
      if (!canaldeck::driveway(*roads[j.ends[i].road].w)) continue;
      const End& a=j.ends[(i+2)%3], &b=j.ends[(i+1)%3];
      if (!isQanatCrest(*roads[a.road].w) || !isQanatCrest(*roads[b.road].w)) continue;
      centre=nodeP[j.node]+perpR(unit2(a.d-b.d))*(a.hw-canaldeck::edgeStrip);
      centre.y=j.y;
      // Only use a fan if the whole perimeter is visible from its hub.
      for (size_t k=0;k<j.ring.size();++k)
        if (cross(j.ring[k]-centre,j.ring[(k+1)%j.ring.size()]-centre).y>=0) return false;
      return true;
    }
    return false;
  }
  void emitJunctions() {
    for (size_t ji = 0; ji < junctions.size(); ji++) {
      Junction& J = junctions[ji];
      const auto& ring = J.ring; if (ring.size() < 3) continue;
      Vec3 hub;
      bool canal=canalFan(J,hub);
      auto tr = J.node==abrajSlip.node ? abrajSlip.triangles : Geo::triangulate(ring);
      if (canal) {
        tr.clear();
        uint32_t n=uint32_t(ring.size());
        for (uint32_t k=0;k<n;++k) tr.insert(tr.end(),{n,(k+1)%n,k});
      }
      if (J.fork) {
        // Continue the actual soffit across the fork, including the
        // westbound First Street tunnel roof beneath the surface street.
        bool tunnel = J.boxed();
        auto slab = ring;
        for (auto& p : slab) p.y = tunnel ? -.5f : J.y-.95f;
        Mesh& m = detail.at(nodeP[J.node]);
        flatPoly(m,slab,-kUp,{.59f,.57f,.54f},Concrete);
        if (tunnel) {
          for (auto& p : slab) p.y = -.02f;
          flatPoly(m,slab,kUp,{.66f,.65f,.62f},Concrete);
        }
        // Keep the existing chains' lane dividers on the extra length
        // taken into the slab. No transverse marks across the opening.
        for (const End& e : J.ends) if (e.trim > 32) {
          const Chain& c = chains[e.chain];
          float a = e.atStart ? 32.f : c.len-e.trim, b = e.atStart ? e.trim : c.len-32.f;
          for (float s = std::ceil(a/12)*12; s < b; s += 12) {
            const Road& r = roads[frameAt(c,roads,s).road];
            for (int k = 1; k < r.lanes; ++k)
              lineAlong(c,s,std::min(s+3,b),(k-.5f*r.lanes)*r.lw,.12f,{.93f,.93f,.9f},marks);
          }
        }
      }
      const Road* approach = nullptr;
      for (const End& e : J.ends) {
        const Road& r = roads[e.road];
        if (r.w->id == abraj::street100 || r.w->id == abraj::safliya) { approach = &r; break; }
      }
      bool avenue=street110On && marsa_span::station(nodeP[J.node])>street110::west &&
                  std::any_of(J.ends.begin(),J.ends.end(),[&](const End& e) {
                    return street110::approach(roads[e.road].w->id);
                  });
      // Continue through the T junctions up to the side street's trim.
      // The two mixed five-arm junctions at the outer rings stay asphalt.
      bool fans=J.ends.size()==3 && std::count_if(J.ends.begin(),J.ends.end(),
          [&](const End& e) { return roads[e.road].fans; })>=2;
      for (Sink* sk : {avenue ? &avenueNear : &detail, avenue ? &avenueFar : &far}) {
        Mesh& m = sk->at(nodeP[J.node]); uint32_t b = uint32_t(m.v.size());
        for (Vec3 p : ring) {
          float tint = 1;
          if (approach) {
            float seam = approach->w->id == abraj::street100 ? 1.65f : 0.f;
            tint = p.z > abraj::lineAt(*approach->w,p.x,seam).z ? .74f : .90f;
          }
          V(m, p, kUp, p.x * 0.25f, p.z * 0.25f, asphaltTint(p.x, p.z, tint, fans), Asphalt);
        }
        if (canal) V(m,hub,kUp,hub.x*.25f,hub.z*.25f,asphaltTint(hub.x,hub.z,1.f,fans),Asphalt);
        for (size_t k = 0; k + 2 < tr.size(); k += 3) T(m, b + tr[k], b + tr[k + 1], b + tr[k + 2]);
      }
      // corner kerbs: ring runs counter-clockwise by angle, outward is the left of travel
      const auto& ks = cornerKerbs[ji].second;
      // The three corners facing the Sevilla Street gore carry no kerb, walk or patch (SevillaIsland.hpp).
      auto sevillaCorner = [&](size_t k) {
        size_t n = J.ends.size(), fa = size_t(J.from[k]) % n;
        return sevillaIsland.interiorCorner(J.ends[fa].chain, J.ends[(fa + 1) % n].chain) ||
               sevillaIsland.cutsCorner(ring[k], ring[(k + 1) % ring.size()]);
      };
      // a corner facing a merge gore (615999327 at the Gewan diverge, beside 133985043) gets asphalt to the neighbour, no kerb
      size_t NR = ring.size(); std::vector<float> gg(NR, 0.f), gyv(NR, J.y); std::vector<Vec3> gn(NR);
      for (size_t k = 0; k < NR; k++) {
        if (!ks[k] && !ks[(k + NR - 1) % NR]) continue;
        Vec3 t = unit2(ring[(k + 1) % NR] - ring[(k + NR - 1) % NR]); gn[k] = -perpR(t);
        const End& en = J.ends[size_t(J.from[k]) % J.ends.size()];
        TV v{ring[k], t, perpR(t), 0, 0, en.road, true, 0}; int sg = -1; float gy = J.y;
        float g = goreGap(en.chain, v, ring[k], gn[k], roads[en.road], sg, gy);
        if (g <= 0) { v.fwd = false; g = goreGap(en.chain, v, ring[k], gn[k], roads[en.road], sg, gy); }
        if (sg == -2) g = 0;  // only toward a real carriageway
        gg[k] = g; gyv[k] = gy;
      }
      for (size_t k = 0; k < NR; k++) {
        size_t k1 = (k + 1) % NR; if (!ks[k] || (gg[k] <= 0 && gg[k1] <= 0) || sevillaCorner(k)) continue;
        Mesh& m = detail.at(ring[k]); uint32_t b0 = uint32_t(m.v.size());
        auto P = [&](size_t q, bool outer) { Vec3 p = ring[q]; float g = gg[q] > 0 ? gg[q] + 0.3f : 0.06f;
          if (outer) { p = p + gn[q] * g; p.y = (gg[q] > 0 ? gyv[q] : p.y) - 0.004f; } else p.y -= 0.004f; return p; };
        for (Vec3 p : {P(k, false), P(k1, false), P(k1, true), P(k, true)}) V(m, p, kUp, p.x * 0.25f, p.z * 0.25f, asphaltTint(p.x, p.z, 1.05f), Asphalt);
        Q(m, b0, b0 + 1, b0 + 2, b0 + 3);
      }
      std::vector<EdgeRow> run; float along = 0;
      bool access = false, street = false;  // driveway throat: close the corner kerb ends (no open black sections, q290)
      for (auto& en : J.ends) (roads[en.road].service ? access : street) = true;
      auto flush = [&]() { if (run.size() >= 2) edgeStrip(run, false, access && street); run.clear(); };
      size_t N = ring.size();
      for (size_t k = 0; k < N; k++) {
        if (!ks[k] || goreCorner(J, J.from[k]) || gg[k] > 0 || gg[(k + 1) % N] > 0 || sevillaCorner(k)) { if (!run.empty()) { run.push_back(edgeRowAt(J, ks, k, along)); flush(); } continue; }
        if (run.empty()) run.push_back(edgeRowAt(J, ks, k, along));
        along += dist2d(ring[k], ring[(k + 1) % N]);
        run.push_back(edgeRowAt(J, ks, (k + 1) % N, along));
      }
      flush();
      // give way: minor arm entering a roundabout or a higher class road
      int best = 99, rounds = 0;
      for (auto& e : J.ends) { best = std::min(best, roads[e.road].rank); rounds += roads[e.road].round; }
      for (auto& e : J.ends) {
        const Road& r = roads[e.road];
        if (r.w->id==1043268024 && span.paired()) continue; // unmarked hotel landing (Q_5190)
        if (street110On && rounds && street110::approach(r.w->id)) continue;
        if (gate.atMouth(e.chain, J.node)) continue; // the ramp carries the only paint
        if (street201.dropsGiveWay(r.w->id)) continue; // blocks on the street side instead (Street201Paint.hpp)
        int ei = int(&e - J.ends.data()); if (goreCorner(J, ei) || goreCorner(J, ei - 1)) continue;  // merges carry no give-way line
        bool gw = (rounds >= 1 && !r.round) || (r.rank > best && r.rank >= 4 && J.ends.size() >= 3);
        if (!gw) continue;
        const Chain& c = chains[e.chain];
        float s = e.atStart ? e.trim + 0.6f : c.len - e.trim - 0.6f;
        if (s < 0.5f || s > c.len - 0.5f) continue;
        Frame f = frameAt(c, roads, s);
        // face the junction: forward = towards node
        if (e.atStart) { f.t = -f.t; f.r = -f.r; f.g = -f.g; }
        const CV& cv = e.atStart ? c.v.front() : c.v.back();
        bool wayTowards = e.atStart ? !cv.fwd : cv.fwd;
        float x0, x1;
        if (r.one) { if (!wayTowards) continue; x0 = -f.hw + 0.3f; x1 = f.hw - 0.3f; }
        else { x0 = 0.15f; x1 = f.hw - 0.3f; }
        for (int row = 0; row < 2; row++) for (float x = x0; x + 0.5f <= x1; x += 0.9f)
          decalPoly(f, {{x, -0.2f - row * 0.5f}, {x + 0.5f, -0.2f - row * 0.5f}, {x + 0.5f, 0.1f - row * 0.5f}, {x, 0.1f - row * 0.5f}}, {0.93f, 0.93f, 0.9f}, RoadMark, marks);
        if (c.len - e.trim * 2 > 14) {
          float cx = 0.5f * (x0 + x1);
          bar(f, cx - 0.75f, -4.0f, cx + 0.75f, -4.0f, 0.15f, {0.93f, 0.93f, 0.9f}, marks);
          bar(f, cx - 0.75f, -4.0f, cx, -6.2f, 0.15f, {0.93f, 0.93f, 0.9f}, marks);
          bar(f, cx + 0.75f, -4.0f, cx, -6.2f, 0.15f, {0.93f, 0.93f, 0.9f}, marks);
        }
        st.giveWays++;
      }
    }
  }
  EdgeRow edgeRowAt(const Junction& J, const std::vector<char>& ks, size_t k, float along) {
    const auto& ring = J.ring; size_t N = ring.size(), pk = (k + N - 1) % N;
    // tangent from kerbed neighbours only: at a run end the mouth line across the arm would skew the normal 45 degrees
    // and open a wedge against the arm's own last kerb row (first Qanat corner, preview6 k1/drainR)
    Vec3 a = ks[pk] ? ring[pk] : ring[k], b = ks[k] ? ring[(k + 1) % N] : ring[k];
    if (dist2d(a, b) < 1e-4f) { a = ring[pk]; b = ring[(k + 1) % N]; }
    Vec3 t = unit2(b - a); Vec3 n = -perpR(t);  // left of a counter-clockwise ring = outward
    Vec3 e = ring[k];
    // the corner holding k runs from s0 (end of arm A's mouth, plusC) to s1 (start of arm B's mouth, minusC)
    size_t s0 = k, s1 = k; float before = 0, after = 0;
    for (size_t q = 0; q < N && ks[(s0 + N - 1) % N]; q++) { size_t p = (s0 + N - 1) % N; before += dist2d(ring[p], ring[s0]); s0 = p; }
    for (size_t q = 0; q < N && ks[s1]; q++) { size_t x = (s1 + 1) % N; after += dist2d(ring[s1], ring[x]); s1 = x; }
    size_t fA = size_t(J.from[s0]) % J.ends.size(), fB = (fA + 1) % J.ends.size();
    // footway of each arm on the side facing this corner (same wayRight rule as the ring's plusC/minusC aprons)
    auto sidePave = [&](size_t ei, bool plus) {
      const End& en = J.ends[ei]; const Chain& c = chains[en.chain];
      Frame f = frameAt(c, roads, en.atStart ? en.trim : c.len - en.trim); const Road& r = roads[f.road];
      bool wayRight = (en.atStart == f.fwd) == plus;
      return (wayRight ? r.paveR : r.paveL) ? r.pave : 0.f; };
    float pA = sidePave(fA, true), pB = sidePave(fB, false);
    // taper from one arm's footway to the other's round the corner, so each join meets its arm row exactly: the outer
    // edge is a straight splay from arm A's footway corner to arm B's, no notch on tight radii
    float u = before + after > 1e-3f ? before / (before + after) : 0.f;
    float pave = pA + (pB - pA) * u;
    {
      auto nAt = [&](size_t i, size_t j) { return -perpR(unit2(ring[j] - ring[i])); };
      Vec3 Pa = ring[s0] + nAt(s0, (s0 + 1) % N) * (kKerbW + pA), Pb = ring[s1] + nAt((s1 + N - 1) % N, s1) * (kKerbW + pB), dl = Pb - Pa;
      float den = n.x * dl.z - n.z * dl.x, s = ((Pa.x - e.x) * dl.z - (Pa.z - e.z) * dl.x) / (std::fabs(den) > 1e-4f ? den : 1e-4f);
      if (std::fabs(den) > 1e-4f && s > 0) pave = std::clamp(s - kKerbW, 0.f, std::max(pA, pB));
    }
    bool kerb = true;  // corner fillets lie outside every carriageway by construction
    int kind = 0;
    for (auto& en : J.ends) if (roads[en.road].bridge && std::fabs(J.y) > 0.3f) kind = 1;
    if (pave > 0) {  // clip against other carriageways as the arm rows do, without quantising the taper
      float ok = 0, top = std::max(pA, pB);
      for (float w = 0.5f; w <= top + 1e-3f; w += 0.5f) { if (cover.covered(e + n * (kKerbW + w + 0.3f), 0.0f)) break; ok = w; }
      pave = ok >= 0.9f ? std::min(pave, ok) : 0.f;
    }
    bool blvd = std::min(roads[J.ends[fA].road].rank, roads[J.ends[fB].road].rank) <= 3;
    EdgeRow row{e, n, pave, kerb, kind, along, 0.f, blvd};
    // The remaining short east footway joins two different tangents.
    if (J.node==abrajSlip.node) row.n=k==s0 ? -abrajSlip.approachNormal : abrajSlip.linkNormal;
    if (J.node==laneFlare.node && (k==6 || k==7))
      row.n=k==6 ? laneFlare.outNormal : laneFlare.inNormal;
    if (gate.atCorner(e)) {
      row.n = marsa_span::across * (marsa_span::lateral(e)>0 ? 1.f : -1.f);
      row.pave = 2.f;
    }
    if (J.boxed()) { row.kind = 2; row.hTop = -.5f; }
    if (J.y > 0 && std::any_of(J.ends.begin(),J.ends.end(),[&](const End& en) {
      return roads[en.road].w->id == lusail::trunkIn;
    })) row.kind = 4;
    if (opening.ok) {
      int64_t idA=roads[J.ends[fA].road].w->id, idB=roads[J.ends[fB].road].w->id;
      if (idA==verge201::kRoad) row.turn=opening.side(idB,true);
      if (idB==verge201::kRoad) row.turn=opening.side(idA,false);
      // At either tangent use the arm's normal, not the first chord of
      // the quadratic. A chord leaves a 1-2 cm step at the back of a stone.
      if (row.turn>=0 && (k==s0 || k==s1)) {
        const End& arm=J.ends[k==s0 ? fA : fB];
        Vec3 tangent;
        Vec3 mouth=endPoint(chains[arm.chain],arm.atStart,arm.trim,&tangent);
        row.n=perpR(tangent)*(k==s0 ? 1.f : -1.f);
        row.e=mouth+row.n*arm.hw;
      }
    }
    for (const End& en : J.ends) {
      int64_t id = roads[en.road].w->id;
      if (id != abraj::safliya && id != abraj::street100) continue;
      row.road = en.road;
      if (n.z < -.5f && e.x < -1600) row.pave = .23f;
      if (n.z > .5f && e.x > -1963 && e.x < -1886) row.pave = .16f;
      break;
    }
    return row;
  }

  // ---------- turn arrows and bumps from tags ----------
  void lanesFromTags() {
    for (int ri = 0; ri < int(roads.size()); ri++) {
      const Road& r = roads[ri]; const Way& w = *r.w;
      for (int dir = 0; dir < 3; dir++) {
        std::string spec = w.get(dir == 0 ? "turn:lanes" : dir == 1 ? "turn:lanes:forward" : "turn:lanes:backward");
        if (spec.empty() || (dir == 0 && !r.one)) continue;
        std::vector<std::string> lanes; size_t p0 = 0;
        while (true) { size_t p = spec.find('|', p0); lanes.push_back(spec.substr(p0, p == std::string::npos ? std::string::npos : p - p0)); if (p == std::string::npos) break; p0 = p + 1; }
        bool back = dir == 2;
        int endNode = node(back ? w.pts.front() : w.pts.back());
        if (nodeBranches[endNode] < 3 && !r.round) continue;
        std::vector<float> ds; if (r.L > 70) ds = {14.f, 48.f}; else if (r.L > 24) ds = {14.f}; else ds = {r.L * 0.5f};
        for (float d : ds) {
          float s = back ? d : r.L - d;
          // frame on the way polyline, forward = travel
          size_t i = 1; while (i + 1 < w.pts.size() && r.cum[i] < s) i++;
          float f = (s - r.cum[i - 1]) / std::max(1e-4f, r.cum[i] - r.cum[i - 1]);
          Vec3 p = lerp(w.pts[i - 1], w.pts[i], std::clamp(f, 0.f, 1.f)); p.y = heightOf(r, s);
          Vec3 t = unit2(w.pts[i] - w.pts[i - 1]); if (back) t = -t;
          Frame fr; fr.t = t; fr.r = perpR(t); fr.g = 0; fr.hw = r.hw; fr.road = ri; fr.fwd = !back;
          if (cover.covered(p, 0.0f) == false) continue;
          int n = int(lanes.size());
          for (int k = 0; k < n; k++) {
            float off;
            if (r.one) off = n == r.lanes ? laneOffset(w, k) : (float(k) - 0.5f * float(n - 1)) * (2 * r.hw / float(n));
            else off = (float(k) + 0.5f) * r.lw;
            if (std::fabs(off) > r.hw) continue;
            fr.p = p + fr.r * off - fr.t * 2.4f;
            arrow(fr, lanes[k], {0.93f, 0.93f, 0.9f}, marks);
          }
        }
      }
    }
  }
  void bumps() {
    for (const Way& w : map.ways) {
      std::string tc = w.get("traffic_calming");
      if (w.pts.size() != 1 || tc.empty() || tc == "table" || tc == "island" || tc == "choker" || tc == "chicane") continue;
      float s = 0; int ci = nearestChain(w.pts[0], s, 6.f); if (ci < 0) continue;
      Frame f = frameAt(chains[ci], roads, s);
      // low yellow and black hump, 7 cm, 0.9 m long, tapered at the gutters
      for (float l = -f.hw + 0.3f; l < f.hw - 0.3f - 1e-3f; l += 0.5f) {
        float l1 = std::min(l + 0.5f, f.hw - 0.3f);
        Color col = (int(std::floor((l + 50) / 0.5f)) & 1) ? Color{0.95f, 0.78f, 0.1f} : Color{0.06f, 0.06f, 0.06f};
        std::vector<std::vector<Vertex>> rows;
        for (int k = 0; k <= 6; k++) {
          float y = -0.45f + 0.15f * k, h = 0.07f * std::sin(kPi * k / 6.f) + 0.002f;
          Vec3 tn = unit(Vec3{0, 1, 0} - f.t * (0.07f * kPi / 0.9f * std::cos(kPi * k / 6.f)));
          rows.push_back({VX(f.p + f.r * l + f.t * y + kUp * h, tn, l, y, col, Paint), VX(f.p + f.r * l1 + f.t * y + kUp * h, tn, l1, y, col, Paint)});
        }
        strip(detail, rows, {1});
      }
      st.bumps++;
    }
  }

  const Road* byId(int64_t id) const {
    for (const Road& r : roads) if (r.w->id == id) return &r;
    return nullptr;
  }

  // The narrow arm shares a single asphalt surface with the street until
  // the blue post. Sample the *drawn* through edge, including its mitres.
  // Its vertices are used unmodified on both sides of the longitudinal join.
  struct SplitRow { Vec3 street, inner, outer, n; float s; };
  std::vector<SplitRow> fork;
  std::vector<std::pair<Vec3,Vec3>> rampEdges;
  float flareStart = -2108, flareEnd = -1978;
  void prepareSplitter() {
    if (!throat) return;
    const Road& entry = *byId(kGewanEntry);
    std::vector<TV> tv;
    for (const Chain& c : chains) if (c.nodeA == forkNode || c.nodeB == forkNode) {
      auto samples = trimmed(c);
      if (c.nodeB == forkNode) std::reverse(samples.begin(),samples.end());
      for (const TV& v : samples) {
        if (roads[v.road].w->id == abraj::safliya) tv.push_back(v);
        if (roads[v.road].w->id == kGewanEntry) {
          Vec3 r = v.r*(v.fwd ? v.hw : -v.hw);
          rampEdges.push_back({v.p-r,v.p+r});
        }
      }
    }
    std::sort(tv.begin(),tv.end(),[](const TV& a, const TV& b){ return a.p.x < b.p.x; });
    auto add = [&](Vec3 e, Vec3 n, float s) {
      Vec3 axis = splitter::at(s,0);
      float y = heightOf(entry,entry.cum[throat]+s);
      // Blend the surveyed shoulder into the parallel section. The toe
      // tilts gently across the flare, with no independent ribbon beneath.
      float f = splitter::smooth((s+30.f)/10.f);
      Vec3 outer = lerp(e+n*abraj::flare(e.x),axis+splitter::normal*splitter::half,f);
      outer.y = e.y+(y-e.y)*splitter::smooth((s+55.f)/35.f);
      Vec3 inner = splitter::at(s,splitter::innerOffset(s));
      inner.y = y;
      fork.push_back({e,inner,outer,n,s});
    };
    for (const TV& v : tv) {
      Vec3 n = v.fwd ? v.r : -v.r;
      Vec3 e = v.p + n*v.hw;
      float s = splitter::station(e);
      if (!fork.empty() && std::abs(fork.back().s-s) < .001f) continue;
      if (v.p.x <= -2108) { fork.clear(); flareStart = v.p.x; }
      if (!fork.empty()) {
        SplitRow prev = fork.back();
        for (float cut : {splitter::cap,splitter::station(splitter::blue),-splitter::taper,0.f}) {
          if (cut <= prev.s || cut >= s) continue;
          float t = (cut-prev.s)/(s-prev.s);
          add(lerp(prev.street,e,t),unit2(lerp(prev.n,n,t)),cut);
        }
      }
      add(e,n,s);
      if (s >= 0) { flareEnd = v.p.x; break; }
    }
  }

  void emitSplitter(bool draw) {
    if (fork.size() < 2) return;
    if (!draw) for (size_t i = 1; i < rampEdges.size(); ++i) {
      auto [a,b] = rampEdges[i-1];
      auto [c,d] = rampEdges[i];
      cover.addPoly({a,b,d,c},(a.y+c.y)*.5f);
    }
    const Road& street = *byId(abraj::safliya);
    const int ri = int(&street-roads.data());
    std::vector<EdgeRow> promenade, kerb;
    std::vector<std::vector<Vertex>> island;
    std::vector<Vec3> rail, normals;
    std::vector<float> arc;
    const Color dark{.23f,.22f,.22f}, pink{.64f,.56f,.54f}, stone{.78f,.75f,.70f};
    for (size_t i = 0; i < fork.size(); ++i) {
      const auto& [l,r,e,n,s] = fork[i];
      if (i && s <= 0) {
        const auto& prev = fork[i-1];
        bool split = prev.s >= splitter::cap;
        Vec3 a = split ? prev.inner : prev.street, b = split ? r : l;
        if (!draw) cover.addPoly({a,prev.outer,e,b},(a.y+b.y+e.y+prev.outer.y)*.25f);
        else for (Sink* sink : {&detail,&far}) {
          Mesh& m = sink->at(a);
          uint32_t j = uint32_t(m.v.size());
          Vec3 up = unit(cross(prev.outer-a,b-a));
          if (up.y < .5f) up = kUp;
          auto point = [&](Vec3 q) {
            return V(m,q,up,q.x*.25f,q.z*.25f,asphaltTint(q.x,q.z,.79f),Asphalt);
          };
          for (Vec3 q : {a,prev.outer,e,b}) point(q);
          if (s == splitter::cap) {
            // Include the foot of the nose in the last full-width row. The
            // ramp side is level across the lane while the street rises.
            auto toe = point(r);
            T(m,j,j+1,j+2); T(m,j,j+2,toe); T(m,j,toe,j+3);
          } else Q(m,j,j+1,j+2,j+3);
        }
      }
      if (!draw) continue;
      if (s <= 0) {
        Vec3 out = i == 0 ? n : s == 0 ? splitter::normal : perpR(unit2(fork[i+1].outer-fork[i-1].outer));
        float pave = 2.f + (splitter::walk(e.x)-2.f)*splitter::smooth((s+17.f)/17.f);
        promenade.push_back({e,out,pave,true,0,s,0});
        promenade.back().road = ri;
        Vec3 p = e+out*(pave+.07f)+kUp*(.124f+.015f*pave);
        if (i == 0) for (float x = -2132; x < p.x-1.f; x += 3) {
          Vec3 q = abraj::lineAt(*street.w,x,street.hw+2.07f)+kUp*.154f;
          arc.push_back(rail.empty() ? 0.f : arc.back()+dist2d(q,rail.back()));
          rail.push_back(q); normals.push_back(n);
        }
        arc.push_back(rail.empty() ? 0.f : arc.back()+dist2d(p,rail.back()));
        rail.push_back(p); normals.push_back(out);
      }
      if (s < splitter::cap) continue;
      if (s >= 0) {
        kerb.push_back({l,n,.16f,true,0,s,0});
        kerb.back().road = ri;
      }
      if (s > 0) continue;
      // The kerbs face opposite ways. The paving between them widens to
      // the cream wall and leaves a continuous channel on each side.
      auto v = [](Vec3 p, Vec3 normal, Color col, Material mat = Stone) {
        return VX(p,normal,p.x*.5f,p.z*.5f,col,mat);
      };
      Vec3 a = l+n*.015f+kUp*kKerbH, b = l+n*kKerbW+kUp*.124f;
      Vec3 c = r-splitter::normal*kKerbW+kUp*.124f, d = r-splitter::normal*.015f+kUp*kKerbH;
      // Keep the street-side lip low. Bank the last part of the pavers up
      // to the rail support, then meet the ramp walk at its actual crossfall.
      Vec3 low = b+n*.16f+kUp*(.015f*.16f);
      float u = splitter::smooth(1.f+s/splitter::taper);
      Vec3 seat = lerp(lerp(low,c,.48f),splitter::at(s,-splitter::wall(r.x)-.16f),u);
      seat.y = c.y + u*.015f*splitter::walk(r.x);
      Vec3 back = seat+splitter::normal*(.32f*u);
      Vec3 bank = unit(cross(seat-low,splitter::tangent));
      island.push_back({v(l,-n,dark),v(a,-n,dark),v(a,kUp,dark),v(b,kUp,dark),
                        v(b,kUp,pink,Pavers),v(low,kUp,pink,Pavers),v(low,bank,pink,Pavers),v(seat,bank,pink,Pavers),
                        v(seat,kUp,pink,Pavers),v(back,kUp,pink,Pavers),v(c,kUp,pink,Pavers),
                        v(c,kUp,stone),v(d,kUp,stone),v(d,splitter::normal,stone),v(r,splitter::normal,stone)});
      if (s == 0) {
        Mesh& m = detail.at(low);
        uint32_t j = uint32_t(m.v.size());
        for (Vec3 p : {low,seat,Vec3{seat.x,l.y,seat.z},Vec3{low.x,l.y,low.z}})
          m.v.push_back(v(p,splitter::tangent,pink,Pavers));
        Q(m,j,j+1,j+2,j+3);
      }
      if (s == splitter::cap) {
        Mesh& m = detail.at(l);
        uint32_t j = uint32_t(m.v.size());
        for (Vec3 p : {l,a,b,low,seat,c,d,r}) m.v.push_back(v(p,-splitter::tangent,dark));
        for (uint32_t k = 1; k < 7; ++k) T(m,j,j+k,j+k+1);
      }
    }
    if (!draw) return;
    edgeStrip(promenade,false);
    edgeStrip(kerb,false);
    strip(detail,island,{1,0,1,0,1,0,1,0,1,1,0,1,0,1});
    ironFence(rail,normals,arc,0,1.04f,false);
    safliyaRail(rail.front(),normals.front());
  }
  // Seaward promenade rail upstream of the throat rail (Q_12736..Q_12750, docs/SafliyaRail.md). Frame F of way
  // 618291767: 42 m from just before the board, held at d 8.5 behind board, arch foot and booth, then eased onto the
  // first post at x -2132. Same iron and pavement height; one contact face per span. Fails closed off the surveyed map.
  void safliyaRail(Vec3 join, Vec3 joinN) {
    const abrajapron::Frame F = abrajapron::frame(map);
    float sE, dE;
    if (!F.ok || std::fabs(join.x+2132.f) > .01f) return;
    F.local(join,sE,dE);
    constexpr float kStart = -27.5f, kBack = 8.5f, kHold = 1.6f;
    if (sE < 10.f || sE > 20.f) return;
    const int n = int(std::ceil(sE-kStart));
    std::vector<Vec3> base, nn;
    std::vector<float> arc;
    for (int i = 0; i <= n; ++i) {
      const float s = kStart+(sE-kStart)*i/n, d = kBack+(dE-kBack)*splitter::smooth((s-kHold)/(sE-kHold));
      Vec3 p = i == n ? join : F.at(s,d);
      if (i < n) p.y = abraj::bed(p.x)+.154f;
      arc.push_back(base.empty() ? 0.f : arc.back()+dist2d(p,base.back()));
      base.push_back(p);
    }
    for (size_t i = 0; i < base.size(); ++i)
      nn.push_back(i+1 == base.size() ? joinN : perpR(unit2(base[i+1]-base[i ? i-1 : 0])));
    for (float& a : arc) a -= arc.back();
    ironFence(base,nn,arc,0,1.04f,false,true);
    for (size_t i = 1; i < base.size(); ++i) faces.add(base[i-1]+kUp*1.04f,base[i]+kUp*1.04f,base[i-1].y,base[i].y);
  }

  // On the left, join the slip to Al Safliya under the white hatching.
  // The seaward fork on the right has its own kerbs and surveyed cross-sections.
  void entranceAprons(bool draw) {
    const Road *a = byId(abraj::safliya), *b = byId(abraj::slip);
    if (throat) emitSplitter(draw);
    if (!a || !b) return;
    auto panel = [&](Vec3 l, Vec3 r, Vec3 nextL, Vec3 nextR) {
      if (!draw) {
        cover.addPoly({l,r,nextR,nextL}, (l.y+r.y+nextL.y+nextR.y)*.25f);
        return;
      }
      Mesh& m = detail.at(l);
      uint32_t base = uint32_t(m.v.size());
      for (Vec3 p : {l,r,nextR,nextL}) {
        p.y -= .007f;
        V(m,p,kUp,p.x*.25f,p.z*.25f,asphaltTint(p.x,p.z,.91f),Asphalt);
      }
      Q(m,base,base+1,base+2,base+3);
    };
    auto left = [&](float x) { return abraj::lineAt(*b->w,x, b->hw-.12f); };
    auto right = [&](float x) { return abraj::lineAt(*a->w,x,-a->hw+.12f); };
    for (float x = -2048; x < -1920; x += 2)
      panel(left(x),right(x),left(x+2),right(x+2));
  }

  // Wrap the raised asphalt back to the neighbouring kerb, ramp wall or land.
  // Landscape owns the plants. These are only the continuous beds under them.
  void entranceEdges() {
    const Road *a = byId(abraj::safliya), *b = byId(abraj::slip), *c = byId(abraj::street100);
    const Road *main = byId(abraj::inbound), *tunnel = byId(abraj::eastTrench);
    const Road *ramp = byId(kGewanEntry), *branch = byId(abraj::slipStart);
    if (!a || !b || !c || !main || !tunnel || !ramp || !branch) return;
    auto band = [&](float x0, float x1, Material mat, auto edges) {
      std::vector<std::vector<Vertex>> rows;
      int count = int(std::ceil((x1-x0)/2.5f));
      for (int j = 0; j <= count; ++j) {
        const float x = x0+(x1-x0)*j/count;
        auto [l,r] = edges(x);
        if (r.z < l.z+.08f) continue;
        Vec3 n = unit(cross(r-l,Vec3{1,0,0}));
        Color tint = mat == Grass ? Color{.34f,.46f,.16f} : Color{.65f,.55f,.53f};
        auto v = [&](Vec3 p) { return VX(p,n,p.x*.45f,p.z*.45f,tint,mat); };
        rows.push_back({v(l),v(r)});
      }
      strip(detail,rows,{1});
    };
    // Paved splitter before the hatching. It narrows to a dropped kerb.
    band(-2138,-2048,Pavers,[&](float x) {
      const Road& slip = x < b->w->pts.front().x ? *branch : *b;
      auto l = abraj::lineAt(*slip.w,x,slip.hw+.18f), r = abraj::lineAt(*a->w,x,-a->hw-.18f);
      float h = .115f * std::clamp((-2048-x)/1.2f,0.f,1.f);
      return std::pair{l+kUp*h,r+kUp*h};
    });
    band(-2080,-1597,Grass,[&](float x) {
      const Road& m = x < main->w->pts.back().x ? *main : *tunnel;
      auto l = abraj::lineAt(*m.w,x,m.hw+1.57f);
      auto r = abraj::medianEdge(*b->w,*c->w,x,.38f);
      return std::pair{l+kUp*.135f,r+kUp*.115f};
    });
    // The centre pair shares the crest. Carry its planted island across the
    // grade change and stop before the two separate cuts in Terrain.
    const Road *west = byId(abraj::outbound), *westCut = byId(abraj::westTrench);
    if (west && westCut) {
      Way opposite;
      for (const Road* r : {west,westCut})
        opposite.pts.insert(opposite.pts.end(),r->w->pts.rbegin(),r->w->pts.rend());
      band(-2086,-1552,Grass,[&](float x) {
        const Road& m = x < main->w->pts.back().x ? *main : *tunnel;
        auto l = abraj::lineAt(opposite,x,west->hw+1.62f);
        auto r = abraj::lineAt(*m.w,x,-m.hw-1.62f);
        return std::pair{l+kUp*.13f,r+kUp*.13f};
      });
    }
    // Grass climbs towards the Gewan retaining wall. Beyond its abutment
    // the video shows a paved promenade with black ironwork instead.
    band(splitter::land.x,-1886,Grass,[&](float x) {
      const Way& side = x < -1892.37f ? *a->w : *c->w;
      auto l = abraj::lineAt(side,x,abraj::seawardEdge(side.id,x)+.34f);
      auto r = abraj::lineAt(*ramp->w,x,-splitter::wall(x)-.10f);
      return std::pair{l+kUp*.11f,r+kUp*(.11f+std::max(.0f,r.z-l.z)*.074f)};
    });
    // The UDC forecourt opens on the right. Leave both driveway mouths free.
    auto verge = [&](float x0, float x1, float width) {
      band(x0,x1,Grass,[&](float x) {
        Vec3 p = abraj::lineAt(*c->w,x,c->hw+.33f)+kUp*.114f;
        Vec3 q = p+Vec3{0,0,width};
        q.y = width > 3 ? -.08f : p.y-.08f;
        return std::pair{p,q};
      });
    };
    verge(-1718,-1687,6.f);
    verge(-1669,-1573,1.6f);
    auto rail = [&](const Road& r, float x0, float x1) {
      std::vector<Vec3> base, nn;
      std::vector<float> arc;
      int count = int(std::ceil((x1-x0)/3));
      for (int i = 0; i <= count; ++i) {
        float x = x0+(x1-x0)*i/count;
        auto p = abraj::lineAt(*r.w,x,r.hw+2.f);
        p.y += .145f;
        Vec3 t = unit2(abraj::lineAt(*r.w,x+1,0)-abraj::lineAt(*r.w,x,0));
        arc.push_back(i ? arc.back()+dist2d(p,base.back()) : 0.f);
        base.push_back(p); nn.push_back(perpR(t));
      }
      ironFence(base,nn,arc,0,1.04f,false);
    };
    if (!throat) rail(*a,-2132,-1987);
    rail(*c,-1880,-1736);

    // Low concrete wall with two pale rails alongside the cut, Q_12880.
    std::vector<std::vector<Vertex>> wall;
    std::array<std::vector<std::vector<Vertex>>,2> rails;
    Color limestone{.79f,.76f,.71f}, white{.88f,.87f,.84f};
    for (int i = 0; i <= 52; ++i) {
      float x = -1598+2.85f*i;
      Vec3 foot = abraj::lineAt(*c->w,x,-c->hw-1.32f);
      Vec3 t = unit2(abraj::lineAt(*c->w,x+1,0)-abraj::lineAt(*c->w,x-1,0)), n = perpR(t);
      Vec3 p = foot+kUp*.68f;
      wall.push_back({VX(foot+n*.19f,n,x,0,limestone,Concrete),VX(p+n*.10f,n,x,.68f,limestone,Concrete),
                      VX(p+n*.10f,kUp,x,0,limestone,Concrete),VX(p-n*.10f,kUp,x,.2f,limestone,Concrete),
                      VX(p-n*.10f,-n,x,.68f,limestone,Concrete),VX(foot-n*.10f-kUp*.25f,-n,x,0,limestone,Concrete)});
      box(detail.at(p),p+kUp*.17f,n,t,{.023f,.18f,.023f},white,Metal);
      for (int k = 0; k < 2; ++k) {
        Vec3 q = p+kUp*(.15f+.19f*k);
        rails[k].push_back({VX(q-kUp*.022f,n,x,0,white,Metal),VX(q+kUp*.022f,n,x,1,white,Metal)});
      }
    }
    strip(detail,wall,{1,0,1,0,1},false,{faces,0});
    for (const auto& tube : rails) strip(detail,tube,{1});

    // Seat the two Landmarks portals on the new datum. Only the feet get
    // plinths. The centre of each arch and the cable span remain open.
    if (const Road* deck = byId(kGewanDeck)) {
      for (float s : {kGewanPylonS[0]-10, kGewanPylonS[1]+16}) {
        auto it = std::upper_bound(deck->cum.begin(),deck->cum.end(),s);
        if (it == deck->cum.end()) continue;
        size_t i = size_t(it-deck->cum.begin());
        Vec3 t = unit2(deck->w->pts[i]-deck->w->pts[i-1]), n = perpR(t);
        Vec3 p = deck->w->pts[i-1]+t*(s-deck->cum[i-1]);
        float top = heightOf(*deck,s)-7.9f;
        for (float sign : {-1.f,1.f}) {
          Vec3 foot = p+n*(5.48f*sign);
          box(detail.at(foot),foot+kUp*((top-2)*.5f),n,t,{2.02f,(top+2)*.5f,2.26f},{.63f,.49f,.36f},Stone);
        }
      }
    }
  }

  // Q_12772 and Q_12840. Longitudinally stretched white PEARL stencils,
  // followed by straight-ahead arrows. The survey has no text on the shoulder.
  void pearlStencil(const Way& w, float x, float lateral, const EntranceSurface& surface) {
    Vec3 base = abraj::lineAt(w,x,lateral);
    Vec3 t = unit2(abraj::lineAt(w,x+1,lateral)-base), r = perpR(t);
    const Color white{.90f,.89f,.87f};
    auto point = [&](float u, float v) { return surface.lift(base+r*u+t*v); };
    auto stroke = [&](float x0, float y0, float x1, float y1, float width) {
      Vec3 dir = unit2(r*(x1-x0)+t*(y1-y0)), n = perpR(dir)*(width*.5f);
      Vec3 a = point(x0,y0), b = point(x1,y1);
      flatPoly(marks.at(base),{a-n,a+n,b+n,b-n},kUp,white,RoadMark);
    };
    for (int k = 0; k < 5; ++k) {
      const float l = -1.02f + .425f*k, h = l+.31f, m = (l+h)*.5f;
      if (k != 2) stroke(l,0,l,3.1f,.074f);
      if (k == 0 || k == 3) { // P, R
        stroke(l,3,h-.08f,3,.21f); stroke(h-.08f,3,h,2.74f,.085f);
        stroke(h,2.74f,h,1.85f,.074f); stroke(h,1.85f,h-.08f,1.58f,.085f);
        stroke(h-.08f,1.58f,l,1.58f,.21f);
        if (k == 3) stroke(m,1.58f,h,0,.074f);
      } else if (k == 2) {
        stroke(l,0,m,3.1f,.074f); stroke(m,3.1f,h,0,.074f);
        stroke(l+.05f,1,h-.05f,1,.21f);
      } else {
        stroke(l,.11f,h,.11f,.22f);
        if (k == 1) { stroke(l,3,h,3,.22f); stroke(l,1.58f,h-.05f,1.58f,.21f); }
      }
    }
    stroke(0,4.1f,0,7.4f,.18f);
    flatPoly(marks.at(base),{point(-.39f,7.3f),point(.39f,7.3f),point(0,9.1f)},kUp,white,RoadMark);
    ++st.arrows;
  }

  void entrancePaint() {
    const Road *a = byId(abraj::safliya), *b = byId(abraj::slip), *c = byId(abraj::street100);
    if (!a || !b || !c) return;
    EntranceSurface surface(detail);
    const Color white{.91f,.90f,.88f}, yellow{.97f,.76f,.19f};
    auto stroke = [&](Vec3 p, Vec3 q, float width, Color color) {
      Vec3 r = perpR(unit2(q-p))*(.5f*width);
      Mesh& m = marks.at(p);
      uint32_t j = uint32_t(m.v.size());
      for (Vec3 v : {p-r,p+r,q+r,q-r}) V(m,surface.lift(v),kUp,v.x,v.z,color,RoadMark);
      Q(m,j,j+1,j+2,j+3);
    };
    // A single curve for each border, including the stretch over the trimmed
    // junction polygon. After the merge the right border becomes a broken line.
    auto trace = [&](float x0, float x1, float width, auto line) {
      std::vector<std::vector<Vertex>> rows;
      int count = int(std::ceil((x1-x0)/2.5f));
      for (int i = 0; i <= count; ++i) {
        float x = x0 + (x1-x0)*i/count;
        Vec3 p = line(x), n = perpR(unit2(line(x+.4f)-line(x-.4f)))*(.5f*width);
        rows.push_back({VX(surface.lift(p-n),kUp,0,x,white,RoadMark),VX(surface.lift(p+n),kUp,1,x,white,RoadMark)});
      }
      strip(marks,rows,{1});
    };
    auto through = [&](float x, float off) {
      float t = std::clamp((x+1936.f)/44.f,0.f,1.f);
      float shift = 1.65f*t*t*(3-2*t);
      return x < -1892.37f ? abraj::lineAt(*a->w,x,off-1.65f+shift) : abraj::lineAt(*c->w,x,off);
    };
    auto rightLine = [&](float x) { return through(x,-1.65f); };
    auto leftLine = [&](float x) {
      float w = 1.15f * std::clamp((-1936.f-x)/32.f,0.f,1.f);
      return through(x,-1.65f-w);
    };
    trace(-2136,-1936,.15f,rightLine);
    trace(-2048,-1936,.15f,leftLine);
    for (float x = -2047; x < -1946; x += 2.f) {
      Vec3 l = leftLine(x), r = rightLine(x), tip = (leftLine(x-.55f)+rightLine(x-.55f))*.5f;
      stroke(l,tip,.15f,white); stroke(tip,r,.15f,white);
      ++st.chevrons;
    }
    // The outside edge of the slip sweeps into the left kerb of Street 100.
    auto median = [&](float x) { return abraj::medianEdge(*b->w,*c->w,x,-abraj::setback); };
    trace(-2087,-1446,.15f,median);
    for (float x = -1934; x < -1449; x += 9.8f)
      stroke(rightLine(x),rightLine(x+1.96f),.12f,white);
    // Small flush reflectors follow the new asphalt seam. They are distinct
    // from the wide dashed white paint between the two running lanes.
    for (float x = -2136; x < -1446; x += .65f) {
      Vec3 p = through(x,1.65f);
      Vec3 t = unit2(through(x+.1f,1.65f)-p), r = perpR(t)*.043f;
      Vec3 v = surface.lift(p,.009f), d = t*.036f;
      Mesh& m = decals.at(v); uint32_t j = uint32_t(m.v.size());
      for (Vec3 pt : {v-r-d,v+r-d,v+r+d,v-r+d}) V(m,pt,kUp,0,0,{.76f,.75f,.71f},Metal);
      Q(m,j,j+1,j+2,j+3);
    }
    pearlStencil(*a->w,-2123,-1.65f,surface);
    pearlStencil(*a->w,-2035,-1.65f,surface);
    for (float offset : {-3.3f,0.f}) pearlStencil(*c->w,-1737,offset,surface);
    // The triangles across the running lanes just before the roundabout,
    // Q_12902. The third lane is still opening to the right.
    for (int i = 0; i < 10; ++i) {
      float z = -4.9f + .65f*i;
      flatPoly(marks.at(rightLine(-1480)),{surface.lift(through(-1479,z)),surface.lift(through(-1479,z+.62f)),
                surface.lift(through(-1482.5f,z+.31f))},kUp,white,RoadMark);
    }
    if (throat) {
      // The yellow box is between the two kerbs before the guardrails.
      // The white merge hatching and both stud seams stay on the through road.
      const Road& entry = *byId(kGewanEntry);
      for (float s = -16.f; s < -5.f; s += 2.f) {
        Vec3 l = splitter::at(s,splitter::innerOffset(s)+.15f), r = splitter::at(s+2.4f,splitter::half-.43f);
        l.y = heightOf(entry,entry.cum[throat]+s);
        r.y = heightOf(entry,entry.cum[throat]+s+2.4f);
        stroke(l,r,.12f,yellow);
      }
      // Use the swept edge of the actual triangles, including the bends.
      // A per-segment normal leaves gaps and corners floating above grade.
      std::vector<std::vector<Vertex>> line;
      auto border = [&](Vec3 e, Vec3 n) {
        Vec3 l = surface.lift(e-n*.42f), r = surface.lift(e-n*.30f);
        line.push_back({VX(l,kUp,0,l.x,yellow,RoadMark),VX(r,kUp,1,r.x,yellow,RoadMark)});
      };
      for (const auto& row : fork)
        if (row.s >= -splitter::taper && row.s < 0) border(row.outer,splitter::normal);
      for (auto [l,r] : rampEdges) border(r,unit2(r-l));
      strip(marks,line,{1});
    }
  }

  // Street 201 start (k1, q290): two old repairs, flush utility covers and faint tyre streaks where the drive begins.
  void startSite() {
    float s = 0; int ci = nearestChain({-382.65f, 0, -770.f}, s, 6.f); if (ci < 0) return;
    const Chain& c = chains[ci];
    float dir = frameAt(c, roads, s).t.z < 0 ? 1.f : -1.f;  // towards the crossing (north, z falling)
    auto at = [&](float ds, bool& ok) { float ss = s + dir * ds; ok = ss > c.trimA + 1 && ss < c.len - c.trimB - 1;
      Frame f = frameAt(c, roads, ss); if (dir < 0) { f.t = -f.t; f.r = -f.r; f.g = -f.g; } return f; };
    struct Patch { float ds, x, w, l, k, skew; };
    for (Patch p : {Patch{7.f, 1.1f, 1.3f, 2.4f, 0.83f, 0.1f}, Patch{19.f, -1.3f, 1.6f, 3.3f, 1.12f, -0.06f}}) {
      bool ok; Frame f = at(p.ds, ok); if (!ok) continue;
      Vec3 n = unit(cross(f.r, Vec3{f.t.x, f.g, f.t.z})), fw{f.t.x, f.g, f.t.z};
      Mesh& m = decals.at(f.p); uint32_t b = uint32_t(m.v.size());
      for (auto q : std::initializer_list<std::array<float, 2>>{{-p.w / 2, -p.l / 2}, {p.w / 2, -p.l / 2 + p.skew}, {p.w / 2, p.l / 2 + p.skew}, {-p.w / 2, p.l / 2}}) {
        Vec3 v = f.p + f.r * (p.x + q[0]) + fw * q[1] + n * (kDecalY * 0.6f); V(m, v, n, v.x * 0.25f, v.z * 0.25f, asphaltTint(v.x, v.z, p.k), Asphalt); }
      Q(m, b, b + 1, b + 2, b + 3);
    }
    struct Cover2 { float ds, x, w, l; };
    for (Cover2 q : {Cover2{11.f, 1.75f, 0.62f, 0.62f}, Cover2{24.f, -0.85f, 0.5f, 0.9f}, Cover2{31.f, 2.4f, 0.35f, 0.35f}}) {
      bool ok; Frame f = at(q.ds, ok); if (!ok) continue;
      float x0 = q.x - q.w / 2, x1 = q.x + q.w / 2, y0 = -q.l / 2, y1 = q.l / 2;
      decalPoly(f, {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}, {0.16f, 0.155f, 0.15f}, Metal, decals, kDecalY);
      decalPoly(f, {{x0 + 0.05f, y0 + 0.05f}, {x1 - 0.05f, y0 + 0.05f}, {x1 - 0.05f, y1 - 0.05f}, {x0 + 0.05f, y1 - 0.05f}}, {0.3f, 0.29f, 0.27f}, Metal, decals, kDecalY + 0.002f);
    }
    for (float x : {0.8f, 2.35f}) {  // tyre polish in the approach lane wheel paths
      bool ok; Frame f = at(9.f, ok); if (!ok) continue;
      decalPoly(f, {{x - 0.13f, -6.f}, {x + 0.13f, -6.f}, {x + 0.1f, 6.f}, {x - 0.1f, 6.f}}, asphaltTint(f.p.x, f.p.z, 0.8f), Asphalt, decals, kDecalY * 0.8f);
    }
  }

  // LOD handoff. The renderer keeps an instance while the 3D distance from the eye to its bounds centre lies in
  // [nearD, farD). Detail (120 m) and far (480 m) chunks have different bounds centres, so a fixed pair of ranges leaves
  // holes where a far chunk centre is still inside its nearD while the detail chunk centre is already past its farD
  // (Ras Saihan bridge at 1075 m, docs/RoadSpan.md). Each detail chunk keeps its surface until every far chunk that
  // overlaps it is certainly drawn: farD = far nearD + max |detail centre - far centre| (triangle inequality).
  struct Box { Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    void add(Vec3 p) { lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)}; hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)}; }
    Vec3 centre() const { return (lo + hi) * 0.5f; }
    bool overlapsXZ(const Box& b, float m) const { return lo.x <= b.hi.x + m && b.lo.x <= hi.x + m && lo.z <= b.hi.z + m && b.lo.z <= hi.z + m; } };
  static Box worldBox(const Mesh& m) {  // used vertices only, as finish() uploads them
    Box b; std::vector<char> used(m.v.size(), 0); for (uint32_t id : m.i) used[id] = 1;
    for (size_t j = 0; j < m.v.size(); j++) if (used[j]) b.add(m.v[j].p);
    return b;
  }
  std::map<std::pair<int, int>, float> handoff() const {
    std::vector<Box> farBoxes; for (const auto& [k, m] : far.chunks) if (!m.i.empty()) farBoxes.push_back(worldBox(m));
    std::map<std::pair<int, int>, float> farD;
    for (const auto& [k, m] : detail.chunks) {
      if (m.i.empty()) continue;
      Box d = worldBox(m); float reach = 0;
      for (const Box& f : farBoxes) if (d.overlapsXZ(f, 1.f)) reach = std::max(reach, length(d.centre() - f.centre()));
      farD[k] = std::max(detail.farD, far.nearD + reach + 2.f);
    }
    return farD;
  }

  // Street 201 from the first drive to the zigzags of the first zebra (Street201Paint.hpp). Same white, lift and
  // ribbon U as lineAlong, so the drape seats it and the mark wear treats it as a narrow line.
  void paintStreet201() {
    const Color W{0.93f, 0.93f, 0.90f};
    for (const auto& mk : street201.marks()) {
      std::vector<std::vector<Vertex>> rows;
      for (size_t k = 0; k < mk.rows.size(); k++)
        rows.push_back({VX(mk.rows[k][0] + kUp * kMarkY, kUp, 0, mk.v[k], W, RoadMark), VX(mk.rows[k][1] + kUp * kMarkY, kUp, 1, mk.v[k], W, RoadMark)});
      strip(marks, rows, {1});
    }
  }
  // Seat every painted mark on the asphalt actually emitted under it (docs/RoadPaint.md): crown, junction pads,
  // vertical curves and deck ramps are not in the chain frame the paint was laid out in.
  void drapePaint() {
    auto t0 = std::chrono::steady_clock::now();
    roadpaint::Surface s;
    for (Sink* sk : {&marks, &decals}) for (const auto& [k, m] : sk->chunks) s.wantMesh(m, RoadMark);
    for (const auto& [k, m] : detail.chunks) s.addMesh(m, Asphalt);
    for (const auto& [k, m] : malazKerbs.chunks) s.addMesh(m, Asphalt);
    for (const auto& [k, m] : avenueNear.chunks) s.addMesh(m, Asphalt);
    s.finish();
    double buildMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    roadpaint::Stats ps;
    for (Sink* sk : {&marks, &decals}) for (auto& [k, m] : sk->chunks) roadpaint::drape(m, s, RoadMark, kMarkY, 0.003f, 0.02f, ps);
    char b[240];
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::snprintf(b, sizeof b, "road paint (%.0f ms, index %.0f): %zu triangles seated, %zu splits adding %zu vertices, %zu vertices moved (largest %.3f m), %zu off the asphalt, %zu levelled across steps",
                  ms, buildMs, ps.triangles, ps.split, ps.added, ps.moved, ps.worstShift, ps.orphans, ps.levelled);
    st.notes.push_back(b);
  }

  void finish(Scene& scene) {
    const auto detailFar = handoff();
    auto out = [&](Sink& sk, size_t& bytes) {
      for (auto& [k, m] : sk.chunks) {
        if (m.i.empty()) continue;
        float farD = sk.farD;
        if (&sk == &detail) if (auto it = detailFar.find(k); it != detailFar.end()) farD = it->second;
        // Ear clipping removes collinear arm vertices, and collapsed pavement
        // strips leave unreferenced rows. Keep the rendered triangles exactly
        // as they are without uploading those unused vertices.
        std::vector<uint32_t> index(m.v.size(),0);
        for (uint32_t id : m.i) index[id] = 1;
        // Compact complete, bit-identical chunk-local vertices only. A flat
        // table avoids per-vertex allocations. Collisions compare all 48
        // bytes, so seams, normals and UV splits survive in triangle order.
        Vec3 c{(k.first + 0.5f) * sk.size, 0, (k.second + 0.5f) * sk.size};
        std::vector<uint32_t> slots(std::bit_ceil(2*m.v.size()),UINT32_MAX);
        size_t mask = slots.size()-1;
        uint32_t used = 0;
        for (size_t j = 0; j < index.size(); ++j) if (index[j]) {
          Vertex v = m.v[j];
          v.p -= c;
          std::string_view key(reinterpret_cast<const char*>(&v),sizeof v);
          size_t slot = std::hash<std::string_view>{}(key) & mask;
          while (slots[slot] != UINT32_MAX && std::memcmp(&m.v[slots[slot]],&v,sizeof v))
            slot = (slot+1) & mask;
          if (slots[slot] == UINT32_MAX) {
            slots[slot] = used;
            m.v[used++] = v;
          }
          index[j] = slots[slot];
        }
        m.v.resize(used);
        for (auto& id : m.i) id = index[id];
        m.v.shrink_to_fit(); m.i.shrink_to_fit();
        st.vertices += m.v.size(); st.triangles += m.i.size() / 3;
        size_t b = m.v.size() * sizeof(Vertex) + m.i.size() * 4; bytes += b; st.bytes += b;
        uint32_t id = scene.add(std::move(m));
        Instance in; in.mesh = id; in.p = c; in.nearD = sk.nearD; in.farD = farD;
        scene.objects.push_back(in); st.meshes++; st.instances++;
      }
      sk.chunks.clear();
    };
    if (!goreLog.empty()) { std::string s = "merge gores (way pair, edge m):"; for (auto& [k, m] : goreLog) if (m >= 15) s += " " + std::to_string(k.first) + "|" + std::to_string(k.second) + " " + std::to_string(int(m)); st.notes.push_back(s); }
    medinaclear::clear(*this);
    medinabox::paint(*this);
    medinabars::prepare(*this);
    paintStreet201();
    drapePaint();
    medinabars::paint(*this);
    size_t dec = 0;
    out(avenueNear,st.bytesSurface);
    out(avenueFar,st.bytesFar);
    out(avenueGround,st.bytesSurface);
    out(malazKerbs,st.bytesSurface);
    // Corso Venezia canal bridge piers and iron bays: two shared meshes, one instance per placement.
    auto place = [&](Mesh m, const std::vector<veneziarail::Place>& ps, float farD, bool bay) {
      if (ps.empty()) return;
      size_t b = m.v.size() * sizeof(Vertex) + m.i.size() * 4; st.bytes += b; st.bytesSurface += b;
      st.vertices += m.v.size(); st.triangles += m.i.size() / 3;
      uint32_t id = scene.add(std::move(m)); st.meshes++;
      for (const auto& p : ps) {
        Instance in; in.mesh = id; in.p = p.p; in.yaw = p.yaw; in.pitch = p.pitch; in.farD = farD;
        if (bay) in.scale = {1, 1, p.len / veneziarail::kBay};
        scene.objects.push_back(in); st.instances++;
      }
    };
    place(veneziarail::pierMesh(), venPiers, veneziarail::kPierFar, false);
    place(veneziarail::bayMesh(), venBays, veneziarail::kBayFar, true);
    if (!canalPiers.crowns.empty()) place(CanalPiers::crown(),canalPiers.crowns,kDetailFar,false);
    out(detail, st.bytesSurface); out(marks, st.bytesMarkings); out(decals, dec); st.bytesMarkings += dec; out(far, st.bytesFar);
  }

  void run(Scene& scene) {
    faces.out = &scene.barriers;
    collectRoads();
    buildChains();
    groupRoundabouts();
    buildCover();
    buildJunctions();
    prepareSplitter();
    headPrepare();
    findCrossings();
    eastPaint.setup(*this);
    slipParapet.fit(*this);
    for (int ci = 0; ci < int(chains.size()); ci++)
      if (!regisDrive || keepOutsideDrive(ci)) emitChain(ci);
    if (regisDrive) {
      span.in.east={}; // the east joins our first section
      emitRegis();
    }
    if (gate.active()) span.in.west={}; // one floor goes right to the west deck joint
    span.build(detail,far,faces);
    rasSaihan();
    headEmit();
    emitJunctions();
    sevillaIsland.emit(*this);  // after every chain and junction surface is in the detail sink
    abrajSlip.emit(*this);
    slipReturns.emit(*this);
    quartier.emit(detail,far);
    if (opening.ok && !opening.emit(detail.at(opening.origin),grade))
      st.notes.push_back("driveway turf 771916793 and 771916794 not built: an edge row is short, the verge there left open");
    if (grade.ok) {
      gardenBank(southBank,false);
      gardenBank(northBank,true);
    }
    entranceAprons(true);
    entranceEdges();
    entrancePaint();
    startSite();
    buildIslands();
    lanesFromTags();
    bumps();
    if (marsaSite.ok) {
      marsa::pave(detail, far, marsaSite);
      if (street110On) marsa::pave(avenueNear,avenueFar,marsaSite);
    }
    if (gate.active()) gate.build(detail, far, marks);
    if (lawnM > 0) {
      char b[128]; std::snprintf(b, sizeof b, "street 201 verge: lawn %.1f m, cross band %.1f m, bank toe max %.2f m", lawnM, dustM, toeMax);
      st.notes.push_back(b);
    }
    finish(scene);
    malazborder::build(scene,st,malazBanks);
  }
};
}  // namespace roads_detail

RoadsStats buildRoadsStats(Scene& scene, const MapData& map) {
  roads_detail::Builder b(map);
  b.run(scene);
  return b.st;
}
void buildRoads(Scene& scene, const MapData& map) { (void)buildRoadsStats(scene, map); }

struct RoadFootprint::Impl {
  roads_detail::Builder b;
  std::vector<Vec3> trench;
  // Trench points by cell of the 8 m reach, each cell in the order of the list.
  std::unordered_map<uint64_t, std::vector<int>> trenchGrid;
  static int trenchCell(float x) { return int(std::floor(x / 8)); }
  Vec3 malazOrigin,malazAxis;
  float malazLength=0;
  explicit Impl(const MapData& m) : b(m) {}
};
RoadFootprint::RoadFootprint(const MapData& map) {
  auto made = std::make_shared<Impl>(map);
  auto& b = made->b; b.collectRoads(); b.buildChains(); b.groupRoundabouts(); b.buildCover(); b.buildJunctions(); b.prepareSplitter(); b.headPrepare();
  b.entranceAprons(false);
  if (auto r=b.byId(roads_detail::kMarsaCauseway); r && roads_detail::malazProfile(*r)) {
    made->malazOrigin=r->w->pts.front();
    made->malazAxis=roads_detail::unit2(r->w->pts.back()-made->malazOrigin);
    made->malazLength=r->L;
  }
  for (const auto& c : b.chains) for (const auto& v : c.v) if (b.roads[v.r].tunnel && v.p.y < -0.2f) made->trench.push_back(v.p);
  for (size_t i = 0; i < made->trench.size(); i++)
    made->trenchGrid[roads_detail::Cover::ck(Impl::trenchCell(made->trench[i].x), Impl::trenchCell(made->trench[i].z))].push_back(int(i));
  m = std::move(made);
}
RoadFootprint::~RoadFootprint() = default;
bool RoadFootprint::onCarriageway(float x, float z, float y) const {
  if (m->b.span.covers({x,y,z})) return marsa_span::Span::carriageway({x,y,z});
  float h;
  if (m->b.regisDrive && regis::sample({x,0,z},h)) return std::abs(y-h)<2;
  return m->b.cover.covered({x,y,z},0.f);
}
bool RoadFootprint::onPaved(float x, float z, float margin) const {
  if (m->b.span.covers({x,0,z},margin)) return true;
  if (m->b.regisDrive && regis::contains({x,0,z},regis::kerb+margin)) return true;
  const float extra = roads_detail::kKerbW + 3.f + margin;
  if (m->b.cover.covered({x,0,z},0.f,extra)) return true;
  if (m->b.laneFlare.walks.covered({x,0,z},0.f,margin)) return true;
  if (m->b.hayrTaper.walks.covered({x,0,z},0.f,margin)) return true;
  if (m->b.laneJoins.walks.covered({x,0,z},0.f,margin)) return true;
  // onPaved has no height hint. With covered()'s 2 m tolerance these
  // two probes also include the raised approaches up to the 9.5 m deck.
  if (x > -3300 && x < -2670 && z > -1420 && z < -670)
    for (float y : {3.8f,7.6f}) if (m->b.cover.covered({x,y,z},0.f,extra)) return true;
  // The smooth Malaz walk extends 60 cm beyond the usual footprint.
  if (m->malazLength>0) {
    Vec3 q=Vec3{x,0,z}-m->malazOrigin;
    float s=dot(q,m->malazAxis);
    if (s>=0 && s<=m->malazLength &&
        std::abs(dot(q,roads_detail::perpR(m->malazAxis)))<=roads_detail::malazborder::inside+margin) return true;
  }
  // Ras Saihan turning circle: explicit kerb and footway ring out to the outer pale band (TurningCircle.hpp)
  if (m->b.tc.on && turning::within(x, z, turning::kPath + margin)) return true;
  // This query has no height hint. The raised entrance exceeds the 2 m
  // deck tolerance used by covered() to separate overpasses from streets.
  return x > -1900 && x < -1650 && z > -310 && z < -150 &&
         m->b.cover.covered({x,abraj::bed(x),z},0.f,extra);
}
bool RoadFootprint::inTrench(float x, float z) const {
  // Most queries are far from any tunnel. The first point in list order still decides.
  std::vector<int> near;
  const int cx = Impl::trenchCell(x), cz = Impl::trenchCell(z);
  for (int i = cx - 1; i <= cx + 1; i++) for (int j = cz - 1; j <= cz + 1; j++)
    if (auto it = m->trenchGrid.find(roads_detail::Cover::ck(i, j)); it != m->trenchGrid.end())
      for (int id : it->second) if (std::hypot(m->trench[id].x - x, m->trench[id].z - z) < 8.f) near.push_back(id);
  std::sort(near.begin(), near.end());
  for (int id : near) {
    const Vec3& p = m->trench[id];
    float s = 0; int ci = m->b.nearestChain({x, p.y, z}, s, 30.f);
    if (ci >= 0) { auto f = roads_detail::frameAt(m->b.chains[ci], m->b.roads, s); return f.p.y < -0.2f && std::hypot(f.p.x - x, f.p.z - z) < f.hw + 0.4f; }
  }
  return false;
}
}  // namespace pearl
