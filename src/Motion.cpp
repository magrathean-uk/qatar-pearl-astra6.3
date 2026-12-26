#include "Motion.hpp"
#include "MedinaCycle.hpp"
#include "CanalDeck.hpp"
#include "LaneSupply.hpp"
#include "PilotTravel.hpp"
#include "RouteClearance.hpp"
#include "TrafficGraph.hpp"
#include "TurningCircle.hpp"
#include "RubbiPlots.hpp"
#include "BarrierContact.hpp"
#include "ArrivalParking.hpp"
#include "GarageDoors.hpp"
#include "MarsaForecourt.hpp"
#include "MarinaParking.hpp"
#include "ParkingSupport.hpp"
#include "TeatroSite.hpp"
#include "NobiliCourtFit.hpp"
#include "PodiumGround.hpp"
#include "ShortCrossing.hpp"
#include "TurnStand.hpp"
#include "ShoulderLock.hpp"
#include "ForkHold.hpp"
#include "TurnClash.hpp"
#include "WheelRadius.hpp"
#include <algorithm>
#include <bit>
#include <tuple>
#include <climits>
#include <cstdio>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <unordered_set>

namespace pearl {
namespace {
constexpr float PI = 3.14159265358979f;
struct V2 { float x = 0, z = 0; };
inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.z + b.z}; }
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.z - b.z}; }
inline V2 operator*(V2 a, float s) { return {a.x * s, a.z * s}; }
inline V2 operator/(V2 a, float s) { return {a.x / s, a.z / s}; }
inline V2 operator-(V2 a) { return {-a.x, -a.z}; }
inline float dot(V2 a, V2 b) { return a.x * b.x + a.z * b.z; }
inline float cross(V2 a, V2 b) { return a.x * b.z - a.z * b.x; }
inline float len(V2 a) { return std::sqrt(dot(a, a)); }
inline V2 norm(V2 a) { float l = len(a); return l > 1e-9f ? a / l : V2{0, -1}; }
inline V2 perp(V2 a) { return {-a.z, a.x}; }  // right of a direction (x east, z south)
inline V2 fwd2(float yaw) { return {std::sin(yaw), -std::cos(yaw)}; }
inline V2 rgt2(float yaw) { return {std::cos(yaw), std::sin(yaw)}; }
inline float wrap(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
inline float yawOf(V2 d) { return std::atan2(d.x, -d.z); }
inline V2 xz(Vec3 p) { return {p.x, p.z}; }
inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float approach(float v, float target, float rate) { return v < target ? std::min(v + rate, target) : std::max(v - rate, target); }

struct Rng {
  uint64_t s = 0x9E3779B97F4A7C15ull;
  uint32_t u() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return uint32_t(s >> 16); }
  float f() { return (u() & 0xFFFFFF) / 16777216.0f; }
};
inline uint32_t hash32(uint64_t a, uint64_t b = 0) {
  uint64_t h = a * 0x9E3779B97F4A7C15ull ^ (b + 0x7F4A7C15ull + (a << 6) + (a >> 2));
  h ^= h >> 31; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 29; h *= 0x94D049BB133111EBull; h ^= h >> 32;
  return uint32_t(h);
}

struct Grid {
  float cs = 24;
  std::unordered_map<int64_t, std::vector<int>> m;
  explicit Grid(float c = 24) : cs(c) {}
  int cell(float v) const { return int(std::floor(v / cs)); }
  static int64_t key(int cx, int cz) { return (int64_t(cx) << 32) ^ int64_t(uint32_t(cz)); }
  void add(int id, V2 p) { auto& v = m[key(cell(p.x), cell(p.z))]; if (v.empty() || v.back() != id) v.push_back(id); }
  void addSeg(int id, V2 a, V2 b) {
    float L = len(b - a);
    int n = std::max(1, int(std::ceil(L / (cs * 0.5f))));
    for (int i = 0; i <= n; i++) add(id, a + (b - a) * (float(i) / float(n)));
  }
  void clear() { m.clear(); }
  void query(V2 c, float r, std::vector<int>& out) const {
    out.clear();
    float mg = r + cs * 0.5f;
    int x0 = cell(c.x - mg), x1 = cell(c.x + mg), z0 = cell(c.z - mg), z1 = cell(c.z + mg);
    for (int x = x0; x <= x1; x++) for (int z = z0; z <= z1; z++) {
      auto it = m.find(key(x, z));
      if (it != m.end()) out.insert(out.end(), it->second.begin(), it->second.end());
    }
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
  }
};

inline float segDist(V2 p, V2 a, V2 b, float* tOut = nullptr) {
  V2 d = b - a; float l2 = dot(d, d);
  float t = l2 > 1e-12f ? clampf(dot(p - a, d) / l2, 0, 1) : 0;
  if (tOut) *tOut = t;
  return len(p - (a + d * t));
}
inline bool segIntersect(V2 a, V2 b, V2 c, V2 d) {
  float d1 = cross(b - a, c - a), d2 = cross(b - a, d - a), d3 = cross(d - c, a - c), d4 = cross(d - c, b - c);
  return ((d1 > 0) != (d2 > 0)) && ((d3 > 0) != (d4 > 0));
}
inline float polyArea(const std::vector<V2>& p) {  // standard math orientation in (x,z)
  float a = 0; for (size_t i = 0; i < p.size(); i++) { V2 u = p[i], v = p[(i + 1) % p.size()]; a += cross(u, v); } return 0.5f * a;
}
inline bool pointInPoly(V2 q, const std::vector<V2>& p) {
  bool in = false;
  for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++)
    if (((p[i].z > q.z) != (p[j].z > q.z)) && (q.x < (p[j].x - p[i].x) * (q.z - p[i].z) / (p[j].z - p[i].z) + p[i].x)) in = !in;
  return in;
}

struct Obb { V2 c, f, r; float hl, hw; };
inline Obb mkObb(V2 c, float yaw, float hl, float hw) { return {c, fwd2(yaw), rgt2(yaw), hl, hw}; }
inline void corners(const Obb& o, V2 out[4]) {
  out[0] = o.c + o.f * o.hl + o.r * o.hw; out[1] = o.c + o.f * o.hl - o.r * o.hw;
  out[2] = o.c - o.f * o.hl - o.r * o.hw; out[3] = o.c - o.f * o.hl + o.r * o.hw;
}
// n pushes a away from b
inline bool satObb(const Obb& a, const Obb& b, V2& n, float& depth) {
  V2 ax[4] = {a.f, a.r, b.f, b.r};
  float best = 1e9f; V2 bn{};
  for (V2 A : ax) {
    float ra = a.hl * std::fabs(dot(a.f, A)) + a.hw * std::fabs(dot(a.r, A));
    float rb = b.hl * std::fabs(dot(b.f, A)) + b.hw * std::fabs(dot(b.r, A));
    float d = dot(b.c - a.c, A);
    float ov = ra + rb - std::fabs(d);
    if (ov <= 0) return false;
    if (ov < best) { best = ov; bn = d > 0 ? -A : A; }
  }
  n = bn; depth = best; return true;
}

struct Solid { V2 a, b, n; bool two = false, arcade = false; };
inline bool satSeg(const Obb& o, const Solid& s, V2& n, float& depth, bool reserveInterior = false) {
  V2 N = s.n;
  float e = o.hl * std::fabs(dot(o.f, N)) + o.hw * std::fabs(dot(o.r, N));
  float c = dot(o.c, N), p = dot(s.a, N), minR = c - e, maxR = c + e;
  float best; V2 bn;
  // A one-sided edge specifies the allowed direction of response, not
  // an infinite half-plane. A body completely behind a long diagonal
  // bank on the opposite shore can overlap both of the car axes.
  // Keep the conservative interior test for siting parked vehicles.
  if (!s.two) {
    if (minR >= p || (!reserveInterior && maxR <= p)) return false;
    best = p - minR; bn = N;
  }
  else {
    if (minR >= p || maxR <= p) return false;
    if (c >= p) { best = p - minR; bn = N; } else { best = maxR - p; bn = -N; }
  }
  V2 axes[2] = {o.f, o.r}; float ext[2] = {o.hl, o.hw};
  for (int i = 0; i < 2; i++) {
    float pa = dot(s.a, axes[i]), pb = dot(s.b, axes[i]);
    float lo = std::min(pa, pb), hi = std::max(pa, pb), co = dot(o.c, axes[i]);
    float up = (co + ext[i]) - lo, dn = hi - (co - ext[i]);  // push rect towards -axis by up, or +axis by dn
    float ov = std::min(up, dn);
    if (ov <= 0) return false;
    if (ov < best) { best = ov; bn = up < dn ? -axes[i] : axes[i]; }
  }
  n = bn; depth = best; return true;
}

// ---- road graph -------------------------------------------------------------------------------
struct Edge {
  int way = -1; std::vector<V2> pts; std::vector<float> h, cum; float len = 0;
  int from = -1, to = -1, rev = -1, nLanes = 1; float lw = 3, half = 3, speed = 10; int rank = 5; bool ring = false, oneway = false, aisle = false;
  bool bridge = false, canal = false, restricted = false;
  int8_t medina = -1;  // incoming way at the Street 181 signals
  int loopSlots = 0;  // public one-way turning loop split by driveways, shared across its links
  int minor = 0;  // 0 public road, 1 private or plain service, 2 driveway / parking aisle / track
  std::vector<int> lane;
};
struct Path {
  std::vector<V2> pts; std::vector<float> h, cum, kap; float len = 0;
  bool conn = false; int edge = -1, laneIdx = 0, from = -1, to = -1, node = -1;
  float inTrim = 0, outTrim = 0, stopTrim = 0, speed = 10, prio = 5, turn = 0; bool ring = false;
  float off = 0;  // lane: lateral offset of its centreline from the way polyline, +right of travel (laneOffset)
  bool tight = false;  // connector bends tighter than the player car can steer (see makeConnector)
  float previewTrim = 0;  // metres off the hands-free driver's pursuit distance only
  std::vector<int> nexts, conflicts;
};
struct Smp { V2 p, t; float h, k; };

inline void rebuildCum(Path& P) {
  size_t n = P.pts.size(); P.cum.assign(n, 0); P.kap.assign(n, 0);
  for (size_t i = 1; i < n; i++) P.cum[i] = P.cum[i - 1] + len(P.pts[i] - P.pts[i - 1]);
  P.len = P.cum.back();
  std::vector<float> k(n, 0);
  for (size_t i = 1; i + 1 < n; i++) {
    V2 a = norm(P.pts[i] - P.pts[i - 1]), b = norm(P.pts[i + 1] - P.pts[i]);
    float ang = std::fabs(wrap(yawOf(b) - yawOf(a)));
    float l = 0.5f * (P.cum[i + 1] - P.cum[i - 1]);
    k[i] = l > 1e-3f ? ang / l : 0;
  }
  for (int it = 0; it < 2; it++) {
    std::vector<float> k2 = k;
    for (size_t i = 1; i + 1 < n; i++) k2[i] = 0.25f * k[i - 1] + 0.5f * k[i] + 0.25f * k[i + 1];
    k = k2;
  }
  P.kap = k;
}
inline Smp sampleAt(const Path& P, float s) {
  s = clampf(s, 0, P.len);
  int n = int(P.pts.size());
  int i = int(std::upper_bound(P.cum.begin(), P.cum.end(), s) - P.cum.begin()) - 1;
  i = std::clamp(i, 0, n - 2);
  float seg = P.cum[i + 1] - P.cum[i];
  float f = seg > 1e-6f ? (s - P.cum[i]) / seg : 0;
  V2 d = P.pts[i + 1] - P.pts[i];
  return {P.pts[i] + d * f, norm(d), P.h[i] + (P.h[i + 1] - P.h[i]) * f, P.kap[i]};
}

inline std::vector<V2> offsetLine(const std::vector<V2>& p, float d) {
  size_t n = p.size(); std::vector<V2> o(n);
  for (size_t i = 0; i < n; i++) {
    V2 t0 = i > 0 ? norm(p[i] - p[i - 1]) : norm(p[1] - p[0]);
    V2 t1 = i + 1 < n ? norm(p[i + 1] - p[i]) : t0;
    V2 n0 = perp(t0), n1 = perp(t1), m = n0 + n1; float ml = len(m);
    m = ml < 1e-4f ? n0 : m / ml;
    float c = std::max(dot(m, n0), 0.5f);
    o[i] = p[i] + m * (d / c);
  }
  return o;
}
inline std::vector<V2> smoothLine(const std::vector<V2>& in) {
  if (in.size() < 3) return in;
  std::vector<V2> out{in[0]};
  for (size_t i = 1; i + 1 < in.size(); i++) {
    V2 a = in[i - 1], v = in[i], b = in[i + 1];
    float l0 = len(v - a), l1 = len(b - v);
    if (l0 < 1e-4f || l1 < 1e-4f) continue;
    V2 t0 = (v - a) / l0, t1 = (b - v) / l1;
    float ang = std::acos(clampf(dot(t0, t1), -1, 1));
    if (ang < 0.12f) { out.push_back(v); continue; }
    float c = std::min({0.4f * l0, 0.4f * l1, 4.0f});
    V2 A = v - t0 * c, B = v + t1 * c;
    for (int k = 0; k <= 4; k++) {
      float t = k / 4.0f;
      out.push_back(A * ((1 - t) * (1 - t)) + v * (2 * (1 - t) * t) + B * (t * t));
    }
  }
  out.push_back(in.back());
  return out;
}
inline std::vector<V2> subdivide(const std::vector<V2>& in, float maxSeg) {
  std::vector<V2> out{in[0]};
  for (size_t i = 1; i < in.size(); i++) {
    float l = len(in[i] - in[i - 1]); int n = std::max(1, int(std::ceil(l / maxSeg)));
    for (int k = 1; k <= n; k++) out.push_back(in[i - 1] + (in[i] - in[i - 1]) * (float(k) / n));
  }
  return out;
}
inline int64_t nodeKey(V2 p) { return (int64_t(std::llround(p.x * 100.0f)) << 32) ^ int64_t(uint32_t(std::llround(p.z * 100.0f))); }

constexpr float HL = 2.475f, HW = 0.99f;  // Land Cruiser footprint half extents

static const CarDims kDims[kCarStyles] = {{4.8f,1.85f},{4.95f,1.98f},{5.3f,1.95f},{4.2f,1.8f},{5.2f,2.0f},{3.9f,1.7f},{5.2f,2.0f},{4.9f,1.85f}};
}  // namespace

CarDims carDims(uint32_t style) { return kDims[style % kCarStyles]; }

struct Motion::Impl {
  // ---- map ----
  std::vector<Edge> edges; std::vector<Path> paths;
  struct SegRef { int path, i; };
  std::vector<SegRef> segRefs; Grid pathGrid{24};
  struct RSeg { V2 a, b; float ha, hb, half; int edge; };
  std::vector<RSeg> rsegs; Grid roadGrid{24};
  canaldeck::Surface canal;
  bool hasRasSaihanHead = false, hasRegisDrive = false, hasMedina = false;
  std::vector<Solid> solids; Grid solidGrid{32};
  std::vector<TrafficCar> parkedPub; std::vector<Obb> parkedObb; Grid parkGrid{24};
  std::vector<int> lanePaths;
  std::unordered_map<int64_t, int> nodeId; std::vector<V2> nodePos;
  bool ready = false;

  // ---- player ----
  struct Player {
    V2 p; float yaw = 0, u = 0, v = 0, r = 0, steer = 0, thr = 0, brk = 0, rpm = 900, spin = 0;
    int gear = 1; float shiftT = 0, shiftCool = 0;
    float pitch = 0, pitchV = 0, roll = 0, rollV = 0, y = 0, yv = 0, slope = 0, aLong = 0, aLat = 0, noise = 0;
    bool wasOn = true; bool reverse = false;
  } P;
  Telemetry tel; Pose pose;
  Controls lastCtl;

  // ---- traffic ----
  static constexpr int kFleetLimit = 60;
  struct Car {
    uint32_t id = 0, style = 0; int path = -1, nextConn = -1; float s = 0, lat = 0, latTarget = 0, speed = 0, acc = 0;
    V2 p; float yaw = 0, h = 0, pitch = 0, roll = 0, steer = 0, spin = 0, hl = 2.4f, hw = 0.95f, kapF = 0;
    float vScale = 1, T = 1.4f, stun = 0, stuck = 0, idle = 0, decT = 0; bool bypass = false, braking = false, dead = false;
    // idle and stuck gain 0.05 at each decision, so they run at 0.55 to 0.86 of real time, depending on the car's place
    // in the fleet. The waits that use them were tuned that way. stood is the same wait in seconds of physics time: use
    // it wherever two cars are compared.
    bool standing = false;
    float stood = 0;
    bool yielding = false; int why = 0; float gapDbg = 0; int leaderDbg = -99; uint32_t passId = 0;
    int roomDbg = -1;  // car standing in the exit when why == 2 (debugState)
    uint32_t waitingFor = 0;
    int follow = -1;
    float backLeft = 0;  // metres still to back off a nose-to-nose lock (unlockBack)
    bool holdTurnYaw = false; // hold the backed-in angle until the car moves again
    float turnOrigin = -1;  // initial station of a checked stopped turn (StoppedTurn.inl)
    float creepLeft = 0;  // metres still to crawl forward out of a waiting driver's turn (BendRelief.inl)
    float giveWay = 0;
    float stoppedFor = 0;
    uint32_t yieldTo = 0;  // driver using this gap while we remain stopped
    int prevConn = -1;   // connector this lane was entered from, for backing off past the lane start
  };
  std::vector<Car> cars; std::vector<TrafficCar> pub; std::vector<uint32_t> pubIds;
  Rng rng; uint32_t seed = 12345, nextId = 1; float spawnT = 0, density = 1, simTime = 0;
  std::vector<int> nearSegs; float nearLen = 0; float nearT = -10;
  float ctlStuck = 0;

  // autopilot memory
  struct Footprint { Obb box; float d, h; };
  std::vector<Footprint> pilotSweep;  // only valid between autopilot() and the next traffic step
  struct Ap { float goal = 0; int lastPath = -1; int ringCount = 0; int ringEdge = -1; int next = -1; uint32_t passId = 0;
              PilotTravel travel;
              int circleLane = -1; float circleUntil = 0;  // missed outer lane and end of entry hold
              uint32_t waitingFor = 0; float held = 0; int follow = -1;
              uint32_t crossingPass = 0;  // car the standing Cruiser was released past
              uint32_t turnStandCar = 0;  // car that handed its connector to the standing Cruiser
              int path = -1, leaderDbg = -99, why = 0, roomDbg = -1; float s = 0, gapDbg = 0; bool yielding = false; } ap;  // *Dbg: debugState
  std::vector<uint8_t> mainNet;  // from this path the car can keep driving through the network (no dead-end trap)
  std::vector<uint8_t> gentleNet;  // ditto without taking a tight connector
  // Closed barriers: no lane leads through them and a boom spans the carriageway. Special case by node id, one
  // entry: the Marina Drive lift gate (node 9476461845, -280.66,-967.92) into the private enclave past Street 213,
  // built as a closed boom by the Signs layer. The other 153 mapped gates stay open (paths, staffed open drives).
  static bool closedGate(const Way& w) { return w.id == 9476461845LL && w.pts.size() == 1 && !w.get("barrier").empty(); }
  std::vector<V2> gates;

  std::vector<int> qbuf;

  // ---- roadside fixtures (player contact only) ----
  // Same deck: a fixture base within kDeck of the car's own ground under it (kerbs, verges, a graded ramp beside the
  // carriageway). Anything further up or down stands on another deck: overpass, underpass, tunnel or a lot below.
  static constexpr float kDeck = 1.2f;
  std::vector<Fixture> fixtures; Grid fixGrid{8}; float fixMaxR = 0; FixtureStats fixStats;
  float laneHalf(const Path& P_) const { return P_.edge >= 0 ? clampf(0.5f * edges[P_.edge].lw, 1.3f, 1.9f) : 1.5f; }
  // How far a fixture reaches into the nearest lane or connector corridor at its own deck (> 0: it stands in a lane).
  float laneIntrusion(const Fixture& f) {
    V2 c = xz(f.p); float worst = -1e9f;
    pathGrid.query(c, f.radius + 2.5f, qbuf);
    for (int id : qbuf) {
      const SegRef& sr = segRefs[id]; const Path& P_ = paths[sr.path]; float t;
      float d = segDist(c, P_.pts[sr.i], P_.pts[sr.i + 1], &t), h = P_.h[sr.i] + (P_.h[sr.i + 1] - P_.h[sr.i]) * t;
      if (std::fabs(f.p.y - h) <= kDeck) worst = std::max(worst, laneHalf(P_) + f.radius - d);
    }
    return worst;
  }
  size_t setFixtures(const std::vector<Fixture>& in, bool keepInLane) {
    fixtures.clear(); fixGrid.clear(); fixMaxR = 0; fixStats = FixtureStats(); fixStats.offered = in.size();
    for (const Fixture& f : in) {
      if (!std::isfinite(f.p.x + f.p.y + f.p.z + f.radius + f.height) || f.radius <= 0.01f || f.radius > 3.0f || f.height <= 0.1f) { fixStats.invalid++; continue; }
      if (!keepInLane && laneIntrusion(f) > 0) { fixStats.inLane++; continue; }
      fixGrid.add(int(fixtures.size()), xz(f.p)); fixtures.push_back(f); fixMaxR = std::max(fixMaxR, f.radius);
    }
    fixStats.kept = fixtures.size();
    return fixtures.size();
  }
  void fixtureCandidates(const Obb& o, std::vector<int>& out) const {
    // Each centre occurs in just one cell. No sampling margin (as for segments)
    // or deduplication needed. Keep a little slack for float corner arithmetic.
    const float scale = std::max(std::fabs(o.c.x), std::fabs(o.c.z)) + o.hl + o.hw + fixMaxR;
    const float pad = 8 * std::numeric_limits<float>::epsilon() * scale;
    const float ex = std::fabs(o.f.x) * o.hl + std::fabs(o.r.x) * o.hw + pad;
    const float ez = std::fabs(o.f.z) * o.hl + std::fabs(o.r.z) * o.hw + pad;
    const int x0 = fixGrid.cell(o.c.x - (ex + fixMaxR)), x1 = fixGrid.cell(o.c.x + (ex + fixMaxR));
    const int z0 = fixGrid.cell(o.c.z - (ez + fixMaxR)), z1 = fixGrid.cell(o.c.z + (ez + fixMaxR));
    out.clear();
    for (int x = x0; x <= x1; ++x) for (int z = z0; z <= z1; ++z) {
      auto it = fixGrid.m.find(Grid::key(x, z));
      if (it == fixGrid.m.end()) continue;
      for (int id : it->second) {
        const Fixture& f = fixtures[id];
        if (std::fabs(f.p.x - o.c.x) <= ex + f.radius && std::fabs(f.p.z - o.c.z) <= ez + f.radius)
          out.push_back(id);
      }
    }
    // The first of equally deep contacts wins, in original fixture order.
    std::sort(out.begin(), out.end());
  }
  // ---- road wall faces (player contact only; src/BarrierContact.hpp, docs/BarrierContact.md) ----
  std::vector<wall::Face> walls; Grid wallGrid{8};
  size_t setRoadBarriers(const std::vector<RoadBarrier>& in) {
    walls.clear(); wallGrid.clear(); walls.reserve(in.size());
    for (const RoadBarrier& r : in) { wall::Face f; if (wall::makeFace(r, f)) walls.push_back(f); }
    wall::markJoints(walls);
    for (int i = 0; i < int(walls.size()); i++) wallGrid.addSeg(i, {walls[i].a.x, walls[i].a.z}, {walls[i].b.x, walls[i].b.z});
    return walls.size();
  }
  // Car ground height at a planar point, following the body pitch (the car's own deck and grade).
  float groundAt(V2 q) const { return P.y + std::tan(P.slope) * dot(q - P.p, fwd2(P.yaw)); }
  // Player body against one round fixture. n pushes the car away, cp is the touching point on the body.
  bool fixtureHit(const Obb& o, const Fixture& f, V2& n, float& depth, V2& cp) const {
    V2 c = xz(f.p), d = c - o.c; float lx = dot(d, o.f), lz = dot(d, o.r);
    if (std::fabs(lx) > o.hl + f.radius || std::fabs(lz) > o.hw + f.radius) return false;
    cp = o.c + o.f * clampf(lx, -o.hl, o.hl) + o.r * clampf(lz, -o.hw, o.hw);
    V2 g = c - cp; float dist = len(g);
    if (dist >= f.radius) return false;
    float ground = P.y + std::tan(P.slope) * lx, dy = f.p.y - ground;
    if (dy > kDeck || dy < -kDeck || f.p.y + f.height < ground + 0.2f) return false;  // another deck, or too low to reach the body
    if (dist > 1e-5f) { n = -(g / dist); depth = f.radius - dist; return true; }
    float ex = o.hl - std::fabs(lx), ez = o.hw - std::fabs(lz);  // centre inside the footprint: out through the nearest face
    if (ex < ez) { n = o.f * (lx > 0 ? -1.0f : 1.0f); depth = ex + f.radius; } else { n = o.r * (lz > 0 ? -1.0f : 1.0f); depth = ez + f.radius; }
    return true;
  }

  // Separate from ground solids (which also shape routes) and the optional
  // replaceable fixtures and road barriers. The court belongs to this map.
  struct Court {
    struct Face { Obb box; float base; };
    std::vector<V2> main, walk;
    std::vector<Face> walls;
    std::vector<Obb> bays;
    std::vector<Fixture> rounds;
    Grid grid{8};
    Court() {
      const auto& plan = arrivalparking::plan();
      for (Vec3 p : plan.main) main.push_back(xz(p));
      for (Vec3 p : plan.walk) walk.push_back(xz(p));
      for (const auto& w : plan.walls) {
        V2 a = xz(w.a), b = xz(w.b), d = norm(b - a);
        grid.addSeg(int(walls.size()), a, b);
        walls.push_back({{(a + b) * .5f, d, perp(d), len(b - a) * .5f, w.halfWidth},
                         std::min(w.a.y, w.b.y)});
      }
      for (const auto& r : plan.rounds) {
        grid.add(int(walls.size() + rounds.size()), xz(r.p));
        rounds.push_back({r.p, r.radius, 2.5f});
      }
    }
    // Include the cut itself. Exact vertices can be on either side of a
    // ray crossing after the podium clips its inlays to the boundary.
    static bool covers(V2 p, const std::vector<V2>& poly) {
      if (pointInPoly(p, poly)) return true;
      V2 a = poly.back();
      for (V2 b : poly) {
        if (p.z >= std::min(a.z, b.z) - .001f && p.z <= std::max(a.z, b.z) + .001f &&
            segDist(p, a, b) < .001f) return true;
        a = b;
      }
      return false;
    }
    bool paved(V2 p) const {
      return p.x >= -647 && p.x <= -571 && p.z >= 16 && p.z <= 116 &&
             (covers(p, main) || covers(p, walk));
    }
    // A parking space has the same paving as the drive but is outside
    // the carriageway. Use the occupied footprint of each actual bay.
    bool inBay(V2 p) const {
      for (const Obb& b : bays)
        if (std::fabs(dot(p - b.c, b.f)) <= b.hl && std::fabs(dot(p - b.c, b.r)) <= b.hw) return true;
      return false;
    }
  };
  std::unique_ptr<Court> court;

  bool courtContact(const Obb& o, V2& normal, float& depth, V2& at, bool& located) {
    bool nearCourt = o.c.x >= -650 && o.c.x <= -568 && o.c.z >= 13 && o.c.z <= 119;
    if (!nearCourt && (std::fabs(o.c.x - regis::lower.x) > 10 || std::fabs(o.c.z - regis::lower.z) > 10)) return false;
    court->grid.query(o.c, HL + HW + regis::innerUpper, qbuf);
    float initial = depth;
    for (int i : qbuf) {
      V2 n, cp; float d;
      int j = i - int(court->walls.size());
      if (j < 0) {
        const auto& face = court->walls[i];
        if (P.y < face.base - kDeck || P.y > regis::upper.y + kDeck || !satObb(o, face.box, n, d)) continue;
      } else if (!fixtureHit(o, court->rounds[j], n, d, cp)) continue;
      if (d > depth) { normal = n; depth = d; located = j >= 0; at = cp; }
    }
    return depth > initial;
  }

  // ===========================================================================================
  void init(const MapData& map) {
    hasMedina = medinacycle::present(map);
    hasRasSaihanHead = turning::matches(map);
    hasRegisDrive = regis::matches(map);
    court = hasRegisDrive && arrivalparking::hotelPresent(map) ? std::make_unique<Court>() : nullptr;
    edges.clear(); paths.clear(); segRefs.clear(); pathGrid.clear(); rsegs.clear(); roadGrid.clear(); solids.clear(); solidGrid.clear();
    parkedPub.clear(); parkedObb.clear(); parkGrid.clear(); lanePaths.clear(); nodeId.clear(); nodePos.clear(); cars.clear(); passHolds.clear(); backMarks.clear();
    laneFits = connFits = islandCuts = 0;
    buildRoads(map); buildSolids(map); finishRoutes(map); buildParked(map);
    buildMedinaGuides(map);
    buildMedinaRoutes();
    standTower();
    fixtures.clear(); fixGrid.clear(); fixMaxR = 0; fixStats = FixtureStats();
    walls.clear(); wallGrid.clear();
    ready = true;
  }

  int nodeOf(V2 p) {
    int64_t k = nodeKey(p); auto it = nodeId.find(k);
    if (it != nodeId.end()) return it->second;
    int id = int(nodePos.size()); nodeId[k] = id; nodePos.push_back(p); return id;
  }

