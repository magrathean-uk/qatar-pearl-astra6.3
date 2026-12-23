// StreetLife layer: street furniture seen in the survey, pontoons on the mapped piers, moored and moving boats,
// articulated pedestrians on pavements and promenades. Portable C++23.
#include "StreetLife.hpp"
#include "StreetLifeKit.hpp"
#include "MarinaFleet.hpp"
#include "MarinaStaff.hpp"
#include "MarsaCrew.hpp"
#include "TeatroAttendant.hpp"
#include "AlhambraKeeper.hpp"
#include "MotionRoad.hpp"
#include "ParkGrade.hpp"
#include "Roads.hpp"
#include "Quays.hpp"
#include "MedinaLife.hpp"
#include "DebsTerrace.hpp"
#include "WestBerths.hpp"
#include "LawnHeads.hpp"
#include "SevillaGate.hpp"
#include "ParkChat.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <unordered_map>
namespace pearl {
namespace streetlife {
using namespace kit;
namespace {
constexpr float kSea = -1.5f;
inline float hashf(uint64_t x) {  // deterministic 0..1
  x ^= x >> 33; x *= 0xff51afd7ed558ccdULL; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL; x ^= x >> 33;
  return float(x >> 40) / float(1ULL << 24);
}
inline float sstep(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3 - 2 * t); }
inline Vec3 rotY(Vec3 v, float yaw, float pitch = 0) { return geo_detail::Rot(yaw, pitch, 0)(v); }
inline float yawOf(Vec3 d) { return std::atan2(d.x, -d.z); }

// ---------------------------------------------------------------- polygon index (land, inland water, buildings)
struct PolyIndex {
  // Edge i runs from p[i - 1] to p[i]. The edges are filed in 4 m bands of z: band k holds edge[first[k]..first[k + 1]).
  struct Ring { std::vector<Vec3> p; float x0, z0, x1, z1; std::vector<int> first{}, edge{}; };
  static constexpr float kBand = 4;
  static int band(const Ring& r, float z) { return int((z - r.z0) / kBand); }
  std::vector<Ring> rings;
  float cell = 64;
  std::unordered_map<int64_t, std::vector<int>> grid;
  static int64_t key(int x, int z) { return (int64_t(x) << 32) ^ uint32_t(z); }
  void add(const std::vector<Vec3>& p) {
    if (p.size() < 3) return;
    Ring r{p, 1e9f, 1e9f, -1e9f, -1e9f};
    for (auto& q : p) { r.x0 = std::min(r.x0, q.x); r.x1 = std::max(r.x1, q.x); r.z0 = std::min(r.z0, q.z); r.z1 = std::max(r.z1, q.z); }
    // Two passes over the edges: count per band, then file.
    const size_t n = p.size();
    r.first.assign(size_t(band(r, r.z1)) + 2, 0);
    auto bands = [&](size_t i, auto visit) {
      const float za = p[i].z, zb = p[i ? i - 1 : n - 1].z;
      for (int k = band(r, std::min(za, zb)); k <= band(r, std::max(za, zb)); k++) visit(size_t(k));
    };
    for (size_t i = 0; i < n; i++) bands(i, [&](size_t k) { r.first[k + 1]++; });
    for (size_t k = 1; k < r.first.size(); k++) r.first[k] += r.first[k - 1];
    r.edge.resize(size_t(r.first.back()));
    std::vector<int> next(r.first.begin(), r.first.end() - 1);
    for (size_t i = 0; i < n; i++) bands(i, [&](size_t k) { r.edge[size_t(next[k]++)] = int(i); });
    int id = int(rings.size()); rings.push_back(std::move(r));
    const Ring& R = rings.back();
    for (int x = int(std::floor(R.x0 / cell)); x <= int(std::floor(R.x1 / cell)); x++)
      for (int z = int(std::floor(R.z0 / cell)); z <= int(std::floor(R.z1 / cell)); z++) grid[key(x, z)].push_back(id);
  }
  bool contains(float x, float z) const {
    auto it = grid.find(key(int(std::floor(x / cell)), int(std::floor(z / cell))));
    if (it == grid.end()) return false;
    for (int id : it->second) {
      const Ring& r = rings[id];
      if (x < r.x0 || x > r.x1 || z < r.z0 || z > r.z1) continue;
      // Only edges that cross this z can change the answer, and all of them are in its band.
      const size_t k = size_t(band(r, z));
      bool in = false;
      for (int e = r.first[k]; e < r.first[k + 1]; e++) {
        const size_t i = size_t(r.edge[size_t(e)]), j = i ? i - 1 : r.p.size() - 1;
        const Vec3 &a = r.p[i], &b = r.p[j];
        if ((a.z > z) != (b.z > z) && x < (b.x - a.x) * (z - a.z) / (b.z - a.z) + a.x) in = !in;
      }
      if (in) return true;
    }
    return false;
  }
};
// segment index for distance queries
struct Seg { Vec3 a, b; float half; int way; };
struct SegIndex {
  std::vector<Seg> segs; float cell = 16;
  std::unordered_map<int64_t, std::vector<int>> grid;
  void add(Seg s) {
    int id = int(segs.size()); segs.push_back(s);
    float pad = s.half + 1;
    for (int x = int(std::floor((std::min(s.a.x, s.b.x) - pad) / cell)); x <= int(std::floor((std::max(s.a.x, s.b.x) + pad) / cell)); x++)
      for (int z = int(std::floor((std::min(s.a.z, s.b.z) - pad) / cell)); z <= int(std::floor((std::max(s.a.z, s.b.z) + pad) / cell)); z++)
        grid[PolyIndex::key(x, z)].push_back(id);
  }
  static float dist(const Seg& s, float x, float z) {
    float dx = s.b.x - s.a.x, dz = s.b.z - s.a.z, l2 = dx * dx + dz * dz;
    float t = l2 > 1e-9f ? std::clamp(((x - s.a.x) * dx + (z - s.a.z) * dz) / l2, 0.f, 1.f) : 0.f;
    return std::hypot(x - s.a.x - dx * t, z - s.a.z - dz * t);
  }
  // clearance from (x,z) to the nearest deck edge (negative = on a deck)
  float clearance(float x, float z) const {
    auto it = grid.find(PolyIndex::key(int(std::floor(x / cell)), int(std::floor(z / cell))));
    float best = 1e9f;
    if (it != grid.end()) for (int id : it->second) best = std::min(best, dist(segs[id], x, z) - segs[id].half);
    return best;
  }
};

// ---------------------------------------------------------------- routes and people
struct Route { std::vector<Vec3> p; std::vector<float> cum; float L = 0; int64_t way = 0; };
Vec3 routeAt(const Route& r, float s, Vec3* dir) {
  s = std::clamp(s, 0.f, r.L);
  size_t i = size_t(std::upper_bound(r.cum.begin(), r.cum.end(), s) - r.cum.begin());
  i = std::clamp<size_t>(i, 1, r.p.size() - 1);
  float l = r.cum[i] - r.cum[i - 1], t = l > 1e-6f ? (s - r.cum[i - 1]) / l : 0.f;
  Vec3 d = r.p[i] - r.p[i - 1]; d.y = 0;
  if (dir) *dir = unit(d);
  return r.p[i - 1] + (r.p[i] - r.p[i - 1]) * t;
}
struct Person {
  int route = -1;            // -1: standing at sp
  float v = 1.3f, t0 = 0, pa = 4, pb = 4, chatS = -1, chatDur = 0, lat = 0.45f, scale = 1;
  bool mirror = false;
  Vec3 sp; float syaw = 0; int talk = 0;
  int outfit = 3;
};
struct PoseOut { Vec3 pos; float yaw; float dist; float amp; bool walking; int chat; float shuffle = 0; };  // shuffle: 0..1 through small steps on the spot
struct World {
  marina_staff::Site staff;
  marsa_crew::Site crew;
  teatro_attendant::Site attendant;   // Teatro Palazzo 4 pier (src/TeatroAttendant.hpp)
  alhambra_keeper::Site keeper;       // Medina fountain garden lamp cleaner (src/AlhambraKeeper.hpp)
  std::vector<Prop> props;
  std::vector<Boat> boats;
  std::vector<Route> routes;
  std::vector<Person> people;
  std::vector<Route> boatLanes;    // moving boats
  PolyIndex land, inland, buildings;
  uint32_t part[kOutfits][PartCount]{};
  uint32_t boatMesh[fleet::kDesigns][fleet::DetailCount]{};
  Vec3 boatCentre[fleet::kDesigns]{};
  std::vector<uint8_t> boatDesign;  // fleet design per moored boat (parallel to boats)
  std::vector<float> boatScale;     // uniform hull scale per moored boat
  std::vector<uint32_t> tintId;     // paint choice per moored boat (kept stable when measured berths replace a row)
  bool built = false;
  std::unordered_map<int64_t, std::vector<int>> personGrid, boatGrid;
};
World& W() { static World w; return w; }
constexpr int kMoverDesign = 10;  // the launch that cruises the marina lanes (centre console)
constexpr float kBoatCell = 96, kPersonFar = 38, kPersonMax = 170;

// Match the renderer's local-to-world transform for the static mesh centres
// and the line ends. All four meshes have the same bounds centre.
Vec3 boatPoint(const Boat& b, Vec3 local, float scale) {
  return b.p + (right(b.yaw) * scale * local.x + Vec3{0, scale * local.y, 0} - forward(b.yaw) * scale * local.z);
}
Color boatTint(size_t id) {
  // Sun-warmed, cool or slightly weathered paint. Keep the choice through the handover.
  float t = hashf(uint64_t(id) * 7919 + 13);
  return t < .33f ? Color{1.f,.985f,.95f} : t < .66f ? Color{.95f,.97f,1.f} : Color{.93f,.93f,.92f};
}

PoseOut schedule(const World& w, const Person& p, float t) {
  if (p.route < 0) return {p.sp, p.syaw, 0, 0, false, p.talk};
  const Route& r = w.routes[p.route];
  float L = r.L, v = p.v;
  float stop = p.chatS >= 0 ? std::max(0.f, p.chatS - 0.42f) : -1.f;
  float cd = stop >= 0 ? p.chatDur : 0.f;
  float T = 2 * L / v + cd + p.pa + p.pb;
  float tt = std::fmod(t + p.t0, T); if (tt < 0) tt += T;
  float cyc = std::floor((t + p.t0) / T);
  float s = 0, dir = 1, walked = 0; bool walking = true; int chat = 0;
  float turn = -1;  // end pause: 0..1 through the turn, 1 once complete; dir stays the arrival direction
  float a1 = stop >= 0 ? stop / v : L / v;
  if (tt < a1) { s = tt * v; walked = s; }
  else if (stop >= 0 && tt < a1 + cd) { s = stop; walked = s; walking = false; chat = 1; }
  else if (tt < L / v + cd) { s = stop >= 0 ? stop + (tt - a1 - cd) * v : tt * v; walked = s; }
  else if (tt < L / v + cd + p.pb) { s = L; walked = L; walking = false; turn = std::clamp((tt - L / v - cd) / std::min(1.2f, p.pb), 0.f, 1.f); }
  else if (tt < 2 * L / v + cd + p.pb) { float q = (tt - L / v - cd - p.pb) * v; s = L - q; walked = L + q; dir = -1; }
  else { s = 0; walked = 2 * L; walking = false; dir = -1; turn = std::clamp((tt - 2 * L / v - cd - p.pb) / std::min(1.2f, p.pa), 0.f, 1.f); }
  if (p.mirror) { s = L - s; dir = -dir; }
  Vec3 d; Vec3 c = routeAt(r, s, &d);
  const float heading = yawOf(d * dir);
  float yaw = heading;
  if (turn >= 0) yaw += kit::PI * sstep(turn);  // end pause: turn round once over ~1.2 s, then wait facing back
  // keep right, closing in for a conversation and stepping aside in its last 1.2 s, so that the two pass clear
  float latF = 1, shuffle = turn;
  if (stop >= 0 && tt < a1) latF = sstep((stop - tt * v - 0.2f) / 1.5f);
  else if (chat) { shuffle = 1 + (tt - a1 - cd) / 1.2f; latF = sstep(shuffle); }
  // turning: drift across from the arrival side to the departure side, never past the route end
  c = c + Vec3{std::cos(heading), 0, std::sin(heading)} * (p.lat * (turn < 0 ? latF : std::cos(kit::PI * sstep(turn))));
  // gait amplitude fades in and out over the last/first 0.7 m before a stop
  float amp = 1;
  if (walking) {
    float ls = p.mirror ? L - s : s;
    float dn = 1e9f;
    if (dir * (p.mirror ? -1 : 1) > 0) { dn = std::min(L - ls, ls); if (stop >= 0) dn = std::min(dn, std::fabs(ls - stop)); }
    else dn = std::min(ls, L - ls);
    amp = sstep(dn / 0.4f) * 0.8f + 0.2f;
  } else amp = 0;
  return {c, yaw, cyc * 2 * L + walked, amp, walking, chat, shuffle};
}
struct Limbs { float hip[2], knee[2], ankle[2], sh[2], el[2]; Vec3 pel; float lean; bool stance[2]; };
// Gait: per leg cycle u in [0,1), stance 62% with the foot planted (it moves back exactly one stride per cycle), swing
// 38% with lift. Hip and knee come from two-link IK towards the ankle target, so stance feet stay on the ground.
constexpr float kStride = 1.08f, kStanceF = 0.6f, kLeg = kThigh + kShin;
void ik(float x, float h, float& hip, float& knee) {  // ankle target (x forward, h below the hip joint), unscaled
  float D = std::min(std::hypot(x, h), kLeg - 0.002f);
  float ck = (kThigh * kThigh + kShin * kShin - D * D) / (2 * kThigh * kShin);
  knee = -(kit::PI - std::acos(std::clamp(ck, -1.f, 1.f)));
  float ca = (kThigh * kThigh + D * D - kShin * kShin) / (2 * kThigh * D);
  hip = std::atan2(x, h) + std::acos(std::clamp(ca, -1.f, 1.f));
}
Limbs limbs(const PoseOut& po, float t, float scale, int talk, uint32_t seed, float ground, float strideMul) {
  Limbs L{};
  float a = po.walking ? po.amp : 0.f;
  const float stride = kStride * strideMul;
  float xs = 0.5f * kStanceF * stride * a;                 // foot reach ahead of the hip at heel strike
  float H = std::sqrt(kLeg * kLeg - xs * xs) - 0.004f;        // hip height above the ankle with straight legs at double support
  float u0 = po.dist / (stride * scale);
  float bob = 0;
  float xf[2], lift[2];
  for (int k = 0; k < 2; k++) {
    float u = u0 + (k ? 0.5f : 0.f); u -= std::floor(u);
    if (u < kStanceF) {
      xf[k] = xs * (1 - 2 * u / kStanceF); L.stance[k] = true;
      float e = std::max(0.f, (u - 0.7f * kStanceF) / (0.3f * kStanceF));   // heel rises onto the toe before push-off
      lift[k] = 0.06f * a * e * e; L.ankle[k] = -std::asin(std::min(0.9f, lift[k] / 0.17f));
    }
    else {
      float w = (u - kStanceF) / (1 - kStanceF);
      xf[k] = -xs + 2 * xs * sstep(w); lift[k] = 0.11f * a * std::sin(kit::PI * w); L.stance[k] = false;
      L.ankle[k] = a * (0.35f * std::sin(kit::PI * w) - 0.12f * w);
    }
  }
  // mid-stance rise, small (the knee takes up the rest)
  for (int k = 0; k < 2; k++) if (L.stance[k]) bob = std::max(bob, (kLeg - 0.006f - H) * 0.8f * (1 - std::pow(xf[k] / std::max(xs, 1e-3f), 2.f)));
  float hp = H + bob;
  for (int k = 0; k < 2; k++) {
    ik(xf[k], hp - lift[k], L.hip[k], L.knee[k]);
    L.sh[k] = 0.55f * (xs > 1e-3f ? -xf[k] / std::max(kLeg, 1e-3f) : 0.f);
    L.el[k] = 0.22f + 0.25f * std::max(0.f, L.sh[k]);
  }
  if (!po.walking) {
    float sway = std::sin(t * 0.7f + float(seed % 97)) * 0.012f;
    ik(sway, kLeg - 0.006f, L.hip[0], L.knee[0]);
    ik(-sway * 0.5f, kLeg - 0.006f, L.hip[1], L.knee[1]);
    hp = kLeg - 0.006f;
    L.sh[0] = 0.04f; L.sh[1] = 0.06f; L.el[0] = 0.25f; L.el[1] = 0.3f;
    L.stance[0] = L.stance[1] = true;
    if (po.shuffle > 0 && po.shuffle < 1) {  // stepping aside or turning round: four quick steps, one foot always down
      float n = std::floor(po.shuffle * 4), up = 0.07f * std::sin(kit::PI * (po.shuffle * 4 - n));
      int foot = (int(n) + int(seed)) & 1;
      ik(0, hp - up, L.hip[foot], L.knee[foot]); L.stance[foot] = false;
    }
    if (po.chat || talk) {
      float g = std::sin(t * 1.6f + float(seed % 13));
      int arm = seed & 1;
      L.sh[arm] = 0.25f + 0.12f * g; L.el[arm] = 1.1f + 0.3f * std::sin(t * 2.3f + float(seed % 7));
    }
  }
  L.pel = {po.pos.x, ground + (hp + kAnkle) * scale, po.pos.z};
  L.lean = po.walking ? -0.05f * a : 0.f;
  return L;
}
struct Placed { Vec3 sole[2]; };
// emit the articulated body; returns sole centres
Placed emitBody(std::vector<Instance>* out, const World& w, const Person& p, const PoseOut& po, const Limbs& L) {
  Placed res{};
  float s = p.scale, yaw = po.yaw;
  Vec3 S{s, s, s};
  const uint32_t* m = w.part[p.outfit];
  bool robe = robed(p.outfit);
  auto put = [&](uint32_t mesh, Vec3 at, float pitch) { if (out) out->push_back(Instance{mesh, at, yaw, S, {1, 1, 1}, 0, 6000, pitch, 0}); };
  put(m[Torso], L.pel, L.lean);
  for (int k = 0; k < 2; k++) {
    float side = k ? 1.f : -1.f;
    Vec3 hip = L.pel + rotY({side * kHipX * s, 0, 0}, yaw);
    Vec3 knee = hip + rotY({0, -kThigh * s, 0}, yaw, L.hip[k]);
    Vec3 ank = knee + rotY({0, -kShin * s, 0}, yaw, L.hip[k] + L.knee[k]);
    if (!robe) put(m[Thigh], hip, L.hip[k]);
    put(m[Shin], knee, L.hip[k] + L.knee[k]);
    put(m[Foot], ank, L.ankle[k]);
    res.sole[k] = ank + rotY({0, -kAnkle * s, -0.045f * s}, yaw, L.ankle[k]);
    Vec3 sh = L.pel + rotY({side * kShoulderX * s, kShoulderY * s, 0}, yaw, L.lean);
    Vec3 el = sh + rotY({0, -kUpper * s, 0}, yaw, L.sh[k]);
    put(m[UpperArm], sh, L.sh[k]);
    put(m[Forearm], el, L.sh[k] + L.el[k]);
  }
  return res;
}

// ---------------------------------------------------------------- build helpers
struct Chunker {  // spatially grouped static geometry, ~120 m chunks
  std::unordered_map<int64_t, Geo> g; float cell = 120;
  Geo& at(Vec3 p) { return g[PolyIndex::key(int(std::floor(p.x / cell)), int(std::floor(p.z / cell)))]; }
  void finish(Scene& sc, float farD, size_t& inst) {
    for (auto& [k, geo] : g) {
      if (geo.empty()) continue;
      Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
      Geo::bounds(geo.m, lo, hi);
      Vec3 c = (lo + hi) * 0.5f;
      for (auto& v : geo.m.v) v.p = v.p - c;
      uint32_t id = geo.finish(sc);
      sc.objects.push_back(Instance{id, c, 0, {1, 1, 1}, {1, 1, 1}, 0, farD});
      inst++;
    }
  }
};
const Way* findWay(const MapData& m, int64_t id) { for (auto& w : m.ways) if (w.id == id && w.get("pearl") == "road") return &w; return nullptr; }
// nearest point on a road way: arc length, lateral signed offset (+ right of way direction), tangent
struct Snap { float s = 0, lat = 0, dist = 1e9f; Vec3 dir; const Way* w = nullptr; };
Snap snapTo(const Way& w, float x, float z) {
  Snap best; float acc = 0;
  for (size_t i = 1; i < w.pts.size(); i++) {
    Vec3 a = w.pts[i - 1], b = w.pts[i];
    float dx = b.x - a.x, dz = b.z - a.z, l = std::hypot(dx, dz);
    if (l < 1e-6f) continue;
    float t = std::clamp(((x - a.x) * dx + (z - a.z) * dz) / (l * l), 0.f, 1.f);
    float px = a.x + dx * t, pz = a.z + dz * t, d = std::hypot(x - px, z - pz);
    if (d < best.dist) { best.dist = d; best.s = acc + t * l; best.dir = {dx / l, 0, dz / l}; best.lat = (x - px) * (-dz / l) + (z - pz) * (dx / l); best.w = &w; }
    acc += l;
  }
  return best;
}
Vec3 wayPoint(const Way& w, float s, Vec3* dir) {
  float acc = 0;
  for (size_t i = 1; i < w.pts.size(); i++) {
    Vec3 a = w.pts[i - 1], b = w.pts[i]; float l = std::hypot(b.x - a.x, b.z - a.z);
    if (s <= acc + l || i + 1 == w.pts.size()) {
      float t = l > 1e-6f ? std::clamp((s - acc) / l, 0.f, 1.f) : 0.f;
      if (dir) *dir = unit(Vec3{b.x - a.x, 0, b.z - a.z});
      return a + (b - a) * t;
    }
    acc += l;
  }
  return w.pts.back();
}
// pavement point on a road: lateral offset from the kerb (0 = kerb edge, 1 = outer pavement edge), side +1 right of way
float paveWidth(const Way& w) { int r = roadRank(w); std::string h = w.get("highway"); if (h == "service") return 1.5f; return r <= 3 ? 1.6f : 2.4f; }
Vec3 pavePoint(const Way& w, float s, float side, float frac) {
  Vec3 d; Vec3 c = wayPoint(w, s, &d);
  float hw = roadHalfWidth(w), pw = paveWidth(w);
  float off = hw + 0.24f + pw * frac;
  Vec3 rt{-d.z, 0, d.x};
  Vec3 p = c + rt * (side * off);
  p.y = wayHeight(w, s, wayLength(w)) + 0.124f + 0.015f * pw * frac;
  return p;
}
}  // namespace

const std::vector<Prop>& props() { return W().props; }
const std::vector<Boat>& boats() { return W().boats; }
bool water(float x, float z) { const World& w = W(); return !w.land.contains(x, z) || w.inland.contains(x, z); }
bool inBuilding(float x, float z) { return W().buildings.contains(x, z); }

std::vector<Body> people(float t) {
  const World& w = W();
  std::vector<Body> out;
  uint32_t seed = 0;
  for (const Person& p : w.people) {
    PoseOut po = schedule(w, p, t);
    Limbs L = limbs(po, t, p.scale, p.talk, seed, po.pos.y, robed(p.outfit) ? 0.76f : 1.f);
    Placed pl = emitBody(nullptr, w, p, po, L);
    Body b; b.pelvis = L.pel; b.sole[0] = pl.sole[0]; b.sole[1] = pl.sole[1]; b.yaw = po.yaw; b.ground = po.pos.y;
    b.walking = po.walking; b.stance[0] = L.stance[0]; b.stance[1] = L.stance[1]; b.outfit = p.outfit; b.route = p.route;
    out.push_back(b); seed++;
  }
  return out;
}
std::vector<Boat> movingBoats(float t) {
  const World& w = W();
  std::vector<Boat> out;
  for (size_t i = 0; i < w.boatLanes.size(); i++) {
    const Route& r = w.boatLanes[i];
    float v = 2.6f, T = 2 * r.L / v + 20;
    float tt = std::fmod(t + 37.f * i, T), s;
    float dir = 1, stopped = 0;
    if (tt < r.L / v) s = tt * v; else if (tt < r.L / v + 10) { s = r.L; stopped = tt - r.L / v; } else if (tt < 2 * r.L / v + 10) { s = r.L - (tt - r.L / v - 10) * v; dir = -1; } else { s = 0; dir = -1; stopped = tt - 2 * r.L / v - 10; }
    s = std::clamp(s, 0.f, r.L);
    Vec3 d; Vec3 p = routeAt(r, s, &d);
    Boat b; b.p = {p.x, kSea, p.z}; b.yaw = yawOf(d * dir) + kit::PI * sstep((stopped - 1) / 8);  // swing round within the 10 s stop
    b.type = fleet::design(kMoverDesign).cls; b.len = fleet::design(kMoverDesign).len; b.beam = fleet::design(kMoverDesign).beam; b.phase = float(i);
    out.push_back(b);
  }
  return out;
}

namespace {
struct Hot { float x, z, r, dens; };
const Hot kHot[] = {{-540, -840, 260, 0.8f}, {-980, -60, 330, 1.0f}, {139, 203, 220, 0.9f}, {724, 324, 200, 0.6f},
                    {-1650, -240, 170, 0.5f}, {-36, -675, 200, 0.5f}};
float hotDensity(float x, float z) {
  float d = 0;
  for (auto& h : kHot) if (std::hypot(x - h.x, z - h.z) < h.r) d = std::max(d, h.dens);
  return d;
}
void finishRoute(Route& r) {
  r.cum.assign(r.p.size(), 0.f);
  for (size_t i = 1; i < r.p.size(); i++) r.cum[i] = r.cum[i - 1] + std::hypot(r.p[i].x - r.p[i - 1].x, r.p[i].z - r.p[i - 1].z);
  r.L = r.cum.empty() ? 0 : r.cum.back();
}
// split a dense sample list into valid runs of at least minL
template <class Ok> void addRuns(std::vector<Route>& out, const std::vector<Vec3>& pts, Ok ok, float minL, int64_t way) {
  Route cur; cur.way = way;
  auto flush = [&]() { finishRoute(cur); if (cur.p.size() >= 2 && cur.L >= minL) out.push_back(cur); cur.p.clear(); };
  for (auto& p : pts) { if (ok(p)) cur.p.push_back(p); else flush(); }
  flush();
}
bool streetlifeInside(const std::vector<Vec3>& r, float x, float z) {  // even-odd point in ring (x, z)
  bool in = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) in = !in;
  return in;
}
std::vector<Vec3> resample(const std::vector<Vec3>& in, float step) {
  std::vector<Vec3> out;
  for (size_t i = 1; i < in.size(); i++) {
    Vec3 a = in[i - 1], b = in[i]; float l = std::hypot(b.x - a.x, b.z - a.z);
    int n = std::max(1, int(std::ceil(l / step)));
    for (int k = 0; k < n; k++) out.push_back(a + (b - a) * (float(k) / n));
  }
  if (!in.empty()) out.push_back(in.back());
  return out;
}
}  // namespace

