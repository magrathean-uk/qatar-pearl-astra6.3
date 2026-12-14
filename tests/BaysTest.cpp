// Parked-car placement audit (docs/Bays.md): does each parked car stand on its bay, clear of kerbs, gardens, paths and
// its neighbours, with wheels on the visible surface? Classifies every car from the map alone (no renderer, no Terrain
// link) and prints counts for the whole map, the Qanat district round Street 201 and the ten starts.
// Usage: bays-test [--report]   (exit != 0 when an acceptance limit fails)
#include "ArrivalParking.hpp"
#include "MarinaCourt.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
using namespace pearl;

namespace {
struct P2 { float x, z; };
P2 operator-(P2 a, P2 b) { return {a.x - b.x, a.z - b.z}; }
float dot2(P2 a, P2 b) { return a.x * b.x + a.z * b.z; }
float segD(P2 p, P2 a, P2 b, float* t = nullptr) {
  P2 d = b - a; float l2 = dot2(d, d); float u = l2 > 1e-9f ? std::clamp(dot2(p - a, d) / l2, 0.f, 1.f) : 0.f;
  if (t) *t = u;
  P2 q{a.x + d.x * u, a.z + d.z * u}; return std::hypot(p.x - q.x, p.z - q.z);
}
bool inPoly(P2 p, const std::vector<P2>& v) {
  bool c = false;
  for (size_t i = 0, j = v.size() - 1; i < v.size(); j = i++)
    if (((v[i].z > p.z) != (v[j].z > p.z)) && p.x < (v[j].x - v[i].x) * (p.z - v[i].z) / (v[j].z - v[i].z) + v[i].x) c = !c;
  return c;
}
float edgeD(P2 p, const std::vector<P2>& v) { float d = 1e9f; for (size_t i = 0; i < v.size(); i++) d = std::min(d, segD(p, v[i], v[(i + 1) % v.size()])); return d; }
struct Poly { std::vector<P2> v; float x0, z0, x1, z1; };
Poly mkPoly(const Way& w) { Poly p; p.x0 = p.z0 = 1e9f; p.x1 = p.z1 = -1e9f; for (auto& q : w.pts) { p.v.push_back({q.x, q.z}); p.x0 = std::min(p.x0, q.x); p.x1 = std::max(p.x1, q.x); p.z0 = std::min(p.z0, q.z); p.z1 = std::max(p.z1, q.z); } return p; }
bool inside(const std::vector<Poly>& ps, P2 q, float grow = 0) {
  for (auto& p : ps) { if (q.x < p.x0 - grow || q.x > p.x1 + grow || q.z < p.z0 - grow || q.z > p.z1 + grow) continue; if (inPoly(q, p.v) || (grow > 0 && edgeD(q, p.v) < grow)) return true; }
  return false;
}
struct Line { P2 a, b; float half, band = 0; };
int greenKind(const Way& w) {  // Terrain areaKind: 1 grass family, 5 flowerbed, 6 pitch
  std::string lu = w.get("landuse"), le = w.get("leisure"), na = w.get("natural");
  if (w.get("man_made") == "bridge" || le == "marina" || na == "reef" || !w.get("place").empty() || na == "water") return 0;
  if (le == "pitch") return 6;
  if (le == "park" || le == "garden" || le == "golf_course" || le == "recreation_ground" || lu == "grass" || lu == "recreation_ground" ||
      lu == "village_green" || lu == "meadow" || na == "wood" || na == "scrub" || na == "grassland" || !w.get("golf").empty() || w.get("surface") == "grass") return 1;
  if (lu == "flowerbed") return 5;
  return 0;
}
struct Audit {
  int cars = 0, lot = 0, space = 0, street = 0;
  int floating = 0, buried = 0, off5 = 0, kerbStraddle = 0, onFootway = 0, inGreen = 0, onPath = 0, overhang = 0, touching = 0, onRoad = 0;
  int noseIn = 0, tailIn = 0;
  float worstFloat = 0, worstBury = 0;
};
}  // namespace

