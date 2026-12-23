// Sign placement plan and scene builder (Signs worker). See Signs.hpp and docs/Signs.md.
#include "Signs.hpp"
#include "BoulevardSigns.hpp"
#include "EastSpeed.hpp"
#include "AbrajApron.hpp"
#include "FashtPanel.hpp"
#include "Geo.hpp"
#include "GewanSplitter.hpp"
#include "MarinaGate.hpp"
#include "MedinaHeads.hpp"
#include "MotionRoad.hpp"
#include "ParkMarker.hpp"
#include "ParkTow.hpp"
#include "Roads.hpp"
#include "SafliyaArch.hpp"
#define PEARL_ENTRYPOSTS_PLACE
#include "EntryPosts.hpp"
#include "TeatroPosts.hpp"
#include "VivaPointers.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
namespace pearl::signs {
const SpawnPose kSpawns[10] = {{-386.56f, -753.32f, 13.31f}, {-2316.39f, -381.94f, 94.57f}, {-1010.15f, -323.66f, 229.10f}, {108.12f, 130.61f, 207.00f},
  {755.87f, -103.55f, 76.89f}, {-658.12f, -804.43f, 334.21f}, {-284.11f, -631.53f, 77.48f}, {1645.92f, 1004.67f, 137.87f}, {-545.84f, -516.93f, 94.89f},
  {-2110.00f, -310.00f, 106.00f}};
namespace {
struct RoadRef { const Way* w = nullptr; float L = 0, hw = 0; std::vector<float> cum; int rank = 7; bool oneway = false, service = false, round = false; };
struct Hit { int road = -1; float s = 0, dist = 1e30f; Vec3 p{}, t{}; float side = 0; };   // side > 0: query point is right of t
struct Net {
  std::vector<RoadRef> roads;
  std::unordered_map<int64_t, std::vector<std::pair<int, int>>> nodes;   // exact shared vertex -> (road, vertex index)
  std::unordered_map<int64_t, int> byId;
};
int64_t qkey(Vec3 p) { return (int64_t(std::llround(double(p.x) * 100)) << 32) ^ (int64_t(std::llround(double(p.z) * 100)) & 0xffffffffLL); }
uint32_t hash32(uint64_t v) { v ^= v >> 33; v *= 0xff51afd7ed558ccdULL; v ^= v >> 33; v *= 0xc4ceb9fe1a85ec53ULL; v ^= v >> 33; return uint32_t(v); }
float yawOf(Vec3 d) { return std::atan2(d.x, -d.z); }              // heading of a travel direction (sign faces the traffic that moves along d)
float yawFacing(Vec3 f) { return std::atan2(-f.x, f.z); }           // yaw that points the template +z along f
Vec3 rightOf(Vec3 d) { return {-d.z, 0, d.x}; }
Vec3 flat(Vec3 v) { v.y = 0; float l = length(v); return l > 1e-9f ? v / l : Vec3{0, 0, -1}; }

Net buildNet(const MapData& m) {
  Net n;
  for (const Way& w : m.ways) {
    if (w.get("pearl") != "road" || !isDrivable(w)) continue;
    RoadRef r; r.w = &w; r.cum.push_back(0);
    for (size_t i = 1; i < w.pts.size(); i++) r.cum.push_back(r.cum.back() + std::hypot(w.pts[i].x - w.pts[i - 1].x, w.pts[i].z - w.pts[i - 1].z));
    r.L = r.cum.back(); r.hw = roadHalfWidth(w); r.rank = roadRank(w); r.oneway = isOneway(w);
    std::string h = w.get("highway"); r.service = h == "service" || h == "living_street"; r.round = isRoundabout(w);
    int idx = int(n.roads.size()); n.byId[w.id] = idx;
    for (size_t i = 0; i < w.pts.size(); i++) n.nodes[qkey(w.pts[i])].push_back({idx, int(i)});
    n.roads.push_back(std::move(r));
  }
  return n;
}
void pointAt(const RoadRef& r, float s, Vec3& p, Vec3& t) {
  const auto& P = r.w->pts; s = std::clamp(s, 0.f, r.L);
  size_t i = 1; while (i + 1 < P.size() && r.cum[i] < s) i++;
  float l = std::max(1e-6f, r.cum[i] - r.cum[i - 1]), f = std::clamp((s - r.cum[i - 1]) / l, 0.f, 1.f);
  p = P[i - 1] + (P[i] - P[i - 1]) * f; t = flat(P[i] - P[i - 1]);
}
float deckY(const RoadRef& r, float s) { return wayHeight(*r.w, std::clamp(s, 0.f, r.L), r.L); }
template <class F> Hit nearest(const Net& n, Vec3 q, F ok, float maxD = 60.f) {
  Hit best;
  for (size_t ri = 0; ri < n.roads.size(); ri++) {
    const RoadRef& r = n.roads[ri]; if (!ok(r)) continue;
    const auto& P = r.w->pts;
    for (size_t i = 1; i < P.size(); i++) {
      Vec3 a = P[i - 1], b = P[i]; float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz; if (l2 < 1e-9f) continue;
      float f = std::clamp(((q.x - a.x) * dx + (q.z - a.z) * dz) / l2, 0.f, 1.f);
      Vec3 p{a.x + dx * f, 0, a.z + dz * f}; float d = std::hypot(q.x - p.x, q.z - p.z);
      if (d < best.dist && d < maxD) {
        best.dist = d; best.road = int(ri); best.p = p; best.t = flat({dx, 0, dz}); best.s = r.cum[i - 1] + f * std::sqrt(l2);
        best.side = (q.x - p.x) * -best.t.z + (q.z - p.z) * best.t.x;
      }
    }
  }
  return best;
}
// Walk from vertex vi away from the node along index direction dir by dist metres. false if the way is too short.
bool walkAway(const RoadRef& r, int vi, int dir, float dist, Vec3& p, Vec3& tAway, float& s) {
  float s0 = r.cum[vi], s1 = s0 + float(dir) * dist;
  if (s1 < 0 || s1 > r.L) return false;
  Vec3 t; pointAt(r, s1, p, t); tAway = t * float(dir); s = s1; return true;
}

struct Planner {
  const MapData& map; Net net; RoadFootprint fp; std::vector<Placement> out; std::unordered_map<int64_t, Vec3> nodePos;
  std::vector<Vec3> bladeAt, roundAt;
  Planner(const MapData& m, const RoadFootprint* roads) : map(m), net(buildNet(m)), fp(roads ? *roads : RoadFootprint(m)) {
    for (const Way& w : m.ways) if (w.pts.size() == 1) nodePos[w.id] = w.pts[0];
  }
  bool clear(Vec3 p, float margin = 0.5f) const {   // off every carriageway and open trench
    for (float dx : {0.f, margin, -margin}) for (float dz : {0.f, margin, -margin})
      if (fp.onCarriageway(p.x + dx, p.z + dz, p.y) || fp.inTrench(p.x + dx, p.z + dz)) return false;
    return true;
  }
  bool add(const std::string& key, Vec3 p, float yaw, int64_t way, int64_t node, const std::string& why, bool force = false, float margin = 0.5f) {
    if (!force && !clear(p, margin)) return false;
    for (const Placement& q : out) if (q.key == key && std::fabs(q.p.x - p.x) < 0.4f && std::fabs(q.p.z - p.z) < 0.4f) return false;
    out.push_back({key, p, yaw, way, node, why}); return true;
  }
  static bool near(const std::vector<Vec3>& v, Vec3 p, float r) { for (const Vec3& q : v) if (std::hypot(q.x - p.x, q.z - p.z) < r) return true; return false; }
  float verge(const RoadRef& r, float extra) const { return r.hw + 0.24f + extra; }
  void groundAt(Vec3& p, const RoadRef& r, float s) const { p.y = deckY(r, s) + 0.11f; }

