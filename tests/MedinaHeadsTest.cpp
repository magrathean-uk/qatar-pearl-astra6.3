// Street 181 crossroads heads: registration, fixture clearances, facing, lens aspects by phase and negative controls.
// Build: tests/check-medinaheads.sh. Run from the repo root with assets/pearl.map.
#include "Geo.hpp"
#include "Map.hpp"
#include "MedinaHeads.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#if __has_include("MedinaCycle.hpp")
#include "MedinaCycle.hpp"
#define HAVE_CYCLE 1
#endif
#include <cstdio>
#include <map>
#include <set>
#include <string>
using namespace pearl;
namespace mh = pearl::medinaheads;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static Vec3 toWorld(const Instance& in, Vec3 p) {
  float c = std::cos(in.yaw), s = std::sin(in.yaw);
  return in.p + Vec3{p.x * c - p.z * s, p.y, p.x * s + p.z * c};
}
static bool onRoad(const RoadFootprint& fp, Vec3 p) { return fp.onCarriageway(p.x, p.z, 0); }
static float clearance(const RoadFootprint& fp, Vec3 p) {
  for (float r = 0; r < 3.f; r += .05f)
    for (int a = 0; a < 36; a++) { float t = a * 6.2831853f / 36; if (onRoad(fp, p + Vec3{r * std::cos(t), 0, r * std::sin(t)})) return r; }
  return 3.f;
}
static std::set<std::string> others(const std::vector<signs::Placement>& plan) {
  std::set<std::string> s; char b[160];
  for (const auto& p : plan) {
    if (mh::owns(std::string_view(p.key)) || mh::owns(p.node)) continue;
    std::snprintf(b, sizeof b, "%s %.3f %.3f %.3f %.4f %lld", p.key.c_str(), p.p.x, p.p.y, p.p.z, p.yaw, (long long)p.node);
    s.insert(b);
  }
  return s;
}
static Way* findWay(MapData& m, int64_t id, bool node) {
  for (Way& w : m.ways) if (w.id == id && (node ? w.pts.size() == 1 : w.get("pearl") == "road")) return &w;
  return nullptr;
}
// Lamp vertices of a head mesh: count and the lit lens index (-1 none, -2 several).
static int litLens(const Mesh& m, bool big, Color& col) {
  int lens = -1; size_t n = 0;
  for (const Vertex& v : m.v) if (v.mat == Lamp) {
    n++; col = v.c;
    int i = -2;
    for (int k = 0; k < 3; k++) if (std::abs(v.p.y - mh::detail::lensY(big, k)) < (big ? .16f : .11f)) i = k;
    if (lens == -1) lens = i; else if (lens != i) lens = -2;
  }
  return n ? lens : -1;
}

