// AbrajApron.hpp: fail-closed registration; Landscape on the shipped map against a control whose registration fails: exact
// lockstep outside the removals, every LOD and solid together, named seats and open walks clear.
#include "AbrajApron.hpp"
#include "Landscape.hpp"
#include "World.hpp"
#include <cstdio>
#include <cstring>
namespace { using namespace pearl; namespace ap = abrajapron; int fails = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) { if (!ok) std::fprintf(stderr, "FAIL %s (%.3f, %.3f)\n", what, a, b), ++fails; }
bool foot(Vec3 a, Vec3 b) { return std::fabs(a.x - b.x) < 1e-3f && std::fabs(a.z - b.z) < 1e-3f; }
bool near(Vec3 a, float x, float z) { return std::fabs(a.x - x) < .01f && std::fabs(a.z - z) < .01f; }
Way* find(MapData& m) { for (Way& w : m.ways) if (w.id == ap::kWay) return &w; return nullptr; }
}  // namespace
int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map"); const ap::Frame f = ap::frame(map); float s = 0, d = 0;
  f.local({-2148.468f, 0, -314.254f}, s, d); const Vec3 b = f.at(-.325f, -6.14f);   // the survey's own lamp and left booth
  check(f.ok && std::fabs(s + 2.763f) < .01f && std::fabs(d - 4.95f) < .01f && near(b, -2143.371f, -324.401f), "survey frame", s, d);
  int refused = 0, tried = 0;
  for (int t = 0; t < 11; ++t, ++tried) { MapData m = map; Way* w = find(m);
    switch (t) {   // a centimetre on either node, reversed, short, doubled, missing, width, extra tag, closed, shifted, two-way
      case 0: w->pts[3].x += .01f; break; case 1: w->pts[2].z -= .01f; break; case 2: std::reverse(w->pts.begin(), w->pts.end()); break;
      case 3: w->pts.pop_back(); break; case 4: m.ways.push_back(*w); break; case 5: m.ways.erase(m.ways.begin() + (w - m.ways.data())); break;
      case 6: w->tags["pearl:width"] = "7.0"; break; case 7: w->tags["note"] = "x"; break; case 8: w->closed = true; break;
      case 9: for (Vec3& p : w->pts) p.x += 3.f; break; case 10: w->tags["oneway"] = "no"; break; }
    refused += !ap::present(m); }
  check(refused == tried, "perturbed registration accepted", refused, tried);
  MapData ctl = map; find(ctl)->tags["note"] = "control";   // a tag no other layer reads: only this pass changes
  Scene before; buildLandscape(before, ctl); const auto solids0 = landscapeSolids(); const LandscapeStats ls0 = landscapeStats();
  check(!ap::stats().registered && !ap::stats().removedInstances, "control placed");
  Scene after; buildLandscape(after, map); const auto solids = landscapeSolids(); const LandscapeStats ls = landscapeStats();
  const ap::Stats st = ap::stats(); check(st.registered && after.meshes.size() == before.meshes.size(), "placement");
  std::vector<int> cls(after.meshes.size(), 0);
  for (uint32_t id : st.lampMesh) { cls[id] = 1; } for (uint32_t id : st.greenMesh) { cls[id] = 2; }
  auto cleared = [&](Vec3 p) { return std::any_of(st.cleared.begin(), st.cleared.end(), [&](Vec3 g) { return foot(g, p); }); };
  size_t j = 0, gone = 0, stray = 0, kept = 0, hits = 0;   // lockstep: the planted scene is the control minus cleared kit feet
  for (const Instance& o : before.objects)
    if (j < after.objects.size() && !std::memcmp(&after.objects[j], &o, sizeof o)) ++j; else ++gone, stray += !cls[o.mesh] || !cleared(o.p) || (f.site(o.p, 6.f) < 0 && !(cls[o.mesh] == 1 && f.pole(o.p)));
  const size_t mismatch = after.objects.size() - j;
  std::vector<Vec3> polesCtl; size_t polesAfter = 0; float nearLamp = 1e9f, nearAny = 1e9f; uint32_t nearMesh = 0;
  const Vec3 tgt = f.at(ap::kPoleS, ap::kPoleD);   // the portal lamp: one kit lamp foot in the control, none in the build
  for (const Instance& o : before.objects) { const float dd = std::hypot(o.p.x - tgt.x, o.p.z - tgt.z);
    if (cls[o.mesh] == 1) { nearLamp = std::min(nearLamp, dd); } if (dd < nearAny) { nearAny = dd, nearMesh = o.mesh; }
    if (cls[o.mesh] == 1 && f.pole(o.p) && std::none_of(polesCtl.begin(), polesCtl.end(), [&](Vec3 g) { return foot(g, o.p); })) polesCtl.push_back(o.p); }
  for (const Instance& o : after.objects) polesAfter += cls[o.mesh] == 1 && f.pole(o.p);
  std::printf("portal lamp: target (%.2f, %.2f); nearest kit lamp %.2f m, nearest instance %.2f m (mesh %u); removed at (%.2f, %.2f)\n",
              tgt.x, tgt.z, nearLamp, nearAny, nearMesh, st.portalAt.x, st.portalAt.z);
  check(polesCtl.size() == 1 && polesAfter == 0 && st.removedPortal == 1 && f.pole(st.portalAt) && cleared(st.portalAt), "portal lamp",
        double(polesCtl.size()), double(polesAfter));
  for (const Instance& o : after.objects) {
    if (!cls[o.mesh]) continue;
    kept += cleared(o.p);   // a LOD left behind its removed sibling
    const float c = std::cos(o.yaw), sn = std::sin(o.yaw);
    for (const Vertex& v : after.meshes[o.mesh].v) {   // placed geometry below head height clear of every open walk
      const float x = v.p.x * o.scale.x, z = v.p.z * o.scale.z;
      if (v.p.y * o.scale.y < ap::kLow && f.site({o.p.x + x * c - z * sn, 0, o.p.z + x * sn + z * c}, 0) >= 0) { ++hits; break; }
    }
  }
  check(mismatch == 0 && stray == 0 && gone == st.removedInstances && gone > 0, "instances outside the removals", double(mismatch), double(stray));
  check(kept == 0 && hits == 0, "LOD left or kit in an open walk", double(kept), double(hits));
  check(ls0.lamps - ls.lamps == st.removedLamps && ls0.trees + ls0.palms + ls0.hedgeRuns + ls0.shrubs + ls0.beds + ls0.tufts -
        (ls.trees + ls.palms + ls.hedgeRuns + ls.shrubs + ls.beds + ls.tufts) == st.removedGreen, "stats", double(st.removedLamps), double(st.removedGreen));
  size_t k = 0, smis = 0, sgone = 0, left = 0, inWalk = 0;
  auto same = [](const LandscapeSolid& a, const LandscapeSolid& b) { return a.p.x == b.p.x && a.p.y == b.p.y && a.p.z == b.p.z && a.radius == b.radius && a.kind == b.kind; };
  for (const LandscapeSolid& x : solids0) if (k < solids.size() && same(solids[k], x)) ++k; else ++sgone, smis += !cleared(x.p);
  smis += solids.size() - k;
  for (const LandscapeSolid& x : solids) left += cleared(x.p), inWalk += x.kind != LandscapeSolidKind::Bench && f.site(x.p, x.radius) >= 0;
  check(smis == 0 && sgone == st.removedSolids && left == 0 && inWalk == 0, "solids", double(smis), double(left + inWalk));
  const float seats[][2] = {{-2180.470f, -332.613f}, {-2167.529f, -331.074f}, {-2155.382f, -326.229f},
                          {-2170.587f, -319.883f}, {-2148.468f, -314.254f}, {-2159.195f, -328.747f}, {-2157.353f, -328.278f}, {-2144.420f, -325.194f}, {-2142.773f, -324.775f}};
  for (auto& q : seats) check(std::any_of(st.cleared.begin(), st.cleared.end(), [&](Vec3 g) { return near(g, q[0], q[1]); }), "named seat kept", q[0], q[1]);
  std::printf("AbrajApron: refused %d/%d; removed %zu instances (%zu lamps, %zu green LOD0), %zu solids\n", refused, tried,
              st.removedInstances, st.removedLamps, st.removedGreen, st.removedSolids);
  return fails ? std::fprintf(stderr, "%d failures\n", fails), 1 : (std::puts("AbrajApron OK"), 0);
}
