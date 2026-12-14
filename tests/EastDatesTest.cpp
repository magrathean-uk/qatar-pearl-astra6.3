// Pearl Boulevard east median (docs/EastDates.md). Drive 23 Q_8658..Q_9149, eastLeft26 / eastMedMid26.
// Builds the Landscape layer on the shipped map and on a control map whose registration fails, then checks the
// surveyed rows, their bases, lateral clearance, sign and fixture clearance, budgets and that nothing outside the
// measured median changed. Portable C++20, Linux test lane.
#include "EastDates.hpp"
#include "EastBaskets.hpp"
#include "SevillaLamp.hpp"
#include "SignVerge.hpp"
#include "Landscape.hpp"
#include "Signs.hpp"
#include "Terrain.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace {
using namespace pearl;
namespace ed = eastdates;
namespace sl = sevillalamp;
int fails = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
  if (ok) return;
  std::fprintf(stderr, "FAIL %s (%.3f, %.3f)\n", what, a, b);
  ++fails;
}
Way* way(MapData& map, int64_t id) {
  for (Way& w : map.ways) if (w.id == id) return &w;
  return nullptr;
}
Vec3 place(const Instance& o, Vec3 v) {   // contract rigid yaw; the rows use no pitch or roll
  const float c = std::cos(o.yaw), s = std::sin(o.yaw), x = v.x * o.scale.x, z = v.z * o.scale.z;
  return {o.p.x + x * c - z * s, o.p.y + v.y * o.scale.y, o.p.z + x * s + z * c};
}
bool same(const Instance& a, const Instance& b) { return !std::memcmp(&a, &b, sizeof a); }
}  // namespace