Stats buildLayer(Scene& sc, const MapData& map, const RoadFootprint& fp) {
  World& w = W();
  w = World{};
  Stats st;
  const size_t m0 = sc.meshes.size(), o0 = sc.objects.size();
  for (const Way& way : map.ways) {
    std::string k = way.get("pearl");
    if (!way.closed) continue;
    if (k == "land") w.land.add(way.pts);
    else if (k == "water") w.inland.add(way.pts);
    else if (k == "building" || k == "buildingpart") { w.buildings.cell = 48; w.buildings.add(way.pts); }
  }
  for (int o = 0; o < kOutfits; o++) for (int p = 0; p < PartCount; p++) w.part[o][p] = sc.add(personPart(o, Part(p)));
  for (int t = 0; t < fleet::kDesigns; t++) {
    for (int lod = 0; lod < fleet::DetailCount; ++lod) w.boatMesh[t][lod] = sc.add(fleet::yacht(t, lod));
    Vec3 lo, hi;
    Geo::bounds(sc.meshes[w.boatMesh[t][fleet::Mid]], lo, hi);
    w.boatCentre[t] = (lo + hi) * .5f;
  }
  const uint32_t mHyd = sc.add(hydrant()), mGuard = sc.add(guardU()), mBin = sc.add(bin()), mPost = sc.add(chainPost()), mCone = sc.add(cone());
  Chunker furniture, decks, lines;
  auto prop = [&](PropKind k, Vec3 p, float yaw, Color tint = {1, 1, 1}) {
    uint32_t mesh = k == PropKind::Hydrant ? mHyd : k == PropKind::Guard ? mGuard : k == PropKind::Bin ? mBin : k == PropKind::ChainPost ? mPost : mCone;
    p.y -= 0.01f;  // seat into the pavement
    sc.objects.push_back(Instance{mesh, p, yaw, {1, 1, 1}, tint, 0, 320});
    w.props.push_back({k, p, yaw});
  };

  // ---------------- key 1, Street 201 (q294, q310, 01_0290)
  const Way* s201 = findWay(map, 256499053);
  const Way* s201b = findWay(map, 256499042);
  auto onPavement = [&](const Way* way, float hx, float hz, float frac, Vec3 travel, PropKind kind, float guardFrac) {
    if (!way) { st.notes.push_back("street 201 way missing"); return; }
    Snap sn = snapTo(*way, hx, hz);
    float side = sn.lat >= 0 ? 1.f : -1.f;
    float along = dot(sn.dir, travel) >= 0 ? 1.f : -1.f;  // way direction vs travel direction
    Vec3 p = pavePoint(*way, sn.s, side, frac);
    Vec3 d; wayPoint(*way, sn.s, &d);
    prop(kind, p, yawOf(d * along));
    if (kind == PropKind::Hydrant) {
      Vec3 g = pavePoint(*way, sn.s + along * 0.85f, side, guardFrac);
      prop(PropKind::Guard, g, yawOf(d * along));
      if (fp.onCarriageway(p.x, p.z, p.y) || !fp.onPaved(p.x, p.z, 0)) st.notes.push_back("hydrant not on pavement");
    }
  };
  // first guarded hydrant (survey -377.8,-810.7), left pavement for northbound, beyond the first crossing
  onPavement(s201, -377.8f, -810.7f, 0.74f, {0, 0, -1}, PropKind::Hydrant, 0.5f);
  // second one beyond the bridge, left of travel a few metres before crossing (-315.41,-920.48) (q310)
  onPavement(s201b ? s201b : s201, -322.8f, -917.9f, 0.7f, unit(Vec3{0.515f, 0, -0.857f}), PropKind::Hydrant, 0.45f);
  // bins: green on the apartment side before the crossing (q294), black on the park side (01_0290)
  onPavement(s201, -387.6f, -777.5f, 0.88f, {0, 0, -1}, PropKind::Bin, 0);
  if (s201) {
    // Lower edge of the west loading strip, measured in Q_0861 through Q_0870.
    prop(PropKind::Cone, {-392.45f, 0.f, -769.08f}, .16f);
    Snap sn = snapTo(*s201, -376.f, -779.f);
    Vec3 p = pavePoint(*s201, sn.s, sn.lat >= 0 ? 1.f : -1.f, 0.9f); Vec3 d; wayPoint(*s201, sn.s, &d);
    prop(PropKind::Bin, p, yawOf(d), {0.28f, 0.22f, 0.26f});
    // waist-high chain on black and gold posts along the park edge, east side, z -789 .. -761
    Snap a = snapTo(*s201, -373.5f, -788.5f), b = snapTo(*s201, -381.f, -761.5f);
    float side = a.lat >= 0 ? 1.f : -1.f;
    std::vector<Vec3> posts;
    for (float s = std::min(a.s, b.s); s <= std::max(a.s, b.s) + 1e-3f; s += 2.2f) {
      Vec3 q = pavePoint(*s201, s, side, 0.96f);
      if (fp.onCarriageway(q.x, q.z, q.y)) continue;
      posts.push_back(q);
    }
    for (size_t i = 0; i < posts.size(); i++) {
      Vec3 dd; wayPoint(*s201, snapTo(*s201, posts[i].x, posts[i].z).s, &dd);
      prop(PropKind::ChainPost, posts[i], yawOf(dd));
      // no chain over a skipped post: the service-drive openings stay clear of the 2.2 m links
      if (i + 1 < posts.size() && lawnheads::linkable(posts[i], posts[i + 1])) {
        std::vector<Vec3> ch;
        Vec3 p0 = posts[i] + Vec3{0, 0.77f, 0}, p1 = posts[i + 1] + Vec3{0, 0.77f, 0};
        for (int k = 0; k <= 10; k++) { float t = k / 10.f; Vec3 q = p0 + (p1 - p0) * t; q.y -= 0.14f * 4 * t * (1 - t); ch.push_back(q); }
        furniture.at(p0).pipe(ch, 0.011f, {0.03f, 0.03f, 0.03f}, Metal, 5);
      }
    }
    // pop-up sprinkler heads on the east lawn by drive 771916794 (Q_0869 .. Q_0878), grass only, visual only
    bool drive = false;
    for (const Way& way : map.ways) drive |= way.id == lawnheads::kDrive && way.get("pearl") == "road";
    if (!drive) st.notes.push_back("street 201 drive 771916794 missing");
    else for (Vec3 c : lawnheads::kHeads) {
      if (fp.onCarriageway(c.x, c.z, c.y)) { st.notes.push_back("lawn head on carriageway"); continue; }
      lawnheads::head(furniture.at(c), c);
    }
  }
  // Sevilla Street mouth piers and the UDC slab on the eastbound Pearl Boulevard verge (docs/SevillaGate.md)
  if (const auto sg = sevillagate::locate(map); !sg.ok) st.notes.push_back("sevilla gate anchors changed");
  else {
    for (const auto& s : sg.pier) sevillagate::pier(furniture.at(s.p), s);
    sevillagate::panel(furniture.at(sg.panel.p), sg.panel);
  }
  // ---------------- key 2, Pearl Boulevard eastbound under the tower footbridge (f3205): cones and a queue at the kerb
  const Way* pb = findWay(map, 151542337);
  std::vector<Person> fixedPeople;
  if (pb) {
    Snap a = snapTo(*pb, -1703.f, -221.f);
    for (int k = 0; k < 18; k++) {
      float s = a.s + 4.f + k * 3.2f;
      Vec3 q = pavePoint(*pb, s, 1, 0.16f); Vec3 d; wayPoint(*pb, s, &d);
      if (fp.onCarriageway(q.x, q.z, q.y)) continue;
      prop(PropKind::Cone, q, yawOf(d) + 0.3f * k);
    }
    // queue of four at the kerb near the bridge, facing along the road; a coverall worker by the cones
    for (int k = 0; k < 4; k++) {
      float s = a.s + 30.f - k * 0.85f;
      Vec3 q = pavePoint(*pb, s, 1, 0.55f + 0.08f * float(k % 2)); Vec3 d; wayPoint(*pb, s, &d);
      Person p; p.sp = q; p.syaw = yawOf(d) + (k == 0 ? -0.9f : 0.12f * float(k % 3) - 0.1f);
      p.outfit = k == 1 ? 2 : k == 2 ? 0 : k == 3 ? 4 : 1; p.scale = 0.95f + 0.04f * float(k % 3); p.talk = k == 2;
      fixedPeople.push_back(p);
    }
    { Vec3 q = pavePoint(*pb, a.s + 14.f, 1, 0.62f); Vec3 d; wayPoint(*pb, a.s + 14.f, &d);
      Person p; p.sp = q; p.syaw = yawOf(d) - 1.2f; p.outfit = 5; p.talk = 1; fixedPeople.push_back(p); }
    // pavement walkers on the same strip
    std::vector<Vec3> pts;
    for (float s = std::max(0.f, a.s - 30.f); s < std::min(wayLength(*pb), a.s + 110.f); s += 2.f) pts.push_back(pavePoint(*pb, s, 1, 0.5f));
    size_t r0 = w.routes.size();
    addRuns(w.routes, pts, [&](Vec3 q) { return !fp.onCarriageway(q.x, q.z, q.y) && !w.buildings.contains(q.x, q.z); }, 40.f, pb->id);
    for (size_t r = r0; r < w.routes.size(); r++) {
      Person p; p.route = int(r); p.outfit = 5; p.v = 1.35f; p.t0 = 3; p.lat = 0.2f; fixedPeople.push_back(p);
      Person q2 = p; q2.outfit = 3; q2.mirror = true; q2.t0 = 41; q2.v = 1.2f; fixedPeople.push_back(q2);
    }
  }
  // ---------------- the white T-shirt stroller on the right park path (q294), path 771916787
  for (const Way& way : map.ways) if (way.id == 771916787 && way.get("pearl") == "path") {
    Route r; r.way = way.id;
    std::vector<Vec3> pts;
    for (auto q : way.pts) if (q.z < -745.f && q.z > -814.f) { q.y = -0.018f; pts.push_back(q); }
    pts = resample(pts, 1.f);
    const verge201::Grade grade(map);
    for (auto& q : pts) q = grade.walkPoint(q);
    std::vector<Route> runs;
    auto ok = [&](Vec3 q) { for (float dx = -0.8f; dx <= 0.81f; dx += 0.4f) for (float dz = -0.8f; dz <= 0.81f; dz += 0.4f) if (fp.onCarriageway(q.x + dx, q.z + dz, 0.5f) || w.buildings.contains(q.x + dx, q.z + dz)) return false; return true; };
    addRuns(runs, pts, ok, 15.f, way.id);
    std::sort(runs.begin(), runs.end(), [](const Route& a, const Route& b) { return a.L > b.L; });
    if (!runs.empty()) {
      r = runs[0];
      w.routes.push_back(r);
      Person p; p.route = int(w.routes.size() - 1); p.outfit = 3; p.v = 1.15f; p.t0 = 0; p.pa = 6; p.pb = 9; p.lat = 0.25f; p.scale = 1.02f;
      fixedPeople.push_back(p);
    }
  }
  st.props = w.props.size();

  // ---------------- generic promenades and pavements in the busy quarters
  std::vector<Route> gen;
  for (const Way& way : map.ways) {
    std::string kind = way.get("pearl");
    if (way.pts.size() < 2 || way.closed) continue;
    bool isPath = kind == "path", isRoad = kind == "road";
    if (!isPath && !isRoad) continue;
    std::string hw = way.get("highway");
    if (isBridge(way) || isTunnel(way) || way.get("man_made") == "pier" || way.get("footway") == "crossing") continue;
    if (isPath && !(hw == "footway" || hw == "pedestrian" || hw == "path")) continue;
    if (isRoad && !(hw == "residential" || hw == "tertiary" || hw == "living_street" || hw == "secondary")) continue;
    if (way.id == 771916787 || way.id == 151542337) continue;
    Vec3 mid = way.pts[way.pts.size() / 2];
    float dens = hotDensity(mid.x, mid.z);
    if (dens <= 0) continue;
    float L = wayLength(way);
    if (L < 30) continue;
    if (hashf(uint64_t(way.id) * 7 + 1) > (isPath ? 0.75f : 0.3f) * dens) continue;
    std::vector<Vec3> pts;
    if (isPath) {
      for (auto q : resample(way.pts, 2.f)) { q.y = fp.onPaved(q.x, q.z, -0.6f) ? 0.13f : -0.018f; pts.push_back(q); }
    } else {
      float side = hashf(uint64_t(way.id) * 13) < 0.5f ? -1.f : 1.f;
      for (float s = 0; s <= L; s += 2.f) {
        // Street 100 has a planted central reservation. Its waterside
        // footway narrows to a kerb at the merge and at the UDC forecourt.
        bool waterside = way.id == abraj::street100;
        Vec3 p = pavePoint(way, s, waterside ? 1.f : side, waterside ? .34f : .5f);
        if (waterside && (p.x < -1883.f || p.x > -1723.f)) continue;
        pts.push_back(p);
      }
    }
    auto okAt = [&](Vec3 q) {
      return !fp.onCarriageway(q.x, q.z, q.y + 0.5f) && !fp.inTrench(q.x, q.z) && !w.buildings.contains(q.x, q.z) && !water(q.x, q.z);
    };
    for (size_t i = 0; i < pts.size(); i++) {  // probe both shoulders of the walking line (walkers keep right, groups stand aside)
      Vec3 d = unit(pts[std::min(i + 1, pts.size() - 1)] - pts[i > 0 ? i - 1 : 0]); Vec3 rt{-d.z, 0, d.x};
      if (!okAt(pts[i] + rt * 0.7f) || !okAt(pts[i] - rt * 0.7f)) pts[i].y = 1e6f;
    }
    addRuns(gen, pts, [&](Vec3 q) { return q.y < 1e5f && okAt(q); }, 25.f, way.id);
  }
  // people for generic routes (quiet district: one or two per route, a few chatting pairs)
  std::vector<Person> genPeople;
  for (size_t r = 0; r < gen.size() && genPeople.size() < 150; r++) {
    const Route& R = gen[r];
    int idx = int(w.routes.size()); w.routes.push_back(R);
    uint64_t h = uint64_t(R.way) * 31 + r;
    auto pick = [&](uint64_t k) { float u = hashf(h + k); return u < 0.22f ? 0 : u < 0.32f ? 1 : u < 0.52f ? 2 : u < 0.72f ? 3 : u < 0.92f ? 4 : 5; };
    Person p; p.route = idx; p.v = 1.1f + 0.35f * hashf(h + 2); p.t0 = 200 * hashf(h + 3); p.pa = 3 + 8 * hashf(h + 4); p.pb = 3 + 8 * hashf(h + 5);
    p.outfit = pick(6); p.scale = 0.93f + 0.13f * hashf(h + 7); p.lat = 0.35f + 0.2f * hashf(h + 8);
    if (R.way == abraj::street100) p.lat = .32f;  // two walkers between the kerb and rail
    if (R.L > 40 && hashf(h + 9) < 0.4f) {  // two walkers meet half way and stop to talk
      p.chatS = R.L * 0.5f; p.chatDur = 10 + 15 * hashf(h + 10); p.pa = p.pb = 3;
      Person q = p; q.mirror = true; q.outfit = pick(11); q.scale = 0.93f + 0.13f * hashf(h + 12);
      genPeople.push_back(p); genPeople.push_back(q);
    } else {
      genPeople.push_back(p);
      if (R.L > 70 && hashf(h + 13) < 0.5f) { Person q = p; q.t0 += 0.5f * (2 * R.L / q.v); q.outfit = pick(14); q.v *= 0.95f; genPeople.push_back(q); }
    }
    if (R.way != abraj::street100 && hashf(h + 15) < 0.18f) {  // a standing group of two or three beside the route
      Vec3 d; Vec3 c = routeAt(R, R.L * (0.25f + 0.5f * hashf(h + 16)), &d);
      Vec3 rt{-d.z, 0, d.x};
      Vec3 g = c + rt * 1.6f;
      auto okG = [&](Vec3 q) { return !fp.onCarriageway(q.x, q.z, q.y + 0.5f) && !w.buildings.contains(q.x, q.z) && !water(q.x, q.z); };
      int n = 2 + (hashf(h + 17) < 0.4f);
      std::vector<Person> grp;
      for (int k = 0; k < n; k++) {
        float a = 2 * kit::PI * k / n + hashf(h + 18);
        Person s; s.sp = g + Vec3{0.5f * std::cos(a), 0, 0.5f * std::sin(a)}; s.syaw = yawOf(Vec3{-std::cos(a), 0, -std::sin(a)});
        s.outfit = pick(20 + k); s.talk = k == 0; s.scale = 0.94f + 0.1f * hashf(h + 30 + k);
        bool ok = okG(s.sp);
        for (float rr = 0.3f; rr <= 0.61f && ok; rr += 0.3f) for (int q = 0; q < 8 && ok; q++) ok = okG(s.sp + Vec3{rr * std::cos(q * 0.785f), 0, rr * std::sin(q * 0.785f)});
        if (ok) grp.push_back(s);
      }
      if (grp.size() >= 2) genPeople.insert(genPeople.end(), grp.begin(), grp.end());
    }
  }
  w.people = fixedPeople;
  w.people.insert(w.people.end(), genPeople.begin(), genPeople.end());
  // canal-front cafe terraces in Qanat (src/Quays.hpp), placed before the sweep so walkers keep clear of the tables
  { quays::Stats qs = quays::build(sc, map, fp); for (auto& n : qs.notes) st.notes.push_back("quays: " + n); }
  {  // Medina Centrale restaurant walk terraces and its walkers (src/MedinaLife.hpp), also before the sweep
    medina::Stats ms = medina::build(sc, map, fp); for (auto& n : ms.notes) st.notes.push_back("medina: " + n);
    std::vector<int> routeOf;
    for (const auto& mp : medina::paths()) { Route r; r.p = mp.pts; finishRoute(r); routeOf.push_back(int(w.routes.size())); w.routes.push_back(r); }
    for (const auto& mw : medina::walkers()) {
      Person p; p.route = routeOf[size_t(mw.path)]; p.v = mw.v; p.t0 = mw.t0; p.pa = mw.pa; p.pb = mw.pb; p.lat = mw.lat; p.scale = mw.scale; p.outfit = mw.outfit; p.mirror = mw.mirror;
      w.people.push_back(p);
    }
    for (const auto& ms2 : medina::standers()) { Person p; p.sp = ms2.p; p.syaw = ms2.yaw; p.outfit = ms2.outfit; p.talk = ms2.talk; p.scale = ms2.scale; w.people.push_back(p); }
  }
  // four adults talking on the eastern park lawn (src/ParkChat.hpp), standing, before the sweep
  for (const auto& m : parkchat::members(map)) { Person p; p.sp = m.p; p.syaw = m.yaw; p.outfit = m.outfit; p.talk = m.talk; p.scale = m.scale; w.people.push_back(p); }
  {  // sweep every schedule over a full cycle; drop anyone who would leave walkable ground (corners between samples)
    const auto terrace = debs::build(sc, map, fp);
    auto walkable = [&](Vec3 q) { return !fp.onCarriageway(q.x, q.z, q.y + 0.5f) && !w.buildings.contains(q.x, q.z) && !water(q.x, q.z) && !quays::blocked(q.x, q.z) && !medina::blocked(q.x, q.z) && !terrace.blocked(q); };
    std::vector<Person> keep;
    size_t dropped = 0;
    for (const Person& p : w.people) {
      bool ok = true;
      if (p.route < 0) ok = walkable(p.sp);
      else {
        const Route& R = w.routes[p.route];
        float T = 2 * R.L / p.v + p.chatDur + p.pa + p.pb;
        // The sweep runs only at load, on the banded ring index. A 0.4 s stride missed a brief
        // carriageway crossing at the turn near (-1192.8, -42.0).
        for (float t = 0; t < T && ok; t += 0.05f) ok = walkable(schedule(w, p, t - p.t0).pos);
      }
      if (ok) keep.push_back(p); else dropped++;
    }
    w.people.swap(keep);
    if (dropped) st.notes.push_back(std::to_string(dropped) + " pedestrians dropped by the walkable sweep");
  }
  st.routes = w.routes.size();
  st.people = w.people.size();
  for (auto& p : w.people) st.walkers += p.route >= 0;

  // ---------------- pontoons and jetties on the mapped piers (pearl=line, man_made=pier)
  struct DeckSeg { Vec3 a, b, n; float off, half, y; bool floating; int64_t way; float extSide[2]; float wa = 0, wb = 0; };  // extSide: deck edge distance per side (-1 none); wa, wb: deck width at each end of a full-width half (0: rectangle)
  std::vector<DeckSeg> dsegs;
  SegIndex deckIdx;
  // Piers A and B (docs/PierAB.md): measured berths replace the generic rows while the outlines match exactly. Their two
  // edges are 5-14 m apart, wider than the generic 4.5 m pairing, so a wider pairing fills the full-width walk.
  std::unordered_map<int64_t, const Way*> calib;
  for (const Way& way : map.ways) {
    if (way.id != westberths::kPierA && way.id != westberths::kPierB) continue;
    if (westberths::matches(way)) calib[way.id] = &way;
    else st.notes.push_back("measured berths skipped: pier way " + std::to_string(way.id) + " differs from the survey");
  }
  // With both outlines matched they close one ring: one full-width walk, its float and rubbing strip on every face.
  const bool ringDeck = calib.count(westberths::kPierA) && calib.count(westberths::kPierB);
  std::vector<Vec3> abRing;
  if (ringDeck) {
    const auto& PB = calib[westberths::kPierB]->pts; const auto& PA = calib[westberths::kPierA]->pts;
    abRing.assign(PB.begin(), PB.end());
    abRing.insert(abRing.end(), PA.begin() + 1, PA.end() - 1);
  }
  std::vector<DeckSeg> wide;      // full-width decks of the calibrated outlines (draw and berth clearance)
  std::vector<int> wideOf;        // per dseg: index into wide, or -1
  SegIndex wideIdx;               // every deck, with the calibrated outlines at full width
  for (const Way& way : map.ways) {
    if (way.get("pearl") != "line" || way.get("man_made") != "pier" || way.pts.size() < 2) continue;
    st.pierWays++;
    bool fl = way.get("floating") == "yes";
    float y = fl ? kSea + 0.42f : -0.28f;
    const auto& P = way.pts;
    size_t n = P.size();
    for (size_t i = 1; i < n; i++) {
      Vec3 a = P[i - 1], b = P[i]; a.y = b.y = 0;
      float l = std::hypot(b.x - a.x, b.z - a.z);
      if (l < 0.3f) continue;
      Vec3 d = (b - a) / l, nr{-d.z, 0, d.x};
      Vec3 m = (a + b) * 0.5f;
      auto probe = [&](Vec3 from, float sg, float reach) {  // distance to the facing edge of the same outline
        for (float t = 0.4f; t <= reach; t += 0.2f) {
          Vec3 q = from + nr * (sg * t);
          for (size_t j = 1; j < n; j++) {
            if (j + 1 >= i && j <= i + 1) continue;
            Seg sj{P[j - 1], P[j], 0, 0};
            if (SegIndex::dist(sj, q.x, q.z) < 0.25f) return t;
          }
        }
        return 1e9f;
      };
      auto pairing = [&](float reach, float maxW) {  // the facing edge of the same outline within reach, if any
        float gap[2] = {probe(m, -1.f, reach), probe(m, 1.f, reach)};
        DeckSeg ds{a, b, nr, 0, fl ? 1.0f : 1.2f, y, fl, way.id, {0, 0}};
        if (gap[0] < reach || gap[1] < reach) {
          int s = gap[0] < gap[1] ? 0 : 1; float sg = s ? 1.f : -1.f;
          float wdt = std::clamp(gap[s] * 0.5f, 0.5f, maxW);
          ds.off = sg * wdt * 0.5f; ds.half = wdt * 0.5f;
          ds.extSide[s] = -1; ds.extSide[1 - s] = 0;  // the outline side faces open water
        } else { ds.extSide[0] = ds.extSide[1] = ds.half; }
        return ds;
      };
      DeckSeg ds = pairing(4.5f, 2.2f);
      dsegs.push_back(ds);
      deckIdx.add({a + nr * ds.off, b + nr * ds.off, ds.half, int(dsegs.size() - 1)});
      if (calib.count(way.id)) {  // each edge carries half the walk; the two halves meet in the middle
        DeckSeg dw = pairing(16.f, 8.f);
        int ds2 = dw.extSide[0] < 0 ? 0 : dw.extSide[1] < 0 ? 1 : -1;
        if (ds2 >= 0) {  // a trapezoid to the midline at each end, so diverging edges leave no wedge between the halves
          float sg = ds2 ? 1.f : -1.f, inset = std::min(0.5f, l * 0.25f);
          float gm = dw.half * 4, ga = probe(a + d * inset, sg, 16.f), gb = probe(b - d * inset, sg, 16.f);
          dw.wa = std::clamp((ga < 1e8f ? ga : gm) * 0.5f + 0.15f, 0.5f, 8.15f);
          dw.wb = std::clamp((gb < 1e8f ? gb : gm) * 0.5f + 0.15f, 0.5f, 8.15f);
          float wmax = std::max(dw.wa, dw.wb);
          dw.off = sg * wmax * 0.5f; dw.half = wmax * 0.5f;
        }
        wideOf.push_back(int(wide.size())); wide.push_back(dw);
        if (ringDeck) wideIdx.add({a, b, 0.f, int(dsegs.size() - 1)});   // the ring face itself; inside is tested apart
        else if (dw.wa > 0) {  // the trapezoid in short pieces of local width
          float sg = dw.off >= 0 ? 1.f : -1.f;
          int pieces = std::max(1, int(std::ceil(l / 3.f)));
          for (int k = 0; k < pieces; k++) {
            float t0 = float(k) / pieces, t1 = float(k + 1) / pieces, wdt = dw.wa + (dw.wb - dw.wa) * (t0 + t1) * 0.5f;
            wideIdx.add({a + (b - a) * t0 + nr * (sg * wdt * 0.5f), a + (b - a) * t1 + nr * (sg * wdt * 0.5f), wdt * 0.5f, int(dsegs.size() - 1)});
          }
        } else wideIdx.add({a + nr * dw.off, b + nr * dw.off, dw.half, int(dsegs.size() - 1)});
      } else { wideOf.push_back(-1); wideIdx.add({a + nr * ds.off, b + nr * ds.off, ds.half, int(dsegs.size() - 1)}); }
      st.pontoonM += l;
    }
  }
  if (ringDeck) {
    std::vector<Vec3> ring = abRing;
    const float y = kSea + 0.42f;
    for (auto& q : ring) q.y = y;
    Geo& g = decks.at(ring[0]);
    g.polygon(ring, Color{0.56f, 0.5f, 0.43f}, Wood);
    const Vec3 rb{0, 0.14f, 0}, dn{0, 0.5f, 0};
    for (size_t i = 0; i < ring.size(); i++) {
      Vec3 a = ring[i], b = ring[(i + 1) % ring.size()];
      Geo& ge = decks.at(a);
      ge.quad(b, a, a - rb, b - rb, {0.12f, 0.12f, 0.13f}, Tyre);
      ge.quad(b - rb, a - rb, a - dn, b - dn, {0.6f, 0.61f, 0.6f}, Concrete);
      float L = std::hypot(b.x - a.x, b.z - a.z);
      if (L <= 8) continue;
      Vec3 d = (b - a) / L, nr{-d.z, 0, d.x}, m = (a + b) * 0.5f;
      float in = streetlifeInside(ring, m.x + nr.x * 0.5f, m.z + nr.z * 0.5f) ? 1.f : -1.f;
      for (float s = 6.f; s < L - 2; s += 12.f) {  // marina service pedestals just inside the edge
        Vec3 q = a + d * s + nr * (in * 0.35f);
        ge.box({q.x, y + 0.4f, q.z}, {0.28f, 0.8f, 0.28f}, {0.92f, 0.92f, 0.9f}, Paint);
      }
    }
  }
  for (size_t di0 = 0; di0 < dsegs.size(); di0++) {
    if (ringDeck && wideOf[di0] >= 0) continue;
    const DeckSeg& ds = wideOf[di0] >= 0 ? wide[size_t(wideOf[di0])] : dsegs[di0];
    Vec3 d = unit(ds.b - ds.a), nr = ds.n;
    float ext = std::min(0.45f, ds.half);
    Vec3 a = ds.a - d * ext + nr * ds.off, b = ds.b + d * ext + nr * ds.off;
    Vec3 o = nr * ds.half;
    Vec3 A{a.x - o.x, ds.y, a.z - o.z}, B{b.x - o.x, ds.y, b.z - o.z}, Cc{b.x + o.x, ds.y, b.z + o.z}, D{a.x + o.x, ds.y, a.z + o.z};
    if (ds.wa > 0) {  // full-width half: from the outline to the midline, measured at each end
      float sg = ds.off >= 0 ? 1.f : -1.f;
      Vec3 a0 = ds.a - d * ext, b0 = ds.b + d * ext, a1 = a0 + nr * (sg * ds.wa), b1 = b0 + nr * (sg * ds.wb);
      a0.y = b0.y = a1.y = b1.y = ds.y;
      if (sg > 0) { A = a0; B = b0; Cc = b1; D = a1; } else { A = a1; B = b1; Cc = b0; D = a0; }
    }
    Geo& g = decks.at(a);
    g.polygon({A, B, Cc, D}, ds.floating ? Color{0.56f, 0.5f, 0.43f} : Color{0.74f, 0.72f, 0.68f}, ds.floating ? Wood : Concrete);
    float drop = ds.floating ? 0.5f : 0.35f;
    Color side = {0.8f, 0.8f, 0.78f};
    if (ds.floating) {  // dark rubber rubbing strip along the deck edge above the grey float
      const Vec3 rb{0, 0.14f, 0}, dn{0, drop, 0};
      Color rub = {0.12f, 0.12f, 0.13f}, flt = {0.6f, 0.61f, 0.6f};
      g.quad(A, D, D - rb, A - rb, rub, Tyre);
      g.quad(Cc, B, B - rb, Cc - rb, rub, Tyre);
      g.quad(A - rb, D - rb, D - dn, A - dn, flt, Concrete);
      g.quad(Cc - rb, B - rb, B - dn, Cc - dn, flt, Concrete);
    } else {
      g.quad(A, D, D - Vec3{0, drop, 0}, A - Vec3{0, drop, 0}, side, Concrete);
      g.quad(Cc, B, B - Vec3{0, drop, 0}, Cc - Vec3{0, drop, 0}, side, Concrete);
    }
    float L = length(b - a);
    if (!ds.floating) for (float s = 0.5f; s < L; s += 5.f) for (int k = -1; k <= 1; k += 2) { Vec3 q = a + d * s + nr * (k * (ds.half - 0.2f)); g.tube({q.x, kSea - 1.5f, q.z}, {q.x, ds.y - 0.3f, q.z}, 0.16f, side, Concrete, 6); }
    if (ds.floating && L > 8) for (float s = 6.f; s < L - 2; s += 12.f) {  // marina service pedestals
      Vec3 q = a + d * s + nr * (ds.extSide[1] >= 0 ? ds.half - 0.35f : -(ds.half - 0.35f));
      g.box({q.x, ds.y + 0.4f, q.z}, {0.28f, 0.8f, 0.28f}, {0.92f, 0.92f, 0.9f}, Paint);
    }
  }
  // ---------------- moored boats alongside the pontoons
  auto boatKey = [&](float x, float z) { return PolyIndex::key(int(std::floor(x / kBoatCell)), int(std::floor(z / kBoatCell))); };
  auto obbHit = [](const Boat& A, const Boat& B, float pad) {
    Vec3 ax[4] = {forward(A.yaw), right(A.yaw), forward(B.yaw), right(B.yaw)};
    Vec3 dlt = B.p - A.p; dlt.y = 0;
    for (auto& u : ax) {
      auto ext = [&](const Boat& q) { return std::fabs(dot(forward(q.yaw), u)) * (q.len * 0.5f + 0.6f) + std::fabs(dot(right(q.yaw), u)) * (q.beam * 0.5f); };
      if (std::fabs(dot(dlt, u)) > ext(A) + ext(B) + pad) return false;
    }
    return true;
  };
  const SegIndex* fitIdx = &deckIdx;  // the measured rows test against the full-width walk
  auto boatFits = [&](const Boat& b) {
    Vec3 f = forward(b.yaw), r = right(b.yaw);
    for (int i = 0; i <= 6; i++) for (int j = -1; j <= 1; j++) {
      float u = (i / 6.f - 0.5f) * (b.len + 0.8f), v = j * 0.5f * b.beam;
      Vec3 q = b.p + f * u + r * v;
      if (!water(q.x, q.z) || fitIdx->clearance(q.x, q.z) < 0.22f) return false;
      if (fitIdx == &wideIdx && ringDeck && streetlifeInside(abRing, q.x, q.z)) return false;
      Vec3 q2 = b.p + f * (u * 1.08f) + r * (v * 1.6f);   // a little sea room round the hull
      if (!water(q2.x, q2.z)) return false;
    }
    auto it = w.boatGrid.find(boatKey(b.p.x, b.p.z));
    for (int gx = -1; gx <= 1; gx++) for (int gz = -1; gz <= 1; gz++) {
      auto jt = w.boatGrid.find(PolyIndex::key(int(std::floor(b.p.x / kBoatCell)) + gx, int(std::floor(b.p.z / kBoatCell)) + gz));
      if (jt == w.boatGrid.end()) continue;
      for (int id : jt->second) if (obbHit(b, w.boats[id], 0.35f)) return false;
    }
    (void)it;
    return true;
  };
  // fairways kept clear ahead of stern-to rows: no later hull may intrude (bounded by the same boat grid)
  std::vector<Boat> keep;
  std::unordered_map<int64_t, std::vector<int>> keepGrid;
  auto keepClear = [&](const Boat& b) {
    for (int gx = -1; gx <= 1; gx++) for (int gz = -1; gz <= 1; gz++) {
      auto jt = keepGrid.find(PolyIndex::key(int(std::floor(b.p.x / kBoatCell)) + gx, int(std::floor(b.p.z / kBoatCell)) + gz));
      if (jt == keepGrid.end()) continue;
      for (int id : jt->second) if (obbHit(b, keep[id], 0.2f)) return false;
    }
    return true;
  };
  auto mooringLine = [&](Vec3 cl, Vec3 pe, float sag) {
    std::vector<Vec3> line;
    for (int k = 0; k <= 4; k++) { float t = k / 4.f; Vec3 q = cl + (pe - cl) * t; q.y -= sag * 4 * t * (1 - t); line.push_back(q); }
    Geo& g = lines.at(cl);
    g.pipe(line, 0.018f, {0.88f, 0.86f, 0.8f}, Cloth, 3);
  };
  auto deckCleat = [&](Vec3 p, Vec3 along) { lines.at(p).box({p.x, p.y + 0.06f, p.z}, {0.09f, 0.1f, 0.3f}, {0.8f, 0.81f, 0.83f}, Chrome, yawOf(along)); };
  const size_t kMaxBoats = 900;
  // On the calibrated outlines the generic rows still run, unseen ("dry"), so every other berth, its design and its
  // paint keep exactly the choices they had; the dry boats are removed again before the measured rows are placed.
  std::vector<uint8_t> dryBoat;
  std::vector<int> keepOwner;
  for (size_t si = 0; si < dsegs.size() && w.boats.size() < kMaxBoats; si++) {
    const DeckSeg& ds = dsegs[si];
    float L = length(ds.b - ds.a);
    if (L < 5.5f) continue;
    const bool dry = calib.count(ds.way) > 0;
    Vec3 d = unit(ds.b - ds.a);
    for (int s = 0; s < 2; s++) {
      if (ds.extSide[s] < 0) continue;
      float sg = s ? 1.f : -1.f;
      float edge = sg * ds.off < 0 ? ds.half - std::fabs(ds.off) : ds.half + std::fabs(ds.off);
      if (ds.extSide[s] == 0 && std::fabs(ds.off) > 0) edge = 0;  // outline edge: the deck lies on the other side
      uint64_t h = uint64_t(ds.way) * 1000003ULL + si * 17 + s;
      // long open-water pontoon edges carry Mediterranean stern-to rows of big yachts; fingers and short runs berth alongside
      const bool stern = ds.floating && L > 26 && hashf(h + 991) < 0.6f;
      float u = stern ? 0.8f : 1.0f;
      uint32_t recent[3]{};
      int slot = 0;
      while (u < L - 4.f) {
        uint64_t hs = h + slot * 11;
        float r0 = hashf(hs);
        int cls;
        if (stern) cls = r0 < 0.34f ? 0 : r0 < 0.78f ? 1 : 2;
        else if (L > 34 && r0 < 0.2f) cls = 0; else if (L > 18 && r0 < 0.5f) cls = 1; else if (r0 < 0.78f) cls = 2; else cls = 3;
        const float room = L - u - 0.6f;
        bool placed = false;
        float used = 0;
        for (int tries = 0; tries < 3 && !placed && cls < kBoatTypes; tries++, cls++) {
          // Break up adjacent copies before sizing the berth and checking the fairway.
          int di = fleet::pick(cls, hashf(hs + 1 + tries * 3), recent[0] | recent[1] | recent[2]);
          const fleet::Design& fd = fleet::design(di);
          float k = 0.9f + 0.18f * hashf(hs + 2 + tries * 3);
          float bl = fd.len * k, bb = fd.beam * k, along = stern ? bb : bl;
          if (along > room) { tries--; if (cls + 1 >= kBoatTypes) break; continue; }
          used = along;
          if (hashf(hs + 3) > (stern ? 0.9f : 0.82f)) break;  // an empty berth
          Boat b; b.type = cls; b.len = bl; b.beam = bb; b.pier = ds.way;
          b.phase = 6.283f * hashf(hs + 4);
          Vec3 c;
          if (stern) {
            c = ds.a + d * (u + bb * 0.5f) + ds.n * (sg * (edge + 1.5f + bl * 0.5f));
            b.yaw = yawOf(ds.n * sg);  // bow out, stern and passerelle to the pontoon
          } else {
            c = ds.a + d * (u + bl * 0.5f) + ds.n * (sg * (edge + 0.42f + bb * 0.5f));
            b.yaw = yawOf(d * (hashf(hs + 5) < 0.5f ? 1.f : -1.f));
          }
          b.p = {c.x, kSea, c.z};
          Vec3 f = forward(b.yaw), r = right(b.yaw);
          Boat lane = b;  // the fairway ahead of a stern-to bow
          if (stern) { lane.len = 11.f; lane.beam = bb + 0.6f; Vec3 q = b.p + f * (bl * 0.5f + 6.5f); lane.p = {q.x, kSea, q.z}; }
          if (!boatFits(b) || !keepClear(b) || (stern && (!boatFits(lane) || !keepClear(lane)))) continue;
          placed = true;
          w.boatGrid[boatKey(b.p.x, b.p.z)].push_back(int(w.boats.size()));
          w.boats.push_back(b);
          w.boatDesign.push_back(uint8_t(di));
          w.boatScale.push_back(k);
          w.tintId.push_back(uint32_t(w.boats.size() - 1));
          dryBoat.push_back(dry);
          if (stern) {
            recent[2] = recent[1];
            recent[1] = recent[0];
            recent[0] = 1u << di;
            keepGrid[boatKey(lane.p.x, lane.p.z)].push_back(int(keep.size()));
            keep.push_back(lane);
            keepOwner.push_back(int(w.boats.size() - 1));
            if (dry) continue;
            // Crossed stern lines to pontoon cleats, lazy lines from the bow down to the moorings.
            for (int e = -1; e <= 1; e += 2) {
              Vec3 cl = boatPoint(b, fleet::tiePoint(di, false, e), k);
              Vec3 pe = ds.a + d * (u + bb * 0.5f - e * dot(d,r) * (bb * 0.5f + 0.3f)) + ds.n * (sg * (edge - 0.25f)); pe.y = ds.y + 0.05f;
              mooringLine(cl, pe, 0.3f);
              deckCleat(pe, d);
              Vec3 bw = boatPoint(b, fleet::tiePoint(di, true, e), k);
              Vec3 wt = b.p + f * (bl * 0.5f + 3.5f) + r * (e * bb * 0.45f); wt.y = kSea - 0.05f;
              mooringLine(bw, wt, 0.15f);
            }
          } else if (!dry) {  // bow and stern lines to the pontoon edge
            int side = dot(r, ds.n) * sg > 0 ? -1 : 1;
            for (int e = -1; e <= 1; e += 2) {
              Vec3 cl = boatPoint(b, fleet::tiePoint(di, e * dot(f,d) > 0, side), k);
              Vec3 pe = ds.a + d * (u + bl * 0.5f + e * (bl * 0.5f + 0.8f)) + ds.n * (sg * edge); pe.y = ds.y + 0.05f;
              if (ds.floating) pe = pe - ds.n * (sg * 0.25f);
              mooringLine(cl, pe, 0.25f);
              deckCleat(pe, d);
            }
          }
        }
        if (used <= 0) break;
        u += used + (stern ? 1.0f + 0.6f * hashf(hs + 6) : 1.1f + 0.7f * hashf(hs + 6));
        slot++;
      }
    }
  }
  // ---------------- measured berths on Piers A and B (src/WestBerths.hpp, docs/PierAB.md)
  auto placeWestBerths = [&]() {
    namespace wb = westberths;
    const uint32_t tintBase = uint32_t(w.boats.size());
    {  // drop the dry generic boats and their fairway boxes; survivors keep their paint
      std::vector<Boat> nb; std::vector<uint8_t> nd; std::vector<float> ns; std::vector<uint32_t> nt;
      std::vector<int> remap(w.boats.size(), -1);
      for (size_t i = 0; i < w.boats.size(); i++) if (!dryBoat[i]) {
        remap[i] = int(nb.size()); nb.push_back(w.boats[i]); nd.push_back(w.boatDesign[i]); ns.push_back(w.boatScale[i]); nt.push_back(w.tintId[i]);
      }
      w.boats.swap(nb); w.boatDesign.swap(nd); w.boatScale.swap(ns); w.tintId.swap(nt);
      w.boatGrid.clear();
      for (size_t i = 0; i < w.boats.size(); i++) w.boatGrid[boatKey(w.boats[i].p.x, w.boats[i].p.z)].push_back(int(i));
      std::vector<Boat> nk; keepGrid.clear();
      for (size_t i = 0; i < keep.size(); i++) if (remap[size_t(keepOwner[i])] >= 0) {
        keepGrid[boatKey(keep[i].p.x, keep[i].p.z)].push_back(int(nk.size())); nk.push_back(keep[i]);
      }
      keep.swap(nk);
    }
    fitIdx = &wideIdx;
    std::unordered_map<int64_t, wb::Edge> edges;
    for (auto& [id, way] : calib) edges.emplace(id, wb::Edge(way->pts));
    const float deckY = kSea + 0.42f;
    auto wayOf = [](int row) { return row == wb::A ? wb::kPierA : wb::kPierB; };
    std::vector<int> order;
    for (int i = 0; i < wb::kBerthCount; i++) if (edges.count(wayOf(wb::kBerths[i].row))) order.push_back(i);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {  // each row from one end, so neighbours meet in turn
      const wb::Berth &A = wb::kBerths[a], &B = wb::kBerths[b];
      if (A.row != B.row) return A.row < B.row;
      const wb::Edge& E = edges.at(wayOf(A.row));
      return E.s(A.seg, A.along) < E.s(B.seg, B.along);
    });
    auto waterSide = [&](const wb::Edge& E, float s, Vec3 n) {  // +1 when open water lies along +n
      Vec3 e = E.at(s);
      if (ringDeck) return streetlifeInside(abRing, e.x + n.x, e.z + n.z) ? -1.f : 1.f;
      return wideIdx.clearance(e.x + n.x * 3, e.z + n.z * 3) >= wideIdx.clearance(e.x - n.x * 3, e.z - n.z * 3) ? 1.f : -1.f;
    };
    auto chooseDesign = [&](bool big, float L, uint32_t avoid, uint64_t h, float& kOut) {
      int best = -1; float bestE = 1e9f;
      for (int di = 0; di < fleet::kDesigns; di++) {
        const fleet::Design& fd = fleet::design(di);
        if (big ? (fd.cls > 1 || std::string(fd.name).find("dhow") != std::string::npos) : fd.cls < 2) continue;
        float k = std::clamp(L / fd.len, 0.88f, 1.08f);
        float e = std::fabs(fd.len * k - L) + (((avoid >> di) & 1u) ? 3.f : 0.f) + 0.6f * hashf(h + uint64_t(di));
        if (e < bestE) { bestE = e; best = di; kOut = k; }
      }
      return best;
    };
    int want[wb::RowCount]{}, got[wb::RowCount]{}, last[wb::RowCount][2];
    for (auto& l : last) l[0] = l[1] = -1;
    const float shifts[] = {0, .5f, -.5f, 1, -1, 1.5f, -1.5f, 2.2f, -2.2f, 3, -3};
    const float adj[] = {0, 0.035f, 0.07f, -0.035f, 0.11f};  // toward the local perpendicular first
    for (int bi : order) {
      const wb::Berth& m = wb::kBerths[bi];
      const int64_t wid = wayOf(m.row);
      const wb::Edge& E = edges.at(wid);
      const bool stern = wb::sternTo(m.row);
      want[m.row]++;
      const uint64_t h = uint64_t(bi) * 7919ULL + 77;
      const float s0 = E.s(m.seg, m.along);
      uint32_t avoid = 0;
      for (int q : last[m.row]) if (q >= 0) avoid |= 1u << q;
      bool placed = false;
      for (int sz = 0; sz < 3 && !placed; sz++) {
        float k = 1;
        const int di = chooseDesign(stern, m.len * (sz == 0 ? 1.f : sz == 1 ? 0.93f : 0.86f), avoid, h + uint64_t(sz) * 31, k);
        if (di < 0) break;
        const fleet::Design& fd = fleet::design(di);
        const float bl = fd.len * k, bb = fd.beam * k;
        for (int ya = 0; ya < (stern ? 5 : 1) && !placed; ya++) for (float sh : shifts) {
          Boat b; b.type = fd.cls; b.len = bl; b.beam = bb; b.pier = wid; b.phase = 6.283f * hashf(h + 4);
          const float sAt = s0 + sh;
          Vec3 d, wn, c;
          if (stern) {  // transom on the measured spot, a working gap off the pontoon face, bow out
            d = E.dir(sAt, std::max(3.f, bb * 0.5f));
            Vec3 n{-d.z, 0, d.x};
            wn = n * waterSide(E, sAt, n);
            float perp = yawOf(wn), diff = wb::wrapPi(m.heading * kit::PI / 180.f - perp);
            float base = std::fabs(diff) <= 0.07f ? perp : perp + std::clamp(diff, -0.45f, 0.45f);
            b.yaw = base + (wb::wrapPi(base - perp) > 0 ? -1.f : 1.f) * adj[ya];
            Vec3 f = forward(b.yaw), r = right(b.yaw);
            c = E.at(sAt) + wn * (1.15f + std::fabs(dot(r, wn)) * bb * 0.5f) + f * (bl * 0.5f);
          } else {  // alongside: the chord of the real edge under the whole hull, clear of any bulge
            Vec3 a = E.at(sAt), z = E.at(sAt + bl);
            const Vec3 ta = E.dir(sAt + 0.3f, 0.3f);
            const bool corner = dot(ta, E.dir(sAt + bl - 0.3f, 0.3f)) < 0.82f;  // past the end of the pontoon: overhang
            if (corner) z = a + ta * bl;
            d = unit(z - a);
            Vec3 n{-d.z, 0, d.x};
            wn = n * waterSide(E, sAt + 0.3f, n);
            Vec3 cm = (a + z) * 0.5f;
            float bulge = 0;
            for (int q = 0; q <= 6; q++) {
              float sq = sAt + bl * float(q) / 6.f;
              if (corner && dot(E.dir(sq, 0.3f), ta) < 0.82f) continue;
              bulge = std::max(bulge, dot(E.at(sq) - cm, wn));
            }
            c = cm + wn * (bulge + 0.42f + bb * 0.5f);
            b.yaw = yawOf(d * (hashf(h + 5) < 0.5f ? 1.f : -1.f));
          }
          b.p = {c.x, kSea, c.z};
          const Vec3 f = forward(b.yaw), r = right(b.yaw);
          Boat lane = b;  // the fairway ahead of a stern-to bow
          if (stern) { lane.len = 11.f; lane.beam = bb + 0.6f; Vec3 q = b.p + f * (bl * 0.5f + 6.5f); lane.p = {q.x, kSea, q.z}; }
          if (!boatFits(b) || !keepClear(b) || (stern && (!boatFits(lane) || !keepClear(lane)))) continue;
          placed = true;
          w.boatGrid[boatKey(b.p.x, b.p.z)].push_back(int(w.boats.size()));
          w.boats.push_back(b);
          w.boatDesign.push_back(uint8_t(di));
          w.boatScale.push_back(k);
          w.tintId.push_back(tintBase + uint32_t(bi));
          last[m.row][1] = last[m.row][0]; last[m.row][0] = di;
          got[m.row]++;
          if (stern) {
            keepGrid[boatKey(lane.p.x, lane.p.z)].push_back(int(keep.size()));
            keep.push_back(lane);
            for (int e = -1; e <= 1; e += 2) {  // crossed stern lines to deck cleats, lazy lines from the bow
              Vec3 cl = boatPoint(b, fleet::tiePoint(di, false, e), k);
              Vec3 pe = E.at(sAt - float(e) * dot(d, r) * (bb * 0.5f + 0.3f)) - wn * 0.25f; pe.y = deckY + 0.05f;
              mooringLine(cl, pe, 0.3f);
              deckCleat(pe, d);
              Vec3 bw = boatPoint(b, fleet::tiePoint(di, true, e), k);
              Vec3 wt = b.p + f * (bl * 0.5f + 3.5f) + r * (float(e) * bb * 0.45f); wt.y = kSea - 0.05f;
              mooringLine(bw, wt, 0.15f);
            }
          } else {
            int side = dot(r, wn) > 0 ? -1 : 1;
            for (int e = -1; e <= 1; e += 2) {  // bow and stern lines to the pontoon edge
              Vec3 cl = boatPoint(b, fleet::tiePoint(di, float(e) * dot(f, d) > 0, side), k);
              Vec3 pe = E.at(sAt + bl * 0.5f + float(e) * (bl * 0.5f + 0.8f)) - wn * 0.25f; pe.y = deckY + 0.05f;
              mooringLine(cl, pe, 0.25f);
              deckCleat(pe, d);
            }
          }
          break;
        }
      }
    }
    const char* rowName[] = {"Pier A", "Pier B west", "Pier B east", "Pier B outer launches", "Pier B top"};
    for (int r = 0; r < wb::RowCount; r++)
      if (got[r] < want[r]) st.notes.push_back(std::string("measured berths: ") + rowName[r] + " " + std::to_string(got[r]) + " of " + std::to_string(want[r]));
    fitIdx = &deckIdx;
  };
  if (!calib.empty()) placeWestBerths();
  for (size_t i = 0; i < w.boats.size(); i++) {
    const Boat& b = w.boats[i];
    int di = w.boatDesign[i]; float k = w.boatScale[i];
    Color tint = boatTint(w.tintId[i]);
    const float cut[] = {fleet::kAnimated, fleet::kMidEnd[b.type] * k, fleet::kFarEnd[b.type] * k, fleet::design(di).farD};
    for (int lod = fleet::Mid; lod <= fleet::Distant; ++lod)
      sc.objects.push_back(Instance{w.boatMesh[di][lod], b.p, b.yaw, {k, k, k}, tint, cut[lod - 1], cut[lod]});
  }
  st.boats = w.boats.size();
  // ---------------- light marina life: slow launches on clear water lanes beside long pontoons
  for (size_t si = 0; si < dsegs.size() && w.boatLanes.size() < 3; si++) {
    const DeckSeg& ds = dsegs[si];
    float L = length(ds.b - ds.a);
    if (L < 70 || !ds.floating) continue;
    bool far = true;
    for (auto& r : w.boatLanes) if (std::hypot(r.p[0].x - ds.a.x, r.p[0].z - ds.a.z) < 250) far = false;
    if (!far) continue;
    Vec3 d = unit(ds.b - ds.a);
    // Piers A and B keep their launches on the 56 m lanes: the 18 m lanes there run among the measured berths, the
    // top craft and the footbridge (docs/PierAB.md).
    for (int s = calib.count(ds.way) ? 2 : 0; s < 4; s++) {  // beside the pontoon, or outside its stern-to row
      float sg = s & 1 ? 1.f : -1.f, off = s < 2 ? 18.f : 56.f;
      std::vector<Vec3> pts;
      for (float u = 0; u <= L; u += 3.f) pts.push_back(ds.a + d * u + ds.n * (sg * off));
      std::vector<Route> runs;
      addRuns(runs, pts, [&](Vec3 q) {
        for (float lat = -4.f; lat <= 4.f; lat += 2.f) {
          Vec3 qq = q + ds.n * lat;
          if (!water(qq.x, qq.z) || deckIdx.clearance(qq.x, qq.z) < 4.f) return false;
          for (int gx = -1; gx <= 1; gx++) for (int gz = -1; gz <= 1; gz++) {
            auto jt = w.boatGrid.find(PolyIndex::key(int(std::floor(qq.x / kBoatCell)) + gx, int(std::floor(qq.z / kBoatCell)) + gz));
            if (jt != w.boatGrid.end()) for (int id : jt->second) if (std::hypot(w.boats[id].p.x - qq.x, w.boats[id].p.z - qq.z) < w.boats[id].len * 0.5f + 4.f) return false;
          }
        }
        return true;
      }, 60.f, ds.way);
      if (!runs.empty()) { w.boatLanes.push_back(runs[0]); break; }
    }
  }
  st.movingBoats = w.boatLanes.size();

  furniture.finish(sc, 300, st.instances);
  decks.finish(sc, 2600, st.instances);
  lines.finish(sc, 260, st.instances);
  w.staff.build(sc, map);
  w.crew.build(sc, map);
  w.attendant.build(sc, map);
  w.keeper.build(sc, map);
  w.built = true;
  for (size_t i = m0; i < sc.meshes.size(); i++) {
    st.vertices += sc.meshes[i].v.size(); st.triangles += sc.meshes[i].i.size() / 3;
    st.bytes += sc.meshes[i].v.size() * sizeof(Vertex) + sc.meshes[i].i.size() * 4;
  }
  st.meshes = sc.meshes.size() - m0;
  st.instances = sc.objects.size() - o0;
  return st;
}
Stats buildStats(Scene& sc, const MapData& map) {
  Stats st = buildLayer(sc, map, RoadFootprint(map));
  buildSigns(sc, map);
  return st;
}
}  // namespace streetlife