int main(int argc, char** argv) {
  const char* path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData map = loadMap(path);
  CHECK(!map.ways.empty(), "cannot load %s", path);
  CHECK(mh::site(map), "real map must register the crossroads");
  RoadFootprint fp(map);

  // --- Signs plan: nine fixtures, generic heads gone only for the seven owned nodes
  auto plan = signs::planSigns(map);
  std::vector<const signs::Placement*> mine;
  for (const auto& p : plan) {
    if (mh::owns(std::string_view(p.key))) mine.push_back(&p);
    CHECK(!(mh::owns(p.node) && p.key.rfind("signal_", 0) == 0), "stale generic head %s at node %lld", p.key.c_str(), (long long)p.node);
  }
  CHECK(mine.size() == mh::fixtures.size(), "fixtures in plan %zu", mine.size());
  std::set<std::string> keys; for (auto* p : mine) keys.insert(p->key);
  CHECK(keys.size() == mine.size(), "fixture keys must be unique");
  const auto obs = signs::obstacles(plan);
  for (const auto* p : mine) {
    const mh::Fixture* f = mh::fixture(p->key);
    CHECK(f && length(p->p - mh::world(f->u, f->v, mh::kBaseY)) < 1e-4f && p->yaw == 0.f, "%s moved", p->key.c_str());
    float c = clearance(fp, p->p);
    std::printf("%s u %.2f v %.2f clearance %.2f m\n", p->key.c_str(), f->u, f->v, c);
    CHECK(c >= (f->mast ? .9f : .75f), "%s base only %.2f m from a carriageway", p->key.c_str(), c);
    CHECK(fp.onPaved(p->p.x, p->p.z, 0), "%s is not on a kerb or pavement", p->key.c_str());
    int own = 0;
    for (const auto& o : obs) {
      float gap = std::hypot(o.p.x - p->p.x, o.p.z - p->p.z);
      if (o.key == p->key) { own++; CHECK(gap < 1e-4f && o.radius == mh::radius(p->key) && o.height >= 3.5f, "%s fixture", p->key.c_str()); }
      else CHECK(gap > o.radius + mh::radius(p->key) + .3f, "%s within %.2f m of %s", p->key.c_str(), gap, o.key.c_str());
    }
    CHECK(own == 1, "%s has %d fixtures", p->key.c_str(), own);
    // Static mast: nothing over a carriageway below 5.6 m
    Mesh m = mh::mastMesh(p->key);
    CHECK(Geo::validate(m).empty() && m.i.size() / 3 < 1400, "%s mesh %s (%zu tris)", p->key.c_str(), Geo::validate(m).c_str(), m.i.size() / 3);
    for (const Vertex& v : m.v) {
      Vec3 w = p->p + v.p;
      if (onRoad(fp, w) && w.y < 5.6f) { CHECK(false, "%s vertex over the road at %.2f m", p->key.c_str(), w.y); break; }
    }
  }

  // --- Heads: meshes, placement, facing
  Scene scene; mh::Meshes meshes = mh::build(scene, map);
  CHECK(meshes.ready && scene.meshes.size() == 8, "head meshes %zu", scene.meshes.size());
  for (int big = 0; big < 2; big++) for (int a = 0; a < 4; a++) {
    const Mesh& m = scene.meshes[meshes.id[big][a]];
    Color col; int lens = litLens(m, big, col);
    CHECK(Geo::validate(m).empty() && m.i.size() / 3 < 600, "head mesh %d %d", big, a);
    CHECK(lens == (a == 3 ? -1 : a), "head %d aspect %d lights lens %d", big, a, lens);
    for (const Vertex& v : m.v) {
      if (v.mat == Lamp) CHECK(v.n.z > .99f && v.p.z > 0, "lens must face +z");
      else CHECK(v.mat == Sign && v.u == .5f && v.v == .5f, "matt housing or inactive lens sampled a printed panel");
    }
  }
  std::vector<Instance> dyn; mh::draw(dyn, meshes, mh::Aspect::Green, mh::Aspect::Red);
  CHECK(dyn.size() == mh::headCount() && dyn.size() == 17, "instances %zu", dyn.size());
  std::map<int, int> perDir;
  const Vec3 eyes[4] = {mh::world(-32, .5f, 1.6f), mh::world(36, -15.5f, 1.6f), mh::world(7, 32, 1.6f), mh::world(-1, -42, 1.6f)};
  size_t k = 0;
  mh::eachHead([&](const mh::Head& h) {
    const Instance& in = dyn[k++];
    const mh::Fixture& f = mh::fixtures[h.fixture];
    Vec3 n = -forward(in.yaw), t = mh::travel(h.faces);
    CHECK(dot(n, -t) > .9999f, "head yaw does not face its traffic");
    Vec3 axis = mh::world(f.u, h.big ? h.v : f.v, 0), c{in.p.x, 0, in.p.z};
    float off = dot(c - axis, -t);
    CHECK(std::abs(off - (h.big ? mh::kArmFront : mh::kPoleFront)) < .02f && length(c - axis - (-t) * off) < .02f, "head off its mount");
    if (h.big) CHECK(std::abs(mh::localU(axis) - f.u) < .01f && (h.v - f.v) * (f.armTip - f.v) > 0 && std::abs(h.v - f.v) < std::abs(f.armTip - f.v), "overhead head beyond its arm");
    Vec3 e = eyes[int(h.faces)] - in.p; e.y = 0; e = unit(e);
    float ang = std::acos(std::clamp(dot(e, n), -1.f, 1.f)) * 57.2958f;
    CHECK(ang < 40.f, "head on %s turned %.0f deg from its approach", f.key.data(), ang);
    perDir[int(h.faces)]++;
    const Mesh& m = scene.meshes[in.mesh];
    float lowest = 1e9f; bool over = false;
    for (const Vertex& v : m.v) { Vec3 w = toWorld(in, v.p); lowest = std::min(lowest, w.y); if (onRoad(fp, w)) over = true; }
    if (h.big) CHECK(over && lowest > 6.2f, "overhead head lowest %.2f m, over road %d", lowest, over);
    else CHECK(!over, "pole head on %s overhangs a carriageway", f.key.data());
  });
  CHECK(perDir[0] >= 4 && perDir[1] >= 4 && perDir[2] >= 3 && perDir[3] >= 3, "heads per approach E%d W%d N%d S%d", perDir[0], perDir[1], perDir[2], perDir[3]);

  // --- Aspects: each group shows its own aspect on every head and only that lens
  auto verify = [&](mh::Aspect U, mh::Aspect V, const char* tag) {
    std::vector<Instance> d; mh::draw(d, meshes, U, V);
    size_t i = 0;
    mh::eachHead([&](const mh::Head& h) {
      mh::Aspect want = mh::groupOf(h.faces) == mh::Group::Boulevard ? U : V;
      Color col; int lens = litLens(scene.meshes[d[i++].mesh], h.big, col);
      CHECK(lens == (want == mh::Aspect::Dark ? -1 : int(want)), "%s head lights %d", tag, lens);
    });
  };
  for (int a = 0; a < 4; a++) for (int b = 0; b < 4; b++) verify(mh::Aspect(a), mh::Aspect(b), "combo");
#ifdef HAVE_CYCLE
  {
    CHECK(medinacycle::present(map) == mh::site(map), "controller and heads disagree on the site");
    auto as = [](medinacycle::Lamp l) { return l == medinacycle::Lamp::Red ? mh::Aspect::Red : l == medinacycle::Lamp::Amber ? mh::Aspect::Amber : mh::Aspect::Green; };
    int changes = 0; mh::Aspect lastU = mh::Aspect::Dark;
    for (int i = 0; i < 2000; i++) {
      float t = i * .05f;
      mh::Aspect U = as(medinacycle::lamp(true, t)), V = as(medinacycle::lamp(false, t));
      CHECK(U == mh::Aspect::Red || V == mh::Aspect::Red, "both groups released at %.2f s", t);
      if (U != lastU) changes++;
      lastU = U;
      if (i % 20 == 0) verify(U, V, "cycle");
    }
    CHECK(changes >= 6, "boulevard aspect changed %d times in 100 s", changes);
    std::printf("cycle header: %d boulevard changes in 100 s\n", changes);
  }
#else
  std::printf("MedinaCycle.hpp not available: phase checks against the controller skipped\n");
#endif

  // --- Negative controls: moved or missing control data disables the site, every other placement unchanged
  const auto base = others(plan);
  auto disabled = [&](MapData m, const char* why) {
    CHECK(!mh::site(m), "%s should disable the site", why);
    auto p2 = signs::planSigns(m);
    size_t medina = 0, generic = 0;
    for (const auto& p : p2) { medina += mh::owns(std::string_view(p.key)); generic += mh::owns(p.node) && p.key.rfind("signal_", 0) == 0; }
    CHECK(medina == 0 && generic >= 4, "%s: medina %zu generic %zu", why, medina, generic);
    CHECK(others(p2) == base, "%s changed other placements", why);
    Scene s2; auto m2 = mh::build(s2, m); std::vector<Instance> d; mh::draw(d, m2, mh::Aspect::Green, mh::Aspect::Green);
    CHECK(!m2.ready && s2.meshes.empty() && d.empty(), "%s still draws heads", why);
  };
  { MapData m = map; Way* w = findWay(m, 9568795997, true); if (w) w->pts[0].x += 1.5f; disabled(m, "moved signal"); }
  { MapData m = map; std::erase_if(m.ways, [](const Way& w) { return w.id == 9568795994; }); disabled(m, "missing signal"); }
  { MapData m = map; Way* w = findWay(m, 1299946895, false); if (w) w->tags["lanes"] = "3"; disabled(m, "changed lanes"); }
  { MapData m = map; Way* w = findWay(m, 9568796000, true); if (w) w->tags["highway"] = "crossing"; disabled(m, "retagged signal"); }

  std::printf("%d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
