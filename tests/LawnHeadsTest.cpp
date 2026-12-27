// Street 201 east lawn by drive 771916794: no chain across a drive opening or any skipped post, the seven
// black and gold posts unchanged, five flush sprinkler heads on the real turf. Portable C++26; lane: test (Linux).
#include "LawnHeads.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include "StreetLife.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace pearl;
namespace pearl { void buildSigns(Scene&, const MapData&) {} }  // owned by the Signs worker; no-op here only
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

namespace {
bool area(Vec3 p) { return p.x > -395 && p.x < -365 && p.z > -792 && p.z < -758; }
float polyDist(const std::vector<Vec3>& w, Vec3 p) {
  float d = 1e9f;
  for (size_t i = 1; i < w.size(); i++) {
    Vec3 a = w[i - 1], b = w[i]; float l2 = (b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z);
    float t = l2 > 0 ? std::clamp(((p.x - a.x) * (b.x - a.x) + (p.z - a.z) * (b.z - a.z)) / l2, 0.f, 1.f) : 0.f;
    d = std::min(d, std::hypot(p.x - a.x - (b.x - a.x) * t, p.z - a.z - (b.z - a.z) * t));
  }
  return d;
}
// highest ground face (static, unrotated, not furniture) under (x, z)
struct Top { float y = -100; uint32_t mat = Count; };
Top ground(const Scene& sc, float x, float z) {
  Top g;
  for (const auto& o : sc.objects) {
    if (o.nearD || o.yaw || o.farD < 1000) continue;
    const Mesh& m = sc.meshes[o.mesh];
    for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
      Vec3 a = m.v[m.i[i]].p + o.p, b = m.v[m.i[i + 1]].p + o.p, c = m.v[m.i[i + 2]].p + o.p;
      if (x < std::min({a.x, b.x, c.x}) || x > std::max({a.x, b.x, c.x}) || z < std::min({a.z, b.z, c.z}) || z > std::max({a.z, b.z, c.z})) continue;
      Vec3 p{x, 0, z};
      float d = cross(b - a, c - a).y; if (std::abs(d) < 1e-12f) continue;
      float f = cross(p - a, c - a).y / d, h = cross(b - a, p - a).y / d;
      if (f < -1e-5f || h < -1e-5f || f + h > 1.00001f) continue;
      float y = a.y + f * (b.y - a.y) + h * (c.y - a.y);
      if (y > g.y) { g.y = y; g.mat = m.v[m.i[i]].mat; }
    }
  }
  return g;
}
}  // namespace