  void buildRoads(const MapData& map) {
    canal = {};
    struct W { const Way* w; std::vector<V2> pts; bool closed; };
    std::vector<W> roads;
    std::unordered_map<int64_t, int> cnt;
    gates.clear();
    for (const Way& w : map.ways) if (closedGate(w)) { gates.push_back(xz(w.pts[0])); cnt[nodeKey(gates.back())] += 2; }  // split the road there
    for (const Way& w : map.ways) {
      if (!trafficgraph::laneWay(w)) continue;
      W r{&w, {}, w.closed && w.pts.size() > 2};
      for (Vec3 p : w.pts) { V2 q = xz(p); if (r.pts.empty() || len(q - r.pts.back()) > 0.05f) r.pts.push_back(q); }
      if (r.pts.size() < 2) continue;
      if (isRoundabout(w) && r.closed) {  // counter-clockwise seen from above with north up: (x, north=-z)
        float a = 0; for (size_t i = 0; i < r.pts.size(); i++) { V2 u = r.pts[i], v = r.pts[(i + 1) % r.pts.size()]; a += u.x * (-v.z) - v.x * (-u.z); }
        if (a < 0) std::reverse(r.pts.begin(), r.pts.end());
      }
      for (V2 q : r.pts) cnt[nodeKey(q)]++;
      roads.push_back(std::move(r));
    }
    for (const W& r : roads) {
      const Way& w = *r.w;
      canal.add(w);
      const size_t n = r.pts.size();
      auto isJ = [&](size_t i) { if (!r.closed && (i == 0 || i + 1 == n)) return true; return cnt[nodeKey(r.pts[i])] >= 2; };
      std::vector<size_t> cuts;
      for (size_t i = 0; i < n; i++) if (isJ(i)) cuts.push_back(i);
      std::vector<std::vector<V2>> runs;
      if (r.closed) {
        if (cuts.empty()) cuts.push_back(0);
        for (size_t c = 0; c < cuts.size(); c++) {
          size_t i0 = cuts[c], i1 = cuts[(c + 1) % cuts.size()]; std::vector<V2> run;
          size_t i = i0; run.push_back(r.pts[i]);
          do { i = (i + 1) % n; run.push_back(r.pts[i]); } while (i != i1);
          runs.push_back(run);
        }
      } else {
        for (size_t c = 0; c + 1 < cuts.size(); c++) runs.emplace_back(r.pts.begin() + cuts[c], r.pts.begin() + cuts[c + 1] + 1);
      }
      float total = wayLength(w), sAcc = 0;
      bool arrival = hasRegisDrive && regis::graded(w.id);
      // A partial route keeps its two-metre grade samples without adding a whole forecourt.
      bool fine = regis::graded(w.id) || w.id == marsa_span::inbound || w.id == marsa_span::outbound;
      bool elev = arrival || (!w.closed && (wayHasExplicitHeight(w) || isBridge(w) || isTunnel(w)));
      for (auto& run : runs) {
        float runLen = 0; for (size_t i = 1; i < run.size(); i++) runLen += len(run[i] - run[i - 1]);
        if (runLen < 0.3f) continue;
        std::vector<V2> g = smoothLine(run); g = subdivide(g, fine ? 2.0f : elev ? 8.0f : 12.0f);
        std::vector<float> gc(g.size(), 0); for (size_t i = 1; i < g.size(); i++) gc[i] = gc[i - 1] + len(g[i] - g[i - 1]);
        std::vector<float> hh(g.size(), 0);
        // A ring can start at any cut. Sample the actual smoothed position on the shared apron.
        if (elev) for (size_t i = 0; i < g.size(); i++)
          hh[i] = arrival ? regis::height({g[i].x, 0, g[i].z})
                          : wayHeight(w, sAcc + gc[i] / std::max(gc.back(), 1e-3f) * runLen, total);
        sAcc += runLen;
        int fa = nodeOf(run.front()), fb = nodeOf(run.back());
        bool one = isOneway(w);
        auto mk = [&](bool fwd) {
          Edge e; e.way = int(&w - map.ways.data());
          if (hasMedina) e.medina = medinaApproach(w.id);
          e.pts = g; e.h = hh; if (!fwd) { std::reverse(e.pts.begin(), e.pts.end()); std::reverse(e.h.begin(), e.h.end()); }
          e.from = fwd ? fa : fb; e.to = fwd ? fb : fa;
          e.nLanes = lanesPerDirection(w); e.lw = laneWidth(w); e.half = roadHalfWidth(w); e.speed = speedLimit(w); e.rank = roadRank(w);
          e.ring = isRoundabout(w); e.oneway = one; e.aisle = w.get("service") == "parking_aisle"; e.bridge = isBridge(w);
          const auto access = vehicleAccess(w);
          e.restricted = access == "private" || access == "no" || access == "delivery";
          // A customer forecourt can be the only legal turnaround at a
          // street end (Al Safliya, docs/ReturnExit.md). Prefer through
          // streets, but allow the driver to follow that loop back out.
          e.minor = routeClass(w, e.restricted || access == "customers");
          e.canal = canaldeck::crossing(w) || canaldeck::sideRoad(w);
          if (r.closed && one && !e.ring && !e.minor && runs.size() > 1)
            e.loopSlots = std::max(1, int(total / 17.0f));
          return e;
        };
        int ia = int(edges.size()); edges.push_back(mk(true));
        if (!one) { edges.push_back(mk(false)); edges[ia].rev = ia + 1; edges[ia + 1].rev = ia; }
      }
    }
    // lane paths
    for (int ei = 0; ei < int(edges.size()); ei++) {
      Edge& e = edges[ei];
      const Way& w = map.ways[e.way];
      float acc = 0; e.cum.assign(e.pts.size(), 0);
      for (size_t i = 1; i < e.pts.size(); i++) e.cum[i] = e.cum[i - 1] + len(e.pts[i] - e.pts[i - 1]);
      e.len = e.cum.back();
      for (int k = 0; k < e.nLanes; k++) {
        Path P_; P_.pts = offsetLine(e.pts, laneOffset(w, k)); P_.h = e.h; P_.edge = ei; P_.laneIdx = k; P_.speed = e.speed; P_.prio = float(e.rank) + 1; P_.ring = e.ring;
        P_.node = e.to; P_.off = laneOffset(w, k); rebuildCum(P_);
        e.lane.push_back(int(paths.size())); lanePaths.push_back(int(paths.size())); paths.push_back(std::move(P_));
      }
      (void)acc;
      for (size_t i = 0; i + 1 < e.pts.size(); i++) rsegs.push_back({e.pts[i], e.pts[i + 1], e.h[i], e.h[i + 1], e.half, ei});
    }
    for (int i = 0; i < int(rsegs.size()); i++) roadGrid.addSeg(i, rsegs[i].a, rsegs[i].b);
  }
  // After buildSolids: the lanes are fitted clear of the walls the car collides with, then the junction connectors are
  // laid between the fitted lanes (docs/RouteClearance.md).
  void finishRoutes(const MapData& map) {
    fitLanes();
    buildConnectors(map);
    buildMainNet(); buildRings();
    for (int pi = 0; pi < int(paths.size()); pi++)
      for (int i = 0; i + 1 < int(paths[pi].pts.size()); i++) { pathGrid.addSeg(int(segRefs.size()), paths[pi].pts[i], paths[pi].pts[i + 1]); segRefs.push_back({pi, i}); }
  }

  // ---- route clearance (docs/RouteClearance.md) ----
  // A mapped wall, footprint or bank survives buildSolids only outside the carriageway, but a narrow way laid tight
  // against a building (the Abraj tower drop-off ring 618352037 runs 0.8 m from tower 539858476) leaves the body of a
  // car on its lane centreline within reach of the trimmed wall ends. Each lane is shifted sideways, within its own
  // carriageway, until the body side (HW) keeps kWallGap from every ground-level solid alongside it; the shift tapers
  // over kShiftTaper metres either way so the lane bends gently round the obstruction.
  static constexpr float kWallGap = 0.3f, kShiftTaper = 10.0f, kFitStep = 1.0f;
  // Signed lateral shift (+right of t) that moves the body clear of the solids beside it, 0 when clear. The hands-free
  // driver steers the rear axle (LB behind the centre) along the lane, so the body runs from LB - HL behind to
  // LB + HL ahead of the lane point on the lane tangent: on a bend the nose swings outside the lane (about 0.9 m on
  // the 8 m Abraj ring), which is where the full chassis meets a wall.
  float wallShift(V2 p, V2 t, float gap = kWallGap, bool* arcade = nullptr) const {
    std::vector<int> q; solidGrid.query(p + t * LB, HL + 2.5f, q);
    V2 n = perp(t); float need = HW + gap, moveL = 0, moveR = 0;
    const Obb body = {p + t * LB, t, n, HL, need};
    for (int i : q) {
      const Solid& s = solids[i]; float u; segDist(p, s.a, s.b, &u);
      // Beside a splayed wall, the closest point to the rear axle can
      // be clear while the front corner strikes the wall. Project the
      // whole car's clearance demand onto the lane's lateral axis too.
      V2 axis; float depth;
      if (gap > kWallGap && satSeg(body, s, axis, depth)) {
        float side = dot(n, axis);
        if (side > 0.6f) moveR = std::max(moveR, depth / side);
        if (side < -0.6f) moveL = std::max(moveL, -depth / side);
      }
      V2 c = s.a + (s.b - s.a) * u, r = c - p;
      float lon = dot(r, t);
      if (lon < LB - HL - 0.5f || lon > LB + HL + 0.8f) continue;  // bumpers, plus a step of heading lag
      float lat = dot(r, n);
      if (std::fabs(lat) >= need) continue;
      if (arcade && s.arcade) *arcade = true;
      if (lat >= 0) moveL = std::max(moveL, need - lat); else moveR = std::max(moveR, need + lat);
    }
    return moveR - moveL;
  }
  void fitLanes() {
    if (solids.empty()) return;
    for (int pi : lanePaths) {
      Path& L = paths[pi]; const Edge& e = edges[L.edge];
      int n = std::max(2, int(std::ceil(L.len / kFitStep)) + 1);
      std::vector<Smp> sm(n); std::vector<float> raw(n, 0), d(n);
      bool any = false, pinched = false;
      // the body stays on its own carriageway; a two-way lane keeps its body and 0.25 m out of the oncoming half, so
      // two lanes shifted towards each other still pass with half a metre between the bodies
      float hi = std::max(e.half - HW - 0.1f, L.off), lo = e.oneway ? std::min(-hi, L.off) : std::min(HW + 0.25f, L.off);
      for (int i = 0; i < n; i++) {
        d[i] = L.len * float(i) / float(n - 1); sm[i] = sampleAt(L, d[i]);
        if (std::fabs(sm[i].h) > 1.0f) continue;  // deck or trench: the ground walls are another level
        bool arcade = false;
        raw[i] = clampf(wallShift(sm[i].p, sm[i].t, kWallGap, &arcade), lo - L.off, hi - L.off);
        any |= std::fabs(raw[i]) > 0.02f;
        pinched |= arcade && std::fabs(raw[i]) > .22f && sm[i].k > .046f;
      }
      if (!any) continue;
      if (pinched) {
        // A row of alternating returns or arcade piers on a tight bend
        // needs extra tracking reserve. Keep the same lateral lane limits.
        for (int i=0; i<n; ++i) if (std::fabs(sm[i].h)<=1.f)
          raw[i] = clampf(wallShift(sm[i].p, sm[i].t, .5f), lo-L.off, hi-L.off);
        L.previewTrim=LB;
      }
      std::vector<V2> pts(n); std::vector<float> hh(n);
      for (int i = 0; i < n; i++) {
        float s = 0;
        for (int j = 0; j < n; j++) {
          float w = 1.0f - std::fabs(d[i] - d[j]) / kShiftTaper; if (w <= 0) continue;
          if (std::fabs(raw[j] * w) > std::fabs(s)) s = raw[j] * w;
        }
        pts[i] = sm[i].p + perp(sm[i].t) * clampf(s, lo - L.off, hi - L.off); hh[i] = sm[i].h;
      }
      L.pts = std::move(pts); L.h = std::move(hh); rebuildCum(L); laneFits++;
    }
  }
  // Swept clearance of a candidate connector: the least depth of its centreline inside the carriageways (onRoad's
  // test: distance to a way within its half width) and whether the body (HL, HW plus 0.1 m), rear axle on the
  // centreline and heading along it, meets a ground solid.
  void sweepScore(const std::vector<V2>& pts, const std::vector<float>& hh, float& inside, bool& hit) const {
    inside = 1e9f; hit = false; std::vector<int> q;
    for (size_t i = 0; i < pts.size(); i++) {
      V2 p = pts[i], t = norm(pts[std::min(i + 1, pts.size() - 1)] - pts[i ? i - 1 : 0]);
      roadGrid.query(p, 0, q); float best = -1e9f;
      for (int r : q) best = std::max(best, rsegs[r].half - segDist(p, rsegs[r].a, rsegs[r].b));
      inside = std::min(inside, best);
      if (std::fabs(hh[i]) > 1.0f || hit) continue;
      Obb o = mkObb(p + t * LB, yawOf(t), HL + 0.1f, HW + 0.1f); solidGrid.query(o.c, HL + 1.5f, q);
      for (int s : q) { V2 nn; float dp; if (satSeg(o, solids[s], nn, dp)) { hit = true; break; } }
    }
  }

  void buildConnectors(const MapData& map) {
    std::vector<std::vector<int>> inE(nodePos.size()), outE(nodePos.size());
    for (int i = 0; i < int(edges.size()); i++) { outE[edges[i].from].push_back(i); inE[edges[i].to].push_back(i); }
    std::vector<std::vector<int>> nodeConns(nodePos.size());
    std::vector<uint8_t> shut(nodePos.size(), 0);
    for (V2 g : gates) { auto it = nodeId.find(nodeKey(g)); if (it != nodeId.end()) shut[it->second] = 1; }
    auto edgeTurn = [&](int ei, int eo) {
      const Path& pa = paths[edges[ei].lane[0]];
      return wrap(yawOf(sampleAt(paths[edges[eo].lane[0]], 0).t) - yawOf(sampleAt(pa, pa.len).t));
    };
    // Reversal round a central island (TrafficGraph.hpp): dropped only where the inbound carriageway keeps another
    // way on and the outbound one another feeder, so every connected part of the network stays connected.
    auto islandTip = [&](int nd, int ei, int eo) {
      const Edge& A = edges[ei]; const Edge& B = edges[eo];
      if (!trafficgraph::islandReversal(A.oneway, A.ring, B.oneway, B.ring, edgeTurn(ei, eo))) return false;
      bool on = false, fed = false;
      for (int o : outE[nd]) on |= o != eo && o != A.rev && std::fabs(edgeTurn(ei, o)) <= trafficgraph::kIslandTurn;
      for (int i : inE[nd]) fed |= i != ei && edges[i].rev != eo && std::fabs(edgeTurn(i, eo)) <= trafficgraph::kIslandTurn;
      return on && fed;
    };
    for (int nd = 0; nd < int(nodePos.size()); nd++) {
      if (shut[nd]) continue;  // closed gate: its lanes end at the boom, for traffic and the autopilot alike
      for (int ei : inE[nd]) for (int eo : outE[nd]) {
        if (edges[ei].rev == eo) continue;
        if (islandTip(nd, ei, eo)) { islandCuts++; continue; }
        Edge& A = edges[ei]; Edge& B = edges[eo];
        for (int i = 0; i < A.nLanes; i++) {
          // lane mapping (i counted from the left)
          const Path& pa = paths[A.lane[i]];
          V2 tin = sampleAt(pa, pa.len).t, tout = sampleAt(paths[B.lane[0]], 0).t;
          float turn = wrap(yawOf(tout) - yawOf(tin));
          int j;
          int iR = A.nLanes - 1 - i;
          if (turn < -0.6f) { if (i != 0) continue; j = 0; }
          else if (turn > 0.6f) { if (iR != 0) continue; j = B.nLanes - 1; }
          else { j = B.nLanes - 1 - std::min(iR, B.nLanes - 1); }
          // The three through lanes at the Al Safliya split continue on
          // the right of the new fourth lane. Blend their half-lane shift
          // over the paved flare (LaneFlare.hpp). The ordinary 0.8 m cut
          // on each side steers the rear corner into the next traffic lane.
          const bool coast = A.nLanes == 3 && B.nLanes == 4 && A.oneway && B.oneway &&
              map.ways[A.way].id == 563391870 && map.ways[B.way].id == 563391876 &&
              std::fabs(turn) < .1f && j == i+1;
          // At Viva Bahriya the opposing carriageways pinch down to a
          // two-way road. Ease both centre lines around the median nose.
          const bool viva = A.nLanes == 1 && B.nLanes == 1 &&
              ((map.ways[A.way].id == 911474331 && map.ways[B.way].id == 251389616) ||
               (map.ways[A.way].id == 251389616 && map.ways[B.way].id == 911474330));
          makeConnector(nd, A.lane[i], B.lane[j], turn, nodeConns[nd],
                        coast ? Transition::Coast : viva ? Transition::Viva : Transition::Ordinary);
        }
      }
      // A lane barred from every turn here (the left lane of a one-way whose only exit is a right turn into a
      // roundabout, way 1854) was a trap: traffic parked at its end inside the junction, across the start of the
      // neighbouring lane's connector, and the queue behind deadlocked. Give such a lane the gentlest exit; it
      // shares the target lane with its neighbour, so the two connectors conflict and yield like any merge.
      for (int ei : inE[nd]) {
        const Edge& A = edges[ei];
        for (int i = 0; i < A.nLanes; i++) {
          const Path& pa = paths[A.lane[i]]; if (!pa.nexts.empty()) continue;
          int bo = -1; float bt = 0;
          for (int eo : outE[nd]) {
            if (A.rev == eo) continue;
            float t = wrap(yawOf(sampleAt(paths[edges[eo].lane[0]], 0).t) - yawOf(sampleAt(pa, pa.len).t));
            if (bo < 0 || std::fabs(t) < std::fabs(bt)) { bo = eo; bt = t; }
          }
          if (bo < 0) continue;
          const Edge& Bo = edges[bo]; int j = Bo.nLanes - 1 - std::min(A.nLanes - 1 - i, Bo.nLanes - 1);
          makeConnector(nd, A.lane[i], Bo.lane[j], bt, nodeConns[nd]);
        }
      }
    }
    for (int pi = 0; pi < int(paths.size()); pi++) {  // stop line: clear of the crossing carriageways
      Path& lp = paths[pi]; if (lp.conn) continue;
      const Edge& e = edges[lp.edge]; float st = 0, cross = 0;
      for (int c : lp.nexts) st = std::max(st, paths[c].inTrim);
      for (int e2 : inE[e.to]) if (e2 != lp.edge && e2 != e.rev) cross = std::max(cross, edges[e2].half);
      for (int e2 : outE[e.to]) if (e2 != lp.edge && e2 != e.rev) cross = std::max(cross, edges[e2].half);
      if (cross > 0) st = std::max(st, cross + 0.8f);
      lp.stopTrim = std::min(st, 0.6f * lp.len);
    }
    for (int nd = 0; nd < int(nodePos.size()); nd++) {
      auto& L = nodeConns[nd];
      for (size_t a = 0; a < L.size(); a++) for (size_t b = a + 1; b < L.size(); b++) {
        Path& ca = paths[L[a]]; Path& cb = paths[L[b]];
        if (ca.from == cb.from) continue;
        bool conf = ca.to == cb.to;
        for (size_t i = 0; i + 1 < ca.pts.size() && !conf; i++)
          for (size_t j = 0; j + 1 < cb.pts.size(); j++) if (segIntersect(ca.pts[i], ca.pts[i + 1], cb.pts[j], cb.pts[j + 1])) { conf = true; break; }
        if (conf) { ca.conflicts.push_back(L[b]); cb.conflicts.push_back(L[a]); }
      }
    }
  }

  static std::string vehicleAccess(const Way& w) {
    // The more specific vehicle tag overrides the general access tag.
    std::string access = w.get("motor_vehicle");
    if (access.empty()) access = w.get("vehicle");
    if (access.empty()) access = w.get("access");
    return access;
  }
  // How far a way is from a public through road: private compounds, driveways and aisles rank below streets.
  static int routeClass(const Way& w, bool restricted) {
    std::string hw = w.get("highway"), sv = w.get("service");
    int c = 0;
    if (hw == "service") c = (sv == "driveway" || sv == "parking_aisle" || sv == "drive-through" || sv == "emergency_access") ? 2 : 1;
    if (hw == "track") c = 2;
    if (restricted) c = std::max(c, 1);
    return c;
  }
  // Lane paths from which the car can keep driving indefinitely (Kosaraju, iterative). Dead-end spurs and the
  // lanes leading only into them fall outside it (there are no U-turn connectors), so the autopilot can look past the next junction.
  // gentleNet is the same over the graph without tight connectors: from there the car keeps driving on bends it can
  // follow. Marina Drive between Street 213 and the closed gate (way 1232, 12.9 m) reaches mainNet only through the
  // 113 deg hairpin back onto Street 213, so turning into it from Street 213 is no gentler than a tight exit.
  void buildMainNet() { mainNet = reachNet(false); gentleNet = reachNet(true); }
  // Roundabout metering. Each connected set of ring lanes and ring connectors is one roundabout; its capacity is the
  // number of cars that still leave a gap round it. A full ring whose every car follows the next cannot start again
  // (Marsa Malaz at -387,-613: eleven cars on an 88 m ring plus an entry car stood still for good), so an entry
  // waits while the ring holds its capacity, as drivers do at a congested roundabout.
  std::vector<int> ringComp; std::vector<int> ringCap;
  void buildRings() {
    int n = int(paths.size()); std::vector<int> up(n); for (int i = 0; i < n; i++) up[i] = i;
    auto find = [&](int a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; };
    for (int i = 0; i < n; i++) if (paths[i].conn && paths[i].ring) { up[find(paths[i].from)] = find(i); up[find(paths[i].to)] = find(i); }
    ringComp.assign(n, -1); std::unordered_map<int, int> id; std::vector<float> len_;
    for (int i = 0; i < n; i++) if (paths[i].ring) {
      auto it = id.try_emplace(find(i), int(len_.size())).first; if (it->second == int(len_.size())) len_.push_back(0);
      ringComp[i] = it->second; len_[it->second] += paths[i].conn ? paths[i].len : std::max(0.0f, paths[i].len - paths[i].inTrim - paths[i].outTrim);
    }
    // A ring set can span several touching roundabouts, so capacity and load are taken within kRingR of the entry.
    ringCap.assign(n, 0);
    std::vector<bool> hasExit(len_.size(), false);
    for (int i = 0; i < n; ++i) if (paths[i].conn && paths[paths[i].from].ring && !paths[i].ring)
      hasExit[ringComp[paths[i].from]] = true;
    for (int c = 0; c < n; c++) {
      const Path& C = paths[c]; if (!C.conn || C.ring || ringComp[C.to] < 0) continue;
      // ring length near the entry, sampled on a 3 m grid so coincident twin ways and connectors count once
      std::unordered_set<int64_t> cells; V2 e = C.pts.back();
      for (int i = 0; i < n; i++) if (ringComp[i] == ringComp[C.to] && !paths[i].conn)
        for (float s = 0; s < paths[i].len; s += 1.0f) {
          V2 q = sampleAt(paths[i], s).p; if (len(q - e) >= kRingR) continue;
          cells.insert((int64_t(std::floor(q.x / 3.0f)) << 32) ^ int64_t(uint32_t(int32_t(std::floor(q.z / 3.0f)))));
        }
      ringCap[c] = std::max(2, int(float(cells.size()) * 3.0f / 12.0f));
      // Some inner tracks have no diverging connector. Leave an extra
      // headway for a merge there, since no exit can open the next gap.
      if (!hasExit[ringComp[C.to]]) ringCap[c] = std::max(2, ringCap[c] - 1);
      // Give-way line clear of the ring: a car waiting at a short polygonal ring's entry had its nose inside the
      // circulating lane's corridor, so the ring stopped behind it while it waited for that ring to clear (Marsa Malaz
      // 4055 and 4059). Move the lane's stop back until both front corners keep kRingClear from every ring path.
      Path& A = paths[C.from]; if (A.ring) continue;
      const auto& lanes = edges[paths[C.to].edge].lane;
      float s = A.len - std::max(A.stopTrim, C.inTrim), lim = std::max(s - 8.0f, 0.4f * A.len);
      for (; s > lim; s -= 0.5f) {
        Smp sm = sampleAt(A, s); bool clear = true;
        for (float side : {-1.0f, 0.0f, 1.0f}) {
          V2 q = sm.p + perp(sm.t) * (side * HW);
          // The nose waiting for the inner lane must clear its outer
          // neighbour too, even when they are separate components.
          for (int i = 0; i < n && clear; i++) if (ringComp[i] >= 0 && len(paths[i].pts[0] - q) < 60.0f &&
              std::any_of(lanes.begin(), lanes.end(), [&](int l) { return ringComp[l] == ringComp[i]; }))
            for (size_t k = 0; k + 1 < paths[i].pts.size(); k++) if (segDist(q, paths[i].pts[k], paths[i].pts[k + 1]) < kRingClear) { clear = false; break; }
        }
        if (clear) break;
      }
      A.stopTrim = std::max(A.stopTrim, A.len - s);
    }
  }
  static constexpr float kRingR = 25.0f, kRingClear = 2.2f;
  // the roundabout a path belongs to or, for an entry connector, leads into
  int ringOf(int p) const { if (p < 0 || ringComp.empty()) return -1; return paths[p].conn ? ringComp[paths[p].to] : ringComp[p]; }
  bool ringFull(int self, int conn) const {
    int rc = ringOf(conn); if (rc < 0 || paths[conn].ring) return false;
    V2 e = paths[conn].pts.back();
    int load = 0; bool player = self == int(cars.size());
    for (size_t i = 0; i < cars.size(); i++) {
      const Car& c = cars[i];
      if (int(i) == self || len(c.p - e) > kRingR) continue;
      if (ringOf(c.path) != rc) {
        // Count a gap as taken once another driver can no longer stop
        // before entering. Opposite entries otherwise take the last gap
        // together, particularly across a second circulating lane.
        if (edges[paths[paths[conn].to].edge].nLanes > 1 &&
            c.nextConn >= 0 && ringOf(c.nextConn) == rc && c.speed > 0.5f &&
            paths[c.path].len - c.s - paths[c.nextConn].inTrim < c.hl + sq(c.speed) / 8.0f) ++load;
        continue;
      }
      // an entry car whose body already stands in the way of a stopped ring car goes; holding it locks the ring
      if (cars[i].leaderDbg == (player ? -1 : self) && cars[i].speed < 0.3f && cars[i].idle > 1.5f && paths[cars[i].path].ring) return false;
      load++;
    }
    if (!player && ap.lastPath >= 0 && ringOf(ap.lastPath) == rc && len(P.p - e) < kRingR && onPath(ap.lastPath, P.p).dist < 4.0f) load++;
    return load >= ringCap[conn];
  }
  std::vector<uint8_t> reachNet(bool noTight) const {
    const int n = int(paths.size());
    auto succ = [&](int p, std::vector<int>& o) { o.clear(); if (paths[p].conn) { if (paths[p].to >= 0 && !(noTight && paths[p].tight)) o.push_back(paths[p].to); } else o = paths[p].nexts; };
    std::vector<std::vector<int>> pred(n); std::vector<int> tmp;
    for (int p = 0; p < n; p++) { succ(p, tmp); for (int q : tmp) pred[q].push_back(p); }
    std::vector<int> order; order.reserve(n); std::vector<uint8_t> seen(n, 0);
    std::vector<std::pair<int, int>> st;
    for (int r = 0; r < n; r++) {
      if (seen[r]) continue;
      seen[r] = 1;
      st.push_back({r, 0});
      while (!st.empty()) {
        auto& [p, i] = st.back(); succ(p, tmp);
        if (i < int(tmp.size())) { int q = tmp[i++]; if (!seen[q]) { seen[q] = 1; st.push_back({q, 0}); } }
        else { order.push_back(p); st.pop_back(); }
      }
    }
    std::vector<int> comp(n, -1), size; std::vector<int> stack;
    for (int k = n - 1; k >= 0; k--) {
      int r = order[k]; if (comp[r] >= 0) continue;
      int id = int(size.size()); size.push_back(0); comp[r] = id; stack.push_back(r);
      while (!stack.empty()) { int p = stack.back(); stack.pop_back(); size[id]++; for (int q : pred[p]) if (comp[q] < 0) { comp[q] = id; stack.push_back(q); } }
    }
    // Seeds: every strongly connected part as large as a town block (or the largest one on a toy map). Then mark
    // everything that can reach a seed, so lanes that only feed the network still count.
    int big = size.empty() ? 0 : *std::max_element(size.begin(), size.end()), need = std::max(2, std::min(big, 16));
    std::vector<uint8_t> net(n, 0); stack.clear();
    for (int p = 0; p < n; p++) if (size[comp[p]] >= need) { net[p] = 1; stack.push_back(p); }
    while (!stack.empty()) { int p = stack.back(); stack.pop_back(); for (int q : pred[p]) if (!net[q]) { net[q] = 1; stack.push_back(q); } }
    return net;
  }

  static constexpr float kInside = 0.5f;  // connector centreline at least this far inside a carriageway edge
  int laneFits = 0, connFits = 0;          // diagnostics: lanes shifted off walls, connectors reshaped
  int islandCuts = 0;                      // diagnostics: reversals round an island nose left out (TrafficGraph.hpp)
  enum class Transition { Ordinary, Coast, Viva };
  void makeConnector(int nd, int pin, int pout, float turn, std::vector<int>& list,
                     Transition blend = Transition::Ordinary) {
    Path& A = paths[pin]; Path& B = paths[pout];
    float T = std::fabs(turn) < 0.1f ? 0.8f : 2.0f + 7.0f * std::sin(std::min(std::fabs(turn), 0.75f * PI) * 0.5f);
    if (blend == Transition::Coast) T = 7.f;
    if (blend == Transition::Viva) T = 10.5f;
    float tin = std::min(T, 0.45f * A.len), tout = std::min(T, 0.45f * B.len);
    Smp s0 = sampleAt(A, A.len - tin), s1 = sampleAt(B, tout);
    float d = len(s1.p - s0.p), k = clampf((blend == Transition::Viva ? .25f : .4f) * d, .3f, 20.f);
    Path C; C.conn = true; C.from = pin; C.to = pout; C.node = nd; C.inTrim = tin; C.outTrim = tout; C.turn = turn;
    C.speed = std::min(A.speed, B.speed); C.ring = A.ring && B.ring;
    bool enterRing = B.ring && !A.ring;
    C.prio = C.ring ? 0.0f : (enterRing ? 50.0f : (A.ring ? 0.5f : A.prio + (turn < -0.5f ? 0.5f : 0.0f)));
    V2 P0 = s0.p, P3 = s1.p;
    for (int i = 0; i <= 12; i++) C.h.push_back(s0.h + (s1.h - s0.h) * (i / 12.0f));
    auto bez = [&](float kk) {
      std::vector<V2> o; V2 P1 = P0 + s0.t * kk, P2 = P3 - s1.t * kk;
      for (int i = 0; i <= 12; i++) { float t = i / 12.0f, u = 1 - t; o.push_back(P0 * (u * u * u) + P1 * (3 * u * u * t) + P2 * (3 * u * t * t) + P3 * (t * t * t)); }
      return o;
    };
    auto radius = [](const std::vector<V2>& p) {
      float r = 1e9f;
      for (size_t i = 1; i + 1 < p.size(); i++) {
        V2 a = p[i - 1], b = p[i], c = p[i + 1]; float cr = std::fabs(cross(b - a, c - b));
        if (cr > 1e-6f) r = std::min(r, len(b - a) * len(c - b) * len(c - a) / (2 * cr));
      }
      return r;
    };
    // Shape (docs/RouteClearance.md): the default handles (0.4 of the chord) cut the inside of a sharp turn between
    // narrow ways off the paving (Hir Bil'arouq into Darb Al Andalus at 87,185: centre 0.9 m past the edge) and can
    // swing the body into a wall. Longer handles hug the two lanes to their crossing; shorter ones keep wide. Keep
    // the default while its centreline stays kInside within the carriageways and the body clear of ground solids,
    // else take the handle that is clear and deepest inside, not tighter than the default where that was drivable.
    C.pts = bez(k);
    // Include the 3.8 m one-way roundabouts as well as the ordinary lanes.
    const bool narrowRight = turn > 1.12f && edges[A.edge].half - A.off <= 1.91f && edges[B.edge].half - B.off <= 1.91f;
    if (!solids.empty() || narrowRight) {
      float inside; bool hit; sweepScore(C.pts, C.h, inside, hit);
      if (!solids.empty() && (hit || inside < kInside)) {
        float r0 = radius(C.pts), bestScore = std::min(inside, kInside) - (hit ? 5.0f : 0.0f);
        for (float f : {0.25f, 0.55f, 0.7f, 0.85f, 1.0f}) {
          std::vector<V2> cand = bez(clampf(f * d, 0.3f, 20.0f)); float in1; bool hit1; sweepScore(cand, C.h, in1, hit1);
          float r1 = radius(cand);
          if (r1 < std::min(r0, 3.0f) || (r0 >= 3.0f && r1 < 3.0f)) continue;
          float sc = std::min(in1, kInside) - (hit1 ? 5.0f : 0.0f);
          if (sc > bestScore + 0.02f) { bestScore = sc; C.pts = std::move(cand); inside = in1; hit = hit1; }
        }
        connFits++;
      }
      // Rear-axle pursuit cuts the inside of a narrow right turn. Where the fitted
      // curve has little margin, bring the target back by the axle-to-centre distance.
      // With room but a turn of 90 degrees or more, remove just the mean sampling overshoot.
      if (narrowRight && !hit) {
        if (turn > .5f*PI && inside < .25f) C.previewTrim = LB + kPilotStep;
        else if (inside < 0) C.previewTrim = LB + 0.5f * kPilotStep;
        else if (inside < 0.8f) C.previewTrim = LB;
        else if (turn >= 0.5f * PI) C.previewTrim = 0.5f * kPilotStep;
      } else if (!hit && turn < -1.8f && inside < .65f) C.previewTrim = .5f * kPilotStep;
    }
    rebuildCum(C);
    // Tightest circumradius along the curve. The Land Cruiser turns no tighter than about 5.4 m (steerMax 0.5 rad,
    // wheelbase 2.85 m). An exit off a polygonal ring (Marsa Malaz forecourt, 19143: 141 deg in 6 m, 1.7 m) or any
    // bend under 3 m cannot be followed: the car swings across the oncoming lane. The autopilot routes round them.
    float rmin = 1e9f;
    for (size_t i = 1; i + 1 < C.pts.size(); i++) {
      V2 a = C.pts[i - 1], b = C.pts[i], c = C.pts[i + 1]; float cr = std::fabs(cross(b - a, c - b));
      if (cr > 1e-6f) rmin = std::min(rmin, len(b - a) * len(c - b) * len(c - a) / (2 * cr));
    }
    C.tight = rmin < 3.0f || (std::fabs(turn) > 2.0f && rmin < 5.4f);
    int id = int(paths.size()); paths.push_back(std::move(C)); paths[pin].nexts.push_back(id); list.push_back(id);
  }

