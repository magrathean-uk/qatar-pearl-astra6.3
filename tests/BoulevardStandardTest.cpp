// Pearl Boulevard west slip standard: the dedicated pale grey fluted post on the six surveyed slip stations.
// See docs/BoulevardLamps.md. Lane: test (Linux), tests/check-boulevardstandard.sh.
#include "BoulevardLamps.hpp"
#include "BoulevardStandard.hpp"
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "NightLights.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <vector>
using namespace pearl;
namespace bl = pearl::boulevardlamps;
namespace bs = pearl::boulevardstandard;

static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { ++failures; std::printf("FAIL %s:%d %s: ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct Box { Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
  void add(Vec3 p) { lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)}; hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)}; }
  Vec3 c() const { return (lo + hi) * .5f; } Vec3 d() const { return hi - lo; } };
static Box bounds(const Mesh& m, int mat = -1) { Box b; for (const Vertex& v : m.v) if (mat < 0 || v.mat == uint32_t(mat)) b.add(v.p); return b; }
static bool same(const Mesh& a, const Mesh& b) { return a.v.size() == b.v.size() && a.i == b.i; }
static size_t bytes(const Scene& s) { size_t n = 0; for (const Mesh& m : s.meshes) n += bs::bytes(m); return n; }
static float lum(Color c) { return .2126f * c.x + .7152f * c.y + .0722f * c.z; }
static Vec3 world(const Instance& o, Vec3 v) {
  const float c = std::cos(o.yaw), s = std::sin(o.yaw), x = v.x * o.scale.x, y = v.y * o.scale.y, z = v.z * o.scale.z;
  return {o.p.x + x * c - z * s, o.p.y + y, o.p.z + x * s + z * c};
}
// Post profile: the outer radius of each ring of the post (not the arm, its bar, the pendant or the lens), by height.
static std::vector<std::pair<float, float>> profile(const Mesh& m) {
  std::map<long, float> rings;
  for (const Vertex& v : m.v) {
    if (v.mat != Paint || v.p.x < -.25f || (v.c.x == bs::kIron.x && v.c.y == bs::kIron.y)) continue;
    float& r = rings[std::lround(v.p.y * 1e4f)]; r = std::max(r, std::hypot(v.p.x, v.p.z));
  }
  std::vector<std::pair<float, float>> p; for (auto [y, r] : rings) p.push_back({float(y) * 1e-4f, r}); return p;
}
static float radiusAt(const std::vector<std::pair<float, float>>& p, float y) {
  for (size_t i = 1; i < p.size(); ++i) if (p[i].first >= y) {
    const float t = (y - p[i - 1].first) / std::max(1e-6f, p[i].first - p[i - 1].first); return p[i - 1].second + t * (p[i].second - p[i - 1].second);
  }
  return 0;
}
// Rolled collars: rings standing more than 2 mm proud of the nearest clearly different ring on both sides; a flat
// band of such rings counts once.
static int collars(const std::vector<std::pair<float, float>>& p, float y0, float y1) {
  int n = 0; bool prev = false;
  for (size_t i = 0; i < p.size(); ++i) {
    bool peak = false;
    if (p[i].first >= y0 && p[i].first <= y1) {
      auto side = [&](int step) { for (long j = long(i) + step; j >= 0 && j < long(p.size()); j += step)
                                    if (std::fabs(p[j].second - p[i].second) > .002f) return p[j].second < p[i].second;
                                  return false; };
      peak = side(-1) && side(1);
    }
    if (peak && !prev) ++n;
    prev = peak;
  }
  return n;
}

