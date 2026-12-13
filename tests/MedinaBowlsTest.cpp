// Medina Centrale bowl trees: site guard, placement, burial, clearance and
// budget on the real map (docs/MedinaBowls.md). Portable; Linux test lane.
#include "MedinaBowls.hpp"
#include "Landscape.hpp"
#include "MedinaLife.hpp"
#include "Roads.hpp"
#include "World.hpp"
#include <cstdio>
#include <cstring>
#include <map>
#include <unordered_map>

using namespace pearl;
namespace mb = pearl::medina_bowls;
namespace pl = pearl::medina_planters;
namespace sp = pearl::medina_splash;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FAIL: " __VA_ARGS__); std::printf("\n"); } } while (0)

constexpr float docXZ[6][2] = {{108.6091f,199.9152f},{114.3417f,200.9827f},{123.1879f,202.6541f},
                               {128.2589f,203.6019f},{117.3395f,179.6252f},{131.4596f,182.1439f}};
const char* name[6] = {"SW gallery","SW walk","SE walk","SE gallery","north-west","north-east"};

struct Tri { Vec3 a, b, c; const char* what; };
static Vec3 closest(Vec3 p, Vec3 a, Vec3 b, Vec3 c) {   // Ericson, Real-Time Collision Detection 5.1.5
  Vec3 ab = b - a, ac = c - a, ap = p - a;
  float d1 = dot(ab, ap), d2 = dot(ac, ap); if (d1 <= 0 && d2 <= 0) return a;
  Vec3 bp = p - b; float d3 = dot(ab, bp), d4 = dot(ac, bp); if (d3 >= 0 && d4 <= d3) return b;
  float vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) return a + ab * (d1 / (d1 - d3));
  Vec3 cp = p - c; float d5 = dot(ab, cp), d6 = dot(ac, cp); if (d6 >= 0 && d5 <= d6) return c;
  float vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) return a + ac * (d2 / (d2 - d6));
  float va = d3 * d6 - d5 * d4; if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
  float den = 1 / (va + vb + vc); return a + ab * (vb * den) + ac * (vc * den);
}
struct Grid {   // 1 m xz buckets over the court
  static constexpr float x0 = 90, z0 = 160; static constexpr int N = 80;
  std::vector<Tri> tris; std::vector<std::vector<int>> cell = std::vector<std::vector<int>>(N * N);
  void add(const Tri& t) {
    float lx = std::min({t.a.x, t.b.x, t.c.x}), hx = std::max({t.a.x, t.b.x, t.c.x});
    float lz = std::min({t.a.z, t.b.z, t.c.z}), hz = std::max({t.a.z, t.b.z, t.c.z});
    if (hx < x0 || hz < z0 || lx > x0 + N || lz > z0 + N) return;
    if (std::max({t.a.y, t.b.y, t.c.y}) < 1.2f) return;   // ground, pad, cap and bed bodies stay under the crowns
    tris.push_back(t);
    for (int z = std::max(0, int(lz - z0)); z <= std::min(N - 1, int(hz - z0)); ++z)
      for (int x = std::max(0, int(lx - x0)); x <= std::min(N - 1, int(hx - x0)); ++x) cell[size_t(z * N + x)].push_back(int(tris.size() - 1));
  }
  float nearest(Vec3 p, float r, const char** what) const {
    float best = r;
    for (int z = int(p.z - z0 - r); z <= int(p.z - z0 + r); ++z) for (int x = int(p.x - x0 - r); x <= int(p.x - x0 + r); ++x) {
      if (x < 0 || z < 0 || x >= N || z >= N) continue;
      for (int i : cell[size_t(z * N + x)]) { const Tri& t = tris[size_t(i)]; float d = length(p - closest(p, t.a, t.b, t.c)); if (d < best) { best = d; *what = t.what; } }
    }
    return best;
  }
};
static Mesh placed(const Scene& s, const Instance& o) { Geo g; g.append(s.meshes[o.mesh], o.p, o.yaw, o.scale, o.tint, o.pitch, o.roll); return g.m; }
static void gather(Grid& g, const Scene& s, const char* what, const std::vector<size_t>& skip = {}) {
  std::unordered_map<uint32_t, float> reach;
  for (size_t k = 0; k < s.objects.size(); ++k) {
    const Instance& o = s.objects[k];
    if (o.nearD > 0 || std::find(skip.begin(), skip.end(), k) != skip.end()) continue;
    auto it = reach.find(o.mesh);
    if (it == reach.end()) { float r = 0; for (auto& v : s.meshes[o.mesh].v) r = std::max(r, length(v.p)); it = reach.emplace(o.mesh, r).first; }
    float sc = std::max({o.scale.x, o.scale.y, o.scale.z});
    if (std::hypot(o.p.x - 120.8f, o.p.z - 190.9f) > it->second * sc + 40) continue;
    Mesh m = placed(s, o);
    for (size_t i = 0; i + 2 < m.i.size(); i += 3) g.add({m.v[m.i[i]].p, m.v[m.i[i + 1]].p, m.v[m.i[i + 2]].p, what});
  }
}
static std::vector<Vec3> bedRing(int b) {
  const auto& bed = pl::beds[b]; std::vector<Vec3> r;
  for (Vec3 q : pl::outline(bed.south)) r.push_back(Vec3{sp::centre.x, 0, sp::centre.z} + pl::rotate(bed.local(q), sp::bearing));
  return r;
}
static float ringDist(const std::vector<Vec3>& r, Vec3 p) {
  float d = 1e9f;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    Vec3 a{r[j].x, 0, r[j].z}, b{r[i].x, 0, r[i].z}, q{p.x, 0, p.z}, ab = b - a;
    float t = std::clamp(dot(q - a, ab) / std::max(1e-9f, dot(ab, ab)), 0.f, 1.f); d = std::min(d, length(q - (a + ab * t)));
  }
  return d;
}
struct Build { Scene s; LandscapeStats st; std::vector<LandscapeSolid> solids; };
static Build land(const MapData& m) { Build b; buildLandscape(b.s, m); b.st = landscapeStats(); b.solids = landscapeSolids(); return b; }
static bool same(const Instance& a, const Instance& b) { return std::memcmp(&a, &b, sizeof(Instance)) == 0; }

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  std::array<mb::Tree, 6> t{};
  CHECK(mb::bowls(map, t) == 6, "real map must register six bowls");
  for (int i = 0; i < 6; ++i) {
    CHECK(std::hypot(t[i].foot.x - docXZ[i][0], t[i].foot.z - docXZ[i][1]) < .001f, "%s bowl centre %.4f %.4f", name[i], t[i].foot.x, t[i].foot.z);
    CHECK(t[i].foot.y < pl::soil - .06f && t[i].foot.y > pl::soil - .12f, "%s foot y %.4f", name[i], t[i].foot.y);
  }

  // Guard: reshaped, missing, obstructed and synthetic sites have no bowls.
  auto none = [&](const char* what, auto mutate) { MapData m = map; mutate(m); std::array<mb::Tree, 6> x{}; CHECK(mb::bowls(m, x) == 0, "%s still registers bowls", what); };
  none("synthetic empty map", [](MapData& m) { m.ways.clear(); });
  none("missing return walk", [](MapData& m) { std::erase_if(m.ways, [](const Way& w) { return w.id == 771591897; }); });
  none("reshaped return walk", [](MapData& m) { for (Way& w : m.ways) if (w.id == 771591897) w.pts[1].x += .3f; });
  none("missing gallery roof", [](MapData& m) { for (Way& w : m.ways) if (w.get("building") == "roof" && std::hypot(w.pts[0].x - 120.8f, w.pts[0].z - 190.9f) < 40) w.tags["pearl:height"] = "6"; });
  none("moved court ring", [](MapData& m) { for (Way& w : m.ways) if (w.id == 771591893) for (auto& p : w.pts) p.z += .4f; });
  none("path through a bed", [](MapData& m) { Way w; w.id = 99; w.tags = {{"pearl","path"},{"highway","footway"}}; w.pts = {{108,0,196},{108,0,206}}; m.ways.push_back(w); });

  // Landscape: the real build against one whose court no longer registers.
  Build a = land(map), a2 = land(map);
  MapData off = map; for (Way& w : off.ways) if (w.id == 7203069785) w.tags["osm"] = "way";
  { std::array<mb::Tree, 6> x{}; CHECK(mb::bowls(off, x) == 0, "tag change must drop the site"); }
  Build b = land(off);
  CHECK(a.s.objects.size() == a2.s.objects.size() && a.s.meshes.size() == a2.s.meshes.size(), "landscape not deterministic");
  for (size_t k = 0; k < std::min(a.s.objects.size(), a2.s.objects.size()); ++k) if (!same(a.s.objects[k], a2.s.objects[k])) { CHECK(false, "instance %zu differs between builds", k); break; }
  std::vector<size_t> mine;
  for (size_t k = 0; k < a.s.objects.size(); ++k) for (auto& x : t) if (std::abs(a.s.objects[k].p.x - x.foot.x) < 1e-4f && std::abs(a.s.objects[k].p.z - x.foot.z) < 1e-4f && std::abs(a.s.objects[k].p.y - x.foot.y) < 1e-4f) mine.push_back(k);
  CHECK(mine.size() == 18, "%zu bowl instances, want 18", mine.size());
  CHECK(a.s.objects.size() == b.s.objects.size() + 18, "instances %zu vs %zu without the court", a.s.objects.size(), b.s.objects.size());
  CHECK(a.s.meshes.size() == b.s.meshes.size() && a.st.meshBytes == b.st.meshBytes && a.st.triangles == b.st.triangles, "mesh data changed: %zu vs %zu bytes", a.st.meshBytes, b.st.meshBytes);
  CHECK(a.st.trees == b.st.trees + 6 && a.solids.size() == b.solids.size() + 6, "trees %zu vs %zu, solids %zu vs %zu", a.st.trees, b.st.trees, a.solids.size(), b.solids.size());
  CHECK(a.st.instances <= 65000, "instances %zu over budget", a.st.instances);
  { size_t j = 0; bool eq = true;   // everything else is untouched and in order
    for (size_t k = 0; k < a.s.objects.size(); ++k) { if (std::find(mine.begin(), mine.end(), k) != mine.end()) continue; if (j >= b.s.objects.size() || !same(a.s.objects[k], b.s.objects[j])) { eq = false; break; } ++j; }
    CHECK(eq && j == b.s.objects.size(), "unrelated landscape instances changed"); }
  // Every bowl mesh is a shared kit tree that the generic planting also uses.
  for (size_t k : mine) {
    uint32_t mesh = a.s.objects[k].mesh; size_t users = 0;
    for (auto& o : a.s.objects) users += o.mesh == mesh;
    CHECK(users > 3, "bowl mesh %u is not shared kit stock (%zu users)", mesh, users);
  }

  // Clearance against the built court: Terrain (pad, planters, fountains),
  // the gallery pairs (roof, posts, steps, benches, pots), the restaurant
  // terraces and parasols, and the rest of the landscape.
  Scene terrain, galleries, life;
  buildTerrain(terrain, map);
  districts::galleries::Plan(map).build(galleries, [](Scene& s, std::array<Geo, 2> kit) { return districts::galleries::Pair{kit[0].finish(s), kit[1].finish(s)}; });
  { RoadFootprint fp(map); medina::build(life, map, fp); }
  Grid g; gather(g, terrain, "terrain"); gather(g, galleries, "gallery"); gather(g, life, "terrace"); gather(g, a.s, "landscape", mine);
  std::vector<const Way*> buildings, paths;
  for (const Way& w : map.ways) {
    if (w.pts.empty() || std::hypot(w.pts[0].x - 120.8f, w.pts[0].z - 190.9f) > 120) continue;
    if (w.get("pearl") == "building" && w.closed) buildings.push_back(&w);
    if (w.get("pearl") == "path") paths.push_back(&w);
  }
  std::printf("court obstacles: %zu triangles, %zu buildings, %zu paths\n", g.tris.size(), buildings.size(), paths.size());
  for (size_t n = 0; n < mine.size(); n += 3) {
    const Instance& o = a.s.objects[mine[n]];
    int i = 0; for (; i < 6; ++i) if (o.p.x == t[i].foot.x && o.p.z == t[i].foot.z) break;
    const auto& bed = pl::beds[t[i].bed]; auto ring = bedRing(t[i].bed);
    Mesh m = placed(a.s, o);
    float over = 1e9f, inner = 1e9f, lo = 1e9f, hi = -1e9f, reach = 0, collar = 0, low = 0, clear = 1e9f, walk = 1e9f, roof = 1e9f, north = -1e9f;
    const char* hit = "";
    for (const Vertex& v : m.v) {
      float r = std::hypot(v.p.x - o.p.x, v.p.z - o.p.z);
      lo = std::min(lo, v.p.y); hi = std::max(hi, v.p.y); reach = std::max(reach, r);
      if (v.p.y > pl::soil - .03f && v.p.y < pl::cap + .02f) collar = std::max(collar, r);   // what breaks the bowl surface
      if (v.p.y < pl::cap) inner = std::min(inner, pointInRing(ring, v.p.x, v.p.z) ? ringDist(ring, v.p) : -ringDist(ring, v.p));
      // Below head height the crown stays over its own bed.
      if (v.p.y < 2.4f && !pointInRing(ring, v.p.x, v.p.z)) low = std::max(low, ringDist(ring, v.p));
      if (v.p.y < 2.4f) for (const Way* w : paths) {
        float half = .5f * tagFloat(*w, "pearl:width", 2);
        for (size_t j = 1; j < w->pts.size(); ++j) {
          Vec3 a0 = w->pts[j - 1], b0 = w->pts[j], q{v.p.x, 0, v.p.z}, ab{b0.x - a0.x, 0, b0.z - a0.z}, aq{q.x - a0.x, 0, q.z - a0.z};
          float tt = std::clamp(dot(aq, ab) / std::max(1e-9f, dot(ab, ab)), 0.f, 1.f);
          walk = std::min(walk, std::hypot(q.x - a0.x - ab.x * tt, q.z - a0.z - ab.z * tt) - half);
        }
      }
      if (v.p.y > 1.8f) { const char* w = ""; float d = g.nearest(v.p, .6f, &w); if (d < clear) { clear = d; hit = w; } }
      for (const Way* w : buildings) {
        if (v.p.y < buildingMinHeight(*w) - .3f || v.p.y > buildingHeight(*w) + .3f) continue;
        float d = ringDist(w->pts, v.p); if (pointInRing(w->pts, v.p.x, v.p.z)) d = -d; roof = std::min(roof, d);
      }
      Vec3 l = pl::rotate(v.p - Vec3{sp::centre.x, 0, sp::centre.z}, -sp::bearing);
      if (!bed.south && -l.z - 11.277f > 0) { north = std::max(north, -l.z - 11.277f); over = std::min(over, v.p.y); }
    }
    const auto& spec = a.s.meshes[o.mesh];
    std::printf("%-10s v%d scale %.2f/%.2f yaw %.2f: foot y %.3f base %.3f top %.2f m, reach %.2f m, collar r %.3f, low spill %.2f m, clear %.2f m (%s), buildings %.2f m, walk %.2f m%s, buried parts %.2f m inside the wall, %zu tris\n",
                name[i], t[i].variant, o.scale.x, o.scale.y, o.yaw, o.p.y, lo, hi, reach, collar, low, clear, *hit ? hit : "-", roof, walk < 1e8f ? walk : -1,
                bed.south ? "" : (", north overhang " + std::to_string(north).substr(0, 4) + " m above " + std::to_string(over).substr(0, 4) + " m").c_str(), inner, spec.i.size() / 3);
    CHECK(inner >= .05f, "%s buried disc or roots %.2f m from the outer wall face", name[i], inner);
    if (argc > 2) {   // tuning aid: low spill and walk distance per yaw
      std::printf("  scan:");
      for (int k = 0; k < 16; ++k) {
        Instance q = o; q.yaw = sp::bearing + float(k) * 6.2831853f / 16; Mesh qm = placed(a.s, q); float sp2 = 0, ov = 0;
        for (auto& v : qm.v) {
          if (v.p.y < 2.4f && !pointInRing(ring, v.p.x, v.p.z)) sp2 = std::max(sp2, ringDist(ring, v.p));
          Vec3 l = pl::rotate(v.p - Vec3{sp::centre.x, 0, sp::centre.z}, -sp::bearing); ov = std::max(ov, -l.z - 11.277f);
        }
        std::printf(" %.2f:%.2f", float(k) * 6.2831853f / 16, bed.south ? sp2 : ov);
      }
      std::printf("\n");
    }
    CHECK(lo < pl::soil - .1f, "%s stem not buried (base %.3f)", name[i], lo);
    CHECK(collar <= .30f, "%s stem %.3f m at the soil wider than the 0.30 m bowl", name[i], collar);
    CHECK(low <= .10f, "%s low foliage %.2f m outside the bed below 2.4 m", name[i], low);
    CHECK(walk >= .3f, "%s low foliage %.2f m from a walk edge", name[i], walk);
    CHECK(clear >= .25f, "%s crown %.2f m from %s", name[i], clear, hit);
    CHECK(roof >= .25f, "%s crown %.2f m into or near a building or roof", name[i], roof);
    CHECK(hi > (bed.south ? 4.5f : 5.5f) && hi < (bed.south ? 6.2f : 7.2f), "%s height %.2f outside the court range", name[i], hi);
  }
  std::printf("budget: +18 instances (%zu total), +0 meshes, +0 bytes (%zu), trees +6\n", a.st.instances, a.st.meshBytes);
  std::printf(fails ? "medinabowls: %d failures\n" : "medinabowls: ok\n", fails);
  return fails ? 1 : 0;
}