  // ---- static obstacles ----
  // A carriageway below the solid layer (a tunnel deck under 1.3 m, the gate in collide) neither cuts ground barriers
  // nor reserves surface parking above it.
  bool sunk(int i, V2 p) const { float t; segDist(p, rsegs[i].a, rsegs[i].b, &t); return rsegs[i].ha + (rsegs[i].hb - rsegs[i].ha) * t < -1.3f; }
  bool insideRoad(V2 p, float shrink) const {
    std::vector<int> q; roadGrid.query(p, 0, q);
    for (int i : q) if (segDist(p, rsegs[i].a, rsegs[i].b) < rsegs[i].half - shrink && !sunk(i, p)) return true;
    return false;
  }
  // A mapped edge (wall, shore, footprint) is solid except where a road crosses or runs over it: bridges over water,
  // gates in walls. Cut the edge into ~1 m pieces, drop those under a carriageway, merge the survivors.
  // A water bank never blocks a bridge deck: a bank edge meeting the deck at a slant would otherwise poke into
  // the outer lane by up to a metre.
  bool nearBridge(V2 p, float margin) const {
    std::vector<int> q; roadGrid.query(p, margin, q);
    for (int i : q) if (edges[rsegs[i].edge].bridge && segDist(p, rsegs[i].a, rsegs[i].b) < rsegs[i].half + margin) return true;
    return false;
  }
  // Doorways of the car parks at the end of a drive that stops short of the wall (src/GarageDoors.hpp).
  std::vector<garagedoors::Door> doors;
  bool inDoor(V2 p) const {
    for (const auto& d : doors) if (segDist(p, xz(d.a), xz(d.b)) < 0.05f) return true;
    return false;
  }
  void addSolidEdge(V2 a, V2 b, V2 n, bool two, bool water = false) {
    float L = len(b - a); if (L < 1e-3f) return;
    int k = std::max(1, int(std::ceil(L / 1.0f)));
    auto cut = [&](float t, float shrink = 0.3f) { V2 m = a + (b - a) * t; return insideRoad(m, shrink) || (water && nearBridge(m, 1.5f)) || inDoor(m); };
    // Pieces are judged at their midpoints; a run's open ends are then trimmed back to the carriageway edge, so a kept
    // piece cannot reach half a piece further into the carriageway (the old stub went up to 0.8 m in).
    auto edgeT = [&](float in, float out) { if (!cut(out, 0)) return out; for (int j = 0; j < 10; j++) { float h = 0.5f * (in + out); (cut(h, 0) ? out : in) = h; } return in; };
    int run = -1;
    for (int i = 0; i <= k; i++) {
      bool keep = i < k && !cut((i + 0.5f) / float(k));
      if (keep && run < 0) run = i;
      if (!keep && run >= 0) {
        float t0 = edgeT((run + 0.5f) / float(k), run ? (run - 0.5f) / float(k) : 0.0f), t1 = edgeT((i - 0.5f) / float(k), i < k ? (i + 0.5f) / float(k) : 1.0f);
        solids.push_back({a + (b - a) * t0, a + (b - a) * t1, n, two}); run = -1;
      }
    }
  }
  void addPoly(std::vector<V2> poly, bool freeOutside, bool isBuilding, bool water = false) {
    if (poly.size() < 3) return;
    bool ccw = polyArea(poly) > 0;
    for (size_t i = 0; i < poly.size(); i++) {
      V2 a = poly[i], b = poly[(i + 1) % poly.size()]; V2 d = norm(b - a);
      if (len(b - a) < 1e-3f) continue;
      V2 n = ccw ? V2{d.z, -d.x} : V2{-d.z, d.x};  // outward
      if (!freeOutside) n = -n;
      (void)isBuilding;
      addSolidEdge(a, b, n, false, water);
    }
  }
  // Tower 121. The drawn podium stands 9 to 15 m back from the mapped lot beside the drop-off ring. Lanes and bays are
  // still laid against the lot; standTower then swaps its edges for the drawn foot, which is what the car touches.
  static constexpr int64_t kTower121 = 539858476;
  struct TowerLot { size_t first = 0, last = 0; std::vector<V2> foot; } tower;  // the lot's run in solids, drawn plinth
  // The plinth as Gateway::tower and fitLobby (LandmarksGateway.hpp) place it, mirrored here without linking them.
  static std::vector<V2> towerFoot(const std::vector<V2>& lot) {
    constexpr float shoulder = 17.15f, corner = 14.65f, window = 8.2f, grow = 1.047f * 1.013f;
    constexpr float t = (46.7f - 0.041f) / 47.05f, yaw = 0.5f * PI + 0.163f;  // t: lobby taper at the plinth top
    V2 lo = lot[0], hi = lo;
    for (V2 p : lot) { lo = {std::min(lo.x, p.x), std::min(lo.z, p.z)}; hi = {std::max(hi.x, p.x), std::max(hi.z, p.z)}; }
    const V2 origin = (lo + hi) * 0.5f + V2{15.6f, 4.8f};
    std::vector<V2> face{{-corner, shoulder}}, foot;
    for (int k = -6; k <= 6; k++) { float x = k * (window / 6); face.push_back({x, shoulder + 1.46f * std::max(0.0f, 1 - x * x / (window * window))}); }
    face.push_back({corner, shoulder});
    for (int k = 0; k < 4; k++) for (V2 p : face) {
      const float a = -0.5f * PI * k;
      V2 q = (rgt2(a) * p.x - fwd2(a) * p.z) * grow;
      q.x = (q.x * (1 - t * (q.x > 0 ? 0.104f : 0.043f)) - t * 0.69f) * 1.119f;
      q.z = (q.z * (1 - t * (q.z > 0 ? 0.145f : 0.026f)) + t * 2.78f) * 1.016f;
      foot.push_back(origin + rgt2(yaw) * q.x - fwd2(yaw) * q.z);
    }
    return foot;
  }
  void standTower() {
    if (tower.foot.empty()) return;
    solids.erase(solids.begin() + std::ptrdiff_t(tower.first), solids.begin() + std::ptrdiff_t(tower.last));
    addPoly(tower.foot, true, true);
    solidGrid.clear();
    for (int i = 0; i < int(solids.size()); i++) solidGrid.addSeg(i, solids[i].a, solids[i].b);
  }
  void buildSolids(const MapData& map) {
    tower = {};
    doors = garagedoors::stubs(map);
    const Way* teatro = teatrofront::fit(map);
    const Way* court = nobilicourt::fit(map);
    for (const Way& w : map.ways) {
      std::vector<V2> pts;
      if (&w == court)
        for (Vec3 p : nobilicourt::Plan(w).outline()) pts.push_back(xz(p));
      for (size_t i = &w == court ? 2 : 0; i < w.pts.size(); ++i) pts.push_back(xz(w.pts[i]));
      if (&w == teatro) {
        const teatrofront::Wing wing(w);
        pts.insert(pts.begin() + 3, {xz(wing.south), xz(wing.north), xz(wing.heel)});
      }
      if (pts.empty()) continue;
      if (pts.size() == 1) {
        float rad = 0; std::string nat = w.get("natural");
        if (nat == "tree") rad = 0.4f; else if (w.get("barrier") == "bollard") rad = 0.2f; else if (w.get("highway") == "street_lamp") rad = 0.25f;
        if (rad > 0) { std::vector<V2> o; for (int k = 0; k < 8; k++) { float a = 2 * PI * k / 8; o.push_back(pts[0] + V2{std::cos(a), std::sin(a)} * rad); } addPoly(o, true, false); }
        continue;
      }
      if (!w.get("building").empty() && w.closed && w.get("building") != "roof") {
        podium::Ring island;
        const auto ground = podium::outline(map, w, island);
        const auto from = solids.size();
        if (!ground.empty()) {
          pts.clear();
          for (Vec3 p : island) pts.push_back(xz(p));
          if (!pts.empty()) addPoly(pts, true, true);
          pts.clear();
          for (Vec3 p : ground) pts.push_back(xz(p));
        }
        addPoly(pts, true, true);
        if (!ground.empty())
          for (auto i = from; i < solids.size(); ++i) solids[i].arcade = true;
        if (w.id == kTower121 && pts.size() > 2 && w.get("pearl") == "building")
          tower = {from, solids.size(), towerFoot(pts)};
        continue;
      }
      std::string nat = w.get("natural");
      if (nat == "water" && w.closed) { addPoly(pts, true, false, true); continue; }
      if (nat == "coastline") {
        size_t n = pts.size(); size_t cnt = w.closed ? n : n - 1;
        for (size_t i = 0; i < cnt; i++) {
          V2 a = pts[i], b = pts[(i + 1) % n]; if (len(b - a) < 1e-3f) continue; V2 d = norm(b - a);
          addSolidEdge(a, b, V2{d.z, -d.x}, false);  // land (free side) on the left of travel
        }
        continue;
      }
      std::string bar = w.get("barrier");
      if (bar == "wall" || bar == "fence" || bar == "hedge" || bar == "retaining_wall" || bar == "guard_rail" || bar == "jersey_barrier" || bar == "city_wall") {
        size_t n = pts.size(); size_t cnt = w.closed ? n : n - 1;
        for (size_t i = 0; i < cnt; i++) {
          V2 a = pts[i], b = pts[(i + 1) % n]; if (len(b - a) < 1e-3f) continue;
          addSolidEdge(a, b, perp(norm(b - a)), true);
        }
      }
    }
    for (V2 g : gates) {  // the boom: kerb to kerb across the widest road ending at the gate, two-sided, never cut
      float half = 0; V2 t{0, 0};
      for (const Edge& e : edges) {
        size_t n = e.pts.size(); bool f = len(e.pts[0] - g) < 0.05f, b = len(e.pts[n - 1] - g) < 0.05f;
        if ((f || b) && e.half > half) { half = e.half; t = f ? norm(e.pts[1] - e.pts[0]) : norm(e.pts[n - 1] - e.pts[n - 2]); }
      }
      if (half > 0) solids.push_back({g - perp(t) * (half + 0.3f), g + perp(t) * (half + 0.3f), t, true});
    }
    // Street 151. Closed gates and boundary walls share the visible wall line.
    if (rubbi::matches(map)) {
      for (int i = 0; i < rubbi::kPlots; ++i) {
        std::vector<V2> loop;
        for (auto p : rubbi::compound(i)) loop.push_back({p.x, p.z});
        addPoly(std::move(loop), true, true);
      }
    }
    for (int i = 0; i < int(solids.size()); i++) solidGrid.addSeg(i, solids[i].a, solids[i].b);
  }