int main(int argc, char** argv) {
  // ---- the two meshes
  static_assert(bl::kKind == bs::kKind && bs::kKind == 6);
  const Mesh m0 = landscape::makeLantern(bl::kKind, 0), m1 = landscape::makeLantern(bl::kKind, 1);
  const Mesh k0 = landscape::makeLantern(3, 0);   // the kit swan-neck the slip used before: same top, pendant and reach
  CHECK(same(m0, bs::make(0)) && same(m1, bs::make(1)), "makeLantern(kKind) is the slip standard");
  for (int l = 0; l < 2; ++l) { const std::string e = Geo::validate(l ? m1 : m0); CHECK(e.empty(), "lod %d: %s", l, e.c_str()); }
  const size_t b0 = bs::bytes(m0), b1 = bs::bytes(m1);
  CHECK(b0 + b1 < bs::kMaxBytes && b1 * 4 < b0, "bytes %zu + %zu", b0, b1);
  for (const Mesh* m : {&m0, &m1}) for (const Vertex& v : m->v)
    if (v.mat != Paint && v.mat != Lamp) { CHECK(false, "material %u", v.mat); break; }
  const Box a0 = bounds(m0), a1 = bounds(m1), ak = bounds(k0), l0 = bounds(m0, Lamp), l1 = bounds(m1, Lamp), lk = bounds(k0, Lamp);
  CHECK(std::fabs(a0.hi.y - ak.hi.y) < .05f && std::fabs(a1.hi.y - a0.hi.y) < .01f && a0.lo.y < -.04f && a1.lo.y < -.04f,
        "top %.3f/%.3f (kit %.3f), foot %.3f", a0.hi.y, a1.hi.y, ak.hi.y, a0.lo.y);
  CHECK(std::fabs(l0.c().x - lk.c().x) < .02f && std::fabs(l0.c().y - lk.c().y) < .05f && std::fabs(l0.c().z) < 1e-3f &&
        std::fabs(l1.c().x - l0.c().x) < .01f && std::fabs(l1.c().y - l0.c().y) < .01f,
        "lens %.3f %.3f / far %.3f %.3f (kit pendant %.3f %.3f)", l0.c().x, l0.c().y, l1.c().x, l1.c().y, lk.c().x, lk.c().y);
  // The night pass's head test: a compact warm white lens.
  for (const Box* b : {&l0, &l1})
    CHECK(b->d().y >= .08f && b->d().y <= .28f && b->d().x >= .08f && std::min(b->d().x, b->d().z) <= .55f, "lens %.3f x %.3f", b->d().x, b->d().y);
  // No banner brackets: nothing reaches local +x beyond the plinth, and above the foot nothing beyond the shaft.
  float plusX = 0, upperPlusX = 0;
  for (const Vertex& v : m0.v) { plusX = std::max(plusX, v.p.x); if (v.p.y > 1.6f) upperPlusX = std::max(upperPlusX, v.p.x); }
  CHECK(plusX <= .206f && upperPlusX < .07f && a0.hi.z < .25f && a0.lo.z > -.25f, "+x reach %.3f, above 1.6 m %.3f", plusX, upperPlusX);
  // Finish: pale painted grey, the base a touch deeper, a dark canopy, warm white lens. No near-black iron.
  float paleMin = 1, lensMin = 1;
  for (const Vertex& v : m0.v) {
    if (v.mat == Lamp) lensMin = std::min({lensMin, v.c.x, v.c.y});
    else if (v.p.y < 7.0f) paleMin = std::min(paleMin, lum(v.c));
  }
  CHECK(paleMin > .5f && lensMin > .9f && bs::kLens.z < bs::kLens.y && bs::kLens.y < bs::kLens.x, "post %.2f lens %.2f", paleMin, lensMin);
  // Fluted base: eight ridges with grooves at 0.86 of the radius between the foot and top collars.
  int ridges = 0, grooves = 0;
  for (const Vertex& v : m0.v) if (std::fabs(v.p.y - .90f) < 1e-4f) { const float r = std::hypot(v.p.x, v.p.z); ridges += r > .118f; grooves += r < .104f && r > .1f; }
  CHECK(ridges == 8 && grooves == 8, "flutes %d ridges %d grooves", ridges, grooves);
  // Collars: plinth roll and two foot collars, three top collars, knob and two clamps; slender tapered shaft.
  const auto prof = profile(m0);
  const int foot = collars(prof, .30f, .50f), top = collars(prof, 1.27f, 1.53f), upper = collars(prof, 7.0f, 8.02f);
  const float rBase = radiusAt(prof, .2f), rLow = radiusAt(prof, 2.f), rHigh = radiusAt(prof, 6.5f);
  CHECK(foot >= 2 && top >= 3 && upper >= 3, "collars foot %d top %d upper %d", foot, top, upper);
  CHECK(rBase > .2f && rBase * bl::kScale < bl::kFoot && rLow > .055f && rLow < .07f && rHigh < rLow && rHigh > .045f,
        "radius base %.3f shaft %.3f..%.3f", rBase, rLow, rHigh);
  // Arm: one arch to local -x with its scrolls, crown below the spike, real thickness.
  float crown = 0, armZ = 0;
  for (const Vertex& v : m0.v) if (v.p.x < -.2f && v.mat == Paint && v.p.y > 8.1f) { crown = std::max(crown, v.p.y); armZ = std::max(armZ, v.p.z); }
  CHECK(crown > 8.4f && crown < 8.6f && armZ > .02f && a0.lo.x < -1.45f && a0.lo.x > -1.55f, "arm crown %.2f half-thickness %.3f span %.2f", crown, armZ, a0.lo.x);

  // ---- the world. G: the garden's control (slip maxspeed 60) keeps the lamps and drops the garden. D: G with the slip
  // width written "3.40", which every layer parses as 3.4 but the lamp registration rejects, so D differs only by them.
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  MapData G = map; for (Way& w : G.ways) if (w.id == boulevardgarden::kSlip) w.tags["maxspeed"] = "60";
  MapData D = G; for (Way& w : D.ways) if (w.id == boulevardgarden::kSlip) w.tags["pearl:width"] = "3.40";
  CHECK(bl::present(map) && bl::present(G) && !bl::present(D), "registration");
  Scene sa, sd; buildLandscape(sd, D); const LandscapeStats st_d = landscapeStats();
  buildLandscape(sa, G); const LandscapeStats st_a = landscapeStats();
  CHECK(sa.meshes.size() == sd.meshes.size(), "meshes %zu vs %zu", sa.meshes.size(), sd.meshes.size());
  CHECK(sa.meshes.size() == sd.meshes.size() && bytes(sa) == bytes(sd) && st_a.meshBytes == st_d.meshBytes, "mesh data differs from the control");
  size_t commonIds = 0;
  for (size_t i = 0; i < std::min(sa.meshes.size(), sd.meshes.size()); ++i) commonIds += same(sa.meshes[i], sd.meshes[i]);
  CHECK(commonIds == sa.meshes.size(), "%zu of %zu mesh ids match", commonIds, sa.meshes.size());
  auto uses = [](const Scene& s, const Mesh& m) { std::map<uint32_t, int> n; for (const auto& o : s.objects) if (same(s.meshes[o.mesh], m)) ++n[o.nearD == 0]; return n; };
  auto ua = uses(sa, m0), ud = uses(sd, m0), fa = uses(sa, m1), ka = uses(sa, k0), kd = uses(sd, k0), fd = uses(sd, m1);
  CHECK(ua[1] == int(bl::kCount) && ua[0] == 0 && fa[0] == int(bl::kCount) && ud[1] == 0 && fd[0] == 0,
        "standard near %d far %d (control %d)", ua[1], fa[0], ud[1]);
  CHECK(ka[1] == kd[1] && ka[0] == kd[0], "other swan-necks changed: %d/%d vs %d/%d", ka[1], ka[0], kd[1], kd[0]);
  CHECK(st_a.lamps == st_d.lamps + bl::kCount && st_a.instances == st_d.instances + 2 * bl::kCount, "lamps %zu/%zu", st_a.lamps, st_d.lamps);
  // The layer budget is held on the real map (below); the garden control keeps the generic divider planting.
  { Scene real; buildLandscape(real, map); const LandscapeStats& s = landscapeStats();
    CHECK(s.meshBytes < 35u * 1048576u && s.instances <= 65000, "real map layer %zu bytes %zu instances", s.meshBytes, s.instances);
    std::printf("real map layer: %zu bytes, %zu instances, %zu lamps\n", s.meshBytes, s.instances, s.lamps); }
  // Each post: near and far bands on the surveyed foot, unchanged scale; a warm night emitter at its lens.
  const auto la = render::collectNightLights(sa), ld = render::collectNightLights(sd);
  CHECK(la.emitters.size() == ld.emitters.size() + bl::kCount, "emitters %zu vs %zu", la.emitters.size(), ld.emitters.size());
  for (size_t k = 0; k < bl::kCount; ++k) {
    const Vec3 f = bl::foot(bl::kPoles[k]);
    const Instance* near = nullptr; const Instance* far = nullptr;
    for (const auto& o : sa.objects) if (std::hypot(o.p.x - f.x, o.p.z - f.z) < .01f) {
      if (same(sa.meshes[o.mesh], m0)) near = &o; else if (same(sa.meshes[o.mesh], m1)) far = &o;
    }
    CHECK(near && far, "pole %zu bands", k);
    if (!near || !far) continue;
    CHECK(near->nearD == 0 && near->farD == 95 && far->nearD == 88 && far->farD == 560 && near->scale.x == bl::kScale &&
          near->tint.x == 1 && near->tint.y == 1 && near->tint.z == 1 && std::fabs(near->p.y - f.y) < 1e-4f &&
          std::fabs(near->yaw - bl::yaw(bl::kPoles[k])) < 1e-5f, "pole %zu placement", k);
    const Vec3 lens = world(*near, l0.c());
    bool lit = false;
    for (const auto& e : la.emitters) lit |= std::hypot(e.centre.x - lens.x, e.centre.z - lens.z) < .05f && std::fabs(e.centre.y - lens.y) < .05f;
    CHECK(lit && lens.y - f.y > 9.5f && lens.y - f.y < 9.9f, "pole %zu lens %.2f m up, emitter %d", k, lens.y - f.y, int(lit));
  }
  std::printf("BoulevardStandard: lod0 %zu v %zu t %zu B, lod1 %zu v %zu t %zu B, both %zu B (limit %zu). Top %.2f m, lens %.2f m, "
              "reach %.2f m at scale %.2f. Collars foot %d top %d upper %d, flutes %d. Layer %zu B %zu instances, emitters %zu->%zu.\n",
              m0.v.size(), m0.i.size() / 3, b0, m1.v.size(), m1.i.size() / 3, b1, b0 + b1, bs::kMaxBytes, a0.hi.y * bl::kScale,
              l0.c().y * bl::kScale, -l0.c().x * bl::kScale, bl::kScale, foot, top, upper, ridges, st_a.meshBytes, st_a.instances,
              ld.emitters.size(), la.emitters.size());
  if (failures) { std::printf("%d failure(s)\n", failures); return 1; }
  std::printf("PASS\n");
  return 0;
}
