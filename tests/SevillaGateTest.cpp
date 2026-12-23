// Sevilla Street gate piers and UDC slab (docs/SevillaGate.md): sites on the real map, distance to the carriageway,
// registered ground, clearances to paths, plants, lamps, parked cars, street props and walkers, facing, cost and the
// negative map guards. Portable C++23; lane: test (Linux) via tests/check-sevillagate.sh.
#include "Landscape.hpp"
#include "Motion.hpp"
#include "Roads.hpp"
#include "SevillaGate.hpp"
#include "Signs.hpp"
#include "StreetLife.hpp"
#include "Terrain.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace pearl;
namespace sg = pearl::streetlife::sevillagate;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); fails++; } } while (0)

static size_t bytes(const Scene& s) { size_t b = 0; for (auto& m : s.meshes) b += m.v.size() * sizeof(Vertex) + m.i.size() * 4; return b; }
static float polyDist(const std::vector<Vec3>& p, bool closed, Vec3 q) {
  float d = 1e9f; size_t n = p.size();
  for (size_t k = 0; k + (closed ? 0 : 1) < n; k++) {
    Vec3 a = p[k], b = p[(k + 1) % n]; float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
    float t = l2 > 0 ? std::clamp(((q.x - a.x) * dx + (q.z - a.z) * dz) / l2, 0.f, 1.f) : 0.f;
    d = std::min(d, std::hypot(q.x - a.x - dx * t, q.z - a.z - dz * t));
  }
  return d;
}
struct Piece { const char* name; sg::Site s; float hx, hz, tip; };  // half extents in the local frame

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  const sg::Sites S = sg::locate(map);
  CHECK(S.ok, "anchors not found on the real map");
  if (!S.ok) return 1;
  const Piece P[3] = {{"pier west", S.pier[0], sg::kFoot, sg::kFoot, sg::kPierTip},
                      {"pier east", S.pier[1], sg::kFoot, sg::kFoot, sg::kPierTip},
                      {"udc slab", S.panel, sg::kPanelW * .5f, sg::kPanelT * .5f, sg::kPanelH}};
  RoadFootprint fp(map); TerrainField tf(map);
  if (std::getenv("SEVILLAGATE_PROBE")) for (float z = -90; z <= -84; z += 1) { std::printf("z %.0f:", z); for (float x = 230; x <= 240; x += .25f) std::printf("%c", fp.onCarriageway(x, z, 0) ? '#' : fp.onPaved(x, z, 0) ? '+' : '.'); std::printf("\n"); }
  std::vector<const Way*> paths;
  for (const Way& w : map.ways) if (w.get("pearl") == "path") paths.push_back(&w);
  // Parked cars, plants and lamps exactly as the app builds them: the landscape does not know the cars.
  Motion mo; mo.init(map);
  std::vector<Vec3> cars; for (auto& c : mo.parked()) cars.push_back(c.pose.p);
  Scene land; buildLandscape(land, map);
  const auto& solids = landscapeSolids();
  Scene sc; const auto st = streetlife::buildStats(sc, map);
  for (auto& n : st.notes) CHECK(n.find("sevilla") == std::string::npos, "note: %s", n.c_str());
  const auto& props = streetlife::props();
  const auto plan = signs::planSigns(map);

  for (const Piece& q : P) {
    Vec3 p = q.s.p, f = forward(q.s.yaw), r = right(q.s.yaw);
    float R = std::hypot(q.hx, q.hz);
    // footprint grown by 0.3 m: no carriageway, kerb, pavement or building, no water
    bool paved = false, built = false, wet = false;
    for (float a = -1; a <= 1.001f; a += .25f) for (float b = -1; b <= 1.001f; b += .25f) {
      Vec3 c = p + r * (a * (q.hx + .3f)) - f * (b * (q.hz + .3f));
      if (fp.onPaved(c.x, c.z, 0) && !paved) std::printf("          paved sample (%.2f, %.2f) carriageway %d\n", c.x, c.z, int(fp.onCarriageway(c.x, c.z, 0)));
      paved |= fp.onPaved(c.x, c.z, 0); built |= streetlife::inBuilding(c.x, c.z); wet |= tf.water(c.x, c.z);
    }
    float asphalt = 99;
    for (float d = 0; d < 20 && asphalt > 90; d += .05f)
      for (int k = 0; k < 72; k++) { float a = k * 0.0872665f; if (fp.onCarriageway(p.x + d * std::cos(a), p.z + d * std::sin(a), 0)) { asphalt = d; break; } }
    Ground gk = tf.kind(p.x, p.z); float gy = tf.height(p.x, p.z);
    float path = 99; for (auto* w : paths) { float wd = std::atof(w->get("pearl:width").c_str()); path = std::min(path, polyDist(w->pts, w->closed, p) - (wd > 0 ? wd : 2.f) * .5f); }
    float solid = 99; const char* solidKind = "-";
    for (auto& s : solids) { float d = std::hypot(s.p.x - p.x, s.p.z - p.z) - s.radius; if (d < solid) { solid = d; solidKind = s.kind == LandscapeSolidKind::Lamp ? "lamp" : s.kind == LandscapeSolidKind::Bench ? "bench" : "trunk"; } }
    float car = 99; for (Vec3 c : cars) car = std::min(car, std::hypot(c.x - p.x, c.z - p.z));
    float prop = 99; for (auto& pr : props) prop = std::min(prop, std::hypot(pr.p.x - p.x, pr.p.z - p.z));
    float sign = 99; for (auto& s : plan) sign = std::min(sign, std::hypot(s.p.x - p.x, s.p.z - p.z));
    float walker = 99;
    for (float t = 0; t < 900; t += 1.5f) for (auto& b : streetlife::people(t)) walker = std::min(walker, std::hypot(b.pelvis.x - p.x, b.pelvis.z - p.z));
    std::printf("%-9s x %.2f z %.2f y %+.3f yaw %+.4f | asphalt %.2f m, ground %d at %+.3f, path edge %.2f, solid %.2f (%s), car %.2f, prop %.2f, sign %.2f, walker %.2f\n",
                q.name, p.x, p.z, p.y, q.s.yaw, asphalt, int(gk), gy, path, solid, solidKind, car, prop, sign, walker);
    CHECK(!paved, "%s footprint touches carriageway, kerb or pavement", q.name);
    CHECK(!built, "%s inside a building", q.name);
    CHECK(!wet, "%s over water", q.name);
    CHECK(asphalt - R >= 1.5f, "%s %.2f m from asphalt", q.name, asphalt - R);
    CHECK(gk == Ground::Grass || gk == Ground::Land || gk == Ground::Paved, "%s on ground kind %d", q.name, int(gk));
    CHECK(std::fabs(gy - p.y) < .02f, "%s registered ground %.3f vs terrain %.3f", q.name, p.y, gy);
    CHECK(path - R >= .4f, "%s %.2f m from a footpath edge", q.name, path - R);
    CHECK(solid - R >= .5f, "%s %.2f m from a %s", q.name, solid - R, solidKind);
    CHECK(car - R >= 2.5f, "%s %.2f m from a parked car centre", q.name, car);
    CHECK(prop - R >= .8f, "%s %.2f m from a street prop", q.name, prop);
    CHECK(sign - R >= 1.f, "%s %.2f m from a sign", q.name, sign);
    CHECK(walker - R >= .4f, "%s %.2f m from a walker", q.name, walker);
    // geometry: valid, inside its footprint, tip at the measured height, nothing below the sink
    Geo g; if (q.tip == sg::kPanelH) sg::panel(g, q.s); else sg::pier(g, q.s);
    std::string bad = Geo::validate(g.m); CHECK(bad.empty(), "%s mesh: %s", q.name, bad.c_str());
    Vec3 lo, hi; Geo::bounds(g.m, lo, hi); float far = 0;
    for (auto& v : g.m.v) far = std::max(far, std::hypot(v.p.x - p.x, v.p.z - p.z));
    std::printf("          %zu vertices %zu triangles, tip %.3f above ground, reach %.2f m\n", g.m.v.size(), g.m.i.size() / 3, hi.y - p.y, far);
    CHECK(std::fabs(hi.y - p.y - q.tip) < .01f, "%s tip %.3f", q.name, hi.y - p.y);
    CHECK(lo.y >= p.y - sg::kSink - .001f, "%s reaches %.3f below ground", q.name, p.y - lo.y);
    CHECK(far <= R + .01f, "%s reaches %.2f m", q.name, far);
  }
  // facing: plaques face out of the mouth towards the boulevard, the slab faces eastbound drivers
  Vec3 out = unit(sg::kMouthNodes[2] - sg::kMouthNodes[1]), drive = unit(sg::kBlvdNodes[1] - sg::kBlvdNodes[0]);
  CHECK(dot(forward(S.pier[0].yaw), out) > .999f && S.pier[0].yaw == S.pier[1].yaw, "piers not along the mouth");
  CHECK(dot(forward(S.panel.yaw), drive) < -.999f, "slab does not face approaching drivers");
  float span = std::hypot(S.pier[1].p.x - S.pier[0].p.x, S.pier[1].p.z - S.pier[0].p.z);
  Vec3 mid = (S.pier[0].p + S.pier[1].p) * .5f;
  std::printf("piers %.2f m apart, centre (%.2f, %.2f)\n", span, mid.x, mid.z);
  CHECK(std::fabs(span - sg::kWest - sg::kEast) < .01f, "span %.2f", span);

  // cost and negative guards: anchors moved or removed, nothing is built and the note says so
  auto variant = [&](auto mutate, const char* what) {
    MapData m = map; mutate(m);
    CHECK(!sg::locate(m).ok, "guard %s still locates", what);
    Scene s2; auto st2 = streetlife::buildStats(s2, m);
    bool noted = std::any_of(st2.notes.begin(), st2.notes.end(), [](auto& n) { return n.find("sevilla gate") != std::string::npos; });
    CHECK(noted, "guard %s: no note", what);
    return bytes(s2);
  };
  auto find = [](MapData& m, int64_t id) -> Way* { for (auto& w : m.ways) if (w.id == id) return &w; return nullptr; };
  size_t base = variant([&](MapData& m) { find(m, sg::kMouth)->pts[1].x += 1.f; }, "mouth node moved");
  variant([&](MapData& m) { find(m, sg::kPlot)->tags["pearl"] = "area"; }, "building retagged");
  variant([&](MapData& m) { m.ways.erase(m.ways.begin() + (find(m, sg::kPlot) - m.ways.data())); }, "building removed");
  variant([&](MapData& m) { find(m, sg::kBoulevard)->pts[2].z += .5f; }, "boulevard node moved");
  variant([&](MapData& m) { find(m, sg::kMouth)->tags["name:en"] = "Seville Street"; }, "mouth renamed");
  long cost = long(bytes(sc)) - long(base);
  std::printf("geometry cost %ld B (%.1f KiB), streetlife meshes %zu objects %zu\n", cost, cost / 1024., sc.meshes.size(), sc.objects.size());
  CHECK(cost > 0 && cost < 150 * 1024, "cost %ld B", cost);
  Scene sc2; streetlife::buildStats(sc2, map);
  CHECK(bytes(sc2) == bytes(sc) && sc2.objects.size() == sc.objects.size(), "build not deterministic");
  std::printf(fails ? "sevillagate: %d FAILED\n" : "sevillagate: ok\n", fails);
  return fails ? 1 : 0;
}