  // ---- parked cars ----
  // Signed clearance of q from the nearest carriageway edge (negative = on it). Inside a mapped car park the aisle's
  // tagged width includes manoeuvring space beside the bays, so a bay car only has to stay clear of the aisle's lanes.
  float roadClear(V2 q, bool lot) const {
    std::vector<int> r; roadGrid.query(q, 0, r); float best = 1e9f;
    for (int i : r) {
      if (sunk(i, q)) continue;
      const Edge& e = edges[rsegs[i].edge];
      float half = (lot && e.aisle) ? std::min(rsegs[i].half, 0.5f * e.lw + 1.0f) : rsegs[i].half;
      best = std::min(best, segDist(q, rsegs[i].a, rsegs[i].b) - half);
    }
    return best;
  }
  // Bays (docs/Bays.md). The surfaces the Roads and Terrain layers draw, mirrored here without linking them: Roads lays a
  // 0.24 m kerb and a pavement band (pavementOf) beside each carriageway, aisles and driveways excepted; Terrain lays mapped
  // car parks as pavers at -0.035 m and bare land at -0.105 m. A bay car stands wholly on one of them, clear of the kerb
  // and pavement, lawns, beds and mapped footpaths, inside its bay outline, 0.2 m from its neighbours.
  static constexpr float kKerbW = 0.24f, kBayY = -0.035f, kLandY = -0.105f, kBodyGap = 0.2f, kBayOverhang = 0.3f;
  std::vector<std::array<float, 2>> edgeBand;         // kerb + pavement width left and right of each edge
  std::vector<std::vector<V2>> greenPolys, lotPolys; Grid greenGrid{32}, lotGrid{32};
  std::vector<std::pair<V2, V2>> footSegs; Grid footGrid{16};
  static void addBox(Grid& g, int id, const std::vector<V2>& p) {
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    for (V2 q : p) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z); }
    for (int x = g.cell(x0); x <= g.cell(x1); x++) for (int z = g.cell(z0); z <= g.cell(z1); z++) { auto& v = g.m[Grid::key(x, z)]; if (v.empty() || v.back() != id) v.push_back(id); }
  }
  static bool inAny(const std::vector<std::vector<V2>>& ps, const Grid& g, V2 q) {
    auto it = g.m.find(Grid::key(g.cell(q.x), g.cell(q.z)));
    if (it != g.m.end()) for (int i : it->second) if (pointInPoly(q, ps[i])) return true;
    return false;
  }
  void buildBayLayers(const MapData& map) {
    edgeBand.assign(edges.size(), {kKerbW, kKerbW});
    for (size_t i = 0; i < edges.size(); i++) if (edges[i].way >= 0) {
      const Pavement walk = pavementOf(map.ways[edges[i].way]);
      if (walk.left) edgeBand[i][0] += walk.width;
      if (walk.right) edgeBand[i][1] += walk.width;
      if (edges[i].rev >= 0 && int(i) > edges[i].rev) std::swap(edgeBand[i][0], edgeBand[i][1]);  // runs against its way
    }
    greenPolys.clear(); lotPolys.clear(); greenGrid.clear(); lotGrid.clear(); footSegs.clear(); footGrid.clear();
    for (const Way& w : map.ways) {
      std::string hw = w.get("highway");
      if (!w.closed && (hw == "footway" || hw == "path" || hw == "pedestrian" || hw == "cycleway" || hw == "steps"))
        for (size_t i = 1; i < w.pts.size(); i++) { footGrid.addSeg(int(footSegs.size()), xz(w.pts[i - 1]), xz(w.pts[i])); footSegs.push_back({xz(w.pts[i - 1]), xz(w.pts[i])}); }
      if (!w.closed || w.pts.size() < 3) continue;
      std::vector<V2> poly; for (Vec3 p : w.pts) poly.push_back(xz(p));
      std::string lu = w.get("landuse"), le = w.get("leisure"), na = w.get("natural"), am = w.get("amenity");
      if (am == "parking") { addBox(lotGrid, int(lotPolys.size()), poly); lotPolys.push_back(std::move(poly)); continue; }
      if (w.get("man_made") == "bridge" || le == "marina" || na == "reef" || !w.get("place").empty() || na == "water" || am == "parking_space") continue;
      bool green = le == "pitch" || le == "park" || le == "garden" || le == "golf_course" || le == "recreation_ground" || lu == "grass" ||
                   lu == "recreation_ground" || lu == "village_green" || lu == "meadow" || lu == "flowerbed" || na == "wood" || na == "scrub" ||
                   na == "grassland" || !w.get("golf").empty() || w.get("surface") == "grass";  // Terrain areaKind 1, 5, 6
      if (green) { addBox(greenGrid, int(greenPolys.size()), poly); greenPolys.push_back(std::move(poly)); }
    }
  }
  // What the renderer shows at q: 0 a carriageway (height in *h; aisle set when every road there is an aisle or driveway),
  // 1 a kerb and pavement band (pedestrian space), 2 bay ground (car-park pavers or land, *h), 3 the bare kerb of an
  // aisle or driveway (a bumper may hang over it, a tyre may not stand on it).
  int surfaceAt(V2 q, float* h, bool* aisle) const {
    std::vector<int> r; roadGrid.query(q, 8, r); int cls = 2; float deep = 1e9f; *aisle = true; *h = 0;  // 8 m: wide boulevards
    for (int i : r) {
      if (sunk(i, q)) continue;
      float t; float d = segDist(q, rsegs[i].a, rsegs[i].b, &t) - rsegs[i].half;
      const Edge& e = edges[rsegs[i].edge];
      if (d < 0) { cls = 0; if (!(e.aisle || e.minor == 2)) *aisle = false; if (d < deep) { deep = d; *h = rsegs[i].ha + (rsegs[i].hb - rsegs[i].ha) * t; } }
      else if (cls != 0) {
        const float band = edgeBand[rsegs[i].edge][dot(q - rsegs[i].a, perp(rsegs[i].b - rsegs[i].a)) > 0];
        if (d < band) cls = (cls == 1 || band > kKerbW + 1e-3f) ? 1 : 3;
      }
    }
    if (cls == 2) *h = inAny(lotPolys, lotGrid, q) ? kBayY : kLandY;
    return cls;
  }
  bool nearFootpath(V2 q, float r) const {
    std::vector<int> s; footGrid.query(q, r, s);
    for (int i : s) if (segDist(q, footSegs[i].first, footSegs[i].second) < r) return true;
    return false;
  }
  // A bay car's footing: every body sample off the kerb and pavement band, lawns and paths; all four tyres on one surface
  // (bay ground, or an aisle's asphalt). Sets y, pitch and roll from the tyre heights. False when the bay does not work.
  bool bayFooting(Obb o, const std::vector<V2>* bay, Pose& p) {
    for (float a : {-1.f, 0.f, 1.f}) for (float l : {-1.f, 0.f, 1.f}) {
      V2 q = o.c + o.f * (a * o.hl) + o.r * (l * o.hw); float h = 0; bool ai = false;
      if (surfaceAt(q, &h, &ai) == 1) return false;
      bool inBay = (bay && pointInPoly(q, *bay)) || inAny(lotPolys, lotGrid, q);
      if (!inBay && inAny(greenPolys, greenGrid, q)) return false;
      if (nearFootpath(q, 0.9f)) return false;
    }
    float wa = std::max(0.5f, o.hl - 0.8f), wl = std::max(0.3f, o.hw - 0.2f), y[4]; int c0 = -1, k = 0;
    for (float a : {1.f, -1.f}) for (float l : {-1.f, 1.f}) {
      float h = 0; bool ai = false; int c = surfaceAt(o.c + o.f * (a * wa) + o.r * (l * wl), &h, &ai);
      if ((c == 0 && !ai) || c == 1 || c == 3) return false;
      if (c0 >= 0 && c != c0) return false;
      c0 = c; y[k++] = h;
    }
    // y[0] front-left, y[1] front-right, y[2] rear-left, y[3] rear-right
    // one level under all four tyres (a deck may slope; a lot edge's 7 cm step to bare land may not be straddled)
    if (std::max({y[0], y[1], y[2], y[3]}) - std::min({y[0], y[1], y[2], y[3]}) > (c0 == 0 ? 0.25f : 0.03f)) return false;
    p.p.y = 0.25f * (y[0] + y[1] + y[2] + y[3]);
    p.pitch = std::atan2(0.5f * (y[0] + y[1] - y[2] - y[3]), 2 * wa);
    p.roll = std::atan2(0.5f * (y[0] + y[2] - y[1] - y[3]), 2 * wl);
    return true;
  }
  // Parking-only geometry, discarded after placement. The upper tower can
  // overlap the garage. Only its recessed ground-floor walls occupy bays.
  struct BayEdges {
    std::vector<Obb> walls;
    std::vector<std::vector<V2>> raised;
    Grid grid{12};
    void strip(std::vector<V2> p) {
      addBox(grid, int(raised.size()), p);
      raised.push_back(std::move(p));
    }
    void wall(V2 a, V2 b, V2 depth) {
      walls.push_back({(a + b + depth) * .5f, norm(b - a), norm(depth), len(b - a) * .5f, len(depth) * .5f + .01f});
    }
    void groundEdges(const MapData& map) {
      for (const Way& w : map.ways) {
        // Roads follows the unsmoothed survey through bends. Motion rounds
        // these nodes for traffic, which can expose the outside of the bend.
        if (w.get("service") == "parking_aisle" && trafficgraph::laneWay(w) && !isBridge(w) && !isTunnel(w)) {
          for (size_t j = 1; j + 1 < w.pts.size(); ++j) {
            V2 a = xz(w.pts[j-1]), b = xz(w.pts[j]), c = xz(w.pts[j+1]);
            V2 u = norm(b - a), v = norm(c - b);
            if (dot(u, v) > std::cos(.12f)) continue; // same cut as smoothLine
            float cut = std::min({.4f * len(b - a), .4f * len(c - b), 4.f});
            float side = (cross(u, v) > 0 ? -1.f : 1.f) * (roadHalfWidth(w) + kKerbW);
            V2 p = perp(u) * side, q = perp(v) * side;
            strip({b, b - u * cut + p, b + p, b + perp(norm(u + v)) * side, b + q, b + v * cut + q});
          }
        }
        if (!w.closed || w.pts.size() < 3) continue;
        // Districts::marinaBase at the overlap with garage 155286893.
        bool tower = w.id == 1053404362;
        bool pool = w.get("pearl") == "water" && (w.get("leisure") == "swimming_pool" || w.get("water") == "pool");
        if (!tower && !pool) continue;
        std::vector<V2> ring;
        for (Vec3 v : w.pts) ring.push_back(xz(v));
        float sign = polyArea(ring) > 0 ? 1.f : -1.f;
        for (size_t j = 0; j < ring.size(); ++j) {
          V2 a = ring[j], b = ring[(j + 1) % ring.size()];
          if (len(b - a) < .05f) continue;
          V2 in = perp(norm(b - a)) * sign;
          if (tower) wall(a, b, in * 1.76f);
          // Terrain draws a 30 cm coping outwards even for a level 2
          // pool. Its interior leaves the garage floor unobstructed.
          if (pool) strip({a, b, b - in * .30f, a - in * .30f});
        }
      }
    }
    struct Arm {
      V2 d; float half, band, limit, trim; bool aisle;
      const Way* way;
      int start, step;
      // The cut can fall on the next segment of a bending approach.
      std::pair<V2,V2> mouth(float side) const {
        float s = std::min(trim, limit);
        auto& points = way->pts;
        V2 p = xz(points[start]), dir = d;
        for (int i = start + step; i >= 0 && i < int(points.size()); i += step) {
          V2 q = xz(points[i]);
          float distance = len(q - p);
          if (distance < 1e-4f) continue;
          dir = (q - p) / distance;
          if (distance >= s) break;
          s -= distance; p = q;
        }
        return {p + dir * s + perp(dir) * (side * half), dir};
      }
    };
    BayEdges(const MapData& map, const std::vector<Edge>& roads, const std::vector<V2>& nodes) {
      groundEdges(map);
      std::vector<std::vector<Arm>> arms(nodes.size());
      for (int i = 0; i < int(roads.size()); ++i) {
        const Edge& e = roads[i];
        if (e.way < 0 || (e.rev >= 0 && i > e.rev)) continue;
        const Way& w = map.ways[e.way];
        const Pavement walk = pavementOf(w);
        const float band = kKerbW + (walk.left || walk.right ? walk.width : 0);
        if (isQanatCrest(w)) for (size_t j = 1; j < e.pts.size(); ++j) {
          // The west parapet projects beyond the kerb and footway.
          if (std::max(e.h[j-1], e.h[j]) <= .12f) continue;
          V2 n = perp(norm(e.pts[j] - e.pts[j-1]));
          if (n.x > 0) n = -n;
          V2 offset = n * (e.half + band);
          wall(e.pts[j-1] + offset, e.pts[j] + offset, n * .32f);
        }
        if (w.get("highway") != "service" || e.bridge || isTunnel(w)) continue;
        auto arm = [&](int node, int step) {
          for (int j = 0; j < int(w.pts.size()); ++j) {
            if (j + step < 0 || j + step >= int(w.pts.size()) || nodeKey(xz(w.pts[j])) != nodeKey(nodes[node])) continue;
            V2 dir = norm(xz(w.pts[j + step]) - nodes[node]);
            arms[node].push_back({dir, e.half, band, .45f * e.len, .5f, e.aisle, &w, j, step});
            break;
          }
        };
        arm(e.from, 1);
        arm(e.to, -1);
      }
      // At an aisle junction the kerb cuts across the space between the
      // straight arms. Match Roads' 3 m service return and shared trim at
      // each mouth. Only the tyre patches need to avoid this low strip.
      for (size_t node = 0; node < arms.size(); ++node) {
        auto& ends = arms[node];
        if (ends.size() < 3 || std::none_of(ends.begin(), ends.end(), [](auto& a) { return a.aisle; })) continue;
        std::sort(ends.begin(), ends.end(), [](const Arm& a, const Arm& b) { return yawOf(a.d) < yawOf(b.d); });
        for (size_t k = 0; k < ends.size(); ++k) {
          Arm& a = ends[k]; Arm& b = ends[(k + 1) % ends.size()];
          float s = cross(a.d, b.d), c = dot(a.d, b.d);
          if (s <= .001f || c < -.995f) continue;
          float t = 3.f * (1 + c) / s;
          a.trim = std::max(a.trim, (b.half + c * a.half) / s + t);
          b.trim = std::max(b.trim, (a.half + c * b.half) / s + t);
        }
        for (size_t k = 0; k < ends.size(); ++k) {
          const Arm& a = ends[k]; const Arm& b = ends[(k + 1) % ends.size()];
          if (cross(a.d, b.d) <= .001f || dot(a.d, b.d) < -.995f) continue;
          V2 origin = nodes[node];
          auto [p, u] = a.mouth(1);
          auto [q, v] = b.mouth(-1);
          float s = cross(u,v);
          if (s <= .001f) continue;
          V2 mid = p + u * (cross(q-p,v) / s);
          if (dot(p - mid, u) <= 0 || dot(q - mid, v) <= 0) continue;
          // The footway splays between the two approach widths. Using
          // the wider band throughout would cut into adjacent aisle bays.
          V2 start = p + perp(u) * a.band, span = q - perp(v) * b.band - start;
          std::vector<V2> apron{origin};
          for (int j = 0; j <= 8; ++j) {
            float t = j / 8.f;
            V2 x = p * ((1-t)*(1-t)) + mid * (2*t*(1-t)) + q * (t*t);
            V2 tangent = (mid - p) * (1-t) + (q - mid) * t;
            V2 n = -perp(norm(tangent));
            float det = cross(n, span);
            float w = std::fabs(det) > 1e-4f ? cross(start - x, span) / det : a.band;
            apron.push_back(x + n * clampf(w, kKerbW, std::max(a.band, b.band)));
          }
          strip(std::move(apron));
        }
      }
    }
  };
  bool supported(const BayEdges& extra, const Obb& o, const TrafficCar& car) const {
    for (const Obb& wall : extra.walls) {
      V2 n; float depth;
      if (satObb(o, wall, n, depth)) return false;
    }
    const float sr = std::sin(car.pose.roll), cr = std::cos(car.pose.roll);
    const float sp = std::sin(car.pose.pitch), cp = std::cos(car.pose.pitch);
    for (int i = 0; i < 4; ++i) {
      Vec3 w = parking::patch(car.style, i);
      V2 q = o.c + o.r * (w.x * cr) + o.f * (w.x * sr * sp - w.z * cp);
      float h; bool aisle;
      int surface = surfaceAt(q, &h, &aisle);
      float y = car.pose.p.y - w.z * sp - w.x * sr * cp;
      if (surface == 1 || surface == 3 || (surface == 0 && !aisle) ||
          std::fabs(h - y) > .02f || (surface != 0 && inAny(extra.raised, extra.grid, q))) return false;
    }
    return true;
  }
  bool addParked(V2 c, float yaw, uint32_t style, bool lot = false, const std::vector<V2>* bay = nullptr,
                 const BayEdges* check = nullptr, int replace = -1) {
    bool isBay = bay != nullptr;
    CarDims d = kDims[style % kCarStyles];
    Obb o = mkObb(c, yaw, d.length * 0.5f, d.width * 0.5f);
    V2 cs[4]; corners(o, cs);
    for (V2 q : cs) { if (roadClear(q, lot) < -0.1f) return false; }
    // corners alone pass a car lying across a narrow aisle: its middle must be clear too
    for (float f : {-0.5f, 0.0f, 0.5f}) if (roadClear(c + o.f * (f * o.hl), lot) < -0.1f) return false;
    std::vector<int> qb; solidGrid.query(c, 4, qb);
    for (int i : qb) { V2 n; float dp; if (satSeg(o, solids[i], n, dp, true)) return false; }
    Obb og = mkObb(c, yaw, o.hl + kBodyGap, o.hw + kBodyGap);  // kBodyGap of air to every neighbour
    std::vector<int> qp; parkGrid.query(c, 7, qp);
    for (int i : qp) { V2 n; float dp; if (satObb(isBay ? og : o, parkedObb[i], n, dp)) return false; }
    TrafficCar t; t.pose.p = {c.x, 0, c.z}; t.pose.yaw = yaw; t.style = style;
    if (isBay && !bayFooting(o, bay, t.pose)) return false;
    if (check && !supported(*check, o, t)) return false;
    int id = replace < 0 ? int(parkedPub.size()) : replace;
    if (replace < 0) { parkedPub.push_back(t); parkedObb.push_back(o); }
    else { parkedPub[id] = t; parkedObb[id] = o; }
    indexParked(id);
    return true;
  }
  void indexParked(int id) {
    const Obb& o = parkedObb[id]; V2 c = o.c;
    parkGrid.add(id, c);
    parkGrid.add(id, c + o.f * o.hl); parkGrid.add(id, c - o.f * o.hl);
  }
  static bool nearBay(V2 q, const std::vector<V2>& poly) {
    if (pointInPoly(q, poly)) return true;
    for (size_t i = 0; i < poly.size(); i++) if (segDist(q, poly[i], poly[(i + 1) % poly.size()]) < kBayOverhang) return true;
    return false;
  }
  struct Retry { int id; const Way* way; V2 centre, axis; };
  void refitBays(const std::vector<Retry>& retries, const BayEdges& extra) {
    if (retries.empty()) return;
    // Reserve all good bookings before trying alternatives, including cars
    // later in the row. Keep each successful refit in its original slot.
    std::vector<bool> vacant(parkedPub.size());
    for (const Retry& r : retries) vacant[r.id] = true;
    parkGrid.clear();
    for (int i = 0; i < int(parkedPub.size()); ++i) if (!vacant[i]) indexParked(i);
    // Search from the chosen position in 5 cm steps. Cover both ends of
    // the original ±1.20 m search plus 12 cm slack. The narrowest hatch
    // (1.70 m) has at most 45 cm either side in its 2.60 m bay.
    constexpr float step = .05f, longitudinal = 1.32f, halfBay = 1.30f;
    std::vector<V2> shifts;
    for (int i = -52; i <= 52; ++i) for (int j = -9; j <= 9; ++j) shifts.push_back({i * step, j * step});
    std::stable_sort(shifts.begin(), shifts.end(), [](V2 a, V2 b) { return dot(a,a) < dot(b,b); });
    for (const Retry& r : retries) {
      const TrafficCar original = parkedPub[r.id];
      const Obb o = parkedObb[r.id];
      std::vector<V2> poly;
      for (Vec3 v : r.way->pts) poly.push_back(xz(v));
      bool lot = r.way->get("amenity") == "parking";
      std::vector<uint32_t> order{original.style};
      for (uint32_t s = 0; s < kCarStyles; ++s) if (kDims[s].length < kDims[original.style].length) order.push_back(s);
      std::stable_sort(order.begin(), order.end(), [](uint32_t a, uint32_t b) { return kDims[a].length > kDims[b].length; });
      for (uint32_t style : order) {
        auto d = kDims[style];
        V2 across = perp(r.axis);
        float half = .5f * (d.width * std::fabs(dot(o.r, across)) + d.length * std::fabs(dot(o.f, across)));
        for (V2 shift : shifts) {
          V2 q = o.c + r.axis * shift.x + across * shift.z;
          if (std::fabs(dot(q - r.centre, r.axis)) > longitudinal || std::fabs(shift.z) + half > halfBay || !pointInPoly(q, poly)) continue;
          V2 cs[4]; corners({q, o.f, o.r, d.length * .5f, d.width * .5f}, cs);
          if (!std::all_of(cs, cs + 4, [&](V2 v) { return nearBay(v, poly); })) continue;
          if (!addParked(q, original.pose.yaw, style, lot, &poly, &extra, r.id)) continue;
          if (style == original.style) parkedPub[r.id].id = original.id;
          vacant[r.id] = false;
          break;
        }
        if (!vacant[r.id]) break;
      }
    }
    if (std::none_of(vacant.begin(), vacant.end(), [](bool v) { return v; })) return;
    parkGrid.clear();
    int count = 0;
    for (int i = 0; i < int(parkedPub.size()); ++i) if (!vacant[i]) {
      parkedPub[count] = parkedPub[i]; parkedObb[count] = parkedObb[i];
      indexParked(count++);
    }
    parkedPub.resize(count); parkedObb.resize(count);
  }
  void buildParked(const MapData& map) {
    buildBayLayers(map);
    BayEdges extra(map, edges, nodePos);
    std::vector<Retry> retries;
    auto check = [&](const Way& way, V2 centre, V2 axis) {
      if (!supported(extra, parkedObb.back(), parkedPub.back()))
        retries.push_back({int(parkedPub.size()) - 1, &way, centre, axis});
    };
    for (int wi = 0; wi < int(map.ways.size()); wi++) {
      const Way& w = map.ways[wi];
      if (trafficgraph::laneWay(w) && !isBridge(w) && !isTunnel(w)) {
        bool R = false, L = false;
        for (const char* k : {"parking:lane:right", "parking:both", "parking:right"}) { std::string v = w.get(k); if (!v.empty() && v != "no" && v != "no_parking" && v != "no_stopping" && v != "separate") R = true; }
        for (const char* k : {"parking:lane:left", "parking:both", "parking:left"}) { std::string v = w.get(k); if (!v.empty() && v != "no" && v != "no_parking" && v != "no_stopping" && v != "separate") L = true; }
        if (!R && !L) continue;
        float off = roadHalfWidth(w) + 1.1f;
        float acc = 0; size_t n = w.pts.size();
        for (size_t i = 0; i + 1 < n; i++) {
          V2 a = xz(w.pts[i]), b = xz(w.pts[i + 1]); float l = len(b - a); if (l < 1e-3f) continue; V2 d = (b - a) / l;
          float yaw = yawOf(d);
          for (float s = std::fmod(acc, 6.4f) == 0 ? 0.0f : 6.4f - std::fmod(acc, 6.4f); s < l; s += 6.4f) {
            V2 c = a + d * s; int64_t key = int64_t(std::llround(c.x)) * 73856093 ^ int64_t(std::llround(c.z)) * 19349663;
            for (int side = 0; side < 2; side++) {
              if (side == 0 && !R) continue;
              if (side == 1 && !L) continue;
              uint32_t h = hash32(uint64_t(w.id), uint64_t(key) + side);
              if ((h & 1023) / 1024.0f > 0.55f) continue;
              if (s < 9 || l - s < 9) { if (cnt_isJunction(a, b, s, l)) continue; }
              V2 pos = c + perp(d) * (side == 0 ? off : -off);
              addParked(pos, side == 0 ? yaw : yaw + PI, (h >> 12) % kCarStyles);
            }
          }
          acc += l;
        }
      } else if (w.get("amenity") == "parking_space" && w.closed && w.pts.size() >= 3) {
        std::vector<V2> poly; for (Vec3 p : w.pts) poly.push_back(xz(p));
        float area = std::fabs(polyArea(poly)); if (area < 6 || area > 40) continue;
        V2 c{0, 0}; for (V2 q : poly) c = c + q; c = c / float(poly.size());
        V2 best{1, 0}; float bl = 0;
        for (size_t i = 0; i < poly.size(); i++) { V2 d = poly[(i + 1) % poly.size()] - poly[i]; if (len(d) > bl) { bl = len(d); best = norm(d); } }
        uint32_t h = hash32(uint64_t(w.id), 77);
        if ((h & 1023) / 1024.0f > 0.6f) continue;
        if (addParked(c, yawOf(best) + ((h >> 20) % 10 < 3 ? PI : 0.f), (h >> 12) % kCarStyles, false, &poly))
          check(w, c, best);
      } else if (w.get("amenity") == "parking" && w.closed && w.pts.size() >= 3) {
        // Qanat courtyards cover basement decks. Only explicit surface bays belong above them.
        if (w.get("parking") == "underground" || w.get("location") == "underground") continue;
        std::vector<V2> poly; for (Vec3 p : w.pts) poly.push_back(xz(p));
        if (std::fabs(polyArea(poly)) > 60000) continue;
        V2 best{1, 0}; float bl = 0;
        for (size_t i = 0; i < poly.size(); i++) { V2 d = poly[(i + 1) % poly.size()] - poly[i]; if (len(d) > bl) { bl = len(d); best = norm(d); } }
        V2 pr = perp(best); float minA = 1e9f, maxA = -1e9f, minB = 1e9f, maxB = -1e9f;
        for (V2 q : poly) { minA = std::min(minA, dot(q, best)); maxA = std::max(maxA, dot(q, best)); minB = std::min(minB, dot(q, pr)); maxB = std::max(maxB, dot(q, pr)); }
        const float yaw = yawOf(pr);
        // A body may reach kBayOverhang past a mapped outline (outlines sit up to a metre off the survey), never further:
        // the old 1 m let cars nose into the hedge and planter strip along Street 201 (first4k/k1) and onto lawns.
        // Bays 2.6 m wide in rows 5.6 m deep (2.5 x 5.5 m painted bay plus tolerance), so the longest style (5.3 m) keeps
        // 0.3 m off the car behind; the old 5.2 m rows put 5.3 m cars nose to tail.
        for (float a = minA + 1.3f; a < maxA; a += 2.6f) for (float b = minB + 2.8f; b < maxB; b += 5.6f) {
          V2 c = best * a + pr * b;
          if (!pointInPoly(c, poly)) continue;
          uint32_t h = hash32(uint64_t(w.id), uint64_t(std::llround(a * 10)) * 7919 + uint64_t(std::llround(b * 10)));
          // In the Street 201 survey, deliveries and residents share the
          // first dozen bays beside the pale-blue building. Number them
          // northwards irrespective of the polygon's winding.
          const int bay = w.id == 1034551142 ? int(std::lround((-772.2f - c.z) / 2.468f)) : -1;
          static constexpr int row[] = {7, 0, 2, 0, 4, 7, 0, -1, 1, 7, 0, 3, 7};
          const bool surveyed = bay >= 0 && bay < int(sizeof(row) / sizeof(row[0]));
          if (surveyed ? row[bay] < 0 : (h & 1023) / 1024.0f > 0.55f) continue;
          // most drive in nose first; about one in four reversed in; a few centimetres and under a degree of slack
          float cyaw = yaw + (((h >> 20) & 3) == 0 ? PI : 0.f) + 0.018f * (float((h >> 22) & 255) / 127.5f - 1.f);
          float slack = 0.12f * (float((h >> 30) & 3) / 1.5f - 1.f);
          // The drawn style first; a bay too shallow for it takes the next shorter styles (a hatchback in the short end).
          uint32_t first = surveyed ? uint32_t(row[bay]) : (h >> 12) % kCarStyles;
          if (surveyed && (std::sin(cyaw) < 0) != (bay == 0 || bay == 1 || first == 2 || bay == 4 || bay == 6 || bay == 8 || bay == 9 || bay == 11))
            cyaw = wrap(cyaw + PI);
          if (surveyed && first == 2) {
            // Square to the hedge. Bay 2 fits at 30.2-33.0 cm east of
            // centre, between two samples of the usual 5 cm search.
            cyaw = std::sin(yaw) < 0 ? yaw : wrap(yaw+PI);
            slack = pr.x > 0 ? .015f : -.015f;
          }
          uint32_t order[kCarStyles]; int no = 0; order[no++] = first;
          for (int t = 0; t < 2; t++) {
            int pick = -1;
            for (uint32_t s = 0; s < kCarStyles; s++) {
              bool used = false; for (int u = 0; u < no; u++) used |= order[u] == s;
              if (!used && kDims[s].length < kDims[order[no - 1]].length - 0.05f && (pick < 0 || kDims[s].length > kDims[pick].length)) pick = int(s);
            }
            if (pick >= 0) order[no++] = uint32_t(pick);
          }
          bool placed = false;
          for (int u = 0; u < no && !placed; u++) {
            uint32_t style = order[u]; CarDims cd = kDims[style];
            V2 bestC{}; float bestClr = -1e9f;
            // Smallest shift first; clearance beyond 0.5 m earns nothing, so a roadless lot keeps its grid (no blanket -1.2 m).
            for (int j = 0; j <= (surveyed ? 48 : 16); j++) {
              float sh = slack + (surveyed ? .05f : .15f) * float((j + 1) / 2) * (j % 2 ? 1.0f : -1.0f);
              V2 cc = c + pr * sh; if (!pointInPoly(cc, poly)) continue;
              Obb o = mkObb(cc, cyaw, 0.5f * cd.length, 0.5f * cd.width); V2 cs[4]; corners(o, cs);
              bool ok = true; float clr = std::min(0.5f, roadClear(cc, true));
              for (V2 q : cs) { if (!nearBay(q, poly)) ok = false; clr = std::min(clr, roadClear(q, true)); }
              if (surveyed) {
                // Try the actual wheel contact at 5 cm intervals before
                // giving up on the van and substituting a shorter car.
                if (ok && clr >= -.1f && addParked(cc, cyaw, style, true, &poly)) { placed = true; break; }
                continue;
              }
              if (ok && clr > bestClr + 1e-3f) { bestClr = clr; bestC = cc; }
            }
            if (surveyed) continue;
            if (bestClr > -1e8f) placed = addParked(bestC, cyaw, style, true, &poly);
          }
          // Video 01 Q_0866 shows the ivory and navy saloons backed up to
          // the grass before the vans. Keep fallbacks on ordinary paint.
          if (placed && (bay == 0 || bay == 1 || bay == 2 || bay == 8) && parkedPub.back().style == first)
            parkedPub.back().id = 20100u + uint32_t(bay);
          if (placed) check(w, c, pr);
        }
      }
    }
    // Append after the ordinary pass. Keep its order, colours and random
    // streams intact, and use the same body dimensions and collision grid.
    // Marina Drive residential court (docs/MarinaParking.md): flat stalls on
    // the court plane, so no bay footing against generic land.
    for (const auto& b : marinaparking::placements(map))
      if (addParked({b.centre.x, b.centre.z}, b.yaw, b.style)) parkedPub.back().pose.p.y = b.centre.y;
    if (marsa_forecourt::present(map)) {
      Vec3 p = marsa_forecourt::cruiser();
      if (addParked(xz(p), yawOf(xz(marsa_span::axis)), 1)) parkedPub.back().pose.p.y = p.y;
    }
    if (court) for (const auto& b : arrivalparking::bays) {
      if (addParked({b.x,b.z}, b.degrees * regis::radians, b.style)) {
        parkedPub.back().pose.p.y = regis::upper.y;
        court->bays.push_back(parkedObb.back());
      }
    }
    refitBays(retries, extra);
  }
  bool cnt_isJunction(V2 a, V2 b, float s, float l) {  // is either end of the segment a junction (near another road)?
    V2 d = norm(b - a); V2 pt = (s < 9) ? a : b; (void)d; (void)l;
    std::vector<int> q; roadGrid.query(pt, 0, q);
    int ways = 0; std::unordered_set<int> seen;
    for (int i : q) if (segDist(pt, rsegs[i].a, rsegs[i].b) < 0.3f) seen.insert(edges[rsegs[i].edge].way);
    ways = int(seen.size());
    return ways >= 2;
  }

  // ===========================================================================================
  // surface queries
  std::function<bool(Vec3)> surface;  // the drawn carriageway, when the app supplies it (Motion::setRoadSurface)
  bool onRoadXZ(V2 q, float y) {
    if (hasRegisDrive && regis::contains({q.x, 0, q.z})) return true;
    if (court && court->paved(q)) return !court->inBay(q);
    roadGrid.query(q, 0, qbuf);
    for (int i : qbuf) if (segDist(q, rsegs[i].a, rsegs[i].b) <= rsegs[i].half + 0.25f) return true;
    // The end of the mapped line lies inside the flared turning head.
    if (hasRasSaihanHead && turning::contains(q.x, q.z)) return true;
    // So do the rounded corners of a junction and a lane that opens or closes: only the road layer knows them.
    return surface && surface({q.x, y, q.z});
  }
  // The hint (usually last tick's height) picks the deck at stacked roads. A segment the point has run past only
  // offers its clamped end height, which on a climb sits below the road ahead by grade x overrun. Without a cost
  // for that overrun the lagging hint keeps choosing the station behind and the car snaps up once it drops out of
  // range (0.27 m on the Gewan ramp). kOverrun must exceed any grade; deck separations (>5 m) still win on height.
  static constexpr float kOverrun = 0.5f;
  float groundH(V2 q, float hint) {
    float deck;
    if (hasRegisDrive && regis::sample({q.x, 0, q.z}, deck)) return deck;
    if (court && court->paved(q)) return regis::upper.y;
    roadGrid.query(q, 0, qbuf);
    float best = 0, bc = 1e9f; int edge = -1;
    for (int i : qbuf) {
      float t; float d = segDist(q, rsegs[i].a, rsegs[i].b, &t);
      if (d > rsegs[i].half + 2.5f) continue;
      V2 ab = rsegs[i].b - rsegs[i].a; float l = len(ab);
      float run = l > 1e-6f ? dot(q - rsegs[i].a, ab) / l : 0, over = std::max(0.0f, std::max(-run, run - l));
      float h = rsegs[i].ha + (rsegs[i].hb - rsegs[i].ha) * t, c = std::fabs(h - hint) + d * 0.02f + over * kOverrun;
      if (c < bc) { bc = c; best = h; edge = rsegs[i].edge; }
    }
    // Choose the tier first. A driveway's shoulder can win on the height
    // hint while the wheel is still on the through carriageway.
    if (edge >= 0 && edges[edge].canal) return canal.height({q.x,0,q.z},best);
    return best;
  }

  // ===========================================================================================
  // player vehicle (Land Cruiser 300: 4.95 x 1.98 m, 2.7 t, 3.5 V6 twin turbo 305 kW / 650 Nm, 10 speed auto, AWD)
  static constexpr float M = 2700, IZ = 5200, LA = 1.40f, LB = 1.45f, WB = 2.85f, RW = 0.40f, CGH = 0.80f, FD = 3.45f, G = 9.81f;
  static float torqueAt(float rpm) {
    static const float r[] = {700, 1200, 1600, 2400, 3600, 4400, 5200, 5800, 6400}, t[] = {300, 480, 650, 650, 640, 610, 560, 480, 330};
    if (rpm <= r[0]) return t[0];
    if (rpm >= r[8]) return t[8];
    int i = 0; while (rpm > r[i + 1]) i++;
    float f = (rpm - r[i]) / (r[i + 1] - r[i]); return t[i] + (t[i + 1] - t[i]) * f;
  }
  static float steerMax(float u) { float a = std::fabs(u) / 7.0f; return 0.50f / (1 + a * a); }

  void resetPlayer(V2 pos, float yaw, float hintY = 0) {
    P = Player(); P.p = pos; P.yaw = yaw; P.y = groundH(pos, hintY); P.wasOn = onRoadXZ(pos, P.y);
    tel = Telemetry(); updatePose();
  }

  void gearbox(float h, float wheelRpm) {
    P.shiftCool -= h; P.shiftT -= h;
    if (P.reverse) { P.gear = 1; return; }
    auto rpmIn = [&](int g) { return wheelRpm * gearRatio(g) * FD; };
    if (P.shiftCool > 0) return;
    float thr = P.thr;
    float up = 2100 + thr * 3300, dn = 1050 + thr * 1250 + (P.brk > 0.2f ? 500.0f : 0.0f);
    if (P.gear < 10 && rpmIn(P.gear) > up && rpmIn(P.gear + 1) > 1250) { P.gear++; P.shiftT = 0.28f; P.shiftCool = 0.8f; }
    else if (P.gear > 1 && (rpmIn(P.gear) < dn || (thr > 0.85f && rpmIn(P.gear) < 2600)) && rpmIn(P.gear - 1) < 5400) { P.gear--; P.shiftT = 0.22f; P.shiftCool = 0.45f; }
  }
  static float gearRatio(int g) { static const float r[10] = {4.77f, 3.32f, 2.72f, 2.17f, 1.80f, 1.50f, 1.24f, 1.00f, 0.80f, 0.65f}; return r[std::clamp(g, 1, 10) - 1]; }

  void playerSub(float h, const Controls& c) {
    Player& p = P;
    float thrIn = clampf(c.throttle, 0, 1), brkIn = clampf(c.brake, 0, 1), turn = clampf(c.turn, -1, 1);
    p.thr = approach(p.thr, thrIn, (thrIn > p.thr ? 3.2f : 6.0f) * h);
    p.brk = approach(p.brk, brkIn, (brkIn > p.brk ? 5.5f : 9.0f) * h);
    bool onRd = onRoadXZ(p.p, p.y);
    if (p.wasOn && !onRd && std::fabs(p.u) > 1.0f) {  // kerb: pitch/roll kick
      V2 f = fwd2(p.yaw), rg = rgt2(p.yaw); float k = clampf(std::fabs(p.u) * 0.012f, 0.03f, 0.35f);
      p.pitchV += k * 0.6f; p.rollV += (dot(f * p.u + rg * p.v, rg) >= 0 ? 1 : -1) * k;
    } else if (!p.wasOn && onRd && std::fabs(p.u) > 1.0f) { p.pitchV += 0.1f * clampf(std::fabs(p.u) * 0.05f, 0, 1); }
    p.wasOn = onRd;
    float mu = onRd ? 1.0f : 0.75f, crr = onRd ? 0.012f : 0.032f;
    // steering
    float av = std::fabs(p.u), dmax = steerMax(p.u), target = turn * dmax;
    float rate = 0.85f / (1 + av / 12) + 0.25f;
    if (std::fabs(target) < std::fabs(p.steer)) rate *= 1.7f;
    if (turn == 0) rate = 1.2f + 0.05f * av;
    p.steer = approach(p.steer, target, rate * h);
    p.steer = clampf(p.steer, -std::max(dmax, std::fabs(target)), std::max(dmax, std::fabs(target)));
    // gear selection
    if (c.reverse && p.u < 1.5f) p.reverse = true; else if (!c.reverse && p.u > -1.5f) p.reverse = false;
    float wheelRpm = av / RW * 9.5493f;
    gearbox(h, wheelRpm);
    float ratio = (p.reverse ? 3.6f : gearRatio(p.gear)) * FD;
    float rpmW = wheelRpm * ratio;
    float lock = (p.gear <= 2 || p.reverse) ? 750 + p.thr * 1900 : 750;
    float rpmE = std::max(rpmW, lock);
    p.rpm += (rpmE - p.rpm) * std::min(1.0f, 12 * h);
    float conv = 1 + 0.7f * std::max(0.0f, 1 - rpmW / 1600);
    float thrE = std::pow(p.thr, 1.15f);
    float Tq = torqueAt(p.rpm) * thrE * conv;
    float dirSign = p.reverse ? -1.0f : 1.0f;
    float drive = Tq * ratio * 0.78f / RW * dirSign;
    if (p.reverse && p.u > 2) drive = 0;
    if (p.reverse) drive *= clampf((8.0f - av) / 2.0f, 0, 1);
    if (p.shiftT > 0) drive *= 0.15f;
    float lim = clampf(1 - (std::fabs(p.u) - 57.0f) / 2.0f, 0, 1); if (p.u * dirSign > 0) drive *= lim;
    float engBrake = (1 - p.thr) * (40 + 0.02f * p.rpm) * ratio * 0.9f / RW;
    float sgnU = std::tanh(p.u / 0.5f);
    if (p.thr < 0.5f && std::fabs(p.u) > 0.5f) drive -= engBrake * sgnU * (1 - p.thr * 2) * 0.6f;
    if (p.thr < 0.04f && p.brk < 0.04f && !c.handbrake && av < 2.2f) drive += dirSign * 1300.0f * (1 - av / 2.2f);
    float driveCap = mu * M * G * 0.95f; drive = clampf(drive, -driveCap, driveCap);
    // axle loads and forces
    float Fzf = clampf(M * G * LB / WB - M * p.aLong * CGH / WB, 0.25f * M * G, 0.75f * M * G), Fzr = M * G - Fzf;
    float brakeF = p.brk * 29500.0f;
    float bf = std::min(brakeF * 0.65f, mu * Fzf * 0.97f), br = std::min(brakeF * 0.35f, mu * Fzr * 0.97f);
    float hb = c.handbrake ? mu * Fzr * 0.85f : 0.0f;
    float Fxf = drive * 0.5f - bf * sgnU, Fxr = drive * 0.5f - br * sgnU - hb * sgnU;
    Fxf = clampf(Fxf, -mu * Fzf * 0.98f, mu * Fzf * 0.98f); Fxr = clampf(Fxr, -mu * Fzr * 0.98f, mu * Fzr * 0.98f);
    float cd = std::cos(p.steer), sd = std::sin(p.steer);
    float vlongF = p.u * cd + (p.v + LA * p.r) * sd, vlatF = (p.v + LA * p.r) * cd - p.u * sd;
    float vlatR = p.v - LB * p.r;
    float af = std::atan(vlatF / std::max(std::fabs(vlongF), 1.0f)), ar = std::atan(vlatR / std::max(av, 1.0f));
    auto lat = [&](float Fz, float Fx, float Ca, float a) {
      float avail = std::sqrt(std::max(sq(mu * Fz) - Fx * Fx, sq(0.15f * mu * Fz)));
      return -avail * std::tanh(Ca * a / avail);
    };
    float Fyf = lat(Fzf, Fxf, 120000.0f, af), Fyr = lat(Fzr, Fxr, 170000.0f, ar);
    float Fxb = Fxf * cd - Fyf * sd + Fxr, Fyb = Fxf * sd + Fyf * cd + Fyr;
    float N = LA * (Fxf * sd + Fyf * cd) - LB * Fyr;
    float grav = M * G * std::sin(p.slope), drag = 0.745f * p.u * std::fabs(p.u), roll = crr * M * G * std::tanh(p.u / 0.3f);
    float Fx = Fxb - drag - roll - grav;
    float uPrev = p.u;
    p.u += (Fx / (M * 1.08f) + p.v * p.r) * h;
    // Keep the original flat-road stop and creep response on gentle slopes.
    const bool gentle = std::fabs(grav) < M * G * 0.06f;
    if (!gentle) {
      // Static brake hold. sgnU fades the brakes towards zero speed, so a braked car crept down any grade its faded
      // force could not hold (0.09 m/s on the 16% St Regis fork). Apply the faded share as Coulomb friction instead:
      // it opposes motion up to the traction-limited service and parking brake force and stops the car within the
      // step without reversing it, so a car stays still while gravity and drive are below that force and rolls off
      // when they exceed it. It is zero without brake or handbrake and fades out linearly by 0.25 m/s (above the
      // 0.09 m/s creep) so ordinary braking from speed is unchanged. Throttle fades it out over the idle creep band, so
      // overlapping pedals (the autopilot's pull-away) keep the faded brake.
      float holdF = std::min(bf, mu * Fzf * 0.98f) * cd + std::min(br + hb, mu * Fzr * 0.98f);
      float holdDu = holdF * (1 - std::fabs(sgnU)) * clampf(1 - std::fabs(p.u) / 0.25f, 0, 1) *
                     clampf(1 - p.thr / 0.04f, 0, 1) * h / (M * 1.08f);
      p.u = std::fabs(p.u) <= holdDu ? 0.0f : p.u - std::copysign(holdDu, p.u);
    }
    p.v += (Fyb / M - p.u * p.r) * h;
    p.r += (N / IZ - 0.15f * p.r) * h;
    // low-speed kinematic blend (removes singularities, kills creep slides)
    float w = clampf((4.0f - std::fabs(p.u)) / 2.0f, 0, 1);
    if (w > 0) {
      float rk = p.u * std::tan(p.steer) / WB, vk = LB * rk, k = w * std::min(1.0f, 25 * h);
      p.v += (vk - p.v) * k; p.r += (rk - p.r) * k;
    }
    bool holding = p.brk > 0.05f || c.handbrake;
    if (uPrev * p.u < 0 && (holding || std::fabs(drive) < 400)) p.u = 0;
    if (std::fabs(p.u) < 0.04f && (holding || std::fabs(drive) < 150) && gentle) p.u = 0;
    p.aLong += ((Fx / M) - p.aLong) * std::min(1.0f, 8 * h);
    p.aLat += ((Fyb / M) - p.aLat) * std::min(1.0f, 8 * h);
    V2 f = fwd2(p.yaw), rg = rgt2(p.yaw);
    p.p = p.p + (f * p.u + rg * p.v) * h;
    p.yaw = wrap(p.yaw + p.r * h);
    p.spin = std::fmod(p.spin + p.u / RW * h, 2 * PI);
    tel.odometer += std::fabs(p.u) * h;
    p.noise += std::fabs(p.u) * h;
    // suspension (pitch/roll second order)
    float pT = p.aLong / G * 0.05f, rT = -(p.aLat / G) * 0.085f;
    const float wn = 2 * PI * 1.25f, zt = 0.38f;
    p.pitchV += (wn * wn * (pT - p.pitch) - 2 * zt * wn * p.pitchV) * h; p.pitch += p.pitchV * h;
    p.rollV += (wn * wn * (rT - p.roll) - 2 * zt * wn * p.rollV) * h; p.roll += p.rollV * h;
    // ground
    V2 ff = p.p + f * LA, rr = p.p - f * LB;
    float hc = groundH(p.p, p.y), hf = groundH(ff, hc), hr = groundH(rr, hc);
    p.slope += (std::atan2(hf - hr, WB) - p.slope) * std::min(1.0f, 20 * h);
    // Preserve the downward component of travel across tyre contacts,
    // including a level sample at a panel joint. Resetting it to zero
    // launches the car horizontally every time it touches a descent.
    // A drop beyond the axles still follows a ballistic arc.
    p.yv -= G*h;
    p.y += p.yv*h;
    if (p.y <= hc) {
      p.y = hc;
      p.yv = clampf(p.u*(hf-hr)/WB,p.yv,0.f);
    }
    tel.rpm = p.rpm; tel.gear = p.reverse ? -1 : p.gear; tel.onRoad = onRd; tel.throttle = p.thr; tel.brake = p.brk;
  }
  static float sq(float v) { return v * v; }

  // ---- collisions ----
  // Returns true when the contact registered as a hit. at: the touching point when known (round fixtures), else the
  // deepest body corner along n.
  bool contact(V2 n, float depth, const Obb& o, V2 vOther, float e, float strength, const V2* at = nullptr) {
    Player& p = P;
    p.p = p.p + n * (depth + 0.002f);
    V2 cs[4]; corners(o, cs); V2 cp = cs[0]; float md = dot(cs[0], n);
    for (int i = 1; i < 4; i++) { float d = dot(cs[i], n); if (d < md) { md = d; cp = cs[i]; } }
    if (at) cp = *at + n * (depth + 0.002f);
    V2 rc = cp - p.p, f = fwd2(p.yaw), rg = rgt2(p.yaw);
    V2 V = f * p.u + rg * p.v;
    V2 vc = (V + perp(rc) * p.r) - vOther;
    float vn = dot(vc, n);
    if (vn >= 0) return false;
    float invM = 1 / M, rn = cross(rc, n), den = invM + rn * rn / IZ;
    float j = -(1 + e) * vn / den;
    V = V + n * (j * invM); p.r += rn * j / IZ;
    V2 t = perp(n); float vt = dot(vc, t), rt = cross(rc, t), jt = -vt / (invM + rt * rt / IZ);
    jt = clampf(jt, -0.5f * j, 0.5f * j);
    V = V + t * (jt * invM); p.r += rt * jt / IZ;
    p.u = dot(V, f); p.v = dot(V, rg);
    float impact = -vn * strength;
    if (impact > 0.5f) {
      tel.collided = true; tel.impact = std::max(tel.impact, impact); tel.hits++;
      p.pitchV += 0.02f * impact; p.rollV += (dot(rc, rg) >= 0 ? 1.0f : -1.0f) * 0.015f * impact;
      return true;
    }
    return false;
  }
  void collide(float dtSub) {
    (void)dtSub;
    Player& p = P;
    for (int it = 0; it < 3; it++) {
      Obb o = mkObb(p.p, p.yaw, HL, HW);
      float best = 0; V2 bn{}; V2 vo{}; float e = 0.12f;
      if (std::fabs(p.y) < 1.3f) {
        solidGrid.query(p.p, 4.0f, qbuf);
        for (int i : qbuf) { V2 n; float d; if (satSeg(o, solids[i], n, d) && d > best) { best = d; bn = n; vo = {}; e = 0.12f; } }
      }
      // parked and moving cars on another deck (a lot under a ramp, traffic below a bridge) are out of reach
      parkGrid.query(p.p, 6.0f, qbuf);
      for (int i : qbuf) {
        if (std::fabs(groundAt(parkedObb[i].c) - parkedPub[i].pose.p.y) > 1.3f) continue;
        V2 n; float d; if (satObb(o, parkedObb[i], n, d) && d > best) { best = d; bn = n; vo = {}; e = 0.15f; }
      }
      for (const Car& c : cars) {
        if (std::fabs(c.p.x - p.p.x) > 7 || std::fabs(c.p.z - p.p.z) > 7 || std::fabs(groundAt(c.p) - c.h) > 1.3f) continue;
        Obb co = mkObb(c.p, c.yaw, c.hl, c.hw); V2 n; float d;
        if (satObb(o, co, n, d) && d > best) { best = d; bn = n; vo = fwd2(c.yaw) * c.speed; e = 0.1f; }
      }
      bool fix = false, wallHit = false; V2 at{};
      if (court && courtContact(o, bn, best, at, wallHit)) { vo = {}; e = .1f; }
      if (!fixtures.empty()) {
        fixtureCandidates(o, qbuf);
        fixStats.passes++; fixStats.pairTests += qbuf.size(); fixStats.maxPairs = std::max(fixStats.maxPairs, uint32_t(qbuf.size()));
        for (int i : qbuf) { V2 n, cp; float d; if (fixtureHit(o, fixtures[i], n, d, cp) && d > best) { best = d; bn = n; vo = {}; e = 0.1f; fix = true; at = cp; } }
      }
      if (!walls.empty()) {
        wallGrid.query(p.p, HL + 0.5f, qbuf);
        auto ground = [&](wall::P2 q) { return groundAt({q.x, q.z}); };
        for (int i : qbuf) {
          wall::Hit h;
          if (wall::bodyContact(walls[i], {o.c.x, o.c.z}, {o.f.x, o.f.z}, {o.r.x, o.r.z}, o.hl, o.hw, ground, h) && h.depth > best) {
            best = h.depth; bn = {h.n.x, h.n.z}; vo = {}; e = 0.12f; fix = false; wallHit = true; at = {h.at.x, h.at.z};
          }
        }
      }
      if (best <= 0) break;
      if (fix) fixStats.contacts++;
      if (contact(bn, best, o, vo, e, 1.0f, (fix || wallHit) ? &at : nullptr) && fix) fixStats.hits++;
    }
    // cars touched by the player stop
    Obb o = mkObb(p.p, p.yaw, HL + 0.25f, HW + 0.25f);
    for (Car& c : cars) {
      if (std::fabs(c.p.x - p.p.x) > 7 || std::fabs(c.p.z - p.p.z) > 7 || std::fabs(groundAt(c.p) - c.h) > 1.3f) continue;
      V2 n; float d; if (satObb(o, mkObb(c.p, c.yaw, c.hl, c.hw), n, d) && !passCreepFree(c)) c.stun = 1.0f;
    }
  }

  void updatePose() {
    Player& p = P;
    pose.p = {p.p.x, p.y, p.p.z}; pose.yaw = p.yaw;
    float rough = std::min(1.0f, std::fabs(p.u) / 6.0f) * 0.0007f;
    float n1 = (std::sin(p.noise * 1.3f) + std::sin(p.noise * 2.9f + 1) + std::sin(p.noise * 5.3f + 2)) * rough;
    float n2 = (std::sin(p.noise * 1.7f + 0.5f) + std::sin(p.noise * 3.3f + 4)) * rough;
    pose.pitch = p.pitch + p.slope + n1; pose.roll = p.roll + n2;
    pose.speed = p.u; pose.steer = p.steer; pose.spin = p.spin;
    tel.speedKph = p.u * 3.6f; tel.longG = p.aLong / G; tel.latG = p.aLat / G;
  }

  void stepPlayer(float dt, const Controls& c) {
    lastCtl = c; tel.collided = false; tel.impact = 0;
    int n = std::max(1, int(std::ceil(dt / 0.005f))); float h = dt / n;
    for (int i = 0; i < n; i++) { playerSub(h, c); if (ready) collide(h); }
    updatePose();
  }

  // ===========================================================================================
  // traffic and driver model
  struct Body { V2 p, v; float yaw, hl, hw; int owner; bool ghost; float h = 0; };  // h: deck height (grade separation)
  struct FS { V2 p, t; float d, k; int path; float h; };
  struct Loc { int path = -1; float s = 0, dist = 1e9f; };
  struct Drv { int self; V2 p; float yaw, speed; int path; float s; int nextConn; float lat, hl, hw, vScale, T; uint32_t id; };
  // Why a driver gives way, and to whom. The checks return it, empty when nothing holds the driver, so a decision keeps
  // its own cause however often a check is asked again.
  enum class Hold {
    None = 0, NoRoom = 2, RingFull = 3, DeadEnd = 4, ExitSwept = 5, Meeting = 6, LoopFull = 7, Medina = 8,
    Oncoming = 9,  // CrossWait.inl
    Occupied = 100000, EqualGap = 200000, MajorGap = 300000
  };
  struct Reason {
    static constexpr int kNobody = -2;
    Hold kind = Hold::None;
    int conn = -1;        // connector asked about, or the occupied one
    int car = kNobody;    // index of the car waited for, -1 the Cruiser
    operator bool() const { return kind != Hold::None; }
    int code() const {    // the number debugState prints as why
      return int(kind) + (kind == Hold::Occupied ? conn : kind == Hold::EqualGap || kind == Hold::MajorGap ? car : 0);
    }
  };
  struct DrvOut { float acc = 0; bool yielding = false; float gap = 1e9f, leaderV = 0, dStop = -1, vt = 0; int leader = -99; Reason reason; };

