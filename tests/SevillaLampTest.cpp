// The dressed double standard at the Street 181 mouth (docs/SevillaLamp.md). Drive 23, Q_8658..Q_8666, levelled Q_8664.
// Builds Landscape on the shipped map and on a control whose only change is a tag this registration alone reads, then
// checks: one standard on the shared kit and dressing (no new mesh, no duplicate), the 21 east median standards and their
// counters unchanged, the seat on the raised pavers 1.2 m or more from asphalt on the built Roads mesh, no lamp vertex
// below 4.5 m over a carriageway, every eye-to-disc ray of the 80/60 board clear of it out to 30 m from both lanes,
// clearance to sign contacts and other solids, its Motion contact, a clean lane pass and its night emitter.
#include "SevillaLamp.hpp"
#include "EastBaskets.hpp"
#include "EastDates.hpp"
#include "EastSpeed.hpp"
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "NightLights.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "WorldObstacles.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace pearl;
namespace sl = pearl::sevillalamp;
namespace ed = pearl::eastdates;
namespace es = pearl::signs::eastspeed;
namespace {
int fails = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
  if (ok) return;
  std::fprintf(stderr, "FAIL %s (%.4f, %.4f)\n", what, a, b);
  ++fails;
}
Way* way(MapData& m, int64_t id) { for (Way& w : m.ways) if (w.id == id) return &w; return nullptr; }
float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
bool same(const Instance& a, const Instance& b) { return !std::memcmp(&a, &b, sizeof a); }
struct Tri { Vec3 a, b, c; uint32_t mat; };
void collect(std::vector<Tri>& out, const Scene& s, Vec3 at, float range, const Instance* only = nullptr) {
  for (const auto& o : s.objects) {
    if (only ? &o != only : (o.nearD != 0 || (o.p.x != 0 && flat(o.p, at) > range + 150))) continue;
    const Mesh& m = s.meshes[o.mesh];
    geo_detail::Rot rot(o.yaw, o.pitch, o.roll);
    auto w = [&](Vec3 p) { return o.p + rot({p.x * o.scale.x, p.y * o.scale.y, p.z * o.scale.z}); };
    for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
      Vec3 a = w(m.v[m.i[i]].p), b = w(m.v[m.i[i + 1]].p), c = w(m.v[m.i[i + 2]].p);
      if (std::min({a.x, b.x, c.x}) > at.x + range || std::max({a.x, b.x, c.x}) < at.x - range ||
          std::min({a.z, b.z, c.z}) > at.z + range || std::max({a.z, b.z, c.z}) < at.z - range) continue;
      out.push_back({a, b, c, m.v[m.i[i]].mat});
    }
  }
}
float cast(const std::vector<Tri>& f, Vec3 eye, Vec3 dir, uint32_t* mat = nullptr) {
  float best = 1e9f;
  for (const Tri& t : f) {
    Vec3 u = t.b - t.a, v = t.c - t.a, h = cross(dir, v), d = eye - t.a, q = cross(d, u);
    float det = dot(u, h); if (std::fabs(det) < 1e-12f) continue;
    float b = dot(d, h) / det, c = dot(dir, q) / det, k = dot(v, q) / det;
    if (b >= -1e-5f && c >= -1e-5f && b + c <= 1 + 1e-5f && k > 0 && k < best) { best = k; if (mat) *mat = t.mat; }
  }
  return best;
}
size_t emittersNear(const Scene& s, Vec3 p) {
  std::vector<render::NightEmitter> out; render::night_detail::collect(s, out);
  return size_t(std::count_if(out.begin(), out.end(), [&](const render::NightEmitter& e) { return std::hypot(e.centre.x - p.x, e.centre.z - p.z) < 2.5f; }));
}
}  // namespace

