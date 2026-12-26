// Park conversation on the eastern lawn (docs/ParkChat.md): the four standing adults from Drive 23 Q_9064 to Q_9074 on
// the real map over Terrain, Roads and Landscape, built through streetlife::buildStats as in the app. Checks the site
// control, separation, planted feet, grade against TerrainField and the ground mesh, clearance from roads, buildings,
// trunks, lamps, furniture and other people, and that the gestures do not move in step. Portable C++26; lane: test.
#include "ParkChat.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include "StreetLife.hpp"
#include "Terrain.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
using namespace pearl;
namespace pearl { void buildSigns(Scene&, const MapData&) {} }  // owned by the Signs worker; no-op here only
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
namespace {
constexpr float kPi = 3.14159265f;
float wrap(float a) { a = std::fmod(a, 2 * kPi); if (a > kPi) a -= 2 * kPi; if (a < -kPi) a += 2 * kPi; return a; }
float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
Vec3 place(const Instance& o, Vec3 v) {  // contract yaw only (pitch and roll are ignored for this low-detail clearance)
  v = {v.x * o.scale.x, v.y * o.scale.y, v.z * o.scale.z};
  float c = std::cos(o.yaw), s = std::sin(o.yaw);
  return o.p + Vec3{v.x * c - v.z * s, v.y, v.x * s + v.z * c};
}
float triDist(Vec3 p, Vec3 a, Vec3 b, Vec3 c) {  // plan distance from p to triangle abc
  auto e = [](Vec3 p, Vec3 a, Vec3 b) { return (b.x - a.x) * (p.z - a.z) - (b.z - a.z) * (p.x - a.x); };
  float d0 = e(p, a, b), d1 = e(p, b, c), d2 = e(p, c, a);
  if ((d0 >= 0 && d1 >= 0 && d2 >= 0) || (d0 <= 0 && d1 <= 0 && d2 <= 0)) return 0;
  auto sd = [](Vec3 p, Vec3 a, Vec3 b) { float dx = b.x - a.x, dz = b.z - a.z, l = dx * dx + dz * dz;
    float t = l > 0 ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / l, 0.f, 1.f) : 0.f; return std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t); };
  return std::min({sd(p, a, b), sd(p, b, c), sd(p, c, a)});
}
}  // namespace
int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  const auto M = parkchat::members(map);
  CHECK(M.size() == 4, "site control rejected the supplied map (%zu members)", M.size());
  if (M.size() != 4) { std::printf("parkchat: %d failures\n", fails); return 1; }
  Scene sc;
  buildTerrain(sc, map); buildRoads(sc, map); buildLandscape(sc, map);
  const size_t priorObjects = sc.objects.size();
  streetlife::Stats st = streetlife::buildStats(sc, map);
  TerrainField field(map);
  RoadFootprint fp(map);

  // dress, scale, yaw and spacing: four existing outfits, a loose ring facing in, shoulders clear, within 4 m of the survey
  std::set<int> outfits; std::set<float> scales; Vec3 mean{}, seenMean{};
  for (const auto& m : M) { outfits.insert(m.outfit); scales.insert(m.scale); mean += m.p * .25f; seenMean += m.seen * .25f; }
  CHECK(outfits == std::set<int>({0, 1, 3, 4}), "outfits are not white thobe, cream thobe, white shirt and navy polo");
  CHECK(scales.size() == 4 && *scales.rbegin() - *scales.begin() >= .05f && *scales.begin() >= .94f && *scales.rbegin() <= 1.06f, "scales not varied within adult range");
  CHECK(flat(seenMean, {941.92f, 0, -140.4f}) < .02f, "triangulated mean %.2f %.2f", seenMean.x, seenMean.z);
  CHECK(flat(mean, seenMean) <= 4.f, "group moved %.2f m", flat(mean, seenMean));
  float minSep = 1e9f, maxSep = 0;
  for (size_t i = 0; i < 4; i++) {
    CHECK(flat(M[i].p, M[i].seen) <= 4.f, "member %zu moved %.2f m", i, flat(M[i].p, M[i].seen));
    Vec3 d = mean - M[i].p; float toward = std::atan2(d.x, -d.z), off = std::fabs(wrap(M[i].yaw - toward));
    CHECK(off >= .08f && off <= .45f, "member %zu faces %.2f rad off the middle", i, off);
    for (size_t j = i + 1; j < 4; j++) {
      float s = flat(M[i].p, M[j].p); minSep = std::min(minSep, s); maxSep = std::max(maxSep, s);
      CHECK(std::fabs(wrap(M[i].yaw - M[j].yaw)) > .3f, "members %zu and %zu share a heading", i, j);
    }
  }
  CHECK(minSep >= .86f && maxSep <= 2.2f, "separation %.2f..%.2f m", minSep, maxSep);
  int talkers = 0; for (auto& m : M) talkers += m.talk != 0;
  CHECK(talkers == 2, "%d speaking", talkers);

  // grade: TerrainField grass, flat under each disc, the ground mesh at the same height
  float hiY = -1e9f, loY = 1e9f, meshTop[4] = {-100, -100, -100, -100}; uint32_t meshMat[4] = {Count, Count, Count, Count};
  for (size_t i = 0; i < 4; i++) for (int k = 0; k <= 8; k++) {
    float a = 2 * kPi * k / 8, r = k == 8 ? 0.f : .45f, x = M[i].p.x + r * std::cos(a), z = M[i].p.z + r * std::sin(a);
    CHECK(field.kind(x, z) == Ground::Grass, "member %zu: terrain kind %d at r %.2f", i, int(field.kind(x, z)), r);
    float h = field.height(x, z); hiY = std::max(hiY, h); loY = std::min(loY, h);
    CHECK(!fp.onPaved(x, z, .6f) && !fp.onCarriageway(x, z, 0) && !fp.inTrench(x, z), "member %zu: road surface within 0.6 m", i);
    CHECK(!streetlife::inBuilding(x, z) && !streetlife::water(x, z), "member %zu: building or water", i);
  }
  std::printf("terrain height %.4f..%.4f, kGround %.4f\n", loY, hiY, parkchat::kGround);
  CHECK(hiY - loY <= .02f && std::fabs(parkchat::kGround - loY) <= .01f && std::fabs(parkchat::kGround - hiY) <= .01f, "grade %.3f..%.3f vs %.3f", loY, hiY, parkchat::kGround);

  // static scene: highest ground face under each member, and anything standing within the shoulder disc
  size_t solidsNear = 0; float nearestSolid = 1e9f; int nearestKind = -1;
  for (const auto& s : landscapeSolids()) for (const auto& m : M) {
    float d = flat(s.p, m.p) - s.radius; if (d < nearestSolid) { nearestSolid = d; nearestKind = int(s.kind); }
    if (d < .75f) solidsNear++;
  }
  std::printf("nearest landscape solid %.2f m clear (kind %d)\n", nearestSolid, nearestKind);
  CHECK(solidsNear == 0, "%zu trunks, lamps or benches within 0.75 m of a shoulder", solidsNear);
  size_t intrude = 0;
  for (size_t oi = 0; oi < priorObjects; oi++) {
    const Instance& o = sc.objects[oi];
    if (o.nearD > 30 || o.farD < 25) continue;   // only the band seen from the lane beside the lawn
    const Mesh& mesh = sc.meshes[o.mesh];
    for (size_t t = 0; t + 2 < mesh.i.size(); t += 3) {
      Vec3 a = place(o, mesh.v[mesh.i[t]].p), b = place(o, mesh.v[mesh.i[t + 1]].p), c = place(o, mesh.v[mesh.i[t + 2]].p);
      if (std::max({a.x, b.x, c.x}) < 939.f || std::min({a.x, b.x, c.x}) > 945.f || std::max({a.z, b.z, c.z}) < -143.f || std::min({a.z, b.z, c.z}) > -137.f) continue;
      float y0 = std::min({a.y, b.y, c.y}), y1 = std::max({a.y, b.y, c.y});
      for (size_t i = 0; i < 4; i++) {
        float d = triDist(M[i].p, a, b, c);
        if (d < 1e-4f && y1 - y0 < .02f && o.pitch == 0 && o.roll == 0) {
          // flat face under the member: interpolate the height
          float den = (b.z - c.z) * (a.x - c.x) + (c.x - b.x) * (a.z - c.z);
          if (std::fabs(den) > 1e-9f) {
            float u = ((b.z - c.z) * (M[i].p.x - c.x) + (c.x - b.x) * (M[i].p.z - c.z)) / den, v = ((c.z - a.z) * (M[i].p.x - c.x) + (a.x - c.x) * (M[i].p.z - c.z)) / den;
            float y = a.y * u + b.y * v + c.y * (1 - u - v);
            if (y < M[i].p.y + .3f && y > meshTop[i]) { meshTop[i] = y; meshMat[i] = mesh.v[mesh.i[t]].mat; }
          }
        }
        if (d < .36f && y1 > M[i].p.y + .06f && y0 < M[i].p.y + 1.95f) intrude++;
      }
    }
  }
  for (size_t i = 0; i < 4; i++) {
    std::printf("member %zu ground mesh %.4f mat %u\n", i, meshTop[i], meshMat[i]);
    CHECK(std::fabs(meshTop[i] - M[i].p.y) <= .015f && meshMat[i] == Grass, "member %zu stands at %.3f, mesh %.3f (mat %u)", i, M[i].p.y, meshTop[i], meshMat[i]);
  }
  CHECK(intrude == 0, "%zu static triangles inside a shoulder disc between 6 cm and head height", intrude);

  // actual people: all four survive the sweep exactly once, feet planted, aligned, others keep their distance
  auto P0 = streetlife::people(0);
  int idx[4] = {-1, -1, -1, -1};
  for (size_t k = 0; k < P0.size(); k++) for (size_t i = 0; i < 4; i++)
    if (P0[k].route < 0 && flat(P0[k].pelvis, M[i].p) < .005f) { CHECK(idx[i] < 0, "member %zu duplicated", i); idx[i] = int(k); }
  for (size_t i = 0; i < 4; i++) CHECK(idx[i] >= 0, "member %zu missing after the walkable sweep", i);
  if (fails) { std::printf("parkchat: %d failures\n", fails); return 1; }
  float closeOther = 1e9f, drift = 0, soleErr = 0, yawErr = 0;
  for (float t = 0; t <= 120.f; t += .25f) {
    auto P = streetlife::people(t);
    CHECK(P.size() == P0.size(), "population changed");
    for (size_t i = 0; i < 4; i++) {
      const auto& b = P[size_t(idx[i])];
      yawErr = std::max(yawErr, std::fabs(wrap(b.yaw - M[i].yaw)));
      CHECK(!b.walking && b.stance[0] && b.stance[1] && b.ground == M[i].p.y, "member %zu not standing at t %.2f", i, t);
      for (int f = 0; f < 2; f++) {
        drift = std::max(drift, flat(b.sole[f], P0[size_t(idx[i])].sole[f]));
        soleErr = std::max(soleErr, std::fabs(b.sole[f].y - b.ground));
      }
    }
    for (size_t k = 0; k < P.size(); k++) {
      bool member = false; for (int x : idx) member |= x == int(k);
      if (!member) for (const auto& m : M) closeOther = std::min(closeOther, flat(P[k].pelvis, m.p));
    }
  }
  std::printf("feet drift %.4f m, sole height %.4f m, yaw %.4f rad, nearest other person %.2f m\n", drift, soleErr, yawErr, closeOther);
  CHECK(drift <= .03f && soleErr <= .05f && yawErr <= 1e-4f, "feet not planted or heading drifts");
  CHECK(closeOther >= 2.5f, "another walker or group comes within %.2f m", closeOther);

  // cadence: mirror StreetLife's standing gesture (sin(1.6 t + seed % 13)) and sway (sin(0.7 t + seed % 97)); neither in nor against step
  int sp[2] = {-1, -1}, n = 0; for (size_t i = 0; i < 4; i++) if (M[i].talk) sp[n++] = idx[i];
  double sxy = 0, sxx = 0, syy = 0;
  for (float t = 41.f; t <= 60.f; t += .05f) {
    double a = std::sin(1.6 * t + sp[0] % 13), b = std::sin(1.6 * t + sp[1] % 13); sxy += a * b; sxx += a * a; syy += b * b;
  }
  double corr = sxy / std::sqrt(sxx * syy);
  CHECK(std::fabs(corr) <= .6, "speakers gesture in step at 41-60 s (correlation %.2f)", corr);
  for (int i = 0; i < 4; i++) for (int j = i + 1; j < 4; j++)
    CHECK(std::fabs(wrap(float(idx[i] % 97 - idx[j] % 97) * 1.f)) >= .5f, "members %d and %d sway in step", i, j);
  std::printf("people %zu at %d %d %d %d; speaker correlation %.2f over 41-60 s; seps %.2f..%.2f m\n", P0.size(), idx[0], idx[1], idx[2], idx[3], corr, minSep, maxSep);

  // stale map: a moved park vertex, a reshaped boulevard leg or a missing tag each disable the group in StreetLife too
  MapData moved = map, reshaped = map, untagged = map;
  for (auto& w : moved.ways) if (w.id == parkchat::kPark) w.pts[0].x += .05f;
  for (auto& w : reshaped.ways) if (w.id == parkchat::kRoad) w.pts.pop_back();
  for (auto& w : untagged.ways) if (w.id == parkchat::kPark) w.tags.erase("leisure");
  CHECK(parkchat::members(moved).empty() && parkchat::members(reshaped).empty() && parkchat::members(untagged).empty() && parkchat::members(MapData{}).empty(), "stale map still places the group");
  Scene s2; streetlife::buildStats(s2, moved);
  size_t left = 0; for (const auto& b : streetlife::people(0)) for (const auto& m : M) left += b.route < 0 && flat(b.pelvis, m.p) < .005f;
  CHECK(left == 0 && streetlife::people(0).size() + 4 == P0.size(), "stale map rebuild keeps %zu members", left);
  for (auto& note : st.notes) std::printf("streetlife note: %s\n", note.c_str());
  std::printf(fails ? "parkchat: %d failures\n" : "parkchat: all checks passed\n", fails);
  return fails ? 1 : 0;
}
