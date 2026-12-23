// Signs layer checks: atlas file and rects, template validity and UV rule, placements on the real map (Street 201 pair, gate and
// Corso Venezia clearance, Abraj booths, gantry, shelters), budgets. Build: see tests/check-signs.sh. Run from the repo root.
#include "AbrajApron.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include "SignsAtlas.hpp"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>
using namespace pearl;
using namespace pearl::signs;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static std::vector<const Placement*> withKey(const std::vector<Placement>& pl, const std::string& pre) {
  std::vector<const Placement*> v; for (const Placement& p : pl) if (p.key.rfind(pre, 0) == 0) v.push_back(&p); return v;
}
static float distToWay(const MapData& m, int64_t id, Vec3 q) {
  float best = 1e30f;
  for (const Way& w : m.ways) if (w.id == id && w.get("pearl") == "road")
    for (size_t i = 1; i < w.pts.size(); i++) {
      Vec3 a = w.pts[i - 1], b = w.pts[i]; float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
      float f = l2 > 0 ? std::clamp(((q.x - a.x) * dx + (q.z - a.z) * dz) / l2, 0.f, 1.f) : 0.f;
      best = std::min(best, std::hypot(q.x - a.x - dx * f, q.z - a.z - dz * f));
    }
  return best;
}
// IHDR width/height of a PNG file without a decoder.
static bool pngSize(const char* path, uint32_t& w, uint32_t& h) {
  std::ifstream f(path, std::ios::binary); unsigned char b[24]; if (!f.read(reinterpret_cast<char*>(b), 24)) return false;
  static const unsigned char sig[8] = {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
  for (int i = 0; i < 8; i++) if (b[i] != sig[i]) return false;
  w = (uint32_t(b[16]) << 24) | (uint32_t(b[17]) << 16) | (uint32_t(b[18]) << 8) | b[19]; h = (uint32_t(b[20]) << 24) | (uint32_t(b[21]) << 16) | (uint32_t(b[22]) << 8) | b[23];
  return true;
}

int main(int argc, char** argv) {
  using clk = std::chrono::steady_clock;
  const char* mapPath = argc > 1 ? argv[1] : "assets/pearl.map";
  // --- atlas file and rect table
  uint32_t aw = 0, ah = 0;
  CHECK(pngSize("assets/textures/Sign.png", aw, ah), "assets/textures/Sign.png missing or not a PNG");
  CHECK(aw == uint32_t(kAtlasSize) && ah == uint32_t(kAtlasSize), "Sign.png is %ux%u, header says %d", aw, ah, kAtlasSize);
  size_t n = kAtlasCount; std::set<std::string> names;
  for (size_t i = 0; i < n; i++) {
    const AtlasPanel& a = kAtlas[i];
    CHECK(names.insert(a.name).second, "duplicate panel %s", a.name);
    CHECK(a.x >= kAtlasBleed / 2 && a.y >= kAtlasBleed / 2 && a.x + a.w + kAtlasBleed / 2 <= kAtlasSize && a.y + a.h + kAtlasBleed / 2 <= kAtlasSize, "panel %s leaves the sheet", a.name);
    for (size_t j = i + 1; j < n; j++) {
      const AtlasPanel& b = kAtlas[j];
      bool sepX = a.x + a.w + 2 * kAtlasBleed / 2 <= b.x || b.x + b.w + 2 * kAtlasBleed / 2 <= a.x, sepY = a.y + a.h + 2 * kAtlasBleed / 2 <= b.y || b.y + b.h + 2 * kAtlasBleed / 2 <= a.y;
      CHECK(sepX || sepY, "panels %s and %s are closer than the mip bleed margin", a.name, b.name);
    }
  }
  for (const char* need : {"go", "warn_ped", "warn_round", "stop", "bus_stop", "flag_qatar", "gantry_pearl", "gantry_porto", "blade_street_201", "blade_corso_venezia", "speed_40", "speed_80", "arrow_left"}) CHECK(names.count(need), "atlas lacks %s", need);

  // --- every template: valid mesh, atlas UV rule (Sign u in [2,3] only inside a panel rect, else u=v=0.5), inside its own panel
  const char* keys[] = {"ped_post", "ped_plain", "round_post", "yield", "speed_25", "speed_30", "speed_40", "speed_50", "speed_60", "speed_80", "speed_100",
    "blade_street_201", "blade_corso_venezia", "blade_al_safliya", "blade_pearl_boulevard", "blade_street_100", "blade_street_202", "blade_khirregana",
    "arrow_left", "arrow_right", "gantry_124", "shelter", "signal_off", "signal_r", "signal_g", "gate_closed_62", "gate_open_62", "booth_L", "booth_R", "flagpole", "pennant", "camera", "marina_quartier"};
  size_t templBytes = 0;
  for (const char* k : keys) {
    Mesh m = makeTemplate(k);
    CHECK(!m.v.empty() && m.i.size() % 3 == 0, "template %s empty", k);
    std::string err = Geo::validate(m); CHECK(err.empty(), "template %s: %s", k, err.c_str());
    size_t atlasTris = 0, bad = 0;
    for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
      const Vertex* v3[3] = {&m.v[m.i[t]], &m.v[m.i[t + 1]], &m.v[m.i[t + 2]]};
      if (v3[0]->mat != Sign) continue;
      bool at = true, so = true;
      for (const Vertex* v : v3) { at &= (v->u >= 2.f && v->u <= 3.f && v->v >= 0.f && v->v <= 1.f); so &= (v->u >= 0.f && v->u <= 1.f); }
      if (at) atlasTris++; else if (!so) bad++;
      if (v3[1]->mat != Sign || v3[2]->mat != Sign) bad++;
    }
    CHECK(bad == 0, "template %s: %zu Sign triangles are neither atlas (u 2..3, v 0..1) nor plain (u 0..1)", k, bad);
    std::string ks = k; bool wantAtlas = ks != "yield" && ks != "signal_off" && ks != "signal_r" && ks != "signal_g" && ks != "pennant" && ks != "camera" && ks.rfind("booth", 0) != 0;
    if (ks == "ped_post" || ks == "ped_plain") CHECK(atlasTris >= 1, "%s lacks the pedestrian face", k);
    if (wantAtlas && ks != "yield") CHECK(atlasTris >= 1 || ks.rfind("gate", 0) == 0 || ks == "shelter" || ks == "flagpole", "template %s has no atlas face", k);
    // every atlas vertex lies inside some panel's rect
    size_t outside = 0;
    for (const Vertex& v : m.v) if (v.mat == Sign && v.u >= 2.f) {
      float px = (v.u - 2.f) * kAtlasSize, py = v.v * kAtlasSize; bool in = false;
      for (size_t i = 0; i < n; i++) { const AtlasPanel& a = kAtlas[i]; if (px >= a.x && px <= a.x + a.w && py >= a.y && py <= a.y + a.h) in = true; }
      if (!in) outside++;
    }
    CHECK(outside == 0, "template %s: %zu atlas vertices sit in gutters", k, outside);
    Vec3 lo, hi; Geo::bounds(m, lo, hi);
    CHECK(lo.y > -0.3f && hi.y < 8.6f && lo.y <= 0.05f, "template %s height %.2f..%.2f", k, lo.y, hi.y);
    CHECK(m.i.size() / 3 < 1400, "template %s has %zu triangles", k, m.i.size() / 3);
    templBytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4;
  }
  CHECK(templBytes < 2u * 1024 * 1024, "templates total %zu bytes", templBytes);
  CHECK(makeTemplate("nonsense").i.empty(), "unknown key must give an empty mesh");

  {   // reference starts agree with assets/spawns.txt
    std::ifstream sf("assets/spawns.txt"); std::string line; size_t i = 0;
    while (std::getline(sf, line)) { if (line.empty() || line[0] == '#') continue; float x, z, y; if (std::sscanf(line.c_str(), "%f %f %f", &x, &z, &y) == 3) { if (i < std::size(kSpawns)) CHECK(std::fabs(kSpawns[i].x - x) < 0.01f && std::fabs(kSpawns[i].z - z) < 0.01f && std::fabs(kSpawns[i].yawDeg - y) < 0.01f, "spawn %zu differs from assets/spawns.txt", i + 1); i++; } }
    CHECK(i == std::size(kSpawns), "read %zu spawns, the array has %zu", i, std::size(kSpawns));
  }
  // --- real map
  MapData map = loadMap(mapPath);
  auto t0 = clk::now();
  std::vector<Placement> plan = planSigns(map);
  double ms = std::chrono::duration<double, std::milli>(clk::now() - t0).count();
  std::printf("plan: %zu placements in %.0f ms\n", plan.size(), ms);
  CHECK(plan.size() > 150 && plan.size() < 2500, "placement count %zu", plan.size());
  CHECK(ms < 4000, "planning took %.0f ms", ms);
  for (const Placement& p : plan)
    CHECK(p.key != "speed_40" || p.way != 256499053 || p.p.z > -784.f,
          "an inferred speed board appeared between the crossing and the Street 201 crest");
  RoadFootprint fp(map);
  std::set<std::string> uniqueKeys; for (const Placement& p : plan) uniqueKeys.insert(p.key);
  std::printf("%zu distinct keys\n", uniqueKeys.size());
  // every base is finite, sits on a verge (not on asphalt) unless it spans the road on purpose (gantry, gate arms)
  size_t onRoad = 0;
  for (const Placement& p : plan) {
    CHECK(std::isfinite(p.p.x + p.p.y + p.p.z + p.yaw), "non-finite placement %s", p.key.c_str());
    bool spans = p.key.rfind("gantry_", 0) == 0 || p.key.rfind("gate_", 0) == 0;
    if (!spans && fp.onCarriageway(p.p.x, p.p.z, p.p.y)) { onRoad++; std::printf("  on carriageway: %s at %.1f,%.1f (%s)\n", p.key.c_str(), p.p.x, p.p.z, p.why.c_str()); }
  }
  CHECK(onRoad == 0, "%zu placements stand on a carriageway", onRoad);

  // Both Street 201 ways run south. The zebra sits at a bend, so each verge has its own normal.
  struct Site { int64_t node, road; size_t vertex; Vec3 c; } sites[] = {
    {2621574361, 256499053, 3, {-377.99f, 0, -793.07f}},
    {7213686202, 256499042, 4, {-315.41f, 0, -920.48f}}
  };
  const auto obs = obstacles(plan);
  for (const Site& s : sites) {
    std::vector<const Placement*> v; for (const Placement& p : plan) if (p.key == "ped_post" && p.node == s.node) v.push_back(&p);
    CHECK(v.size() == 2, "crossing %lld has %zu warning posts, want exactly 2", (long long)s.node, v.size());
    if (v.size() != 2) continue;
    const Way* road = nullptr;
    for (const Way& w : map.ways) if (w.id == s.road && w.get("pearl") == "road") road = &w;
    CHECK(road && road->pts.size() > s.vertex+1, "missing Street 201 geometry at %lld", (long long)s.node);
    if (!road || road->pts.size() <= s.vertex+1) continue;
    const auto& pts = road->pts;
    Vec3 centre = pts[s.vertex];
    CHECK(length(centre-s.c) < .001f, "crossing %lld centre moved", (long long)s.node);
    Vec3 approach = unit(centre-pts[s.vertex+1]), departure = unit(pts[s.vertex-1]-centre);
    Vec3 f = forward(v[0]->yaw);   // travel direction of the faced traffic
    CHECK(f.z < -0.5f, "crossing %lld posts face the wrong way (travel z %.2f)", (long long)s.node, f.z);
    CHECK(v[0]->yaw == v[1]->yaw, "pair must share a facing");
    CHECK(dot(f, departure) > .99999f && dot(f, approach) > .99f, "pair must face the northbound approach");
    auto checkPost = [&](const Placement& p, Vec3 north, float along, float side) {
      Vec3 rel = p.p-centre;
      float station = dot(rel, north), lateral = dot(rel, cross(north, {0,1,0}));
      CHECK(p.way == s.road && std::abs(station-along) < .001f,
            "%lld %s at %.3f m, expected %+.1f m", (long long)s.node, p.why.c_str(), station, along);
      CHECK(std::abs(lateral-side*(roadHalfWidth(*road)+.96f)) < .001f,
            "%lld %s lateral offset %.3f m", (long long)s.node, p.why.c_str(), lateral);
      float lat = dot(rel, right(p.yaw));
      CHECK(std::fabs(lat) > 3.5f && std::fabs(lat) < 6.0f, "post %.2f m from the centreline", lat);
      CHECK(std::abs(p.p.y-(qanatCrest((centre+north*along).z)+.11f)) < .001f, "post grade %.3f", p.p.y);
      int contacts = 0;
      for (const auto& o : obs) {
        float gap = std::hypot(o.p.x-p.p.x, o.p.z-p.p.z);
        if (o.key == p.key && length(o.p-p.p) < .001f) {
          ++contacts;
          CHECK(o.radius == .15f && distToWay(map, s.road, p.p) > roadHalfWidth(*road)+o.radius,
                "post footprint reaches the road or has the wrong radius");
        } else CHECK(gap > .15f+o.radius, "post overlaps %s", o.key.c_str());
      }
      CHECK(contacts == 1, "expected one fixture per post, found %d", contacts);
    };
    checkPost(*v[0], approach, -2.8f, 1.f);
    checkPost(*v[1], departure, 2.8f, -1.f);
    CHECK(dot(v[1]->p-v[0]->p, approach) > 5.f, "northbound driver must pass right post first");
    CHECK(dot(v[0]->p - s.c, right(v[0]->yaw)) * dot(v[1]->p - s.c, right(v[0]->yaw)) < 0, "pair must straddle the road");
    // the lamp is on the driver-facing side of the post: template front (+z) towards traffic, lens at z>0
    Mesh m = makeTemplate("ped_post"); float maxLens = -1e9f, minLens = 1e9f; size_t lens = 0;
    for (const Vertex& vv : m.v) if (vv.mat == Lamp) { lens++; maxLens = std::max(maxLens, vv.p.z); minLens = std::min(minLens, vv.p.z); }
    CHECK(lens > 8 && minLens > 0.05f, "amber lens must face +z (front), z %.3f..%.3f", minLens, maxLens);
    // grade: base on the surveyed crest profile (zero at both crossings)
    CHECK(std::fabs(v[0]->p.y - 0.11f) < 0.4f, "post base y %.3f", v[0]->p.y);
  }
  auto ped = withKey(plan, "ped_post"); CHECK(ped.size() == 4, "exactly four lamp posts (two pairs), found %zu", ped.size());

  // Private gate 9476461845: closed arm across the end of Street 201, clear of the Corso Venezia slip
  const Placement* gate = nullptr; for (const Placement& p : plan) if (p.node == 9476461845 && p.key.rfind("gate_", 0) == 0) gate = &p;
  CHECK(gate && gate->key.rfind("gate_closed_", 0) == 0, "private gate missing or not closed");
  if (gate) {
    CHECK(std::hypot(gate->p.x + 280.66f, gate->p.z + 967.92f) < 0.5f, "gate not at the mapped node");
    float hw = std::atof(gate->key.c_str() + 12) / 20.f; Vec3 fwd = forward(gate->yaw), rt = right(gate->yaw);
    float minD = 1e30f;
    for (float a = -hw - 1.f; a <= hw + 1.f; a += 0.25f) {   // arm samples; housing at +hw+0.95
      Vec3 q = gate->p + rt * a;
      for (int64_t id : {int64_t(1029062025), int64_t(1029062026)}) minD = std::min(minD, distToWay(map, id, q));
    }
    CHECK(minD > 6.0f, "gate arm comes within %.1f m of the Corso Venezia slip centreline", minD);
    Vec3 mouth{-286.2f, 0, -961.2f}; CHECK(dot(gate->p - mouth, fwd) > 5.f, "slip mouth should lie before the gate");
  }
  CHECK(withKey(plan, "gate_closed_").size() == 1, "only the private gate is drawn closed");
  CHECK(withKey(plan, "stopgo").empty() && withKey(plan, "marina_quartier").size() == 1,
        "one Marina Quartier board and no freestanding STOP/GO pair");
  bool corsoBlade = false, leftArrow = false; for (const Placement& p : plan) { if (p.key == "blade_corso_venezia" && p.why.find("left turn") != std::string::npos) corsoBlade = true; if (p.key == "arrow_left") leftArrow = true; }
  CHECK(corsoBlade && leftArrow, "Corso Venezia blade %d / left arrow %d", corsoBlade, leftArrow);

  // Abraj booths: one each side of Al Safliya Street near x -2145, clear of the lanes, flags beyond
  // plus the one upstream kiosk on the driver's left before the arch (AbrajApron seat s -35, d -5.6, checkPods35)
  auto booths = withKey(plan, "booth_");
  CHECK(booths.size() == 3, "want twin booths plus the upstream kiosk, found %zu", booths.size());
  const abrajapron::Frame af = abrajapron::frame(map); CHECK(af.ok, "AbrajApron frame missing");
  std::vector<const Placement*> down, up;
  for (const Placement* b : booths) {
    CHECK(b->key == "booth_L" || b->key == "booth_R", "extra booth template %s", b->key.c_str());
    CHECK(std::fabs(b->p.x + 2145.f) < 40.f && std::fabs(b->p.z + 322.f) < 25.f, "booth at %.1f,%.1f is away from the entry", b->p.x, b->p.z);
    for (float dx : {-1.3f, 1.3f}) for (float dz : {-1.3f, 1.3f}) CHECK(!fp.onCarriageway(b->p.x + dx, b->p.z + dz, b->p.y), "booth footprint on a carriageway");
    float s, d; af.local(b->p, s, d); (s > -10.f ? down : up).push_back(b);
  }
  auto downKey = [&](const char* k) { size_t n = 0; for (const Placement* b : down) n += b->key == k; return n; };
  CHECK(down.size() == 2 && downKey("booth_L") == 1 && downKey("booth_R") == 1, "one downstream booth per side");
  CHECK(withKey(plan, "booth_L").size() == 2 && withKey(plan, "booth_R").size() == 1, "two left booths, one right");
  CHECK(withKey(plan, "flagpole").size() >= 2 && withKey(plan, "pennant").size() >= 1, "flags and pennant post");
  if (down.size() == 2) CHECK(std::hypot(down[0]->p.x - down[1]->p.x, down[0]->p.z - down[1]->p.z) > 9.f, "booths should flank the road");
  CHECK(up.size() == 1, "want one upstream kiosk, found %zu", up.size());
  if (up.size() == 1 && down.size() == 2) {
    const Placement& k = *up[0]; const Placement& dl = *(down[0]->key == "booth_L" ? down[0] : down[1]);
    float s, d; af.local(k.p, s, d); Vec3 want = af.at(-35.f, -5.6f);
    CHECK(k.key == "booth_L" && std::fabs(s + 35.f) < .01f && std::fabs(d + 5.6f) < .01f && std::hypot(k.p.x - want.x, k.p.z - want.z) < .01f,
          "upstream kiosk %s at s %.3f d %.3f, want booth_L at -35, -5.6", k.key.c_str(), s, d);
    CHECK(std::fabs(std::remainder(k.yaw - dl.yaw, 6.2831853f)) < 1e-5f && k.way == 618291767, "kiosk yaw %.5f vs booth_L %.5f, way %lld", k.yaw, dl.yaw, (long long)k.way);
    CHECK(std::isfinite(k.p.y) && std::fabs(k.p.y - dl.p.y) < 1.f, "kiosk base y %.2f vs booth_L %.2f", k.p.y, dl.p.y);
    for (int a = 0; a < 16; ++a) {   // whole 1.5 m footprint (plinth 1.455) off every lane and trench
      float th = a * .3926991f, x = k.p.x + 1.55f * std::cos(th), z = k.p.z + 1.55f * std::sin(th);
      CHECK(!fp.onCarriageway(x, z, k.p.y) && !fp.inTrench(x, z), "kiosk feet reach a lane at %.1f,%.1f", x, z);
    }
    CHECK(-d - 1.5f > abrajapron::kKerb + .5f && -d + 1.5f < abrajapron::kOut, "kiosk not on the left ribbon (d %.2f)", d);
    size_t near = 0; for (const Placement& q : plan) if (&q != &k && std::hypot(q.p.x - k.p.x, q.p.z - k.p.z) < 2.5f) near++;
    CHECK(near == 0, "%zu placements crowd the kiosk", near);
    std::vector<Placement> less; for (const Placement& q : plan) if (&q != &k) less.push_back(q);
    const auto ko = obstacles(less); size_t hit = 0; for (const Obstacle& o : obs) hit += std::hypot(o.p.x - k.p.x, o.p.z - k.p.z) < .01f && o.radius == 1.5f;
    CHECK(obs.size() == ko.size() + 1 && hit == 1, "kiosk obstacles %zu vs %zu, %zu at the seat", obs.size(), ko.size(), hit);
    std::printf("upstream kiosk at %.2f,%.2f,%.2f yaw %.4f (s %.2f d %.2f)\n", k.p.x, k.p.y, k.p.z, k.yaw, s, d);
  }
  for (int bad = 0; bad < 2; ++bad) {   // map drift: frame fails closed, only the downstream pair remains
    MapData m2 = map; for (Way& w : m2.ways) if (w.id == abrajapron::kWay) { if (bad) w.pts[2].x += .5f; else w.tags["note"] = "drift"; }
    auto p2 = planSigns(m2); size_t nb = 0; for (const Placement& q : p2) nb += q.key.rfind("booth_", 0) == 0;
    CHECK(!abrajapron::frame(m2).ok && nb == 2, "drifted map (%d) gave %zu booths", bad, nb);
  }

  // Gantry on the inbound main route
  auto g = withKey(plan, "gantry_"); CHECK(g.size() == 1, "one Pearl gantry, found %zu", g.size());
  if (g.size() == 1) {
    CHECK(g[0]->way == 563391868, "gantry on way %lld", (long long)g[0]->way);
    CHECK(forward(g[0]->yaw).x > 0.5f, "gantry must face eastbound traffic");
    float hx = std::atof(g[0]->key.c_str() + 7) / 20.f;
    for (float s : {-1.f, 1.f}) { Vec3 q = g[0]->p + right(g[0]->yaw) * (s * hx); CHECK(!fp.onCarriageway(q.x, q.z, q.y), "gantry leg on the carriageway"); }
  }
  // Variety and selectivity
  CHECK(withKey(plan, "shelter").size() >= 5, "bus shelters %zu", withKey(plan, "shelter").size());
  CHECK(withKey(plan, "signal_").size() >= 12, "signals %zu", withKey(plan, "signal_").size());
  CHECK(withKey(plan, "signal_r").empty() && withKey(plan, "signal_g").empty(), "a generic signal head shows a fixed colour");
  for (const Vertex& v : makeTemplate("signal_off").v) if (v.mat == Lamp) { CHECK(false, "the unlit signal head has a lamp"); break; }
  CHECK(withKey(plan, "speed_").size() >= 8 && withKey(plan, "yield").size() >= 20 && withKey(plan, "blade_").size() >= 8, "speed %zu yield %zu blades %zu", withKey(plan, "speed_").size(), withKey(plan, "yield").size(), withKey(plan, "blade_").size());
  // a speed board states the limit traffic drives by on its road, to the nearest panel. The surveyed 30 board at the
  // Gewan entrance is the exception (docs/Signs.md)
  for (const Placement& p : plan) {
    const int posted = p.key.rfind("speed_", 0) == 0 ? std::atoi(p.key.c_str() + 6) : 0;
    if (!posted) continue;
    bool agrees = false;
    for (const Way& w : map.ways) if (w.id == p.way && w.get("pearl") == "road") agrees |= std::fabs(speedLimit(w) * 3.6f - float(posted)) < 5.f;
    CHECK(agrees, "%s at %.1f,%.1f on way %lld differs from the limit traffic uses", p.key.c_str(), p.p.x, p.p.z, (long long)p.way);
  }
  {   // Corso Venezia, 145 m, two-way: one 25 board for each direction
    std::vector<const Placement*> v; for (const Placement* p : withKey(plan, "speed_25")) if (p->way == 256498978) v.push_back(p);
    CHECK(v.size() == 2 && dot(forward(v[0]->yaw), forward(v[1]->yaw)) < -0.5f, "Corso Venezia has %zu speed boards, want one each way", v.size());
  }
  CHECK(uniqueKeys.size() >= 20, "only %zu sign kinds placed", uniqueKeys.size());
  {   // no run of identical signs: no key within 6 m of itself, blades 45 m apart
    size_t close = 0;
    for (size_t i = 0; i < plan.size(); i++) for (size_t j = i + 1; j < plan.size(); j++)
      if (plan[i].key == plan[j].key && plan[i].why != "survey q294 right verge" && plan[i].why != "survey q294 left verge" && std::hypot(plan[i].p.x - plan[j].p.x, plan[i].p.z - plan[j].p.z) < 6.f) close++;
    CHECK(close <= 12, "%zu same-key pairs within 6 m", close);
  }
  // every reference start has a sign within 160 m ahead of it (inside +-40 degrees of the heading)
  for (size_t i = 0; i < std::size(kSpawns); i++) {
    Vec3 f = forward(kSpawns[i].yawDeg * 3.14159265f / 180.f); size_t cnt = 0;
    for (const Placement& p : plan) { Vec3 d{p.p.x - kSpawns[i].x, 0, p.p.z - kSpawns[i].z}; float l = length(d); if (l > 5 && l < 160 && dot(d / l, f) > 0.76f) cnt++; }
    CHECK(cnt >= 1, "reference start %zu has no signage within 160 m ahead", i + 1);
  }
  // Obstacles
  CHECK(obs.size() >= plan.size(), "obstacles %zu", obs.size());
  size_t obsOn = 0; for (const Obstacle& o : obs) if (o.key.rfind("gate_", 0) != 0 && fp.onCarriageway(o.p.x, o.p.z, o.p.y)) obsOn++;
  CHECK(obsOn == 0, "%zu obstacle circles on carriageways", obsOn);

  // Scene build: shared templates, one instance per placement, budgets
  Scene scene; auto t1 = clk::now(); Stats st = buildSignsStats(scene, map);
  double bms = std::chrono::duration<double, std::milli>(clk::now() - t1).count();
  std::printf("build: %zu instances, %zu templates, %zu verts, %zu tris, %.2f MB, %zu atlas tris, %.0f ms\n", st.instances, st.templates, st.vertices, st.triangles, st.bytes / 1048576.0, st.atlasTriangles, bms);
  CHECK(st.instances == plan.size() && scene.objects.size() == st.instances, "instances %zu vs placements %zu", st.instances, plan.size());
  CHECK(scene.meshes.size() == st.templates && st.templates < 80, "templates %zu", st.templates);
  CHECK(st.bytes < 2u * 1024 * 1024, "unique mesh bytes %zu", st.bytes);
  for (const Instance& in : scene.objects) { CHECK(in.mesh < scene.meshes.size() && in.farD > in.nearD, "bad instance"); if (fails > 40) break; }
  for (const auto& kv : st.byKey) std::printf("  %-22s %zu\n", kv.first.c_str(), kv.second);
  std::printf("%d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