#include "CircleFlow.inl"
#include "PilotTravel.inl"
#include "LaneSupply.inl"
#include "FinalBay.inl"
#include "MedinaCycle.inl"
#include "RingAccess.inl"

  int pickNext(int path, bool goalMode, float goal, int ringCount, PilotTravel* actual = nullptr) const {
    const Path& P_ = paths[path];
    if (P_.nexts.empty()) return -1;
    if (P_.nexts.size()>1)
      if (auto it=medinaGuides.find(path);it!=medinaGuides.end()) return it->second;
    int best = -1; float bc = 1e9f;
    bool forceExit = goalMode && P_.ring && ringCount >= 4; bool anyExit = false;
    auto allowed = [&](int c) {
      return !goalMode || !edges[paths[paths[c].to].edge].restricted || edges[P_.edge].restricted;
    };
    // After four arcs prefer the next through street. Never force a driver
    // off the ring into a driveway, parking ramp or disconnected spur.
    if (forceExit) for (int c : P_.nexts)
      if (!paths[c].ring && !paths[c].tight && edges[paths[paths[c].to].edge].minor == 0 &&
          (mainNet.empty() || mainNet[paths[c].to])) anyExit = true;
    // A tight bend is the last resort only while a gentler exit keeps the car in the connected network. When every
    // other exit dead-ends (Marina Drive at its closed gate: the public way on is the 141 deg hairpin onto Street 213)
    // the bend is taken as before. A gentle exit must lead on without a tight bend later (see gentleNet).
    bool gentle = false, publicExit = false;
    for (int c : P_.nexts) if (allowed(c) && !paths[c].tight) {
      gentle |= gentleNet.empty() || gentleNet[paths[c].to];
      publicExit |= !edges[paths[paths[c].to].edge].minor;
    }
    // A closed service loop mapped as one way (a turning circle) has a connector from its own end back onto its own
    // start. Going round again is no progress while another exit leads on into the network, so after one pass the
    // car leaves (docs/ReturnExit.md). Without such an exit the loop keeps its old choice.
    bool loopExit = false;
    if (goalMode)
      for (int c : P_.nexts) {
        const Path& C = paths[c];
        if (allowed(c) && C.to != path && !C.ring && !paths[C.to].nexts.empty() && (mainNet.empty() || mainNet[C.to])) loopExit = true;
      }
    for (int c : P_.nexts) {
      const Path& C = paths[c];
      if (!allowed(c) || (forceExit && anyExit && C.ring)) continue;
      float cost;
      if (!goalMode) cost = std::fabs(C.turn);
      else {
        cost = std::fabs(wrap(yawOf(sampleAt(C, C.len).t) - goal));
        if (C.ring) cost += 0.3f;
        if (C.tight && gentle) cost += 8.0f;
        // A service court reached only by a turn tighter than full
        // lock isn't a way out of a cul-de-sac. Stay on the street.
        if (C.tight && publicExit && !edges[P_.edge].minor && edges[paths[C.to].edge].minor) continue;
        const Path& T_ = paths[C.to]; if (T_.nexts.empty() && T_.len < 60) cost += 1.5f;
        // look past the junction: leaving the connected network means a dead end later; public roads before
        // private compounds and driveways
        if (!mainNet.empty() && !mainNet[C.to]) cost += 6.0f;
        cost += 2.5f * float(minorAhead(C.to, 90.0f, 4));
        if (loopExit && C.to == path && !C.ring) cost += 6.0f;
      }
      if (cost < bc) { bc = cost; best = c; }
    }
    if (!goalMode || best < 0) return best;
    int choice = travelChoice(path, best);
    if (actual && choice != best) actual->diverted();
    return choice;
  }
  // Route class the car is committed to after entering a lane: a short public stub that only leads through a gate
  // into a private compound counts as private. Looks along the directed lane graph up to "budget" metres.
  int minorAhead(int lane, float budget, int depth) const {
    const Path& L = paths[lane]; int own = edges[L.edge].minor;
    if (L.len >= budget || depth <= 0 || L.nexts.empty()) return own;
    int best = 3;
    for (int c : L.nexts) {
      int t = paths[c].to; if (!mainNet.empty() && !mainNet[t]) continue;
      best = std::min(best, minorAhead(t, budget - L.len, depth - 1));
    }
    return best > 2 ? own : std::max(own, best);
  }
  int chooseRandom(int path) {
    const Path& P_ = paths[path];
    if (P_.nexts.empty()) return -1;
    if (ringAccessFork(path)) return chooseOpenRandom(path);
    float tot = 0, w[16]; int n = std::min<int>(16, int(P_.nexts.size()));
    for (int i = 0; i < n; i++) { float t = paths[P_.nexts[i]].turn; w[i] = std::fabs(t) < 0.45f ? 6.0f : (t > 0 ? 2.5f : 2.0f); tot += w[i]; }
    float r = rng.f() * tot;
    // One draw per lane choice, including a marked movement.
    if (n>1)
      if (auto it=medinaGuides.find(path);it!=medinaGuides.end()) return it->second;
    for (int i = 0; i < n; i++) { r -= w[i]; if (r <= 0) return P_.nexts[i]; }
    return P_.nexts[n - 1];
  }

  static constexpr float kComfortBrake = 3.0f, kStandstillGap = 2.0f;
  static float standingRoom(float hl) { return 2 * hl + 2.5f; }
  struct SpurLoad { int count = 0; float metres = 0; };
  SpurLoad spurLoad(int end, int self, bool includeApproaches) const {
    SpurLoad load;
    for (int i = 0; i < int(cars.size()); ++i) {
      if (i == self) continue;
      const Car& q = cars[i];
      int turn = paths[q.path].conn ? q.path : (includeApproaches ? q.nextConn : -1);
      if (q.path == end || (turn >= 0 && paths[turn].to == end)) {
        ++load.count;
        load.metres += standingRoom(q.hl);
      }
    }
    return load;
  }

  // At a fork where every exit is a dead end, each arrival has to stop.
  // Prefer a shorter queue only if there is room beyond the turn to
  // brake normally and stand clear of the junction. Keep the original
  // draw on ties and at any fork with a way through.
  int chooseTrafficTurn(const Car& c) {
    int next = chooseRandom(c.path);
    const auto& exits = paths[c.path].nexts;
    if (exits.size() < 2 || mainNet[c.path]) return next;
    for (int n : exits) if (!paths[paths[n].to].nexts.empty()) return next;
    int best = spurLoad(paths[next].to, -1, true).count;
    for (int n : exits) {
      if (!best) break;
      const Path& turn = paths[n];
      if (n == next || turn.tight) continue;
      SpurLoad load = spurLoad(turn.to, -1, true);
      float brake = sq(turn.speed * c.vScale) / (2 * kComfortBrake);
      if (load.count >= best || load.metres + standingRoom(c.hl) + brake > paths[turn.to].len - turn.outTrim) continue;
      next = n;
      best = load.count;
    }
    return next;
  }

  void walk(int path, float s, int nextConn, float lat, float maxD, float step, bool goalMode, float goal, int ringCount,
            std::vector<FS>& out, float& dStop, int& stopConn) const {
    out.clear(); dStop = -1; stopConn = -1;
    float d = 0; int cur = path; float cs = s; int nc = nextConn;
    if (!paths[cur].conn && nc >= 0) { dStop = paths[cur].len - std::max(paths[nc].inTrim, paths[cur].stopTrim) - cs; stopConn = nc; }
    for (int guard = 0; guard < 400 && d <= maxD; guard++) {
      const Path& P_ = paths[cur]; Smp sm = sampleAt(P_, cs);
      if (goalMode && cur == ap.travel.outer) travelSample(sm, cs);
      out.push_back({sm.p + perp(sm.t) * lat, sm.t, d, sm.k, cur, sm.h});
      cs += step; d += step;
      for (int g2 = 0; g2 < 4; g2++) {
        const Path& Q = paths[cur];
        if (!Q.conn) {
          if (nc >= 0 && cs >= Q.len - paths[nc].inTrim) { cs -= Q.len - paths[nc].inTrim; cur = nc; nc = -1; continue; }
          if (nc < 0 && cs >= Q.len) { d = maxD + 1; }
        } else if (cs >= Q.len) {
          float left = cs - Q.len; cur = Q.to; cs = Q.outTrim + left; nc = pickNext(cur, goalMode, goal, ringCount); continue;
        }
        break;
      }
    }
  }

  // Steering and the body sweep use the same target rule. Where even full lock
  // cannot follow the curve, keep enough preview at low speed to make the exit.
  static constexpr float kPilotStep = 1.5f, kMinLookahead = 4.5f;
  float pilotLookahead(const FS& f, float ld) const {
    const Path& path = paths[f.path];
    // After leaving a loop, allow for rear-axle pursuit and a full sample
    // of overshoot at the sharp new turns, including angled circle exits.
    if (ap.travel.detour && !path.tight && (path.turn > 1.0f || path.turn < -1.8f))
      ld = std::max(WB, ld - LB - kPilotStep);
    else if (path.previewTrim > 0) ld = std::max(WB, ld - path.previewTrim);
    return path.tight ? std::max(kMinLookahead, ld) : ld;
  }

  // The rear axle pursues the route and the nose sweeps out
  // nearly four metres ahead of it. Roll the steering forward from the real pose using the same pursuit
  // targets and lock limit. This only predicts occupancy, never moves the player or changes the steering.
  void predictPilot(const std::vector<FS>& route, float steer) {
    pilotSweep.clear();
    if (route.empty() || cars.empty() || P.u < -0.1f) return;
    float speed = std::max(2.0f, P.u), yaw = P.yaw, wheel = P.steer;
    float horizon = std::max(20.0f, 2.0f + speed * 0.3f + sq(speed) / 8.0f);
    V2 rear = P.p - fwd2(yaw) * LB;
    constexpr float step = 0.25f;
    size_t target = 0, at = 0;
    for (float d = 0; d <= horizon && d <= route.back().d; d += step) {
      V2 f = fwd2(yaw), p = rear + f * LB;
      while (at + 1 < route.size() && route[at + 1].d < d) ++at;
      float h = route[at].h;
      if (at + 1 < route.size()) h += (route[at + 1].h - h) * (d - route[at].d) / (route[at + 1].d - route[at].d);
      pilotSweep.push_back({{p, f, perp(f), HL, HW}, d, d < 1 ? P.y + d * std::tan(P.slope) : h});
      float ld = clampf(3.5f + 0.7f * speed, kMinLookahead, 20.0f);
      while (target + 1 < route.size() && len(route[target].p - rear) < pilotLookahead(route[target], ld)) ++target;
      V2 to = route[target].p - rear;
      if (d > 0) steer = clampf(std::atan2(2 * WB * cross(f, to), std::max(dot(to, to), 1.0f)), -steerMax(speed), steerMax(speed));
      float rate = (0.85f / (1 + speed / 12) + 0.25f) * (std::fabs(steer) < std::fabs(wheel) ? 1.7f : 1.0f);
      float next = approach(wheel, steer, step * rate / speed);
      float dy = std::tan((wheel + next) * 0.5f) * step / WB;
      rear = rear + fwd2(yaw + 0.5f * dy) * step; yaw += dy; wheel = next;
      speed = std::max(2.0f, std::min(std::sqrt(sq(speed) + 4 * step), clearance::steerSpeed(route[at].k)));
    }
  }

  // First distance along the driven line where the two oriented bodies meet.
  float pilotContact(const Obb& other, float height, float margin, bool opposing = false) const {
    for (const Footprint& a : pilotSweep) {
      V2 rel = other.c - a.box.c;
      if (dot(rel, rel) > 38 || std::fabs(height - a.h) > 1.3f) continue;
      if (opposing && dot(a.box.f, other.f) > -0.5f) continue;
      Obb body = a.box; body.hl += margin; body.hw += margin;
      V2 n; float depth;
      if (satObb(body, other, n, depth)) return a.d;
    }
    return 1e9f;
  }

  // Keep the braking reserve for pedal/decision lag as well as a small gap at rest.
  static float stopFor(float u, float gap) {
    float free = gap - 0.8f - 0.22f * u;
    if (free > sq(u) / 8.0f) return 2.2f;
    return free <= 0 ? -9.5f : std::max(-9.5f, -0.5f * sq(u) / free);
  }

  static constexpr float kMaxBack = 6.0f;
  void yieldMeeting(int self, DrvOut& o) const {
    const Car& c = cars[self];
    if (pilotSweep.empty() || c.backLeft > 0 || c.passId == kPlayerPass) return;
    // The Cruiser's projected bodies disappear below walking speed. An
    // opposing car already stopped for one must not launch into the last
    // part of the Cruiser's stop. Keep the wait until it can pass safely
    // or withdraw, just as for a leader still in the lane corridor.
    if (!o.yielding && o.leader == -99 && c.speed < 0.05f &&
        c.waitingFor == kPlayerPass && ap.waitingFor == c.id &&
        headOn(c.p, c.yaw, c.hl, P.p, P.yaw, false) &&
        pilotContact(mkObb(c.p, c.yaw, c.hl, c.hw), c.h, 0.35f, true) < 6) {
      o.acc = stopFor(c.speed, 0); o.yielding = true;
      o.leader = -1; o.gap = 0; o.leaderV = 0; o.reason = {Hold::Meeting};
      return;
    }
    // Do not close up behind a driver who needs to make room at a bend.
    // Allow its full reverse travel while it is in the opposing sweep.
    if (o.leader >= 0 && o.leader < int(cars.size())) {
      const Car& q = cars[o.leader];
      if (c.path == q.path && c.s < q.s && len(q.p - P.p) < 24) {
        bool stopping = (q.speed < 0.5f || q.braking) &&
                        pilotContact(mkObb(q.p, q.yaw, q.hl, q.hw), q.h, 0.35f, true) < 18;
        if (q.backLeft > 0 || stopping) {
          float a = stopFor(c.speed, q.s - c.s - q.hl - c.hl - kMaxBack);
          if (a < o.acc) { o.acc = a; o.yielding = true; o.reason = {Hold::Meeting}; }
        }
      }
    }
    if (o.leader != -1 && (!o.yielding || paths[c.path].conn)) return;
    if (P.u < 0.3f && ap.leaderDbg != self) return;
    float reach = 1.5f + c.speed * 0.25f + sq(c.speed) / 8;
    if (len(c.p - P.p) > reach + pilotSweep.back().d + 6) return;
    // Stop short of the first place on our own curved lane where we would obstruct the approaching
    // Cruiser, including before our nominal give-way line. Crossing traffic still uses junction priority.
    std::vector<FS> lane; float ds; int conn;
    walk(c.path, c.s, c.nextConn, c.lat, reach, 0.4f, false, 0, 0, lane, ds, conn);
    for (const FS& f : lane) {
      if (paths[f.path].conn && o.leader != -1) break;
      Obb body = {f.p, f.t, perp(f.t), c.hl, c.hw};
      float conflict = pilotContact(body, f.h, 0.35f, true);
      if (conflict > 1e8f) continue;
      // Braking after entering the contested space would leave the car across the turn.
      if (f.d == 0 && c.why != 6 && conflict > 1.5f + sq(P.u) / 8) return;
      float a = stopFor(c.speed, f.d);
      if (a < o.acc) {
        o.acc = a; o.yielding = true; o.leader = -1; o.gap = f.d; o.leaderV = 0; o.reason = {Hold::Meeting};
      }
      return;
    }
  }

  // At a merge neither the present pose nor a straight-line extrapolation describes a turning
  // car's rear corner. Compare simultaneous poses over the next second along its chosen connector.
  float mergingGap(const Car& c, float speed) const {
    if (speed < 0.5f || dot(c.p - P.p, fwd2(P.yaw)) < 0) return 1e9f;
    const float dt = std::min(0.1f, 0.35f / std::max(c.speed, speed));
    std::vector<FS> lane; float ds; int conn;
    walk(c.path, c.s, c.nextConn, c.lat, c.speed, c.speed * dt, false, 0, 0, lane, ds, conn);
    size_t at = 0;
    float yaw = c.yaw, blend = 1 - std::exp(-dt / 0.10f);
    for (const FS& f : lane) {
      float d = f.d * speed / c.speed;
      while (at + 1 < pilotSweep.size() && pilotSweep[at].d < d) ++at;
      const Footprint& a = pilotSweep[at];
      if (f.d > 0) yaw += wrap(yawOf(f.t) - yaw) * blend;
      if (std::fabs(a.h - f.h) > 1.3f || len(f.p - a.box.c) > 6) continue;
      V2 n; float depth;
      if (satObb(a.box, mkObb(f.p, yaw, c.hl + 0.1f, c.hw + 0.1f), n, depth)) return d;
    }
    return 1e9f;
  }

#include "ShortCrossing.inl"
#include "CrossApproach.inl"
#include "TurnStand.inl"
#include "RingGhost.inl"

  void brakeForTraffic(DrvOut& o) const {
    if (pilotSweep.empty()) return;
    float u = std::max(P.u, 0.0f);
    for (size_t i = 0; i < cars.size(); ++i) {
      const Car& c = cars[i];
      if (shortCrossingSkip(c)) continue;
      if (len(c.p - P.p) > 8 + u * 0.25f + sq(u) / 8 + c.speed) continue;
      float gap = c.speed > 1.0f ? std::min(mergingGap(c, u), crossApproachGap(c)) : pilotContact(mkObb(c.p, c.yaw, c.hl, c.hw), c.h, 0.15f);
      if (pilotLeaves(c, gap)) continue;  // RingGhost.inl
      // When a waiting driver already sees the Cruiser as its obstacle,
      // leave enough space for that driver's swept corner to clear us.
      if (c.speed < 0.5f && c.leaderDbg == -1 && c.backLeft <= 0 && gap < 6 && !(ap.passId == c.id && passOpens(int(i))))
        gap = std::min(gap, pilotContact(mkObb(c.p, c.yaw, c.hl, c.hw), c.h, 0.55f));
      if (c.backLeft > 0 && std::fabs(groundAt(c.p) - c.h) <= 1.3f &&
          (ap.leaderDbg == int(i) || dot(fwd2(c.yaw), fwd2(P.yaw)) < -0.5f))
        gap = std::min(gap, std::max(0.0f, len(c.p - P.p) - HL - c.hl - 2.0f));
      float a = stopFor(u, gap);
      if (a < o.acc) {
        o.acc = a; o.leader = int(i); o.gap = gap; o.leaderV = 0;
        o.yielding = true; o.reason = {Hold::Meeting};
      }
    }
  }

  // Gridlock: an occupant that has stood 2 s in a queue whose leader chain comes back to us waits on us, so we go
  // (Marsa Malaz, 4.6 m link 5380 at -379,-625: its car yielded to conn 13870, whose car queued behind it via 13875).
  // self -1 is the Cruiser, which traffic records as leader -1.
  bool waitsOn(int a, int self) const {
    if (self < -1 || self >= int(cars.size())) return false;
    for (int hop = 0; hop < 5 && a >= 0 && a < int(cars.size()); hop++) {
      if (cars[a].speed > 0.3f || cars[a].idle < 2.0f) return false;
      a = cars[a].leaderDbg; if (a == self) return true;
    }
    return false;
  }
  // a connector is occupied by cars that are on it (state based) and by the player when physically on it
  Reason occupiedConn(int ci, const std::vector<Body>& B, int selfOwner) const {
    for (size_t i = 0; i < cars.size(); i++) if (int(i) != selfOwner && cars[i].path == ci && !waitsOn(int(i), selfOwner) &&
        !turnStandYields(int(i), selfOwner)) return {Hold::Occupied, ci, int(i)};
    const Path& C = paths[ci];
    for (const Body& b : B) {
      if (b.ghost || b.owner >= 0 || b.owner == selfOwner) continue;
      if (std::none_of(C.pts.begin(), C.pts.end(), [&](V2 p) { return len(b.p - p) < 2.6f; })) continue;
      // A waiting driver's centre can be within 2.6 m of the *start* of
      // its entry connector. After both have stopped, distinguish that
      // from occupying the crossing. The circulating car needs its whole
      // turn clear of the real body, including the proximity margin.
      if (selfOwner >= 0 && selfOwner < int(cars.size()) &&
          (cars[selfOwner].idle > 1.5f || ap.held > 3) &&
          std::fabs(P.u) < 0.1f && ap.path != ci && sweepClear(selfOwner, P.p, P.yaw, HL, HW, 0.45f)) continue;
      return {Hold::Occupied, ci, -1};
    }
    return {};
  }

  // exit lane must have room (no blocking the box)
  Reason noRoom(const Drv& d, int conn, const std::vector<Body>& B) const {
    const Path& C = paths[conn];
    const Path& T_ = paths[C.to]; Smp es = sampleAt(T_, C.outTrim + 4.0f); V2 e = es.p;
    // Round the ring itself a queue is car-following: a ring link waiting for room on the next ring link closes a
    // circle of waits once the ring is full (Al Safliya 1603-1605-1607-6967-6969-6971-6973-6975 at -1170,-100).
    const bool circulating = C.ring && C.from >= 0 && paths[C.from].ring;
    for (size_t i = 0; i < cars.size(); i++) { const Car& o = cars[i]; if (!circulating && int(i) != d.self && o.path == C.to && o.s < C.outTrim + 11.0f && o.speed < 2.0f) return {Hold::NoRoom, conn, int(i)}; }
    // A slow car standing in the exit lane's place counts whatever path it is on: one finishing a sibling connector
    // into the same short ring segment, or one on the coincident twin ring lane (Marsa Malaz 1294/5380 at -379,-625:
    // ring car 47 entered from 1292 behind car 11, still on entry connector 13882, and then sat across 13882 for
    // good). Only bodies lined up with the exit lane: a car parked on a crossing stub beside it is not in the way.
    for (const Body& b : B) {
      if (b.ghost || b.owner == d.self) continue;
      V2 r = b.p - e;
      if (b.owner < 0) {
        if (len(r) < 4.5f && !thirdWaitRoom(d, conn, es, b)) return {Hold::NoRoom, conn, -1};  // ThirdWait.inl
        continue;
      }
      if (C.ring && b.owner < int(cars.size()) && paths[cars[b.owner].path].ring) continue;  // circulating: car-following
      if (len(b.v) < 2.0f && len(r) < 4.5f && std::fabs(dot(r, perp(es.t))) < 2.0f && dot(fwd2(b.yaw), es.t) > 0.7f)
        return {Hold::NoRoom, conn, b.owner};
    }
    return {};
  }
  // A dead end (a lane outside mainNet with no way on: a gated compound, a driveway) keeps every car that enters it
  // until it is out of view: there is no U-turn. Entering one without standing room for the whole car leaves its tail
  // across the junction or the car waiting at the give-way for good. Qanat gate lanes 5476/5478 off the junction at
  // -300,-940.6: cars 22 and 30 filled the 24 m spur, car 35 waited at the line for room, the player queued behind it
  // kept them all in view, and nobody moved again (docs/JunctionFlow.md). Counts cars on the lane and on the
  // connectors into it; a car needs its length plus 2.5 m.
  bool deadEndFull(int self, int conn) const {
    const Path& C = paths[conn]; int to = C.to; const Path& T_ = paths[to];
    if (mainNet.empty() || mainNet[to] || !T_.nexts.empty()) return false;
    float hl = self >= 0 && self < int(cars.size()) ? cars[self].hl : HL;
    return spurLoad(to, self, false).metres + standingRoom(hl) > T_.len - C.outTrim;
  }
  // Don't start a movement into a body you cannot get past. Connector conflicts come from centrelines that cross, so
  // two lanes that run on top of each other without crossing are not conflicts: where a dual carriageway's two one-way
  // ways meet at one node (Marsa Malaz 4055/4068 at -350,-617) car 49 left 17705 onto 4055 while car 46 came up 4068
  // through the same 10 m, and the two stood nose to nose with neither path clear (sweepClear) for good; from key 8 a
  // car on 15153 met the player the same way. A traffic car holds at its line while its swept path through the
  // connector and its own length plus 3 m beyond it meets a body that stands across it (heading more than 60 deg
  // off) or one heading against it that would reach the sweep within 2 s. Same 0.15 m margin as sweepClear, same
  // 2.5 m grade separation as the leader test. Car-following and crossing moving traffic stay with the existing
  // rules; the player is counted only head-on.
  Reason exitBlocked(const Drv& d, int conn, float dStopLane, const std::vector<Body>& B) const {
    if (d.self < 0 || d.self >= int(cars.size())) return {};
    const Path& C = paths[conn];
    float from = dStopLane - 0.5f, to = dStopLane + C.len + 2 * d.hl + 3.0f;
    std::vector<FS> fs; float dS; int sC;
    walk(d.path, d.s, conn, d.lat, std::min(to, 60.0f), 0.5f, false, 0, 0, fs, dS, sC);
    V2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (const FS& f : fs) if (f.d >= from) { lo = {std::min(lo.x, f.p.x), std::min(lo.z, f.p.z)}; hi = {std::max(hi.x, f.p.x), std::max(hi.z, f.p.z)}; }
    if (lo.x > hi.x) return {};
    for (const Body& b : B) {
      if (b.ghost || b.owner == d.self) continue;
      // A car held at its own line for us (right of way, or this same check with the higher id) or queued in a chain
      // that comes back to us is not in the way: treating it as one would have both wait for good (Qanat 4048/4577 at
      // -512,-988: car 38 and car 72).
      if (b.owner >= 0 && b.owner < int(cars.size())) {
        const Car& o = cars[b.owner];
        if (waitsOn(b.owner, d.self)) continue;  // it waits on us
        if (o.yielding && o.speed < 0.3f && (o.why == 200000 + d.self || o.why == 300000 + d.self || (o.why == 5 && o.id > d.id))) continue;
      }
      float sp = len(b.v);
      if (b.p.x < lo.x - 40 || b.p.x > hi.x + 40 || b.p.z < lo.z - 40 || b.p.z > hi.z + 40) continue;
      for (const FS& f : fs) {
        if (f.d < from) continue;
        float al = dot(fwd2(b.yaw), f.t);
        bool opposing = al < -0.5f, across = al < 0.5f;
        if (b.owner < 0 && !opposing) continue;
        if (!across) continue;
        Obb me = mkObb(f.p, yawOf(f.t), d.hl + 0.15f, d.hw + 0.15f);
        bool hit = false;
        for (float t = 0; t <= (opposing ? 2.0f : 0.0f) + 1e-3f && !hit; t += 0.5f) {
          if (t > 0 && sp < 0.5f) break;
          if (!opposing && sp > 2.0f) break;  // crossing traffic on the move clears itself
          V2 q = b.p + b.v * t;
          if (std::fabs(q.x - f.p.x) > 9 || std::fabs(q.z - f.p.z) > 9) continue;
          V2 n; float depth;
          if (satObb(me, mkObb(q, b.yaw, b.hl, b.hw), n, depth) && std::fabs(b.h - f.h) <= 2.5f) hit = true;
        }
        if (hit) return {Hold::ExitSwept, conn, b.owner};
      }
    }
    return {};
  }
  // Don't block the box. A car queued at the give-way line of a short link whose tail still stands in the junction
  // behind it, across the path of a stopped car bound elsewhere, closes a loop: the five links of the gyratory at
  // -440,-566 (6974, 5964, 6976, 6975, 5965, 1 to 5 m of standing room each) locked when car 113 waited on 5965 for
  // room on 6974 with its tail across exit 17746, so car 118 could not leave the loop and its followers filled it.
  // Such a car closes up to the car ahead (car-following, still yielding to crossing traffic) to clear the box.
  int boxSelf = -1;
  bool blocksBox(int self) const {
    const Car& c = cars[self];
    if (paths[c.path].conn || c.s > 2.0f * c.hl + 3.0f) return false;  // only a tail still near the junction behind
    for (const Car& q : cars) {
      if (q.leaderDbg != self || q.speed > 0.3f || q.idle < 1.5f || q.path == c.path) continue;
      int to = paths[q.path].conn ? paths[q.path].to : (q.nextConn >= 0 ? paths[q.nextConn].to : -1);
      if (to != c.path) return true;  // not queued behind us for our lane: we stand across its way
    }
    return false;
  }
  bool returnLane(int lane) const {
    const Path& p = paths[lane];
    return !p.conn && !p.ring && edges[p.edge].from == edges[p.edge].to;
  }
  bool staysOnLoop(const Path& turn) const {
    const Edge& out = edges[paths[turn.to].edge];
    return turn.from == turn.to || (out.loopSlots && edges[paths[turn.from].edge].way == out.way);
  }
  // On a two-way turning loop the entrance is also the only way out.
  // Reserve the approach until its previous turn has finished and keep
  // headway for the opposite stream to negotiate the inside of the bend.
  Reason loopFull(const Drv& d, int conn) const {
    const Path& turn = paths[conn];
    // On a split loop, a merging driver's tail can still occupy the
    // shared space at the next stop line. Reserve space around the
    // whole loop, including entrants already turning and the Cruiser.
    const Edge& exit = edges[paths[turn.to].edge];
    if (exit.loopSlots && d.id != kPlayerPass && !staysOnLoop(turn) &&
        paths[turn.to].len - turn.outTrim - paths[turn.to].stopTrim < 2 * d.hl &&
        std::any_of(turn.conflicts.begin(), turn.conflicts.end(), [&](int n) {
          return paths[n].to == turn.to && staysOnLoop(paths[n]);
        })) {
      auto onLoop = [&](int p) {
        if (paths[p].conn) p = paths[p].to;
        return edges[paths[p].edge].way == exit.way;
      };
      int count = !pilotSweep.empty() && ap.path >= 0 && onLoop(ap.path);
      for (const Car& q : cars) if (q.id != d.id && onLoop(q.path)) ++count;
      return count >= exit.loopSlots ? Reason{Hold::LoopFull, conn} : Reason{};
    }
    if (turn.from == turn.to || !returnLane(turn.to)) return {};
    // Record whom the meter waits on: the entrant still turning, else the
    // occupant nearest the end of the loop lane, whose departure frees a
    // place. Without this edge a queue held here and the loop's own exit
    // queue can wait on each other unseen by the cycle checks (key 7 on
    // 3201 at -2026,441: the outbound lane beside the metered queue could
    // not turn, so the loop could not empty).
    int load = 0, first = Reason::kNobody;
    float ahead = -1e9f;
    for (int i = 0; i < int(cars.size()); ++i) {
      const Car& q = cars[i];
      if (q.id == d.id) continue;
      const Path& p = paths[q.path];
      if (p.conn && p.from == turn.from) return {Hold::LoopFull, conn, i};
      if (q.path == turn.to || (p.conn && p.to == turn.to)) {
        ++load;
        float s = p.conn ? q.s - p.len : q.s;
        if (s > ahead) { ahead = s; first = i; }
      }
    }
    if (d.id != kPlayerPass && !pilotSweep.empty() && ap.path >= 0 && (ap.path == turn.to ||
        (paths[ap.path].conn && paths[ap.path].to == turn.to))) {
      ++load;
      float s = paths[ap.path].conn ? ap.s - paths[ap.path].len : ap.s;
      if (s > ahead) { ahead = s; first = -1; }
    }
    if (load < std::max(1, int(paths[turn.to].len / 17.0f))) return {};
    return {Hold::LoopFull, conn, first};
  }
  // The player isn't in the fleet's list of planned turns. A left turn
  // must still give a through driver on a priority road the normal gap.
  // Use the planned movement if known, otherwise require both lane and
  // heading to match a conflicting through movement on the same deck.
  bool crossesPlayer(const Path& turn) const {
    if (turn.turn >= -0.5f || P.u < 0.3f) return false;
    for (int n : turn.conflicts) {
      const Path& other = paths[n];
      if (other.prio >= turn.prio - 0.2f) continue;
      if (pilotSweep.empty()) {
        if (std::fabs(other.turn) > 0.5f) continue;
      } else if (ap.path != other.from || ap.next != n) continue;
      const Path& road = paths[other.from];
      if (len(P.p - other.pts.front()) > 45 + laneHalf(road)) continue;
      Loc here = onPath(other.from, P.p);
      if (here.dist > laneHalf(road)) continue;
      Smp sm = sampleAt(road, here.s);
      float along = dot(fwd2(P.yaw), sm.t);
      if (along < 0.9f || std::fabs(P.y - sm.h) > 1.3f) continue;
      float distance = road.len - other.inTrim - here.s;
      if (distance >= -0.5f && distance <= 45 && distance < 6.5f * P.u * along) return true;
    }
    return false;
  }

  Reason mustYield(const Drv& d, int conn, float dStopLane, const std::vector<Body>& B) const {
    const Path& C = paths[conn];
    float myEta = std::max(0.1f, dStopLane / std::max(d.speed, 1.5f));
    for (int c2 : C.conflicts) if (Reason r = occupiedConn(c2, B, d.self)) return r;
    if (Reason r = turnForkBlocked(d, conn, B)) return r;
    if (Reason r = circleEntryBlocked(d, conn)) return r;
    if (Reason r = loopFull(d, conn)) return r;
    if (d.self < int(cars.size()) && deadEndFull(d.self, conn)) return {Hold::DeadEnd, conn};
    int follow = d.self == int(cars.size()) ? ap.follow : cars[d.self].follow;
    if (d.self != boxSelf && follow != conn) if (Reason r = noRoom(d, conn, B)) return r;
    if (Reason r = exitBlocked(d, conn, dStopLane, B)) return r;
    if (d.self < int(cars.size()) && crossesPlayer(C)) return {Hold::ExitSwept, conn, -1};
    if (ringFull(d.self, conn)) return {Hold::RingFull, conn};
    if (crossWaitHold(d, conn)) return {Hold::Oncoming, conn};  // oncoming driver reached the narrow part first (CrossWait.inl)
    // Opposite left turns at the two ends of a short link may swing
    // across one another even though they have different junction nodes.
    // Reserve the link for a turn already in progress.
    if (C.turn < -0.7f && !paths[C.from].ring && !paths[C.to].ring) {
      for (int i = 0; i < int(cars.size()); ++i) {
        const Path& other = paths[cars[i].path];
        // A driver on the other turn may already have backed clear and
        // handed the gap to the Cruiser. Honour the same live, swept-body
        // handover here as at a single node (TurnStand.inl).
        if (!other.conn || other.node == C.node || other.turn > -0.7f ||
            len(other.pts.back() - C.pts.back()) > 10 || waitsOn(i, d.self) || turnStandYields(i, d.self)) continue;
        if (dot(sampleAt(C, C.len).t, sampleAt(other, other.len).t) < -0.7f) return {Hold::Occupied, cars[i].path, i};
      }
    }
    // A circulating car chooses its exit only when it reaches the next
    // link. With less than a car length there, a slow entrant can pull
    // into the sweep of a tight exit down the opposite lane. Keep the
    // two-second gap below until the choice is visible, then let the
    // normal turn checks take over.
    if (const int opposite = edges[paths[C.from].edge].rev; opposite >= 0 && !paths[C.from].ring &&
        paths[C.to].ring && dStopLane <= d.hl && d.speed >= 0 && d.speed < 1.5f) {
      for (int i = 0; i < int(cars.size()); ++i) {
        const Car& q = cars[i];
        const Path& approach = paths[q.path];
        if (!approach.conn || !approach.ring || q.speed < 0.3f || q.backLeft > 0) continue;
        const Path& link = paths[approach.to];
        if (link.node != C.node) continue;
        for (int n : link.nexts) {
          const Path& exit = paths[n];
          if (!exit.tight || paths[exit.to].edge != opposite) continue;
          const float space = link.len - approach.outTrim - exit.inTrim;
          if (space < 2 * q.hl && approach.len - q.s + space < q.hl + 2 * q.speed) return {Hold::MajorGap, conn, i};
        }
      }
    }
    // At a tight roundabout the entering and departing centrelines
    // can miss one another while their front corners need the same
    // space. Let the exit clear before committing to the entry.
    if (!paths[d.path].ring && paths[C.to].ring && C.tight) {
      for (int i = 0; i < int(cars.size()); ++i) {
        const Car& q = cars[i];
        int turn = paths[q.path].conn ? q.path : q.nextConn;
        if (turn < 0 || i == d.self) continue;
        const Path& exit = paths[turn];
        if (exit.node != C.node || !paths[exit.from].ring || paths[exit.to].ring) continue;
        if (q.path == turn || paths[q.path].len - q.s - exit.inTrim < q.hl + 2 * q.speed) return {Hold::MajorGap, conn, i};
      }
    }
    for (size_t i = 0; i < cars.size(); i++) {
      const Car& o = cars[i]; if (int(i) == d.self || o.nextConn < 0) continue;
      const Path& OP = paths[o.path]; if (OP.conn) continue;
      // Someone metered outside the loop cannot claim the gap from
      // the circulating driver who must move to make room for them.
      if (o.yielding && o.why == 7 && o.speed < 0.3f &&
          paths[o.nextConn].to == C.to && staysOnLoop(C)) continue;
      if (d.self == boxSelf && o.yielding && o.why == 2 && o.speed < 0.3f) continue;  // it waits for room, not for the gap
      // A queued car whose leader chain comes back to us cannot arrive first (Qanat 4577 at -523,-984: car 72 gave way
      // to car 68, queued behind car 38, which stood with car 72 in its path). Same chain test as occupiedConn.
      // The Cruiser is leader -1 to traffic: a car standing behind it at a merge, waiting on it, cannot arrive first
      // either (key 2 at 151,-181: the Cruiser on 2599 gave way to car 417 on 4110, which stood behind its body).
      if (waitsOn(int(i), d.self == int(cars.size()) ? -1 : d.self)) continue;
      if (std::find(C.conflicts.begin(), C.conflicts.end(), o.nextConn) == C.conflicts.end()) continue;
      float dB = OP.len - paths[o.nextConn].inTrim - o.s; if (dB < -0.5f || dB > 45) continue;
      if (queuedBehindSubject(int(i), d.self)) continue;  // queued behind our body short of its line (QueuePriority.inl)
      // waitsOn stops at the Cruiser. Its stationary follower cannot take
      // the gap while the pilot is stopped for us. Recheck both bodies
      // along our chosen turn until we enter it, even as we start moving.
      if (d.self < int(cars.size()) && ap.waitingFor == d.id && !pilotSweep.empty() &&
          ap.held >= 2 && std::fabs(P.u) < 0.1f && o.path == ap.path && o.s < ap.s &&
          o.waitingFor == kPlayerPass && o.idle >= 2 && o.speed < 0.1f && o.backLeft <= 0 &&
          cars[d.self].nextConn == conn) {
        bool queued = ap.gapDbg <= kStandstillGap && o.gapDbg <= kStandstillGap;
        // A follower can also be held farther back at a stop line. In a
        // prolonged wait, check the other stopped approaches as well, so
        // taking this gap cannot strand us across a second queue.
        if (!queued && ap.held >= kRecoveryDelay && o.stoppedFor >= 1.5f) {
          queued = std::none_of(cars.begin(), cars.end(), [&](const Car& q) {
            return q.id != d.id && q.id != o.id && q.speed < 0.3f && len(q.p - d.p) < 16 &&
                   !clearPass(d.self, q);
          });
        }
        if (queued && sweepClear(d.self, P.p, P.yaw, HL, HW, 0.45f, 0.125f) && clearPass(d.self, o)) continue;
      }
      float eta = std::max(0.1f, dB / std::max(o.speed, 1.5f)); float pB = paths[o.nextConn].prio, pM = C.prio;
      if (pB < pM - 0.2f) { if (eta < 6.5f) return {Hold::MajorGap, conn, int(i)}; }
      else if (pB < pM + 0.2f) { if (eta < myEta - 0.3f || (std::fabs(eta - myEta) <= 0.3f && o.id < d.id)) return {Hold::EqualGap, conn, int(i)}; }
    }
    return {};
  }

  // Two queued cars side by side where their lanes converge each find the other inside their own corridor and wait
  // for it for ever (Abraj ramp east end, lanes 2214/2215 at -822,-478: queue of nine plus the player). Once both
  // have stood 1.5 s as each other's leader, the lower id takes the gap (passId); the other keeps waiting for it.
  // Here lane 2215's right turn 14973 sweeps across lane 2214, so the passer's tail stays inside the other's corridor.
  // beside: within a car length of level; once passing, kept until the other is ahead again or 8 m away
  static bool sideBy(V2 p, float yaw, float hl, V2 q, bool passing) {
    float lon = dot(q - p, fwd2(yaw));
    return lon < hl + 1.0f && (passing || lon > -hl - 1.0f) && len(q - p) < 8.0f;
  }
  static constexpr uint32_t kPlayerPass = 0xFFFFFFFFu;  // passId of a traffic car going past the standing player
  // Keep the actual wait edge. The nearest leader need not be the car
  // holding a crossing or an exit. Indices can change between decisions
  // when another car leaves the simulation, so store stable vehicle IDs.
  uint32_t dependency(const DrvOut& o) const {
    int k = o.leader;
    if (o.yielding && o.gap > 2.1f) {
      switch (o.reason.kind) {
        case Hold::NoRoom: case Hold::ExitSwept: case Hold::Occupied: case Hold::EqualGap: case Hold::MajorGap:
          k = o.reason.car; break;
        case Hold::LoopFull:
          if (o.reason.car == Reason::kNobody) return 0;
          k = o.reason.car; break;
        case Hold::Meeting: break;
        default: return 0;
      }
    }
    if (k == -1) return kPlayerPass;
    return k >= 0 && k < int(cars.size()) ? cars[k].id : 0;
  }
  int cycleLength(uint32_t start) const {
    uint32_t id = start;
    for (size_t n = 1; n <= cars.size() + 1 && id; ++n) {
      if (id == kPlayerPass) {
        if (ap.held < 1.5f) return 0;
        id = ap.waitingFor;
      } else {
        auto it = std::find_if(cars.begin(), cars.end(), [=](const Car& c) { return c.id == id; });
        if (it == cars.end() || it->idle < 1.5f || it->speed > 0.1f || it->backLeft > 0) return 0;
        id = it->waitingFor;
      }
      if (id == start) return int(n);
    }
    return 0;
  }
  // Follow actual dependencies from the stopped pilot. At a repeat,
  // only the suffix starting at the first visit is a cycle. Cars merely
  // queued behind it must not change their turn or claim a pass.
  static constexpr float kRecoveryDelay = 10;
  bool inPilotWaitCycle(uint32_t member) const {
    if (ap.held < kRecoveryDelay || pilotSweep.empty() || std::fabs(P.u) > 0.05f) return false;
    int at[kFleetLimit]{}, found = 0;
    uint32_t id = ap.waitingFor;
    for (int step = 1; id; ++step) {
      if (id == kPlayerPass) return found != 0;
      auto it = std::find_if(cars.begin(), cars.end(), [=](const Car& c) { return c.id == id; });
      if (it == cars.end() || it->speed > 0.1f || it->stoppedFor < 1.5f || it->backLeft > 0) return false;
      int& first = at[it - cars.begin()];
      if (first) return first <= found && step - first >= 2;
      first = step;
      if (id == member) found = step;
      id = it->waitingFor;
    }
    return false;
  }
  // A lane broken into short links can waste a complete car length per
  // give-way line. In a stopped cycle, follow the lane ahead up to its
  // actual leader. Keep all the crossing and swept-path checks in force.
  void followQueue(const Drv& d, const DrvOut& o, float held, int& follow) const {
    if (follow != d.nextConn) follow = -1;
    if (held < 3 || !o.yielding || o.reason.kind != Hold::NoRoom || d.nextConn < 0 || o.gap < 3) return;
    const Path& C = paths[d.nextConn];
    if (C.ring && !pilotSweep.empty() && ap.path >= 0 && paths[ap.path].ring && o.reason.car == -1) {
      follow = d.nextConn; return;
    }
    if (C.ring || paths[C.to].ring || C.tight || std::fabs(C.turn) > 1.05f) return;
    if ((d.id == kPlayerPass && C.conflicts.empty() && paths[d.path].nexts.size() == 1) ||
        cycleLength(d.id) >= 3) follow = d.nextConn;
  }

