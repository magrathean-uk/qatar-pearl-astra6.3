// Drive 23 pool club: fail-closed controls, footprints inside the rim, deck
// support, furniture off the water, surveyed heights, budget, LODs and normals.
#include "PoolClub.hpp"
#include <cstdio>
#include <set>
using namespace pearl;
using namespace pearl::poolclub;
namespace ps = pearl::poolsite;
static int failures = 0;
static void check(bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n", what); ++failures; } }
static Vec3 place(const Instance& o, Vec3 p) {
  float c = std::cos(o.yaw), s = std::sin(o.yaw);
  return {o.p.x + p.x * c - p.z * s, o.p.y + p.y, o.p.z + p.x * s + p.z * c};
}
int main(int argc, char** argv) {
  if (argc != 2) return 2;
  MapData map = loadMap(argv[1]);
  Scene scene; build(scene, map);
  check(!scene.meshes.empty() && !scene.objects.empty(), "valid map builds");
  { Scene e; build(e, MapData{}); check(e.meshes.empty() && e.objects.empty(), "empty map builds nothing"); }
  for (auto& c : ps::controls) {
    auto none = [&](auto change) {
      MapData m = map; for (auto& w : m.ways) if (w.id == c.id) change(w);
      Scene s; build(s, m); return s.meshes.empty() && s.objects.empty();
    };
    check(none([](Way& w) { w.id = -1; }), "absent control");
    check(none([](Way& w) { w.pts[0].z += .02f; }), "moved control");
    check(none([](Way& w) { std::reverse(w.pts.begin(), w.pts.end()); }), "reversed control");
    check(none([](Way& w) { w.tags["pearl"] = "building"; }), "control role");
  }
  // Budget, normals, instancing.
  size_t bytes = 0, tris = 0;
  for (auto& m : scene.meshes) {
    bytes += m.v.size() * sizeof(Vertex) + m.i.size() * sizeof(uint32_t); tris += m.i.size() / 3;
    std::string err = Geo::validate(m); if (!err.empty()) std::printf("  %s\n", err.c_str());
    check(err.empty(), "mesh validates");
    for (auto& v : m.v) check(std::abs(length(v.n) - 1) < 1e-3f && std::isfinite(v.p.x + v.p.y + v.p.z), "unit normals");
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {   // face winding agrees with the stored normals
      const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
      Vec3 f = cross(b.p - a.p, c.p - a.p);
      if (length(f) > 1e-7f) check(dot(f, a.n + b.n + c.n) > 0, "winding matches normals");
    }
  }
  std::printf("meshes %zu instances %zu triangles %zu bytes %zu\n", scene.meshes.size(), scene.objects.size(), tris, bytes);
  check(bytes <= 720000, "geometry budget 720000 B");
  check(scene.meshes.size() == 9, "nine meshes, repeaters instanced");
  // LODs: every mesh is drawn in one band; near and far bands of a pair meet.
  std::vector<std::set<std::pair<float, float>>> bands(scene.meshes.size());
  for (auto& o : scene.objects) {
    check(o.mesh < scene.meshes.size() && o.nearD < o.farD && o.farD <= 3200, "finite distance band");
    bands[o.mesh].insert({o.nearD, o.farD});
  }
  for (size_t m = 0; m < bands.size(); ++m) check(bands[m].size() == 1, "one band per mesh");
  for (size_t m = 0; m + 1 < bands.size(); ++m) if (m != 4 && m % 2 == (m < 4 ? 0 : 1))
    check(bands[m].begin()->second == bands[m + 1].begin()->first && bands[m].begin()->first == 0, "near meets far LOD");
  // Footprints inside the rim; support on the deck or just below it.
  float hallTop = 0, hutTop = 0, fanTop = 0;
  for (auto& o : scene.objects) {
    float lo = 1e9f, hi = -1e9f, worst = 1e9f;
    for (auto& v : scene.meshes[o.mesh].v) {
      Vec3 q = ps::local(place(o, v.p));
      lo = std::min(lo, q.y); hi = std::max(hi, q.y); worst = std::min(worst, ps::clearance(q.x, q.z));
    }
    check(worst >= -1e-3f, "inside the rim");
    if (o.mesh <= 3) check(lo >= .05f && lo <= ps::deck + 1e-4f, "pavilion base sunk into the deck");
    else check(std::abs(lo - ps::deck) < 2e-3f, "furniture stands on the deck");
    if (o.mesh <= 1) hallTop = std::max(hallTop, hi);
    else if (o.mesh <= 3) hutTop = std::max(hutTop, hi);
    else if (o.mesh == 4) fanTop = std::max(fanTop, hi);
  }
  std::printf("hall top %.3f hut top %.3f fan top %.3f\n", hallTop, hutTop, fanTop);
  check(std::abs(hallTop - hallRidge) < .01f && std::abs(hutTop - hutPeak) < .01f, "surveyed ridge and peak");
  check(fanTop < 4.f && fanTop > 3.4f, "fan height");
  // Eaves: the near hall mesh has its lowest roof edge at the surveyed eave height.
  { auto& m = scene.meshes[0]; float eave = 1e9f;
    for (auto& v : m.v) if (v.mat == Tile) eave = std::min(eave, v.p.y);
    check(std::abs(eave - hallEave) < .06f, "hall eaves"); std::printf("hall eave tiles from %.3f\n", eave); }
  // Furniture off the water and clear of the pavilions; fan posts inside the rim on the deck.
  Layout L = layout();
  check(L.loungers.size() >= 30 && L.parasols.size() >= 8 && L.panels.size() >= 8, "furniture counts");
  std::printf("loungers %zu parasols %zu sails %zu posts %zu\n", L.loungers.size(), L.parasols.size(), L.panels.size(), L.posts.size());
  for (auto& p : L.loungers) {
    check(footprintOnDeck(p, loungerHalfW, loungerHalfL, .4f), "lounger on the deck");
    for (auto& q : L.loungers) if (&p != &q) check(std::hypot(p.u - q.u, p.v - q.v) >= 1.29f, "lounger spacing");
  }
  for (auto& p : L.parasols) check(deck(p.u, p.v, .5f) && water(p.u, p.v) > parasolHalf, "parasol on the deck, canopy off the water");
  for (auto& q : L.posts) check(deck(q.x, q.z, .5f) && std::hypot(q.x - roundU, q.z - roundV) > roundR + 1, "fan post on the deck");
  for (auto& p : L.panels) for (float t = 0; t <= 1; t += .25f) for (float r : {fanInner, (p.r0 + p.r1) * .5f}) {
    float a = p.a0 + (p.a1 - p.a0) * t;
    check(deck(roundU + r * std::cos(a), roundV + r * std::sin(a), .3f), "sail over the deck");
  }
  // Pavilion footprints as briefed.
  check(hall.u0 == 38 && hall.u1 == 50 && hall.v0 == -10.5f && hall.v1 == 18 && hut.u0 == -37 && hut.u1 == -27, "footprints");
  // PoolFence draws the gate at v -12. Nothing of the hut may stand in front of its awning.
  { float front = 0;
    for (auto& o : scene.objects) if (o.mesh == 2 || o.mesh == 3)
      for (auto& v : scene.meshes[o.mesh].v) front = std::min(front, ps::local(place(o, v.p)).z);
    std::printf("hut front at v %.2f\n", front);
    check(front < -10.5f && front > -11.4f, "one gate only, the one in the fence"); }
  std::printf(failures ? "poolclub FAILED %d\n" : "poolclub ok\n", failures);
  return failures ? 1 : 0;
}
