// Corso Venezia trees and lamps from the canal bridge to the split island. See docs/NobiliGarden.md.
#include "NobiliGarden.hpp"
#include "Landscape.hpp"
#include "World.hpp"
#include "Map.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>
using namespace pearl;
namespace ng = pearl::nobiligarden;

static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { ++failures; std::printf("FAIL %s:%d %s: ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static Vec3 world(const Instance& o, Vec3 v) {
  const float c = std::cos(o.yaw), s = std::sin(o.yaw), x = v.x * o.scale.x, y = v.y * o.scale.y, z = v.z * o.scale.z;
  return {o.p.x + x * c - z * s, o.p.y + y, o.p.z + x * s + z * c};
}
static bool hasMat(const Mesh& m, uint32_t mat) { for (const Vertex& v : m.v) if (v.mat == mat) return true; return false; }
static float top(const Mesh& m) { float t = -1e9f; for (const Vertex& v : m.v) t = std::max(t, v.p.y); return t; }
static bool near2(Vec3 a, ng::P2 b, float r) { return std::hypot(a.x - b.x, a.z - b.z) < r; }
static bool zone(Vec3 p) {
  if (ng::cleared(p) || ng::island(p)) return true;
  for (const auto& s : ng::kSite) if (near2(p, s.foot, 1.7f)) return true;
  return false;
}

struct Build {
  Scene scene; std::vector<LandscapeSolid> solids; LandscapeStats stats;
  std::vector<size_t> lamps, tall;   // LOD0 lamp posts and LOD0 trees or palms
};
static void build(const MapData& map, Build& b) {
  buildLandscape(b.scene, map);
  b.solids = landscapeSolids(); b.stats = landscapeStats();
  for (size_t i = 0; i < b.scene.objects.size(); ++i) {
    const Instance& o = b.scene.objects[i];
    if (o.nearD > 0 || o.nearD >= 640) continue;
    const Mesh& m = b.scene.meshes[o.mesh];
    if (hasMat(m, Lamp)) b.lamps.push_back(i);
    else if (hasMat(m, Bark) && top(m) * o.scale.y > 2.5f) b.tall.push_back(i);
  }
}
static MapData mutate(const MapData& m, int64_t id, auto&& f) { MapData c = m; for (Way& w : c.ways) if (w.id == id) f(w); return c; }

int main(int argc, char** argv) {
  const std::string path = argc > 1 ? argv[1] : "assets/pearl.map";
  const MapData map = loadMap(path);

  // ---- guard: the real map matches; every damaged copy disables the site
  CHECK(ng::present(map), "real map must match");
  CHECK(!ng::present(MapData{}), "empty map");
  {
    MapData noWest = map; std::erase_if(noWest.ways, [](const Way& w) { return w.id == ng::kSlipWest; });
    CHECK(!ng::present(noWest), "missing west arm");
    MapData dup = map; for (const Way& w : map.ways) if (w.id == ng::kCorso) dup.ways.push_back(w);
    CHECK(!ng::present(dup), "duplicated Corso way");
    CHECK(!ng::present(mutate(map, ng::kCorso, [](Way& w) { w.pts[1].x += .3f; })), "moved bridge joint");
    CHECK(!ng::present(mutate(map, ng::kCorso, [](Way& w) { w.tags["pearl:width"] = "8.0"; })), "widened carriageway");
    CHECK(!ng::present(mutate(map, ng::kCanal, [](Way& w) { w.tags.erase("bridge"); })), "canal bridge tag");
    CHECK(!ng::present(mutate(map, ng::kSlipEast, [](Way& w) { w.tags.erase("oneway"); })), "east arm two-way");
    CHECK(!ng::present(mutate(map, ng::kQanat, [](Way& w) { w.pts.erase(w.pts.begin() + 9); })), "Qanat foot removed");
    CHECK(!ng::present(mutate(map, ng::kTeatro, [](Way& w) { w.pts[3].x -= .5f; })), "moved Teatro frontage");
    CHECK(!ng::present(mutate(map, ng::kNobili, [](Way& w) { w.pts.pop_back(); })), "cropped Nobili ring");
    CHECK(!ng::present(mutate(map, ng::kTeatro, [](Way& w) { w.closed = false; })), "opened Teatro ring");
    // A truncated file is rejected by the reader before any placement.
    std::ifstream in(path); std::string text((std::istreambuf_iterator<char>(in)), {});
    const std::string cut = std::string(std::getenv("TMPDIR") ? std::getenv("TMPDIR") : "/tmp") + "/nobiligarden-cut.map";
    { std::ofstream out(cut); out << text.substr(0, text.size() / 2); }
    bool threw = false; try { (void)loadMap(cut); } catch (const std::exception&) { threw = true; }
    std::remove(cut.c_str());
    CHECK(threw, "truncated map must throw");
  }
  { Scene s; buildLandscape(s, MapData{}); CHECK(landscapeSolids().empty(), "empty map places nothing"); }

  // ---- geometry helpers against literal survey values
  CHECK(std::fabs(ng::span() - 65.636f) < .01f, "span %.3f", ng::span());
  CHECK(ng::island({-637.8f, 0, -574.4f}) && ng::island({-640.03f, 0, -577.93f}), "island interior");
  CHECK(!ng::island({-629.5f, 0, -582.04f}) && !ng::island({-647.38f, 0, -581.14f}), "verges beside the island");
  CHECK(ng::cleared({-644.2f, 0, -633.0f}) && ng::cleared({-633.02f, 0, -598.54f}) && !ng::cleared({-636.f, 0, -590.f}), "corridor bounds");

  // ---- real map and a control whose only difference is a name the generic placement never reads
  Build a, b;
  build(map, a);
  const MapData ctrl = mutate(map, ng::kCorso, [](Way& w) { w.tags["name:en"] = "Corso Venezia (control)"; });
  CHECK(!ng::present(ctrl), "control disables the site");
  build(ctrl, b);

  // The control still has the generic pieces the site replaces.
  size_t genericLamps = 0, genericTrees = 0, islandLamps = 0;
  for (size_t i : b.lamps) { const Vec3 p = b.scene.objects[i].p; if (zone(p)) ++genericLamps; if (ng::island(p)) ++islandLamps; }
  for (size_t i : b.tall) if (zone(b.scene.objects[i].p)) ++genericTrees;
  CHECK(islandLamps == 1, "control island lamps %zu", islandLamps);
  CHECK(genericLamps >= 5 && genericTrees >= 3, "control lamps %zu trees %zu", genericLamps, genericTrees);

  // Exactly the surveyed fixtures in the site.
  std::vector<size_t> siteLamps, siteTrees;
  for (size_t i : a.lamps) if (zone(a.scene.objects[i].p)) siteLamps.push_back(i);
  for (size_t i : a.tall) if (zone(a.scene.objects[i].p)) siteTrees.push_back(i);
  CHECK(siteLamps.size() == ng::kLamps && siteTrees.size() == ng::kTrees, "site lamps %zu trees %zu", siteLamps.size(), siteTrees.size());
  for (const auto& s : ng::kSite) {
    const auto& pool = s.what == ng::Fixture::Lamp ? siteLamps : siteTrees;
    int hits = 0;
    for (size_t i : pool) { const Instance& o = a.scene.objects[i]; if (near2(o.p, s.foot, .01f) && std::fabs(o.p.y - s.y) < .01f) ++hits; }
    CHECK(hits == 1, "fixture at %.2f %.2f found %d", s.foot.x, s.foot.z, hits);
  }
  CHECK(a.stats.lamps + genericLamps == b.stats.lamps + ng::kLamps, "lamp stats %zu %zu", a.stats.lamps, b.stats.lamps);
  CHECK(a.stats.trees + genericTrees == b.stats.trees + ng::kTrees, "tree stats %zu %zu", a.stats.trees, b.stats.trees);

  // Island left empty for the gold disc: no landscape instance or solid of any kind.
  for (const Instance& o : a.scene.objects) if (o.nearD < 640) CHECK(!ng::island(o.p), "island instance at %.2f %.2f", o.p.x, o.p.z);
  for (const auto& s : a.solids) CHECK(!ng::island(s.p), "island solid at %.2f %.2f", s.p.x, s.p.z);

  // Solids: one per fixture at its foot, none left over from removed placements.
  size_t zoneSolids = 0;
  for (const auto& s : a.solids) if (zone(s.p)) {
    ++zoneSolids; bool match = false;
    for (const auto& f : ng::kSite) if (near2(s.p, f.foot, .01f))
      match = (f.what == ng::Fixture::Lamp) == (s.kind == LandscapeSolidKind::Lamp) && s.radius > .1f && s.radius < .4f;
    CHECK(match, "stray solid kind %d at %.2f %.2f", int(s.kind), s.p.x, s.p.z);
  }
  CHECK(zoneSolids == ng::kLamps + ng::kTrees, "site solids %zu", zoneSolids);

  // Bulbs: luminous triangles at their heads, clear of the carriageway and the link.
  for (size_t i : siteLamps) {
    const Instance& o = a.scene.objects[i]; const Mesh& m = a.scene.meshes[o.mesh];
    Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    for (const Vertex& v : m.v) if (v.mat == Lamp) {
      const Vec3 w = world(o, v.p);
      lo = {std::min(lo.x, w.x), std::min(lo.y, w.y), std::min(lo.z, w.z)}; hi = {std::max(hi.x, w.x), std::max(hi.y, w.y), std::max(hi.z, w.z)};
      CHECK(!ng::overCarriageway(w, .2f), "lens over the road at %.2f %.2f", w.x, w.z);
      CHECK(w.z < ng::kFasciaN - 3.f || w.z > ng::kFasciaS + 3.f, "lens %.2f m from the link", std::min(std::fabs(w.z - ng::kFasciaN), std::fabs(w.z - ng::kFasciaS)));
    }
    if (near2(o.p, {-643.40f, -648.60f}, .01f)) {   // twin pendants across the pavement, square to the road
      CHECK(hi.x - lo.x > 2.2f && hi.x - lo.x < 3.2f && hi.z - lo.z < .6f, "twin heads x %.2f..%.2f z %.2f..%.2f", lo.x, hi.x, lo.z, hi.z);
      CHECK(lo.y > 4.8f && hi.y < 6.9f, "twin head height %.2f..%.2f", lo.y, hi.y);
    } else {                                         // one short lantern over its post
      CHECK(hi.x - lo.x < .5f && hi.z - lo.z < .5f && std::hypot((lo.x + hi.x) / 2 - o.p.x, (lo.z + hi.z) / 2 - o.p.z) < .1f, "lantern head offset");
      CHECK(lo.y > 2.9f && hi.y < 4.6f, "lantern height %.2f..%.2f", lo.y, hi.y);
    }
  }

  // Trees: all three crown bands share one transform; the near crown keeps every clearance.
  std::vector<const Way*> rings;
  for (const Way& w : map.ways) if (w.id == ng::kTeatro || w.id == ng::kNobili) rings.push_back(&w);
  for (size_t i : siteTrees) {
    const Instance& o = a.scene.objects[i]; const Mesh& m = a.scene.meshes[o.mesh];
    int bands = 0; for (const Instance& q : a.scene.objects) if (q.p.x == o.p.x && q.p.z == o.p.z && q.yaw == o.yaw && q.nearD < 640) ++bands;
    CHECK(bands == 3, "crown bands %d", bands);
    int low = 0, link = 0, wall = 0; float crown = 0;
    for (const Vertex& v : m.v) {
      const Vec3 w = world(o, v.p); crown = std::max(crown, w.y);
      if (w.y < ng::kLowCanopy && ng::overCarriageway(w, .3f)) ++low;
      if (w.y > 2.5f && ng::inLink(w, .6f)) ++link;
      if (w.y > .3f) for (const Way* r : rings) if (pointInRing(r->pts, w.x, w.z)) ++wall;
    }
    CHECK(!low && !link && !wall, "tree at %.2f %.2f low %d link %d wall %d", o.p.x, o.p.z, low, link, wall);
    CHECK(crown > 5.f && crown < 9.5f, "crown top %.2f", crown);
  }

  // ---- Teatro tree (kSite[0]): north of the Teatro wing's return, every crown band clear of the wing, the link
  // envelope, the building rings, the carriageway, the west walk (1035349233), the TeatroPosts bollards, hydrant
  // and guard, and the garage apron; three overlapping bands, so the tree neither pops out nor changes shape.
  {
    const ng::Placement& t = ng::kSite[0];
    CHECK(t.what == ng::Fixture::Tree && t.variant == 5, "Teatro tree kit");
    CHECK(t.foot.z < ng::kWingN - 2.f && t.foot.z > ng::kFasciaS + 2.f, "Teatro tree foot z %.2f", t.foot.z);
    CHECK(!(t.foot.z > ng::kApronN - 1.f && t.foot.z < ng::kApronS + 1.f), "Teatro tree stem on the garage apron");
    CHECK(t.foot.x < ng::wingX(t.foot.z) - .5f, "Teatro tree foot x %.2f", t.foot.x);
    for (size_t i : a.tall) CHECK(!near2(a.scene.objects[i].p, {-644.70f, -633.20f}, 1.f), "tree left in the resident mouth");
    auto walkX = [](float z) { return -641.73f + (z + 657.48f) / 61.55f * .89f; };   // 1035349233 centreline
    const ng::P2 posts[] = {{-642.963f, -637.90f}, {-643.229f, -636.35f}, {-642.896f, -634.85f}};   // docs/TeatroPosts.md
    std::vector<const Instance*> bands;
    for (const Instance& o : a.scene.objects) if (o.nearD < 640 && near2(o.p, t.foot, .01f)) bands.push_back(&o);
    std::sort(bands.begin(), bands.end(), [](const Instance* x, const Instance* y) { return x->nearD < y->nearD; });
    CHECK(bands.size() == 3, "Teatro tree bands %zu", bands.size());
    if (bands.size() == 3) {
      CHECK(bands[0]->nearD == 0 && bands[1]->nearD < bands[0]->farD && bands[2]->nearD < bands[1]->farD && bands[2]->farD > 600,
            "band ranges %.0f-%.0f %.0f-%.0f %.0f-%.0f", bands[0]->nearD, bands[0]->farD, bands[1]->nearD, bands[1]->farD, bands[2]->nearD, bands[2]->farD);
      float top0 = 0;
      for (size_t l = 0; l < 3; ++l) {
        const Instance& o = *bands[l]; const Mesh& m = a.scene.meshes[o.mesh];
        CHECK(o.yaw == bands[0]->yaw && o.scale.x == t.scale && o.scale.y == t.sy && o.scale.z == t.scale, "band %zu transform", l);
        int wing = 0, ring = 0, link = 0, road = 0, walk = 0, post = 0, apron = 0, leaves = 0;
        float top = -1e9f, leafLow = 1e9f, zlo = 1e9f, zhi = -1e9f, xlo = 1e9f, xhi = -1e9f;
        for (const Vertex& v : m.v) {
          const Vec3 w = world(o, v.p); top = std::max(top, w.y);
          if (v.mat == Leaves) { ++leaves; leafLow = std::min(leafLow, w.y); zlo = std::min(zlo, w.z); zhi = std::max(zhi, w.z); xlo = std::min(xlo, w.x); xhi = std::max(xhi, w.x); }
          if (w.y > .3f && ng::inWing(w)) ++wing;
          if (w.y > .3f) for (const Way* r : rings) if (pointInRing(r->pts, w.x, w.z)) { ++ring; break; }
          if (w.y > 2.5f && ng::inLink(w, .6f)) ++link;
          if (w.y < ng::kLowCanopy && ng::overCarriageway(w, .3f)) ++road;
          if (w.y < 2.6f && std::fabs(w.x - walkX(w.z)) < 1.2f) ++walk;
          for (ng::P2 q : posts) if (w.y < 2.2f && near2(w, q, .5f)) ++post;
          if (w.y < 2.2f && w.x > -643.30f && w.x < -642.30f && w.z > -637.f && w.z < -635.7f) ++post;   // guard on the road side of the hydrant
          if (w.y < 3.7f && w.z > ng::kApronN - .3f && w.z < ng::kApronS + .3f && w.x > ng::wingX(w.z) - .1f) ++apron;
        }
        if (!l) top0 = top;
        CHECK(!wing && !ring && !link && !road && !walk && !post && !apron, "Teatro tree band %zu wing %d ring %d link %d road %d walk %d post %d apron %d",
              l, wing, ring, link, road, walk, post, apron);
        CHECK(leaves > 50 && leafLow > 1.f && std::fabs(top - top0) < 3.2f, "Teatro tree band %zu leaves %d low %.2f top %.2f", l, leaves, leafLow, top);
        CHECK(zhi - zlo > 3.5f && xhi - xlo > 3.5f && std::fabs((xlo + xhi) / 2 - t.foot.x) < 1.f && std::fabs((zlo + zhi) / 2 - t.foot.z) < 1.f,
              "Teatro tree band %zu crown x %.2f..%.2f z %.2f..%.2f", l, xlo, xhi, zlo, zhi);
        std::printf("teatro tree band %zu: %.0f-%.0f m, crown x %.2f..%.2f z %.2f..%.2f, leaves from %.2f to %.2f m, wing gap %.2f m, link gap %.2f m\n",
                    l, o.nearD, o.farD, xlo, xhi, zlo, zhi, leafLow, top, ng::kWingN - zhi, zlo - ng::kFasciaS);
      }
    }
  }

  // Overhead: no landscape geometry from 0.25 to 4.5 m over the 256498987 carriageway.
  for (const Instance& o : a.scene.objects) {
    if (o.nearD > 0 || o.nearD >= 640 || std::hypot(o.p.x + 638.f, o.p.z + 623.f) > 48.f) continue;
    int bad = 0; for (const Vertex& v : a.scene.meshes[o.mesh].v) { const Vec3 w = world(o, v.p); if (w.y > .25f && w.y < 4.5f && ng::overCarriageway(w, 0.f)) ++bad; }
    CHECK(!bad, "%d vertices over the road from the instance at %.2f %.2f", bad, o.p.x, o.p.z);
  }

  // Everything outside the site is unchanged, in the same order.
  using Key = std::tuple<uint32_t, float, float, float, float, float, float, float, float>;
  auto keys = [](const Build& x) {
    std::vector<Key> k;
    for (const Instance& o : x.scene.objects) if (o.nearD < 640 && !zone(o.p)) k.emplace_back(o.mesh, o.p.x, o.p.y, o.p.z, o.yaw, o.scale.x, o.scale.y, o.nearD, o.farD);
    return k;
  };
  const auto ka = keys(a), kb = keys(b);
  CHECK(ka == kb, "outside instances differ: %zu vs %zu", ka.size(), kb.size());
  CHECK(a.scene.meshes.size() == b.scene.meshes.size(), "mesh count %zu vs %zu", a.scene.meshes.size(), b.scene.meshes.size());
  std::vector<std::tuple<int, float, float, float, float>> sa, sb;
  for (const auto& s : a.solids) if (!zone(s.p)) sa.emplace_back(int(s.kind), s.p.x, s.p.y, s.p.z, s.radius);
  for (const auto& s : b.solids) if (!zone(s.p)) sb.emplace_back(int(s.kind), s.p.x, s.p.y, s.p.z, s.radius);
  CHECK(sa == sb, "outside solids differ: %zu vs %zu", sa.size(), sb.size());

  std::printf("nobiligarden: lamps %zu trees %zu (control %zu %zu in site), %zu instances, %zu solids, %s\n",
              a.stats.lamps, a.stats.trees, genericLamps, genericTrees, a.scene.objects.size(), a.solids.size(), failures ? "FAILED" : "ok");
  return failures ? 1 : 0;
}