#include "OpposingTurns.inl"
#include "ForkReserve.inl"
#include "ExitOverlap.inl"
#include "FacingArcs.inl"
#include "MergePocket.inl"
#include "ShoulderLock.inl"
#include "ForkHold.inl"
#include "TripleYield.inl"
#include "ThirdWait.inl"
#include "PlayerInterlock.inl"
#include "LoopPair.inl"
#include "CrossWait.inl"
#include "PassCreep.inl"
#include "BrakeWatch.inl"
#include "ClosedSpur.inl"
#include "PlayerWake.inl"
#include "QueuePriority.inl"

  // Two turns at the same junction can put a rear corner across the
  // other car between half-metre samples. Subdivide those sweeps when
  // choosing who goes first and how far a queue needs to withdraw.
  float meetingStep(const Car& a, const Car& b) const {
    const Path& p = paths[a.path];
    const Path& q = paths[b.path];
    return (p.conn && q.conn && p.node == q.node) || opposingTurns(a, b) ? 0.125f : 0.5f;
  }
  // A pass ignores the other car as a leader, so it is granted only when the passer's own path, swept with its body
  // plus 0.15 m, clears the other body where it stands. The bare corridor lock let passes run through cars that
  // stood across the passer's path (traffic overlaps at -567,-998 and -421,-770 on the Qanat drives).
  // The player stops any car within 0.25 m of its body (collide), so a pass by the player keeps 0.35 m.
  bool sweepClear(int self, V2 q, float qyaw, float qhl, float qhw, float margin = 0.15f, float step = 0.5f) const {
    const Car& c = cars[self];
    std::vector<FS> fs; float dStop; int stopConn;
    walk(c.path, c.s, c.nextConn, c.lat, len(q - c.p) + c.hl + qhl + 2.0f, step, false, 0, 0, fs, dStop, stopConn);
    Obb other = mkObb(q, qyaw, qhl, qhw); V2 n; float depth;
    for (const FS& f : fs) if (satObb(mkObb(f.p, yawOf(f.t), c.hl + margin, c.hw + margin), other, n, depth)) return false;
    return true;
  }
  bool sweepClear(int self, const Car& q, float margin = 0.15f) const {
    return sweepClear(self, q.p, q.yaw, q.hl, q.hw, margin, meetingStep(cars[self], q));
  }
  bool clearPass(int self, const Car& q) const {
    return sweepClear(self, q.p, q.yaw, q.hl, q.hw, 0.4f, 0.125f);
  }
  bool sideLock(const Drv& d, const Body& b) const {
    if (b.owner == -1 && !b.ghost && d.self >= 0 && d.self < int(cars.size())) return cars[d.self].passId == kPlayerPass;
    if (b.ghost || b.owner < 0 || b.owner >= int(cars.size()) || d.self < 0 || d.self > int(cars.size())) return false;
    uint32_t pass = d.self < int(cars.size()) ? cars[d.self].passId : ap.passId;  // self == cars.size(): the player
    const Car& q = cars[b.owner];
    if (!q.yieldTo || q.yieldTo != d.id || q.giveWay <= 0) return pass != 0 && q.id == pass;
    // A neighbouring driver may already be passing a different car.
    // A temporary handover only covers our stationary body. Check the
    // actual sweep afresh, including after a turn or route decision.
    if (q.backLeft > 0 || q.speed > 0 || q.lat != q.latTarget || pilotSweep.empty() || len(d.p - q.p) > 12) return false;
    if (d.self == int(cars.size())) return pilotContact(mkObb(q.p, q.yaw, q.hl, q.hw), q.h, 0.4f) > 1e8f;
    const Car& c = cars[d.self];
    return d.nextConn == c.nextConn && d.lat == c.lat && c.lat == c.latTarget && clearPass(d.self, q);
  }
  // The same lock head-on where a dual carriageway's two directions meet at one node (Marsa Malaz 4068/4055 at
  // -350,-617: car 46 bound for 17706 and car 49 just off 17705 each held the other within its corridor for good).
  // Kept until the other car is behind or 10 m away.
  static bool headOn(V2 p, float yaw, float hl, V2 q, float qyaw, bool passing) {
    float lon = dot(q - p, fwd2(yaw));
    return dot(fwd2(yaw), fwd2(qyaw)) < -0.5f && len(q - p) < 10.0f && lon > (passing ? -hl - 1.0f : 0.0f);
  }
  void sideLockCheck(Car& c, const DrvOut& o) {
    int self = int(&c - cars.data()), k = o.leader;
    if (!o.yielding && c.speed < 0.05f && c.giveWay <= 0 && k >= 0 && k < int(cars.size()) &&
        c.waitingFor == cars[k].id && inPilotWaitCycle(c.id)) {
      Car& q = cars[k];
      if (!q.passId && q.giveWay <= 0 && q.speed == 0 && q.acc <= 0 && q.idle > 4 &&
          c.path != q.path && c.lat == c.latTarget && q.lat == q.latTarget && len(c.p - q.p) < 10 &&
          clearPass(self, q)) {
        q.yieldTo = c.id;
        q.giveWay = 4;
      }
    }
    if (c.passId == kPlayerPass) {  // only while the player stands: once it moves it is a leader again
      // Stopped by touching the player (Key 8 at 1878,1241: car 83 off 15153 stood in its pass for good and the player
      // waited on it); give the pass back so the player can take the gap.
      if (std::fabs(P.u) < 0.3f && c.stun <= 0 && (sideBy(c.p, c.yaw, c.hl, P.p, true) || headOn(c.p, c.yaw, c.hl, P.p, P.yaw, true))) return;
      c.passId = 0;
    }
    if (c.passId) {  // keep the pass until the other car is no longer alongside
      for (const Car& q : cars) if (q.id == c.passId) {
        if (transferTriplePass(self, k, q)) return;
        if (stalePassBehind(self, q, k)) break;
        if ((sideBy(c.p, c.yaw, c.hl, q.p, true) || headOn(c.p, c.yaw, c.hl, q.p, q.yaw, true)) && !facingPassVoid(self, q)) return;
        if (loopPairKeep(self, q)) return;  // LoopPair.inl
        // After a withdrawal the waiting approach can be outside both
        // corridors. Keep a skew pass while that approach stays stopped
        // at this junction and the turn still clears it.
        if (ap.held >= 3 && paths[c.path].conn && q.nextConn >= 0 && paths[q.nextConn].node == paths[c.path].node &&
            q.waitingFor == c.id && q.speed < 0.05f && q.backLeft <= 0 && len(q.p - c.p) < 8 &&
            sweepClear(self, q, 0.4f)) return;
      }
      c.passId = 0;
    }
    // The same lock with the standing player inside the junction box (Qanat -300,-940.6: car 39 turning on 17819 and
    // the player at its give-way on 4105 each held the other within its corridor for good). The player cannot back
    // off, so the traffic car goes when its swept path clears the player.
    // In a two-party lock (each the other's wait) where the Cruiser's own sweep meets the car and the car has no room
    // to back off, the car may go once its swept body clears the Cruiser beyond the 0.25 m bubble that stops it on
    // contact (key 7 at -2020,447: car 1077 on the bend of 4699 cleared the Cruiser by 0.30 m and both stood for good).
    // Elsewhere the pass keeps 0.35 m.
    bool locked = c.idle > 4 && ap.held > 4 && ap.waitingFor == c.id && c.waitingFor == kPlayerPass &&
                  pilotContact(mkObb(c.p, c.yaw, c.hl, c.hw), c.h, 0.0f) < 1e8f;
    if (k == -1 && ap.passId != c.id && c.speed < 0.5f && c.idle > 1.5f && std::fabs(P.u) < 0.3f &&
        (sideBy(c.p, c.yaw, c.hl, P.p, false) || headOn(c.p, c.yaw, c.hl, P.p, P.yaw, false)) &&
        sweepClear(self, P.p, P.yaw, HL, HW, locked ? 0.3f : 0.35f)) {
      c.passId = kPlayerPass; return;
    }
    if (k < 0 || k >= int(cars.size()) || k == self) return;
    Car& q = cars[k];
    // A passer can come to rest alongside us, blocked by our own queue.
    // Transfer its pass only in a confirmed stopped cycle, when our turn
    // has a clear path past it. Keep one driver in charge of the gap.
    if (q.passId == c.id && q.backLeft <= 0 && q.acc <= 0 && c.backLeft <= 0 &&
        !o.yielding && c.idle > 4 && q.idle > 4 && c.speed < 0.05f && q.speed < 0.05f &&
        cycleLength(c.id) >= 3 && sideBy(c.p, c.yaw, c.hl, q.p, false) &&
        (sweepClear(self, q, 0.3f) || returnStoppedPass(self, q))) {
      q.passId = 0;
      c.passId = q.id;
      return;
    }
    // The corridor is a broad phase. A skew queue can form a longer
    // cycle across different links even when one driver's swept body
    // clears the neighbour. Give only that driver space to finish.
    if (c.idle > 4 && q.idle > 3 && c.speed < 0.05f && q.speed < 0.05f &&
        !o.yielding && !q.passId && q.backLeft <= 0 && c.path != q.path &&
        len(q.p - c.p) < 8 && (paths[c.path].ring || cycleLength(c.id) >= 2) &&
        sweepClear(self, q, 0.4f)) {
      c.passId = q.id;
      return;
    }
    // At a skew merge the coarse lane corridor can catch the corner of a stopped
    // car in the next lane even when the bodies are clear. Let a car already
    // alongside finish its turn only if its sweep stays clear.
    if (paths[c.path].conn && c.idle > 4 && q.idle > 4 && c.speed < 0.05f && q.speed < 0.05f &&
        !o.yielding && !q.passId && q.backLeft <= 0 && dot(q.p - c.p, fwd2(c.yaw)) < c.hl &&
        dot(fwd2(c.yaw), fwd2(q.yaw)) > 0.7f && len(q.p - c.p) < 8 &&
        sweepClear(self, q, 0.3f)) {
      c.passId = q.id;
      return;
    }
    // Lower id first; the other car takes the gap only when the lower id's own sweep is blocked and its own is clear.
    if (q.leaderDbg == self && q.passId != c.id && c.speed < 0.5f && q.speed < 0.5f && c.idle > 1.5f && q.idle > 1.5f &&
        (sideBy(c.p, c.yaw, c.hl, q.p, false) || headOn(c.p, c.yaw, c.hl, q.p, q.yaw, false)) &&
        sweepClear(self, q) && (c.id < q.id || !sweepClear(k, c))) c.passId = q.id;
    else if (exitOverlapPass(self, k)) c.passId = q.id;
    else if (loopPairPass(self, k, o)) c.passId = q.id;  // LoopPair.inl
  }
  // Nose-to-nose locks that no pass can break. Two bodies that hold each other as leader where neither swept path is
  // clear (sweepClear) cannot both go forward: overlapping lanes where a dual carriageway's one-way ways meet at a
  // node, a turn whose stop line stands in another connector's sweep (Abraj 2214/2215 with the player on 14975,
  // -820,-478; 20087/20093 at 105,214; 6235/14590 at -1445,90). Traffic can back up: after 4 s standing in such a lock
  // the traffic car (with the player always the traffic car; of two cars the higher id, or the other when the higher
  // has no room) creeps back along its own path, up to 6 m and never past its start, until the partner's swept path
  // clears it by 0.3 m (past the 0.25 m leader corridor), only when its own path behind is clear of every body.
  // Deterministic, no removal or jump: the car moves at 1 m/s on its own lane.
  // Use the actual incoming lane of a connector. A nose just inside the
  // junction can still back onto its approach without guessing a branch.
  Loc behind(const Car& c, float x) const {
    int p = c.path; float s = c.s - x;
    if (!paths[p].conn && c.prevConn >= 0 && s < paths[c.prevConn].outTrim) { s = paths[c.prevConn].len - (paths[c.prevConn].outTrim - s); p = c.prevConn; }
    if (paths[p].conn && s < 0) {
      const Path& turn = paths[p];
      p = turn.from;
      s += paths[p].len - turn.inTrim;
    }
    return {p, s};
  }
  std::tuple<V2, float, float> backPose(const Car& c, float x) const {
    Loc l = behind(c, x);
    int p = l.path; float s = l.s;
    Smp sm = sampleAt(paths[p], s); return {sm.p + perp(sm.t) * c.lat, yawOf(sm.t), sm.h};
  }
  bool reverseClear(int self, const Obb& me, float h, const std::vector<int>& line = {}, float back = 0) const {
    V2 n; float depth;
    for (size_t j = 0; j < cars.size(); j++) {
      if (int(j) == self) continue;
      const Car& q = cars[j];
      V2 p = q.p; float yaw = q.yaw, height = q.h;
      if (std::find(line.begin(), line.end(), int(j)) != line.end()) std::tie(p, yaw, height) = backPose(q, back);
      if (std::fabs(p.x - me.c.x) > 9 || std::fabs(p.z - me.c.z) > 9 || std::fabs(height - h) > 1.3f) continue;
      if (satObb(me, mkObb(p, yaw, q.hl, q.hw), n, depth)) return false;
    }
    Obb player = mkObb(P.p, P.yaw, HL, HW);
    if (std::fabs(groundAt(me.c) - h) > 1.3f || !satObb(me, player, n, depth)) return true;
    // Already alongside inside the planning cushion. Allow the first
    // half metre only if the separation is increasing. The real bodies
    // and the per-step reverse stop remain in force.
    if (back <= 0 || back > 0.5f || std::fabs(P.u) > 0.05f) return false;
    const Car& c = cars[self];
    auto gap = [&](const Obb& a) {
      float best = -1e9f;
      for (V2 axis : {a.f, a.r, player.f, player.r}) {
        float car = c.hl * std::fabs(dot(a.f, axis)) + c.hw * std::fabs(dot(a.r, axis));
        float pilot = HL * std::fabs(dot(player.f, axis)) + HW * std::fabs(dot(player.r, axis));
        best = std::max(best, std::fabs(dot(a.c - player.c, axis)) - car - pilot);
      }
      return best;
    };
    return gap(me) > std::max(0.15f, gap(mkObb(c.p, c.yaw, c.hl, c.hw)));
  }
  float backRoom(int self, int k) const {
    const Car& c = cars[self];
    bool trapped = c.idle >= 5 && cycleLength(c.id) >= 2 && (ap.held >= 2 || paths[c.path].conn);
    float limit = c.s - 0.3f;
    if (c.prevConn >= 0) limit += paths[c.prevConn].len - paths[c.prevConn].outTrim;
    std::vector<FS> pf; float pd; int pc;
    if (k == -1 && pilotSweep.empty()) walk(ap.path, ap.s, paths[ap.path].conn ? -1 : ap.next, 0.0f, len(c.p - P.p) + HL + c.hl + 6.0f, 0.5f, true, ap.goal, ap.ringCount, pf, pd, pc);
    for (float x = 0.25f; x <= kMaxBack; x += 0.25f) {
      if (!trapped && x > limit + 1e-3f) return 0;
      Loc l = behind(c, x);
      if (!paths[l.path].conn && l.s < 0.3f) return 0;
      auto [p, yaw, h_] = backPose(c, x);
      if (!reverseClear(self, mkObb(p, yaw, c.hl + 0.3f, c.hw + 0.3f), h_) && !(k == -1 && openingBackStep(self, x, p, yaw, h_)) &&
          !(k >= 0 && connectorPairStep(self, x, 0.3f, true))) return 0;  // ConnectorPair.inl
      if (k >= 0) {
        const float step = meetingStep(c, cars[k]);
        if (sweepClear(k, p, yaw, c.hl, c.hw, 0.3f, step) && forkClear(k, p, yaw, c.hl, c.hw, 0.3f, step)) return x;
        continue;
      }
      Obb stop = mkObb(p, yaw, c.hl, c.hw); V2 n; float dp;
      bool clear = pilotContact(stop, h_, 0.4f) > 1e8f;
      for (const FS& f : pf) if (std::fabs(h_ - f.h) <= 1.3f && satObb(mkObb(f.p, yawOf(f.t), HL + 0.3f, HW + 0.3f), stop, n, dp)) { clear = false; break; }
      if (clear && openedEnough(self, p, yaw, h_, pf)) return x;
    }
    return 0;
  }

  // A queue may already have closed behind a stopped driver before the
  // opposing turn came into view. Plan the same slow withdrawal for the
  // stationary followers. No one starts unless the whole movement fits,
  // including simultaneous positions on the inside and outside of bends.
  void easeBack(int self) {
    const Car& head = cars[self];
    if (ap.held < 3 || head.speed > 0.05f || head.passId || head.backLeft > 0 || head.giveWay > 0) return;
    int partner = -1;
    if (ap.waitingFor != head.id) {
      if (head.idle < 4 || cycleLength(head.id) < 2) return;
      // In a longer cycle we can free the driver waiting on us,
      // which need not be the one we are looking at.
      for (int i = 0; i < int(cars.size()); ++i) {
        const Car& q = cars[i];
        if (q.waitingFor != head.id || q.speed > 0.1f || q.idle < 1 || !cycleLength(q.id) ||
            q.path == head.path || q.nextConn == head.path || q.path == head.prevConn) continue;
        if (!sweepClear(i, head, 0.35f)) { partner = i; break; }
      }
      if (partner == -1) return;
    } else {
      // In a longer cycle the car blocking the Cruiser can be across
      // the far side of its turn. Check the actual predicted body there.
      float reach = cycleLength(head.id) >= 3 ? 18.0f : 8.0f;
      if (pilotSweep.empty() || pilotContact(mkObb(head.p, head.yaw, head.hl, head.hw), head.h, 0.4f) > reach) return;
    }
    bool sustained = inPilotWaitCycle(head.id);
    std::vector<int> line{self};
    for (size_t i = 0; i < line.size() && line.size() < 6; ++i) {
      const Car& front = cars[line[i]];
      for (int j = 0; j < int(cars.size()); ++j) {
        const Car& q = cars[j];
        if (j == partner || (q.waitingFor != front.id && q.leaderDbg != line[i]) || q.speed > 0.05f || q.idle < 1 ||
            q.backLeft > 0 || q.passId || len(q.p - front.p) > 13 || std::find(line.begin(), line.end(), j) != line.end()) continue;
        bool merge = paths[front.path].conn && q.nextConn >= 0 && paths[q.nextConn].node == paths[front.path].node &&
                     dot(fwd2(q.yaw), fwd2(front.yaw)) > 0.7f;
        // Parallel approaches can already be converging before either
        // driver enters the shared exit. Include only an aligned follower.
        if (sustained && front.nextConn >= 0 && q.nextConn >= 0 && paths[front.nextConn].to == paths[q.nextConn].to &&
            dot(fwd2(q.yaw), fwd2(front.yaw)) > 0.7f && dot(q.p - front.p, fwd2(front.yaw)) < 0) merge = true;
        if ((q.path == front.path && q.s < front.s) || q.nextConn == front.path || q.path == front.prevConn ||
            (q.nextConn >= 0 && q.nextConn == front.prevConn) || merge) {
          line.push_back(j);
          if (line.size() == 6) break;
        }
      }
    }
    for (float x = 0.25f; x <= 14; x += 0.25f) {
      bool clear = true;
      for (int j : line) {
        const Car& q = cars[j];
        Loc l = behind(q, x);
        auto [p, yaw, h] = backPose(q, x);
        if (!paths[l.path].conn && l.s < 0.3f) return;
        if (!reverseClear(j, mkObb(p, yaw, q.hl + 0.3f, q.hw + 0.3f), h, line, x) && !forkLineClear(j, line, x) &&
            !partnerGapClear(j, partner, line, x)) return;
        const float step = partner == -1 ? 0 : sustained ? 0.125f : meetingStep(head, cars[partner]);
        if (partner == -1 ? pilotContact(mkObb(p, yaw, q.hl, q.hw), h, 0.5f) < 1e8f :
                           !sweepClear(partner, p, yaw, q.hl, q.hw, 0.4f, step) ||
                           !forkClear(partner, p, yaw, q.hl, q.hw, 0.4f, step)) clear = false;
      }
      if (!clear) continue;
      for (int j : line) { cars[j].backLeft = x; cars[j].giveWay = partner == -1 ? 4 : 2; }
      if (sustained && partner >= 0) {
        cars[self].yieldTo = cars[partner].id;
        cars[self].giveWay = 4;
      }
      return;
    }
  }
  void unlockBack(Car& c, const DrvOut& o) {
    int self = int(&c - cars.data()), k = o.leader;
    // A stationary driver may already be across the nose swing before either lane corridor
    // recognises the other vehicle. Make space while the Cruiser is still on the approach.
    if (c.backLeft <= 0 && c.idle > 0.5f && c.speed < 0.05f && !pilotSweep.empty() &&
        len(c.p - P.p) < 16 && (ap.leaderDbg == self || P.u > 0.3f) &&
        pilotContact(mkObb(c.p, c.yaw, c.hl, c.hw), c.h, ap.leaderDbg == self ? 0.3f : 0.15f, true) < 10.0f) {
      c.backLeft = backRoom(self, -1);
      if (c.backLeft > 0) { c.passId = 0; return; }
    }
    // Finish braking before the reverse manoeuvre starts.
    if (c.backLeft > 0 || c.passId || c.speed > 0.05f || c.idle < 4.0f) return;
    if (k == -1) {  // this retreat follows the planned route, which only autopilot() records
      if (ap.path < 0 || ap.leaderDbg != self || std::fabs(P.u) > 0.3f || sweepClear(self, P.p, P.yaw, HL, HW, 0.35f)) return;
    } else {
      if (k < 0 || k >= int(cars.size()) || k == self) return;
      const Car& q = cars[k];
      if (q.leaderDbg != self || q.speed > 0.3f || q.idle < 4.0f || q.passId || q.backLeft > 0) return;
      bool beside = sideBy(c.p, c.yaw, c.hl, q.p, false) || headOn(c.p, c.yaw, c.hl, q.p, q.yaw, false);
      if (beside && (sweepClear(self, q) || sweepClear(k, c))) return;  // a pass will do
      if (c.id < q.id && backRoom(k, self) > 0) return;  // the higher id backs
    }
    // Prefer a checked withdrawal with a handover to the existing
    // single-car retreat when that retreat could immediately reclose.
    if (k >= 0 && inPilotWaitCycle(c.id)) {
      easeBack(self);
      if (c.backLeft > 0) return;
    }
    float x = backRoom(self, k);
    if (x > 0) { c.backLeft = x; holdForCruiser(c, k); }
  }
  DrvOut evalDrv(const Drv& d, const std::vector<Body>& B, bool goalMode, float goal, int ringCount) const {
    DrvOut o; const Path& cur = paths[d.path];
    float v0 = std::max(1.5f, cur.speed * d.vScale);
    std::vector<FS> fs; float dStop; int stopConn;
    walk(d.path, d.s, d.nextConn, d.lat, 48.0f, 2.0f, goalMode, goal, ringCount, fs, dStop, stopConn);
    float vt = v0;
    V2 lo = fs.front().p, hi = lo;
    for (const FS& f : fs) {
      lo = {std::min(lo.x, f.p.x), std::min(lo.z, f.p.z)};
      hi = {std::max(hi.x, f.p.x), std::max(hi.z, f.p.z)};
      float vc = f.k > 1e-3f ? std::sqrt(2.4f / f.k) : 99.0f; vc = std::min(vc, v0);
      vt = std::min(vt, std::sqrt(vc * vc + 2 * 2.2f * f.d));
    }
    vt = std::max(vt, 1.0f);
    float gap = 1e9f, vl = 0;
    // Reject bodies outside the sampled corridor once, before doing
    // any pair geometry. Scan in body order and keep only earlier
    // samples after a hit, so equal gaps keep the original first body.
    size_t limit = fs.size();
    for (const Body& b : B) {
      if (b.owner == d.self || b.p.x < lo.x - 9 || b.p.x > hi.x + 9 ||
          b.p.z < lo.z - 9 || b.p.z > hi.z + 9 || sideLock(d, b)) continue;
      for (size_t i = 0; i < limit; ++i) {
        const FS& f = fs[i];
        V2 rg = perp(f.t);
        V2 rel = b.p - f.p; if (std::fabs(rel.x) > 9 || std::fabs(rel.z) > 9) continue;
        float dl = wrap(b.yaw - yawOf(f.t)), cs_ = std::fabs(std::cos(dl)), sn = std::fabs(std::sin(dl));
        float extLat = b.hw * cs_ + b.hl * sn, extLon = b.hw * sn + b.hl * cs_;
        if (std::fabs(dot(rel, rg)) < d.hw + extLat + 0.25f && std::fabs(dot(rel, f.t)) < d.hl + extLon + 0.1f) {
          // A car on another level (a ramp or deck over the road, no shared node) is not in the way. Abraj: lanes
          // 2231 and 2664 cross at -1278,-205 a deck apart and a queue on each waited on the other for good.
          if (std::fabs(b.h - f.h) > 2.5f) continue;
          if (playerWakeClear(d, b, f)) continue;  // the Cruiser's straight ghost off its own curved sweep (PlayerWake.inl)
          float g = std::max(0.0f, f.d - 1.0f);
          limit = i;
          gap = g;
          o.leader = b.owner;
          vl = (!b.ghost && std::fabs(dl) < 1.2f) ? std::max(0.0f, dot(b.v, f.t)) : 0.0f;
          break;
        }
      }
      if (!limit) break;
    }
    playerWakeBrakeWatch(d, fs, B, goalMode, goal, ringCount, gap, o.leader, vl);  // bodies hidden between corridor samples on bends (BrakeWatch.inl)
    o.gap = gap; o.leaderV = vl; o.vt = vt;
    const float amax = 2.2f, bdec = kComfortBrake, s0 = kStandstillGap;
    float u = std::max(d.speed, 0.0f);
    auto idm = [&](float g, float v_l) {
      float dv = u - v_l, sStar = s0 + std::max(0.0f, u * d.T + u * dv / (2 * std::sqrt(amax * bdec)));
      return amax * (1 - std::pow(u / vt, 4.0f) - sq(sStar / std::max(g, 0.05f)));
    };
    float acc = amax * (1 - std::pow(u / vt, 4.0f));
    if (gap < 1e8f) acc = std::min(acc, idm(gap, vl));
    // junction yield
    if (stopConn >= 0 && dStop >= -0.5f && dStop < 50.0f) {
      const float brake = u * u / (2 * 5.5f);
      bool committed = (dStop - d.hl) < brake && u > 2.0f;
      if (committed && circleEntryMustStop(d, stopConn, dStop)) committed = false;
      Reason hold = committed ? Reason{} : mustYield(d, stopConn, std::max(0.0f, dStop), B);
      if (hold) circleEntryHold(d, stopConn, brake, dStop);
      // A metered ring counts as full, so the existing checks can drain it through a free exit.
      if (!committed && circleMeter(d, stopConn, brake, dStop)) hold = {Hold::RingFull, stopConn};
      if (hold) {
        o.yielding = true; o.dStop = dStop; o.reason = hold;
        acc = std::min(acc, idm((std::max(0.0f, dStop) - d.hl) + 1.2f, 0));
      }
    }
    if (d.nextConn < 0 && !cur.conn) {  // dead end
      float dE = cur.len - d.s - 1.0f;
      acc = std::min(acc, idm((dE - d.hl) + 1.2f, 0));
    }
    if (hasMedina) brakeForMedina(d, o, acc);
    o.acc = clampf(acc, -9.5f, amax);
    return o;
  }

  // Nearest point on one given path (for keeping to the planned connector).
  Loc onPath(int pi, V2 p) const {
    Loc best; const Path& P_ = paths[pi];
    for (size_t i = 0; i + 1 < P_.pts.size(); i++) {
      float t; float d = segDist(p, P_.pts[i], P_.pts[i + 1], &t);
      if (d < best.dist) { best.dist = d; best.path = pi; best.s = P_.cum[i] + t * (P_.cum[i + 1] - P_.cum[i]); }
    }
    return best;
  }

  void buildBodies(std::vector<Body>& B) const {
    B.clear();
    for (size_t i = 0; i < cars.size(); i++) { const Car& c = cars[i]; B.push_back({c.p, fwd2(c.yaw) * c.speed, c.yaw, c.hl, c.hw, int(i), false, c.h}); }
    size_t nc = cars.size();
    for (size_t i = 0; i < nc; i++) { const Car& c = cars[i]; if (c.speed > 2.0f) B.push_back(pinchGhostBody(c, int(i))); }
    V2 v = fwd2(P.yaw) * P.u + rgt2(P.yaw) * P.v;
    B.push_back({P.p, v, P.yaw, HL, HW, -1, false, pose.p.y});
    if (len(v) > 1.0f) for (float t : {0.7f, 1.4f}) B.push_back({P.p + v * t, v, P.yaw, HL, HW, -1, true, pose.p.y});
  }

  Loc locate(V2 p, float yaw, bool lanesOnly, float radius, float maxAng, float angW) {
    pathGrid.query(p, radius, qbuf);
    Loc best; float bc = 1e9f;
    for (int id : qbuf) {
      const SegRef& r = segRefs[id]; const Path& P_ = paths[r.path];
      if (lanesOnly && P_.conn) continue;
      V2 a = P_.pts[r.i], b = P_.pts[r.i + 1]; float t; float d = segDist(p, a, b, &t);
      if (d > radius) continue;
      float ang = std::fabs(wrap(yawOf(b - a) - yaw)); if (ang > maxAng) continue;
      float c = d + angW * ang;
      if (c < bc) { bc = c; best.path = r.path; best.s = P_.cum[r.i] + t * (P_.cum[r.i + 1] - P_.cum[r.i]); best.dist = d; }
    }
    return best;
  }

  // ---- spawning ----
  void refreshNear(float rIn, float rOut) {
    nearSegs.clear(); nearLen = 0;
    pathGrid.query(P.p, rOut, qbuf);
    std::vector<int> ids = qbuf;
    for (int id : ids) {
      const SegRef& r = segRefs[id]; const Path& P_ = paths[r.path]; if (P_.conn) continue;
      V2 a = P_.pts[r.i], b = P_.pts[r.i + 1]; float d = len((a + b) * 0.5f - P.p);
      if (d <= rOut) nearLen += len(b - a);
      if (d >= rIn && d <= rOut) nearSegs.push_back(id);
    }
  }
  // Free space at the initial pose doesn't guarantee enough road to
  // brake. Check the chosen connector and heading lag before publishing
  // a new car. For an unavoidable braking conflict, the straight-line
  // gap between bounding circles is a lower bound on distance to contact
  // with the present body, including through a curved merge.
  void fitSpawnSpeed(Car& c) const {
    if (hasMedina) fitMedinaSpawn(c);
    for (const Car& q : cars) {
      V2 r = q.p - c.p;
      if (dot(r, fwd2(c.yaw)) <= 0 || !forecastOverlap(c, q, -kPairBrake, Forecast::Brake)) continue;
      float gap = len(r) - std::hypot(c.hl, c.hw) - std::hypot(q.hl, q.hw);
      float room = std::max(0.0f, gap - kStandstillGap);
      c.speed = std::min(c.speed, std::sqrt(2 * kPairBrake * room));
    }
    circleEntrySpawn(c);
  }

  bool trySpawn(float rIn, float rOut) {
    if (nearSegs.empty()) return false;
    for (int tries = 0; tries < 10; tries++) {
      const SegRef& r = segRefs[nearSegs[rng.u() % nearSegs.size()]]; const Path& P_ = paths[r.path];
      if (ringTrapped(r.path)) continue;
      float s = P_.cum[r.i] + rng.f() * (P_.cum[r.i + 1] - P_.cum[r.i]);
      if (s < 3 || s > P_.len - std::min(30.0f, 0.6f * P_.len)) continue;
      Smp sm = sampleAt(P_, s); float dp = len(sm.p - P.p);
      if (dp < rIn || dp > rOut) continue;
      bool free = true;
      for (const Car& c : cars) if (len(c.p - sm.p) < 16.0f) { free = false; break; }
      if (!free) continue;
      Car c; c.style = rng.u() % kCarStyles; CarDims cd = kDims[c.style]; c.hl = cd.length * 0.5f; c.hw = cd.width * 0.5f;
      if (finalBaySpawnFull(r.path, c.hl)) continue;
      c.id = nextId++;
      c.path = r.path; c.s = s; c.vScale = 0.82f + 0.24f * rng.f(); c.T = 1.1f + 0.7f * rng.f();
      c.nextConn = chooseTrafficTurn(c); c.speed = P_.speed * c.vScale * 0.8f;
      c.p = sm.p; c.yaw = yawOf(sm.t); c.h = sm.h;
      fitSpawnSpeed(c);
      cars.push_back(c); return true;
    }
    return false;
  }
  void populate(bool initial) {
    if (!ready || lanePaths.empty()) return;
    refreshNear(initial ? 25.0f : 100.0f, 230.0f);
    int target = std::min(kFleetLimit, int(nearLen / 110.0f * density));
    int guard = 0;
    while (int(cars.size()) < target && guard++ < 200) { if (!trySpawn(initial ? 25.0f : 100.0f, 230.0f)) { if (!initial) break; } }
  }

  void bypassCheck(Car& c, const DrvOut& o, const std::vector<Body>& B, float dt) {
    const Path& P_ = paths[c.path];
    bool lid = o.leader == -1 || (o.leader >= 0 && o.leader < int(cars.size()) && cars[o.leader].idle > 20.0f);
    bool blocked = o.gap < 9.0f && o.leaderV < 0.4f && c.speed < 0.6f && !o.yielding && lid;
    c.stuck = blocked ? c.stuck + dt : 0.0f;
    if (!c.bypass && c.stuck > 4.0f && !P_.conn && c.s < P_.len - 60.0f) {
      Drv d{int(&c - cars.data()), c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, -(c.hw * 2 + 0.9f), c.hl, c.hw, c.vScale, c.T, c.id};
      DrvOut t = evalDrv(d, B, false, 0, 0);
      if (t.gap > 25.0f) { c.bypass = true; c.latTarget = d.lat; c.stuck = 0; }
    } else if (c.bypass) {
      Drv d{int(&c - cars.data()), c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, 0.0f, c.hl, c.hw, c.vScale, c.T, c.id};
      DrvOut t = evalDrv(d, B, false, 0, 0);
      V2 l0 = sampleAt(P_, c.s).p; bool clear = t.gap > 14.0f;
      for (const Body& b : B) if (!b.ghost && b.owner != d.self && len(b.p - l0) < 7.5f) clear = false;
      if ((clear && std::fabs(c.lat - c.latTarget) < 0.3f) || P_.conn) { c.bypass = false; c.latTarget = 0; }
      else if (!clear && c.s > P_.len - 12.0f) { c.acc = -8.0f; c.braking = true; }
    }
  }

  // A link between driveways can be shorter than a driver update. Check
  // storage at route selection as well as on approach, before the car can
  // commit to a full spur and leave its tail across the through lane.
  void avoidFullSpur(Car& c) const {
    avoidFinalBay(c);
    if (c.nextConn < 0 || !deadEndFull(int(&c - cars.data()), c.nextConn)) return;
    int r = -1;
    for (int n : paths[c.path].nexts)
      if (n != c.nextConn && mainNet[paths[n].to] && (r < 0 || std::fabs(paths[n].turn) < std::fabs(paths[r].turn))) r = n;
    if (r < 0) r = laneSupplyExit(c);
    if (r >= 0) c.nextConn = r;
  }

  // Do not join a stationary ring of waits if a legal turn leads out.
  // Reconsider only before the start of that turn and require space to
  // get the whole car out of the box. Never change a turn in progress.
  void leaveQueue(Car& c, Drv& d, DrvOut& o, const std::vector<Body>& bodies) const {
    const Path& lane = paths[c.path];
    if (lane.nexts.size() < 2 || c.passId || c.backLeft > 0) return;
    // A slow circulating driver with a choice can take a free exit
    // before the queue closes. Give a waiting approach a usable gap.
    bool drain = false;
    if (lane.ring && c.nextConn >= 0 && paths[c.nextConn].ring && c.speed < 4) {
      int rc = ringOf(c.path);
      for (const Car& q : cars) if (q.idle > 4 && (q.why == 2 || q.why == 3) && q.nextConn >= 0 && !paths[q.path].ring &&
          ringOf(q.nextConn) == rc && len(q.p - c.p) < 30) { drain = true; break; }
    }
    if (returnLane(c.path) && c.nextConn >= 0 && paths[c.nextConn].to == c.path && c.speed < 4)
      for (const Car& q : cars) if (q.why == 7 && q.nextConn >= 0 && paths[q.nextConn].to == c.path) {
        drain = true; break;
      }
    if (!drain) {
      if (c.idle < 3 || c.speed > 0.1f || (ap.held < 1.5f && !lane.ring)) return;
      // A terminal lane may have nominal storage for two cars while
      // the first car's final stop still occupies the exit clearance.
      // That queue has no cycle because the last car has no way on.
      const int room = o.yielding && o.reason.kind == Hold::NoRoom ? o.reason.car : -1;
      bool terminal = room >= 0 && c.nextConn >= 0 && cars[room].path == paths[c.nextConn].to &&
                      paths[cars[room].path].nexts.empty() && cars[room].idle >= 3;
      // One lane deeper: a spur whose every way on is a full dead end, all of it standing (ClosedSpur.inl).
      if (!terminal) terminal = closedSpurStalled(c, room);
      if (!terminal && cycleLength(c.id) < 3 && !inPilotWaitCycle(c.id)) return;
    }
    for (int n : lane.nexts) {
      const Path& turn = paths[n];
      float approach = lane.len - turn.inTrim - c.s;
      if (n == c.nextConn || approach < 0.25f || (!drain && turn.tight) || paths[turn.to].ring ||
          turn.to == c.path || !mainNet[turn.to]) continue;
      Drv option = d;
      option.nextConn = n;
      DrvOut test = evalDrv(option, bodies, false, 0, 0);
      if (test.yielding || test.gap < approach + turn.len + 2 * c.hl + 2 || (!drain && test.acc <= 0)) continue;
      c.nextConn = d.nextConn = n;
      c.follow = -1;
      o = test;
      return;
    }
  }

  void advance(Car& c, float ds) {
    c.s += ds;
    for (int g = 0; g < 4; g++) {
      const Path& P_ = paths[c.path];
      if (!P_.conn) {
        if (c.nextConn >= 0 && c.s >= P_.len - paths[c.nextConn].inTrim) { c.s -= P_.len - paths[c.nextConn].inTrim; c.path = c.nextConn; c.nextConn = -1; c.prevConn = -1; continue; }
        if (c.nextConn < 0 && c.s > P_.len - 0.5f) c.s = P_.len - 0.5f;
      } else if (c.s >= P_.len) {
        float left = c.s - P_.len; c.prevConn = c.path; c.path = P_.to; c.s = P_.outTrim + left;
        c.nextConn = chooseTrafficTurn(c);
        avoidFullSpur(c);
        chooseClearTurn(c);
        continue;
      }
      break;
    }
  }

  // A driver can be too late to stop by the time another car enters
  // its lane corridor. Predict both footprints through the next decision
  // and the resulting braking distance, including the lag in body yaw.
  static constexpr float kPairBrake = 9.5f;  // same limit as evalDrv
  enum class Forecast { Brake, Continue, Turn };
  struct BrakingCar {
    int path, next;
    float s, speed, yaw, lat;
    Obb box;
    float h;
    explicit BrakingCar(const Car& c) : path(c.path), next(c.nextConn), s(c.s), speed(c.speed), yaw(c.yaw), lat(c.lat),
        box(mkObb(c.p, c.yaw, c.hl, c.hw)), h(c.h) {}
  };
  // Beyond the chosen turn, use the same deterministic continuation as walk().
  void predictStop(BrakingCar& b, const Car& c, float dt, float acc, float blend) const {
    float v = std::max(0.0f, b.speed + acc * dt);
    b.s += (v + b.speed) * (0.5f * dt);
    b.speed = v;
    for (int i = 0; i < 4; ++i) {
      const Path& p = paths[b.path];
      if (p.conn) {
        if (b.s < p.len) break;
        b.s = p.outTrim + (b.s - p.len);
        b.path = p.to;
        b.next = pickNext(b.path, false, 0, 0);
      } else {
        if (b.next < 0 || b.s < p.len - paths[b.next].inTrim) break;
        b.s -= p.len - paths[b.next].inTrim;
        b.path = b.next;
        b.next = -1;
      }
    }
    Smp sm = sampleAt(paths[b.path], b.s);
    b.yaw += wrap(yawOf(sm.t) - b.yaw) * blend;
    b.box.f = fwd2(b.yaw);
    b.box.r = perp(b.box.f);
    b.lat = approach(b.lat, c.latTarget, 1.8f * dt);
    b.box.c = sm.p + perp(sm.t) * b.lat;
    b.h = sm.h;
  }

  bool forecastOverlap(const Car& c, const Car& q, float acc, Forecast mode) const {
    // Only roll out cars in range of the braking envelope. The turn
    // test gives the other driver room to continue through the merge.
    constexpr float reserve = 0.11f;  // longest decision interval plus sampling allowance
    bool turn = mode == Forecast::Turn;
    auto distance = [](float v) { return v * reserve + sq(v + 2.2f * reserve) / (2 * kPairBrake); };
    V2 r = c.p - q.p;
    float otherReach = turn ? q.speed * (c.speed / kPairBrake + 0.4f) + 2 : distance(q.speed);
    if (dot(r, r) > sq(5.9f + distance(c.speed) + otherReach)) return false;
    if (c.path == q.path && c.latTarget == q.latTarget && c.s > q.s) return false;
    BrakingCar a(c), b(q);
    float margin = turn ? 0.15f : 0.015f;
    a.box.hw += margin; a.box.hl += margin;
    float dt = std::min(0.025f, 0.4f / std::max({1.f, c.speed, q.speed}));
    float blend = 1 - std::exp(-dt / 0.10f);
    // Include 0.3 s of heading relaxation after coming to rest.
    float end = reserve + ((turn ? c.speed : std::max(c.speed, q.speed)) + 2.2f * reserve) / kPairBrake + 0.3f;
    for (float t = 0; t < end; t += dt) {
      predictStop(a, c, dt, mode == Forecast::Continue || t < c.decT ? acc : -kPairBrake, blend);
      predictStop(b, q, dt, mode != Forecast::Brake || t < q.decT ? q.acc : -kPairBrake, blend);
      V2 d = a.box.c - b.box.c;
      if (dot(d, d) > 36.0f || std::fabs(a.h - b.h) > 1.3f) continue;
      V2 n; float depth;
      if (satObb(a.box, b.box, n, depth)) return true;
    }
    return false;
  }

  // A turn away from oncoming traffic can still swing the rear corner
  // into the Cruiser. At route selection compare the braking car, with
  // its actual heading lag, to the Cruiser's simultaneous driven poses.
  bool turnClipsPlayer(const Car& c) const {
    if (pilotSweep.empty() || P.u < 0.3f || dot(fwd2(c.yaw), fwd2(P.yaw)) > -0.5f) return false;
    float end = c.decT + (c.speed + 2.2f * c.decT) / kPairBrake + 0.3f;
    if (len(c.p - P.p) > 6 + (c.speed + P.u + 2.2f * c.decT) * end) return false;
    BrakingCar b(c);
    b.box.hl += 0.15f;
    b.box.hw += 0.15f;
    float dt = std::min(0.025f, 0.4f / std::max(c.speed, P.u));
    float blend = 1 - std::exp(-dt / 0.10f);
    size_t at = 0;
    for (float t = 0; t < end; t += dt) {
      predictStop(b, c, dt, t < c.decT ? c.acc : -kPairBrake, blend);
      float d = (t + dt) * P.u;
      while (at < pilotSweep.size() && pilotSweep[at].d < d) ++at;
      if (at == pilotSweep.size()) break;
      const Footprint& a = pilotSweep[at];
      V2 normal; float depth;
      if (std::fabs(a.h - b.h) <= 1.3f && satObb(a.box, b.box, normal, depth)) return true;
    }
    return false;
  }