int main(int argc, char** argv) {
  const std::string path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData map = loadMap(path);
  const ed::Frame f = ed::frame(map);
  check(f.ok, "registration on the shipped map");
  if (!f.ok) return 1;
  check(f.last && f.tail.size() == size_t(ed::kTail.n), "tail 1293795419 registration on the shipped map");

  // ---- the tail alone: drift, retag, duplicate or loss drops only the last reach; an unrelated tag changes nothing
  {
    const auto probe = [&](auto change) { MapData m = map; change(m); const ed::Frame g = ed::frame(m); return std::pair{g.ok, g.last}; };
    const auto tail = [](MapData& m) { return way(m, ed::kTail.id); };
    check(probe([&](MapData& m) { tail(m)->pts[0].x += .2f; }) == std::pair{true, false}, "tail first node drift must drop only the reach");
    check(probe([&](MapData& m) { tail(m)->pts[3].z -= .3f; tail(m)->pts.back().x += .1f; }) == std::pair{true, false}, "tail end drift");
    check(probe([&](MapData& m) { tail(m)->tags["lanes"] = "3"; }) == std::pair{true, false}, "tail lanes retag");
    check(probe([&](MapData& m) { tail(m)->tags["oneway"] = "no"; }) == std::pair{true, false}, "tail oneway retag");
    check(probe([&](MapData& m) { tail(m)->tags["bridge"] = "yes"; }) == std::pair{true, false}, "tail bridge tag");
    check(probe([&](MapData& m) { tail(m)->pts.pop_back(); }) == std::pair{true, false}, "tail node count");
    check(probe([&](MapData& m) { m.ways.push_back(*tail(m)); }) == std::pair{true, false}, "duplicate tail");
    check(probe([&](MapData& m) { std::erase_if(m.ways, [](const Way& w) { return w.id == ed::kTail.id; }); }) == std::pair{true, false}, "missing tail");
    check(probe([&](MapData& m) { tail(m)->tags["name:en"] = "Elsewhere"; tail(m)->tags["maxspeed"] = "60"; }) == std::pair{true, true}, "unrelated tail tags");
    check(probe([&](MapData& m) { way(m, 151530018)->tags["surface"] = "concrete"; }) == std::pair{false, false}, "main control drops the tail too");
  }

  // ---- control first: one tag only this registration reads (Landscape reads no other surface on these ways)
  MapData ctl = map;
  way(ctl, 151530018)->tags["surface"] = "concrete";
  check(!ed::frame(ctl).ok, "control must fail registration");
  Scene before; buildLandscape(before, ctl);
  const LandscapeStats st0 = landscapeStats();
  const std::vector<LandscapeSolid> solids0 = landscapeSolids();
  check(!ed::stats().registered, "control placed rows");
  const sl::Stats sl0 = sl::stats();   // the Street 181 standard registers on this frame too, so the control drops it
  check(!sl0.registered && !sl0.placed, "control placed the Street 181 standard");

  Scene planted; buildLandscape(planted, map);
  const LandscapeStats st = landscapeStats();
  const std::vector<LandscapeSolid> solids = landscapeSolids();
  const ed::Stats es = ed::stats();
  check(es.registered, "shipped map placed no rows");
  const sl::Stats sv = sl::stats();

  // ---- budgets (no threshold change): strictly < 64,700 instances, < 35 MiB. The only new meshes are the two LODs of
  // the standards' basket and flag dressing, appended last: under 110,000 bytes and under 155 instances over the
  // 64,446 of the banner pass; every earlier mesh unchanged.
  check(st.instances < 64700, "instance cap", double(st.instances));
  check(st.meshBytes < 35u * 1048576u, "mesh byte cap", double(st.meshBytes));
  const size_t nm = before.meshes.size();
  check(st.meshes == st0.meshes + 2 && planted.meshes.size() == nm + 2, "mesh set: only the two dressing LODs added", double(st.meshes), double(st0.meshes));
  if (planted.meshes.size() != nm + 2) return 1;
  const size_t dressBytes = eastbaskets::bytes(planted.meshes[nm]) + eastbaskets::bytes(planted.meshes[nm + 1]);
  check(st.meshBytes - st0.meshBytes == dressBytes && dressBytes < 110000, "dressing bytes", double(st.meshBytes - st0.meshBytes), double(dressBytes));
  check(st.instances < 64446 + 155, "instances over the banner pass", double(st.instances));
  for (size_t i = 0; i < planted.meshes.size() && i < before.meshes.size(); ++i)
    if (planted.meshes[i].v.size() != before.meshes[i].v.size() || planted.meshes[i].i != before.meshes[i].i) { check(false, "mesh differs", double(i)); break; }

  // ---- the one genuine addition outside the stretch: the dressed double standard at the Street 181 mouth
  // (SevillaLamp.hpp, docs/SevillaLamp.md). It is placed only when this frame registers, so it is on the shipped map and
  // absent on the control. Exactly its four instances (kit pole near/far, shared dressing near/far, in that order and
  // contiguous) and its one Lamp solid at the surveyed seat are accounted for here and nowhere else.
  const Vec3 seat = sl::seat();
  check(sv.registered && sv.placed && length(sv.foot - seat) == 0 && !f.inMedian(seat), "Street 181 standard on its seat outside the stretch",
        double(sv.placed), double(f.inMedian(seat)));
  uint32_t pole1684[2] = {~0u, ~0u};   // the kit double at the first east standard: near 0..95, far 89..560
  for (const auto& o : planted.objects)
    if (!es.lampFeet.empty() && length(o.p - es.lampFeet[0]) == 0 && o.mesh < nm) {
      if (o.nearD == 0 && o.farD == 95 && pole1684[0] == ~0u) pole1684[0] = o.mesh;
      if (o.nearD == 89 && o.farD == 560 && pole1684[1] == ~0u) pole1684[1] = o.mesh;
    }
  check(sv.pole[0] == pole1684[0] && sv.pole[1] == pole1684[1], "Street 181 pole is the east kit double", double(sv.pole[0]), double(sv.pole[1]));
  check(sv.dress[0] != sv.dress[1] && sv.dress[0] >= nm && sv.dress[1] >= nm, "Street 181 dressing is the shared pair", double(sv.dress[0]), double(sv.dress[1]));
  const Vec3 slScale{ed::kLampScale, ed::kLampScale, ed::kLampScale};
  const Instance slWant[4] = {{sv.pole[0], seat, sv.yaw, slScale, {1, 1, 1}, 0, 95},
                              {sv.pole[1], seat, sv.yaw, slScale, {1, 1, 1}, 89, 560},
                              {sv.dress[0], seat, sv.yaw, slScale, sv.bloom, eastbaskets::kNear0, eastbaskets::kNear1},
                              {sv.dress[1], seat, sv.yaw, slScale, sv.bloom, eastbaskets::kFar0, eastbaskets::kFar1}};

  // ---- outside the measured median nothing moved, vanished or reordered (but for those four instances)
  std::vector<Instance> outA, outB; size_t medA = 0, medB = 0, slN = 0, slAt = 0, slCtl = 0;
  for (const auto& o : before.objects) { slCtl += length(o.p - seat) == 0; (f.inMedian(o.p) ? ++medB : (outB.push_back(o), 0)); }
  for (size_t i = 0; i < planted.objects.size(); ++i) {
    const Instance& o = planted.objects[i];
    if (f.inMedian(o.p)) { ++medA; continue; }
    if (length(o.p - seat) != 0) { outA.push_back(o); continue; }
    if (!slN) slAt = i;
    check(slN < 4 && i == slAt + slN && same(o, slWant[slN]), "Street 181 standard instance (role, order, placement)", double(slN), double(i - slAt));
    ++slN;
  }
  check(slN == 4 && slCtl == 0, "Street 181 standard: four instances, none on the control", double(slN), double(slCtl));
  check(outA.size() == outB.size() && std::equal(outA.begin(), outA.end(), outB.begin(), same), "placement outside the stretch changed",
        double(outA.size()), double(outB.size()));
  check(medA == es.addedInstances && medB == es.removedInstances, "median instances not all ours", double(medA), double(medB));
  check(st.instances + es.removedInstances == st0.instances + es.addedInstances + 4, "instance ledger: rows plus the Street 181 four",
        double(st.instances), double(st0.instances));
  size_t solOutA = 0, solOutB = 0, slSolid = 0, slSolidCtl = 0;
  for (const auto& s : solids) if (!f.inMedian(s.p)) {
    if (length(s.p - seat) < 1e-4f) {
      ++slSolid;
      check(s.kind == LandscapeSolidKind::Lamp && s.radius == sl::kSolidR, "Street 181 contact kind and radius", double(s.radius));
      continue;
    }
    ++solOutA;
  }
  for (const auto& s : solids0) if (!f.inMedian(s.p)) { ++solOutB; slSolidCtl += std::hypot(s.p.x - seat.x, s.p.z - seat.z) < .5f; }
  check(slSolid == 1 && slSolidCtl == 0, "Street 181 standard: one Lamp solid, none on the control", double(slSolid), double(slSolidCtl));
  check(solOutA == solOutB, "solids outside the stretch changed", double(solOutA), double(solOutB));

  // ---- the rows: all surveyed palms and standards, two triples
  check(es.palms == std::size(ed::kPalms) && es.vetoedPalms.empty(), "palms placed", double(es.palms), double(es.vetoedPalms.size()));
  check(es.lamps == std::size(ed::kLamps) && es.vetoedLamps.empty(), "standards placed", double(es.lamps), double(es.vetoedLamps.size()));
  check(es.triples == 2, "triple standards", double(es.triples));
  for (int i : es.vetoedPalms) std::fprintf(stderr, "  vetoed palm s%.1f\n", ed::kPalms[i].s);
  for (int i : es.vetoedLamps) std::fprintf(stderr, "  vetoed standard s%.0f\n", ed::kLamps[i].s);
  size_t solidPalms = 0, solidLamps = 0;
  for (const auto& s : solids) if (f.inMedian(s.p)) {
    solidPalms += s.kind == LandscapeSolidKind::PalmTrunk; solidLamps += s.kind == LandscapeSolidKind::Lamp;
    check(s.kind == LandscapeSolidKind::PalmTrunk || s.kind == LandscapeSolidKind::Lamp, "foreign solid left in median");
  }
  check(solidPalms == es.palms && solidLamps == es.lamps, "one Motion contact per stem and pole", double(solidPalms), double(solidLamps));
  // ---- standards: undressed double swan-neck plus the shared dressing on every pole, no banner panel left
  for (size_t i = 0; i < es.lampFeet.size(); ++i) {
    size_t at = 0, dressed = 0, banner = 0; float poleYaw = 1e9f, dressYaw = -1e9f;
    for (const auto& o : planted.objects) {
      if (length(o.p - es.lampFeet[i]) > 1e-4f) continue;
      ++at;
      if (o.mesh >= nm) { ++dressed; dressYaw = o.yaw; check(o.scale.x == ed::kLampScale && o.scale.y == ed::kLampScale, "dressing scale"); continue; }
      for (const Vertex& v : planted.meshes[o.mesh].v) if (v.mat == Sign) { ++banner; break; }
      if (o.nearD == 0 && o.farD == 95 && poleYaw > 1e8f) poleYaw = o.yaw;   // the double comes first
    }
    check(at == (ed::kLamps[i].triple ? 6u : 4u) && dressed == 2 && banner == 0, "standard dressing", ed::kLamps[i].s, double(at * 100 + dressed * 10 + banner));
    check(std::fabs(std::remainder(dressYaw - poleYaw, 6.2831853f)) < 1e-4f, "dressing turns with its pole", ed::kLamps[i].s);
  }

  // ---- survey fit, heights, alternation and spacing
  TerrainField ground(map);
  float worstGround = -1e9f, worstLampGround = -1e9f, minEdge = 1e9f, minLampEdge = 1e9f, minLow = 1e9f, minSign = 1e9f, minSolid = 1e9f;
  float hMin = 1e9f, hMax = -1e9f, fit = 0;
  // every mapped carriageway near the stretch (the chain, both opposite ways, slip 1028088160, the roundabout)
  struct Road { std::vector<Vec3> pts; float half; };
  std::vector<Road> roads;
  for (const Way& w : map.ways) {
    if (w.get("pearl") != "road" || w.pts.size() < 2) continue;
    bool nearStretch = false;
    for (Vec3 v : w.pts) { float s = 0, d = 0; if (f.local(v, s, d) && s > 1600 && s < 2800 && std::fabs(d) < 35) nearStretch = true; }
    if (!nearStretch) continue;
    Road r{w.pts, surveyedRoadWidth(w) * .5f};
    if (w.closed) r.pts.push_back(w.pts.front());
    roads.push_back(std::move(r));
  }
  const auto edge = [&](Vec3 p) {
    float best = 1e9f;
    for (const Road& r : roads) for (size_t k = 1; k < r.pts.size(); ++k) {
      float t; best = std::min(best, ed::Frame::segDist(p.x, p.z, r.pts[k - 1], r.pts[k], t) - r.half);
    }
    return best;
  };
  const auto edges = [&](Vec3 p, float& near, float& far) { near = far = edge(p); };
  const auto signs = signs::obstacles(signs::planSigns(map));
  const auto signGap = [&](Vec3 p, float r) {
    float g = 1e9f;
    for (const auto& o : signs) g = std::min(g, std::hypot(p.x - o.p.x, p.z - o.p.z) - o.radius - r);
    return g;
  };
  const auto solidGap = [&](Vec3 p, float r) {
    float g = 1e9f;
    for (const auto& o : solids) { const float d = std::hypot(p.x - o.p.x, p.z - o.p.z); if (d > 1e-3f) g = std::min(g, d - o.radius - r); }
    return g;
  };
  // locate the palm LOD0 instances (first of each triple at the foot)
  std::vector<const Instance*> lod0(es.palmFeet.size(), nullptr);
  for (const auto& o : planted.objects)
    for (size_t i = 0; i < es.palmFeet.size(); ++i)
      if (o.nearD == 0 && o.farD == 52 && length(o.p - es.palmFeet[i]) < 1e-4f) lod0[i] = &o;
  for (size_t i = 0; i < es.palmFeet.size(); ++i) {
    const Vec3 q = es.palmFeet[i]; const auto& t = ed::kPalms[i];
    float s = 0, d = 0; f.local(q, s, d);
    fit = std::max(fit, std::hypot(s - t.s, d - t.d));
    check(lod0[i] != nullptr, "palm LOD0 instance", t.s);
    if (!lod0[i]) continue;
    const Mesh& m = planted.meshes[lod0[i]->mesh];
    Vec3 lo, hi; Geo::bounds(m, lo, hi);
    const float top = q.y + hi.y * lod0[i]->scale.y, foot = q.y + lo.y * lod0[i]->scale.y, g = ground.height(q.x, q.z);
    hMin = std::min(hMin, top); hMax = std::max(hMax, top);
    check(std::fabs(top - t.peak) < .05f, "crown tip height", t.s, top);
    check(foot <= g + .01f, "palm stem floats", t.s, foot - g);
    check(q.y >= g - .3f, "palm seat buried", t.s, q.y - g);
    worstGround = std::max(worstGround, foot - g);
    float n, fr; edges(q, n, fr);
    minEdge = std::min({minEdge, n, fr});
    // low fronds below 4.5 m stay out of both carriageways (0.3 m margin)
    for (const Vertex& v : m.v) {
      if (v.p.y * lod0[i]->scale.y > 4.5f) continue;
      float a, b; edges(place(*lod0[i], v.p), a, b);
      minLow = std::min({minLow, a, b});
    }
    minSign = std::min(minSign, signGap(q, .4f));
    minSolid = std::min(minSolid, solidGap(q, .33f * es.palmWidth[i]));
  }
  for (size_t i = 0; i < es.lampFeet.size(); ++i) {
    const Vec3 q = es.lampFeet[i];
    float n, fr; edges(q, n, fr);
    minLampEdge = std::min({minLampEdge, n, fr});
    // plinth bottom (-0.05 local) on the eastlawn grade (+0.17) or the present ground, whichever is higher
    const float g = ground.height(q.x, q.z), bottom = q.y - .05f * ed::kLampScale;
    worstLampGround = std::max(worstLampGround, bottom - std::max(g, .17f));
    check(bottom <= std::max(g, .17f) + .01f, "standard base floats", ed::kLamps[i].s, bottom - g);
    minSign = std::min(minSign, signGap(q, .3f));
    minSolid = std::min(minSolid, solidGap(q, .275f));
  }
  check(fit < .05f, "station fit", fit);
  check(hMin >= 8.95f && hMax <= 12.05f, "crown height range", hMin, hMax);
  check(minEdge >= 2.5f, "trunk to carriageway edge", minEdge);
  check(minLampEdge >= 1.2f, "pole to carriageway edge", minLampEdge);
  check(minLow >= .3f, "low fronds over a lane", minLow);
  check(minSign >= .8f, "sign clearance", minSign);
  check(minSolid >= .8f, "fixture spacing", minSolid);
  // alternation: two offset lines either side of -7.2 (west) / -7.3 (east)
  int west[2] = {0, 0}, east[2] = {0, 0};
  for (const auto& t : ed::kPalms) (t.s < 2200 ? west : east)[t.d < (t.s < 2200 ? -7.2f : -7.3f)]++;
  check(west[0] >= 8 && west[1] >= 8 && east[0] >= 8 && east[1] >= 8, "both offset lines used");
  // lamp spacing about 46 m along each side of the circle
  for (size_t i = 1; i < std::size(ed::kLamps); ++i) {
    const float gap = ed::kLamps[i].s - ed::kLamps[i - 1].s;
    if (ed::kLamps[i - 1].s < 2200 && ed::kLamps[i].s > 2200) continue;
    if (i + 1 == std::size(ed::kLamps)) { check(gap > 30 && gap < 50, "splitter nose standard", ed::kLamps[i].s, gap); continue; }
    check(gap > 40 && gap < 50, "standard rhythm", ed::kLamps[i].s, gap);
  }

  std::printf("EastDates: %zu dates, %zu standards (%zu triple), removed %zu generic instances (%zu palms, %zu trees, %zu lamps, %zu low) and %zu solids, added %zu\n",
              es.palms, es.lamps, es.triples, es.removedInstances, es.removedPalms, es.removedTrees, es.removedLamps, es.removedLow, es.removedSolids, es.addedInstances);
  std::printf("Landscape %zu -> %zu instances (cap <64700), %zu -> %zu bytes (cap %u), dressing %zu B\n", st0.instances, st.instances, st0.meshBytes, st.meshBytes, 35u * 1048576u, dressBytes);
  std::printf("Street 181 standard s%.1f d%.2f at (%.3f, %.4f, %.3f) yaw %.4f: %zu instances, %zu solid outside the stretch, control %zu / %zu\n",
              sl::kS, sl::kD, seat.x, seat.y, seat.z, sv.yaw, slN, slSolid, slCtl, slSolidCtl);
  std::printf("tips %.2f..%.2f m, station fit %.3f m, trunk-kerb min %.2f m, pole-kerb min %.2f m, low fronds min %.2f m, signs min %.2f m, fixtures min %.2f m\n",
              hMin, hMax, fit, minEdge, minLampEdge, minLow, minSign, minSolid);
  std::printf("stem foot vs ground max %+.3f m, plinth vs max(ground,.17) max %+.3f m, turned %zu, trimmed %zu, signs %zu\n",
              worstGround, worstLampGround, es.turned, es.trimmed, signs.size());
  for (size_t i = 0; i < es.lampFeet.size(); ++i) {
    const Vec3 q = es.lampFeet[i];
    std::printf("  standard s%.0f ground %+.3f\n", ed::kLamps[i].s, ground.height(q.x, q.z));
  }
  // ---- the last reach: rows, contacts and clearances, then the tail-only control keeps the whole prior section
  const auto reach = [&](Vec3 p) { float s = 0, d = 0; return f.inMedian(p) && f.local(p, s, d) && s > ed::kEast1; };
  size_t reachPalms = 0, reachLamps = 0, reachSolids = 0, reachOther = 0;
  for (const auto& t : ed::kPalms) reachPalms += t.s > ed::kEast1;
  for (const auto& L : ed::kLamps) reachLamps += L.s > ed::kEast1;
  for (const auto& s : solids) if (reach(s.p)) ++reachSolids;
  for (size_t i = 0; i < es.palmFeet.size(); ++i) if (ed::kPalms[i].s > 2655) {
    const Vec3 q = es.palmFeet[i]; float n, fr; edges(q, n, fr);
    std::printf("  date s%.2f d%.2f tip %.2f kerb %.2f ground %+.3f stem foot %+.3f reach %d\n", ed::kPalms[i].s, ed::kPalms[i].d, ed::kPalms[i].peak, n,
                ground.height(q.x, q.z), q.y - .25f * es.palmScaleY[i], int(reach(q)));
  }
  for (size_t i = 0; i < es.lampFeet.size(); ++i) if (ed::kLamps[i].s > ed::kEast1) {
    float n, fr; edges(es.lampFeet[i], n, fr); check(reach(es.lampFeet[i]), "reach standard outside the reach", ed::kLamps[i].s);
    std::printf("  standard s%.2f d%.2f kerb %.2f fixtures %.2f\n", ed::kLamps[i].s, ed::kLamps[i].d, n, solidGap(es.lampFeet[i], .275f));
  }
  check(reachSolids == reachLamps + reachPalms, "reach contacts: one per new stem and pole (2659.3 sits before kEast1)", double(reachSolids));
  MapData tc = map;
  way(tc, ed::kTail.id)->tags["surface"] = "concrete";
  check(ed::frame(tc).ok && !ed::frame(tc).last, "tail control registers the prior section only");
  Scene tailCtl; buildLandscape(tailCtl, tc);
  const ed::Stats et = ed::stats();
  check(et.registered && !et.last && et.unreached == reachLamps + reachPalms && et.vetoedPalms.empty() && et.vetoedLamps.empty(),
        "tail control: prior rows all placed, reach rows skipped", double(et.unreached));
  check(et.palms + reachPalms == es.palms && et.lamps + reachLamps == es.lamps, "tail control row counts", double(et.palms), double(et.lamps));
  // The tail surface now disables SignVerge too. Isolate that independent right-hand
  // pass with the same inert tag as SignVergeTest, then compare both sides separately.
  MapData vergeCtl = map;
  way(vergeCtl, signverge::kGuards[2].id)->tags["note"] = "control";
  check(signverge::present(map) && !signverge::present(tc) && !signverge::present(vergeCtl)
        && ed::frame(vergeCtl).ok && ed::frame(vergeCtl).last, "independent verge and median controls");
  Scene withTail; buildLandscape(withTail, vergeCtl);
  std::vector<Instance> keepA, keepB, reachA, reachB;
  for (const auto& o : planted.objects) if (reach(o.p)) reachA.push_back(o);
  for (const auto& o : withTail.objects) (reach(o.p) ? reachB : keepA).push_back(o);
  check(!reachA.empty() && reachA.size() == reachB.size() && std::equal(reachA.begin(), reachA.end(), reachB.begin(), same),
        "the right verge changed the median reach", double(reachA.size()), double(reachB.size()));
  for (const auto& o : tailCtl.objects) if (!reach(o.p)) keepB.push_back(o); else reachOther += 1;
  check(keepA.size() == keepB.size() && std::equal(keepA.begin(), keepA.end(), keepB.begin(), same), "tail loss changed anything outside the reach",
        double(keepA.size()), double(keepB.size()));
  std::printf("last reach: %zu dates, %zu standards, %zu contacts; generic retired there %zu (%zu instances on the tail control); tail control %zu dates %zu standards, %zu skipped\n",
              reachPalms, reachLamps, reachSolids, es.removedInstances - et.removedInstances, reachOther, et.palms, et.lamps, et.unreached);
  if (fails) { std::fprintf(stderr, "%d failures\n", fails); return 1; }
  std::puts("EastDates OK");
  return 0;
}