int main() {
  const MapData map = loadMap("assets/pearl.map");
  Scene life, land;
  auto st = streetlife::buildStats(life, map);
  buildTerrainStats(land, map);
  buildRoadsStats(land, map);
  RoadFootprint fp(map);
  for (auto& n : st.notes) CHECK(n.find("lawn head") == std::string::npos && n.find("771916794") == std::string::npos, "note: %s", n.c_str());

  // posts: the seven on the park edge, no new props
  std::vector<Vec3> posts;
  for (auto& p : streetlife::props()) if (p.kind == streetlife::PropKind::ChainPost && area(p.p)) posts.push_back(p.p);
  // the seven at the opening, in the DrivewayTurf frame of Street 201 (u into the garden, s up the street)
  int opening = 0;
  for (auto& w : map.ways) if (w.id == 256499053 && w.get("pearl") == "road" && w.pts.size() > 5) {
    Vec3 o = w.pts[5], north = unit(w.pts[4] - o), east{-north.z, 0, north.x};
    for (Vec3 p : posts) { float u = dot(p - o, east), s = dot(p - o, north); opening += u > 3 && u < 8 && s > -16 && s < 24; }
  }
  std::printf("chain posts %zu (opening %d), props %zu\n", posts.size(), opening, st.props);
  CHECK(posts.size() == 10, "expected 10 chain posts on the park edge, got %zu", posts.size());
  CHECK(opening == 7, "expected the 7 opening posts, got %d", opening);
  for (auto& p : streetlife::props()) for (Vec3 c : streetlife::lawnheads::kHeads)
    CHECK(std::hypot(p.p.x - c.x, p.p.z - c.z) > .2f, "prop at a sprinkler head");

  // chain: black Metal pipe in furniture chunks (farD 300)
  std::vector<const Way*> drives;
  for (auto& w : map.ways) if ((w.id == 771916793 || w.id == streetlife::lawnheads::kDrive) && w.get("pearl") == "road") drives.push_back(&w);
  CHECK(drives.size() == 2, "service drives missing");
  std::vector<Vec3> chain, heads;
  size_t headVerts = 0;
  for (auto& o : life.objects) {
    if (o.farD != 300 || o.yaw) continue;
    for (auto& v : life.meshes[o.mesh].v) {
      Vec3 p = v.p + o.p;
      if (!area(p)) continue;
      bool black = v.mat == Metal && std::abs(v.c.x - .03f) < 1e-4f && std::abs(v.c.z - .03f) < 1e-4f;
      if (black && p.y > .4f) chain.push_back(p);
      for (Vec3 c : streetlife::lawnheads::kHeads) if (std::hypot(p.x - c.x, p.z - c.z) < .06f && std::abs(p.y - c.y) < .1f) { heads.push_back(p); headVerts++; break; }
    }
  }
  float nearDrive = 1e9f; int onRoad = 0;
  for (Vec3 p : chain) {
    for (auto* d : drives) nearDrive = std::min(nearDrive, polyDist(d->pts, p));
    if (fp.onCarriageway(p.x, p.z, 0.f)) onRoad++;
  }
  std::printf("chain vertices %zu, nearest to a drive centreline %.3f m, on carriageway %d\n", chain.size(), nearDrive, onRoad);
  CHECK(!chain.empty(), "chain missing");
  CHECK(nearDrive > 2.9f, "chain over a service drive (%.3f m from centreline)", nearDrive);
  CHECK(!onRoad, "%d chain vertices over carriageway", onRoad);
  // every link spans at most one post step: consecutive posts sorted along z
  std::sort(posts.begin(), posts.end(), [](Vec3 a, Vec3 b) { return a.z < b.z; });
  int links = 0;
  for (size_t i = 0; i + 1 < posts.size(); i++) {
    Vec3 m = (posts[i] + posts[i + 1]) * .5f;
    bool hung = false;
    for (Vec3 p : chain) hung |= std::hypot(p.x - m.x, p.z - m.z) < .05f;
    float gap = std::hypot(posts[i + 1].x - posts[i].x, posts[i + 1].z - posts[i].z);
    std::printf("  post gap %zu %.3f m %s\n", i, gap, hung ? "chained" : "open");
    CHECK(!hung || gap <= streetlife::lawnheads::kMaxLink, "chain across %.3f m gap", gap);
    CHECK(hung || gap > streetlife::lawnheads::kMaxLink, "missing normal link over %.3f m", gap);
    links += hung;
  }
  CHECK(links >= 4, "only %d links", links);

  // heads
  char name = 'A';
  for (Vec3 c : streetlife::lawnheads::kHeads) {
    float top = -1, low = 1, r = 0;
    for (Vec3 p : heads) if (std::hypot(p.x - c.x, p.z - c.z) < .06f) { top = std::max(top, p.y - c.y); low = std::min(low, p.y - c.y); r = std::max(r, std::hypot(p.x - c.x, p.z - c.z)); }
    Top g = ground(land, c.x, c.z);
    std::printf("head %c (%.3f, %.3f, %.3f): tip +%.1f mm, base %.1f mm, radius %.1f mm, ground %s %.4f m, carriageway %d\n", name, c.x, c.y, c.z,
                top * 1000, low * 1000, r * 1000, g.mat == Grass ? "Grass" : "other", g.y, int(fp.onCarriageway(c.x, c.z, c.y)));
    CHECK(top >= .035f && top <= .040f, "head %c tip %.4f", name, top);
    CHECK(low < -.005f && low > -.02f, "head %c not grounded %.4f", name, low);
    CHECK(r >= .032f && r <= .044f, "head %c radius %.4f", name, r);
    CHECK(g.mat == Grass, "head %c not on grass (mat %u)", name, g.mat);
    CHECK(std::abs(g.y - c.y) < .02f, "head %c %.4f off turf %.4f", name, c.y, g.y);
    CHECK(!fp.onCarriageway(c.x, c.z, c.y), "head %c on carriageway", name);
    name++;
  }
  std::printf("head vertices %zu\n", headVerts);
  CHECK(headVerts > 5 * 60 && headVerts < 5 * 400, "head mesh size %zu", headVerts);
  std::printf(fails ? "LawnHeads: %d failures\n" : "LawnHeads: ok\n", fails);
  return fails ? 1 : 0;
}