#include "TurnClash.inl"
#include "InsideTurn.inl"
#include "CircleEntry.inl"
#include "LanePinch.inl"
#include "TurnFork.inl"
#include "BendMeet.inl"
#include "PartnerGap.inl"
#include "BendRelief.inl"
#include "PassHold.inl"
#include "ParallelPinch.inl"
#include "MergeGrid.inl"
#include "BackingPeer.inl"
#include "TurnPromise.inl"
#include "ExitWeave.inl"
#include "ConnectorPair.inl"
#include "StoppedTurn.inl"

  // On a short link a turn can be inside stopping distance at the
  // instant the route becomes known. If that turn would put the car
  // across a neighbour even under braking, take a clear through lane.
  void chooseClearTurn(Car& c) const {
    if (c.nextConn < 0 || paths[c.path].nexts.size() < 2 || c.speed < 1.0f) return;
    float reach = 0.15f * c.speed + sq(c.speed) / (2 * kPairBrake);
    if (paths[c.path].len - paths[c.nextConn].inTrim - c.s > reach) return;
    auto blocked = [&](int n) {
      Car test = c;
      test.nextConn = n;
      if (turnClipsPlayer(test) || turnClashPlayer(test) || insideTurnClash(test) || bridgeWaitArcHeld(test)) return true;  // BridgeWait.inl
      for (const Car& q : cars)
        if (c.id != q.id && q.backLeft <= 0 && forecastOverlap(test, q, c.acc, Forecast::Turn)) return true;
      return false;
    };
    if (!blocked(c.nextConn)) return;
    int best = -1;
    for (int n : paths[c.path].nexts) {
      const Path& p = paths[n];
      if (n == c.nextConn || !mainNet[p.to] || paths[c.path].len - p.inTrim < c.s ||
          (best >= 0 && std::fabs(p.turn) >= std::fabs(paths[best].turn)) || blocked(n)) continue;
      best = n;
    }
    if (best >= 0) c.nextConn = best;
  }

  // On neighbouring lanes at a fork, a tight turn can sweep into the
  // other lane even when the two connector centrelines never cross.
  bool tightExitConflict(const Car& c, const Car& q, int turn, float acc) const {
    const Path& mine = paths[c.nextConn];
    const Path& other = paths[turn];
    if (mine.tight == other.tight || q.speed <= 0 || q.speed >= c.speed) return false;
    if (mine.tight) {
      // Our nose is at the turn. Leave a driver already turning
      // alongside us space to finish before swinging across.
      return q.path == turn && paths[c.path].len - mine.inTrim - c.s <= c.hl &&
             sideBy(c.p, c.yaw, c.hl, q.p, false) && forecastOverlap(c, q, acc, Forecast::Turn);
    }
    // We are closing from behind. Anticipate the slower driver's turn
    // if it starts before our next decision. Once it enters, only renew
    // a wait for that same driver, rechecking both forecasts.
    bool entering = q.path == turn ? c.waitingFor == q.id :
                    paths[q.path].len - other.inTrim - q.s <= q.speed * c.decT;
    return entering && dot(q.p - c.p, fwd2(c.yaw)) > 0 &&
           forecastOverlap(c, q, acc, Forecast::Turn) && forecastOverlap(c, q, acc, Forecast::Continue);
  }

  // A collision on a hypothetical stop alone is insufficient: one
  // driver may already be clearing the crossing. Intervene only if
  // waiting another decision also exhausts the braking reserve.
  void brakeForPair(int self, DrvOut& o) const {
    const Car& c = cars[self];
    if (c.backLeft > 0 || o.acc <= -kPairBrake || (c.speed == 0 && o.acc <= 0)) return;
    const bool parallel = !pilotSweep.empty() && c.nextConn >= 0 && edges[paths[c.path].edge].nLanes > 1;
    for (int j = 0; j < int(cars.size()); ++j) {
      const Car& q = cars[j];
      if (j == self || q.backLeft > 0) continue;
      // Preserve space to withdraw when a turn meets a stationary
      // oncoming queue. Use the same footprint as at turn selection.
      bool meeting = paths[c.path].conn && q.waitingFor == c.id && stoppedForTurn(c, q) &&
                     headOn(c.p, c.yaw, c.hl, q.p, q.yaw, false) &&
                     forecastOverlap(c, q, o.acc, Forecast::Turn);
      if (parallel) {
        const int turn = paths[q.path].conn ? q.path : q.nextConn;
        if (turn >= 0 && paths[turn].node == paths[c.nextConn].node && paths[turn].from != c.path &&
            paths[paths[turn].from].edge == paths[c.path].edge) {
          // An adjacent turn already braking for us can finish inside the
          // reverse cushion before our ordinary pair forecast calls a stop.
          if (q.waitingFor == c.id && q.acc <= -kPairBrake && q.gapDbg <= kStandstillGap &&
              forecastOverlap(c, q, o.acc, paths[q.path].conn ? Forecast::Turn : Forecast::Brake)) meeting = true;
          if (tightExitConflict(c, q, turn, o.acc)) meeting = true;
          if (o.leader == j && lanePinch(c, q)) meeting = true;
        }
      }
      if (!meeting && (!forecastOverlap(c, q, o.acc, Forecast::Brake) ||
                       !forecastOverlap(c, q, o.acc, Forecast::Continue))) continue;
      o.acc = -kPairBrake;
      o.leader = j;
      o.gap = 0;
      o.leaderV = 0;
      break;
    }
  }

  // The fleet fits in one word. Per-axis eight-metre buckets cover
  // both ends of a proposed step and every cell in between. Folding
  // the indices only adds candidates. Keep the old cells too, so a
  // later driver sees the whole movement of each earlier one.
  struct PairGrid {
    static_assert(kFleetLimit <= 64);
    uint64_t x[64]{}, z[64]{};
    static int cell(float v) { return int(std::floor(v / 8)); }
    explicit PairGrid(const std::vector<Car>& cars) {
      for (size_t i = 0; i < cars.size(); ++i) {
        uint64_t bit = uint64_t(1) << i;
        x[cell(cars[i].p.x) & 63] |= bit;
        z[cell(cars[i].p.z) & 63] |= bit;
      }
    }
    static uint64_t sweep(uint64_t* cells, float start, float end, uint64_t bit) {
      int a = cell(start), b = cell(end);
      uint64_t near = cells[(a - 1) & 63] | cells[a & 63] | cells[(a + 1) & 63];
      if (a != b) {
        int dir = a < b ? 1 : -1;
        while (a != b) {
          a += dir;
          cells[a & 63] |= bit;
          near |= cells[(a + dir) & 63];
        }
      }
      return near;
    }
    uint64_t neighbours(int self, V2 start, V2 end) {
      uint64_t bit = uint64_t(1) << self;
      return sweep(x, start.x, end.x, bit) & sweep(z, start.z, end.z, bit) & ~bit;
    }
  };

  // No movement may spend the last clearance, even if a driver changes
  // route between decisions or the heading is still settling at rest.
  // A common separating axis at both ends also separates the interpolated
  // centres. Cover each rotating corner's arc beyond its chord by R*da²/8.
  int sweptBlocker(int self, V2 next, float yaw, float h, const std::vector<Body>& start, PairGrid& grid) const {
    const Body& a = start[self];
    if (a.p.x == next.x && a.p.z == next.z && a.yaw == yaw && a.h == h) return -1;
    // Earlier cars have accepted their step, later cars still occupy
    // their start pose. Each later check compares both motions in time.
    for (uint64_t mask = grid.neighbours(self, a.p, next); mask; mask &= mask - 1) {
      int j = std::countr_zero(mask);
      const Body& b = start[j];
      const Car& q = cars[j];
      V2 r0 = b.p - a.p, r1 = q.p - next;
      if ((r0.x > 6 && r1.x > 6) || (r0.x < -6 && r1.x < -6) ||
          (r0.z > 6 && r1.z > 6) || (r0.z < -6 && r1.z < -6)) continue;
      if ((b.h - a.h > 1.3f && q.h - h > 1.3f) || (a.h - b.h > 1.3f && h - q.h > 1.3f)) continue;
      // A reverse step can cross a polyline corner. Subdivide large
      // heading changes so the separating axis can change mid-step.
      float da = wrap(yaw - a.yaw), db = wrap(q.yaw - b.yaw);
      int steps = 1 + int(std::max(std::fabs(da), std::fabs(db)) / 0.08f);
      float pad = 0.001f + 3.0f / 8 * (sq(da) + sq(db)) / sq(float(steps));
      auto span = [](V2 axis, V2 f, const Body& body) {
        return body.hl * std::fabs(dot(axis, f)) + body.hw * std::fabs(cross(axis, f));
      };
      V2 a0 = fwd2(a.yaw), b0 = fwd2(b.yaw), startR = r0;
      for (int k = 1; k <= steps; ++k) {
        float t = float(k) / steps;
        V2 a1 = fwd2(a.yaw + da * t), b1 = fwd2(b.yaw + db * t), endR = r0 + (r1 - r0) * t;
        bool clear = false;
        for (V2 axis : {a0, perp(a0), b0, perp(b0), a1, perp(a1), b1, perp(b1)}) {
          float u = dot(startR, axis), v = dot(endR, axis);
          if (u * v > 0 && std::fabs(u) > span(axis, a0, a) + span(axis, b0, b) + pad &&
              std::fabs(v) > span(axis, a1, a) + span(axis, b1, b) + pad) { clear = true; break; }
        }
        if (!clear) return j;
        a0 = a1; b0 = b1; startR = endR;
      }
    }
    return -1;
  }

  void stepTraffic(float dt) {
    if (!ready || lanePaths.empty()) { cars.clear(); passHolds.clear(); backMarks.clear(); publish(); return; }
    simTime += dt;
    PairGrid grid(cars);
    ap.held = !pilotSweep.empty() && std::fabs(P.u) < 0.3f ? ap.held + dt : 0;
    std::vector<Body> B; buildBodies(B);
    for (size_t i = 0; i < cars.size(); i++) {
      Car& c = cars[i];
      c.stood = c.standing ? c.stood + dt : 0;
      // The time spent waiting for one named vehicle, in physics time too. stood also runs in a queue, at a dead end
      // and while backing.
      c.stoppedFor = c.waitingFor && c.speed < 0.1f && c.backLeft <= 0 ? c.stoppedFor + dt : 0;
      c.decT -= dt;
      if (c.decT <= 0) {
        c.decT = 0.05f + 0.01f * float(i % 5);
        // A full dead end ahead: take the straightest way on instead, while still on the approach lane (a car arriving
        // at speed on a short link is committed before its line: Qanat 4077, 12.9 m, into gate lane 4079). Fixed
        // choice, no random draw; the new connector is judged like any other (give-way, room, conflicts). With no way
        // on, mustYield holds the car at its line.
        avoidFullSpur(c);
        Drv d{int(i), c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, c.lat, c.hl, c.hw, c.vScale, c.T, c.id};
        DrvOut o = evalDrv(d, B, false, 0, 0);
        if (o.yielding && blocksBox(int(i))) { boxSelf = int(i); o = evalDrv(d, B, false, 0, 0); boxSelf = -1; }
        // A ring exit with no room ahead: go round again rather than stop on the ring (Marsa Malaz, exit 13889 to 4062
        // at -380,-626: ring car 11 stood on 5380 for its queued exit and the ring, whose 4058/4059 loop feeds that same
        // exit queue, locked behind it). The ring continuation is fixed, so no random draw.
        if (o.yielding && paths[c.path].ring && !paths[c.path].conn && c.nextConn >= 0 && !paths[c.nextConn].ring &&
            noRoom(d, c.nextConn, B)) {
          int r = -1;
          for (int n : paths[c.path].nexts) if (paths[n].ring && (r < 0 || std::fabs(paths[n].turn) < std::fabs(paths[r].turn))) r = n;
          if (r >= 0) { c.nextConn = d.nextConn = r; o = evalDrv(d, B, false, 0, 0); }
        }
        leaveQueue(c, d, o, B);
        yieldMeeting(int(i), o);
        brakeForPair(int(i), o);
        parallelPinch(int(i), o);
        mergeGridHold(int(i), o);
        backingPeerHold(int(i), o);
        exitWeaveHold(int(i), o, B);  // ExitWeave.inl: slow for, then stand before, an exit drawn too late to give way
        c.waitingFor = dependency(o);
        followQueue(d, o, c.idle, c.follow);
        c.roomDbg = o.reason.car; c.why = o.yielding ? o.reason.code() : 0; c.yielding = o.yielding; c.gapDbg = o.gap; c.leaderDbg = o.leader; c.acc = o.acc; c.braking = o.acc < -0.7f || (o.yielding && c.speed < 1.0f);
        bypassCheck(c, o, B, 0.05f);
        sideLockCheck(c, o);
        bendMeetPass(c, o);
        turnPromiseKeep(c);  // TurnPromise.inl: a reversing car takes no pass over its retreat partner
        if (c.giveWay <= 0) unlockBack(c, o);
        easeBack(int(i));
        bendReliefPlan(int(i));
        stoppedTurnPlan(int(i));
        c.standing = c.speed < 0.2f && (o.yielding || o.gap < 4.0f || c.nextConn < 0);
        c.idle = c.standing ? c.idle + 0.05f : 0;
      }
      if (c.stun > 0) { c.stun -= dt; c.acc = -8.0f; c.braking = true; }
      if (bendReliefStep(int(i), dt, B, grid)) continue;
      if (c.backLeft > 0) {  // creep back along its own path at 1 m/s, then stand; the lock partner goes past
        c.speed = 0; c.acc = 0; c.braking = false;
        float mv = std::min(c.backLeft, 1.0f * dt);
        // Another car can move into the space after the manoeuvre was planned.
        const bool checked = c.turnOrigin >= 0;
        auto [next, yaw, h] = checked ? stoppedTurnPose(c, c.s-mv, c.turnOrigin) : backPose(c,mv);
        if ((checked ? !stoppedTurnStep(int(i), mkObb(next,yaw,c.hl,c.hw), h) :
            !reverseClear(int(i), mkObb(next, yaw, c.hl + 0.1f, c.hw + 0.1f), h) && !exitBackStep(int(i), next, yaw, h) &&
             !shoulderBackStep(int(i), next, yaw, h) && !connectorPairStep(int(i), mv, 0.1f, false)) ||
            sweptBlocker(int(i), next, yaw, h, B, grid) >= 0) {
          c.turnOrigin = -1; c.backLeft = 0; c.braking = true; c.decT = 0;
          continue;
        }
        Loc l = behind(c, mv);
        if (l.path != c.path) {
          c.nextConn = paths[l.path].conn ? -1 : c.path;
          c.prevConn = -1;
        }
        c.backLeft -= mv; c.path = l.path; c.s = l.s;
        c.spin = std::fmod(c.spin - mv / wheelRadius(c.style), 2 * PI);
        if (c.backLeft <= 1e-4f) {
          c.holdTurnYaw = checked;
          c.turnOrigin = -1; c.backLeft = 0;
          // Allow the other driver time to use the space just made.
          if (ap.held > 3 && c.waitingFor == kPlayerPass) c.giveWay = 4;
        }
        c.p = next; c.h = h; c.yaw = yaw;
        continue;
      }
      passHold(int(i), dt);
      if (c.giveWay > 0) { c.giveWay -= dt; c.acc = std::min(c.acc, 0.0f); c.braking = true; }
      else c.yieldTo = 0;
      // advance can enter a new lane and draw its turn. Commit the
      // route, pose and random draw together only if the step fits.
      const Car prior = c;
      const Rng saved = rng;
      float v0 = c.speed;
      c.speed = std::max(0.0f, c.speed + c.acc * dt);
      if (std::fabs(c.lat - c.latTarget) > 0.5f && c.bypass) c.speed = std::min(c.speed, 0.8f);
      float ds = 0.5f * (v0 + c.speed) * dt;
      advance(c, ds);
      c.lat += clampf(c.latTarget - c.lat, -1.8f * dt, 1.8f * dt);
      const Path& P_ = paths[c.path]; Smp sm = sampleAt(P_, c.s);
      c.p = sm.p + perp(sm.t) * c.lat; c.h = sm.h;
      float yt = yawOf(sm.t) + clampf(c.lat - c.latTarget, -1, 1) * 0.0f;
      float yOld = c.yaw;
      if (c.holdTurnYaw) {
        // Keep a parked body stationary, then steer into the outgoing
        // tangent over distance instead of rotating on the spot.
        const float change = wrap(yt - c.yaw);
        c.yaw = wrap(c.yaw + clampf(change, -.24f*ds, .24f*ds));
        if (std::fabs(change) <= .24f*ds) c.holdTurnYaw = false;
      } else c.yaw = wrap(c.yaw + wrap(yt - c.yaw) * (1 - std::exp(-dt / 0.10f)));
      if (int other = sweptBlocker(int(i), c.p, c.yaw, c.h, B, grid); other >= 0) {
        c = prior;
        rng = saved;
        c.speed = 0;
        c.acc = 0;
        c.braking = true;
        c.leaderDbg = other;
        c.waitingFor = cars[other].id;
        c.gapDbg = 0;
        continue;
      }
      float dy = wrap(c.yaw - yOld);
      if (ds > 1e-4f) c.kapF += (dy / ds - c.kapF) * std::min(1.0f, 8 * dt);
      c.steer = std::atan(WB * c.kapF); c.spin = std::fmod(c.spin + ds / wheelRadius(c.style), 2 * PI);
      c.pitch += (c.acc * 0.0045f - c.pitch) * std::min(1.0f, 6 * dt);
      c.roll += (-(c.speed * c.speed * c.kapF) * 0.0075f - c.roll) * std::min(1.0f, 6 * dt);
    }
    pilotSweep.clear();
    // despawn
    for (size_t i = 0; i < cars.size();) {
      Car& c = cars[i]; float dp = len(c.p - P.p);
      // A car that has nowhere to go leaves after six seconds: one at a dead end, and one that stands in the middle of a
      // turn, because two that lock there would wait for the player to join their queue. The second kind could still
      // drive on, so it is never taken away in front of the player within 120 m.
      const bool turning = paths[c.path].conn, unseen = dp > 120.0f || dot(fwd2(P.yaw), c.p - P.p) < 0;
      bool kill = dp > 300.0f || (c.idle > 6.0f && c.nextConn < 0 && dp > 40.0f && (!turning || unseen)) ||
                  (c.idle > 60.0f && dp > 120.0f);
      if (kill) {
        std::erase_if(passHolds, [&](const PassHoldMem& h) { return h.id == c.id || h.partner == c.id; });
        std::erase_if(backMarks, [&](const BackMark& h) { return h.id == c.id; });
        cars[i] = cars.back(); cars.pop_back();
      } else i++;
    }
    spawnT -= dt;
    if (spawnT <= 0) { spawnT = 0.4f; refreshNear(100.0f, 230.0f); int target = std::min(kFleetLimit, int(nearLen / 110.0f * density)); if (int(cars.size()) < target) trySpawn(100.0f, 230.0f); }
    publish();
  }
  void publish() {
    pub.resize(cars.size()); pubIds.resize(cars.size());
    for (size_t i = 0; i < cars.size(); i++) {
      const Car& c = cars[i]; TrafficCar& t = pub[i];
      t.pose.p = {c.p.x, c.h, c.p.z}; t.pose.yaw = c.yaw; t.pose.pitch = c.pitch; t.pose.roll = c.roll; t.pose.speed = c.speed;
      t.pose.steer = clampf(c.steer, -0.6f, 0.6f); t.pose.spin = c.spin; t.style = c.style; t.braking = c.braking; t.id = pubIds[i] = c.id;
    }
  }

  // ---- autopilot ----
  Controls autopilot() {
    Controls c;
    Loc loc = ready ? locate(P.p, P.yaw, false, 10.0f, std::fabs(P.u) < 0.5f ? 1.75f : 1.2f, 2.5f) : Loc{};
    if (loc.path < 0) { c.brake = 0.4f; return c; }
    // Stay on the planned connector: near a junction the nearest-path match can snap onto a sibling branch,
    // which would then redefine the goal heading and steer the car into it.
    if (ap.lastPath >= 0 && loc.path != ap.lastPath) {
      const Path& lp = paths[ap.lastPath];
      int plan[3] = {ap.lastPath, lp.conn ? lp.to : ap.next, (!lp.conn && ap.next >= 0) ? paths[ap.next].to : -1};
      if (loc.path != plan[1] && loc.path != plan[2]) {
        Loc keep;
        for (int pp : plan) if (pp >= 0) { Loc l = onPath(pp, P.p); if (l.dist < keep.dist) keep = l; }
        if (keep.path >= 0 && keep.dist < (ap.lastPath == ap.travel.outer ? 5.0f : 3.5f)) loc = keep;
      }
    }
    if (loc.path != ap.lastPath) {
      travelArrive(loc);
      const Path& lp = paths[loc.path];
      if (lp.conn) {
        V2 et = sampleAt(lp, lp.len).t;
        if (!lp.ring && std::fabs(lp.turn) > 0.5f) ap.goal = yawOf(et);
        if (paths[lp.from].ring && !paths[lp.to].ring) { ap.goal = yawOf(et); ap.ringCount = 0; }
        if (!paths[lp.from].ring && paths[lp.to].ring) { ap.ringCount = 0; ap.ringEdge = -1; }
      } else if (lp.ring) { if (lp.edge != ap.ringEdge) { ap.ringCount++; ap.ringEdge = lp.edge; } }
      else ap.ringCount = 0;
      ap.lastPath = loc.path;
    }
    int nc = paths[loc.path].conn ? -1 : pickNext(loc.path, true, ap.goal, ap.ringCount, &ap.travel);
    if (!paths[loc.path].conn) ap.next = nc;
    std::vector<FS> fs; float dStop; int stopConn;
    walk(loc.path, loc.s, nc, 0.0f, 70.0f, kPilotStep, true, ap.goal, ap.ringCount, fs, dStop, stopConn);
    float sp = std::max(P.u, 0.0f), ld = clampf(3.5f + 0.7f * sp, kMinLookahead, 20.0f);
    V2 rear = P.p - fwd2(P.yaw) * LB, tgt = fs.empty() ? P.p + fwd2(P.yaw) * ld : fs.back().p;
    for (const FS& f : fs) if (len(f.p - rear) >= pilotLookahead(f, ld)) { tgt = f.p; break; }
    float alpha = wrap(yawOf(tgt - rear) - P.yaw), dl = std::max(len(tgt - rear), 1.0f);
    float delta = std::atan2(2 * WB * std::sin(alpha), dl);
    c.turn = clampf(delta / steerMax(P.u), -1, 1);
    // Steering reserve (src/RouteClearance.hpp): no faster into a bend than leaves 15% of the steering limit for
    // correction. Curvature over a 3 m window (polygonal ring and loop corners), braking from the front axle at 2.2 m/s2.
    float vSteer = 1e9f;
    for (size_t i = 0; i < fs.size(); i++) {
      float k = fs[i].k;
      if (i >= 1 && i + 1 < fs.size())
        k = std::max(k, clearance::turnBetween(fs[i - 1].t.x, fs[i - 1].t.z, fs[i + 1].t.x, fs[i + 1].t.z) / std::max(fs[i + 1].d - fs[i - 1].d, 0.5f));
      vSteer = std::min(vSteer, clearance::approachSpeed(k, fs[i].d - LA, 2.2f));
    }
    std::vector<Body> B; buildBodies(B);
    Drv d{int(cars.size()), P.p, P.yaw, P.u, loc.path, loc.s, nc, 0.0f, HL, HW, 0.95f, 1.2f, 0xFFFFFFFFu};
    for (Body& b : B) if (b.owner == -1) b.owner = int(cars.size());
    predictPilot(fs, c.turn * steerMax(P.u));
    DrvOut o = evalDrv(d, B, true, ap.goal, ap.ringCount);
    // The coarse lane corridor can catch a stationary car alongside or facing us at a merge.
    // Pass only while its actual body is clear of our whole sweep, including the nose swing.
    if (ap.passId) {
      bool keep = false;
      for (const Car& q : cars) if (q.id == ap.passId && q.speed < 0.5f && q.backLeft <= 0 &&
          (len(q.p - P.p) < 8 || headOn(P.p, P.yaw, HL, q.p, q.yaw, true)) &&
          pilotContact(mkObb(q.p, q.yaw, q.hl, q.hw), q.h, 0.25f) > 1e8f) keep = true;
      if (!keep) { ap.passId = 0; o = evalDrv(d, B, true, ap.goal, ap.ringCount); }
    }
    if (shortCrossingPilot(o)) o = evalDrv(d, B, true, ap.goal, ap.ringCount);
    if (!ap.passId && o.leader >= 0 && o.leader < int(cars.size()) && P.u < 0.5f) {
      const Car& q = cars[o.leader];
      if (q.passId != kPlayerPass && q.speed < 0.3f && q.idle > 1.5f && q.backLeft <= 0 &&
          ((q.leaderDbg == -1 && sideBy(P.p, P.yaw, HL, q.p, false)) || headOn(P.p, P.yaw, HL, q.p, q.yaw, false) ||
           (ap.held > 3 && q.speed < 0.05f && len(q.p - P.p) < 8 &&
            pilotContact(mkObb(q.p, q.yaw, q.hl, q.hw), q.h, 0.4f) > 1e8f)) &&
          pilotContact(mkObb(q.p, q.yaw, q.hl, q.hw), q.h, q.yielding && q.speed < 0.05f ? 0.25f : 0.35f) > 1e8f) {
        ap.passId = q.id; o = evalDrv(d, B, true, ap.goal, ap.ringCount);
      }
    }
    if (!ap.passId && P.u < 0.5f && openingPass(o.leader)) { ap.passId = cars[o.leader].id; o = evalDrv(d, B, true, ap.goal, ap.ringCount); }  // PlayerInterlock.inl
    if (ap.passId && o.leader >= 0 && o.leader < int(cars.size()) && ap.waitingFor == cars[o.leader].id &&
        inPilotWaitCycle(ap.waitingFor)) {
      Car& q = cars[o.leader];
      if (q.waitingFor == kPlayerPass && q.speed == 0 && q.lat == q.latTarget && q.acc <= 0 && q.giveWay <= 0 &&
          q.passId != kPlayerPass && len(q.p - P.p) < 8 &&
          pilotContact(mkObb(q.p, q.yaw, q.hl, q.hw), q.h, 0.4f) > 1e8f) {
        q.yieldTo = kPlayerPass;
        q.giveWay = 4;
        o = evalDrv(d, B, true, ap.goal, ap.ringCount);
      }
    }
    if (turnStandPilot(o)) o = evalDrv(d, B, true, ap.goal, ap.ringCount);
    brakeForTraffic(o);
    // A car granted the pass past the standing Cruiser (sideLockCheck) loses it as soon as the Cruiser moves, and it
    // would stop alongside again (key 7, car 1077). Let a pass under way finish before moving off.
    if (std::fabs(P.u) < 0.3f)
      for (size_t i = 0; i < cars.size(); ++i) {
        const Car& q = cars[i];
        if (q.passId != kPlayerPass || (q.speed < 0.05f && q.acc <= 0) || q.stun > 0 ||
            !(sideBy(q.p, q.yaw, q.hl, P.p, true) || headOn(q.p, q.yaw, q.hl, P.p, P.yaw, true))) continue;
        if (o.acc > -1.0f) { o.acc = -1.0f; o.yielding = true; o.leader = int(i); o.gap = 0; o.leaderV = 0; o.reason = {Hold::Meeting}; }
        break;
      }
    ap.waitingFor = dependency(o);
    followQueue(d, o, ap.held, ap.follow);
    ap.path = loc.path; ap.s = loc.s; ap.leaderDbg = o.leader; ap.gapDbg = o.gap; ap.yielding = o.yielding; ap.why = o.yielding ? o.reason.code() : 0; ap.roomDbg = o.reason.car;
    // stationary-lane speed floor: never plan faster than the lane allows
    float a = o.acc, vt = std::min(o.vt, vSteer);
    if (vSteer < o.vt) a = std::min(a, 1.5f * (vSteer - sp));
    if (a >= -0.4f) {
      float ff = (317.0f + 0.745f * sp * sp) / 9000.0f;
      c.throttle = clampf(ff + 0.28f * a + (sp < 1.0f ? 0.08f : 0.0f), 0, 1);
      if (sp > vt + 1.5f) { c.throttle = 0; c.brake = 0.25f; }
    } else c.brake = clampf(-a / 9.0f, 0, 1);
    if (sp < 0.3f && a < 0.1f) c.brake = std::max(c.brake, 0.4f);
    return c;
  }

  // Start placement (docs/SpawnRoad.md). A start must let the car drive off: the lane has at least kSpawnRoom metres
  // of road ahead before a dead end, or reaches the through network, and the body is clear of solids. Among such lanes the old cost holds (distance
  // plus 12 m per radian of turn), searched in tiers: aligned (within 45 deg of the bearing) within 60 m, then
  // aligned within 120 m, then any lane within 90 deg within 60 m, then within 220 m. Only when none qualifies (a
  // sparse map, a lone short dead end) does the unrestricted nearest-lane pick apply, as before. A start is never
  // turned more than 90 deg from the facing asked for while any qualifying lane is in reach.
  static constexpr float kSpawnAligned = 0.7853982f, kSpawnMaxAng = 1.5707964f, kSpawnRoom = 40.0f;
  // Metres a car can drive forward from (path, s) before a dead end stops it, capped at need. A lane that reaches the
  // through network (mainNet) counts as unbounded; otherwise the walk follows connectors a few links deep.
  float roomAhead(int path, float s, float need) const {
    struct N { int p; float acc; int depth; };
    std::vector<N> st{{path, paths[path].len - s, 0}}; float best = 0;
    while (!st.empty()) {
      N n = st.back(); st.pop_back();
      if (!mainNet.empty() && mainNet[n.p]) return need;
      best = std::max(best, n.acc); if (best >= need) return need;
      if (n.depth >= 6) continue;
      for (int c : paths[n.p].nexts) {
        const Path& C = paths[c]; if (C.to < 0) continue;
        st.push_back({C.to, n.acc + C.len + paths[C.to].len, n.depth + 1});
      }
    }
    return best;
  }
  // The car body stands clear of walls and kerbs (ground solids) at the start and for 12 m along the lane: a lane
  // drawn through a gate, a building arch or a fenced compound would otherwise start the car pinned against a solid.
  bool startClear(const Path& P_, float s) const {
    std::vector<int> q;
    for (float ds = 0; ds <= 12.0f; ds += 2.0f) {
      Smp sm = sampleAt(P_, s + ds); Obb o = mkObb(sm.p, yawOf(sm.t), HL + 0.1f, HW + 0.1f);
      solidGrid.query(sm.p, HL + 1.5f, q);
      for (int i : q) { V2 n; float d; if (satSeg(o, solids[i], n, d)) return false; }
    }
    return true;
  }
  Loc locateStart(V2 p, float yaw, float radius, float maxAng) {
    pathGrid.query(p, radius, qbuf);
    std::unordered_map<int, float> room;  // per path at its far end, memoised: room ahead of s is (len - s) + that
    Loc best; float bc = 1e9f;
    for (int id : qbuf) {
      const SegRef& r = segRefs[id]; const Path& P_ = paths[r.path]; if (P_.conn) continue;
      V2 a = P_.pts[r.i], b = P_.pts[r.i + 1]; float t; float d = segDist(p, a, b, &t);
      if (d > radius) continue;
      float ang = std::fabs(wrap(yawOf(b - a) - yaw)); if (ang > maxAng) continue;
      float c = d + 12.0f * ang; if (c >= bc) continue;
      float s = P_.cum[r.i] + t * (P_.cum[r.i + 1] - P_.cum[r.i]);
      auto it = room.find(r.path); if (it == room.end()) it = room.emplace(r.path, roomAhead(r.path, P_.len, kSpawnRoom)).first;
      float sMax = P_.len + it->second - kSpawnRoom;  // latest point on the lane that still leaves kSpawnRoom ahead
      if (s > sMax) {  // too near a dead end: back down this segment to where the room starts, if it reaches
        if (sMax < P_.cum[r.i]) continue;
        s = sMax; d = len(sampleAt(P_, s).p - p); c = d + 12.0f * ang;
        if (d > radius || c >= bc) continue;
      }
      if (!startClear(P_, s)) continue;
      bc = c; best.path = r.path; best.s = s; best.dist = d;
    }
    return best;
  }
  Pose spawnNear(Vec3 a, float bearing) {
    Pose out; out.p = a; out.yaw = bearing;
    if (!ready) return out;
    Loc l;
    for (auto [radius, maxAng] : {std::pair{60.0f, kSpawnAligned}, {120.0f, kSpawnAligned}, {60.0f, kSpawnMaxAng}, {220.0f, kSpawnMaxAng}})
      if (l.path < 0) l = locateStart(xz(a), bearing, radius, maxAng);
    if (l.path < 0) l = locate(xz(a), bearing, true, 60.0f, 3.2f, 12.0f);
    if (l.path < 0) l = locate(xz(a), bearing, true, 220.0f, 3.2f, 12.0f);
    if (l.path < 0) return out;
    const Path& P_ = paths[l.path]; Smp sm = sampleAt(P_, l.s);
    out.p = {sm.p.x, sm.h, sm.p.z}; out.yaw = yawOf(sm.t);
    Smp s1 = sampleAt(P_, l.s + 2), s0 = sampleAt(P_, l.s - 2); out.pitch = std::atan2(s1.h - s0.h, std::max(0.5f, len(s1.p - s0.p)));
    return out;
  }
};

