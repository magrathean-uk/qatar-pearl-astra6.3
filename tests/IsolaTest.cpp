// Isola Dana, Ras Saihan and the eastern beaches (docs/Isola.md). Portable C++23, lane test (Linux).
// Checks the extended survey box on the real map: stable per-kind order with the eastern additions appended,
// the continuous Ras Saihan causeway, ground and water under it, graph reach from Pearl Boulevard and back,
// the ten starts, and a hands-on virtual drive from the Pearl over the causeway to the Isola turning circle.
#include "Map.hpp"
#include "Motion.hpp"
#include "MotionRoad.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <vector>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static const Way* find(const MapData& m, long long id, const char* kind) {
  for (const auto& w : m.ways) if (w.id == id && w.get("pearl") == kind) return &w;
  return nullptr;
}
static float yawTo(Vec3 a, Vec3 b) { return std::atan2(b.x - a.x, -(b.z - a.z)); }
static bool same(Vec3 a, float x, float z) { return std::fabs(a.x - x) < 0.006f && std::fabs(a.z - z) < 0.006f; }

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  auto errs = validateMap(map);
  for (auto& e : errs) std::printf("invalid: %s\n", e.c_str());
  CHECK(errs.empty(), "map invalid");
  MapStats s = mapStats(map);
  std::printf("map: %zu ways, extent x %.1f..%.1f z %.1f..%.1f\n", s.ways, s.minX, s.maxX, s.minZ, s.maxZ);
  CHECK(s.ways == 6712, "ways %zu, expected 6712", s.ways);
  CHECK(s.maxX > 3400 && s.maxX <= 3600.01f, "east extent %.1f", s.maxX);   // skyline footprints may lie west of the box

  // ---- per-kind order: legacy (2600 crop) ways first in id order, eastern additions appended in id order
  const std::map<std::string, std::pair<size_t, std::vector<long long>>> tail = {
      {"land", {19, {}}},
      {"water", {124, {876260659, 876260666}}},
      {"beach", {45, {151514600, 151523703, 151523705, 151523707, 151523709, 151523713, 151523715, 151523716, 151523717}}},
      {"area", {666, {1081419002}}},
      {"road", {1866, {151514601, 151523681, 151523683, 151523685, 151523693, 151523694, 151523695, 151523696, 151523701, 151523702, 876260665}}},
      {"path", {1173, {}}},
      {"barrier", {74, {1252209063}}},
      {"building", {1096, {876260658, 876260660, 876260661, 876260662, 876260663, 876260664, 876260667, 876260668, 876260669, 876260670, 876260671, 876260672}}},
      {"buildingpart", {16, {}}}, {"skyline", {115, {}}},
      {"point", {1094, {1643270449, 4773740635}}},
  };
  std::map<std::string, std::vector<long long>> ids;
  std::vector<std::string> kindSeq;
  for (const auto& w : map.ways) {
    std::string k = w.get("pearl");
    if (kindSeq.empty() || kindSeq.back() != k) kindSeq.push_back(k);
    ids[k].push_back(w.id);
  }
  CHECK(kindSeq.size() == ids.size(), "kinds are not contiguous (%zu runs, %zu kinds)", kindSeq.size(), ids.size());
  for (const auto& [k, want] : tail) {
    const auto& v = ids[k];
    CHECK(v.size() == want.first, "%s count %zu, expected %zu", k.c_str(), v.size(), want.first);
    if (v.size() < want.second.size()) continue;
    size_t legacy = v.size() - want.second.size();
    for (size_t i = 0; i < want.second.size(); i++)
      CHECK(v[legacy + i] == want.second[i], "%s index %zu is %lld, expected appended %lld", k.c_str(), legacy + i, v[legacy + i], want.second[i]);
    for (size_t i = 1; i < legacy; i++) CHECK(v[i - 1] <= v[i], "%s legacy order broken at index %zu", k.c_str(), i);
  }
  std::printf("order: legacy prefixes sorted, %d eastern additions at the end of their kinds\n", 38);

  // ---- Ras Saihan: causeway bridge 251205915 meets 151514601 at its east abutment
  const Way* bridge = find(map, 251205915, "road");
  const Way* ras = find(map, 151514601, "road");
  const Way* west = find(map, 251205918, "road");
  CHECK(bridge && ras && west, "Ras Saihan ways missing");
  if (!bridge || !ras || !west) { std::printf("isola: %d failures\n", fails); return 1; }
  CHECK(isBridge(*bridge) && bridge->pts.size() == 6, "bridge 251205915 %zu points", bridge->pts.size());
  CHECK(same(bridge->pts.front(), 2344.58f, 1206.21f) && same(bridge->pts.back(), 2229.64f, 1232.03f), "bridge ends moved");
  CHECK(same(ras->pts.back(), 2344.58f, 1206.21f), "151514601 does not meet the bridge abutment");
  CHECK(same(ras->pts.front(), 3266.99f, -416.84f) && ras->pts.size() == 38, "151514601 east end or shape changed");
  // The junction with 151523695 is a gentle curve. A boundary node once put a 77 degree kink here.
  for (size_t i = 1; i + 1 < ras->pts.size(); i++) {
    Vec3 a = ras->pts[i] - ras->pts[i - 1], b = ras->pts[i + 1] - ras->pts[i];
    CHECK(a.x * b.x + a.z * b.z > 0.98f * std::hypot(a.x, a.z) * std::hypot(b.x, b.z),
          "unexpected sharp bend at %.2f %.2f", ras->pts[i].x, ras->pts[i].z);
  }
  CHECK(ras->get("name:en") == "Ras Saihan" && same(west->pts.front(), 2229.64f, 1232.03f), "Ras Saihan names or west joint");
  const Way* tc = find(map, 1643270449, "point");
  CHECK(tc && tc->get("highway") == "turning_circle" && same(tc->pts[0], ras->pts.front().x, ras->pts.front().z), "turning circle not at the end");
  const Way* isola = find(map, 4773740635, "point");
  CHECK(isola && isola->get("name") == "Isola Dana", "Isola Dana label missing");
  float rasLen = 0; for (size_t i = 1; i < ras->pts.size(); i++) rasLen += std::hypot(ras->pts[i].x - ras->pts[i - 1].x, ras->pts[i].z - ras->pts[i - 1].z);
  float brLen = 0; for (size_t i = 1; i < bridge->pts.size(); i++) brLen += std::hypot(bridge->pts[i].x - bridge->pts[i - 1].x, bridge->pts[i].z - bridge->pts[i - 1].z);
  std::printf("ras saihan: bridge %.1f m (2229.64,1232.03)-(2344.58,1206.21), road %.1f m to turning circle (3266.99,-416.84)\n", brLen, rasLen);

  // ---- land faces: the tip is island ground; nothing touches the new east frame
  int tipFaces = 0;
  for (const auto& w : map.ways) {
    if (w.get("pearl") != "land") continue;
    for (const auto& p : w.pts) CHECK(p.x < 3599.f, "land %lld touches the east frame", (long long)w.id);
    if (pointInRing(w.pts, isola->pts[0].x, isola->pts[0].z)) { tipFaces++; CHECK(w.get("pearl:mainland") == "no", "Isola tip tagged mainland"); }
  }
  CHECK(tipFaces == 1, "Isola Dana label on %d land faces", tipFaces);

  // ---- terrain: beaches, sea, ground along the road and water under the causeway span
  TerrainField field(map);
  int beachOk = 0;
  for (long long id : tail.at("beach").second) {
    const Way* b = find(map, id, "beach");
    if (!b) continue;
    Vec3 c{}; for (auto& p : b->pts) c += p; c = c / float(b->pts.size());
    bool hit = false;   // vertex mean, else a point a third of the way to each vertex
    if (pointInRing(b->pts, c.x, c.z) && field.kind(c.x, c.z) == Ground::Beach) hit = true;
    for (size_t i = 0; !hit && i < b->pts.size(); i++) {
      Vec3 q = c + (b->pts[i] - c) * 0.66f;
      if (pointInRing(b->pts, q.x, q.z) && field.kind(q.x, q.z) == Ground::Beach) hit = true;
    }
    CHECK(hit, "beach %lld not drawn as beach", id);
    beachOk += hit;
  }
  CHECK(field.sea(3550, 600) && field.sea(3500, -800) && field.sea(2400, -500), "open sea east of Isola");
  CHECK(!field.water(isola->pts[0].x, isola->pts[0].z), "Isola Dana label over water");
  int roadWet = 0, roadN = 0;
  for (size_t i = 1; i < ras->pts.size(); i++)
    for (float t = 0; t < 1; t += 0.25f) {
      Vec3 p = ras->pts[i - 1] + (ras->pts[i] - ras->pts[i - 1]) * t; roadN++;
      if (field.water(p.x, p.z)) { if (roadWet++ < 3) std::printf("  road over water at %.1f %.1f\n", p.x, p.z); }
    }
  CHECK(roadWet == 0, "151514601 runs over water at %d of %d samples", roadWet, roadN);
  CHECK(!field.water(2344.58f, 1206.21f) && !field.water(2229.64f, 1232.03f), "causeway abutment over water");
  int spanWet = 0;
  for (float t = 0.3f; t <= 0.7f; t += 0.1f) { Vec3 p = bridge->pts.back() + (bridge->pts.front() - bridge->pts.back()) * t; spanWet += field.sea(p.x, p.z); }
  std::printf("terrain: %d of 9 beaches, causeway span over sea at %d of 5 mid samples, road dry at %d samples\n", beachOk, spanWet, roadN);
  CHECK(spanWet >= 3, "causeway span is not over water");

  // ---- graph reach on shared nodes, one-ways honoured: Pearl Boulevard to the turning circle and back
  std::map<std::pair<long, long>, int> node;
  std::vector<std::vector<int>> adj;
  auto nid = [&](Vec3 p) {
    auto k = std::make_pair(std::lround(p.x * 100), std::lround(p.z * 100));
    auto it = node.find(k); if (it != node.end()) return it->second;
    node[k] = int(adj.size()); adj.emplace_back(); return int(adj.size()) - 1;
  };
  for (const auto& w : map.ways) {
    if (w.get("pearl") != "road" || !isDrivable(w)) continue;
    bool one = w.get("oneway") == "yes";
    for (size_t i = 1; i < w.pts.size(); i++) {
      int a = nid(w.pts[i - 1]), b = nid(w.pts[i]);
      adj[a].push_back(b); if (!one) adj[b].push_back(a);
    }
    if (w.closed && w.pts.size() > 2) { int a = nid(w.pts.back()), b = nid(w.pts.front()); adj[a].push_back(b); if (!one) adj[b].push_back(a); }
  }
  auto reach = [&](int from, int to) {
    std::vector<char> seen(adj.size()); std::queue<int> q; q.push(from); seen[from] = 1;
    while (!q.empty()) { int a = q.front(); q.pop(); if (a == to) return true; for (int b : adj[a]) if (!seen[b]) { seen[b] = 1; q.push(b); } }
    return false;
  };
  WayHit pb = nearestWay(map, -1815.4f, -243.8f, "road"), qa = nearestWay(map, -382.65f, -770.0f, "road");
  CHECK(pb.way >= 0 && qa.way >= 0, "Pearl Boulevard or Qanat start");
  if (pb.way >= 0 && qa.way >= 0) {
    int e = nid(map.ways[size_t(pb.way)].pts[size_t(pb.seg) + 1]), a = nid(map.ways[size_t(qa.way)].pts[size_t(qa.seg) + 1]), b = nid(ras->pts.front());
    bool entry = reach(e, b), there = reach(a, b), back = reach(b, a);
    std::printf("graph: Pearl Boulevard entry to Isola turning circle %s, Qanat Quartier there %s and back %s\n", entry ? "yes" : "no",
                there ? "yes" : "no", back ? "yes" : "no");
    CHECK(entry && there && back, "Isola not reachable both ways");
    for (long long id : tail.at("road").second) {
      const Way* r = find(map, id, "road");
      CHECK(r && reach(a, nid(r->pts.front())) && reach(nid(r->pts.back()), a), "new road %lld not connected", id);
    }
  }

  // ---- Motion: ten starts, a lane-following drive over the causeway to the turning circle, then autopilot
  Motion m; m.init(map);
  {
    std::ifstream in("assets/spawns.txt"); int n = 0, on = 0;
    for (std::string line; std::getline(in, line);) {
      if (line.empty() || line[0] == '#') continue;
      std::istringstream ls(line); Vec3 v; float yaw;
      if (!(ls >> v.x >> v.z >> yaw)) continue;
      n++; on += m.onRoad(v);
    }
    CHECK(n == 10 && on == 10, "starts on road %d of %d", on, n);
  }
  std::vector<Vec3> line;   // centreline: 251205918 east, bridge east, 151514601 to the turning circle
  for (int k = int(west->pts.size()) - 1; k >= 0; k--) line.push_back(west->pts[size_t(k)]);
  for (int k = int(bridge->pts.size()) - 2; k >= 0; k--) line.push_back(bridge->pts[size_t(k)]);
  for (int k = int(ras->pts.size()) - 2; k >= 0; k--) line.push_back(ras->pts[size_t(k)]);
  std::vector<Vec3> lane;   // 0.5 m samples 1.55 m right of the centreline (right-hand traffic)
  for (size_t k = 1; k < line.size(); k++) {
    Vec3 d = line[k] - line[k - 1]; float L = std::hypot(d.x, d.z); if (L < 1e-3f) continue;
    Vec3 r{-d.z / L, 0, d.x / L};
    for (float t = 0; t < L; t += 0.5f) lane.push_back(line[k - 1] + d * (t / L) + r * 1.55f);
  }
  lane.push_back(line.back());
  m.setTrafficDensity(0);
  m.reset(lane[0], yawTo(lane[0], lane[20]));
  // Report this former problem area separately, with the same lane and road bounds as the rest.
  const Vec3 jog{2652.3f, 0, 970.9f};
  auto atJog = [&](Vec3 p) { return std::hypot(p.x - jog.x, p.z - jog.z) < 30.f; };
  size_t at = 0; Vec3 worstAt{}, offAt{}; float worst = 0, jogWorst = 0, maxY = -1e9f, minY = 1e9f; int off = 0, offJog = 0, steps = 0;
  for (; steps < 240 * 120 && at + 4 < lane.size(); steps++) {
    Pose p = m.player();
    float best = 1e9f;
    for (size_t k = at; k < lane.size() && k < at + 60; k++) { float d = std::hypot(lane[k].x - p.p.x, lane[k].z - p.p.z); if (d < best) { best = d; at = k; } }
    if (atJog(p.p)) jogWorst = std::max(jogWorst, best);
    else if (at > 20 && at + 40 < lane.size() && best > worst) { worst = best; worstAt = p.p; }
    size_t tk = std::min(lane.size() - 1, at + size_t((6.f + 0.5f * p.speed) / 0.5f));
    float err = std::remainder(yawTo(p.p, lane[tk]) - p.yaw, 2 * 3.14159265f);
    float want = at + 80 > lane.size() ? 3.f : 11.f;
    Controls c; c.throttle = p.speed < want ? 0.45f : 0.f; c.brake = p.speed > want + 1.5f ? 0.5f : 0.f; c.turn = std::clamp(2.2f * err, -1.f, 1.f);
    m.step(1.f / 120.f, c);
    p = m.player();
    if (!m.onRoad(p.p)) { if (atJog(p.p)) offJog++; else { if (!off) offAt = p.p; off++; } }
    if (p.p.x > 2240 && p.p.x < 2335 && p.p.z > 1150) { maxY = std::max(maxY, p.p.y); }
    if (p.p.x > 2400) minY = std::min(minY, p.p.y);
  }
  Pose end = m.player();
  float toEnd = std::hypot(end.p.x - line.back().x, end.p.z - line.back().z);
  std::printf("drive: %.1f s, %.0f m, ended %.1f m from the turning circle at (%.1f, %.1f), lane error max %.2f m, %.2f s off road, %d hits, "
              "deck crest %.2f m, Isola road y min %.2f\n", steps / 120.f, m.telemetry().odometer, toEnd, end.p.x, end.p.z, worst, off / 120.f,
              m.telemetry().hits, maxY, minY);
  std::printf("  worst lane error at (%.1f, %.1f), first off road at (%.1f, %.1f); junction at (%.0f, %.0f): lane error %.2f m, %.2f s over the edge\n",
              worstAt.x, worstAt.z, offAt.x, offAt.z, jog.x, jog.z, jogWorst, offJog / 120.f);
  CHECK(toEnd < 25.f, "drive stopped %.1f m short of the turning circle", toEnd);
  CHECK(m.telemetry().hits == 0 && off == 0 && worst < 1.5f, "drive left the lane or hit something");
  CHECK(jogWorst < 1.5f && offJog == 0, "bend at the 151523695 junction: %.2f m, %.2f s off", jogWorst, offJog / 120.f);
  CHECK(maxY > 2.f && maxY < 6.5f, "causeway deck crest %.2f m", maxY);
  CHECK(minY > -0.3f && minY < 0.3f, "Isola road surface at %.2f m", minY);
  {
    m.setTrafficDensity(1);
    for (float bearing : {200.f, 20.f}) {   // outbound towards the causeway, inbound towards the turning circle
      Pose s0 = m.spawnNear({2900.f, 0, 300.f}, bearing * 3.14159265f / 180.f);
      CHECK(s0.p.x > 2700 && m.onRoad(s0.p), "spawnNear on Isola landed at %.1f %.1f", s0.p.x, s0.p.z);
      // docs/SpawnRoad.md: the start faces within 45 deg of the bearing and the ordinary autopilot drives away along it
      // (5fa4724 put bearing 200 at the dead end of a 56 m stub, 84 deg off, and the car never moved)
      float turned = std::fabs(std::remainder(s0.yaw - bearing * 3.14159265f / 180.f, 2 * 3.14159265f)) * 180.f / 3.14159265f;
      float bx = std::sin(bearing * 3.14159265f / 180.f), bz = -std::cos(bearing * 3.14159265f / 180.f);
      m.reset(s0.p, s0.yaw);
      int offA = 0; float minX = 1e9f, along = 0;
      for (int i = 0; i < 90 * 120; i++) {
        m.step(1.f / 120.f, m.autopilot()); if (!m.onRoad(m.player().p)) offA++; minX = std::min(minX, m.player().p.x);
        along = std::max(along, (m.player().p.x - s0.p.x) * bx + (m.player().p.z - s0.p.z) * bz);
      }
      Pose p = m.player();
      std::printf("autopilot on Isola, bearing %.0f: start (%.1f, %.1f) yaw %.1f (%.0f deg off), %.0f m in 90 s to (%.1f, %.1f), %.0f m along the bearing, "
                  "west to x %.0f, %d hits, %.2f s off road\n", bearing, s0.p.x, s0.p.z, s0.yaw * 180.f / 3.14159265f, turned, m.telemetry().odometer, p.p.x,
                  p.p.z, along, minX, m.telemetry().hits, offA / 120.f);
      CHECK(m.telemetry().hits == 0 && offA < 120, "autopilot hit or left the road on Isola");
      CHECK(turned < 45.f, "spawnNear on Isola turned the start %.0f deg from bearing %.0f", turned, bearing);
      CHECK(m.telemetry().odometer > 300.f && along > 150.f, "autopilot from the Isola start: %.0f m, %.0f m along bearing %.0f", m.telemetry().odometer, along, bearing);
      if (bearing > 90.f) CHECK(minX < 2700.f, "outbound start never reached the causeway: west to x %.0f", minX);
    }
  }
  std::printf(fails ? "isola: %d failures\n" : "isola: ok\n", fails);
  return fails ? 1 : 0;
}
