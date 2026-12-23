#pragma once
// Al Safliya Street (way 618291767) at the Abraj towers (porchPoints35, Q_12736..Q_12746): generic kit lamps and green kit (every
// LOD) and their solids off the open walk round the measured booths, arch legs, board and kiosks on the two paved forecourt
// ribbons; all else stays. Data half portable C++23; placement only in src/Landscape.cpp (PEARL_ABRAJAPRON_PLACE), after SignVerge.
#include "Pearl.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
namespace pearl::abrajapron {
struct Site { float s, d, r; };   // station east of node 3 along node 2 -> 3, offset right of travel, footprint radius (m)
inline constexpr Site kSites[] = {{-.325f, 6.14f, 1.75f}, {-.325f, -6.14f, 1.75f}, {-16.05f, 5.95f, 1.35f}, {-16.05f, -5.95f, 1.35f},
                                   {-21.f, 6.1f, .5f}, {-35.f, -5.6f, 1.5f}, {-25.1f, 6.25f, 1.25f},   // booths, arch legs, approach, kiosk, board
                                   // Q_12734 to Q_12744. Unobstructed walk in front of the left kiosk and between the two blue doors.
                                   {-38.30f, -4.95f, .6f}, {-25.38f, -6.65f, 1.f}, {-12.42f, -4.95f, .5f}};
inline constexpr float kS0 = -39.f, kS1 = 3.f, kKerb = 3.3f, kOut = 9.f, kWalk = .8f, kLow = 2.4f, kPole = .3f;   // ribbons; open walk
inline constexpr int64_t kWay = 618291767;
// Q_12720..Q_12728 (approach35 vs ink36, Abraj-gantry): one generic kit lamp on the left kerb stands across the filmed Pearl
// portal; two-view fix at y=.154 gives (-2227.35, -344.48). Only a kit lamp whose foot lies within kPoleR of it goes.
inline constexpr float kPoleS = -86.662f, kPoleD = -4.890f, kPoleR = 1.5f;
struct Frame { bool ok = false; Vec3 o{}, t{};
  void local(Vec3 p, float& s, float& d) const { const float x = p.x - o.x, z = p.z - o.z; s = x * t.x + z * t.z; d = z * t.x - x * t.z; }
  Vec3 at(float s, float d) const { return {o.x + t.x * s - t.z * d, 0, o.z + t.z * s + t.x * d}; }
  int site(Vec3 p, float r) const {   // first site whose open walk a footprint of radius r reaches on a ribbon, else -1
    float s, d; if (!ok) return -1; local(p, s, d); if (s < kS0 - r || s > kS1 + r || std::fabs(d) < kKerb - r || std::fabs(d) > kOut + r) return -1;
    for (int k = 0; k < int(std::size(kSites)); ++k) if (std::hypot(s - kSites[k].s, d - kSites[k].d) < kSites[k].r + kWalk + r) return k;
    return -1;
  }
  bool pole(Vec3 p) const { if (!ok) return false; const Vec3 q = at(kPoleS, kPoleD); return std::hypot(p.x - q.x, p.z - q.z) < kPoleR; }
};
// Fails closed: one open two-lane 6.6 m one-way road, five nodes, its 17 tags, nodes 2 and 3 to the centimetre in that order.
inline Frame frame(const MapData& map) {
  const Way* w = nullptr; auto cm = [](float a, float b) { return std::fabs(a - b) < .005f; };
  for (const Way& x : map.ways) if (x.id == kWay) { if (w) return {}; w = &x; }
  if (!w || w->closed || w->pts.size() != 5 || w->tags.size() != 17 || w->get("pearl") != "road" || w->get("pearl:width") != "6.6" ||
      w->get("pearl:lanes") != "2" || w->get("oneway") != "yes" || !cm(w->pts[2].x, -2321.57f) || !cm(w->pts[2].z, -363.41f) ||
      !cm(w->pts[3].x, -2144.57f) || !cm(w->pts[3].z, -318.37f)) return {};
  Frame f; f.ok = true; f.o = w->pts[3]; const float l = std::hypot(177.f, 45.04f); f.t = {177.f / l, 0, 45.04f / l}; return f;
}
inline bool present(const MapData& map) { return frame(map).ok; }
// What the pass did on the most recent buildLandscape (defined in Landscape.cpp). Kit mesh ids of every LOD, LOD0 feet removed.
struct Stats { bool registered = false; size_t removedInstances = 0, removedLamps = 0, removedGreen = 0, removedSolids = 0;
  std::vector<uint32_t> lampMesh, greenMesh; std::vector<Vec3> cleared;
  size_t removedPortal = 0; Vec3 portalAt{}; };   // the portal lamp (LOD0 feet) and where it stood
const Stats& stats();
}  // namespace pearl::abrajapron
#ifdef PEARL_ABRAJAPRON_PLACE
namespace pearl { namespace { namespace abrajapron_place { namespace ap = abrajapron; ap::Stats g_ap;
void place(Ctx& c, Scene& scene, size_t o0) {
  g_ap = {}; const ap::Frame f = ap::frame(c.w.map); const Kit& k = c.kit; if (!(g_ap.registered = f.ok)) return;
  std::vector<uint32_t> base(scene.meshes.size(), UINT32_MAX); std::vector<size_t*> stat(scene.meshes.size(), nullptr);
  auto mark = [&](const auto& ids, std::vector<uint32_t>& out, size_t* st) {   // every LOD measured on its LOD0 mesh
    for (size_t l = 0; l < std::size(ids); ++l) if (ids[l] < base.size()) base[ids[l]] = ids[0], stat[ids[l]] = l ? nullptr : st, out.push_back(ids[l]);
  };
  for (int v = 0; v < Kit::kLampV; ++v) mark(k.lamp[v], g_ap.lampMesh, &c.st.lamps);
  for (const auto& v : k.tree) { mark(v, g_ap.greenMesh, &c.st.trees); } for (const auto& v : k.palm) { mark(v, g_ap.greenMesh, &c.st.palms); }
  for (const auto& v : k.hedge) { mark(v, g_ap.greenMesh, &c.st.hedgeRuns); } for (const auto& v : k.shrub) { mark(v, g_ap.greenMesh, &c.st.shrubs); }
  for (const auto& v : k.bed) { mark(v, g_ap.greenMesh, &c.st.beds); }
  std::vector<char> lampId(scene.meshes.size(), 0); for (uint32_t id : g_ap.lampMesh) lampId[id] = 1;
  for (uint32_t v : k.tuft) mark(std::array<uint32_t, 1>{v}, g_ap.greenMesh, &c.st.tufts);
  const size_t lamps0 = c.st.lamps; auto reach = [&](const Instance& in) {   // horizontal reach of the LOD0 mesh below head height, poles at least kPole
    float r = 0; for (const Vertex& v : scene.meshes[base[in.mesh]].v)
      if (v.p.y * in.scale.y < ap::kLow) r = std::max(r, std::hypot(v.p.x * in.scale.x, v.p.z * in.scale.z));
    return std::max(r, ap::kPole);
  };
  isolagarden::Stats& iso = isolagarden::stats(); eastdates::KeptRange isoRange(iso.firstInstance, iso.instances); size_t w = o0;
  for (size_t i = o0; i < scene.objects.size(); ++i) {   // prefilter 6 m, then the instance's own reach; LOD0 updates stats and feet
    const Instance in = scene.objects[i]; const bool kit = in.mesh < base.size() && base[in.mesh] != UINT32_MAX;
    const bool portal = kit && lampId[in.mesh] && f.pole(in.p);
    if (!kit || (!portal && (f.site(in.p, 6.f) < 0 || f.site(in.p, reach(in)) < 0))) scene.objects[w++] = in;
    else if (isoRange.drop(i), ++g_ap.removedInstances, stat[in.mesh]) {
      --*stat[in.mesh], g_ap.cleared.push_back(in.p); if (portal) ++g_ap.removedPortal, g_ap.portalAt = in.p; }
  }
  scene.objects.resize(w); isoRange.apply(iso.firstInstance, iso.instances);
  g_ap.removedLamps = lamps0 - c.st.lamps; g_ap.removedGreen = g_ap.cleared.size() - g_ap.removedLamps;
  g_ap.removedSolids = std::erase_if(c.solids, [&](const LandscapeSolid& s) {   // the stems and poles of removed kit, nothing else
    return s.kind != LandscapeSolidKind::Bench && std::any_of(g_ap.cleared.begin(), g_ap.cleared.end(), [&](Vec3 g) { return std::fabs(g.x - s.p.x) < 1e-3f && std::fabs(g.z - s.p.z) < 1e-3f; }); });
}
} } // namespace abrajapron_place, anonymous
const abrajapron::Stats& abrajapron::stats() { return abrajapron_place::g_ap; }
}  // namespace pearl
#endif