// ---------------------------------------------------------------------------------------------
std::string Motion::debugState() const {
  std::string out; char b[256];
  for (size_t ci = 0; ci < m->cars.size(); ci++) {
    const auto& c = m->cars[ci];
    const auto& P_ = m->paths[c.path];
    if (c.speed > 0.3f && !P_.conn) continue;
    std::snprintf(b, sizeof b, "car[%zu] id %u v=%.1f at (%.1f,%.1f) path %d %s s=%.1f/%.1f next=%d yield=%d gap=%.1f leader=%d idle=%.1f pass=%u yaw=%.0f why=%d room=%d\n", ci, c.id, c.speed, c.p.x, c.p.z, c.path, P_.conn ? "conn" : "lane", c.s, P_.len, c.nextConn, int(c.yielding), c.gapDbg, c.leaderDbg, c.idle, c.passId, c.yaw * 57.2958f, c.why, c.why == 2 ? c.roomDbg : -1);
    out += b;
    if (c.waitingFor) {
      std::snprintf(b, sizeof b, "wait %u on %u cycle=%d behind=%.2f\n", c.id, c.waitingFor, m->cycleLength(c.id), c.backLeft);
      out += b;
    }
  }
  const auto& a = m->ap;
  std::snprintf(b, sizeof b, "player path %d s=%.1f next=%d yield=%d gap=%.1f leader=%d pass=%u why=%d room=%d\n", a.path, a.s, a.next, int(a.yielding), a.gapDbg, a.leaderDbg, a.passId, a.why, a.why == 2 ? a.roomDbg : -1);
  out += b;
  std::snprintf(b, sizeof b, "wait player on %u cycle=%d held=%.2f\n", a.waitingFor, m->cycleLength(Impl::kPlayerPass), a.held);
  out += b;
  // route clearance (docs/RouteClearance.md): fitted lanes and connectors, and any ground solid touching the body
  {
    std::vector<int> q; m->solidGrid.query(m->P.p, 4.0f, q);
    Obb o = mkObb(m->P.p, m->P.yaw, HL + 0.1f, HW + 0.1f);
    for (int i : q) {
      V2 n; float d; if (!satSeg(o, m->solids[i], n, d)) continue;
      const auto& s = m->solids[i];
      std::snprintf(b, sizeof b, "solid (%.2f,%.2f)-(%.2f,%.2f) depth=%.2f two=%d\n", s.a.x, s.a.z, s.b.x, s.b.z, d, int(s.two));
      out += b;
    }
    if (a.path >= 0) {
      const auto& pp = m->paths[a.path];
      std::snprintf(b, sizeof b, "route %s from=%d to=%d len=%.1f fits lanes=%d conns=%d island=%d off=%.2f\n", pp.conn ? "conn" : "lane", pp.from, pp.to, pp.len, m->laneFits, m->connFits, m->islandCuts, m->onPath(a.path, m->P.p).dist);
      out += b;
    }
  }
  return out;
}
Motion::Motion() : m(new Impl) { m->rng.s ^= uint64_t(m->seed) * 0x2545F4914F6CDD1Dull; }
Motion::~Motion() = default;
Motion::Motion(Motion&&) noexcept = default;
Motion& Motion::operator=(Motion&&) noexcept = default;
void Motion::init(const MapData& map) { m->init(map); }
void Motion::reset(Vec3 position, float yaw) {
  m->medinaTicks = 0;
  m->simTime = 0;  // timed rules compare differences of this float, so its rounding must not depend on earlier drives; what stores its times is cleared below
  m->thirdWaitReset();  // ThirdWait.inl: no episode survives a reset
  m->rng = Rng(); m->rng.s ^= uint64_t(m->seed) * 0x2545F4914F6CDD1Dull; m->nextId = 1; m->cars.clear(); m->passHolds.clear(); m->backMarks.clear(); m->spawnT = 0;
  m->mergeGridCommits.clear();  // a new trip reuses car ids: no hold commits carry over (MergeGrid.inl)
  m->ap = Impl::Ap(); m->pilotSweep.clear(); m->ap.goal = yaw; m->resetPlayer({position.x, position.z}, yaw, position.y);
  { FixtureStats& f = m->fixStats; f.passes = f.pairTests = f.contacts = f.hits = 0; f.maxPairs = 0; }
  m->populate(true); m->publish();
}
void Motion::step(float dt, const Controls& c) {
  dt = std::clamp(dt, 0.0f, 0.1f); if (dt <= 0) return;
  m->stepTraffic(dt); m->stepPlayer(dt, c);
  m->advanceMedina(dt);
}
float Motion::medinaSignalTime() const { return m->medinaTime(); }
Pose Motion::player() const { return m->pose; }
const std::vector<TrafficCar>& Motion::traffic() const { return m->pub; }
Pose Motion::spawnNear(Vec3 a, float b) const { return m->spawnNear(a, b); }
bool Motion::onRoad(Vec3 p) const { return m->onRoadXZ({p.x, p.z}, p.y); }
void Motion::setRoadSurface(std::function<bool(Vec3)> surface) { m->surface = std::move(surface); }
Controls Motion::autopilot() const { return m->autopilot(); }
Motion::PilotPath Motion::pilotPath() const {
  const int id = m->ap.path;
  if (id < 0 || id >= int(m->paths.size())) return {};
  const auto& path = m->paths[id];
  auto lane = [&](int i) {
    const auto& p = m->paths[i];
    const auto& edge = m->edges[p.edge];
    return PilotPath::Lane{edge.way, p.edge, p.laneIdx, edge.rev >= 0 && edge.rev < p.edge};
  };
  // The match is the one chosen by steering before integration. Measure
  // the new pose against that path without running the pilot a second time.
  const auto location = m->onPath(id, m->P.p);
  return {lane(path.conn ? path.from : id), lane(path.conn ? path.to : id), id, location.s,
          path.len, location.dist, sampleAt(path,location.s).h, path.conn, !path.conn && m->ap.next<0};
}
const std::vector<TrafficCar>& Motion::parked() const { return m->parkedPub; }
float Motion::groundHeight(Vec3 p, float hint) const { return m->groundH({p.x, p.z}, hint); }
const Motion::Telemetry& Motion::telemetry() const { return m->tel; }
void Motion::setTrafficDensity(float d) { m->density = std::clamp(d, 0.0f, 2.0f); }
void Motion::setSeed(uint32_t s) { m->seed = s; m->rng = Rng(); m->rng.s ^= uint64_t(s) * 0x2545F4914F6CDD1Dull; }
size_t Motion::roadSegmentCount() const { return m->rsegs.size(); }
const std::vector<uint32_t>& Motion::trafficIds() const { return m->pubIds; }
size_t Motion::setFixtures(const std::vector<Fixture>& f, bool keepInLane) { return m->setFixtures(f, keepInLane); }
size_t Motion::setRoadBarriers(const std::vector<RoadBarrier>& b) { return m->setRoadBarriers(b); }
const std::vector<Fixture>& Motion::fixtures() const { return m->fixtures; }
const FixtureStats& Motion::fixtureStats() const { return m->fixStats; }
}  // namespace pearl