int main(int argc, char** argv) {
  bool report = argc > 1 && std::strcmp(argv[1], "--report") == 0;
  MapData map = loadMap("assets/pearl.map");
  Motion m; m.init(map);
  const auto& pk = m.parked();
  // The hotel apron sits above the ground-level paths and planting.
  // Use its plan, independent of the parked car's reported Y.
  std::vector<Poly> apron;
  // Use the surveyed stall rectangles, independently of the parked poses.
  std::vector<Poly> marina;
  for (const auto& b : marinacourt::bays(map)) {
    Vec3 forward = Vec3{std::sin(b.yaw), 0, -std::cos(b.yaw)} * (.5f * b.length);
    Vec3 side = Vec3{std::cos(b.yaw), 0, std::sin(b.yaw)} * (.5f * b.width);
    Way w;
    w.pts = {b.centre - forward - side, b.centre - forward + side,
             b.centre + forward + side, b.centre + forward - side};
    marina.push_back(mkPoly(w));
  }
  if (regis::matches(map) && arrivalparking::hotelPresent(map)) {
    const auto& court = arrivalparking::plan();
    for (const auto* ring : {&court.main, &court.walk}) {
      Way w;
      w.pts = *ring;
      apron.push_back(mkPoly(w));
    }
  }
  std::vector<Poly> lots, underground, spaces, greens, buildings; std::vector<Line> roads, paths;
  for (const Way& w : map.ways) {
    if (w.closed && w.pts.size() >= 3) {
      if (w.get("amenity") == "parking") {
        if (w.get("parking") == "underground") underground.push_back(mkPoly(w));
        else lots.push_back(mkPoly(w));
      }
      else if (w.get("amenity") == "parking_space") spaces.push_back(mkPoly(w));
      else if (!w.get("building").empty() && w.get("building") != "roof") buildings.push_back(mkPoly(w));
      else if (greenKind(w) && w.get("amenity") != "parking") greens.push_back(mkPoly(w));
    }
    std::string hw = w.get("highway");
    if (isDrivable(w) && !isTunnel(w) && !isBridge(w)) {
      // Roads layer: 0.24 m kerb plus pavement (none on motorways, trunks, aisles, driveways, sidewalk=no)
      std::string sv = w.get("service"), sw = w.get("sidewalk"); float pave = roadRank(w) <= 3 ? 1.6f : 2.4f;
      if (hw.rfind("motorway", 0) == 0 || hw.rfind("trunk", 0) == 0 || sw == "no" || sw == "none" || sw == "separate") pave = 0;
      else if (hw == "service") pave = (sv == "parking_aisle" || sv == "drive-through" || sv == "driveway") ? 0.f : 1.5f;
      for (size_t i = 1; i < w.pts.size(); i++) roads.push_back({{w.pts[i - 1].x, w.pts[i - 1].z}, {w.pts[i].x, w.pts[i].z}, roadHalfWidth(w), 0.24f + pave});
    }
    if ((hw == "footway" || hw == "path" || hw == "pedestrian" || hw == "cycleway" || hw == "steps") && !w.closed)
      for (size_t i = 1; i < w.pts.size(); i++) paths.push_back({{w.pts[i - 1].x, w.pts[i - 1].z}, {w.pts[i].x, w.pts[i].z}, 1.0f});
  }
  // signed clearance to the nearest carriageway edge, and the direction to that road
  auto roadClr = [&](P2 q, P2* toward = nullptr, float* band = nullptr) {
    float best = 1e9f;
    for (const Line& l : roads) {
      if (std::fabs(q.x - l.a.x) > 60 && std::fabs(q.x - l.b.x) > 60 && (q.x - l.a.x) * (q.x - l.b.x) > 0) continue;
      float t; float d = segD(q, l.a, l.b, &t) - l.half;
      if (band && d >= 0 && d < l.band) *band = std::max(*band, l.band);
      if (d < best) { best = d; if (toward) { P2 c{l.a.x + (l.b.x - l.a.x) * t, l.a.z + (l.b.z - l.a.z) * t}; *toward = c - q; } }
    }
    return best;
  };
  auto onPathLine = [&](P2 q) { for (const Line& l : paths) if (segD(q, l.a, l.b) < l.half) return true; return false; };
  // surface the renderer shows at q: carriageway at its deck, kerb and pavement band beside it, lot pavers, lawn, land
  auto surface = [&](P2 q, float roadY, int* cls) {
    if (inside(apron, q)) { *cls = 2; return arrivalparking::level; }
    if (inside(marina, q)) { *cls = 2; return .016f; }
    bool bay = inside(lots, q) || inside(spaces, q);
    float band = 0; float c = roadClr(q, nullptr, &band);
    if (c < 0) { *cls = 0; return roadY; }
    if (band > 0) { *cls = 1; return roadY + 0.124f + 0.015f * std::max(0.f, c - 0.24f); }
    if (bay) { *cls = 2; return -0.035f; }
    if (inside(greens, q)) { *cls = 3; return -0.055f; }
    *cls = 4; return -0.105f;
  };
  struct Zone { std::string name; float x, z, r; Audit a; };
  std::vector<Zone> zones;
  zones.push_back({"all", 0, 0, 1e9f, {}});
  zones.push_back({"qanat-201", -380, -815, 120, {}});
  { std::ifstream sp("assets/spawns.txt"); std::string line; while (std::getline(sp, line)) { if (line.empty() || line[0] == '#') continue; std::istringstream is(line); float x, z, h; std::string nm; is >> x >> z >> h; std::getline(is, nm); zones.push_back({nm.substr(nm.find_first_not_of(' ')), x, z, 150, {}}); } }
  int west201 = 0, onRoof = 0;
  for (size_t i = 0; i < pk.size(); i++) {
    const TrafficCar& c = pk[i]; const Pose& p = c.pose; CarDims d = carDims(c.style);
    float hl = d.length * 0.5f, hw = d.width * 0.5f;
    P2 ctr{p.p.x, p.p.z}, f{std::sin(p.yaw), -std::cos(p.yaw)}, r{std::cos(p.yaw), std::sin(p.yaw)};
    auto at = [&](float a, float l) { return P2{ctr.x + f.x * a + r.x * l, ctr.z + f.z * a + r.z * l}; };
    float roadY = m.groundHeight(p.p, p.p.y);
    bool inLot = inside(lots, ctr), inSpace = inside(spaces, ctr) || inside(apron, ctr) || inside(marina, ctr);
    if (!inLot && !inSpace && inside(underground, ctr) && p.p.y > -1.f) ++onRoof;
    // wheels: contact patches 0.8 m in from each end, 0.2 m in from each side
    float wa = hl - 0.8f, wl = hw - 0.2f, lo = 1e9f, hi = -1e9f, dmax = -1e9f, dmin = 1e9f; int cls0 = -1; bool mixed = false, foot = false;
    for (float sa : {-1.f, 1.f}) for (float sl : {-1.f, 1.f}) {
      P2 q = at(sa * wa, sl * wl); int cls; float s = surface(q, roadY, &cls);
      float wy = p.p.y + sa * wa * std::tan(p.pitch) - sl * wl * std::tan(p.roll);
      dmax = std::max(dmax, wy - s); dmin = std::min(dmin, wy - s); lo = std::min(lo, s); hi = std::max(hi, s);
      if (cls0 < 0) cls0 = cls; else if (cls != cls0) mixed = true;
      if (cls == 1) foot = true;
    }
    bool kerb = mixed && hi - lo > 0.08f;
    bool green = false, path = false, over = false;
    std::vector<P2> body{ctr, at(hl, hw), at(hl, -hw), at(-hl, hw), at(-hl, -hw), at(hl, 0), at(-hl, 0)};
    for (P2 q : body) {
      bool bay = inside(lots, q) || inside(spaces, q) || inside(apron, q) || inside(marina, q);
      if (!bay && inside(greens, q)) green = true;
      if (!bay && onPathLine(q)) path = true;
      if ((inLot || inSpace) && !inside(lots, q, 0.3f) && !inside(spaces, q, 0.3f) &&
          !inside(apron, q, 0.3f) && !inside(marina, q, 0.3f)) over = true;
    }
    bool touch = false;
    for (size_t j = 0; j < pk.size() && !touch; j++) {
      if (j == i) continue;
      const Pose& o = pk[j].pose; if (std::hypot(o.p.x - p.p.x, o.p.z - p.p.z) > 7) continue;
      CarDims e = carDims(pk[j].style); P2 of{std::sin(o.yaw), -std::cos(o.yaw)}, orr{std::cos(o.yaw), std::sin(o.yaw)};
      // grown OBB separating-axis test: closer than 0.18 m counts as touching
      float g = 0.09f; P2 ax[4] = {f, r, of, orr}; bool sep = false; P2 dc{o.p.x - p.p.x, o.p.z - p.p.z};
      for (P2 a : ax) {
        float ra = (hl + g) * std::fabs(dot2(f, a)) + (hw + g) * std::fabs(dot2(r, a));
        float rb = (e.length * 0.5f + g) * std::fabs(dot2(of, a)) + (e.width * 0.5f + g) * std::fabs(dot2(orr, a));
        if (std::fabs(dot2(dc, a)) > ra + rb) { sep = true; break; }
      }
      if (!sep) touch = true;
    }
    P2 tw{0, 0}; roadClr(ctr, &tw); bool nose = dot2(tw, f) < 0;  // front away from the road: driven in nose first
    if (p.p.x > -400 && p.p.x < -370 && p.p.z > -839 && p.p.z < -768) west201++;
    for (Zone& z : zones) {
      if (std::hypot(p.p.x - z.x, p.p.z - z.z) > z.r) continue;
      Audit& a = z.a; a.cars++;
      if (inLot) a.lot++; else if (inSpace) a.space++; else a.street++;
      if (dmax > 0.02f) { a.floating++; a.worstFloat = std::max(a.worstFloat, dmax); }
      if (dmin < -0.02f) { a.buried++; a.worstBury = std::min(a.worstBury, dmin); }
      if (dmax > 0.05f || dmin < -0.05f) a.off5++;
      if (kerb) a.kerbStraddle++;
      if (foot && !inLot && !inSpace) a.onFootway++;
      if (green) a.inGreen++;
      if (path) a.onPath++;
      if (over) a.overhang++;
      if (touch) a.touching++;
      if (m.onRoad(p.p)) a.onRoad++;
      if (inLot || inSpace) (nose ? a.noseIn : a.tailIn)++;
    }
    if (report && (std::hypot(p.p.x + 380, p.p.z + 815) < 120 || kerb || dmax > 0.02f || dmin < -0.02f || touch || green || path || over))
      std::printf("  car %4zu %8.2f %6.2f %8.2f yaw %6.1f st %u %s float %+.2f..%+.2f%s%s%s%s%s%s\n", i, p.p.x, p.p.y, p.p.z, p.yaw * 57.2958f, c.style,
                  inLot ? "lot " : inSpace ? "spc " : "strt", dmin, dmax, kerb ? " KERB" : "", foot && !inLot && !inSpace ? " FOOT" : "", green ? " GREEN" : "",
                  path ? " PATH" : "", over ? " OVER" : "", touch ? " TOUCH" : "");
  }
  std::printf("zone                cars lot spc strt | float bury kerb foot green path over touch road | nose tail | worst +%%.2f -%%.2f\n");
  for (Zone& z : zones) {
    Audit& a = z.a;
    std::printf("%-18.18s %5d %3d %3d %4d | %5d %4d %4d %4d %5d %4d %4d %5d %4d | %4d %4d | %.2f %.2f\n", z.name.c_str(), a.cars, a.lot, a.space, a.street, a.floating, a.buried,
                a.kerbStraddle, a.onFootway, a.inGreen, a.onPath, a.overhang, a.touching, a.onRoad, a.noseIn, a.tailIn, a.worstFloat, a.worstBury);
  }
  std::printf("Street 201 west bays: %d cars; tyres off surface by over 5 cm: %d cars\n", west201, zones[0].a.off5);
  const Audit& A = zones[0].a; const Audit& Q = zones[1].a;
  int fail = 0;
  auto need = [&](bool ok, const char* what) { if (!ok) { std::printf("FAIL: %s\n", what); fail++; } };
#ifndef PEARL_BAYS_BASELINE
  std::printf("Basements %zu, basement cars at street level %d\n", underground.size(), onRoof);
  need(underground.size() == 3 && !onRoof, "no basement spaces projected into the Qanat courtyards");
  need(A.cars >= 250, "parked population kept (>= 250)");
  need(west201 >= 8, "Street 201 west line populated (>= 8)");
  need(A.off5 == 0, "every wheel on its visible surface (+-5 cm)");
  need((A.floating + A.buried) * 1000 <= A.cars, "at most 0.1% of cars a tyre 2-5 cm off its surface");
  need(A.kerbStraddle == 0, "no car straddles a kerb");
  need(A.onFootway == 0, "no street car on the kerb or pavement band");
  need(A.inGreen == 0, "no car body over a lawn, garden or bed");
  need(A.onPath == 0, "no car across a mapped footpath");
  need(A.overhang == 0, "bay cars stay inside their bay outline (0.3 m)");
  need(A.touching == 0, "parked bodies keep 0.18 m apart");
  need(Q.noseIn > 0 && Q.tailIn > 0, "Qanat lot mixes nose-in and tail-in");
  int arrivals = 0, vans = 0;
  for (const auto& car : pk) {
    const auto& p = car.pose.p;
    if (p.z < -803 || p.z > -772 || std::fabs(p.x + 395.2f + (p.z + 772.f) * .331f) > 1.5f) continue;
    ++arrivals;
    vans += car.style == 2 && std::sin(car.pose.yaw) < 0;
  }
  need(arrivals >= 8 && vans >= 1, "Street 201 arrivals include a van backed up to the hedge");
#endif
  std::printf(fail ? "bays: %d failures\n" : "bays: ok\n", fail);
  return fail ? 1 : 0;
}