  // ---- Street 201: paired pedestrian warning posts with amber lamps at the two surveyed crossings (q294, q310) ----
  void qanatCrossings() {
    for (int64_t id : {int64_t(2621574361), int64_t(7213686202)}) {
      auto it = nodePos.find(id); if (it == nodePos.end()) continue;
      Hit h = nearest(net, it->second, [](const RoadRef&) { return true; }, 8.f); if (h.road < 0) continue;
      const RoadRef& r = net.roads[h.road];
      const float north = h.t.z < 0 ? 1.f : -1.f;
      const float yaw = yawOf(h.t * north);
      for (float side : {1.f, -1.f}) {
        // Right before the zebra, left beyond it. Follow the bend at each base but share the facing.
        float sAlong = h.s - side * north * 2.8f;
        Vec3 c, t; pointAt(r, sAlong, c, t);
        Vec3 p = c + rightOf(t * north) * (side * verge(r, 0.72f));
        groundAt(p, r, sAlong);
        add("ped_post", p, yaw, r.w->id, id, side > 0 ? "survey q294 right verge" : "survey q294 left verge");
      }
    }
  }
  // Q_4136..48. The blue countdown stands just beyond the second zebra.
  // The narrow strip supporting the screen ends at the first garden drive.
  void parkMarker() {
    using namespace parkmarker;
    auto road = net.byId.find(street), entry = net.byId.find(drive);
    if (road == net.byId.end() || entry == net.byId.end()) return;
    const auto& r = net.roads[road->second];
    const auto& d = net.roads[entry->second];
    const auto& p = r.w->pts;
    auto close = [](Vec3 a, Vec3 b) { return length(a-b) < .01f; };
    if (p.size()!=7 || !close(p[4],crossing) || !close(p[3],{-306.07f,0,-934.95f}) ||
        !close(p[5],{-327.21f,0,-901.63f}) || !close(p[2],{-303.33f,0,-938.84f}) ||
        r.oneway || isBridge(*r.w) || isTunnel(*r.w) || std::abs(r.hw-3.1f)>.001f ||
        d.w->pts.size()!=3 || d.w->get("service")!="driveway" || std::abs(d.hw-2.9f)>.001f ||
        !close(d.w->pts[0],p[2]) || !close(d.w->pts[1],{-294.77f,0,-933.54f})) return;

    bool marked=false, garden=false, path=false, crossingWalk=false;
    for (const Way& w : map.ways) {
      if (w.id==zebra && w.pts.size()==1)
        marked=w.get("highway")=="crossing" && w.get("crossing")=="marked" && close(w.pts[0],p[4]);
      if (w.id==1035999942 && w.closed && w.pts.size()>13)
        garden=w.get("leisure")=="garden" && close(w.pts[12],{-282.25f,0,-956.05f}) &&
               close(w.pts[13],{-318.29f,0,-909.2f});
      if (w.id!=772666895 && w.id!=772666890) continue;
      if (w.get("pearl")!="path" || w.get("highway")!="footway" ||
          std::abs(motionTagNum(w,"pearl:width",0)-2.f)>.001f) return;
      constexpr Vec3 turn{-308.57f,0,-915.82f};
      if (w.id==772666895 && w.pts.size()>9)
        path=close(w.pts[7],turn) && close(w.pts[8],{-299,0,-928.30f}) && close(w.pts[9],d.w->pts[1]);
      if (w.id==772666890 && w.pts.size()==3)
        crossingWalk=w.get("crossing")=="marked" && close(w.pts[1],crossing) && close(w.pts[2],turn);
    }
    if (!marked || !garden || !path || !crossingWalk) return;
    Vec3 north=unit(p[3]-p[4]), east=rightOf(north);
    auto seat = [&](float s, float offset) { return p[4]+north*s+east*offset+Vec3{0,grass,0}; };
    Vec3 marker=seat(markerS,markerR);
    if (add("park_round_100",marker,yawOf(north),street,zebra,"Street 201 roundabout countdown"))
      roundAt.push_back(marker);
    if (!perimeter([&](Vec3 q) { return clear(seat(screenS-q.z,screenR+q.x),.25f); })) return;
    add("park_screen",seat(screenS,screenR),yawOf(north),street,zebra,"garden work screen",false,.25f);
  }
  // ---- generic marked crossings on through streets: plain warning, thinned, never at the surveyed pair ----
  void crossings() {
    for (const Way& w : map.ways) {
      if (w.pts.size() != 1 || w.get("highway") != "crossing" || w.get("crossing") != "marked") continue;
      if (w.id == 2621574361 || w.id == 7213686202) continue;
      Hit h = nearest(net, w.pts[0], [](const RoadRef& r) { return r.rank <= 5 && !r.service && r.hw >= 2.9f; }, 3.f); if (h.road < 0) continue;
      const RoadRef& r = net.roads[h.road]; if (isBridge(*r.w) || isTunnel(*r.w)) continue;
      bool ahead = false;   // every marked crossing within 260 m ahead of a reference start is signed
      for (const SpawnPose& sp : kSpawns) {
        Vec3 dv{w.pts[0].x - sp.x, 0, w.pts[0].z - sp.z}; float dl = length(dv);
        if (dl < 260.f && dl > 1.f && dot(dv / dl, forward(sp.yawDeg * 3.14159265f / 180.f)) > 0.3f) ahead = true;
      }
      if (!ahead && hash32(uint64_t(w.id)) % 100 >= 45) continue;
      bool tooNear = false;
      for (const Placement& q : out) if ((q.key == "ped_post" || q.key == "ped_plain") && std::hypot(q.p.x - w.pts[0].x, q.p.z - w.pts[0].z) < (ahead ? 14.f : 30.f)) tooNear = true;
      if (tooNear) continue;
      for (int dirSign : {1, -1}) {
        if (dirSign < 0 && r.oneway) continue;
        Vec3 d = h.t * float(dirSign); float sAlong = h.s - 2.8f * float(dirSign); Vec3 c, t; pointAt(r, sAlong, c, t);
        Vec3 p = c + rightOf(d) * verge(r, 0.7f); groundAt(p, r, sAlong);
        add("ped_plain", p, yawOf(d), r.w->id, w.id, "marked crossing");
      }
    }
  }
  // ---- speed limits: where OSM carries maxspeed, one per way end. For the same traffic no repeat of a value within 320 m
  // and no other value within 60 m; a board for the other direction leaves this one without its limit ----
  static constexpr int kBoards[] = {25, 30, 40, 50, 60, 80, 100};
  void speeds() {
    for (const RoadRef& r : net.roads) {
      float ms = motionTagNum(*r.w, "maxspeed", 0); if (ms < 20 || r.service || r.rank > 5 || r.L < 120 || r.round || isTunnel(*r.w)) continue;
      int v = 0; for (int c : kBoards) if (std::fabs(float(c) - ms) < 1.f) v = c;
      if (!v) continue;
      for (int end = 0; end < 2; end++) {
        if (end && r.oneway) continue;
        // The map records the limit. Q_0882 through Q_0900 show the
        // crossing posts and lanterns but no speed board by the crest.
        if (!end && r.w->id == 256499053) continue;
        float s = end ? r.L - std::min(24.f, r.L * 0.25f) : std::min(24.f, r.L * 0.25f); Vec3 c, t; pointAt(r, s, c, t);
        Vec3 d = end ? -t : t;
        Vec3 p = c + rightOf(d) * verge(r, 0.75f); groundAt(p, r, s);
        const std::string key = "speed_" + std::to_string(v);
        bool dup = false;
        for (const Placement& q : out) if (q.key.rfind("speed_", 0) == 0 && dot(forward(q.yaw), d) > 0.5f &&
            std::hypot(q.p.x - p.x, q.p.z - p.z) < (q.key == key ? 320.f : 60.f)) dup = true;
        if (!dup) add(key, p, yawOf(d), r.w->id, 0, "maxspeed " + std::to_string(v));
      }
    }
  }
  struct Arm { int road, vi, dir; };
  std::vector<Arm> armsAt(const std::vector<std::pair<int, int>>& ents) const {
    std::vector<Arm> a;
    for (auto [ri, vi] : ents) { const RoadRef& r = net.roads[ri]; if (vi > 0) a.push_back({ri, vi, -1}); if (vi + 1 < int(r.w->pts.size())) a.push_back({ri, vi, 1}); }
    return a;
  }
  // ---- junction furniture: give-way at roundabout entries, roundabout warning, street blades on named cross streets ----
  void junctions() {
    static const std::pair<const char*, const char*> blades[] = {{"Street 201", "blade_street_201"}, {"Corso Venezia", "blade_corso_venezia"},
      {"Al Safliya Street", "blade_al_safliya"}, {"Pearl Boulevard", "blade_pearl_boulevard"}, {"Street 100", "blade_street_100"},
      {"Street 202", "blade_street_202"}, {"Hayr Al Khirregana", "blade_khirregana"}};
    std::vector<int64_t> keys; for (auto& kv : net.nodes) keys.push_back(kv.first);
    std::sort(keys.begin(), keys.end());
    for (int64_t k : keys) {
      auto arms = armsAt(net.nodes[k]); if (arms.size() < 3) continue;
      bool anyRound = false; for (const Arm& a : arms) if (net.roads[a.road].round) anyRound = true;
      Vec3 J = net.roads[arms[0].road].w->pts[arms[0].vi];
      bool bladeDone = false;
      for (const Arm& a : arms) {
        const RoadRef& A = net.roads[a.road];
        if (A.round || A.rank > 5 || A.service || A.hw < 2.9f) continue;
        if (a.dir > 0 && A.oneway) continue;                       // travel towards the node would be against a one-way
        Vec3 p, tAway; float s;
        if (anyRound) {
          if (!walkAway(A, a.vi, a.dir, 9.f, p, tAway, s)) continue;
          Vec3 d = -tAway; Vec3 q = p + rightOf(d) * verge(A, 0.75f); groundAt(q, A, s);
          add("yield", q, yawOf(d), A.w->id, 0, "roundabout entry");
          if (A.rank <= 4 && walkAway(A, a.vi, a.dir, 62.f, p, tAway, s)) {
            Vec3 d2 = -tAway, q2 = p + rightOf(d2) * verge(A, 0.75f); groundAt(q2, A, s);
            if (!near(roundAt, q2, 60.f) && add("round_post", q2, yawOf(d2), A.w->id, 0, "roundabout ahead")) roundAt.push_back(q2);
          }
        } else if (!bladeDone) {
          // blade for the first named cross street that has artwork
          const char* key = nullptr;
          for (const Arm& c : arms) {
            if (c.road == a.road) continue;
            std::string n = net.roads[c.road].w->get("name:en"), an = A.w->get("name:en");
            if (n == an) continue;
            for (auto& b : blades) if (n == b.first) key = b.second;
            if (key) break;
          }
          if (!key || hash32(uint64_t(k)) % 100 >= 80) continue;
          if (!walkAway(A, a.vi, a.dir, 11.f, p, tAway, s)) continue;
          Vec3 d = -tAway, q = p + rightOf(d) * verge(A, 0.7f); groundAt(q, A, s);
          if (near(bladeAt, q, 35.f)) continue;
          if (add(key, q, yawOf(d), A.w->id, 0, "street blade")) { bladeAt.push_back(q); bladeDone = true; }
        }
      }
      (void)J;
    }
  }
  // ---- a speed limit 70 m ahead of each reference start, on the road the driver is on: the board nearest to the limit traffic drives by ----
  void spawnSpeed() {
    for (const SpawnPose& sp : kSpawns) {
      float yaw = sp.yawDeg * 3.14159265f / 180.f; Vec3 fwd = forward(yaw);
      Hit h = nearest(net, {sp.x, 0, sp.z}, [](const RoadRef& r) { return r.rank <= 6 && !r.round && !r.service; }, 12.f); if (h.road < 0) continue;
      const RoadRef& r = net.roads[h.road]; float sg = dot(h.t, fwd) >= 0 ? 1.f : -1.f;
      if (sg < 0 && r.oneway) continue;
      if (r.w->id == 256499053) continue; // surveyed Street 201 crossing
      const float kph = speedLimit(*r.w) * 3.6f;
      int v = kBoards[0]; for (int c : kBoards) if (std::fabs(float(c) - kph) < std::fabs(float(v) - kph)) v = c;
      for (float ahead : {70.f, 55.f, 90.f, 40.f}) {
        float s = h.s + sg * ahead; if (s < 4.f || s > r.L - 4.f) continue;
        Vec3 c, t; pointAt(r, s, c, t); Vec3 d = t * sg; Vec3 p = c + rightOf(d) * verge(r, 0.75f); groundAt(p, r, s);
        bool dup = false; for (const Placement& q : out) if (q.key.rfind("speed_", 0) == 0 && std::hypot(q.p.x - p.x, q.p.z - p.z) < 100.f && dot(forward(q.yaw), d) > 0.5f) dup = true;
        if (dup) break;
        if (add("speed_" + std::to_string(v), p, yawOf(d), r.w->id, 0, "ahead of reference start " + std::to_string(int(&sp - kSpawns) + 1))) break;
      }
    }
  }
  // ---- Pearl gantry on the inbound main route, eastbound Pearl Boulevard 563391868 ----
  void gantryOnRoute() {
    auto it = net.byId.find(563391868); if (it == net.byId.end()) return;
    const RoadRef& r = net.roads[it->second];
    if (portalTruss(r)) return;   // surveyed site; any other map keeps the stock span at 42 percent
    float s = r.L * 0.42f; Vec3 c, t; pointAt(r, s, c, t);
    float span = 2 * (r.hw + 1.7f); int dm = int(std::round(span * 10));
    Vec3 p = c; p.y = deckY(r, s) + 0.02f;
    add("gantry_" + std::to_string(dm), p, yawOf(t), r.w->id, 0, "Pearl gantry, inbound route", true);
  }
  // Surveyed portal truss (docs/PortalTruss.md): three-view fit of Q_12720..12728 (scanGantry36) on this way's chainage,
  // right support s 158.15 d +12.64, left s 160.0 d -10.70 (d right of travel). Square to the last segment at s 158.0,
  // centred d +0.97, span 23.3 m: feet land within 2 cm of both fits. Fails closed to the stock span unless the way is the
  // surveyed 8-node, 10.2 m one-way with its first and last two nodes on the centimetre, and every post, the ladder cage
  // and a 1 m margin round each stand clear of every carriageway and trench.
  bool portalTruss(const RoadRef& r) {
    constexpr float kS = 158.f, kRight = 12.64f, kLeft = -10.70f, kHalfZ = .45f;
    const auto& P = r.w->pts; auto cm = [](Vec3 a, float x, float z) { return std::fabs(a.x - x) < .005f && std::fabs(a.z - z) < .005f; };
    if (P.size() != 8 || !r.oneway || r.w->get("pearl:width") != "10.2" || std::fabs(r.L - 208.35f) > .05f || !cm(P[0], -2353.82f, -382.14f) ||
        !cm(P[6], -2260.65f, -371.79f) || !cm(P[7], -2151.18f, -339.6f)) return false;
    Vec3 c, t; pointAt(r, kS, c, t);
    const int dm = int(std::round((kRight - kLeft) * 10)); const float hx = float(dm) / 20.f, mid = (kRight + kLeft) * .5f;
    Vec3 p = c + rightOf(t) * mid; p.y = deckY(r, kS) + 0.02f;
    for (float x : {-hx, hx, hx + .64f}) for (float z : {-kHalfZ, 0.f, kHalfZ}) {
      Vec3 q = p + rightOf(t) * x - t * z; if (!clear(q, 1.f)) return false;
    }
    return add("gantry_" + std::to_string(dm), p, yawOf(t), r.w->id, 0, "Pearl gantry, inbound route, surveyed Q_12720..12728", true);
  }
  // ---- Abraj arrival: twin blue and yellow booths, flags and a pennant post along Al Safliya Street (key 2) ----
  void abrajBooths() {
    Hit h = nearest(net, {-2145.f, 0, -318.f}, [](const RoadRef& r) { return r.w->id == 618291767 || r.w->id == 615999327; }, 30.f);
    if (h.road < 0) return;
    const RoadRef& r = net.roads[h.road];
    for (float shift : {0.f, -6.f, 6.f, -12.f, 12.f, -18.f, 18.f}) {
      float s = h.s + shift; Vec3 c, t; pointAt(r, s, c, t);
      float off = verge(r, 1.9f);
      Vec3 pr = c + rightOf(t) * off, pl = c - rightOf(t) * off; pr.y = pl.y = deckY(r, s) + 0.1f;
      if (!clear(pr, 1.6f) || !clear(pl, 1.6f)) continue;
      add("booth_R", pr, yawFacing(-rightOf(t)), r.w->id, 615999327, "Abraj arrival booth, right of the carriageway", true);
      add("booth_L", pl, yawFacing(rightOf(t)), r.w->id, 615999327, "Abraj arrival booth, left of the carriageway", true);
      // Flags 13 m and the pennant 30 m beyond the booths on the contiguous 618291767 -> 615999327 reference
      // (porchPoints35, docs/BoothFlags.md). Past the booth way's end a station carries on along 615999327 from their
      // exact shared node; without that continuation nothing is placed (pointAt would clamp both onto one spot).
      // A post slides at most 3 m along it while its 0.3 m disc touches a carriageway or comes within 0.4 m of a fitting.
      auto post = [&](const char* key, float st, float sgn, float extra, bool face, const char* why) {
        for (float slide : {0.f, 1.f, -1.f, 2.f, -2.f, 3.f, -3.f}) {
          const RoadRef* q = &r; float sq = st + slide;
          if (sq > r.L) {
            auto nx = net.byId.find(615999327); if (r.w->id != 618291767 || nx == net.byId.end()) return;
            q = &net.roads[nx->second]; sq -= r.L;
            Vec3 a = r.w->pts.back(), b = q->w->pts.front(); if (a.x != b.x || a.z != b.z) return;
          }
          if (sq < 0 || sq > q->L) continue;
          Vec3 c2, t2; pointAt(*q, sq, c2, t2);
          Vec3 p = c2 + rightOf(t2) * (sgn * verge(*q, extra)); p.y = deckY(*q, sq) + 0.1f;
          bool berth = std::none_of(out.begin(), out.end(), [&](const Placement& o) {
            return std::hypot(o.p.x - p.x, o.p.z - p.z) < (o.key.starts_with("booth_") ? 1.5f : .3f) + .7f; });
          if (berth && add(key, p, face ? yawFacing(-rightOf(t2) * sgn) : yawOf(t2), q->w->id, 615999327, why, false, .3f)) return;
        }
      };
      for (float sgn : {1.f, -1.f}) post("flagpole", s + 13.f, sgn, .9f, true, "Qatar flag at the arrival booths");   // faces the road
      post("pennant", s + 30.f, 1.f, 1.f, false, "pennant post");
      break;
    }
    // Upstream kiosk before the arch, driver's left (checkPods35, Q_12730..38, 12744): the booth_L template at the measured
    // AbrajApron seat, same yaw as the downstream booth_L. Fails closed if the frame, way, side, lanes, verge or seat drifts.
    namespace ap = abrajapron; const ap::Frame f = ap::frame(map); const ap::Site k = ap::kSites[5];
    int nL = 0; float yawL = 0; for (const Placement& q : out) if (q.key == "booth_L") { nL++; yawL = q.yaw; }
    if (!f.ok || nL != 1 || k.s != -35.f || k.d != -5.6f) return;
    Vec3 p = f.at(k.s, k.d); Hit u = nearest(net, p, [](const RoadRef& x) { return x.w->id == ap::kWay; }, 12.f);
    if (u.road < 0) return;
    const RoadRef& ru = net.roads[u.road]; p.y = deckY(ru, u.s) + 0.1f;
    if (-u.side - k.r < ru.hw || -u.side > ap::kOut - k.r || dot(u.t, f.t) < .999f ||
        std::fabs(std::remainder(yawL - yawFacing(rightOf(u.t)), 6.2831853f)) > .01f || !clear(p, 1.f)) return;
    for (const Placement& q : out) if (std::hypot(q.p.x - p.x, q.p.z - p.z) < k.r + 1.f) return;
    add("booth_L", p, yawL, ru.w->id, 615999327, "Abraj arrival kiosk before the arch, left of the carriageway", true);
  }
  // Video 03, Q_12772..85. Only the surveyed fork has these paving seats.
  void gewanFork() {
    auto ramp = net.byId.find(kGewanEntry), street = net.byId.find(abraj::safliya);
    if (ramp == net.byId.end() || street == net.byId.end()) return;
    const auto& r = net.roads[ramp->second];
    const auto& through = net.roads[street->second].w->pts;
    if (length(r.w->pts.front()-splitter::junction) > .01f ||
        std::none_of(through.begin()+1, through.end()-1, [](Vec3 p) { return length(p-splitter::junction) < .01f; })) return;
    Vec3 centre, heading;
    pointAt(r, splitter::railS, centre, heading);
    if (length(centre-splitter::origin) > .02f || dot(heading,splitter::tangent) < .999f) return;

    auto fit = [&](const char* key, Vec3 p, float y, const char* why) {
      p.y = y;
      add(key, p, yawOf(splitter::tangent), kGewanEntry, 0, why, false, .15f);
    };
    fit("gewan_fork", splitter::blue, .454f, "Gewan island NO TRUCK and straight/right");
    fit("gewan_30", splitter::speed, .547f, "Gewan promenade truck restriction and 30");
    // Stand inferred from parallax. Restore the walk's kerb and lateral rise.
    constexpr float s = -6.50f, d = 3.69f;
    fit("gewan_unit", splitter::at(s,d), deckY(r,splitter::railS+s)+.124f+.015f*(d-splitter::half-.24f),
        "Gewan grey back on yellow stand");
    for (Vec3 p : {splitter::land, splitter::sea})
      fit("gewan_end", p, 1.072f, "Gewan wall terminal");
  }
  // ---- gates: the private lift gate at the end of Street 201 (closed, clear of the Corso Venezia slip), other lift gates raised ----
  void gates() {
    for (const Way& w : map.ways) {
      if (w.pts.size() != 1 || w.get("barrier") != "lift_gate") continue;
      Hit h = nearest(net, w.pts[0], [](const RoadRef& r) { return !r.service || r.hw >= 1.9f; }, 4.f); if (h.road < 0) continue;
      const RoadRef& r = net.roads[h.road];
      bool special = w.id == marina::gate;
      if (!special && (r.hw < 1.9f || hash32(uint64_t(w.id)) % 100 >= 70)) continue;
      Vec3 d = h.t;
      if (special) {   // the way ends at the gate; drive direction towards the end
        d = h.s > r.L * 0.5f ? h.t : -h.t;
      } else if (h.side < 0 && !r.oneway) d = -h.t;
      float W = r.hw * 2; int dm = int(std::round(W * 10));
      Vec3 p = h.p; p.y = deckY(r, h.s) + 0.11f;
      add((special ? "gate_closed_" : "gate_open_") + std::to_string(dm), p, yawOf(d), r.w->id, w.id, special ? "Marina Quartier, paired booms W_2082" : "lift gate", true);
      if (special && length(h.p-marina::node)<.01f) {
        // The plate, condenser and canopy belong to this surveyed wall only.
        // Keep the existing off-road fixture datum for WorldObstacles.
        for (const Way& b:map.ways) if (b.id==marina::house && b.closed && b.pts.size()==4 &&
            length(b.pts[0]-marina::left)<.01f && length(b.pts[1]-marina::rightCorner)<.01f) {
          add("marina_quartier",marina::datum(),marina::wallYaw(),r.w->id,w.id,"gatehouse and garden W_2077..81");
          break;
        }
      }
    }
  }
  // ---- Corso Venezia left turn: blade and mandatory-left sign on the approach, nothing on the slip ----
  void corsoVenezia() {
    auto it = net.byId.find(1029062025), ia = net.byId.find(256499042), ib = net.byId.find(256499031);
    if (it == net.byId.end() || ia == net.byId.end() || ib == net.byId.end()) return;
    const RoadRef& slip = net.roads[it->second]; const RoadRef& approach = net.roads[ia->second]; const RoadRef& toGate = net.roads[ib->second];
    Vec3 mouth = slip.w->pts[0];
    float mouthS = 0; { Hit h = nearest(net, mouth, [&](const RoadRef& r) { return r.w->id == 256499031; }, 6.f); if (h.road < 0) return; mouthS = h.s; }
    // Street 201 approaches the mouth along 256499042 (travelling towards decreasing s), then continues on 256499031 to the gate
    Vec3 c, t;
    for (float s : {17.f, 22.f, 28.f, 34.f}) {     // metres from the junction at the start of 256499042, i.e. s + mouthS before the turn
      pointAt(approach, s, c, t); Vec3 d = -t;
      Vec3 p = c + rightOf(d) * verge(approach, 0.7f); groundAt(p, approach, s);
      if (add("blade_corso_venezia", p, yawOf(d), approach.w->id, 0, "Corso Venezia, before the public left turn")) { bladeAt.push_back(p); break; }
    }
    float s2 = std::max(2.f, mouthS - 6.f); pointAt(toGate, s2, c, t);   // on the left verge just before the slip mouth, facing the gate-bound driver
    Vec3 d = t; Vec3 q = c - rightOf(d) * verge(toGate, 0.7f); groundAt(q, toGate, s2);
    add("arrow_left", q, yawOf(d), toGate.w->id, 0, "mandatory left at the Corso Venezia turn", true);
  }
  // ---- signals, cameras, bus shelters at mapped nodes ----
  void nodes() {
    const bool medina = medinaheads::site(map);   // registered crossroads: bespoke masts replace the generic heads
    for (const Way& w : map.ways) {
      if (w.pts.size() != 1) continue;
      std::string hw = w.get("highway"), kind = w.get("pearl");
      bool sig = kind == "signal" || hw == "traffic_signals", cam = hw == "speed_camera", bus = hw == "bus_stop" || (w.get("amenity") == "shelter" && w.get("shelter_type") != "sun_shelter");
      if (!sig && !cam && !bus) continue;
      if (sig && medina && medinaheads::owns(w.id)) continue;
      if (bus && w.get("amenity") == "shelter" && w.get("shelter_type") == "sun_shelter") continue;
      Hit h = nearest(net, w.pts[0], [](const RoadRef& r) { return r.rank <= 6 && !r.round; }, bus ? 25.f : 14.f); if (h.road < 0) continue;
      const RoadRef& r = net.roads[h.road];
      if (bus) {
        Vec3 f = flat(h.p - w.pts[0]);          // front faces the road
        float need = verge(r, 1.3f); Vec3 p = h.p - f * std::max(h.dist, need); p.y = deckY(r, h.s) + 0.1f;
        add("shelter", p, yawFacing(f), r.w->id, w.id, "bus stop", false, 1.2f);
        continue;
      }
      Vec3 d = r.oneway ? h.t : (h.side >= 0 ? h.t : -h.t);
      Vec3 p = h.p + rightOf(d) * verge(r, cam ? 0.9f : 0.65f); p.y = deckY(r, h.s) + 0.11f;
      if (cam) add("camera", p, yawOf(d), r.w->id, w.id, "speed camera");
      else add("signal_off", p, yawOf(d), r.w->id, w.id, "traffic signal");
    }
    for (const auto& e : medinaheads::plan(map)) add(e.key, e.p, e.yaw, 0, e.node, e.why, true);
  }
};
}  // namespace

std::vector<Placement> planSigns(const MapData& map, const RoadFootprint* roads) {
  Planner p(map, roads);
  p.qanatCrossings();
  p.parkMarker();
  p.gantryOnRoute();
  p.abrajBooths();
  p.gewanFork();
  p.gates();
  p.corsoVenezia();
  p.nodes();
  p.junctions();
  p.speeds();
  p.spawnSpeed();
  p.crossings();
  vivapointers::append(map,p.out,[&](Vec3 q,float margin) { return p.clear(q,margin); });
  boulevardsigns::append(map,p.out,[&](Vec3 q,float margin) { return p.clear(q,margin); });
  teatroposts::append(map,p.out,[&](Vec3 q,float margin) { return p.clear(q,margin); });
  fashtpanel::append(map,p.out,[&](Vec3 q,float margin) { return p.clear(q,margin); });
  safliyaarch::append(map,p.out,[&](Vec3 q,float margin) { return p.clear(q,margin); });
  entryposts::append(map,p.out,[&](Vec3 q,float margin) { return p.clear(q,margin); });
  // Before EastSpeed, whose exit disc stays the last placement (tests/EastSpeedTest.cpp).
  parktow::append(map,p.out,[&](Vec3 q,float margin) { return p.clear(q,margin); });
  eastspeed::append(map,p.out,[&](Vec3 q,float margin) { return p.clear(q,margin); });
  return std::move(p.out);
}

std::vector<Obstacle> obstacles(const std::vector<Placement>& plan) {
  std::vector<Obstacle> o;
  for (const Placement& p : plan) {
    auto at = [&](float lx, float lz, float r, float h) { Vec3 w = {p.p.x + lx * std::cos(p.yaw) - lz * std::sin(p.yaw), p.p.y, p.p.z + lx * std::sin(p.yaw) + lz * std::cos(p.yaw)}; o.push_back({w, r, h, p.key}); };
    if (p.key.rfind("gantry_", 0) == 0) { float hx = std::atof(p.key.c_str() + 7) / 20.f; at(-hx, 0, 0.45f, 7.4f); at(hx, 0, 0.45f, 7.4f);
      for (float s : {-1.f, 1.f}) for (float z : {-.45f, .45f}) at(s * hx, z, .25f, 7.4f);   // twin round posts, r .17 (docs/PortalTruss.md)
      at(hx + .64f, 0, .5f, 7.4f); }   // caged ladder outboard of the right support
    else if (safliyaarch::owns(p.key)) safliyaarch::contacts(p.key,at);   // before the generic gate_ branch
    else if (p.key.starts_with("teatro_")) teatroposts::contacts(p.key,at);
    else if (vivapointers::owns(p.key)) vivapointers::contacts(p.key,at);
    else if (boulevardsigns::owns(p.key)) at(0,0,boulevardsigns::foot,boulevardsigns::height(p.key));
    else if (eastspeed::owns(p.key)) eastspeed::contacts(p.key,at);
    else if (parktow::owns(p.key)) parktow::contacts(at);
    else if (fashtpanel::owns(p.key)) fashtpanel::contacts(at);
    else if (entryposts::owns(p.key)) entryposts::contacts(p.key,at);
    else if (medinaheads::owns(std::string_view(p.key))) at(0, 0, medinaheads::radius(p.key), medinaheads::height(p.key));
    else if (p.key == "park_round_100") at(0,0,.15f,parkmarker::finial);
    else if (p.key == "park_screen") {
      parkmarker::perimeter([&](Vec3 q) { at(q.x,q.z,parkmarker::radius,q.y); return true; });
    }
    else if (p.key == "gewan_fork" || p.key == "gewan_30") at(0, 0, .15f, 3.07f);
    else if (p.key == "gewan_unit") at(0, 0, .14f, 2.78f);
    else if (p.key == "gewan_end") at(0, 0, .36f, .84f);
    else if (p.key == "shelter") at(0, 0, 1.7f, 2.6f);
    else if (p.key.rfind("booth_", 0) == 0) at(0, 0, 1.5f, 3.0f);
    else if (p.key.rfind("gate_", 0) == 0) { float hx = std::atof(p.key.c_str() + (p.key[5] == 'c' ? 12 : 10)) / 20.f + 0.95f; at(hx, 0.1f, 0.5f, 1.2f);
      if (p.key.starts_with("gate_closed_")) at(-hx, 0.1f, 0.5f, 1.2f); }   // paired cabinets, both solid
    else if (p.key == "flagpole" || p.key == "pennant" || p.key == "camera") at(0, 0, 0.3f, 6.f);
    else at(0, 0, 0.15f, 2.6f);
  }
  return o;
}

Stats buildSignsStats(Scene& scene, const MapData& map) { return buildSignsStats(scene, planSigns(map)); }
Stats buildSignsStats(Scene& scene, const std::vector<Placement>& plan) {
  Stats st; st.placements = plan.size();
  std::unordered_map<std::string, uint32_t> ids; std::unordered_map<std::string, size_t> counts;
  auto far = [](const std::string& k) { return fashtpanel::owns(k) || safliyaarch::owns(k) ? 700.f : k.rfind("gantry_", 0) == 0 ? 900.f : k == "shelter" ? 420.f : k.rfind("booth_", 0) == 0 ? 700.f : k == "flagpole" ? 600.f : k == "pennant" ? 420.f : medinaheads::owns(std::string_view(k)) ? 520.f : 330.f; };
  for (const Placement& p : plan) {
    auto it = ids.find(p.key);
    if (it == ids.end()) {
      Mesh m = makeTemplate(p.key); if (m.i.empty()) { ids[p.key] = UINT32_MAX; continue; }
      st.templates++; st.vertices += m.v.size(); st.triangles += m.i.size() / 3; st.bytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4;
      for (size_t k = 0; k + 2 < m.i.size(); k += 3) if (m.v[m.i[k]].mat == Sign && m.v[m.i[k]].u >= 2.f) st.atlasTriangles++;
      it = ids.emplace(p.key, scene.add(std::move(m))).first;
    }
    if (it->second == UINT32_MAX) continue;
    Instance in; in.mesh = it->second; in.p = p.p; in.yaw = p.yaw; in.nearD = 0; in.farD = far(p.key);
    float a = 0.92f + 0.08f * float(hash32(uint64_t(std::llround(p.p.x * 10)) * 7919u + uint64_t(std::llround(p.p.z * 10))) % 100) / 100.f;
    in.tint = {a, a, a};
    scene.objects.push_back(in); st.instances++; counts[p.key]++;
  }
  for (auto& kv : counts) st.byKey.push_back(kv);
  std::sort(st.byKey.begin(), st.byKey.end());
  return st;
}
void buildSigns(Scene& s, const MapData& m) { (void)buildSignsStats(s, m); }
}  // namespace pearl::signs
namespace pearl { void buildSigns(Scene& s, const MapData& m) { signs::buildSigns(s, m); } }