int main() {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  MapData map = loadMap("assets/pearl.map");
  check(sl::registered(map), "registration on the shipped map");
  MapData ctl = map; way(ctl, sl::kApproach)->tags["surface"] = "concrete";   // Landscape reads no other surface here
  check(!sl::registered(ctl) && ed::frame(ctl).ok, "control: approach fails, east median frame holds");
  for (int k = 0; k < 4; ++k) {   // every other guard on the approach
    MapData m = map; Way* w = way(m, sl::kApproach);
    if (k == 0) w->pts[1].x += .1f; else if (k == 1) w->tags["lanes"] = "3"; else if (k == 2) w->tags["bridge"] = "yes"; else w->pts.push_back(w->pts[1]);
    check(!sl::registered(m), "approach guard", k);
  }
  { MapData m = map; way(m, 151530020)->tags["surface"] = "concrete"; check(!sl::registered(m), "westbound guard"); }

  Scene before; buildLandscape(before, ctl);
  const LandscapeStats st0 = landscapeStats(); const auto solids0 = landscapeSolids(); const ed::Stats es0 = ed::stats();
  check(!sl::stats().placed, "control placed the standard");
  Scene scene; buildLandscape(scene, map);
  const LandscapeStats st = landscapeStats(); const auto solids = landscapeSolids(); const ed::Stats& e = ed::stats();
  const sl::Stats s = sl::stats();
  check(s.registered && s.placed, "standard placed", 0, 0); if (!s.placed) std::fprintf(stderr, "  veto %s\n", s.veto);
  std::printf("  mapped road clearance %.3f m\n", s.mappedClear);
  if (!s.placed) return 1;
  const Vec3 q = s.foot;

  // ---- the east median rows, their counters and every other instance and solid unchanged
  check(e.lamps == 24 && es0.lamps == 24 && e.vetoedLamps.empty() && e.palms == es0.palms && e.addedInstances == es0.addedInstances &&
        e.removedInstances == es0.removedInstances && e.removedSolids == es0.removedSolids, "east median counters");
  for (size_t i = 0; i < e.lampFeet.size() && i < es0.lampFeet.size(); ++i) check(length(e.lampFeet[i] - es0.lampFeet[i]) == 0, "east standard moved", double(i));
  check(scene.meshes.size() == before.meshes.size() && st.meshBytes == st0.meshBytes, "no new mesh", double(scene.meshes.size()), double(before.meshes.size()));
  std::vector<Instance> rest; size_t ours = 0;
  for (const auto& o : scene.objects) (length(o.p - q) == 0 ? ++ours : (rest.push_back(o), 0));
  check(ours == 4 && st.instances == st0.instances + 4 && st.lamps == st0.lamps + 1, "four instances, one lamp", double(ours), double(st.instances - st0.instances));
  check(rest.size() == before.objects.size() && std::equal(rest.begin(), rest.end(), before.objects.begin(), same), "other instances changed");
  size_t solidOurs = 0;
  for (const auto& o : solids) if (length(o.p - q) < 1e-4f) { ++solidOurs; check(o.kind == LandscapeSolidKind::Lamp && o.radius == sl::kSolidR, "contact kind"); }
  check(solidOurs == 1 && solids.size() == solids0.size() + 1, "one Lamp solid", double(solidOurs));

  // ---- same kit pole and dressing as the 1684 standard, half turned against it, nothing doubled
  const Instance *poleNear = nullptr, *dressNear = nullptr; float yaw1684 = 0;
  std::vector<uint32_t> kit1684;
  for (const auto& o : scene.objects) if (length(o.p - e.lampFeet[0]) == 0) { kit1684.push_back(o.mesh); if (o.mesh == s.pole[0]) yaw1684 = o.yaw; }
  for (const auto& o : scene.objects) if (length(o.p - q) == 0) {
    check(std::find(kit1684.begin(), kit1684.end(), o.mesh) != kit1684.end(), "mesh not shared with 1684");
    check(o.scale.x == ed::kLampScale && o.scale.y == ed::kLampScale && o.scale.z == ed::kLampScale && o.yaw == s.yaw, "scale and yaw");
    if (o.mesh == s.pole[0]) { poleNear = &o; check(o.nearD == 0 && o.farD == 95, "pole near band"); }
    if (o.mesh == s.pole[1]) check(o.nearD == 89 && o.farD == 560, "pole far band");
    if (o.mesh == s.dress[0]) { dressNear = &o; check(o.nearD == eastbaskets::kNear0 && o.farD == eastbaskets::kNear1, "dressing near band"); }
    if (o.mesh == s.dress[1]) check(o.nearD == eastbaskets::kFar0 && o.farD == eastbaskets::kFar1, "dressing far band");
  }
  check(poleNear && dressNear && s.dress[0] != s.dress[1], "pole and dressing present");
  if (!poleNear || !dressNear) return 1;
  check(std::cos(s.yaw - yaw1684) < -.99f, "alternates with the 1684 standard", std::cos(s.yaw - yaw1684));
  size_t dupes = 0;
  for (const auto& o : scene.objects) if (flat(o.p, q) < 6.f && length(o.p - q) > 0 && std::find(kit1684.begin(), kit1684.end(), o.mesh) != kit1684.end()) ++dupes;
  check(dupes == 0, "another standard within 6 m", double(dupes));
  const auto sd = es::station(q);
  check(std::fabs(sd.s - sl::kS) < .02f && std::fabs(sd.d - sl::kD) < .02f && std::fabs(sd.s - 1636.898f) <= 2.f, "station", sd.s, sd.d);

  // ---- support and asphalt clearance on the built Roads and Terrain
  Scene roads, terrain; buildRoads(roads, map); buildTerrain(terrain, map);
  std::vector<Tri> ground; collect(ground, roads, q, 3.f); collect(ground, terrain, q, 3.f);
  const Vec3 up{0, 1, 0};
  Vec3 lo, hi; Geo::bounds(scene.meshes[s.pole[0]], lo, hi);
  float plinth = 0;
  for (const Vertex& v : scene.meshes[s.pole[0]].v) if (v.p.y < .3f) plinth = std::max(plinth, std::hypot(v.p.x, v.p.z) * ed::kLampScale);
  float pLo = 1e9f, pHi = -1e9f;
  for (int k = 0; k <= 16; ++k) {
    const Vec3 p = q + right(float(k) * .3926991f) * (k ? plinth : 0.f);
    uint32_t mat = Count; const float top = p.y + 3 - cast(ground, p + up * 3, -up, &mat);
    pLo = std::min(pLo, top); pHi = std::max(pHi, top);
    check(mat == Pavers, "plinth not on the median pavers", k, mat);
  }
  check(q.y - pHi < .008f && pLo - q.y < .03f && q.y + lo.y * ed::kLampScale < pLo, "seat level, plinth bottom buried", pLo, pHi);
  float asphalt = 9;
  for (int a = 0; a < 360; a += 2)
    for (float r = 0; r < asphalt; r += .01f) {
      const Vec3 p = q + right(float(a) * .01745329f) * r; uint32_t mat = Count;
      cast(ground, p + up * 3, -up, &mat);
      if (mat == Asphalt) { asphalt = r; break; }
    }
  RoadFootprint fp(map);
  float fpGap[2] = {9, 9};
  const Vec3 across = right(es::yawOf(es::approachDir()));
  for (int k = 0; k < 2; ++k) { float g = 0; while (g < 9 && !fp.onCarriageway(q.x + across.x * g * (k ? -1 : 1), q.z + across.z * g * (k ? -1 : 1))) g += .01f; fpGap[k] = g; }
  check(asphalt >= 1.2f && fpGap[0] >= 1.2f && fpGap[1] >= 1.2f, "1.2 m to asphalt", asphalt, std::min(fpGap[0], fpGap[1]));
  float lowReach = 9; size_t low = 0;
  for (const Instance* o : {poleNear, dressNear}) {
    std::vector<Tri> f; collect(f, scene, q, 30.f, o);
    for (const Tri& t : f) for (Vec3 v : {t.a, t.b, t.c}) {
      if (v.y > q.y + 4.5f) continue;
      ++low; check(!fp.onCarriageway(v.x, v.z) && !fp.inTrench(v.x, v.z), "vertex below 4.5 m over a lane");
      lowReach = std::min(lowReach, asphalt - flat(v, q));
    }
  }

  // ---- the 80/60 disc face: no eye ray from either lane, 5 to 30 m before it, touches the standard
  std::vector<Tri> lamp; collect(lamp, scene, q, 30.f, poleNear); collect(lamp, scene, q, 30.f, dressNear);
  const auto seats = es::seats();
  const Vec3 dp = seats[0].p, front = -forward(seats[0].yaw), east = right(seats[0].yaw);
  size_t rays = 0, hit = 0; std::vector<int> far;
  for (float d : {-2.065f, -1.7f, 1.335f, 1.7f})
    for (float back = 5; back <= 60; back += 2.5f) {
      Vec3 eye = es::frame(1645.f - back, d); eye.y = 1.635f; int n = 0;
      for (float x = -.42f; x <= .42f; x += .03f) for (float y = -.42f; y <= .42f; y += .03f) {
        if (x * x + y * y > .42f * .42f) continue;
        const Vec3 target = dp + east * x + up * (es::centre + y) + front * .09f, dir = unit(target - eye);
        const bool blocked = cast(lamp, eye, dir) < length(target - eye);
        if (back <= 30) { ++rays; hit += blocked; } else n += blocked;
      }
      if (back > 30) far.push_back(n);
    }
  check(hit == 0, "standard in front of the disc face", double(hit), double(rays));

  // ---- clearances: sign contacts, other Landscape solids and geometry
  const auto signs = signs::obstacles(signs::planSigns(map));
  float signGap = 1e9f, solidGap = 1e9f, geoGap = 1e9f;
  for (const auto& o : signs) signGap = std::min(signGap, flat(q, o.p) - o.radius - sl::kSolidR);
  for (const auto& o : solids) if (length(o.p - q) > 1e-4f) solidGap = std::min(solidGap, flat(q, o.p) - o.radius - sl::kSolidR);
  { std::vector<Tri> other; for (const auto& o : scene.objects) if (o.nearD == 0 && length(o.p - q) > 0 && flat(o.p, q) < 40) collect(other, scene, q, 2.f, &o);
    for (const Tri& t : other) for (Vec3 v : {t.a, t.b, t.c}) if (v.y < q.y + 5) geoGap = std::min(geoGap, flat(v, q)); }
  check(signGap >= .8f && solidGap >= .8f && geoGap >= 1.5f, "clearance", signGap, std::min(solidGap, geoGap));

  // ---- Motion: the contact is in the world set, both lanes pass clean
  Motion car; car.init(map); car.setTrafficDensity(0); applyWorldFixtures(car, map);
  const auto fixtureCount = std::count_if(car.fixtures().begin(), car.fixtures().end(), [&](const Fixture& f) { return flat(f.p, q) < 1e-3f; });
  std::printf("  Motion fixtures %zu, at the seat %ld, in lane %llu\n", car.fixtures().size(), long(fixtureCount), (unsigned long long)car.fixtureStats().inLane);
  check(fixtureCount == 1, "Motion contact", double(fixtureCount));
  { Motion solo; solo.init(map); check(solo.setFixtures({fixtureOf({q, sl::kSolidR, LandscapeSolidKind::Lamp})}) == 1 && solo.fixtureStats().inLane == 0, "contact refused as in-lane"); }
  for (float d : {-1.7f, 1.7f}) {
    car.reset(es::frame(1618.f, d), es::yawOf(es::approachDir()));
    Controls c; c.throttle = .5f; int i = 0;
    for (; i < 2400 && es::station(car.player().p).s < 1662; ++i) car.step(1.f / 120, c);
    check(es::station(car.player().p).s >= 1662 && !car.telemetry().hits && !car.fixtureStats().contacts, "lane pass", d);
  }
  // ---- night: one more lamp pool here, the same as on the 1684 standard
  const size_t night = emittersNear(scene, q), night0 = emittersNear(before, q), night1684 = emittersNear(scene, e.lampFeet[0]);
  check(night >= 1 && night == night1684 && night0 == 0, "night emitter", double(night), double(night1684));

  std::printf("SevillaLamp: s %.3f d %.3f at (%.3f, %.4f, %.3f) yaw %.4f, 1684 yaw %.4f\n", sd.s, sd.d, q.x, q.y, q.z, s.yaw, yaw1684);
  std::printf("  pavers %.4f..%.4f under plinth r %.3f; asphalt %.3f m (Roads mesh), footprint %.3f / %.3f m; low vertices %zu, reach margin %.3f m\n",
              pLo, pHi, plinth, asphalt, fpGap[0], fpGap[1], low, lowReach);
  std::printf("  disc rays 5-30 m blocked %zu/%zu; 32.5-60 m blocked per eye:", hit, rays);
  for (int n : far) std::printf(" %d", n);
  std::printf("\n  sign contact gap %.3f m, Landscape solid gap %.3f m, other Landscape geometry below 5 m nearest %.3f m (2 m search); instances %zu -> %zu, lamps %zu -> %zu, bytes %zu; night %zu\n",
              signGap, solidGap, geoGap, st0.instances, st.instances, st0.lamps, st.lamps, st.meshBytes, night);
  if (fails) { std::fprintf(stderr, "%d failures\n", fails); return 1; }
  std::puts("SevillaLamp OK");
  return 0;
}