void buildStreetLife(Scene& sc, const MapData& map) { streetlife::buildStats(sc, map); }

void animateStreetLife(Frame& f, const Camera& cam, float time) {
  using namespace streetlife;
  const World& w = W();
  if (!w.built) return;
  Vec3 c = cam.p;
  // people: articulated near, single far figure to kPersonMax
  uint32_t seed = 0;
  for (const Person& p : w.people) {
    uint32_t sd = seed++;
    Vec3 hint = p.route >= 0 ? w.routes[p.route].p[w.routes[p.route].p.size() / 2] : p.sp;
    float reach = p.route >= 0 ? w.routes[p.route].L * 0.5f + 2 : 0.f;
    if (std::hypot(hint.x - c.x, hint.z - c.z) - reach > kPersonMax) continue;
    PoseOut po = schedule(w, p, time);
    float dist = std::hypot(po.pos.x - c.x, po.pos.z - c.z);
    if (dist > kPersonMax) continue;
    if (dist < kPersonFar) {
      Limbs L = limbs(po, time, p.scale, p.talk, sd, po.pos.y, robed(p.outfit) ? 0.76f : 1.f);
      emitBody(&f.dynamic, w, p, po, L);
    } else {
      f.dynamic.push_back(Instance{w.part[p.outfit][Far], po.pos, po.yaw, {p.scale, p.scale, p.scale}, {1, 1, 1}, 0, 6000});
    }
  }
  quays::guests::animate(f, cam, time);   // seated guests at the Qanat terraces: near upper bodies (src/QuayGuests.hpp)
  w.staff.animate(f, c, time);
  w.crew.animate(f, c, time);
  w.attendant.animate(f, c, time);
  w.keeper.animate(f, c, time);
  // Moored boats settle onto their static pose over the last ten metres.
  int cx = int(std::floor(c.x / kBoatCell)), cz = int(std::floor(c.z / kBoatCell));
  int R = int(std::ceil(fleet::kAnimated / kBoatCell));
  for (int gx = -R; gx <= R; gx++) for (int gz = -R; gz <= R; gz++) {
    auto it = w.boatGrid.find(PolyIndex::key(cx + gx, cz + gz));
    if (it == w.boatGrid.end()) continue;
    for (int id : it->second) {
      const Boat& b = w.boats[id];
      int di = w.boatDesign[id];
      float scale = w.boatScale[id];
      Vec3 delta = boatPoint(b, w.boatCentre[di], scale) - c;
      if (dot(delta, delta) >= fleet::kAnimated * fleet::kAnimated) continue;
      float ride = sstep((fleet::kAnimated - length(delta)) * .1f);
      float k = std::clamp(8.f / b.len, 0.3f, 1.f), ph = b.phase;
      Vec3 p = b.p; p.y += ride * (0.035f * k * std::sin(time * 0.9f + ph) + 0.012f * std::sin(time * 1.7f + 2 * ph));
      float pitch = 0.006f * k * std::sin(time * 0.75f + ph * 1.3f), roll = 0.014f * k * std::sin(time * 0.62f + ph * 0.7f);
      f.dynamic.push_back(Instance{w.boatMesh[di][fleet::Near], p, b.yaw, {scale,scale,scale}, boatTint(w.tintId[id]),
                                   0, fleet::kAnimated + 20, pitch * ride, roll * ride});
    }
  }
  for (const Boat& b : movingBoats(time)) {
    float d = length(boatPoint(b, w.boatCentre[kMoverDesign], 1) - c);
    if (d >= fleet::design(kMoverDesign).farD) continue;
    int lod = d < fleet::kAnimated ? fleet::Near : d < fleet::kMidEnd[b.type] ? fleet::Mid :
              d < fleet::kFarEnd[b.type] ? fleet::Far : fleet::Distant;
    Vec3 p = b.p; p.y += 0.02f * std::sin(time * 1.3f + b.phase);
    f.dynamic.push_back(Instance{w.boatMesh[kMoverDesign][lod], p, b.yaw, {1, 1, 1}, {1, 1, 1}, 0, 6000, -0.025f, 0.004f * std::sin(time)});
  }
}
}  // namespace pearl
